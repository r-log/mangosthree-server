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

#include "RuneMgr.h"
#include "data/dbc/SharedDefines.h"

#include <algorithm>
#include <cmath>

// The owner comes in through the arguments: the class through `classId`, the recharge speed
// through `speed`, the convert aura's facts through `facts`; the owner's regeneration fields go
// out through `setRegen`, its session through `send` and the convert aura's removal through
// `dropAura`.

static RuneType runeSlotTypes[MAX_RUNES] =
{
    /*0*/ RUNE_BLOOD,
    /*1*/ RUNE_BLOOD,
    /*2*/ RUNE_UNHOLY,
    /*3*/ RUNE_UNHOLY,
    /*4*/ RUNE_FROST,
    /*5*/ RUNE_FROST
};

uint16 RuneMgr::GetRuneCooldown(uint8 index) const
{
    return uint16(std::ceil(m_data.runes[index].Cooldown));
}

uint8 RuneMgr::Recharge(uint32 diff, float speed)
{
    uint8 ready = 0;
    for (uint8 first = 0; first < MAX_RUNES; first += 2)
    {
        float time = float(diff) * speed;
        while (time > 0.0f)
        {
            float const left = m_data.runes[first].Cooldown;
            float const right = m_data.runes[first + 1].Cooldown;
            if (left <= 0.0f && right <= 0.0f)
            {
                break;
            }

            // The one with less left goes first, the lower slot on a tie.
            uint8 const slot = right > 0.0f && (left <= 0.0f || right < left) ? uint8(first + 1) : first;
            float& cooldown = m_data.runes[slot].Cooldown;
            float const used = std::min(time, cooldown);
            cooldown -= used;
            time -= used;

            // Less than a thousandth of a millisecond is what the float steps leave over.
            if (cooldown <= 0.001f)
            {
                cooldown = 0.0f;
                m_data.SetRuneState(slot);
                ready |= uint8(1 << slot);
            }
        }
    }

    return ready;
}

int32 RuneMgr::QueuedSlot(uint8 pair) const
{
    uint8 const first = pair * 2;
    float const left = m_data.runes[first].Cooldown;
    float const right = m_data.runes[first + 1].Cooldown;
    if (left <= 0.0f || right <= 0.0f)
    {
        return -1;
    }

    return right < left ? first : first + 1;
}

void RuneMgr::SetSpeed(float speed, RegenSink const& setRegen)
{
    if (speed == m_speed)
    {
        return;
    }

    m_speed = speed;

    // The client reads the field of a slot's current type, so a pair of two types runs at one speed.
    for (uint32 i = 0; i < NUM_RUNE_TYPES; ++i)
    {
        setRegen(i, 0.1f * speed);
    }
}

uint8 RuneMgr::GetRuneCooldownFraction(uint8 index) const
{
    uint16 const baseCd = GetBaseRuneCooldown(index);
    float const left = m_data.runes[index].Cooldown;
    if (!baseCd || left <= 0.0f)
    {
        return 255;
    }
    else if (left >= baseCd)
    {
        return 0;
    }

    return uint8((baseCd - left) / baseCd * 255);
}

void RuneMgr::RemoveRunesByAuraEffect(Aura const* aura, RuneConvertedSink const& converted)
{
    for (uint8 i = 0; i < MAX_RUNES; ++i)
    {
        if (m_data.runes[i].ConvertAura == aura)
        {
            ConvertRune(i, GetBaseRune(i), converted);
            SetRuneConvertAura(i, NULL);
        }
    }
}

void RuneMgr::RestoreBaseRune(uint8 index, ConvertAuraFacts const& facts, RuneConvertedSink const& converted, AuraDrop const& dropAura)
{
    Aura const* aura = m_data.runes[index].ConvertAura;
    // If rune was converted by a non-pasive aura that still active we should keep it converted
    if (aura && facts.nonPassive)
    {
        return;
    }

    // Blood of the North
    if (aura && facts.bloodOfTheNorthHeld)
    {
        return;
    }

    ConvertRune(index, GetBaseRune(index), converted);
    SetRuneConvertAura(index, NULL);
    // Don't drop passive talents providing rune convertion
    if (!aura || !facts.convertsRunes)
    {
        return;
    }

    for (uint8 i = 0; i < MAX_RUNES; ++i)
        if (aura == m_data.runes[i].ConvertAura)
        {
            return;
        }

    dropAura(aura);
}

void RuneMgr::ConvertRune(uint8 index, RuneType newType, RuneConvertedSink const& converted)
{
    SetCurrentRune(index, newType);

    RuneConvertedFact fact;
    fact.index = index;
    fact.type = uint8(newType);
    converted(fact);
}

bool RuneMgr::ActivateRunes(RuneType type, uint32 count)
{
    bool modify = false;
    for (uint32 j = 0; count > 0 && j < MAX_RUNES; ++j)
    {
        if (GetRuneCooldown(j) && GetCurrentRune(j) == type)
        {
            SetRuneCooldown(j, 0);
            --count;
            modify = true;
        }
    }

    return modify;
}

void RuneMgr::ResyncRunes(RunesResyncedSink const& resynced) const
{
    RunesResyncedFact fact;
    for (uint32 i = 0; i < MAX_RUNES; ++i)
    {
        fact.types[i] = uint8(GetBaseRune(i));
        fact.cooldownFractions[i] = uint8(GetRuneCooldownFraction(i));
    }
    resynced(fact);
}

void RuneMgr::SendAll(RunesResyncedSink const& resynced, RuneConvertedSink const& converted) const
{
    if (m_data.runeState != (1 << MAX_RUNES) - 1)
    {
        ResyncRunes(resynced);
    }

    for (uint8 i = 0; i < MAX_RUNES; ++i)
    {
        if (GetCurrentRune(i) != GetBaseRune(i))
        {
            RuneConvertedFact fact;
            fact.index = i;
            fact.type = uint8(GetCurrentRune(i));
            converted(fact);
        }
    }
}

void RuneMgr::AddRunePower(uint8 index, RunePowerAddedSink const& powerAdded) const
{
    RunePowerAddedFact fact;
    fact.index = index;
    powerAdded(fact);
}

void RuneMgr::Init(uint8 classId, RegenSink const& setRegen)
{
    if (classId != CLASS_DEATH_KNIGHT)
    {
        return;
    }

    m_data.runeState = 0;
    m_speed = 1.0f;

    for (uint32 i = 0; i < MAX_RUNES; ++i)
    {
        SetBaseRune(i, runeSlotTypes[i]);                   // init base types
        SetCurrentRune(i, runeSlotTypes[i]);                // init current types
        SetBaseRuneCooldown(i, 0);                          // reset base cooldowns
        SetRuneCooldown(i, 0);                              // reset cooldowns
        SetRuneConvertAura(i, NULL);                        // clear convert-aura ptr:
                                                            // uninitialised it is garbage
                                                            // and RestoreBaseRune derefs it
        m_data.SetRuneState(i);
    }

    for (uint32 i = 0; i < NUM_RUNE_TYPES; ++i)
    {
        setRegen(i, 0.1f);
    }
}

bool RuneMgr::IsBaseRuneSlotsOnCooldown(RuneType runeType) const
{
    for (uint32 i = 0; i < MAX_RUNES; ++i)
        if (GetBaseRune(i) == runeType && GetRuneCooldown(i) == 0)
        {
            return false;
        }

    return true;
}
