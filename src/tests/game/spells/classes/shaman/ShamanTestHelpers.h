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

#ifndef MANGOS_TESTS_SPELLS_SHAMAN_SHAMANTESTHELPERS_H
#define MANGOS_TESTS_SPELLS_SHAMAN_SHAMANTESTHELPERS_H

#include "support/TestHarness.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "Utilities/ObjectGuid.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/UnitAuras.h"

/// What the shaman test files share: the totems' creature entries and spell ids the tests name, a bare creature and a
/// Spell.dbc row with only its id, kept once here in namespace ShamanTests. A file adds what its own bodies need below
/// the last one, in the stack order of the PRs that add them; no mutable object is shared between files.

namespace ShamanTests
{
    // The creature entries of the totems.
    uint32 const HEALING_STREAM_TOTEM_ENTRY = 3527;

    uint32 const ELEMENTAL_RESISTANCE_TOTEM_ENTRY = 5927;

    // The spells of Healing Stream Totem, Elemental Resistance Totem and Mana Tide Totem.
    uint32 const HEALING_STREAM_TICK = 52041;

    uint32 const ELEMENTAL_RESISTANCE = 8185;

    uint32 const GLYPH_OF_HEALING_STREAM_TOTEM = 55456;

    uint32 const MANA_TIDE_TOTEM = 16190;

    // The creature entries of Stoneclaw Totem, Grounding Totem, Tremor Totem and Earthbind Totem.
    uint32 const STONECLAW_TOTEM_ENTRY = 3579;
    uint32 const GROUNDING_TOTEM_ENTRY = 5925;
    uint32 const TREMOR_TOTEM_ENTRY = 5913;
    uint32 const EARTHBIND_TOTEM_ENTRY = 2630;

    // The spells of Stoneclaw Totem (the totem's shield), Grounding Totem (the magnet and the reflect, the glyph), Tremor
    // Totem (its pulse), Earthen Power and Totemic Recall (the spell and the glyph).
    uint32 const STONECLAW_TOTEM_SHIELD = 55328;
    uint32 const GROUNDING_MAGNET = 8178;
    uint32 const GROUNDING_REFLECT = 89523;
    uint32 const GLYPH_OF_GROUNDING_TOTEM = 55441;
    uint32 const TREMOR_TOTEM_EFFECT = 8146;
    uint32 const EARTHEN_POWER = 59566;
    uint32 const TOTEMIC_RECALL = 36936;
    uint32 const GLYPH_OF_TOTEMIC_RECALL = 55438;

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
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it, and his entry.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
                SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
            }

            // His level, as the update field holds it.
            void BeLevel(uint32 level)
            {
                SetUInt32Value(UNIT_FIELD_LEVEL, level);
            }

            // His maximum health, as the update field holds it.
            void BeMaxHealth(uint32 maxHealth)
            {
                SetUInt32Value(UNIT_FIELD_MAXHEALTH, maxHealth);
            }

            // Puts `holder` in his holder map under `spellId`; the test keeps the holder, and his destructor clears the map.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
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

    // The equip spells of the weapon imbues (Flametongue Weapon, Windfury Weapon, Earthliving Weapon): the proc holders.
    uint32 const FLAMETONGUE_WEAPON_PASSIVE = 10400;
    uint32 const WINDFURY_WEAPON_PASSIVE = 33757;
    uint32 const EARTHLIVING_WEAPON_PASSIVE = 52007;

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
