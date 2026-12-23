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

/// Tests of the leaves of the warlock's imp (pets/Imp.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/ObjectGuid.h"
#include "ai/CreatureAI.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

namespace
{
    uint32 const IMP_COUNTER = 600051;

    uint32 const OWNER_ENTRY = 600052;

    uint32 const OWNER_COUNTER = 600052;
}

TEST(WarlockImpTalents_TheImpsFireboltRowCastsNothingForAHealAHitThatDealtNothingOrAnImpWhoseOwnerIsNotFound)
{
    // A bare Imp has no world to find its owner in, so nothing is cast and the hit stands as it was dealt.
    BareCreatureLeavingAuras imp;
    imp.Be(IMP_ENTRY, IMP_COUNTER);
    imp.BeOwnedBy(ObjectGuid(HIGHGUID_UNIT, OWNER_ENTRY, OWNER_COUNTER));
    BareCreatureLeavingAuras target;
    SpellRowStorage row;
    SpellEntry const& firebolt = SpellRow(row, FIREBOLT);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    AfterHitContext hit(imp, target, firebolt, 1409, false, 0, 0, false);
    CHECK(game.Dispatch<AfterHitHook>(FIREBOLT, hit).IsContinue());
    AfterHitContext crit(imp, target, firebolt, 2813, true, 0, 0, false);
    CHECK(game.Dispatch<AfterHitHook>(FIREBOLT, crit).IsContinue());
    AfterHitContext absorbed(imp, target, firebolt, 0, false, 1409, 0, false);
    CHECK(game.Dispatch<AfterHitHook>(FIREBOLT, absorbed).IsContinue());
    AfterHitContext heal(imp, target, firebolt, 1409, false, 0, 0, true);
    CHECK(game.Dispatch<AfterHitHook>(FIREBOLT, heal).IsContinue());

    // An Imp with no owner at all: the same.
    BareCreatureLeavingAuras stray;
    AfterHitContext none(stray, target, firebolt, 1409, false, 0, 0, false);
    CHECK(game.Dispatch<AfterHitHook>(FIREBOLT, none).IsContinue());
}
