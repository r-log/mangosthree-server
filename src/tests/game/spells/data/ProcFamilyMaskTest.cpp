/**
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

/// Which spells a class mask of a proc aura takes (Spells::ProcMaskTakesSpell), and SpellMgr::IsSpellCanAffectSpell:
/// a spell without class options is in no modifier's mask, and a class family's mask names spells of that family only.

#include "support/TestHarness.h"

#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/AuraRuleTables.h"

namespace
{
    uint32 const kDruidOptions = 990101;
    uint32 const kMageOptions = 990102;
    uint32 const kDruidAura = 990103;
    uint32 const kDruidSpell = 990104;
    uint32 const kMageSpell = 990105;
    uint64 const kBit = 0x1;

    SpellClassOptionsEntry s_druidOptions;
    SpellClassOptionsEntry s_mageOptions;
    ServerSpell s_aura;
    ServerSpell s_druid;
    ServerSpell s_mage;

    void Store(ServerSpell& spell, uint32 id, uint32 options)
    {
        SpellEntry& row = spell.Entry();
        row.ID = id;
        row.ClassOptionsID = options;
    }

    void StoreRows()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        s_druidOptions.SpellClassSet = SPELLFAMILY_DRUID;
        s_druidOptions.SpellClassMask = ClassFamilyMask(kBit);
        sSpellClassOptionsStore.SetEntry(kDruidOptions, &s_druidOptions);
        s_mageOptions.SpellClassSet = SPELLFAMILY_MAGE;
        s_mageOptions.SpellClassMask = ClassFamilyMask(kBit);
        sSpellClassOptionsStore.SetEntry(kMageOptions, &s_mageOptions);
        Store(s_aura, kDruidAura, kDruidOptions);
        Store(s_druid, kDruidSpell, kDruidOptions);
        Store(s_mage, kMageSpell, kMageOptions);
        s_aura.effect.SpellID = kDruidAura;
        s_aura.effect.EffectIndex = EFFECT_INDEX_0;
        s_aura.effect.EffectSpellClassMask = ClassFamilyMask(kBit);
        AddSpellEffectEntry(&s_aura.effect);
    }
}

TEST(ProcFamilyMask_ASpellWithoutClassOptionsIsInNoModifiersMask)
{
    StoreRows();
    ServerSpell classless;
    ClassFamilyMask const mask(kBit);
    CHECK(!Spells::ProcMaskTakesSpell(classless.Entry(), mask, SPELLFAMILY_DRUID, true, false));
    CHECK(!Spells::ProcMaskTakesSpell(classless.Entry(), mask, SPELLFAMILY_DRUID, true, true));
    CHECK(Spells::ProcMaskTakesSpell(classless.Entry(), mask, SPELLFAMILY_DRUID, false, false));
}

TEST(ProcFamilyMask_WithoutARowAClassFamilysMaskTakesItsOwnFamilyOnly)
{
    StoreRows();
    ClassFamilyMask const mask(kBit);
    CHECK(Spells::ProcMaskTakesSpell(s_druid.Entry(), mask, SPELLFAMILY_DRUID, false, false));
    CHECK(!Spells::ProcMaskTakesSpell(s_mage.Entry(), mask, SPELLFAMILY_DRUID, false, false));
    CHECK(Spells::ProcMaskTakesSpell(s_mage.Entry(), mask, SPELLFAMILY_DRUID, false, true));
    CHECK(Spells::ProcMaskTakesSpell(s_mage.Entry(), mask, SPELLFAMILY_GENERIC, false, false));
}

TEST(ProcFamilyMask_ASpellAffectsSpellsOfItsOwnFamilyOnly)
{
    StoreRows();
    CHECK(sSpellMgr.IsSpellCanAffectSpell(&s_aura.Entry(), &s_druid.Entry()));
    CHECK(!sSpellMgr.IsSpellCanAffectSpell(&s_aura.Entry(), &s_mage.Entry()));
}
