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

/// Tests of spells/data/SpellMgrEffects.cpp: which spell's direct hit is a bleed (IsBleedingHit). Each staged spell is
/// a bare row with effects of the test's own, whose mechanic stands on the effect or on the spell's categories row.

#include "support/TestHarness.h"

#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"

#include <cstddef>

namespace
{
    // Ids of the test's own, which no client row and no other test holds.
    uint32 const kBleedCategories = 990010;
    uint32 const kEffectBleed = 990011;
    uint32 const kSpellBleed = 990012;
    uint32 const kWeaponBleed = 990013;
    uint32 const kAuraBleed = 990014;
    uint32 const kOtherMechanic = 990015;
    uint32 const kPlain = 990016;
    uint32 const kSecondEffectBleed = 990017;

    SpellCategoriesEntry s_bleedCategories;

    // A bare spell row and the storage it lives in; the effect map holds the effects for good.
    struct StagedSpell
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
        SpellEffectEntry effects[MAX_EFFECT_INDEX];

        SpellEntry const& Entry() const { return *reinterpret_cast<SpellEntry const*>(bytes); }

        void Be(uint32 spellId, uint32 categoriesId)
        {
            for (unsigned char& byte : bytes)
            {
                byte = 0;
            }
            SpellEntry* row = reinterpret_cast<SpellEntry*>(bytes);
            row->ID = spellId;
            row->CategoriesID = categoriesId;
        }

        void Effect(uint32 index, uint32 effect, uint32 mechanic)
        {
            SpellEffectEntry& entry = effects[index];
            entry = SpellEffectEntry();
            entry.SpellID = Entry().ID;
            entry.EffectIndex = index;
            entry.Effect = effect;
            entry.EffectMechanic = mechanic;
            AddSpellEffectEntry(&entry);
        }
    };

    // One staged spell of one effect, built the first time it is asked for.
    SpellEntry const& Staged(StagedSpell& spell, uint32 spellId, uint32 categoriesId, uint32 effect, uint32 mechanic)
    {
        spell.Be(spellId, categoriesId);
        spell.Effect(0, effect, mechanic);
        return spell.Entry();
    }

    // The categories row whose mechanic is bleed, in the store while the test reads.
    struct BleedCategories
    {
        BleedCategories()
        {
            s_bleedCategories = SpellCategoriesEntry();
            s_bleedCategories.Mechanic = MECHANIC_BLEED;
            sSpellCategoriesStore.SetEntry(kBleedCategories, &s_bleedCategories);
        }

        ~BleedCategories() { sSpellCategoriesStore.SetEntry(kBleedCategories, NULL); }
    };
}

TEST(SpellMgrEffects_ASchoolDamageEffectWithTheBleedMechanicIsABleedingHit)
{
    static StagedSpell spell;
    CHECK(IsBleedingHit(&Staged(spell, kEffectBleed, 0, SPELL_EFFECT_SCHOOL_DAMAGE, MECHANIC_BLEED)));
}

TEST(SpellMgrEffects_TheSpellsBleedMechanicCountsForASchoolDamageEffectWithoutOne)
{
    BleedCategories categories;
    static StagedSpell spell;
    CHECK(IsBleedingHit(&Staged(spell, kSpellBleed, kBleedCategories, SPELL_EFFECT_SCHOOL_DAMAGE, 0)));
}

TEST(SpellMgrEffects_TheEffectsOwnMechanicOutranksTheSpells)
{
    BleedCategories categories;
    static StagedSpell spell;
    CHECK(!IsBleedingHit(&Staged(spell, kOtherMechanic, kBleedCategories, SPELL_EFFECT_SCHOOL_DAMAGE,
                                 MECHANIC_STUN)));
}

TEST(SpellMgrEffects_AnyEffectMayBeTheBleedingHit)
{
    static StagedSpell spell;
    spell.Be(kSecondEffectBleed, 0);
    spell.Effect(0, SPELL_EFFECT_APPLY_AURA, MECHANIC_BLEED);
    spell.Effect(1, SPELL_EFFECT_SCHOOL_DAMAGE, MECHANIC_BLEED);
    CHECK(IsBleedingHit(&spell.Entry()));
}

TEST(SpellMgrEffects_AWeaponStrikeOrAnAuraThatBleedsIsNoBleedingHit)
{
    BleedCategories categories;
    static StagedSpell weapon;
    static StagedSpell aura;
    CHECK(!IsBleedingHit(&Staged(weapon, kWeaponBleed, kBleedCategories, SPELL_EFFECT_WEAPON_DAMAGE, 0)));
    CHECK(!IsBleedingHit(&Staged(aura, kAuraBleed, 0, SPELL_EFFECT_APPLY_AURA, MECHANIC_BLEED)));
}

TEST(SpellMgrEffects_AHitWithoutTheMechanicIsNoBleedingHit)
{
    static StagedSpell spell;
    CHECK(!IsBleedingHit(&Staged(spell, kPlain, 0, SPELL_EFFECT_SCHOOL_DAMAGE, 0)));
}
