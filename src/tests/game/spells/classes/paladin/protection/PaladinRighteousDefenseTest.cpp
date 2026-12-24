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

/// Tests of Righteous Defense (31789): its three rows (the cast check, the target list of effect 1 and the taunts of
/// effect 0), their place in the game's table and the golden, the attackers it takes of each count, who is in the
/// caster's raid, the refusal of a cast at himself and the emptied target list. The casts and the refusals of a friend
/// nothing attacks or outside the raid are scenario 2074.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "Auth/BigNumber.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "social/groups/Group.h"
#include "spells/classes/paladin/protection/RighteousDefense.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstddef>
#include <list>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const kRighteousDefense = 31789;

    // A player with its update fields allocated, on a session with no socket, in no world.
    class SessionPlayer : public Player
    {
        public:
            explicit SessionPlayer(WorldSession& session, uint32 guidLow) : Player(&session)
            {
                Object::_Create(guidLow, 0, HIGHGUID_PLAYER);
            }

            ~SessionPlayer()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };
}

TEST(PaladinRighteousDefense_TheThreeRowsOfTheSpellAreInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterRighteousDefense(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    for (std::pair<uint32, uint32> const& key : registry.Keys())
    {
        CHECK_EQ(key.second, kRighteousDefense);
        CHECK(SpellHandlerGolden::Holds(key));
    }
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckCastHook>(kRighteousDefense) == registry.Find<CheckCastHook>(kRighteousDefense));
    CHECK(game.Find<SelectTargetsHook>(kRighteousDefense) == registry.Find<SelectTargetsHook>(kRighteousDefense));
    CHECK(game.Find<DummyEffectHook>(kRighteousDefense) == registry.Find<DummyEffectHook>(kRighteousDefense));
}

TEST(PaladinRighteousDefense_ItTakesEveryAttackerOfThreeOrFewerAndThreeOfMore)
{
    CHECK_EQ(Paladin::RighteousDefensePicks(0), uint32(0));
    CHECK_EQ(Paladin::RighteousDefensePicks(1), uint32(1));
    CHECK_EQ(Paladin::RighteousDefensePicks(2), uint32(2));
    CHECK_EQ(Paladin::RighteousDefensePicks(3), uint32(3));
    CHECK_EQ(Paladin::RighteousDefensePicks(4), uint32(3));
}

TEST(PaladinRighteousDefense_TheCasterRaidIsHimselfAndThePlayersOfHisGroup)
{
    WorldSession casterSession(1, "caster", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    WorldSession mateSession(2, "mate", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    Group party;
    BareCreature creature;
    creature.Be(50249, 1);
    alignas(SpellEntry) unsigned char spellBytes[sizeof(SpellEntry)] = {};
    SpellEntry& spellRow = *reinterpret_cast<SpellEntry*>(spellBytes);
    spellRow.ID = kRighteousDefense;
    {
        SessionPlayer caster(casterSession, 1);
        SessionPlayer mate(mateSession, 2);
        CheckCastContext check(caster, &mate, spellRow, true);

        // Out of a group he is in his own raid, and no one else is.
        CHECK(check.InCasterRaid(caster));
        CHECK(!check.InCasterRaid(mate));
        CHECK(!check.InCasterRaid(creature));

        caster.SetGroup(&party, 0);
        mate.SetGroup(&party, 0);
        CHECK(check.InCasterRaid(mate));
        CHECK(!check.InCasterRaid(creature));

        // A caster that is no player has no raid, not even for himself.
        CheckCastContext creatureCheck(creature, &mate, spellRow, true);
        CHECK(!creatureCheck.InCasterRaid(creature));
        CHECK(!creatureCheck.InCasterRaid(mate));

        mate.SetGroup(NULL);
        CHECK(!check.InCasterRaid(mate));
        caster.SetGroup(NULL);
    }
}

TEST(PaladinRighteousDefense_ACastAtHimselfIsRefusedAndTheTriggerEffectHasNoTargets)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    BareCreature caster;
    caster.Be(50249, 1);
    alignas(SpellEntry) unsigned char spellBytes[sizeof(SpellEntry)] = {};
    SpellEntry& spellRow = *reinterpret_cast<SpellEntry*>(spellBytes);
    spellRow.ID = kRighteousDefense;

    CheckCastContext atHimself(caster, &caster, spellRow, true);
    SpellHandlerOutcome<SpellCastResult> refused = game.Dispatch<CheckCastHook>(kRighteousDefense, atHimself);
    CHECK(refused.IsReturn());
    CHECK_EQ(uint32(refused.GetValue()), uint32(SPELL_FAILED_BAD_TARGETS));

    // With no target there is no friend.
    CheckCastContext atNothing(caster, NULL, spellRow, true);
    SpellHandlerOutcome<SpellCastResult> missing = game.Dispatch<CheckCastHook>(kRighteousDefense, atNothing);
    CHECK(missing.IsReturn());
    CHECK_EQ(uint32(missing.GetValue()), uint32(SPELL_FAILED_TARGET_AFFECTING_COMBAT));

    // Effect 1 is left with no target; effect 0 keeps its own.
    std::list<Unit*> targets = { &caster };
    uint32 maxTargets = 0;
    SelectTargetsContext first(caster, spellRow, EFFECT_INDEX_0, 21, targets, maxTargets);
    CHECK(game.Dispatch<SelectTargetsHook>(kRighteousDefense, first).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
    SelectTargetsContext second(caster, spellRow, EFFECT_INDEX_1, 1, targets, maxTargets);
    CHECK(game.Dispatch<SelectTargetsHook>(kRighteousDefense, second).IsReturn());
    CHECK(targets.empty());
}
