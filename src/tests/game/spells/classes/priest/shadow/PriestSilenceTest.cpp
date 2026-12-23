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

/// Tests of priest/shadow/Silence.cpp: the interrupt Silence gives a target that is no player, and the row's casts of
/// nothing before the add or with no caster. The scripts run on bare Creatures (update fields allocated; no world,
/// map, template or AI). The cast of the interrupt needs a map: scenario 1243 records it in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/shadow/Silence.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

using namespace PriestTests;

TEST(PriestShadowControl_SilenceInterruptsEveryTypeOfUnitButAPlayer)
{
    CHECK(!Priest::SilenceInterrupts(TYPEID_PLAYER));
    CHECK(Priest::SilenceInterrupts(TYPEID_UNIT));
    CHECK(Priest::SilenceInterrupts(TYPEID_GAMEOBJECT));
    CHECK(Priest::SilenceInterrupts(TYPEID_DYNAMICOBJECT));
    CHECK(Priest::SilenceInterrupts(TYPEID_CORPSE));
}

TEST(PriestShadowControl_SilencesRowCastsNothingBeforeTheAddOrWithNoCaster)
{
    SpellHandlerRegistry registry;
    Priest::RegisterSilence(registry);
    SpellRowStorage row;
    HolderStorage storage;
    BareCreature target;
    BareCreature priest;

    // The call before the add and an apply whose caster cannot be found are Continue and cast nothing: a cast would
    // need the spell store and a map.
    AuraApplyContext before(target, &priest, SpellRow(row, SILENCE), AuraHandle(EmptyHolder(storage)), false);
    CHECK(registry.Dispatch<AuraApplyHook>(SILENCE, before).IsContinue());
    AuraApplyContext noCaster(target, NULL, SpellRow(row, SILENCE), AuraHandle(EmptyHolder(storage)), true);
    CHECK(registry.Dispatch<AuraApplyHook>(SILENCE, noCaster).IsContinue());

    // A player target gets none either, whoever casts and at either call.
    BareCreature player;
    player.SetType(TYPEID_PLAYER);
    AuraApplyContext onPlayer(player, &priest, SpellRow(row, SILENCE), AuraHandle(EmptyHolder(storage)), true);
    CHECK(registry.Dispatch<AuraApplyHook>(SILENCE, onPlayer).IsContinue());
    AuraApplyContext onPlayerBefore(player, &priest, SpellRow(row, SILENCE), AuraHandle(EmptyHolder(storage)), false);
    CHECK(registry.Dispatch<AuraApplyHook>(SILENCE, onPlayerBefore).IsContinue());
}
