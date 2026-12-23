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

/// Tests of spells/classes/shaman/restoration/TelluricCurrents.cpp: the two on-proc rows it registers (one body, in the
/// game's table and the golden too), the mana by rank and damage, and what the row answers for the talent's other
/// effects and for a hit that carries no damage. A proc that casts needs a live unit and the spell store, which a bare
/// creature has not: scenario 1734 records the energize of 40 percent of a Lightning Bolt's damage.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/TelluricCurrents.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "support/SpellHandlerGolden.h"

#include <cstddef>
#include <utility>

using namespace ShamanTests;

namespace
{
    uint32 const TELLURIC_CURRENTS_RANKS[] = { 82984, 82988 };
    uint32 const TELLURIC_ENERGIZE = 82987;

    /// What the on-proc row of 82988 answers at effect `eff` for a Lightning Bolt (403) hit of `damage` on `owner`, the
    /// aura amount `percent`: -1 for a body that continues, 1 for Return(OK), 0 for Return(FAILED).
    int ProcAnswer(SpellHandlerRegistry& registry, BareCreature& owner, SpellEffectIndex eff, int32 percent,
                   uint32 damage)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, 82988);
        SpellRowStorage eventStorage;
        SpellEntry const& event = SpellRow(eventStorage, 403);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, NULL, aura, eff, AuraHandle(EmptyHolder(holderStorage)), &event,
                          PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, percent, ObjectGuid(), 0, NULL,
                          cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(82988, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() == SPELL_AURA_PROC_OK ? 1 : 0;
    }
}

TEST(ShamanTelluricCurrents_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterTelluricCurrents(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : TELLURIC_CURRENTS_RANKS)
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    // The ranks share one body, and the energize the proc casts holds no row of this file
    CHECK(registry.Find<OnProcHook>(82984) == registry.Find<OnProcHook>(82988));
    CHECK(registry.Find<OnProcHook>(TELLURIC_ENERGIZE) == NULL);
    CHECK(registry.Find<CheckProcHook>(82984) == NULL);
    CHECK(registry.Find<CheckProcHook>(82988) == NULL);
}

TEST(ShamanTelluricCurrents_TheManaIsTheRanksPercentOfTheDamageTruncated)
{
    // Rank 1 returns 20 percent, rank 2 returns 40
    CHECK_EQ(Shaman::TelluricMana(20, 5000), int32(1000));
    CHECK_EQ(Shaman::TelluricMana(40, 5000), int32(2000));
    // The amount is cut, not rounded: 40 percent of 999 is 399
    CHECK_EQ(Shaman::TelluricMana(40, 999), int32(399));
    CHECK_EQ(Shaman::TelluricMana(20, 4), int32(0));
    // No damage or no percent returns nothing
    CHECK_EQ(Shaman::TelluricMana(40, 0), int32(0));
    CHECK_EQ(Shaman::TelluricMana(0, 5000), int32(0));
    CHECK_EQ(Shaman::TelluricMana(-40, 5000), int32(0));
    // A damage at the top of the range does not overflow
    CHECK_EQ(Shaman::TelluricMana(40, 4000000000u), int32(1600000000));
}

TEST(ShamanTelluricCurrents_TheTalentsOtherEffectsAndAHitWithNoDamageCastNothing)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterTelluricCurrents(registry);
    BareCreature shaman;
    shaman.Be(50249, 31);
    // Only effect 0 holds the percent: the row continues for the others before it reads anything
    CHECK_EQ(ProcAnswer(registry, shaman, EFFECT_INDEX_1, 40, 5000), -1);
    CHECK_EQ(ProcAnswer(registry, shaman, EFFECT_INDEX_2, 40, 5000), -1);
    // A hit that carries no damage, or an aura amount of 0, returns no mana: Return(FAILED), nothing cast
    CHECK_EQ(ProcAnswer(registry, shaman, EFFECT_INDEX_0, 40, 0), 0);
    CHECK_EQ(ProcAnswer(registry, shaman, EFFECT_INDEX_0, 0, 5000), 0);
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
}
