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

/// Tests of spells/classes/shaman/elemental/LavaBurst.cpp: the two crit-chance rows it registers, in the game's table too;
/// the rule both ways; and what the rows leave alone. Scenario 1684 records the crit flags of Lava Burst and its overload
/// copy on a Flame-Shocked Camel and on one with no Flame Shock in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/LavaBurst.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const LAVA_BURST = 51505;
    uint32 const LAVA_BURST_COPY = 77451;
}

TEST(ShamanLavaBurst_TheFileHoldsItsTwoCritChanceRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterLavaBurst(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CritChanceHook::Key), std::size_t(2));
    CHECK(registry.Find<CritChanceHook>(LAVA_BURST) != NULL);
    CHECK(registry.Find<CritChanceHook>(LAVA_BURST_COPY) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CritChanceHook>(LAVA_BURST) == registry.Find<CritChanceHook>(LAVA_BURST));
    CHECK(game.Find<CritChanceHook>(LAVA_BURST_COPY) == registry.Find<CritChanceHook>(LAVA_BURST_COPY));
}

TEST(ShamanLavaBurst_AFlameShockOnTheVictimIsASureCrit)
{
    CHECK(Shaman::LavaBurstCrits(true));
    CHECK(!Shaman::LavaBurstCrits(false));
}

TEST(ShamanLavaBurst_AVictimWithNoFlameShockOfHisKeepsTheChance)
{
    BareCreature shaman;
    shaman.Be(50249, 1);
    BareCreature victim;
    victim.Be(50249, 2);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    uint32 const ids[] = { LAVA_BURST, LAVA_BURST_COPY };
    DamageEffectType const types[] = { SPELL_DIRECT_DAMAGE, DOT };

    // Neither Lava Burst nor its copy raises a chance for a victim holding no Flame Shock of his, for a hit or a tick.
    for (size_t i = 0; i < 2; ++i)
    {
        for (size_t j = 0; j < 2; ++j)
        {
            SpellRowStorage spellStorage;
            SpellEntry const& spell = SpellRow(spellStorage, ids[i]);
            float chance = 12.5f;
            CritChanceContext ctx(shaman, victim, spell, types[j], chance);
            CHECK(game.Dispatch<CritChanceHook>(ids[i], ctx).IsContinue());
            CHECK(chance == 12.5f);
        }
    }
}

TEST(ShamanLavaBurst_HisOwnFlameShockMakesASureCritAndAnotherShamansDoesNot)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    uint32 const ids[] = { LAVA_BURST, LAVA_BURST_COPY };

    // His own Flame Shock on the victim (a bare holder's caster guid is empty, as is an unnamed creature's guid): the
    // hit of Lava Burst and of its copy is a sure crit.
    BareCreature shaman;
    BareCreature victim;
    victim.Be(50249, 2);
    HolderStorage shockStorage;
    victim.HoldAura(8050, EmptyHolder(shockStorage));
    for (size_t i = 0; i < 2; ++i)
    {
        SpellRowStorage spellStorage;
        SpellEntry const& spell = SpellRow(spellStorage, ids[i]);
        float chance = 12.5f;
        CritChanceContext ctx(shaman, victim, spell, SPELL_DIRECT_DAMAGE, chance);
        CHECK(game.Dispatch<CritChanceHook>(ids[i], ctx).IsContinue());
        CHECK(chance == 100.0f);
    }

    // Another shaman's Flame Shock on the same victim: his chance stays, as the engine's rule kept it (it read his guid).
    BareCreature other;
    other.Be(50249, 1);
    for (size_t i = 0; i < 2; ++i)
    {
        SpellRowStorage spellStorage;
        SpellEntry const& spell = SpellRow(spellStorage, ids[i]);
        float chance = 12.5f;
        CritChanceContext ctx(other, victim, spell, SPELL_DIRECT_DAMAGE, chance);
        CHECK(game.Dispatch<CritChanceHook>(ids[i], ctx).IsContinue());
        CHECK(chance == 12.5f);
    }
}
