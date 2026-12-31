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

#ifndef MANGOS_H_PLAYERCLIENTFACTS
#define MANGOS_H_PLAYERCLIENTFACTS

#include "Platform/Define.h"
#include "Utilities/Errors.h"
#include "Utilities/ObjectGuid.h"
#include "data/records/WorldStates.h"

#include <functional>
#include <string>

class Group;
class Unit;

// What a player's own client is told: one fact per notice, each reported through a callback the
// session installs on the player, which builds the client's packet and sends it.

/// The player's melee swing is out of reach of its victim.
struct SwingOutOfReachFact
{
};

/// The player's melee swing faces away from its victim.
struct SwingBadFacingFact
{
};

/// The player's melee and ranged attack is cancelled.
struct CombatCancelledFact
{
};

/// The player's auto-repeat spell is cancelled; `target` is the unit the client is told about.
struct AutoRepeatCancelledFact
{
    ObjectGuid target;
};

/// The player's pet is `pet`.
struct CurrentPetFact
{
    ObjectGuid pet;
};

/// The player's pet action bar is cleared.
struct PetActionBarClearedFact
{
};

/// The player's pet `pet` is in the mode `modeFlags` (its PetModeFlags).
struct PetModeFact
{
    ObjectGuid pet;
    uint32 modeFlags;
};

/// The player's pet learned the spell `spellId`.
struct PetSpellLearnedFact
{
    uint32 spellId;
};

/// The player's pet no longer knows the spell `spellId`.
struct PetSpellRemovedFact
{
    uint32 spellId;
};

/// The player's pet could not do what it was told; `message` is the client's feedback code.
struct PetActionFeedbackFact
{
    uint8 message;
};

/// The player's pet `pet` plays the sound `talk` (its PetTalk).
struct PetTalkFact
{
    ObjectGuid pet;
    uint32 talk;
};

/// The player's pet `pet` shows the reaction `reaction` (its AiReaction).
struct PetAiReactionFact
{
    ObjectGuid pet;
    uint32 reaction;
};

/// The player's stand state is now `state`.
struct StandStateFact
{
    uint8 state = 0;
};

/// The player `killer` dealt the killing blow to `victim`; `group` is the group that tapped the
/// victim, which is told too, NULL for none.
struct PartyKillLogFact
{
    ObjectGuid killer;
    ObjectGuid victim;
    Group* group = NULL;
};

/// The player died and lost durability on its equipped items.
struct DurabilityDeathFact
{
};

/// The player's camera takes `target`'s view.
struct ViewFromFact
{
    Unit* target = NULL;
};

/// The player's camera goes back to the player's own view.
struct ViewResetFact
{
};

/// The player's client is told the action bar of `charm`, the unit the player possesses; NULL for none.
struct PossessBarFact
{
    Unit* charm = NULL;
};

/// The player is credited `honor` points for a kill; `victim` is the victim the client names (an
/// empty guid names none) and `victimRank` the victim's rank.
struct PvpCreditFact
{
    uint32 honor = 0;
    ObjectGuid victim;
    uint32 victimRank = 0;
};

/// The player completed a quest; the client is told what it gained. The fields are in wire order,
/// and the offsets are where the client's reader stores each one.
struct QuestCompleteFact
{
    uint32 bonusTalents = 0;        ///< +40: "You have gained %d talent points." when > 0
    uint32 rewSkillPoints = 0;      ///< +60: stored by the client, never read
    uint32 money = 0;               ///< +44: "Received %s." when > 0 (a signed compare)
    uint32 xp = 0;                  ///< +48: "Experience gained: %d." when != 0
    uint32 questId = 0;             ///< +32: the QuestCache key (title, reward items, turn-in sound)
    uint32 rewSkillId = 0;          ///< +56: stored by the client, never read
    bool launchGossip = false;      ///< first bit (bit 7) -> +36: the client sends CMSG_GOSSIP_HELLO to the giver
    bool useQuestReward = false;    ///< second bit (bit 6) -> +52: keep the quest frame open for the next quest's details
};

/// The player's client asks whether the spirit healer `healer` may resurrect the player.
struct SpiritHealerConfirmFact
{
    ObjectGuid healer;
};

/// The player is summoned by `summoner`, from the zone `zone`; the client declines on its own after
/// `autoDeclineMs` milliseconds.
struct SummonRequestFact
{
    ObjectGuid summoner;
    uint32 zone;
    uint32 autoDeclineMs;
};

/// The player solved an artifact: how often by now, and when first.
struct ResearchCompleteFact
{
    uint32 project;
    uint32 count;
    uint32 firstTime;
};

/// The fish the player's bobber waited for did not bite before the bobber's time ran out.
struct FishNotHookedFact
{
};

/// The creature or object `sender`, named `senderName`, whispers `text` to the player; `bossWhisper`
/// for a raid boss's whisper.
struct MonsterWhisperFact
{
    ObjectGuid sender;
    std::string senderName;
    std::string text;
    bool bossWhisper;
};

/// A notification to the player's own client: the string table entry `entry` in the client's locale.
struct NotificationFact
{
    int32 entry;
};

/// A system message to the player's own client: the string table entry `entry` in the client's
/// locale or, when `entry` is 0, `text`; one chat line per line of it.
struct SystemMessageFact
{
    int32 entry = 0;
    std::string text;
};

/// The player's client enters the zone `zoneId` and the area `areaId` of the map `mapId`; `states`
/// are the world states it shows there.
struct InitWorldStatesFact
{
    uint32 mapId = 0;
    uint32 zoneId = 0;
    uint32 areaId = 0;
    WorldStateList states;
};

/// The world state `state` the player's client shows is now `value`.
struct WorldStateUpdateFact
{
    uint32 state = 0;
    uint32 value = 0;
};

/// The client may move the unit `unit` when `allowMove` is 1, and may not when it is 0.
struct ControlUpdateFact
{
    ObjectGuid unit;
    uint8 allowMove = 0;
};

/// The client moves the unit `mover` now.
struct ActiveMoverFact
{
    ObjectGuid mover;
};

/// The client is asked to answer the time sync request `counter`.
struct TimeSyncRequestFact
{
    uint32 counter = 0;
};

typedef std::function<void(SwingOutOfReachFact const&)> SwingOutOfReachSink;
typedef std::function<void(SwingBadFacingFact const&)> SwingBadFacingSink;
typedef std::function<void(CombatCancelledFact const&)> CombatCancelledSink;
typedef std::function<void(AutoRepeatCancelledFact const&)> AutoRepeatCancelledSink;
typedef std::function<void(CurrentPetFact const&)> CurrentPetSink;
typedef std::function<void(PetActionBarClearedFact const&)> PetActionBarClearedSink;
typedef std::function<void(PetModeFact const&)> PetModeSink;
typedef std::function<void(PetSpellLearnedFact const&)> PetSpellLearnedSink;
typedef std::function<void(PetSpellRemovedFact const&)> PetSpellRemovedSink;
typedef std::function<void(PetActionFeedbackFact const&)> PetActionFeedbackSink;
typedef std::function<void(PetTalkFact const&)> PetTalkSink;
typedef std::function<void(PetAiReactionFact const&)> PetAiReactionSink;
typedef std::function<void(StandStateFact const&)> StandStateSink;
typedef std::function<void(PartyKillLogFact const&)> PartyKillLogSink;
typedef std::function<void(DurabilityDeathFact const&)> DurabilityDeathSink;
typedef std::function<void(ViewFromFact const&)> ViewFromSink;
typedef std::function<void(ViewResetFact const&)> ViewResetSink;
typedef std::function<void(PossessBarFact const&)> PossessBarSink;
typedef std::function<void(PvpCreditFact const&)> PvpCreditSink;
typedef std::function<void(QuestCompleteFact const&)> QuestCompleteSink;
typedef std::function<void(SpiritHealerConfirmFact const&)> SpiritHealerConfirmSink;
typedef std::function<void(SummonRequestFact const&)> SummonRequestSink;
typedef std::function<void(NotificationFact const&)> NotificationSink;
typedef std::function<void(FishNotHookedFact const&)> FishNotHookedSink;
typedef std::function<void(ResearchCompleteFact const&)> ResearchCompleteSink;
typedef std::function<void(MonsterWhisperFact const&)> MonsterWhisperSink;
typedef std::function<void(SystemMessageFact const&)> SystemMessageSink;
typedef std::function<void(InitWorldStatesFact const&)> InitWorldStatesSink;
typedef std::function<void(WorldStateUpdateFact const&)> WorldStateUpdateSink;
typedef std::function<void(ControlUpdateFact const&)> ControlUpdateSink;
typedef std::function<void(ActiveMoverFact const&)> ActiveMoverSink;
typedef std::function<void(TimeSyncRequestFact const&)> TimeSyncRequestSink;

/// The account security level of the player's session, read at each call. An unsigned integer:
/// the levels run from 0 to 4, and a caller comparing two of them with `<=` gets the answer the
/// comparison of the session's own values gives, since both promote to int.
typedef std::function<uint32()> SecurityLevelQuery;

/// Reports `fact` through `sink`; an empty `sink` (a player no session installed its callbacks
/// on) fails the assertion.
template <class Fact>
void ReportClientFact(std::function<void(Fact const&)> const& sink, Fact const& fact)
{
    MANGOS_ASSERT(sink);
    sink(fact);
}

#endif
