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

/// Tests of the three attack-speed auras the shaman round gives a handler, outside any class script: aura 319
/// (SPELL_AURA_MOD_MELEE_ATTACK_SPEED, Windfury Totem's melee half) scales the main-hand and the off-hand attack time,
/// aura 320 (SPELL_AURA_MOD_RANGED_ATTACK_SPEED, its ranged half) the ranged one, and aura 342
/// (SPELL_AURA_MOD_ATTACKSPEED_2, Earth Shock's slow) all three, each as Unit::ApplyAttackTimePercentMod gives them, and
/// each removal gives the times back. The unit is a bare creature with its own guid (update fields allocated; no map,
/// template or AI) that holds three attack times; a holder with one aura of a test-only spell is made through
/// CreateAura and its modifier applied and removed by the call the game makes for an aura. Scenarios 1610 and 1611
/// record the totem's haste on a player and Earth Shock's slow on a creature.

#include "support/TestHarness.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"

#include <cmath>

using namespace ShamanTests;

namespace
{
    // The test-only spells, one aura each at effect 0 on an enemy; no client spell holds these ids.
    uint32 const kMeleeSpeedSpell = 9422001;
    uint32 const kRangedSpeedSpell = 9422002;
    uint32 const kBothSpeedSpell = 9422003;

    // The attack times a test unit holds before any aura, in milliseconds: a two-hand main hand, an off hand and a bow.
    float const kMainTime = 3000.0f;
    float const kOffTime = 1500.0f;
    float const kRangedTime = 2500.0f;

    struct StoredSpell
    {
        ServerSpell spell;
    };

    // Puts `spellId` into the stores once, with one aura of `aura` at effect 0; no other test reads it.
    SpellEntry const* StoreAttackSpeed(StoredSpell& rows, uint32 spellId, AuraType aura)
    {
        if (rows.spell.Entry().ID == spellId)
        {
            return &rows.spell.Entry();
        }
        rows.spell.Entry().ID = spellId;
        rows.spell.effect.SpellID = spellId;
        rows.spell.effect.EffectIndex = EFFECT_INDEX_0;
        rows.spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        rows.spell.effect.EffectAura = aura;
        rows.spell.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
        AddSpellEffectEntry(&rows.spell.effect);
        return &rows.spell.Entry();
    }

    SpellEntry const* MeleeSpeedSpell()
    {
        static StoredSpell rows;
        return StoreAttackSpeed(rows, kMeleeSpeedSpell, SPELL_AURA_MOD_MELEE_ATTACK_SPEED);
    }

    SpellEntry const* RangedSpeedSpell()
    {
        static StoredSpell rows;
        return StoreAttackSpeed(rows, kRangedSpeedSpell, SPELL_AURA_MOD_RANGED_ATTACK_SPEED);
    }

    SpellEntry const* BothSpeedSpell()
    {
        static StoredSpell rows;
        return StoreAttackSpeed(rows, kBothSpeedSpell, SPELL_AURA_MOD_ATTACKSPEED_2);
    }

    // A holder of `spell` on `unit` with one aura of `amount` at effect 0, made as the game makes one, not yet applied.
    SpellAuraHolder* HolderOf(SpellEntry const* spell, Unit& unit, int32 amount)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &unit, NULL, NULL, NULL);
        int32 basePoints = amount;
        holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &basePoints, holder, &unit), EFFECT_INDEX_0);
        return holder;
    }

    Aura* AuraOf(SpellAuraHolder& holder)
    {
        return holder.GetAuraByEffectIndex(EFFECT_INDEX_0);
    }

    // A creature of its own guid that holds the three attack times above and no aura.
    class SwingUnit : public BareCreature
    {
        public:
            explicit SwingUnit(uint32 counter)
            {
                Be(50249, counter);
                SetFloatValue(UNIT_FIELD_BASEATTACKTIME + BASE_ATTACK, kMainTime);
                SetFloatValue(UNIT_FIELD_BASEATTACKTIME + OFF_ATTACK, kOffTime);
                SetFloatValue(UNIT_FIELD_BASEATTACKTIME + RANGED_ATTACK, kRangedTime);
            }

            float Time(WeaponAttackType attack) const
            {
                return GetFloatValue(UNIT_FIELD_BASEATTACKTIME + attack);
            }

            // The time the weapon itself has: the field over the speed percent the auras moved, the number the swing
            // damage reads (Unit::GetAttackTime without its cast to whole milliseconds).
            float WeaponTime(WeaponAttackType attack) const
            {
                return Time(attack) / m_modAttackSpeedPct[attack];
            }
    };

    bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 0.01f;
    }

    // Whether the unit holds the three times of the start, as before any aura.
    bool AtStart(SwingUnit const& unit)
    {
        return Near(unit.Time(BASE_ATTACK), kMainTime) && Near(unit.Time(OFF_ATTACK), kOffTime) &&
               Near(unit.Time(RANGED_ATTACK), kRangedTime);
    }

    // Whether the weapon's own time of each attack type is the one of the start, whatever the auras did to the field.
    bool WeaponsAtStart(SwingUnit const& unit)
    {
        return Near(unit.WeaponTime(BASE_ATTACK), kMainTime) && Near(unit.WeaponTime(OFF_ATTACK), kOffTime) &&
               Near(unit.WeaponTime(RANGED_ATTACK), kRangedTime);
    }
}

TEST(ShamanAttackSpeed_Aura319ScalesTheMainAndTheOffHandAndLeavesTheRangedTime)
{
    SwingUnit unit(1);
    REQUIRE(AtStart(unit));
    SpellAuraHolder* holder = HolderOf(MeleeSpeedSpell(), unit, 10);
    Aura* aura = AuraOf(*holder);
    REQUIRE(aura != NULL);
    CHECK_EQ(uint32(aura->GetModifier()->m_auraname), uint32(SPELL_AURA_MOD_MELEE_ATTACK_SPEED));
    CHECK_EQ(aura->GetModifier()->m_amount, int32(10));

    // Windfury Totem's +10: the main hand and the off hand swing in 1 / 1.10 of the time, the bow does not.
    aura->ApplyModifier(true, true);
    CHECK(Near(unit.Time(BASE_ATTACK), kMainTime * 100.0f / 110.0f));
    CHECK(Near(unit.Time(OFF_ATTACK), kOffTime * 100.0f / 110.0f));
    CHECK(Near(unit.Time(RANGED_ATTACK), kRangedTime));
    CHECK(WeaponsAtStart(unit));

    aura->ApplyModifier(false, true);
    CHECK(AtStart(unit));
    CHECK(WeaponsAtStart(unit));
    delete holder;
}

TEST(ShamanAttackSpeed_Aura320ScalesTheRangedTimeAndLeavesTheMeleeOnes)
{
    SwingUnit unit(2);
    REQUIRE(AtStart(unit));
    SpellAuraHolder* holder = HolderOf(RangedSpeedSpell(), unit, 10);
    Aura* aura = AuraOf(*holder);
    REQUIRE(aura != NULL);
    CHECK_EQ(uint32(aura->GetModifier()->m_auraname), uint32(SPELL_AURA_MOD_RANGED_ATTACK_SPEED));

    aura->ApplyModifier(true, true);
    CHECK(Near(unit.Time(BASE_ATTACK), kMainTime));
    CHECK(Near(unit.Time(OFF_ATTACK), kOffTime));
    CHECK(Near(unit.Time(RANGED_ATTACK), kRangedTime * 100.0f / 110.0f));
    CHECK(WeaponsAtStart(unit));

    aura->ApplyModifier(false, true);
    CHECK(AtStart(unit));
    CHECK(WeaponsAtStart(unit));
    delete holder;
}

TEST(ShamanAttackSpeed_Aura342SlowsAllThreeAttackTimesAndTheRemovalGivesThemBack)
{
    SwingUnit unit(3);
    REQUIRE(AtStart(unit));
    SpellAuraHolder* holder = HolderOf(BothSpeedSpell(), unit, -20);
    Aura* aura = AuraOf(*holder);
    REQUIRE(aura != NULL);
    CHECK_EQ(uint32(aura->GetModifier()->m_auraname), uint32(SPELL_AURA_MOD_ATTACKSPEED_2));
    CHECK_EQ(aura->GetModifier()->m_amount, int32(-20));

    // Earth Shock's and Thunder Clap's -20: every swing takes the engine's 20 percent more time (x 1.20), as the
    // attack-speed auras that hold a negative amount already give.
    aura->ApplyModifier(true, true);
    CHECK(Near(unit.Time(BASE_ATTACK), kMainTime * 1.2f));
    CHECK(Near(unit.Time(OFF_ATTACK), kOffTime * 1.2f));
    CHECK(Near(unit.Time(RANGED_ATTACK), kRangedTime * 1.2f));
    CHECK(WeaponsAtStart(unit));

    aura->ApplyModifier(false, true);
    CHECK(AtStart(unit));
    CHECK(WeaponsAtStart(unit));
    delete holder;
}

TEST(ShamanAttackSpeed_AnAmountOfNothingMovesNoTime)
{
    // Runic Corruption's, Improved Blood Presence's and Retribution Aura Overflow's auras of these types hold 0.
    SwingUnit unit(4);
    SpellAuraHolder* melee = HolderOf(MeleeSpeedSpell(), unit, 0);
    SpellAuraHolder* ranged = HolderOf(RangedSpeedSpell(), unit, 0);
    SpellAuraHolder* both = HolderOf(BothSpeedSpell(), unit, 0);
    for (SpellAuraHolder* holder : { melee, ranged, both })
    {
        AuraOf(*holder)->ApplyModifier(true, true);
        CHECK(AtStart(unit));
    }
    for (SpellAuraHolder* holder : { melee, ranged, both })
    {
        AuraOf(*holder)->ApplyModifier(false, true);
        CHECK(AtStart(unit));
        delete holder;
    }
}

TEST(ShamanAttackSpeed_TwoTenPercentBuffsMultiplyAndEachRemovalLeavesTheOther)
{
    // Windfury Totem and Improved Icy Talons both hold a 319 of +10: the times multiply (1 / 1.21), which the rules of
    // stacking, not the handler, may change later.
    SwingUnit unit(5);
    SpellAuraHolder* first = HolderOf(MeleeSpeedSpell(), unit, 10);
    SpellAuraHolder* second = HolderOf(MeleeSpeedSpell(), unit, 10);
    AuraOf(*first)->ApplyModifier(true, true);
    AuraOf(*second)->ApplyModifier(true, true);
    CHECK(Near(unit.Time(BASE_ATTACK), kMainTime / 1.21f));
    CHECK(Near(unit.Time(OFF_ATTACK), kOffTime / 1.21f));
    CHECK(Near(unit.Time(RANGED_ATTACK), kRangedTime));

    AuraOf(*first)->ApplyModifier(false, true);
    CHECK(Near(unit.Time(BASE_ATTACK), kMainTime * 100.0f / 110.0f));
    CHECK(Near(unit.Time(OFF_ATTACK), kOffTime * 100.0f / 110.0f));

    AuraOf(*second)->ApplyModifier(false, true);
    CHECK(AtStart(unit));
    CHECK(WeaponsAtStart(unit));
    delete first;
    delete second;
}

TEST(ShamanAttackSpeed_AHasteAndASlowTogetherLeaveTheStartWhicheverEndsFirst)
{
    // Windfury Totem's melee haste and Earth Shock's slow on one unit: x 1.20 / 1.10 on the melee times, x 1.20 on the
    // ranged one (the totem's ranged half is aura 320, left out here); ended in either order they leave the start.
    for (bool hasteFirst : { true, false })
    {
        SwingUnit unit(hasteFirst ? 6 : 7);
        SpellAuraHolder* haste = HolderOf(MeleeSpeedSpell(), unit, 10);
        SpellAuraHolder* slow = HolderOf(BothSpeedSpell(), unit, -20);
        AuraOf(*haste)->ApplyModifier(true, true);
        AuraOf(*slow)->ApplyModifier(true, true);
        CHECK(Near(unit.Time(BASE_ATTACK), kMainTime * 1.2f / 1.1f));
        CHECK(Near(unit.Time(OFF_ATTACK), kOffTime * 1.2f / 1.1f));
        CHECK(Near(unit.Time(RANGED_ATTACK), kRangedTime * 1.2f));
        CHECK(WeaponsAtStart(unit));

        AuraOf(hasteFirst ? *haste : *slow)->ApplyModifier(false, true);
        AuraOf(hasteFirst ? *slow : *haste)->ApplyModifier(false, true);
        CHECK(AtStart(unit));
        CHECK(WeaponsAtStart(unit));
        delete haste;
        delete slow;
    }
}
