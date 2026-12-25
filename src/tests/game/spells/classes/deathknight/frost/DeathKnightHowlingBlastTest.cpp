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

/// Tests of deathknight/frost/HowlingBlast.cpp: the row it registers, in the game's table and the golden too, and
/// the PreHit context's scale, which the row's body calls. The body needs a cast; the death knight's scenarios judge
/// it.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/frost/HowlingBlast.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/PreHitHook.h"
#include "data/dbc/DBCStructure.h"
#include "entities/creature/Creature.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightHowlingBlast_TheFileHoldsItsRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterHowlingBlast(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PreHitHook>(49184) != NULL);
    CHECK(game.Find<PreHitHook>(49184) == registry.Find<PreHitHook>(49184));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), uint32(49184))));
}

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI.
    class UnplacedCreature : public Creature
    {
        public:
            UnplacedCreature()
            {
                _InitValues();
            }

            ~UnplacedCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    // Zeroed storage for a Spell.dbc row the context only refers to.
    struct UnreadSpellRow
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };
}

TEST(DeathKnightHowlingBlast_TheHitsScaleMultipliesTheMultiplierItIsGiven)
{
    UnplacedCreature caster;
    UnplacedCreature target;
    UnreadSpellRow row = {};
    SpellEntry const& spell = *reinterpret_cast<SpellEntry const*>(row.bytes);

    float multiplier = 1.0f;
    PreHitContext hit(caster, target, spell, NULL, NULL, 0, &caster, &multiplier);
    CHECK(hit.castTarget == &caster);
    hit.ScaleHit(0.5f);
    CHECK(multiplier == 0.5f);
    hit.ScaleHit(0.5f);
    CHECK(multiplier == 0.25f);

    // A context built without the multiplier and the cast's target scales nothing.
    PreHitContext bare(caster, target, spell, NULL);
    CHECK(bare.castTarget == NULL);
    bare.ScaleHit(0.5f);
    CHECK(multiplier == 0.25f);
}
