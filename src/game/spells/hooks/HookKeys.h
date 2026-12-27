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

#ifndef MANGOSSERVER_SPELLS_HOOKS_HOOKKEYS_H
#define MANGOSSERVER_SPELLS_HOOKS_HOOKKEYS_H

#include "Platform/Define.h"

/**
 * @file HookKeys.h
 * @brief The key of each script hook in the spell handler registry.
 *
 * What each hook is: design/spell-script-hooks.md.
 */

/// One value per hook, never reused; the legacy sites of SpellHandlerRegistry.h use 1-85.
enum SpellScriptHook
{
    SPELL_SCRIPT_HOOK_CHECK_CAST        = 100,
    SPELL_SCRIPT_HOOK_SELECT_TARGETS    = 101,
    SPELL_SCRIPT_HOOK_EFFECT_VALUE      = 102,
    SPELL_SCRIPT_HOOK_DUMMY_EFFECT      = 103,
    SPELL_SCRIPT_HOOK_AFTER_HIT         = 104,
    SPELL_SCRIPT_HOOK_AURA_AMOUNT       = 105,
    SPELL_SCRIPT_HOOK_AURA_APPLY        = 106,
    SPELL_SCRIPT_HOOK_AURA_REMOVE       = 107,
    SPELL_SCRIPT_HOOK_PERIODIC_TICK     = 108,
    SPELL_SCRIPT_HOOK_CHECK_PROC        = 109,
    SPELL_SCRIPT_HOOK_ON_PROC           = 110,
    SPELL_SCRIPT_HOOK_DAMAGE_DONE       = 111,
    SPELL_SCRIPT_HOOK_CRIT_CHANCE       = 112,
    SPELL_SCRIPT_HOOK_DUMMY_AURA        = 113,
    SPELL_SCRIPT_HOOK_AFTER_CAST        = 114,
    SPELL_SCRIPT_HOOK_LAUNCH            = 115,
    SPELL_SCRIPT_HOOK_CAST_START        = 116,
    SPELL_SCRIPT_HOOK_PET_DEATH         = 117,
    SPELL_SCRIPT_HOOK_PRE_HIT           = 118,
    SPELL_SCRIPT_HOOK_ABSORB            = 119,
    SPELL_SCRIPT_HOOK_DAMAGE_TAKEN      = 120,
    SPELL_SCRIPT_HOOK_ATTACK_POWER      = 121,
    SPELL_SCRIPT_HOOK_POWER_AMOUNT      = 122,
    SPELL_SCRIPT_HOOK_POWER_COST        = 123,
    SPELL_SCRIPT_HOOK_AURA_EXPIRE       = 124
};

#endif
