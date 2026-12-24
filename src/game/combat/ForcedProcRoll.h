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

#ifndef MANGOSSERVER_COMBAT_FORCEDPROCROLL_H
#define MANGOSSERVER_COMBAT_FORCEDPROCROLL_H

#include "Utilities/ObjectGuid.h"

#include <cstdint>

/**
 * @file ForcedProcRoll.h
 * @brief The seam through which a test fixture forces the outcome of one proc chance roll.
 *
 * A proc's chance (UnitAuras::IsTriggeredAtSpellProcEvent, the class scripts that roll a chance of their own and a
 * weapon enchantment's combat spell in Player::CastItemCombatSpell) asks
 * Combat::ProcChanceLands before it draws. No source is set in the running server, so the answer is the draw itself;
 * only the harness's staged warrior calls Combat::SetForcedProcSource. A chance of 100 or more always lands and a chance
 * of 0 or less never does, and neither asks the source, so a sure proc never spends an answer armed for a later roll.
 */

namespace Combat
{
    /// A source of forced proc rolls: answers true and sets `lands` for the roll of the aura `auraSpellId` held by
    /// `owner`, false to let the roll draw.
    typedef bool (*ForcedProcSource)(ObjectGuid owner, std::uint32_t auraSpellId, bool& lands);

    /// Sets the source every proc roll asks; a null pointer (the start-up state) leaves every roll to its own draw.
    void SetForcedProcSource(ForcedProcSource source);

    /// Whether the proc of the aura `auraSpellId` held by `owner` lands at `chance` percent: true for 100 or more and
    /// false for 0 or less without asking (each still takes its draw, so the random stream is the one it was); else the
    /// source's answer when it gives one; else the draw (roll_chance_f).
    bool ProcChanceLands(ObjectGuid owner, std::uint32_t auraSpellId, float chance);
}

#endif
