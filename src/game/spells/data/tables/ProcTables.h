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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_PROCTABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_PROCTABLES_H

#include "Platform/Define.h"

/**
 * @file ProcTables.h
 * @brief What starts procs and what a proc casts: the triggered casts that start procs and the spells a proc casts for
 *        the rank of its aura.
 */

/// Whether a cast of `spellId` that an aura triggered still starts procs as a cast of the unit it is cast for does:
/// the procs of that unit and of the units it hits. Ice Shards' Chilled (12484, 12485), Molten Armor's hit (34913),
/// Living Bomb's explosion (44461), Divine Touch's heal (63544), Piercing Chill's chill (83154) and the shaman's
/// overload copies of Lightning Bolt (45284) and Chain Lightning (45297), and the warrior's Bladestorm whirlwind
/// (50622), which Bladestorm's aura casts each second, and the paladin's five self heals the talents Enlightened
/// Judgements (87188, 87189) and Protector of the Innocent (94286, 94288, 94289) cast, and Fury Swipes' strike (80861)
/// and the rogue's Main Gauche strike (86392).
bool TriggeredCastStartsProcs(uint32 spellId);

/// Whether a cast of `castSpellId` that an aura triggered starts the procs of an aura whose Ex3 attributes are
/// `auraAttributesEx3`. Every aura answers for a cast TriggeredCastStartsProcs admits, except that Molten Armor's hit,
/// Ice Shards' Chilled, Piercing Chill's chill, Fury Swipes' strike and the paladin's five self heals start only the
/// auras that can proc from procs (SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS), at their hits and at their cast ends alike.
bool TriggeredCastStartsProcsOf(uint32 castSpellId, uint32 auraAttributesEx3);

/// The spells a proc casts for the rank of the aura or of the spell that procs it; 0 for a spell the table does not hold.
uint32 GetArcanePotencyProcSpell(uint32 rankSpellId);
uint32 GetBlessedRecoveryProcSpell(uint32 rankSpellId);

/// The hidden Arcane Potency aura that carries a buff's crit to Arcane Missiles' missiles and Blizzard's ticks:
/// 33421 for 57529, 33713 for 57531; 0 for any other spell.
uint32 GetArcanePotencyHiddenAura(uint32 buffSpellId);

namespace Spells
{
    /// Whether a cast of `spellId` that an aura triggered, or that an item cast, starts procs as a cast of the unit does
    /// though its own flags say it cannot: Arcane Missiles' ticks and Blizzard's, Clearcasting's triggers and Replenish
    /// Mana from a mana gem, and the priest's Mind Flay (15407), Pain and Suffering (47581), Penance's bolts and Holy
    /// Word: Serenity, with the creatures' Mind Flays, Mind Sears and beams (not the player's Mind Sear tick, 49821),
    /// and the hunter's Concussive Shot, Ice Trap, Explosive Trap, Rapid Killing, Snake Trap and Trap Launcher, with the
    /// creatures' traps.
    /// Not TriggeredCastStartsProcs, which is read only for casts that carry no item.
    bool TriggeredOrItemCastStartsProcs(uint32 spellId);

    /// Whether the hit of `spellId`, cast by an aura and so starting no procs of its caster, still starts those of the
    /// unit it strikes: it is damage like any other to it and ends what damage breaks. Shadowy Apparition's hit (87532):
    /// only patch 7.1.5 (January 2017) made it stop breaking Polymorph and its like.
    bool HitStartsTargetProcs(uint32 spellId);

    /// Whether `spellId` is a share of a hit that started its own procs, or a side effect of another spell's hit
    /// (Replenishment), cast with no aura as its trigger: it starts none, at its hits or as it ends.
    bool CastStartsNoProcs(uint32 spellId);

    /// Whether `spellId` is what a hunter's trap does when it goes off (PROC_FLAG_ON_TRAP_ACTIVATION): Freezing, Ice,
    /// Explosive and Snake Trap's, with the creatures' copies. Not Immolation Trap's (13797).
    bool IsTrapActivation(uint32 spellId);
}

#endif
