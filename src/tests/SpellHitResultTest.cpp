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

/// UnitCombat::SpellHitResult for a unit that is its own victim.
///
/// The unit is a bare Creature with its update fields allocated: no map, no template, no AI.
/// A second unit cannot stand in as a victim here: Creature::IsImmuneToSpell reads the creature
/// template for any victim that is not the caster.
/// Its subtype is PET so that MagicSpellHitResult's level read (Creature::GetLevelForTarget ->
/// IsWorldBoss) answers without a creature template. The spell is a Spell.dbc row built as the
/// loader builds it, fire school, with a SpellCategories row whose DefenseType is MAGIC, and no
/// Spell.dbc store entry, so IsPositiveSpell answers false. The unit's spell hit chance is
/// lowered by 100 points, which clamps MagicSpellHitResult's hit chance to 1%: a roll misses
/// 99 times in 100, so a result that never misses over many seeded calls was never rolled.
///
/// For the reflect check the unit carries one SPELL_AURA_REFLECT_SPELLS aura of amount 100. An
/// `Aura` cannot be constructed in this binary (its constructor reaches the spell stores and a
/// holder), so it is zeroed storage the size of one with only its modifier's amount written:
/// the reflect check reads nothing else of it (UnitAuras::GetTotalAuraModifier reads
/// `GetModifier()->m_amount`), and the unit holds no aura holder, so the PROC_EX_REFLECT proc it
/// fires walks an empty holder map.

#include "support/TestHarness.h"
#include "combat/ForcedMeleeOutcome.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/RNGen.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <utility>

namespace
{
    const uint32 kSpellFire = 93701;
    const uint32 kCategoriesMagic = 93701;
    const int kCalls = 200;

    // SpellCategories.dbc row: { Category, DefenseType, DispelType, Mechanic, PreventionType,
    // StartRecoveryCategory }.
    SpellCategoriesEntry s_catMagic = { 0, SPELL_DAMAGE_CLASS_MAGIC, 0, 0, 0, 0 };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    SpellRowStorage s_row = {};

    struct AuraStorage
    {
        alignas(Aura) unsigned char bytes[sizeof(Aura)];
    };

    AuraStorage s_reflect = {};
    AuraStorage s_mechanic = {};

    // The spells of the magic hit and resist checks: a fire spell with a dummy effect (binary: resistance can wholly
    // resist it), a fire spell with one school damage effect (pure damage), and a pure damage spell whose category
    // holds the root mechanic. Each has its SpellEffect row in the effect map, kept alive here.
    const uint32 kSpellBinary = 93702;
    const uint32 kSpellPure = 93703;
    const uint32 kSpellRoot = 93704;
    const uint32 kCategoriesRoot = 93704;
    SpellCategoriesEntry s_catRoot = { 0, SPELL_DAMAGE_CLASS_MAGIC, 0, MECHANIC_ROOT, 0, 0 };
    SpellRowStorage s_binaryRow = {};
    SpellRowStorage s_pureRow = {};
    SpellRowStorage s_rootRow = {};
    SpellEffectEntry s_binaryEffect = {};
    SpellEffectEntry s_pureEffect = {};
    SpellEffectEntry s_rootEffect = {};

    SpellEntry const* MakeSpell(SpellRowStorage& storage, uint32 id, uint32 categories, SpellEffectEntry& effect,
                                uint32 effectType)
    {
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        if (row->ID != id)
        {
            row->ID = id;
            row->CategoriesID = categories;
            row->SchoolMask = SPELL_SCHOOL_MASK_FIRE;
            effect.SpellID = id;
            effect.EffectIndex = 0;
            effect.Effect = effectType;
            AddSpellEffectEntry(&effect);
        }
        return row;
    }

    SpellEntry const* BinarySpell()
    {
        sSpellCategoriesStore.SetEntry(kCategoriesMagic, &s_catMagic);
        return MakeSpell(s_binaryRow, kSpellBinary, kCategoriesMagic, s_binaryEffect, SPELL_EFFECT_DUMMY);
    }

    SpellEntry const* PureSpell()
    {
        sSpellCategoriesStore.SetEntry(kCategoriesMagic, &s_catMagic);
        return MakeSpell(s_pureRow, kSpellPure, kCategoriesMagic, s_pureEffect, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    // Two spells with the client's sure-interrupt bit: one with an interrupt effect, one with damage alone
    const uint32 kSpellInterrupt = 93705;
    const uint32 kSpellStrike = 93706;
    SpellRowStorage s_interruptRow = {};
    SpellRowStorage s_strikeRow = {};
    SpellEffectEntry s_interruptEffect = {};
    SpellEffectEntry s_strikeEffect = {};

    SpellEntry const* WithSureBit(SpellRowStorage& storage, uint32 id, SpellEffectEntry& effect, uint32 effectType)
    {
        sSpellCategoriesStore.SetEntry(kCategoriesMagic, &s_catMagic);
        SpellEntry const* spell = MakeSpell(storage, id, kCategoriesMagic, effect, effectType);
        reinterpret_cast<SpellEntry*>(storage.bytes)->AttributesExG = SPELL_ATTR_EX7_SURE_INTERRUPT;
        return spell;
    }

    // The same pair as melee attacks
    const uint32 kCategoriesMelee = 93707;
    const uint32 kSpellKick = 93707;
    const uint32 kSpellBlow = 93708;
    SpellCategoriesEntry s_catMelee = { 0, SPELL_DAMAGE_CLASS_MELEE, 0, 0, 0, 0 };
    SpellRowStorage s_kickRow = {};
    SpellRowStorage s_blowRow = {};
    SpellEffectEntry s_kickEffect = {};
    SpellEffectEntry s_blowEffect = {};
    Combat::ForcedOutcome s_forced = Combat::ForcedOutcome::Hit;

    bool ForceIt(ObjectGuid, ObjectGuid, Combat::ForcedRoll roll, Combat::ForcedOutcome& outcome, int32)
    {
        outcome = s_forced;
        return roll == Combat::ForcedRoll::SpecialHit;
    }

    SpellEntry const* MeleeWithSureBit(SpellRowStorage& storage, uint32 id, SpellEffectEntry& effect, uint32 effectType)
    {
        sSpellCategoriesStore.SetEntry(kCategoriesMelee, &s_catMelee);
        SpellEntry const* spell = MakeSpell(storage, id, kCategoriesMelee, effect, effectType);
        reinterpret_cast<SpellEntry*>(storage.bytes)->AttributesExG = SPELL_ATTR_EX7_SURE_INTERRUPT;
        return spell;
    }

    SpellEntry const* RootSpell()
    {
        sSpellCategoriesStore.SetEntry(kCategoriesRoot, &s_catRoot);
        return MakeSpell(s_rootRow, kSpellRoot, kCategoriesRoot, s_rootEffect, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    /// A REFLECT_SPELLS aura whose only written field is its amount: a 100% reflect chance.
    Aura* ReflectEverything()
    {
        Aura* aura = reinterpret_cast<Aura*>(s_reflect.bytes);
        aura->GetModifier()->m_amount = 100;
        return aura;
    }

    SpellEntry const* FireSpell()
    {
        static bool seeded = false;
        SpellEntry* row = reinterpret_cast<SpellEntry*>(s_row.bytes);
        if (!seeded)
        {
            seeded = true;
            sSpellCategoriesStore.SetEntry(kCategoriesMagic, &s_catMagic);
            row->ID = kSpellFire;
            row->CategoriesID = kCategoriesMagic;
            row->SchoolMask = SPELL_SCHOOL_MASK_FIRE;
        }
        return row;
    }

    class BareUnit : public Creature
    {
        public:
            BareUnit() : Creature(CREATURE_SUBTYPE_PET)
            {
                _InitValues();
                Combat().m_modSpellHitChance = -100.0f;
            }

            /// Unit::CleanupsBeforeDelete runs the in-world teardown only for an object whose
            /// update fields exist; this one was never in a world, so they go first.
            ~BareUnit()
            {
                Auras().ByType(SPELL_AURA_REFLECT_SPELLS).clear();
                Auras().ByType(SPELL_AURA_MOD_MECHANIC_RESISTANCE).clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            /// Puts the aura on the unit's REFLECT_SPELLS list, where the reflect check reads it.
            void Carry(Aura* reflect)
            {
                Auras().ByType(SPELL_AURA_REFLECT_SPELLS).push_back(reflect);
            }

            /// Puts a mechanic resistance of 100 to `mechanic` on the unit.
            void CarryMechanicResistance(uint32 mechanic)
            {
                Aura* aura = reinterpret_cast<Aura*>(s_mechanic.bytes);
                aura->GetModifier()->m_amount = 100;
                aura->GetModifier()->m_miscvalue = int32(mechanic);
                Auras().ByType(SPELL_AURA_MOD_MECHANIC_RESISTANCE).push_back(aura);
            }

            /// Sets the unit's spell hit chance modifier (a bare unit starts at -100).
            void SetSpellHit(float percent) { Combat().m_modSpellHitChance = percent; }
    };

    /// How many of kCalls seeded calls answered `result`.
    int Count(Unit& unit, SpellHitFor hitFor, SpellMissInfo result, bool canReflect = false,
              SpellEntry const* spell = nullptr)
    {
        if (!spell)
        {
            spell = FireSpell();
        }
        RNG::Seed(1949);
        int n = 0;
        for (int i = 0; i < kCalls; ++i)
        {
            if (unit.Combat().SpellHitResult(&unit, spell, canReflect, hitFor) == result)
            {
                ++n;
            }
        }
        return n;
    }
}

TEST(SpellHitResult_TheSpellIsBuiltAsMagic)
{
    SpellEntry const* spell = FireSpell();
    CHECK_EQ(spell->GetDmgClass(), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    CHECK(!IsPositiveSpell(spell->ID));
}

TEST(SpellHitResult_ASelfCastHitsItsCasterWithoutARoll)
{
    BareUnit unit;
    CHECK_EQ(Count(unit, SpellHitFor::Cast, SPELL_MISS_NONE), kCalls);
}

TEST(SpellHitResult_ASelfCastMeetsItsCastersReflectionFirst)
{
    BareUnit unit;
    unit.Carry(ReflectEverything());
    CHECK_EQ(unit.Auras().GetTotalAuraModifier(SPELL_AURA_REFLECT_SPELLS), 100);
    CHECK_EQ(Count(unit, SpellHitFor::Cast, SPELL_MISS_REFLECT, true), kCalls);
    CHECK_EQ(Count(unit, SpellHitFor::Cast, SPELL_MISS_NONE, false), kCalls);
}

TEST(SpellHitResult_AReflectionStillRollsAgainstItsCaster)
{
    BareUnit unit;
    const int misses = Count(unit, SpellHitFor::Reflection, SPELL_MISS_MISS);
    const int hits = Count(unit, SpellHitFor::Reflection, SPELL_MISS_NONE);
    CHECK(misses > kCalls / 2);
    CHECK_EQ(misses + hits, kCalls);
}

TEST(SpellHitResult_ASelfCastKeepsItsSchoolImmunity)
{
    BareUnit unit;
    unit.Auras().ApplySpellImmune(0, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_FIRE, true);
    CHECK_EQ(Count(unit, SpellHitFor::Cast, SPELL_MISS_IMMUNE), kCalls);
}

TEST(SpellHitResult_ASelfCastKeepsItsDamageImmunity)
{
    BareUnit unit;
    unit.Auras().ApplySpellImmune(0, IMMUNITY_DAMAGE, SPELL_SCHOOL_MASK_FIRE, true);
    CHECK(!unit.IsImmuneToSpell(FireSpell(), true));
    CHECK_EQ(Count(unit, SpellHitFor::Cast, SPELL_MISS_IMMUNE), kCalls);
}

// A caster that misses nearly always (-100 hit) shows Miss, never Resist: the hit roll is the only one rolled while
// the victim holds no mechanic, dispel or school resistance.
TEST(SpellHitResult_AFailedHitRollIsAMissNeverAResist)
{
    BareUnit unit;
    CHECK(Count(unit, SpellHitFor::Reflection, SPELL_MISS_MISS, false, BinarySpell()) > kCalls / 2);
    CHECK_EQ(Count(unit, SpellHitFor::Reflection, SPELL_MISS_RESIST, false, BinarySpell()), 0);
}

// A victim that resists the spell's mechanic wholly shows Resist and never Miss when the hit roll cannot fail.
TEST(SpellHitResult_AMechanicResistanceShowsAsAResistNotAMiss)
{
    BareUnit unit;
    unit.SetSpellHit(100.0f);
    unit.CarryMechanicResistance(MECHANIC_ROOT);
    CHECK_EQ(Count(unit, SpellHitFor::Reflection, SPELL_MISS_RESIST, false, RootSpell()), kCalls);
    CHECK_EQ(Count(unit, SpellHitFor::Reflection, SPELL_MISS_MISS, false, RootSpell()), 0);
    // another mechanic's spell is not resisted by it
    CHECK_EQ(Count(unit, SpellHitFor::Reflection, SPELL_MISS_RESIST, false, BinarySpell()), 0);
}

TEST(SpellHitResult_ASpellWithANonDamageEffectIsNeverResistedByNoResistance)
{
    BareUnit unit;
    unit.SetSpellHit(100.0f);
    CHECK_EQ(Count(unit, SpellHitFor::Reflection, SPELL_MISS_RESIST, false, BinarySpell()), 0);
}

TEST(SpellHitResult_ASpellWithANonDamageEffectCanBeResistedByResistance)
{
    BareUnit unit;
    unit.SetSpellHit(100.0f);
    unit.SetResistance(SPELL_SCHOOL_FIRE, 10000);
    int const resisted = Count(unit, SpellHitFor::Reflection, SPELL_MISS_RESIST, false, BinarySpell());
    CHECK(resisted > 0);
    CHECK(resisted < kCalls);
    CHECK_EQ(Count(unit, SpellHitFor::Reflection, SPELL_MISS_MISS, false, BinarySpell()), 0);
}

TEST(SpellHitResult_APureDamageSpellIsNeverResistedByResistance)
{
    BareUnit unit;
    unit.SetSpellHit(100.0f);
    unit.SetResistance(SPELL_SCHOOL_FIRE, 10000);
    CHECK_EQ(Count(unit, SpellHitFor::Reflection, SPELL_MISS_RESIST, false, PureSpell()), 0);
    CHECK_EQ(Count(unit, SpellHitFor::Reflection, SPELL_MISS_NONE, false, PureSpell()), kCalls);
}

TEST(SpellHitResult_AnInterruptWithTheSureBitNeverMisses)
{
    BareUnit unit;
    SpellEntry const* interrupt = WithSureBit(s_interruptRow, kSpellInterrupt, s_interruptEffect,
                                              SPELL_EFFECT_INTERRUPT_CAST);
    CHECK_EQ(Count(unit, SpellHitFor::Reflection, SPELL_MISS_MISS, false, interrupt), 0);
    // the bit on a spell that interrupts nothing changes nothing
    SpellEntry const* strike = WithSureBit(s_strikeRow, kSpellStrike, s_strikeEffect, SPELL_EFFECT_SCHOOL_DAMAGE);
    CHECK(Count(unit, SpellHitFor::Reflection, SPELL_MISS_MISS, false, strike) > kCalls / 2);
}

TEST(SpellHitResult_AnInterruptWithTheSureBitIsNeitherDodgedNorParried)
{
    BareUnit unit;
    SpellEntry const* kick = MeleeWithSureBit(s_kickRow, kSpellKick, s_kickEffect, SPELL_EFFECT_INTERRUPT_CAST);
    SpellEntry const* blow = MeleeWithSureBit(s_blowRow, kSpellBlow, s_blowEffect, SPELL_EFFECT_SCHOOL_DAMAGE);
    Combat::SetForcedOutcomeSource(&ForceIt);
    std::pair<Combat::ForcedOutcome, SpellMissInfo> const rolls[] =
    {
        { Combat::ForcedOutcome::Miss, SPELL_MISS_MISS },
        { Combat::ForcedOutcome::Dodge, SPELL_MISS_DODGE },
        { Combat::ForcedOutcome::Parry, SPELL_MISS_PARRY },
    };
    for (auto const& roll : rolls)
    {
        s_forced = roll.first;
        CHECK_EQ(int(unit.Combat().SpellHitResult(&unit, kick, false, SpellHitFor::Reflection)), int(SPELL_MISS_NONE));
        CHECK_EQ(int(unit.Combat().SpellHitResult(&unit, blow, false, SpellHitFor::Reflection)), int(roll.second));
    }
    Combat::SetForcedOutcomeSource(nullptr);
}
