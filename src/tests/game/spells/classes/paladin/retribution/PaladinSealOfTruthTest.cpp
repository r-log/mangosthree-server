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

/// Tests of spells/classes/paladin/retribution/SealOfTruth.cpp: the one row it registers, in the game's table too, the
/// base points of the extra hit at 0 to 5 stacks of Censure (the stacks before the attack over the limit of 5, of the
/// effect's 15), and what the row answers before it reads the victim's holders or casts: the seal's second and third
/// effects, an event with no victim and an event no attack of the seal's list makes fail the proc. The casts of
/// Censure and of the extra hit, the stacks read before the cast and the area attacks are scenario 2016's.

#include "support/TestHarness.h"
#include "spells/classes/paladin/retribution/SealOfTruth.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>

using namespace PaladinTests;

namespace
{
    /// Whether the row of Seal of Truth, run for the proc of `procSpellId` (0: a swing) at effect `eff`, fails the proc
    /// (Return with SPELL_AURA_PROC_FAILED) before it reads the victim's holders or casts: `victim` is NULL or a unit.
    bool FailsTheProc(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature* victim, SpellEffectIndex eff,
                      uint32 procSpellId, uint32 procFlag)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, SEAL_OF_TRUTH);
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procStorage, procSpellId) : NULL;
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), procSpell, procFlag,
                          PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(SEAL_OF_TRUTH, ctx);
        return outcome.IsReturn() && outcome.GetValue() == SPELL_AURA_PROC_FAILED;
    }
}

TEST(PaladinSealOfTruth_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterSealOfTruth(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(SEAL_OF_TRUTH) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(SEAL_OF_TRUTH) == registry.Find<OnProcHook>(SEAL_OF_TRUTH));
    // Censure and the extra hit hold no row.
    CHECK(registry.Find<OnProcHook>(CENSURE) == NULL);
    CHECK(registry.Find<OnProcHook>(SEAL_OF_TRUTH_HIT) == NULL);
}

TEST(PaladinSealOfTruth_TheExtraHitIsAFifthOfItsWeaponDamageForEachStackBeforeTheAttack)
{
    // 42463's first effect holds 15 (percent of the weapon's damage) and Censure holds 5 stacks at most: 3, 6, 9, 12,
    // 15.
    for (uint32 stacks = 1; stacks <= 5; ++stacks)
    {
        CHECK_EQ(Paladin::SealOfTruthHitPoints(15, stacks, 5), int32(3 * stacks));
    }
    // No stack, no hit; a count past the limit counts as the limit; a limit of 0 gives none.
    CHECK_EQ(Paladin::SealOfTruthHitPoints(15, 0, 5), int32(0));
    CHECK_EQ(Paladin::SealOfTruthHitPoints(15, 6, 5), int32(15));
    CHECK_EQ(Paladin::SealOfTruthHitPoints(15, 99, 5), int32(15));
    CHECK_EQ(Paladin::SealOfTruthHitPoints(15, 3, 0), int32(0));
    // The whole number below, for any effect value and limit.
    CHECK_EQ(Paladin::SealOfTruthHitPoints(10, 1, 3), int32(3));
    CHECK_EQ(Paladin::SealOfTruthHitPoints(10, 2, 3), int32(6));
    CHECK_EQ(Paladin::SealOfTruthHitPoints(10, 3, 3), int32(10));
}

TEST(PaladinSealOfTruth_TheRowFailsTheProcOfTheOtherEffectsOfNoVictimAndOfEveryEventButTheListedAttacks)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterSealOfTruth(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);

    // The expertise (effect 1) and the judgement's dummy (effect 2) fail the proc, whatever the event.
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_1, 0, PROC_FLAG_SUCCESSFUL_MELEE_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_2, 0, PROC_FLAG_SUCCESSFUL_MELEE_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_1, 35395, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));

    // A swing with no victim and an attack of the list with no victim.
    CHECK(FailsTheProc(registry, owner, NULL, EFFECT_INDEX_0, 0, PROC_FLAG_SUCCESSFUL_MELEE_HIT));
    CHECK(FailsTheProc(registry, owner, NULL, EFFECT_INDEX_0, 35395, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));

    // The area attacks, a spell outside the list and an event that is no swing.
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, HOLY_WRATH, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, CONSECRATION_TICK,
                       PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, JUDGEMENT, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, 0, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, 0, 0));
}
