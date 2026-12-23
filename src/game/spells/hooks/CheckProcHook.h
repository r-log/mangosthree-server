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

#ifndef MANGOSSERVER_SPELLS_HOOKS_CHECKPROCHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_CHECKPROCHOOK_H

#include "SeamOwner.h"
#include "AuraHandle.h"
#include "HookKeys.h"

struct SpellEntry;
class Unit;

/**
 * @file CheckProcHook.h
 * @brief The CheckProc hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// CheckProc's context. Value: bool.
struct CheckProcContext
{
    CheckProcContext(Unit const& ownerUnit, Unit const* victimUnit, SpellEntry const& spellEntry,
                     AuraHandle const& holder, SpellEntry const* triggeringSpell, uint32 flags, uint32 extraFlags,
                     uint32 eventDamage, uint32 eventAbsorbed = 0)
        : owner(ownerUnit), victim(victimUnit), spell(spellEntry), aura(holder), procSpell(triggeringSpell),
          procFlag(flags), procEx(extraFlags), damage(eventDamage), absorbed(eventAbsorbed)
    {
        AssertSpellSeamOwner(owner);
    }

    Unit const& owner;                              ///< the unit that holds the aura
    Unit const* victim;                             ///< the other unit of the event; NULL when there is none
    SpellEntry const& spell;                        ///< the aura's spell
    AuraHandle aura;                                ///< the aura's holder
    SpellEntry const* procSpell;                    ///< the spell of the event; NULL for a melee event
    uint32 procFlag;                                ///< the event's PROC_FLAG_* mask
    uint32 procEx;                                  ///< the event's PROC_EX_* mask
    uint32 damage;                                  ///< the event's damage or heal
    uint32 absorbed;                                ///< the part of the event's hit the victim's absorbs took
};

/// `UnitAuras::ProcDamageAndSpellFor`, after the event accepted a holder. Return(false) drops the holder from the proc;
/// Return(true) keeps it and lets the effects of a holder with no proc row skip their class-mask and hit-kind checks.
struct CheckProcHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_CHECK_PROC;
    typedef bool Value;
    typedef CheckProcContext Context;
};

#endif
