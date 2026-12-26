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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_ITEMSPELLS_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_ITEMSPELLS_H

#include "entities/unit/UnitDefines.h"
#include "spells/classes/deathknight/DeathKnight.h"

struct AfterHitContext;
struct OnProcContext;

/**
 * @file ItemSpells.h
 * @brief The death knight's item set bonuses with a script.
 *
 * 70656, the melee four piece bonus of tier 10: "Whenever all your runes are on cooldown, you gain 3% increased damage"
 * (70657). The script follows that text: any ability the client's proc flags let through, with no rune ready. The
 * effect's class mask is not asked; the client's chance stays.
 *
 * Tier 12, two pieces: Horn of Winter starts 98971 (the world row of 98970), whose tick casts 99055, the runic power.
 * 98971 ends when 98970 comes off.
 * Tier 12, four pieces (98996): a share of each landed hand of Obliterate and of both parts of Scourge Strike (the
 * weapon hit and the Shadow hit) again as Fire (99000), which the target's magic debuffs and resilience do not raise or
 * cut again (resilience: assumed).
 * Tier 13, two pieces (105609): Rime may give two charges of Freezing Fog, and Sudden Doom two of its buff
 * (unholy/SuddenDoom.cpp). Four pieces (105646): Runic Empowerment and Runic Corruption may give Runic Mastery.
 */

namespace DeathKnight
{
    /// Registers the rows of this file's set bonuses; answers 10, the rows registered.
    uint32 RegisterItemSpells(SpellHandlerRegistry& registry);

    /// The Fire damage of tier 12's four pieces for a hit of `damage`: `percent` of it, the fraction dropped.
    int32 FlamingTormentPoints(uint32 damage, int32 percent);

    /// Casts Flaming Torment for the hit of `ctx` when its death knight holds tier 12's four pieces and the target
    /// lives.
    void CastFlamingTorment(AfterHitContext& ctx);

    /// The charges a new Freezing Fog or Sudden Doom holds with tier 13's two pieces: two when the roll `lands`, else
    /// one.
    uint32 FreeCastCharges(bool lands);

    /// Tier 13's two pieces: casts `buff` on the holder, then sets its charges by the roll of 105609's value at effect
    /// `chance`, also over charges an earlier proc left (assumed). Answers SPELL_AURA_PROC_OK.
    SpellAuraProcResult GiveFreeCast(OnProcContext& ctx, uint32 buff, SpellEffectIndex chance);

    /// The chance of Runic Mastery for one Runic Empowerment proc: `corruptionChance` when Runic Corruption answered it
    /// (`quickened`), `readyChance` when it `readied` a rune, else 0, and then nothing is rolled.
    int32 RunicMasteryChance(bool quickened, bool readied, int32 readyChance, int32 corruptionChance);

    /// Tier 13's four pieces, at the end of a Runic Empowerment proc: rolls the chance above and casts Runic Mastery on
    /// the death knight. Nothing without the set aura.
    void GrantRunicMastery(OnProcContext& ctx, bool quickened, bool readied);

    uint32 const TIER_10_MELEE_4P = 70656;
    uint32 const TIER_12_2P = 98970;
    uint32 const TIER_12_2P_TICK = 98971;           ///< Smoldering Rune, the periodic dummy
    uint32 const TIER_12_2P_POWER = 99055;          ///< Smoldering Rune, the runic power of one tick
    uint32 const TIER_12_DPS_4P = 98996;
    uint32 const FLAMING_TORMENT = 99000;
    uint32 const TIER_13_DPS_2P = 105609;
    uint32 const TIER_13_DPS_4P = 105646;
    uint32 const RUNIC_MASTERY = 105647;
}

#endif
