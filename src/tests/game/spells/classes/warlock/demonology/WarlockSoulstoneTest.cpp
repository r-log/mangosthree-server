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

/// Tests of the leaves of the warlock's soulstone (demonology/Soulstone.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "session/WorldSession.h"
#include "spells/SpellCooldownMgr.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "spells/classes/warlock/demonology/Soulstone.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <list>

using namespace WarlockTests;

namespace
{
    // The effect the select-targets row reads, as the client's data holds it: Soulstone Resurrection's resurrect effect
    // at target mode 121.
    void StoreEffects()
    {
        static SpellEffectEntry resurrect;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;

        resurrect = SpellEffectEntry();
        resurrect.SpellID = RESURRECTION;
        resurrect.EffectIndex = EFFECT_INDEX_0;
        resurrect.Effect = SPELL_EFFECT_RESURRECT;
        resurrect.EffectBasePoints = 30;
        resurrect.ImplicitTarget_0 = TARGET_121;
        AddSpellEffectEntry(&resurrect);
    }
}

TEST(WarlockSoulstoneRebirth_ASoulstoneResurrectsATargetThatIsDeadAndNoOtherOne)
{
    CHECK(Warlock::SoulstoneResurrects(false));
    CHECK(!Warlock::SoulstoneResurrects(true));
}

TEST(WarlockSoulstoneRebirth_ASoulstoneCastOnALiveUnitOrOnNoneCastsNothing)
{
    BareCreature warlock;
    BareCreature live;
    SpellRowStorage row;

    // A live target: the stone the cast put on him is the engine's, and the row casts nothing at him.
    AfterCastContext aimedAtLive(warlock, SpellRow(row, SOULSTONE_RESURRECTION), 0, &live, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterCastHook>(SOULSTONE_RESURRECTION, aimedAtLive).IsContinue());
    CHECK(live.Auras().GetSpellAuraHolderMap().empty());

    // A cast whose target the engine can no longer find: nothing is cast.
    AfterCastContext aimedAtNone(warlock, SpellRow(row, SOULSTONE_RESURRECTION), 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterCastHook>(SOULSTONE_RESURRECTION, aimedAtNone).IsContinue());
    CHECK(warlock.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarlockSoulstoneRebirth_TheResurrectionsTargetListIsTheCastsOwnTarget)
{
    StoreEffects();
    BareCreature warlock;
    BareCreature friendUnit;
    BareCreature stranger;
    SpellRowStorage row;
    SpellEntry const& spell = SpellRow(row, RESURRECTION);

    // The resurrect effect's list, which the engine's mode 121 filled with nobody (or with whatever a unit left in it),
    // is the cast's unit target alone, and the list is final: Return().
    std::list<Unit*> targets;
    targets.push_back(&stranger);
    uint32 maxTargets = 0;
    SelectTargetsContext aimed(warlock, spell, EFFECT_INDEX_0, TARGET_121, targets, maxTargets, &friendUnit);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(RESURRECTION, aimed).IsReturn());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(targets.front() == &friendUnit);

    // A cast with no unit target has none to resurrect: the list is empty, and still final.
    targets.clear();
    SelectTargetsContext unaimed(warlock, spell, EFFECT_INDEX_0, TARGET_121, targets, maxTargets, NULL);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(RESURRECTION, unaimed).IsReturn());
    CHECK(targets.empty());

    // An effect the spell does not have keeps its list, and the row lets the engine go on.
    targets.push_back(&stranger);
    SelectTargetsContext absent(warlock, spell, EFFECT_INDEX_1, TARGET_121, targets, maxTargets, &friendUnit);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(RESURRECTION, absent).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(targets.front() == &stranger);
}
