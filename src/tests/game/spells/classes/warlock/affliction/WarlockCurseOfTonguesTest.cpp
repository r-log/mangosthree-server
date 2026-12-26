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

/// Tests of the leaves of the warlock's curse of tongues (affliction/CurseOfTongues.cpp).

#include "support/TestHarness.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

namespace
{
    uint32 const FAERIE_FIRE = 91565;    // the debuff Faerie Fire puts on
}

TEST(WarlockLifeTapCurses_CurseOfTonguesIsOutOfTheLimitOnlyGroupAndTheOtherFamilyRulesStand)
{
    SpecificRow const rows[] =
    {
        { CURSE_OF_TONGUES, OPTIONS_TONGUES,      CATEGORIES_CURSE, SPELL_CURSE },
        { FAERIE_FIRE,      OPTIONS_FAERIE_FIRE,  CATEGORIES_NONE,  SPELL_NORMAL },
    };
    StoreRows(rows, 2);

    // Tongues is in no diminishing group, so no cut of the engine's reaches it and its time on a player is its row's.
    SpellEntry const* tongues = sSpellStore.LookupEntry(CURSE_OF_TONGUES);
    CHECK(tongues != NULL);
    CHECK_EQ(int(GetDiminishingReturnsGroupForSpell(tongues, false)), int(DIMINISHING_NONE));
    CHECK_EQ(int(GetDiminishingReturnsGroupForSpell(tongues, true)), int(DIMINISHING_NONE));
    CHECK_EQ(GetDiminishingReturnsLimitDuration(DIMINISHING_NONE, tongues), int32(0));

    // The other limit-only rules stand: Faerie Fire is in the group and keeps its 40 s on a player.
    SpellEntry const* faerieFire = sSpellStore.LookupEntry(FAERIE_FIRE);
    CHECK(faerieFire != NULL);
    CHECK_EQ(int(GetDiminishingReturnsGroupForSpell(faerieFire, false)), int(DIMINISHING_LIMITONLY));
    CHECK_EQ(GetDiminishingReturnsLimitDuration(DIMINISHING_LIMITONLY, faerieFire), int32(40000));
    ForgetRowsForLifeTapCurses();
}
