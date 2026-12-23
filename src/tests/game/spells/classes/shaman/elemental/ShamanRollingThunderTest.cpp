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

/// Tests of spells/classes/shaman/elemental/RollingThunder.cpp: the four rows it registers (a check-proc row and an on-proc
/// row on each rank), in the game's table too; the charge rule (one more below the cap); the events the talent takes (a hit
/// of Lightning Bolt, Chain Lightning or an overload copy while the shield stands, not a cast's end, not another spell,
/// not without the shield); and what the rows do to a shield in a context. Scenario 1680 records the charges and the
/// energizes in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/RollingThunder.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const ROLLING_THUNDER_ONE = 88756;
    uint32 const ROLLING_THUNDER_TWO = 88764;
    uint32 const LIGHTNING_SHIELD = 324;

    /// A creature that files a holder it is handed under the spell id it is handed.
    class ShieldUnit : public BareCreature
    {
        public:
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    /// What the check-proc row of `rank`, run for `owner` at an event of `procSpell` (0 for none) with the extra flags
    /// `extra`, answers: 1 for Return(true), 0 for Return(false), -1 for anything else.
    int CheckAnswer(SpellHandlerRegistry& registry, uint32 rank, ShieldUnit& owner, uint32 procSpell, uint32 extra)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, rank);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), event, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT,
                             extra, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() ? 1 : 0;
    }

    /// Runs the on-proc row of `rank` for `owner` at effect `eff` with a trigger amount of `amount`.
    bool ProcContinues(SpellHandlerRegistry& registry, uint32 rank, ShieldUnit& owner, SpellEffectIndex eff, int32 amount)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, rank);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, NULL, aura, eff, AuraHandle(EmptyHolder(holderStorage)), NULL, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT,
                          PROC_EX_NORMAL_HIT, 100, amount, ObjectGuid(), 0, NULL, cooldowns);
        return registry.Dispatch<OnProcHook>(rank, ctx).IsContinue();
    }
}

TEST(ShamanRollingThunder_TheFileHoldsItsFourRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterRollingThunder(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { ROLLING_THUNDER_ONE, ROLLING_THUNDER_TWO })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
    }
    // The ranks share one body of each hook, and the shield and the mana restore hold no row of this file.
    CHECK(registry.Find<CheckProcHook>(ROLLING_THUNDER_ONE) == registry.Find<CheckProcHook>(ROLLING_THUNDER_TWO));
    CHECK(registry.Find<CheckProcHook>(88765) == NULL);
    CHECK(registry.Find<CheckProcHook>(LIGHTNING_SHIELD) == NULL);
}

TEST(ShamanRollingThunder_AChargeIsAddedBelowTheCapAndNotAtIt)
{
    CHECK_EQ(Shaman::RollingThunderCharges(3, 9), uint32(4));
    CHECK_EQ(Shaman::RollingThunderCharges(8, 9), uint32(9));
    // At the cap and above it the shield is left as it is: a shield of 9 stays at 9, a shield of 10 is not lowered.
    CHECK_EQ(Shaman::RollingThunderCharges(9, 9), uint32(9));
    CHECK_EQ(Shaman::RollingThunderCharges(10, 9), uint32(10));
    CHECK_EQ(Shaman::RollingThunderCharges(0, 9), uint32(1));
    CHECK_EQ(Shaman::RollingThunderCharges(0, 0), uint32(0));
}

TEST(ShamanRollingThunder_TheFourSpellsAreTakenAtTheirHitWhileTheShieldStands)
{
    // Lightning Bolt, Chain Lightning and the overload copy of each, at a hit, with the shield.
    for (uint32 spellId : { 403u, 421u, 45284u, 45297u })
    {
        CHECK(Shaman::RollingThunderProcs(spellId, true, true));
        // Without the shield nothing comes, and neither at the end of the cast.
        CHECK(!Shaman::RollingThunderProcs(spellId, true, false));
        CHECK(!Shaman::RollingThunderProcs(spellId, false, true));
        CHECK(!Shaman::RollingThunderProcs(spellId, false, false));
    }
    // Lava Burst (51505) and its overload copy (77451), Earthquake (61882), Lightning Shield's own damage (26364), a melee
    // event (0) and a spell of another class are not the talent's.
    for (uint32 spellId : { 51505u, 77451u, 61882u, 26364u, 0u, 133u, 324u })
    {
        CHECK(!Shaman::RollingThunderProcs(spellId, true, true));
    }
}

TEST(ShamanRollingThunder_TheCheckRowAnswersTrueForWhatItAdmitsAndFalseForTheRest)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterRollingThunder(registry);
    ShieldUnit owner;
    owner.Be(50249, 2);
    HolderStorage shieldStorage;
    SpellAuraHolder& shield = EmptyHolder(shieldStorage);
    shield.SetAuraCharges(3, false);
    owner.HoldAura(LIGHTNING_SHIELD, shield);

    for (uint32 rank : { ROLLING_THUNDER_ONE, ROLLING_THUNDER_TWO })
    {
        // A hit of each of the four, which the engine's mask of the aura would refuse for the copies: Return(true), the
        // answer that makes the holder decided.
        for (uint32 spellId : { 403u, 421u, 45284u, 45297u })
        {
            CHECK_EQ(CheckAnswer(registry, rank, owner, spellId, PROC_EX_NORMAL_HIT), 1);
            CHECK_EQ(CheckAnswer(registry, rank, owner, spellId, PROC_EX_CRITICAL_HIT), 1);
            // The end of the cast is refused.
            CHECK_EQ(CheckAnswer(registry, rank, owner, spellId, PROC_EX_CAST_END), 0);
        }
        // Another spell and a melee event are refused too.
        CHECK_EQ(CheckAnswer(registry, rank, owner, 51505, PROC_EX_NORMAL_HIT), 0);
        CHECK_EQ(CheckAnswer(registry, rank, owner, 77451, PROC_EX_NORMAL_HIT), 0);
        CHECK_EQ(CheckAnswer(registry, rank, owner, 0, PROC_EX_NORMAL_HIT), 0);
    }

    // With no shield on him a hit of Lightning Bolt gives nothing: the talent gave mana with no shield before.
    ShieldUnit bare;
    bare.Be(50249, 3);
    CHECK_EQ(CheckAnswer(registry, ROLLING_THUNDER_TWO, bare, 403, PROC_EX_NORMAL_HIT), 0);
}

TEST(ShamanRollingThunder_TheProcRowRaisesTheShieldToTheCapAndLeavesEveryOtherCaseAlone)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterRollingThunder(registry);
    ShieldUnit owner;
    owner.Be(50249, 2);
    HolderStorage shieldStorage;
    SpellAuraHolder& shield = EmptyHolder(shieldStorage);
    shield.SetAuraCharges(3, false);
    owner.HoldAura(LIGHTNING_SHIELD, shield);

    // The proc goes on to the engine's mana restore in every case, and the shield gains one charge up to the amount of
    // the aura's first effect, 9.
    CHECK(ProcContinues(registry, ROLLING_THUNDER_TWO, owner, EFFECT_INDEX_0, 9));
    CHECK_EQ(shield.GetAuraCharges(), uint32(4));
    for (uint32 charges = 5; charges <= 9; ++charges)
    {
        CHECK(ProcContinues(registry, ROLLING_THUNDER_ONE, owner, EFFECT_INDEX_0, 9));
        CHECK_EQ(shield.GetAuraCharges(), charges);
    }
    CHECK(ProcContinues(registry, ROLLING_THUNDER_ONE, owner, EFFECT_INDEX_0, 9));
    CHECK_EQ(shield.GetAuraCharges(), uint32(9));

    // Another effect, and an amount of 0, leave the shield as it is.
    shield.SetAuraCharges(3, false);
    CHECK(ProcContinues(registry, ROLLING_THUNDER_ONE, owner, EFFECT_INDEX_1, 9));
    CHECK_EQ(shield.GetAuraCharges(), uint32(3));
    CHECK(ProcContinues(registry, ROLLING_THUNDER_ONE, owner, EFFECT_INDEX_0, 0));
    CHECK_EQ(shield.GetAuraCharges(), uint32(3));

    // With no shield there is nothing to raise.
    ShieldUnit bare;
    bare.Be(50249, 3);
    CHECK(ProcContinues(registry, ROLLING_THUNDER_ONE, bare, EFFECT_INDEX_0, 9));
}
