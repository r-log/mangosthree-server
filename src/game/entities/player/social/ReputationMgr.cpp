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

#include "ReputationMgr.h"
#include "data/dbc/DBCStores.h"
#include "Log/Log.h"
#include "persistence/characters/social/ReputationRepository.h"

#include <algorithm>

const int32 ReputationMgr::PointsInRank[MAX_REPUTATION_RANK] = {36000, 3000, 3000, 3000, 6000, 12000, 21000, 1000};

/**
 * @brief Sets the owner facts: the race and class masks, and the name.
 *
 * @param raceMask The character's race mask (its getRaceMask()).
 * @param classMask The character's class mask (its getClassMask()).
 * @param name The character's name, for the unknown-faction log.
 */
void ReputationMgr::SetOwnerFacts(uint32 raceMask, uint32 classMask, std::string const& name)
{
    m_raceMask = raceMask;
    m_classMask = classMask;
    m_ownerName = name;
}

/**
 * @brief Converts a raw reputation value into a reputation rank.
 *
 * @param standing The raw reputation standing.
 * @return The matching reputation rank.
 */
ReputationRank ReputationMgr::ReputationToRank(int32 standing)
{
    int32 limit = Reputation_Cap + 1;
    for (int i = MAX_REPUTATION_RANK - 1; i >= MIN_REPUTATION_RANK; --i)
    {
        limit -= PointsInRank[i];
        if (standing >= limit)
        {
            return ReputationRank(i);
        }
    }
    return MIN_REPUTATION_RANK;
}

/**
 * @brief Gets a player's reputation for a faction by faction ID.
 *
 * @param faction_id The faction identifier.
 * @return The effective reputation value.
 */
int32 ReputationMgr::GetReputation(uint32 faction_id) const
{
    FactionEntry const* factionEntry = sFactionStore.LookupEntry(faction_id);

    if (!factionEntry)
    {
        sLog.outError("ReputationMgr::GetReputation: Can't get reputation of %s for unknown faction (faction id) #%u.", m_ownerName.c_str(), faction_id);
        return 0;
    }

    return GetReputation(factionEntry);
}

/**
 * @brief Gets the base reputation for a faction based on race and class.
 *
 * @param factionEntry The faction entry to inspect.
 * @return The base reputation value.
 */
int32 ReputationMgr::GetBaseReputation(FactionEntry const* factionEntry) const
{
    if (!factionEntry)
    {
        return 0;
    }

    uint32 raceMask = m_raceMask;
    uint32 classMask = m_classMask;

    int idx = factionEntry->GetIndexFitTo(raceMask, classMask);

    return idx >= 0 ? factionEntry->ReputationBase[idx] : 0;
}

/**
 * @brief Gets the effective reputation for a faction entry.
 *
 * @param factionEntry The faction entry to inspect.
 * @return The effective reputation value.
 */
int32 ReputationMgr::GetReputation(FactionEntry const* factionEntry) const
{
    // Faction without recorded reputation. Just ignore.
    if (!factionEntry)
    {
        return 0;
    }

    if (FactionState const* state = GetState(factionEntry))
    {
        return GetBaseReputation(factionEntry) + state->Standing;
    }

    return 0;
}

/**
 * @brief Gets the current reputation rank for a faction.
 *
 * @param factionEntry The faction entry to inspect.
 * @return The current reputation rank.
 */
ReputationRank ReputationMgr::GetRank(FactionEntry const* factionEntry) const
{
    int32 reputation = GetReputation(factionEntry);
    return ReputationToRank(reputation);
}

/**
 * @brief Gets the base reputation rank for a faction.
 *
 * @param factionEntry The faction entry to inspect.
 * @return The base reputation rank.
 */
ReputationRank ReputationMgr::GetBaseRank(FactionEntry const* factionEntry) const
{
    int32 reputation = GetBaseReputation(factionEntry);
    return ReputationToRank(reputation);
}

/**
 * @brief Applies or removes a forced reaction rank for a faction.
 *
 * @param faction_id The faction identifier.
 * @param rank The forced rank to apply.
 * @param apply true to apply the forced reaction; false to remove it.
 */
void ReputationMgr::ApplyForceReaction(uint32 faction_id, ReputationRank rank, bool apply)
{
    if (apply)
    {
        m_forcedReactions[faction_id] = rank;
    }
    else
    {
        m_forcedReactions.erase(faction_id);
    }
}

/**
 * @brief Gets the default reputation state flags for a faction.
 *
 * @param factionEntry The faction entry to inspect.
 * @return The default reputation flags.
 */
uint32 ReputationMgr::GetDefaultStateFlags(FactionEntry const* factionEntry) const
{
    if (!factionEntry)
    {
        return 0;
    }

    uint32 raceMask = m_raceMask;
    uint32 classMask = m_classMask;

    int idx = factionEntry->GetIndexFitTo(raceMask, classMask);

    return idx >= 0 ? factionEntry->ReputationFlags[idx] : 0;
}

/**
 * @brief Sends forced reaction states to the client.
 *
 * @param forced Where the forced reactions are reported.
 */
void ReputationMgr::SendForceReactions(ForcedReactionsSink const& forced)
{
    ForcedReactionsFact fact;
    for (ForcedReactions::const_iterator itr = m_forcedReactions.begin(); itr != m_forcedReactions.end(); ++itr)
    {
        fact.reactions.push_back(std::make_pair(uint32(itr->first), uint32(itr->second)));
    }
    forced(fact);
}

/**
 * @brief Sends updated faction standing data to the client.
 *
 * @param faction The primary faction state being reported.
 * @param standing Where the standings are reported.
 */
void ReputationMgr::SendState(FactionState const* faction, bool anyRankIncreased, FactionStandingSink const& standing)
{
    FactionStandingFact fact;
    fact.anyRankIncreased = anyRankIncreased;
    fact.standings.push_back(std::make_pair((uint32) faction->ReputationListID, (uint32) faction->Standing));

    for (FactionStateList::iterator itr = m_factions.begin(); itr != m_factions.end(); ++itr)
    {
        FactionState& subFaction = itr->second;
        if (subFaction.needSend)
        {
            subFaction.needSend = false;
            if (subFaction.ReputationListID != faction->ReputationListID)
            {
                fact.standings.push_back(std::make_pair(uint32(subFaction.ReputationListID), uint32(subFaction.Standing)));
            }
        }
    }

    standing(fact);
}

/* Called from the owner's SendInitialPacketsBeforeAddToMap (login) */
/**
 * @brief Sends the initial reputation table to the client.
 *
 * @param initial Where the table is reported.
 */
void ReputationMgr::SendInitialReputations(InitialReputationsSink const& initial)
{
    InitialReputationsFact fact;
    InitialReputationsFact::Slot const absent;

    RepListID a = 0;

    for (FactionStateList::iterator itr = m_factions.begin(); itr != m_factions.end(); ++itr)
    {
        // fill in absent fields
        for (; a != itr->first; ++a)
        {
            fact.slots.push_back(absent);
        }

        // fill in encountered data
        InitialReputationsFact::Slot slot;
        slot.flags = uint8(itr->second.Flags);
        slot.standing = uint32(itr->second.Standing);
        fact.slots.push_back(slot);

        itr->second.needSend = false;

        ++a;
    }

    // fill in absent fields
    for (; a != 256; ++a)
    {
        fact.slots.push_back(absent);
    }

    initial(fact);
}

/**
 * @brief Marks a faction as visible in the client reputation list.
 *
 * @param faction The faction state to reveal.
 * @param notify Whether the character is still loading (no notice then), and where the notice goes.
 */
void ReputationMgr::SendVisible(FactionState const* faction, FlagNotify const& notify) const
{
    if (notify.playerLoading())
    {
        return;
    }

    // make faction visible in reputation list at client
    FactionVisibleFact fact;
    fact.listId = faction->ReputationListID;
    notify.visible(fact);
}

/**
 * @brief Sends the at-war flag for one faction to the client.
 *
 * SendState carries only (ReputationListID, Standing) pairs -- no flags at all --
 * so this is the only channel that can correct the client's at-war bit after
 * login. That matters because the client sets the bit locally the moment the box
 * is ticked, without waiting: when SetAtWar then refuses the change (a
 * PEACE_FORCED faction above hated, or a hidden one) the client is left showing a
 * war the server never declared, and stays wrong until the next login.
 *
 * The client reads a uint32 list id then one flags byte, and takes a single bit
 * out of it -- 0x02, which is FACTION_FLAG_AT_WAR. Sending the low byte of Flags
 * therefore says exactly what the client asks for; the other bits are ignored by
 * its reader for opcode 0x4216.
 *
 * @param notify Whether the character is still loading (no notice then), and where the notice goes.
 */
void ReputationMgr::SendAtWar(FactionState const* faction, FlagNotify const& notify) const
{
    if (notify.playerLoading())
    {
        return;
    }

    FactionAtWarFact fact;
    fact.listId = uint32(faction->ReputationListID);
    fact.flags = uint8(faction->Flags & 0xFF);
    notify.atWar(fact);
}

/**
 * @brief Initializes all tracked faction states for the player.
 */
void ReputationMgr::Initialize()
{
    m_factions.clear();
    m_visibleFactionCount = 0;
    m_honoredFactionCount = 0;
    m_reveredFactionCount = 0;
    m_exaltedFactionCount = 0;

    for (unsigned int i = 1; i < sFactionStore.GetNumRows(); ++i)
    {
        FactionEntry const* factionEntry = sFactionStore.LookupEntry(i);

        if (factionEntry && (factionEntry->ReputationIndex >= 0))
        {
            FactionState newFaction;
            newFaction.ID = factionEntry->ID;
            newFaction.ReputationListID = factionEntry->ReputationIndex;
            newFaction.Standing = 0;
            newFaction.Flags = GetDefaultStateFlags(factionEntry);
            newFaction.needSend = true;
            newFaction.needSave = true;

            if (newFaction.Flags & FACTION_FLAG_VISIBLE)
            {
                ++m_visibleFactionCount;
            }

            UpdateRankCounters(REP_HOSTILE, GetBaseRank(factionEntry));

            m_factions[newFaction.ReputationListID] = newFaction;
        }
    }
}

/**
 * @brief The change a set or a modify makes to a faction's reputation, which its spillover carries.
 *
 * @param standing The new reputation value (base included) or the delta.
 * @param incremental true if the standing value is a delta; otherwise, false.
 * @param current The faction's reputation now, base included.
 * @return The delta itself, or the new value clamped to the reputation range minus the current one.
 */
int32 ReputationSpillChange(int32 standing, bool incremental, int32 current)
{
    if (incremental)
    {
        return standing;
    }

    return std::min(std::max(standing, REPUTATION_BOTTOM), REPUTATION_CAP) - current;
}

/**
 * @brief Sets or modifies reputation for a faction and spills the change to the related factions.
 *
 * The related factions always receive the change, so a set moves them as a modify of the same
 * change would, and a set back restores them.
 *
 * @param factionEntry The faction entry to modify.
 * @param standing The new reputation value or delta.
 * @param incremental true if the standing value is a delta; otherwise, false.
 * @param inputs The spillover template and team list lookups, each read at its point of use.
 * @param sinks The notices and the owner's per-faction quest check and achievement updates.
 */
void ReputationMgr::SetReputation(FactionEntry const* factionEntry, int32 standing, bool incremental, ChangeInputs const& inputs, ChangeSinks const& sinks)
{
    bool anyRankIncreased = false;
    int32 const change = ReputationSpillChange(standing, incremental, GetReputation(factionEntry));

    // if spillover definition exists in DB, override DBC
    if (const RepSpilloverTemplate* repTemplate = inputs.spilloverTemplate(factionEntry->ID))
    {
        for (uint32 i = 0; i < MAX_SPILLOVER_FACTIONS; ++i)
        {
            if (repTemplate->faction[i])
            {
                if (GetRank(sFactionStore.LookupEntry(repTemplate->faction[i])) <= ReputationRank(repTemplate->faction_rank[i]))
                {
                    // bonuses are already given, so just modify standing by rate
                    int32 spilloverRep = change * repTemplate->faction_rate[i];
                    if (SetOneFactionReputation(sFactionStore.LookupEntry(repTemplate->faction[i]), spilloverRep, true, sinks))
                    {
                        anyRankIncreased = true;
                    }
                }
            }
        }
    }
    else
    {
        float spillOverRepOut = change;
        // check for sub-factions that receive spillover
        SimpleFactionsList const* flist = inputs.teamList(factionEntry->ID);
        // if has no sub-factions, check for factions with same parent
        if (!flist && factionEntry->ParentFactionID && factionEntry->ParentFactionMod_1 != 0.0f)
        {
            spillOverRepOut *= factionEntry->ParentFactionMod_1;
            if (FactionEntry const* parent = sFactionStore.LookupEntry(factionEntry->ParentFactionID))
            {
                FactionStateList::iterator parentState = m_factions.find(parent->ReputationIndex);
                // some team factions have own reputation standing, in this case do not spill to other sub-factions
                if (parentState != m_factions.end() && (parentState->second.Flags & FACTION_FLAG_TEAM_REPUTATION))
                {
                    if (SetOneFactionReputation(parent, int32(spillOverRepOut), true, sinks))
                    {
                        anyRankIncreased = true;
                    }
                }
                else    // spill to "sister" factions
                {
                    flist = inputs.teamList(factionEntry->ParentFactionID);
                }
            }
        }
        if (flist)
        {
            // Spillover to affiliated factions
            for (SimpleFactionsList::const_iterator itr = flist->begin(); itr != flist->end(); ++itr)
            {
                if (FactionEntry const* factionEntryCalc = sFactionStore.LookupEntry(*itr))
                {
                    if (factionEntryCalc == factionEntry || GetRank(factionEntryCalc) > ReputationRank(factionEntryCalc->ParentFactionCap_0))
                    {
                        continue;
                    }

                    int32 spilloverRep = int32(spillOverRepOut * factionEntryCalc->ParentFactionMod_0);
                    if (spilloverRep != 0 && SetOneFactionReputation(factionEntryCalc, spilloverRep, true, sinks))
                    {
                        anyRankIncreased = true;
                    }
                }
            }
        }
    }
    // spillover done, update faction itself
    FactionStateList::iterator faction = m_factions.find(factionEntry->ReputationIndex);
    if (faction != m_factions.end())
    {
        if (SetOneFactionReputation(factionEntry, standing, incremental, sinks))
        {
            anyRankIncreased = true;
        }

        // only this faction gets reported to client, even if it has no own visible standing
        SendState(&faction->second, anyRankIncreased, sinks.standing);
    }
}

/**
 * @brief Sets reputation for a single faction without spillover handling.
 *
 * @param factionEntry The faction entry to modify.
 * @param standing The new reputation value or delta.
 * @param incremental true if the standing value is a delta; otherwise, false.
 * @param sinks The notices and the owner's quest check and achievement updates for this faction.
 * @return true if the faction state was updated; otherwise, false.
 */
bool ReputationMgr::SetOneFactionReputation(FactionEntry const* factionEntry, int32 standing, bool incremental, ChangeSinks const& sinks)
{
    FactionStateList::iterator itr = m_factions.find(factionEntry->ReputationIndex);
    if (itr != m_factions.end())
    {
        FactionState& faction = itr->second;
        int32 BaseRep = GetBaseReputation(factionEntry);

        if (incremental)
        {
            standing += faction.Standing + BaseRep;
        }

        if (standing > Reputation_Cap)
        {
            standing = Reputation_Cap;
        }
        else if (standing < Reputation_Bottom)
        {
            standing = Reputation_Bottom;
        }

        ReputationRank old_rank = ReputationToRank(faction.Standing + BaseRep);
        ReputationRank new_rank = ReputationToRank(standing);

        faction.Standing = standing - BaseRep;
        faction.needSend = true;
        faction.needSave = true;

        SetVisible(&faction, sinks.notify);

        if (new_rank <= REP_HOSTILE)
        {
            SetAtWar(&faction, true, sinks.notify);
        }

        UpdateRankCounters(old_rank, new_rank);

        sinks.reputationChanged(factionEntry);

        sinks.updateAchievement(ACHIEVEMENT_CRITERIA_TYPE_KNOWN_FACTIONS,         factionEntry->ID);
        sinks.updateAchievement(ACHIEVEMENT_CRITERIA_TYPE_GAIN_REPUTATION,        factionEntry->ID);
        sinks.updateAchievement(ACHIEVEMENT_CRITERIA_TYPE_GAIN_EXALTED_REPUTATION, factionEntry->ID);
        sinks.updateAchievement(ACHIEVEMENT_CRITERIA_TYPE_GAIN_REVERED_REPUTATION, factionEntry->ID);
        sinks.updateAchievement(ACHIEVEMENT_CRITERIA_TYPE_GAIN_HONORED_REPUTATION, factionEntry->ID);

        if (new_rank > old_rank)
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Makes the faction referenced by a faction template visible.
 *
 * @param factionTemplateEntry The faction template entry to inspect.
 * @param notify Whether the character is still loading, and where the notices go.
 */
void ReputationMgr::SetVisible(FactionTemplateEntry const* factionTemplateEntry, FlagNotify const& notify)
{
    if (!factionTemplateEntry->Faction)
    {
        return;
    }

    if (FactionEntry const* factionEntry = sFactionStore.LookupEntry(factionTemplateEntry->Faction))
    {
        SetVisible(factionEntry, notify);
    }
}

/**
 * @brief Marks a faction visible using its faction entry.
 *
 * @param factionEntry The faction entry to reveal.
 * @param notify Whether the character is still loading, and where the notices go.
 */
void ReputationMgr::SetVisible(FactionEntry const* factionEntry, FlagNotify const& notify)
{
    if (factionEntry->ReputationIndex < 0)
    {
        return;
    }

    FactionStateList::iterator itr = m_factions.find(factionEntry->ReputationIndex);
    if (itr == m_factions.end())
    {
        return;
    }

    SetVisible(&itr->second, notify);
}

/**
 * @brief Marks a faction state as visible and schedules updates.
 *
 * @param faction The faction state to reveal.
 * @param notify Whether the character is still loading, and where the notices go.
 */
void ReputationMgr::SetVisible(FactionState* faction, FlagNotify const& notify)
{
    // always invisible or hidden faction can't be make visible
    if (faction->Flags & (FACTION_FLAG_INVISIBLE_FORCED | FACTION_FLAG_HIDDEN))
    {
        return;
    }

    // already set
    if (faction->Flags & FACTION_FLAG_VISIBLE)
    {
        return;
    }

    faction->Flags |= FACTION_FLAG_VISIBLE;
    faction->needSend = true;
    faction->needSave = true;

    ++m_visibleFactionCount;

    SendVisible(faction, notify);
}

/**
 * @brief Sets or clears the at-war flag for a faction list id.
 *
 * @param repListID The reputation list identifier.
 * @param on true to declare war; false to clear it.
 * @param notify Whether the character is still loading, and where the notices go.
 */
void ReputationMgr::SetAtWar(RepListID repListID, bool on, FlagNotify const& notify)
{
    FactionStateList::iterator itr = m_factions.find(repListID);
    if (itr == m_factions.end())
    {
        return;
    }

    // always invisible or hidden faction can't change war state
    if (itr->second.Flags & (FACTION_FLAG_INVISIBLE_FORCED | FACTION_FLAG_HIDDEN))
    {
        return;
    }

    SetAtWar(&itr->second, on, notify);
}

/**
 * @brief Sets or clears the at-war flag for a faction state.
 *
 * @param faction The faction state to update.
 * @param atWar true to declare war; false to clear it.
 * @param notify Whether the character is still loading, and where the notices go.
 */
void ReputationMgr::SetAtWar(FactionState* faction, bool atWar, FlagNotify const& notify)
{
    // not allow declare war to faction unless already hated or less
    if (atWar && (faction->Flags & FACTION_FLAG_PEACE_FORCED) && ReputationToRank(faction->Standing) > REP_HATED)
    {
        // The client ticked its own box before asking. Refusing in silence
        // leaves it displaying a war that was never declared, so say what the
        // flag really is.
        SendAtWar(faction, notify);
        return;
    }

    // already set
    if (((faction->Flags & FACTION_FLAG_AT_WAR) != 0) == atWar)
    {
        return;
    }

    // A war the standing itself forces cannot be called off. SetOneFactionReputation
    // declares it the moment the rank reaches hostile or below, and it has to stay
    // declared until the standing recovers: it is a state, not a one-off action.
    //
    // The threshold is the client's own. sub_14072CFF0, which builds what
    // GetFactionInfo returns, disables the At War checkbox when
    //
    //     standing < -3000  ||  (faction flags & 0x10)     // 0x10 = PEACE_FORCED
    //
    // and -3000 is exactly where REP_UNFRIENDLY starts by our own PointsInRank
    // table, so "rank <= REP_HOSTILE" is that same comparison. The client
    // therefore never asks to clear the flag while this holds -- but the request
    // arrives from the client, and the client is not where this can be decided.
    //
    // The rank is recomputed the way the setter computes it, base reputation
    // included. Comparing faction->Standing raw -- as the PEACE_FORCED check above
    // does -- disagrees with the rule that turned the flag on for any faction whose
    // ReputationBase is not zero, and a guard that disagrees with its own setter
    // leaves the flag flapping.
    if (!atWar)
    {
        FactionEntry const* factionEntry = sFactionStore.LookupEntry(faction->ID);
        if (factionEntry && GetRank(factionEntry) <= REP_HOSTILE)
        {
            SendAtWar(faction, notify);
            return;
        }
    }

    if (atWar)
    {
        faction->Flags |= FACTION_FLAG_AT_WAR;
    }
    else
    {
        faction->Flags &= ~FACTION_FLAG_AT_WAR;
    }

    faction->needSend = true;
    faction->needSave = true;
    SendAtWar(faction, notify);
}

/**
 * @brief Sets or clears inactive status for a faction list id.
 *
 * @param repListID The reputation list identifier.
 * @param on true to mark inactive; false to activate.
 */
void ReputationMgr::SetInactive(RepListID repListID, bool on)
{
    FactionStateList::iterator itr = m_factions.find(repListID);
    if (itr == m_factions.end())
    {
        return;
    }

    SetInactive(&itr->second, on);
}

/**
 * @brief Sets or clears inactive status for a faction state.
 *
 * @param faction The faction state to update.
 * @param inactive true to mark inactive; false to activate it.
 */
void ReputationMgr::SetInactive(FactionState* faction, bool inactive)
{
    // always invisible or hidden faction can't be inactive
    if (inactive && ((faction->Flags & (FACTION_FLAG_INVISIBLE_FORCED | FACTION_FLAG_HIDDEN)) || !(faction->Flags & FACTION_FLAG_VISIBLE)))
    {
        return;
    }

    // already set
    if (((faction->Flags & FACTION_FLAG_INACTIVE) != 0) == inactive)
    {
        return;
    }

    if (inactive)
    {
        faction->Flags |= FACTION_FLAG_INACTIVE;
    }
    else
    {
        faction->Flags &= ~FACTION_FLAG_INACTIVE;
    }

    faction->needSend = true;
    faction->needSave = true;
}

/**
 * @brief Loads one saved reputation row (standing and flags) over the initialized list.
 *
 * @param fields The row: faction, standing, flags.
 * @param notify Whether the character is still loading, and where the notices of the flag
 *               changes go.
 */
void ReputationMgr::LoadRow(ReputationRow const& row, FlagNotify const& notify)
{
    FactionEntry const* factionEntry = sFactionStore.LookupEntry(row.faction);
    if (factionEntry && (factionEntry->ReputationIndex >= 0))
    {
        FactionState* faction = &m_factions[factionEntry->ReputationIndex];

        // update standing to current
        faction->Standing = row.standing;

        // update counters
        int32 BaseRep = GetBaseReputation(factionEntry);
        ReputationRank old_rank = ReputationToRank(BaseRep);
        ReputationRank new_rank = ReputationToRank(BaseRep + faction->Standing);
        UpdateRankCounters(old_rank, new_rank);

        uint32 dbFactionFlags = row.flags;

        if (dbFactionFlags & FACTION_FLAG_VISIBLE)
        {
            SetVisible(faction, notify);                     // have internal checks for forced invisibility
        }

        if (dbFactionFlags & FACTION_FLAG_INACTIVE)
        {
            SetInactive(faction, true);              // have internal checks for visibility requirement
        }

        if (dbFactionFlags & FACTION_FLAG_AT_WAR)   // DB at war
        {
            SetAtWar(faction, true, notify);                 // have internal checks for FACTION_FLAG_PEACE_FORCED
        }
        else                                        // DB not at war
        {
            // allow remove if visible (and then not FACTION_FLAG_INVISIBLE_FORCED or FACTION_FLAG_HIDDEN)
            if (faction->Flags & FACTION_FLAG_VISIBLE)
            {
                SetAtWar(faction, false, notify);            // have internal checks for FACTION_FLAG_PEACE_FORCED
            }
        }

        // set atWar for hostile
        ForcedReactions::const_iterator forceItr = m_forcedReactions.find(factionEntry->ID);
        if (forceItr != m_forcedReactions.end())
        {
            if (forceItr->second <= REP_HOSTILE)
            {
                SetAtWar(faction, true, notify);
            }
        }
        else if (GetRank(factionEntry) <= REP_HOSTILE)
        {
            SetAtWar(faction, true, notify);
        }

        // reset changed flag if values similar to saved in DB
        if (faction->Flags == dbFactionFlags)
        {
            faction->needSend = false;
            faction->needSave = false;
        }
    }
}

/**
 * @brief Saves changed reputation standings and flags to the database.
 *
 * @param ownerGuidLow The owner's low guid, the rows' key.
 */
void ReputationMgr::SaveToDB(uint32 ownerGuidLow)
{
    std::vector<ReputationRow> rows;
    for (FactionStateList::iterator itr = m_factions.begin(); itr != m_factions.end(); ++itr)
    {
        FactionState& faction = itr->second;
        if (faction.needSave)
        {
            ReputationRow row;
            row.faction = faction.ID;
            row.standing = faction.Standing;
            row.flags = faction.Flags;
            rows.push_back(row);
            faction.needSave = false;
        }
    }

    ReputationRepository::Save(ownerGuidLow, rows);
}

void ReputationMgr::UpdateRankCounters(ReputationRank old_rank, ReputationRank new_rank)
{
    if (old_rank >= REP_EXALTED)
    {
        --m_exaltedFactionCount;
    }
    if (old_rank >= REP_REVERED)
    {
        --m_reveredFactionCount;
    }
    if (old_rank >= REP_HONORED)
    {
        --m_honoredFactionCount;
    }

    if (new_rank >= REP_EXALTED)
    {
        ++m_exaltedFactionCount;
    }
    if (new_rank >= REP_REVERED)
    {
        ++m_reveredFactionCount;
    }
    if (new_rank >= REP_HONORED)
    {
        ++m_honoredFactionCount;
    }
}
