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

/// Tests of the leaves of the warlock's mana feed (demonology/ManaFeed.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "Auth/BigNumber.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "session/WorldSession.h"
#include "entities/creature/Pet.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/ObjectGuid.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/warlock/demonology/ManaFeed.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstdint>

using namespace WarlockTests;

namespace
{
    uint32 const FELGUARD_ENTRY = 17252;

    uint32 const FELHUNTER_ENTRY = 417;

    uint32 const SUCCUBUS_ENTRY = 1863;

    // The guid parts of the units the tests stand a warlock, a demon and a victim up as.
    uint32 const WARLOCK_LOW_PROC_TALENTS = 600071;

    uint32 const DEMON_COUNTER_PROC_TALENTS = 600072;

    // A player of the class `classId` and the low guid `guidLow`; once it arrives it is flagged in world and registered, so
    // that a guid lookup finds it, until it leaves.
    class BarePlayerLeavingAuras : public Player
    {
        public:
            BarePlayerLeavingAuras(WorldSession& session, uint32 guidLow, uint8 classId) : Player(&session), m_arrived(false)
            {
                Object::_Create(guidLow, 0, HIGHGUID_PLAYER);
                SetByteValue(UNIT_FIELD_BYTES_0, 1, classId);
            }

            ~BarePlayerLeavingAuras()
            {
                Leave();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            void Arrive()
            {
                Object::AddToWorld();
                sPlayerRegistry.Add(this);
                m_arrived = true;
            }

            void Leave()
            {
                if (m_arrived)
                {
                    sPlayerRegistry.Remove(this);
                    Object::RemoveFromWorld();
                    m_arrived = false;
                }
            }

        private:
            bool m_arrived;
    };

    // Mana Feed's row for a demon `demon` and an event of `procEx` at effect `index`; the outcome the game's table answers.
    SpellAuraProcResult ManaFeedProc(BareCreature& demon, SpellEffectIndex index, uint32 procEx)
    {
        BareCreature victim;
        victim.Be(CAMEL_ENTRY, VICTIM_COUNTER_PROC_TALENTS);
        SpellRowStorage auraRow;
        SpellRowStorage procRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(demon, &victim, SpellRow(auraRow, MANA_FEED_PASSIVE), index, AuraHandle(holder),
                          &SpellRow(procRow, 30213), PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, procEx, 9000, 0, ObjectGuid(), 0,
                          NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome =
            SpellHandlerRegistry::Game().Dispatch<OnProcHook>(MANA_FEED_PASSIVE, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }
}

TEST(WarlockProcTalents_ManaFeedGivesFourTimesThePercentForAFelguardAndAFelhunter)
{
    CHECK_EQ(Warlock::ManaFeedMultiplier(FELGUARD_ENTRY), 4);
    CHECK_EQ(Warlock::ManaFeedMultiplier(FELHUNTER_ENTRY), 4);
    CHECK_EQ(Warlock::ManaFeedMultiplier(IMP_ENTRY), 1);
    CHECK_EQ(Warlock::ManaFeedMultiplier(VOIDWALKER_ENTRY), 1);
    CHECK_EQ(Warlock::ManaFeedMultiplier(SUCCUBUS_ENTRY), 1);
    CHECK_EQ(Warlock::ManaFeedMultiplier(0), 1);
    CHECK_EQ(Warlock::ManaFeedMultiplier(CAMEL_ENTRY), 1);
}

TEST(WarlockProcTalents_ManaFeedsPointsAreThePercentTimesTheMultiplierAtMostAWholeBar)
{
    // The second rank's 4 for a Felguard: 16; the first rank's 2: 8; an Imp's, Voidwalker's or Succubus' one-fold.
    CHECK_EQ(Warlock::ManaFeedPoints(4, 4), 16);
    CHECK_EQ(Warlock::ManaFeedPoints(2, 4), 8);
    CHECK_EQ(Warlock::ManaFeedPoints(4, 1), 4);
    CHECK_EQ(Warlock::ManaFeedPoints(2, 1), 2);
    // No talent, no multiplier: nothing.
    CHECK_EQ(Warlock::ManaFeedPoints(0, 4), 0);
    CHECK_EQ(Warlock::ManaFeedPoints(-2, 4), 0);
    CHECK_EQ(Warlock::ManaFeedPoints(4, 0), 0);
    CHECK_EQ(Warlock::ManaFeedPoints(4, -1), 0);
    // A whole bar at most.
    CHECK_EQ(Warlock::ManaFeedPoints(25, 4), 100);
    CHECK_EQ(Warlock::ManaFeedPoints(26, 4), 100);
    CHECK_EQ(Warlock::ManaFeedPoints(INT32_MAX, INT32_MAX), 100);
}

TEST(WarlockProcTalents_ManaFeedTakesTheCriticalHitOfTheOnlyEffect)
{
    CHECK(Warlock::ManaFeedTakes(EFFECT_INDEX_0, PROC_EX_CRITICAL_HIT));
    CHECK(!Warlock::ManaFeedTakes(EFFECT_INDEX_0, PROC_EX_NORMAL_HIT));
    CHECK(!Warlock::ManaFeedTakes(EFFECT_INDEX_0, PROC_EX_CAST_END));
    CHECK(!Warlock::ManaFeedTakes(EFFECT_INDEX_0, 0));
    CHECK(!Warlock::ManaFeedTakes(EFFECT_INDEX_1, PROC_EX_CRITICAL_HIT));
    CHECK(!Warlock::ManaFeedTakes(EFFECT_INDEX_2, PROC_EX_CRITICAL_HIT));
}

TEST(WarlockProcTalents_ManaFeedsRowCastsNothingForADemonWithoutAWarlockOwnerWhoHoldsTheTalent)
{
    WorldSession warlockSession(1, "manafeed", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    BarePlayerLeavingAuras warlock(warlockSession, WARLOCK_LOW_PROC_TALENTS, CLASS_WARLOCK);
    warlock.Arrive();

    // A demon with no owner: its critical hit casts nothing.
    BareCreature wild;
    wild.Be(FELGUARD_ENTRY, DEMON_COUNTER_PROC_TALENTS);
    CHECK_EQ(int(ManaFeedProc(wild, EFFECT_INDEX_0, PROC_EX_CRITICAL_HIT)), int(SPELL_AURA_PROC_CANT_TRIGGER));

    // A demon whose owner is not found.
    BareCreature lost;
    lost.Be(FELGUARD_ENTRY, DEMON_COUNTER_PROC_TALENTS + 1);
    lost.BeOwnedBy(ObjectGuid(HIGHGUID_UNIT, CAMEL_ENTRY, VICTIM_COUNTER_PROC_TALENTS + 5));
    CHECK_EQ(int(ManaFeedProc(lost, EFFECT_INDEX_0, PROC_EX_CRITICAL_HIT)), int(SPELL_AURA_PROC_CANT_TRIGGER));

    // A demon of a warlock who holds no Mana Feed: the percent is 0, so the gift is 0 points and nothing is cast. The row
    // refuses, too, the effects and the events that are no critical hit, with the talent or without it.
    BareCreature demon;
    demon.Be(FELGUARD_ENTRY, DEMON_COUNTER_PROC_TALENTS + 2);
    demon.BeOwnedBy(warlock.GetObjectGuid());
    CHECK_EQ(int(ManaFeedProc(demon, EFFECT_INDEX_0, PROC_EX_CRITICAL_HIT)), int(SPELL_AURA_PROC_CANT_TRIGGER));
    CHECK_EQ(int(ManaFeedProc(demon, EFFECT_INDEX_0, PROC_EX_NORMAL_HIT)), int(SPELL_AURA_PROC_CANT_TRIGGER));
    CHECK_EQ(int(ManaFeedProc(demon, EFFECT_INDEX_1, PROC_EX_CRITICAL_HIT)), int(SPELL_AURA_PROC_CANT_TRIGGER));
}
