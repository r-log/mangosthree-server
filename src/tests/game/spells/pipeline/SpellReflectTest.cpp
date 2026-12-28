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

/// Which spells a reflect can send back (Spell::CanBeReflected): an area spell is none of them. The spells are rows of
/// the test's own, which stay in the stores for the rest of the run.

#include "support/TestHarness.h"

#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "spells/pipeline/Spell.h"

namespace
{
    uint32 const MAGIC_CATEGORIES = 94430;

    struct RowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    /// A magic damage spell whose one effect takes the two implicit target modes.
    SpellEntry const& MagicStrike(RowStorage& storage, SpellEffectEntry& effect, uint32 spellId, uint32 targetA,
                                  uint32 targetB)
    {
        static SpellCategoriesEntry magic = {};
        magic.DefenseType = SPELL_DAMAGE_CLASS_MAGIC;
        sSpellCategoriesStore.SetEntry(MAGIC_CATEGORIES, &magic);

        effect = SpellEffectEntry();
        effect.SpellID = spellId;
        effect.EffectIndex = EFFECT_INDEX_0;
        effect.Effect = SPELL_EFFECT_SCHOOL_DAMAGE;
        effect.ImplicitTarget_0 = targetA;
        effect.ImplicitTarget_1 = targetB;
        AddSpellEffectEntry(&effect);

        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        row->CategoriesID = MAGIC_CATEGORIES;
        return *row;
    }
}

TEST(SpellReflect_ASpellAimedAtOneUnitIsReflectedAndAnAreaSpellIsNot)
{
    static RowStorage singleRow = {}, areaRow = {};
    static SpellEffectEntry singleEffect, areaEffect;
    CHECK(Spell::CanBeReflected(MagicStrike(singleRow, singleEffect, 94431, TARGET_CHAIN_DAMAGE, 0)));
    CHECK(!Spell::CanBeReflected(MagicStrike(areaRow, areaEffect, 94432, TARGET_DYNAMIC_OBJECT_COORDINATES,
                                             TARGET_ALL_ENEMY_IN_AREA)));
}
