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

/// Tests of spells/classes/paladin/protection/SealOfJustice.cpp: the two rows it registers, in the game's table too,
/// the strike's damage at the two staged weapons (3.6 s and 2.6 s) and two attack powers and spell powers, the spell
/// power held at 0 or more, and what the rows answer without a unit's holders or a cast: the proc of an event no
/// attack of the seal's list makes, of no victim and of another effect fails, and the strike's first effect keeps its
/// value.
/// The strike's casts and its damage in play are scenario 2018's.

#include "support/TestHarness.h"
#include "spells/classes/paladin/protection/SealOfJustice.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>

using namespace PaladinTests;

namespace
{
    /// Whether the row of Seal of Justice, run for the proc of `procSpellId` (0: a swing) at effect `eff`, fails the
    /// proc before it casts; `victim` is NULL or a unit.
    bool FailsTheProc(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature* victim, SpellEffectIndex eff,
                      uint32 procSpellId, uint32 procFlag)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, SEAL_OF_JUSTICE);
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procStorage, procSpellId) : NULL;
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), procSpell, procFlag,
                          PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(SEAL_OF_JUSTICE, ctx);
        return outcome.IsReturn() && outcome.GetValue() == SPELL_AURA_PROC_FAILED;
    }
}

TEST(PaladinSealOfJustice_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterSealOfJustice(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(SEAL_OF_JUSTICE) != NULL);
    CHECK(registry.Find<EffectValueHook>(SEAL_OF_JUSTICE_STRIKE) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<OnProcHook>(SEAL_OF_JUSTICE) == registry.Find<OnProcHook>(SEAL_OF_JUSTICE));
    CHECK(game.Find<EffectValueHook>(SEAL_OF_JUSTICE_STRIKE) == registry.Find<EffectValueHook>(SEAL_OF_JUSTICE_STRIKE));
    // The seal holds no value row, nor the strike a proc row.
    CHECK(registry.Find<EffectValueHook>(SEAL_OF_JUSTICE) == NULL);
    CHECK(registry.Find<OnProcHook>(SEAL_OF_JUSTICE_STRIKE) == NULL);
}

TEST(PaladinSealOfJustice_TheStrikeIsTheWeaponsSpeedTimesAHalfPercentOfAttackPowerAndAPercentOfSpellPower)
{
    // The two-hander (3.6 s) and the one-hander (2.6 s) at two attack powers and two spell powers:
    // MWS x (0.005 AP + 0.01 SP), the whole number below: 180.72, 130.52, 180.72, 130.52, 324.36 and 234.26 here.
    CHECK_EQ(Paladin::SealOfJusticeDamage(3600, 10040.0f, 0), int32(180));
    CHECK_EQ(Paladin::SealOfJusticeDamage(2600, 10040.0f, 0), int32(130));
    CHECK_EQ(Paladin::SealOfJusticeDamage(3600, 0.0f, 5020), int32(180));
    CHECK_EQ(Paladin::SealOfJusticeDamage(2600, 0.0f, 5020), int32(130));
    CHECK_EQ(Paladin::SealOfJusticeDamage(3600, 12000.0f, 3010), int32(324));
    CHECK_EQ(Paladin::SealOfJusticeDamage(2600, 12000.0f, 3010), int32(234));
    // An odd attack power and spell power: 3.6 x (0.005 x 9001 + 0.01 x 2501) = 252.054
    CHECK_EQ(Paladin::SealOfJusticeDamage(3600, 9001.0f, 2501), int32(252));
    // The spell power is held at 0 or more, an unarmed hand (2 s) still strikes, and no power gives no damage.
    CHECK_EQ(Paladin::SealOfJusticeDamage(3600, 10040.0f, -500), int32(180));
    CHECK_EQ(Paladin::SealOfJusticeDamage(2000, 10040.0f, 0), int32(100));
    CHECK_EQ(Paladin::SealOfJusticeDamage(3600, 0.0f, 0), int32(0));
}

TEST(PaladinSealOfJustice_TheRowFailsTheProcOfNoVictimOfAnotherEffectAndOfEveryEventButTheListedAttacks)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterSealOfJustice(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);

    CHECK(FailsTheProc(registry, owner, NULL, EFFECT_INDEX_0, 0, PROC_FLAG_SUCCESSFUL_MELEE_HIT));
    CHECK(FailsTheProc(registry, owner, NULL, EFFECT_INDEX_0, 35395, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_1, 0, PROC_FLAG_SUCCESSFUL_MELEE_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, HOLY_WRATH, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, CONSECRATION_TICK,
                       PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, JUDGEMENT, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, SEAL_OF_JUSTICE_STRIKE,
                       PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, 0, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));
}

TEST(PaladinSealOfJustice_TheStrikesFirstEffectKeepsItsValueAndOnlyItsSecondIsTheSeals)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterSealOfJustice(registry);
    BareCreature caster;
    caster.Be(50249, 2);
    SpellRowStorage storage;
    SpellEntry const& strike = SpellRow(storage, SEAL_OF_JUSTICE_STRIKE);

    // The snare (effect 0, 7) and an effect that is not the strike's (effect 2) keep their values; the row goes on.
    for (SpellEffectIndex eff : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        int32 value = 7;
        EffectValueContext ctx(caster, NULL, strike, eff, value);
        CHECK(registry.Dispatch<EffectValueHook>(SEAL_OF_JUSTICE_STRIKE, ctx).IsContinue());
        CHECK_EQ(value, int32(7));
    }
}
