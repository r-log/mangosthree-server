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

/// Tests of spells/classes/shaman/restoration/TidalWaves.cpp: the three on-proc rows it registers (one body) and the check-proc
/// row on 53390, in the game's table and the golden too, the spells that may spend a charge, the points 53390 takes by rank, and what the row answers for the talent's other effects.
/// A proc that casts needs a live unit and the spell store, which a bare creature has not: scenario 1727 records the
/// grant, the two charges, the cast time and the crit modifier the talent gives, and the one charge each cast end of a
/// Healing Wave, a Greater Healing Wave or a Healing Surge spends (the engine's cast-end rule for a modifier aura).

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/TidalWaves.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "support/SpellHandlerGolden.h"

#include <cstddef>
#include <cstdint>
#include <utility>

using namespace ShamanTests;

namespace
{
    uint32 const TIDAL_WAVES_RANKS[] = { 51562, 51563, 51564 };
    uint32 const TIDAL_WAVES_BUFF = 53390;

    /// What the on-proc row of 51564 answers at effect `eff` for a hit of Riptide (61295) on `owner`: -1 for a body that
    /// continues, 1 for Return(OK), 0 for Return(FAILED). Only the effects the row leaves to the engine are asked.
    int ProcAnswer(SpellHandlerRegistry& registry, BareCreature& owner, SpellEffectIndex eff)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, 51564);
        SpellRowStorage eventStorage;
        SpellEntry const& event = SpellRow(eventStorage, 61295);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, NULL, aura, eff, AuraHandle(EmptyHolder(holderStorage)), &event,
                          PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_NORMAL_HIT, 5000, 30, ObjectGuid(), 0, NULL,
                          cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(51564, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() == SPELL_AURA_PROC_OK ? 1 : 0;
    }
}

TEST(ShamanTidalWaves_TheFileHoldsItsFourRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterTidalWaves(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : TIDAL_WAVES_RANKS)
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    // The ranks share one body, and the buff the proc casts holds no row of this file
    CHECK(registry.Find<OnProcHook>(51562) == registry.Find<OnProcHook>(51564));
    CHECK(registry.Find<OnProcHook>(51563) == registry.Find<OnProcHook>(51564));
    CHECK(registry.Find<OnProcHook>(TIDAL_WAVES_BUFF) == NULL);
    // The buff holds the check-proc row, in the game's table and the golden too
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckProcHook>(TIDAL_WAVES_BUFF) != NULL);
    CHECK(game.Find<CheckProcHook>(TIDAL_WAVES_BUFF) == registry.Find<CheckProcHook>(TIDAL_WAVES_BUFF));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), TIDAL_WAVES_BUFF)));
}

TEST(ShamanTidalWaves_OnlyTheThreeHealsTheMasksNameMaySpendACharge)
{
    // Healing Wave, Healing Surge and Greater Healing Wave
    for (uint32 spell : { 331u, 8004u, 77472u })
    {
        CHECK(Shaman::TidalWavesSpends(spell));
    }
    // Ancestral Awakening's own casts, Chain Heal, Riptide, a potion and no spell at all spend none
    for (uint32 spell : { 52759u, 52752u, 55533u, 1064u, 61295u, 73685u, 28494u, 0u })
    {
        CHECK(!Shaman::TidalWavesSpends(spell));
    }
}

TEST(ShamanTidalWaves_AnInstantHealingWaveOrGreaterHealingWaveSpendsNoCharge)
{
    // Nature's Swiftness makes a Healing Wave or a Greater Healing Wave instant: its cast time is 0, and the buff's
    // cast-time effect, which the charge is for, has nothing to shorten
    CHECK(!Shaman::TidalWavesSpendsAt(77472, 0));
    CHECK(!Shaman::TidalWavesSpendsAt(331, 0));
    CHECK(Shaman::TidalWavesSpendsAt(77472, 2500));
    CHECK(Shaman::TidalWavesSpendsAt(331, 3000));
    // Healing Surge's effect is its crit, which an instant cast keeps
    CHECK(Shaman::TidalWavesSpendsAt(8004, 0));
    CHECK(Shaman::TidalWavesSpendsAt(8004, 1500));
    // every other spell spends none, whatever its cast time
    CHECK(!Shaman::TidalWavesSpendsAt(61295, 2500));
    CHECK(!Shaman::TidalWavesSpendsAt(0, 2500));
}

TEST(ShamanTidalWaves_TheBuffsCheckRowContinuesForTheThreeHealsAndRefusesTheRestNeverAccepting)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterTidalWaves(registry);
    BareCreature owner;
    owner.Be(50249, 9);
    SpellRowStorage auraStorage;
    SpellEntry const& aura = SpellRow(auraStorage, TIDAL_WAVES_BUFF);
    HolderStorage holderStorage;
    // The three heals go on to the engine's check, which Return(true) would skip
    for (uint32 spell : { 331u, 8004u, 77472u })
    {
        SpellRowStorage storage;
        SpellEntry const& heal = SpellRow(storage, spell);
        CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), &heal, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                             PROC_EX_CAST_END, 0);
        CHECK(registry.Dispatch<CheckProcHook>(TIDAL_WAVES_BUFF, ctx).IsContinue());
    }
    // Every other spell answers Return(false)
    for (uint32 spell : { 52759u, 52752u, 55533u, 1064u, 61295u, 28494u })
    {
        SpellRowStorage storage;
        SpellEntry const& other = SpellRow(storage, spell);
        CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), &other, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                             PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> const refused = registry.Dispatch<CheckProcHook>(TIDAL_WAVES_BUFF, ctx);
        CHECK(refused.IsReturn());
        CHECK(!refused.GetValue());
    }
    CheckProcContext none(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), NULL, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                          PROC_EX_CAST_END, 0);
    SpellHandlerOutcome<bool> const noSpell = registry.Dispatch<CheckProcHook>(TIDAL_WAVES_BUFF, none);
    CHECK(noSpell.IsReturn());
    CHECK(!noSpell.GetValue());
}

TEST(ShamanTidalWaves_TheBuffTakesTheRanksPercentAsAShorterCastAndAHigherCrit)
{
    // Effect 0 is the cast-time modifier, effect 1 the critical chance modifier, effect 2 holds nothing
    for (int32 percent : { 10, 20, 30 })
    {
        CHECK_EQ(Shaman::TidalWavesPoints(percent, 0), -percent);
        CHECK_EQ(Shaman::TidalWavesPoints(percent, 1), percent);
        CHECK_EQ(Shaman::TidalWavesPoints(percent, 2), int32(0));
    }
    // No percent, no points; an effect beyond the three holds none either
    CHECK_EQ(Shaman::TidalWavesPoints(0, 0), int32(0));
    CHECK_EQ(Shaman::TidalWavesPoints(0, 1), int32(0));
    CHECK_EQ(Shaman::TidalWavesPoints(-30, 0), int32(0));
    CHECK_EQ(Shaman::TidalWavesPoints(-30, 1), int32(0));
    CHECK_EQ(Shaman::TidalWavesPoints(30, 3), int32(0));
}

TEST(ShamanTidalWaves_TheTalentsOtherEffectsAreLeftToTheEngine)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterTidalWaves(registry);
    BareCreature shaman;
    shaman.Be(50249, 9);
    // Only effect 0 holds the percent and procs: the row continues before it reads anything for the other two, and
    // casts nothing
    CHECK_EQ(ProcAnswer(registry, shaman, EFFECT_INDEX_1), -1);
    CHECK_EQ(ProcAnswer(registry, shaman, EFFECT_INDEX_2), -1);
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
}
