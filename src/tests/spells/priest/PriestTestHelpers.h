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

#ifndef MANGOS_TESTS_SPELLS_PRIEST_PRIESTTESTHELPERS_H
#define MANGOS_TESTS_SPELLS_PRIEST_PRIESTTESTHELPERS_H

#include "TestHarness.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

/// What more than one of the priest's shadow tests shares: the bare Creature the scripts run on, the spell-row and
/// holder storage the contexts name, the type of the stored spell rows and the spell ids the tests use in common.

namespace PriestTests
{
    uint32 const SILENCE = 15487;
    uint32 const FADE = 586;
    uint32 const PHANTASM_RANK_1 = 47569;
    uint32 const PHANTASM_RANK_2 = 47570;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // The holders HoldAura put in the map and the engine did not remove are the test's own, and leave the
            // map first.
            ~BareCreature()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`, as Unit::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
            }

            // The type the unit reports, so that the Silence row sees a player's.
            void SetType(uint8 typeId)
            {
                m_objectTypeId = typeId;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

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

    // A spell of the client's data as the scripts read it: its id and the base points of its three effects, which
    // each hold a dummy aura of that value.
    struct StoredSpell
    {
        ServerSpell row;
        SpellEffectEntry effects[MAX_EFFECT_INDEX];
        bool added;

        StoredSpell() : added(false) {}

        // Puts the spell `spellId` into the spell store, its effects added once.
        void Store(uint32 spellId, int32 points0, int32 points1, int32 points2)
        {
            int32 const points[MAX_EFFECT_INDEX] = { points0, points1, points2 };
            if (!added)
            {
                added = true;
                for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    effects[i] = SpellEffectEntry();
                    effects[i].SpellID = spellId;
                    effects[i].EffectIndex = SpellEffectIndex(i);
                    effects[i].Effect = SPELL_EFFECT_APPLY_AURA;
                    effects[i].EffectAura = SPELL_AURA_DUMMY;
                    effects[i].EffectBasePoints = points[i];
                    AddSpellEffectEntry(&effects[i]);
                }
            }
            row.Entry().ID = spellId;
            sSpellStore.SetEntry(spellId, &row.Entry());
        }

        // Takes the spell out of the spell store again.
        void Forget(uint32 spellId)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    };

    // Files a holder under `spellId` on `unit`: the zeroed storage stands for it, as HasAura reads the key alone.
    inline void Hold(BareCreature& unit, uint32 spellId, HolderStorage& storage)
    {
        unit.HoldAura(spellId, EmptyHolder(storage));
    }

    uint32 const SHADOWFORM = 15473;
    uint32 const SHADOWFORM_LOOK = 107903;
    uint32 const SHADOWFORM_GLYPHED_LOOK = 107904;
    uint32 const GLYPH_OF_SHADOW = 107906;

    /// The flags of a successful negative spell hit, which the talent's proc row names.
    uint32 const DEALT_HIT = PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT;

    // A Spell.dbc row with only its id, every other field 0; it is not in the spell store.
    inline SpellEntry& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    uint32 const VAMPIRIC_TOUCH = 34914;
    uint32 const SIN_AND_PUNISHMENT_RANK_1 = 87099;
    uint32 const SIN_AND_PUNISHMENT_RANK_2 = 87100;
}

#endif
