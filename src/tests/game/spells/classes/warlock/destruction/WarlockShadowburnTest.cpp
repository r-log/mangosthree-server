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

/// Tests of the leaves of the warlock's shadowburn (destruction/Shadowburn.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/classes/warlock/destruction/Shadowburn.h"
#include "ai/CreatureAI.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>

using namespace WarlockTests;

TEST(WarlockFireTalents_TheGlyphResetsOnlyForAHitThatLeavesTheTargetAliveWhileItsOwnCooldownIsNotRunning)
{
    // The truth table: the target alive, the glyph held and its own cooldown not running, all three; any other of the eight
    // combinations does not.
    for (int combination = 0; combination < 8; ++combination)
    {
        bool const alive = (combination & 1) != 0;
        bool const glyph = (combination & 2) != 0;
        bool const onCooldown = (combination & 4) != 0;
        CHECK_EQ(Warlock::ShadowburnResets(alive, glyph, onCooldown), alive && glyph && !onCooldown);
    }
    CHECK(Warlock::ShadowburnResets(true, true, false));
    CHECK(!Warlock::ShadowburnResets(false, true, false));
    CHECK(!Warlock::ShadowburnResets(true, false, false));
    CHECK(!Warlock::ShadowburnResets(true, true, true));

    // The glyph's own cooldown: six seconds.
    CHECK_EQ(Warlock::ShadowburnGlyphCooldownMs(), uint32(6000));
}

TEST(WarlockFireTalents_ShadowburnsHitRowChangesNothingForACasterThatIsNotAPlayer)
{
    StoreHeldForFireTalents();
    {
        BareCreature warlock;
        BareCreature target;
        SpellRowStorage storage;
        SpellEntry const& spell = SpellRow(storage, SHADOWBURN);

        // With the glyph, a living target and no cooldown of his: a creature has no cooldown store and no client, so the
        // reset and the glyph's six seconds change nothing, and the glyph stays on him; nothing is cast.
        HoldTargetFirst(warlock, GLYPH_OF_SHADOWBURN);
        AfterHitContext hit(warlock, target, spell, 900, false, 0, 0, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SHADOWBURN, hit).IsContinue());
        CHECK(warlock.Auras().HasAura(GLYPH_OF_SHADOWBURN));
        CHECK_EQ(warlock.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));

        // Without the glyph, and for a heal: the same.
        BareCreature plain;
        AfterHitContext unglyphed(plain, target, spell, 900, false, 0, 0, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SHADOWBURN, unglyphed).IsContinue());
        CHECK(plain.Auras().GetSpellAuraHolderMap().empty());
        AfterHitContext heal(warlock, target, spell, 900, false, 0, 0, true);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SHADOWBURN, heal).IsContinue());
        CHECK(warlock.Auras().HasAura(GLYPH_OF_SHADOWBURN));
    }
    ForgetStoredForFireTalents();
}
