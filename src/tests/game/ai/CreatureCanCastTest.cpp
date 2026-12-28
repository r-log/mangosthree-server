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

/// A silenced or pacified creature refuses a spell whose prevention type holds that bit: the client data's types 3 and
/// 7 carry both.

#include "support/TestHarness.h"
#include "ai/CreatureAI.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/creature/Creature.h"

namespace
{
    class SilencedCreature : public Creature
    {
        public:
            explicit SilencedCreature(uint32 flag) : Creature(CREATURE_SUBTYPE_GENERIC)
            {
                _InitValues();
                SetFlag(UNIT_FIELD_FLAGS, flag);
            }

            ~SilencedCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // What the AI answers for a spell of this prevention type; an allowed spell goes on to the range row it lacks.
    CanCastResult Asked(uint32 flag, uint32 categoriesId, uint32 preventionType)
    {
        static SpellCategoriesEntry categories[8] = {};
        categories[preventionType].PreventionType = preventionType;
        sSpellCategoriesStore.SetEntry(categoriesId, &categories[preventionType]);

        // in the store, as the cost check asks for; the store keeps the row for the rest of the run
        static SpellRowStorage rows[8] = {};
        SpellEntry* spell = reinterpret_cast<SpellEntry*>(rows[preventionType].bytes);
        spell->ID = categoriesId;
        sSpellStore.SetEntry(categoriesId, spell);
        spell->CategoriesID = categoriesId;
        spell->AttributesExB = SPELL_ATTR_EX2_IGNORE_LOS;

        SilencedCreature creature(flag);
        CreatureAI ai(&creature);
        return ai.CanCastSpell(&creature, spell, false);
    }
}

TEST(CreatureCanCast_ASilenceStopsEveryPreventionTypeThatHoldsItsBit)
{
    CHECK_EQ(Asked(UNIT_FLAG_SILENCED, 94301, 1), CAST_FAIL_STATE);
    CHECK_EQ(Asked(UNIT_FLAG_SILENCED, 94303, 3), CAST_FAIL_STATE);
    CHECK_EQ(Asked(UNIT_FLAG_SILENCED, 94307, 7), CAST_FAIL_STATE);
    CHECK_EQ(Asked(UNIT_FLAG_SILENCED, 94302, 2), CAST_FAIL_OTHER);
    CHECK_EQ(Asked(UNIT_FLAG_PACIFIED, 94303, 3), CAST_FAIL_STATE);
    CHECK_EQ(Asked(UNIT_FLAG_PACIFIED, 94301, 1), CAST_FAIL_OTHER);
}
