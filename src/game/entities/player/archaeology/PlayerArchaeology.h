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

#ifndef MANGOS_H_PLAYERARCHAEOLOGY
#define MANGOS_H_PLAYERARCHAEOLOGY

#include "Platform/Define.h"
#include "ArchaeologyMgr.h"

class Player;
class SqlQueryHolder;
struct Loot;
struct ResearchCompleteFact;

/// A character's Archaeology, on the owner's side: what drives ArchaeologyMgr.
namespace PlayerArchaeology
{
    /// The character's Archaeology, made at first use.
    ArchaeologyMgr& MgrOf(Player& player);

    /// Takes the login's saved rows, then gives what the skill and level now open.
    void Load(Player& player, SqlQueryHolder* holder);

    /// Writes the rows changed since the last save, queued.
    void Save(Player& player);

    /// The skill or the level changed: fills missing projects and dig sites, or forgets them when the
    /// skill is gone, and shows them in the client's fields. Does nothing while the character loads.
    void Refresh(Player& player);

    /// What new sites and projects are chosen by, of this character now.
    ArchaeologyMgr::Choice ChoiceFor(Player const& player);

    /// Writes the current projects and dig sites into the client's fields.
    void WriteFields(Player& player);

    /// Whether the character stands inside one of its dig sites.
    bool IsAtDigSite(Player& player);

    /// A survey at a dig site: the find shows when it is near enough, for this character alone,
    /// otherwise a survey tool stands where the character does, faces the find and colours with the
    /// distance.
    void Survey(Player& player);

    /// The fragments of a shown find, with the character's bonus for them.
    void BoostFind(Player& player, Loot& loot);

    /// The loot of `guid` is taken: when it is the shown find it gives skill and experience and
    /// counts for its dig site, once.
    void FindTaken(Player& player, ObjectGuid guid);

    /// Whether the spell solves one of the character's current projects.
    bool IsCurrentProjectSpell(Player const& player, uint32 spell);

    /// SPELL_CAST_OK when the character may solve the project with what it offers.
    SpellCastResult CheckSolve(Player& player, ArchaeologyProject const& project, ResearchPayment const& payment);

    /// Takes the fragments and keystones, records the solve, gives the race its next project and tells
    /// the client. Does nothing when CheckSolve would refuse.
    void Solve(Player& player, ArchaeologyProject const& project, ResearchPayment const& payment);

    /// How many different artifacts the character has solved: of the rarity (0 common, 1 rare; -1 either)
    /// and of the race (0 any).
    uint32 CountSolved(Player const& player, int32 rarity, uint32 branch);

    /// Tells the character's client of a solve.
    void ReportSolve(Player& player, ResearchCompleteFact const& fact);

    /// A random whole number from `min` to `max`.
    uint32 Roll(uint32 min, uint32 max);
}

#endif
