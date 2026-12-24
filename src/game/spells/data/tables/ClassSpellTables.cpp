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

#include "spells/data/tables/ClassSpellTables.h"
#include "spells/data/tables/TableSupport.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"

namespace
{
    constexpr SpellAnswer THREAT_OF_THASSARIAN[] =
    {
        { 45462, 66216 },   // Plague Strike
        { 45902, 66215 },   // Blood Strike
        { 49020, 66198 },   // Obliterate
        { 49143, 66196 },   // Frost Strike
        { 49998, 66188 },   // Death Strike
        { 56815, 66217 },   // Rune Strike
    };

    constexpr uint32 BLAZING_SPEED_RANKS[] =
    {
        31641,
        31642,
    };

    constexpr SpellAnswer STARFALL_STAR[] =
    {
        { 50286, 50288 },
    };

    constexpr SpellAnswer DISENGAGE[] =
    {
        { 57635, 57636 },
        { 61507, 61508 },
    };

    constexpr SpellAnswer WYVERN_STING_DOT[] =
    {
        { 19386, 24131 },
    };

    static_assert(SortedBySpellId(THREAT_OF_THASSARIAN), "Threat of Thassarian rows are sorted, each once");

    static_assert(SortedBySpellId(BLAZING_SPEED_RANKS), "Blazing Speed ranks are sorted, each once");

    static_assert(SortedBySpellId(STARFALL_STAR), "Starfall rows are sorted, each once");

    static_assert(SortedBySpellId(DISENGAGE), "Disengage rows are sorted, each once");

    static_assert(SortedBySpellId(WYVERN_STING_DOT), "Wyvern Sting rows are sorted, each once");

    /// Titan's Grip's weapon mask: the equipped item subclass of 46917 in the client data (the item subclasses 0, 1, 4,
    /// 5, 7, 8, 13 and 15: axes, maces and swords of one and of two hands, fist weapons and daggers).
    constexpr int32 TITAN_GRIP_WEAPONS = 41395;

    /// The haste spells that put a lockout on each unit they haste, and that lockout, whose holder none of the four
    /// hastes ("Cannot benefit from Time Warp or other similar effects.").
    constexpr SpellAnswer LUST_LOCKOUTS[] =
    {
        { 2825, 57724 },    // Bloodlust: Sated
        { 32182, 57723 },   // Heroism: Exhaustion
        { 80353, 80354 },   // Time Warp: Temporal Displacement
        { 90355, 95809 },   // Ancient Hysteria: Insanity
    };

    static_assert(SortedBySpellId(LUST_LOCKOUTS), "lust lockout rows are sorted, each once");
}

uint32 GetThreatOfThassarianOffHandSpell(uint32 strikeSpellId)
{
    return AnswerOf(THREAT_OF_THASSARIAN, strikeSpellId);
}

bool IsBlazingSpeedRank(uint32 spellId)
{
    return Holds(BLAZING_SPEED_RANKS, spellId);
}

bool Spells::ZeroDispelTakesNone(uint32 spellId)
{
    return spellId == 51886 || spellId == 30823 || spellId == 4987;
}

bool Spells::ItemSubclassInMask(int32 mask, uint32 itemSubclass)
{
    return itemSubclass < 32 && (uint32(mask) & (1u << itemSubclass)) != 0;
}

bool Spells::TitanGripHolds(uint32 itemSubclass)
{
    return ItemSubclassInMask(TITAN_GRIP_WEAPONS, itemSubclass);
}

uint32 LustLockoutOf(uint32 spellId)
{
    return AnswerOf(LUST_LOCKOUTS, spellId);
}

uint32 LustSpellAt(uint32 index)
{
    return index < sizeof(LUST_LOCKOUTS) / sizeof(LUST_LOCKOUTS[0]) ? LUST_LOCKOUTS[index].spellId : 0;
}

bool IsLustLockout(uint32 spellId)
{
    for (SpellAnswer const& row : LUST_LOCKOUTS)
    {
        if (row.answer == spellId)
        {
            return true;
        }
    }
    return false;
}

uint32 GetStarfallStarSpell(uint32 spellId)
{
    return AnswerOf(STARFALL_STAR, spellId);
}

uint32 GetDisengageSpell(uint32 spellId)
{
    return AnswerOf(DISENGAGE, spellId);
}

uint32 GetWyvernStingDotSpell(uint32 spellId)
{
    return AnswerOf(WYVERN_STING_DOT, spellId);
}
