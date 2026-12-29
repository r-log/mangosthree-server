/**
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

/// Tests of spells/classes/shaman/enhancement/LightningShield.cpp: the one row it registers, in the game's table too, the
/// charges the glyph leaves a shield (one more before the engine's drop, for 1 to 3 charges), and what the row does for
/// a shield with the glyph, without it (a priest's, record 933's: nothing moves), with no charges and at another effect.
/// Scenario 1651 records the charges after each hit in play; scenario 1741 the shields one to a target, whose rule the last
/// test names.

#include "support/TestHarness.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/classes/shaman/enhancement/LightningShield.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "entities/unit/UnitAuras.h"
#include "Utilities/WorldClock.h"

#include <cstddef>
#include <ctime>

using namespace ShamanTests;

namespace
{
    uint32 const LIGHTNING_SHIELD = 324;
    uint32 const GLYPH_OF_LIGHTNING_SHIELD = 55448;

    /// A creature that files a holder it is handed under the spell id it is handed.
    class GlyphUnit : public BareCreature
    {
        public:
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    /// Whether the row, run for the shield `shield` of `owner` at effect `eff`, lets the proc go on (Continue).
    bool ProcContinues(SpellHandlerRegistry& registry, GlyphUnit& owner, GlyphUnit* victim, SpellEffectIndex eff,
                       SpellAuraHolder& shield, bool ballOnCooldown = false)
    {
        SpellRowStorage rowStorage;
        SpellEntry const& spell = SpellRow(rowStorage, LIGHTNING_SHIELD);
        SpellCooldownMgr cooldowns;
        if (ballOnCooldown)
        {
            cooldowns.AddSpellCooldown(26364, 0, WorldClock::NowUnixMs() + 3 * 1000);
        }
        OnProcContext ctx(owner, victim, spell, eff, AuraHandle(shield), NULL, PROC_FLAG_TAKEN_MELEE_HIT,
                          PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 3, NULL, cooldowns);
        return registry.Dispatch<OnProcHook>(LIGHTNING_SHIELD, ctx).IsContinue();
    }
}

TEST(ShamanLightningShield_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterLightningShield(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(LIGHTNING_SHIELD) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(LIGHTNING_SHIELD) == registry.Find<OnProcHook>(LIGHTNING_SHIELD));
    // Its damage spell and the glyph hold no row.
    CHECK(registry.Find<OnProcHook>(26364) == NULL);
    CHECK(registry.Find<OnProcHook>(GLYPH_OF_LIGHTNING_SHIELD) == NULL);
}

TEST(ShamanLightningShield_TheGlyphGivesTheShieldOneChargeBeforeTheDropOnlyWhileItHoldsOneToThree)
{
    // The glyph: 1, 2 and 3 charges become 2, 3 and 4, so that the engine's drop leaves what the shield held.
    CHECK_EQ(Shaman::LightningShieldChargesAtProc(true, 1), uint32(2));
    CHECK_EQ(Shaman::LightningShieldChargesAtProc(true, 2), uint32(3));
    CHECK_EQ(Shaman::LightningShieldChargesAtProc(true, 3), uint32(4));
    // The floor and the ceiling: a holder with no charges gets none, and one above 3 is not raised.
    CHECK_EQ(Shaman::LightningShieldChargesAtProc(true, 0), uint32(0));
    CHECK_EQ(Shaman::LightningShieldChargesAtProc(true, 4), uint32(4));
    CHECK_EQ(Shaman::LightningShieldChargesAtProc(true, 9), uint32(9));
    // No glyph, no change.
    for (uint32 charges = 0; charges <= 4; ++charges)
    {
        CHECK_EQ(Shaman::LightningShieldChargesAtProc(false, charges), charges);
    }
}

TEST(ShamanLightningShield_TheRowRaisesAGlyphedShieldAndMovesNothingForAShieldWithoutTheGlyph)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterLightningShield(registry);
    GlyphUnit owner;
    owner.Be(50249, 2);
    GlyphUnit victim;
    victim.Be(50249, 3);
    HolderStorage storage;
    SpellAuraHolder& shield = EmptyHolder(storage);
    shield.SetAuraCharges(3, false);

    // A shield with no glyph (record 933's priest): the proc goes on and the charges are as they were.
    CHECK(ProcContinues(registry, owner, &victim, EFFECT_INDEX_0, shield));
    CHECK_EQ(shield.GetAuraCharges(), uint32(3));

    // With the glyph the shield holds one more, which the engine's drop after the proc takes again.
    HolderStorage glyphStorage;
    owner.HoldAura(GLYPH_OF_LIGHTNING_SHIELD, EmptyHolder(glyphStorage));
    CHECK(ProcContinues(registry, owner, &victim, EFFECT_INDEX_0, shield));
    CHECK_EQ(shield.GetAuraCharges(), uint32(4));

    // Four charges are not raised; a second effect is not the row's; a shield with no charges is left with none.
    CHECK(ProcContinues(registry, owner, &victim, EFFECT_INDEX_0, shield));
    CHECK_EQ(shield.GetAuraCharges(), uint32(4));
    shield.SetAuraCharges(2, false);
    CHECK(ProcContinues(registry, owner, &victim, EFFECT_INDEX_1, shield));
    CHECK_EQ(shield.GetAuraCharges(), uint32(2));
    shield.SetAuraCharges(0, false);
    CHECK(ProcContinues(registry, owner, &victim, EFFECT_INDEX_0, shield));
    CHECK_EQ(shield.GetAuraCharges(), uint32(0));

    // The ball on its cooldown, or no attacker: the arm drops nothing, so the row gives nothing.
    shield.SetAuraCharges(3, false);
    CHECK(ProcContinues(registry, owner, &victim, EFFECT_INDEX_0, shield, true));
    CHECK_EQ(shield.GetAuraCharges(), uint32(3));
    CHECK(ProcContinues(registry, owner, NULL, EFFECT_INDEX_0, shield));
    CHECK_EQ(shield.GetAuraCharges(), uint32(3));
}

TEST(ShamanLightningShield_TheThreeShieldsAndTheFreeShieldAreOnePerTargetFromAnyCaster)
{
    // Scenario 1741's rule: Lightning, Water and Earth Shield and the free shield of the Ten Storms bonus are
    // elemental shields, which the spell-specific rules make one to a target from any caster.
    static ServerSpell rows[4];
    uint32 const shields[4] = { LIGHTNING_SHIELD, 52127, 974, 23552 };
    for (std::size_t i = 0; i < 4; ++i)
    {
        SpellEntry& row = rows[i].Entry();
        row.ID = shields[i];
        sSpellStore.SetEntry(shields[i], &row);
    }

    for (uint32 first : shields)
    {
        CHECK_EQ(int(GetSpellSpecific(first)), int(SPELL_ELEMENTAL_SHIELD));
        for (uint32 second : shields)
        {
            CHECK(IsSingleFromSpellSpecificPerTarget(GetSpellSpecific(first), GetSpellSpecific(second)));
        }
    }

    for (uint32 spellId : shields)
    {
        sSpellStore.SetEntry(spellId, NULL);
    }
    CHECK(sSpellStore.LookupEntry(LIGHTNING_SHIELD) == NULL);
}
