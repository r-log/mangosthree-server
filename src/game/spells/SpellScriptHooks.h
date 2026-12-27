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

#ifndef MANGOSSERVER_SPELLS_SPELLSCRIPTHOOKS_H
#define MANGOSSERVER_SPELLS_SPELLSCRIPTHOOKS_H

#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DispelWatch.h"
#include "spells/hooks/HookKeys.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DummyAuraHook.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/PetDeathHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/AttackPowerHook.h"
#include "spells/hooks/PowerAmountHook.h"
#include "spells/hooks/PowerCostHook.h"
#include "spells/hooks/AuraExpireHook.h"

/**
 * @file SpellScriptHooks.h
 * @brief Every script hook in one include, for the dispatcher and the tests of the hook table.
 *
 * Each hook has its own header under spells/hooks/ (its context and its hook type), and so have AuraHandle,
 * DispelWatch and RegisterScript. A file that registers or dispatches a hook includes the headers of the
 * hooks it names, so that a change to one hook rebuilds the files of that hook only. What each hook is, where
 * it runs and what a body may change: design/spell-script-hooks.md.
 */

#endif
