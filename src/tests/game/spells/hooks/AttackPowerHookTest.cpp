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

/// Tests of the AttackPower hook (spells/hooks/AttackPowerHook.h): its key, a row's run for the spell it is keyed by
/// and the game's one row. Scenarios 2379 and 2380 record the hook in play.

#include "support/TestHarness.h"
#include "spells/hooks/AttackPowerHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/HookKeys.h"
#include "spells/hooks/Register.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/creature/Creature.h"

namespace
{
    // A test-only spell; no client spell holds this id.
    uint32 const ROW_SPELL = 9427011;

    uint32 s_calls = 0;

    SpellHandler<AttackPowerHook>::Outcome DoublingRow(AttackPowerContext& ctx)
    {
        ++s_calls;
        ctx.factor *= 2.0f;
        return SpellHandler<AttackPowerHook>::Outcome::Continue();
    }
}

TEST(AttackPowerHook_TheKeyIsTheNextAfterDamageTakens)
{
    CHECK_EQ(uint32(SPELL_SCRIPT_HOOK_ATTACK_POWER), uint32(121));
    CHECK_EQ(AttackPowerHook::Key, uint32(SPELL_SCRIPT_HOOK_ATTACK_POWER));
    CHECK_EQ(AttackPowerHook::Key, DamageTakenHook::Key + 1);
}

TEST(AttackPowerHook_ARowIsAskedOnceForItsSpellAndNotForAnother)
{
    SpellHandlerRegistry registry;
    CHECK(RegisterScript<AttackPowerHook>(registry, ROW_SPELL, &DoublingRow));
    Creature unit;
    float factor = 1.0f;
    AttackPowerContext context(unit, factor);
    s_calls = 0;
    registry.Dispatch<AttackPowerHook>(ROW_SPELL + 1, context);
    CHECK_EQ(s_calls, uint32(0));
    CHECK(factor == 1.0f);
    registry.Dispatch<AttackPowerHook>(ROW_SPELL, context);
    CHECK_EQ(s_calls, uint32(1));
    CHECK(factor == 2.0f);
}

TEST(AttackPowerHook_TheGameHoldsOneRowForCatForm)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK_EQ(game.CountAt(AttackPowerHook::Key), std::size_t(1));
    CHECK(game.Find<AttackPowerHook>(768) != NULL);
}
