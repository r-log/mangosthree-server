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

/// Tests of spells/classes/paladin/protection/SealOfRighteousness.cpp: the one row it registers, in the game's table
/// too, the strike's damage at the two staged weapons (3.6 s and 2.6 s) against the amount the old arm gave (a whole
/// number taken of the attack power and spell power part before the weapon's speed multiplied it), the spell power
/// held at 0 or more, and the proc the row fails without a cast: the seal's second and third effects and an event with
/// no victim.
/// The strike's casts and its damage in play are scenario 2020's.

#include "support/TestHarness.h"
#include "spells/classes/paladin/protection/SealOfRighteousness.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>

using namespace PaladinTests;

namespace
{
    /// The strike that hits every enemy within 8 yards of the paladin.
    uint32 const kAreaStrike = 101423;

    /// Whether the row of Seal of Righteousness, run for a swing at effect `eff`, fails the proc before it casts;
    /// `victim` is NULL or a unit.
    bool FailsTheProc(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature* victim, SpellEffectIndex eff)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, SEAL_OF_RIGHTEOUSNESS);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), NULL,
                          PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(SEAL_OF_RIGHTEOUSNESS, ctx);
        return outcome.IsReturn() && outcome.GetValue() == SPELL_AURA_PROC_FAILED;
    }

    /// Whether the row, run for effect 0 of an event that procSpellId caused, fails the proc before it casts.
    bool FailsForSpell(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature& victim, uint32 procSpellId)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, SEAL_OF_RIGHTEOUSNESS);
        SpellRowStorage procStorage;
        SpellEntry const& procSpell = SpellRow(procStorage, procSpellId);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, &victim, aura, EFFECT_INDEX_0, AuraHandle(EmptyHolder(holderStorage)), &procSpell,
                          PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL,
                          cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(SEAL_OF_RIGHTEOUSNESS, ctx);
        return outcome.IsReturn() && outcome.GetValue() == SPELL_AURA_PROC_FAILED;
    }
}

TEST(PaladinSealOfRighteousness_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterSealOfRighteousness(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(SEAL_OF_RIGHTEOUSNESS) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(SEAL_OF_RIGHTEOUSNESS) ==
          registry.Find<OnProcHook>(SEAL_OF_RIGHTEOUSNESS));
    // The strike holds no row.
    CHECK(registry.Find<OnProcHook>(SEAL_OF_RIGHTEOUSNESS_STRIKE) == NULL);
    CHECK(registry.Find<EffectValueHook>(SEAL_OF_RIGHTEOUSNESS_STRIKE) == NULL);
    // The area strike holds the second row: the strike of Seals of Command at each enemy it hits.
    CHECK(registry.Find<AfterHitHook>(kAreaStrike) != NULL);
    CHECK(registry.Find<AfterHitHook>(SEAL_OF_RIGHTEOUSNESS_STRIKE) == NULL);
}

TEST(PaladinSealOfRighteousness_ADivineStormHitTakesTheStrikeOfOneVictimWithOrWithoutTheTalent)
{
    CHECK_EQ(Paladin::SealOfRighteousnessStrike(true, true), uint32(25742));
    CHECK_EQ(Paladin::SealOfRighteousnessStrike(false, true), uint32(25742));
    CHECK_EQ(Paladin::SealOfRighteousnessStrike(true, false), uint32(101423));
    CHECK_EQ(Paladin::SealOfRighteousnessStrike(false, false), uint32(25742));
}

TEST(PaladinSealOfRighteousness_TheStrikeIsOneProductOfTheWeaponsSpeedAndTheTextsShares)
{
    // MWS x (0.011 AP + 0.022 SP), the whole number below, taken once of the product: at 10080 attack power the share
    // is 110.88, which the old arm cut to 110 before the speed multiplied it (3600 x 110 / 1000 = 396, 2600 x 110 /
    // 1000 = 286); the product is 399.17 and 288.29.
    CHECK_EQ(Paladin::SealOfRighteousnessDamage(3600, 10080.0f, 0), int32(399));
    CHECK_EQ(Paladin::SealOfRighteousnessDamage(2600, 10080.0f, 0), int32(288));
    // The same from spell power alone (0.022 x 5040 = 110.88), and with both: 3.6 x (110.88 + 44) = 557.57
    CHECK_EQ(Paladin::SealOfRighteousnessDamage(3600, 0.0f, 5040), int32(399));
    CHECK_EQ(Paladin::SealOfRighteousnessDamage(3600, 10080.0f, 2000), int32(557));
    CHECK_EQ(Paladin::SealOfRighteousnessDamage(2600, 10080.0f, 2000), int32(402));
    // An odd attack power and spell power: 3.6 x (0.011 x 9001 + 0.022 x 2501) = 554.5188
    CHECK_EQ(Paladin::SealOfRighteousnessDamage(3600, 9001.0f, 2501), int32(554));
    // The spell power is held at 0 or more, an unarmed hand (2 s) still strikes, and no power gives no damage.
    CHECK_EQ(Paladin::SealOfRighteousnessDamage(3600, 10080.0f, -500), int32(399));
    CHECK_EQ(Paladin::SealOfRighteousnessDamage(2000, 10040.0f, 0), int32(220));
    CHECK_EQ(Paladin::SealOfRighteousnessDamage(3600, 0.0f, 0), int32(0));
}

TEST(PaladinSealOfRighteousness_TheRowFailsTheProcOfTheOtherEffectsAndOfNoVictim)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterSealOfRighteousness(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);

    // The expertise (effect 1) and the judgement's dummy (effect 2) fail the proc; so does a swing with no victim.
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_1));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_2));
    CHECK(FailsTheProc(registry, owner, NULL, EFFECT_INDEX_0));
}

TEST(PaladinSealOfRighteousness_TheRowFailsTheProcOfAnEventThatIsNoAttackOfTheSharedList)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterSealOfRighteousness(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);

    // Avenger's Shield (thrown), the wave of Shield of the Righteous (88263), Consecration, the seal's own strikes
    // (25742, 101423) and Seals of Command's strike (20424) start no strike: no loop. The attacks the shared list
    // names and Divine Storm run on to the cast, which scenarios 2020 and 2181 read in play.
    for (uint32 spellId : { 31935u, 88263u, 26573u, 25742u, 101423u, 20424u })
    {
        CHECK(FailsForSpell(registry, owner, victim, spellId));
    }
}
