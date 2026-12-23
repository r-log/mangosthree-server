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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_ARMSSHARED_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_ARMSSHARED_H

#include "data/dbc/DBCStructure.h"
#include "spells/classes/warrior/Warrior.h"
#include "spells/hooks/AuraHandle.h"
#include "Time/GameTime.h"

/**
 * @file ArmsShared.h
 * @brief What the warrior's mechanic files share, header only: FirstProcOfCast (SweepingStrikes.cpp; Bladestorm's
 * tick copy uses it too) and its rule FirstOfCast.
 *
 * A cast that hits several targets procs a holder once for each target it hits, all in one server update. A row that
 * must act once for the cast (Sweeping Strikes copies the first target's hit, once) asks FirstProcOfCast, which keeps
 * the last spell and the server update that proc came in, in two script words of the holder. A cast is keyed by its
 * spell (CastKeyOf: Whirlwind's off-hand hit 44949, which 1680's effect 2 triggers in the same cast, is keyed as 1680, so
 * a dual-wield Whirlwind copies once). Two casts of one spell in one server update share a key and copy once: the
 * Retaliation case, where two attackers' 20240 hits land in one update. Meat Cleaver counts each hand's pass of
 * Whirlwind and keeps its own rule (fury/MeatCleaver.cpp, MeatCleaverFirstOfPass). Only the warrior's files and tests
 * include this header.
 */

namespace Warrior
{
    /// The key a proc's spell counts under in FirstOfCast: 1680 for Whirlwind's off-hand hit (44949, triggered by 1680's
    /// effect 2 in the same cast), the spell itself for any other; 0 for a white swing.
    inline uint32 CastKeyOf(uint32 spellId)
    {
        return spellId == 44949 ? 1680 : spellId;
    }

    /// The rule of FirstProcOfCast on the two words: true for a white swing (`spellId` 0, which keeps nothing), and for
    /// a spell that is not the one `lastSpell` holds in the server update `lastUpdate` holds; the words then hold this
    /// spell and `update`.
    inline bool FirstOfCast(int32& lastSpell, int32& lastUpdate, uint32 spellId, int32 update)
    {
        if (!spellId)
        {
            return true;
        }
        bool const later = lastSpell == int32(spellId) && lastUpdate == update;
        lastSpell = int32(spellId);
        lastUpdate = update;
        return !later;
    }

    /// Whether this proc is the first one of its cast: a white swing (no spell) always is; the same spell (by CastKeyOf)
    /// in the same server update (GameTime::GetGameTimeMS) is a later target of the same cast. The holder's script words
    /// `spellWord` and `updateWord` keep the last proc spell and its update.
    inline bool FirstProcOfCast(AuraHandle& aura, SpellEntry const* procSpell, SpellEffectIndex spellWord, SpellEffectIndex updateWord)
    {
        return FirstOfCast(aura.ScriptWord(spellWord), aura.ScriptWord(updateWord), procSpell ? CastKeyOf(procSpell->ID) : 0,
                           int32(GameTime::GetGameTimeMS()));
    }
}

#endif
