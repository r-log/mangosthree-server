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

#ifndef MANGOS_TESTS_SPELLS_PALADIN_PALADINTESTHELPERS_H
#define MANGOS_TESTS_SPELLS_PALADIN_PALADINTESTHELPERS_H

#include "TestHarness.h"
#include "spells/SpellScriptHooks.h"
#include "spells/auras/SpellAuras.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "Creature.h"
#include "DBCStructure.h"
#include "ObjectGuid.h"
#include "SharedDefines.h"

/// What the paladin test files share, kept once here in namespace PaladinTests: the spell ids of the Holy Power
/// mechanics and of the seals, a unit guid, a bare creature, a Spell.dbc row with only its id and a holder's storage. A
/// file adds what its own bodies need below the last one, in the stack order of the PRs that add them; no mutable
/// object is shared between files.

namespace PaladinTests
{
    // The Holy Power spells (Spell.dbc): Crusader Strike, whose third effect gives the Holy Power; Zealotry, which adds
    // 2 to it (aura 107, misc 23, on Crusader Strike's third effect); Divine Purpose, which makes the next spender free
    // (aura 108, misc 14, -100% cost); Inquisition, which lasts 4 s for each Holy Power spent; Word of Glory.
    uint32 const CRUSADER_STRIKE = 35395;
    uint32 const ZEALOTRY = 85696;
    uint32 const DIVINE_PURPOSE = 90174;
    uint32 const INQUISITION = 84963;
    uint32 const WORD_OF_GLORY = 85673;

    // The bar of Holy Power: power 9, three at most.
    uint32 const HOLY_POWER_MAXIMUM = 3;

    // The guid of the unit of `entry` and `counter`, as a creature carries it.
    inline ObjectGuid UnitGuid(uint32 entry, uint32 counter)
    {
        return ObjectGuid(HIGHGUID_UNIT, entry, counter);
    }

    // The seals and what they cast (Spell.dbc): Seal of Truth and its Censure and extra hit, Seal of Righteousness and
    // its strike, Seal of Justice and its strike, Seal of Insight and its proc; Judgement, Holy Wrath and Consecration's
    // tick, the attacks the seals do and do not strike with.
    uint32 const SEAL_OF_TRUTH = 31801;
    uint32 const CENSURE = 31803;
    uint32 const SEAL_OF_TRUTH_HIT = 42463;
    uint32 const SEAL_OF_RIGHTEOUSNESS = 20154;
    uint32 const SEAL_OF_RIGHTEOUSNESS_STRIKE = 25742;
    uint32 const SEAL_OF_JUSTICE = 20164;
    uint32 const SEAL_OF_JUSTICE_STRIKE = 20170;
    uint32 const SEAL_OF_INSIGHT = 20165;
    uint32 const SEAL_OF_INSIGHT_PROC = 20167;
    uint32 const JUDGEMENT = 20271;
    uint32 const HOLY_WRATH = 2812;
    uint32 const CONSECRATION_TICK = 81297;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it, and his entry.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
                SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
            }

            // His base mana, as the update field holds it.
            void BeBaseMana(uint32 baseMana)
            {
                SetUInt32Value(UNIT_FIELD_BASE_MANA, baseMana);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
    inline SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A holder's storage without its constructor, every byte 0: it has no aura and only stands in the contexts.
    inline SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

#endif
