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

/// Tests of Safeguard (46945 and 46949, whose procs 46946 and 46947 cut the damage the friend of an Intervene takes):
/// the rows are the world database's (DB-WR6's rows on Intervene's mask), so the class scripts hold no row for the
/// talent or its buffs, in the game's table and the golden; Intervene's cast is a positive spell with no damage class,
/// and the flag its hit on the friend carries is the successful-positive-spell one, 0x4000, which a proc row with a
/// mask takes. A Spell cannot be made in this binary (the store holds no spell), so scenario 1976 records the buff, its
/// duration and its amount on the friend; the flag's value is read here.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/Intervene.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"

#include <cstddef>
#include <utility>

TEST(WarriorSafeguard_TheTalentAndItsBuffsHoldNoClassScriptRow)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 46945u, 46949u, 46946u, 46947u })
    {
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
        CHECK(game.Find<CheckProcHook>(spellId) == NULL);
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
        CHECK(game.Find<DamageTakenHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spellId)));
    }
}

TEST(WarriorSafeguard_PinTheSuccessfulPositiveSpellFlagIsTheValueOfTheProcRowsMask)
{
    // A pin of the constant only; scenario 1976 proves the proc itself. Intervene (3411: defence type 0, positive)
    // takes the default branch of the target list's flag choice
    // (SpellTargetList.cpp: IsPositiveSpell -> PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL for the attacker)
    CHECK_EQ(uint32(PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL), uint32(0x4000));
    CHECK_EQ(Warrior::INTERVENE_BUFF, uint32(3411));
}
