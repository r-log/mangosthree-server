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

#include "SpellCooldownMgr.h"
#include "Log/Log.h"
#include "Utilities/Errors.h"
#include "Utilities/ObjectGuid.h"
#include "data/world/ItemPrototype.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"
#include "data/dbc/DBCStores.h"
#include "persistence/characters/spells/SpellCooldownRepository.h"
#include "Utilities/Timer.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

bool SpellCooldownMgr::IsDayCooldownCategory(uint32 category)
{
    SpellCategoryEntry const* entry = category ? sSpellCategoryEntryStore.LookupEntry(category) : NULL;
    return entry && (entry->Flags & SPELL_CATEGORY_FLAG_COOLDOWN_IN_DAYS);
}

int64 SpellCooldownMgr::DayCooldownEndMs(int64 nowMs, int64 nextResetMs, int32 thousandths)
{
    int64 const dayMs = int64(DAY) * IN_MILLISECONDS;

    // the time to the first reset after now, more than 0 and at most a day, also when the reset given has passed
    int64 left = (nextResetMs - nowMs) % dayMs;
    if (left <= 0)
    {
        left += dayMs;
    }

    int64 const days = std::max(thousandths / 1000, 1);
    return nowMs + left + (days - 1) * dayMs;
}

void SpellCooldownMgr::AddSpellAndCategoryCooldowns(SpellEntry const* spellInfo, uint32 itemId, int64 nowMs, CastInputs const& inputs, bool infinityCooldown)
{
    // init cooldown values
    uint32 cat   = 0;
    int32 rec    = -1;
    int32 catrec = -1;

    // some special item spells without correct cooldown in SpellInfo
    // cooldown information stored in item prototype
    // This used in same way in WorldSession::HandleItemQuerySingleOpcode data sending to client.

    if (itemId)
    {
        if (ItemPrototype const* proto = inputs.itemPrototype(itemId))
        {
            for (int idx = 0; idx < MAX_ITEM_PROTO_SPELLS; ++idx)
            {
                if (proto->Spells[idx].SpellId == spellInfo->ID)
                {
                    cat    = proto->Spells[idx].SpellCategory;
                    rec    = proto->Spells[idx].SpellCooldown;
                    catrec = proto->Spells[idx].SpellCategoryCooldown;
                    break;
                }
            }
        }
    }

    // if no cooldown found above then base at DBC data
    if (rec < 0 && catrec < 0)
    {
        cat = spellInfo->GetCategory();
        rec = spellInfo->GetRecoveryTime();
        catrec = spellInfo->GetCategoryRecoveryTime();
    }

    // A category counted in days (transmutes, the cloths of a week) holds its time as thousandths of a day: no aura or
    // spell mod, which count milliseconds, applies to it.
    bool const inDays = catrec > 0 && IsDayCooldownCategory(cat);

    // the owner's auras shorten the category's cooldown, never below 0 (Hasty Hearth)
    if (cat && catrec > 0 && !inDays && inputs.categoryReduction)
    {
        int32 const off = inputs.categoryReduction(cat);
        // an item that states the category's cooldown as its spell's own too (Hearthstone's 30 minutes) is shortened
        // in both, or the reduction would change nothing
        if (rec == catrec)
        {
            rec = std::max(rec - off, 0);
        }
        catrec = std::max(catrec - off, 0);
    }

    int64 catrecTime;
    int64 recTime;

    // overwrite time for selected category
    if (infinityCooldown)
    {
        // use +MONTH as infinity mark for spell cooldown (will checked as MONTH/2 at save ans skipped)
        // but not allow ignore until reset or re-login
        int64 const heldMs = nowMs + int64(infinityCooldownDelay) * IN_MILLISECONDS;
        catrecTime = catrec > 0 ? heldMs : 0;
        recTime    = rec    > 0 ? heldMs : catrecTime;
    }
    else
    {
        // shoot spells used equipped item cooldown values already assigned in GetAttackTime(RANGED_ATTACK)
        // prevent 0 cooldowns set by another way
        bool const rangedFiller = rec <= 0 && catrec <= 0 &&
            (cat == 76 || (inputs.autoRepeatRanged && spellInfo->ID != SPELL_ID_AUTOSHOT));
        if (rangedFiller)
        {
            rec = inputs.rangedAttackTime;
        }

        // Now we have cooldown data (if found any), time to apply mods
        if (rec > 0)
        {
            inputs.applyCooldownMod(spellInfo->ID, rec);
        }

        if (catrec > 0 && !inDays)
        {
            inputs.applyCooldownMod(spellInfo->ID, catrec);
        }

        // replace negative cooldowns by 0
        if (rec < 0) rec = 0;
        {
            if (catrec < 0) catrec = 0;
        }

        // no cooldown after applying spell mods
        if (rec == 0 && catrec == 0)
        {
            return;
        }

        catrecTime = catrec ? nowMs + catrec : 0;
        if (inDays)
        {
            catrecTime = DayCooldownEndMs(nowMs, inputs.nextDailyResetMs, catrec);
        }
        recTime    = rec ? nowMs + rec : catrecTime;
        // The filler of a ranged shot has to be over when the swing timer fires again, or CheckCast ends the
        // auto repeat: its start and length each lose their part of a second.
        if (rangedFiller && rec)
        {
            recTime = (nowMs / IN_MILLISECONDS + rec / IN_MILLISECONDS) * IN_MILLISECONDS;
        }
    }

    // self spell cooldown
    if (recTime > 0)
    {
        AddSpellCooldown(spellInfo->ID, itemId, recTime);
    }

    // category spells
    if (cat && catrec > 0)
    {
        SpellCategoryStore::const_iterator i_scstore = sSpellCategoryStore.find(cat);
        if (i_scstore != sSpellCategoryStore.end())
        {
            for (SpellCategorySet::const_iterator i_scset = i_scstore->second.begin(); i_scset != i_scstore->second.end(); ++i_scset)
            {
                if (*i_scset == spellInfo->ID)              // skip main spell, already handled above
                {
                    continue;
                }

                AddSpellCooldown(*i_scset, itemId, catrecTime);
            }
        }
    }
}

void SpellCooldownMgr::AddSpellCooldown(uint32 spellid, uint32 itemid, int64 endMs)
{
    SpellCooldown sc;
    sc.endMs = endMs;
    sc.itemid = itemid;
    m_cooldowns[spellid] = sc;
}

void SpellCooldownMgr::CastKeepingCooldowns(std::vector<uint32> const& ids, std::function<void()> const& cast)
{
    std::vector<std::pair<uint32, SpellCooldown> > before;
    for (uint32 id : ids)
    {
        SpellCooldowns::const_iterator const noted = m_cooldowns.find(id);
        if (noted != m_cooldowns.end())
        {
            before.push_back(*noted);
        }
    }

    if (!ids.empty())
    {
        m_cooldowns.erase(ids.front());
    }
    cast();

    for (uint32 id : ids)
    {
        m_cooldowns.erase(id);
    }
    for (std::pair<uint32, SpellCooldown> const& noted : before)
    {
        m_cooldowns[noted.first] = noted.second;
    }
}

void SpellCooldownMgr::AddProcCooldown(uint32 spellId, uint32 nowMs, uint32 durationMs)
{
    ProcCooldown pc;
    pc.startMs = nowMs;
    pc.durationMs = durationMs;
    m_procCooldowns[spellId] = pc;
}

bool SpellCooldownMgr::HasProcCooldown(uint32 spellId, uint32 nowMs) const
{
    std::map<uint32, ProcCooldown>::const_iterator itr = m_procCooldowns.find(spellId);
    return itr != m_procCooldowns.end() && getMSTimeDiff(itr->second.startMs, nowMs) < itr->second.durationMs;
}

bool SpellCooldownMgr::RemoveProcCooldown(uint32 spellId)
{
    return m_procCooldowns.erase(spellId) > 0;
}

void SpellCooldownMgr::SendCooldownEvent(SpellEntry const* spellInfo, uint32 itemId, int64 nowMs, CastInputs const& inputs, ObjectGuid ownerGuid, CooldownEventSink const& sendEvent)
{
    // start cooldowns at server side, if any
    AddSpellAndCategoryCooldowns(spellInfo, itemId, nowMs, inputs);

    // Send activate cooldown timer (possible 0) at client side
    CooldownEventFact fact;
    fact.spellId = spellInfo->ID;
    fact.owner = ownerGuid;
    MANGOS_ASSERT(sendEvent);
    sendEvent(fact);
}

bool SpellCooldownMgr::ShortenCooldown(uint32 spellId, uint32 ms, int64 nowMs, ObjectGuid ownerGuid,
                                       CooldownModifiedSink const& sendModified)
{
    SpellCooldowns::iterator itr = m_cooldowns.find(spellId);
    if (!ms || itr == m_cooldowns.end() || itr->second.endMs <= nowMs ||
        itr->second.endMs - nowMs > int64(infinityCooldownDelayCheck) * IN_MILLISECONDS)
    {
        return false;
    }

    if (itr->second.endMs - nowMs <= int64(ms))
    {
        m_cooldowns.erase(itr);
    }
    else
    {
        itr->second.endMs -= int64(ms);
    }

    CooldownModifiedFact fact;
    fact.spellId = spellId;
    fact.owner = ownerGuid;
    fact.deltaMs = ms < uint32(INT32_MAX) ? -int32(ms) : -INT32_MAX;
    MANGOS_ASSERT(sendModified);
    sendModified(fact);
    return true;
}

void SpellCooldownMgr::RemoveSpellCooldown(uint32 spell_id, bool update, ClearSink const& sendClear)
{
    m_cooldowns.erase(spell_id);
    m_procCooldowns.erase(spell_id);

    if (update)
    {
        sendClear(spell_id);
    }
}

void SpellCooldownMgr::RemoveSpellCategoryCooldown(uint32 cat, bool update, ClearSink const& sendClear)
{
    SpellCategoryStore::const_iterator ct = sSpellCategoryStore.find(cat);
    if (ct == sSpellCategoryStore.end())
    {
        return;
    }

    const SpellCategorySet& ct_set = ct->second;
    for (std::map<uint32, ProcCooldown>::iterator p = m_procCooldowns.begin(); p != m_procCooldowns.end();)
    {
        if (ct_set.find(p->first) != ct_set.end())
        {
            m_procCooldowns.erase(p++);
        }
        else
        {
            ++p;
        }
    }

    for (SpellCooldowns::const_iterator i = m_cooldowns.begin(); i != m_cooldowns.end();)
    {
        if (ct_set.find(i->first) != ct_set.end())
        {
            RemoveSpellCooldown((i++)->first, update, sendClear);
        }
        else
        {
            ++i;
        }
    }
}

void SpellCooldownMgr::RemoveArenaSpellCooldowns(ClearSink const& sendClear)
{
    // a proc cooldown is a few seconds: every one ends (no client packet, it holds none)
    m_procCooldowns.clear();

    // remove cooldowns on spells that has < 15 min CD
    SpellCooldowns::iterator itr, next;
    // iterate spell cooldowns
    for (itr = m_cooldowns.begin(); itr != m_cooldowns.end(); itr = next)
    {
        next = itr;
        ++next;
        SpellEntry const* entry = sSpellStore.LookupEntry(itr->first);
        // check if spellentry is present and if the cooldown is less than 15 mins; a day cooldown's time is not
        // in milliseconds, and it is at least a day
        if (entry && !IsDayCooldownCategory(entry->GetCategory()) &&
            entry->GetRecoveryTime() <= 15 * MINUTE * IN_MILLISECONDS &&
            entry->GetCategoryRecoveryTime() <= 15 * MINUTE * IN_MILLISECONDS )
        {
            // remove & notify
            RemoveSpellCooldown(itr->first, true, sendClear);
        }
    }
}

void SpellCooldownMgr::RemoveAllSpellCooldown(ObjectGuid ownerGuid, CooldownsClearedSink const& sendCleared)
{
    m_procCooldowns.clear();

    if (!m_cooldowns.empty())
    {
        CooldownsClearedFact fact;
        fact.owner = ownerGuid;
        fact.spellIds.reserve(m_cooldowns.size());

        for (SpellCooldowns::const_iterator itr = m_cooldowns.begin(); itr != m_cooldowns.end(); ++itr)
        {
            fact.spellIds.push_back(itr->first);
        }

        MANGOS_ASSERT(sendCleared);
        sendCleared(fact);

        m_cooldowns.clear();
    }
}

void SpellCooldownMgr::LoadRow(SpellCooldownRow const& row, int64 nowMs, uint32 ownerGuidLow)
{
    uint32 spell_id = row.spell;
    uint32 item_id  = row.item;
    int64 db_time   = int64(row.end) * IN_MILLISECONDS;   // the table keeps seconds

    if (!sSpellStore.LookupEntry(spell_id))
    {
        sLog.outError("Player %u has unknown spell %u in `character_spell_cooldown`, skipping.", ownerGuidLow, spell_id);
        return;
    }

    // skip outdated cooldown
    if (db_time <= nowMs)
    {
        return;
    }

    AddSpellCooldown(spell_id, item_id, db_time);

    DEBUG_LOG("Player (GUID: %u) spell %u, item %u cooldown loaded (%u secs).", ownerGuidLow, spell_id, item_id, uint32((db_time - nowMs) / IN_MILLISECONDS));
}

void SpellCooldownMgr::SaveToDB(uint32 ownerGuidLow, int64 nowMs)
{
    SpellCooldownRepository::DeleteAll(ownerGuidLow);

    int64 const infTime = nowMs + int64(infinityCooldownDelayCheck) * IN_MILLISECONDS;

    // remove outdated and save active
    for (SpellCooldowns::iterator itr = m_cooldowns.begin(); itr != m_cooldowns.end();)
    {
        if (itr->second.endMs <= nowMs)
        {
            m_cooldowns.erase(itr++);
        }
        else if (itr->second.endMs <= infTime)              // not save locked cooldowns, it will be reset or set at reload
        {
            SpellCooldownRepository::Insert(ownerGuidLow, itr->first, itr->second.itemid, uint64((itr->second.endMs + IN_MILLISECONDS - 1) / IN_MILLISECONDS));
            ++itr;
        }
        else
        {
            ++itr;
        }
    }
}
