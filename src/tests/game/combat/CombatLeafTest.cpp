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

// The nine combat leaves decoupling D5b moved out of Unit and Player, and the nine pure
// sub-blocks D5c moved out of the orchestration functions around them, checked against
// golden vectors that a Python transcription of the ORIGINAL bodies produced BEFORE each
// move (src/tests/tools/gen_combat_vectors.py, bodies at ce20c27db and 82e9c4f65). This
// file includes the four combat headers and the vectors and NOTHING else: if a formula
// here ever needs a Unit to be evaluated, this test stops compiling, which is the seam's
// alarm.

#include "support/TestHarness.h"

#include "combat/ArmorReduction.h"
#include "combat/HitInheritance.h"
#include "combat/MeleeChances.h"
#include "combat/SpellBonus.h"
#include "combat/WeaponDamage.h"
#include "support/CombatGoldenVectors.h"

#include <algorithm>
#include <cmath>

namespace
{
    /// The tolerance the generator's rejection rules were chosen against: no surviving
    /// vector sits nearer than this to a clamp edge, so a one-ulp difference between
    /// MSVC, glibc and aarch64 cannot cross it.
    bool NearF(float a, float b)
    {
        return std::fabs(a - b) <= 1e-5f * std::max(1.0f, std::fabs(b));
    }
}

TEST(CombatLeaf_ArmorReducedDamage)
{
    for (size_t i = 0; i < golden::kArmorReducedDamageVectorCount; ++i)
    {
        const golden::ArmorReducedDamageVector& v = golden::kArmorReducedDamageVectors[i];
        CHECK_EQ(Combat::ArmorReducedDamage(v.damage, v.victimArmor, v.targetResistanceMod,
                                            v.isPlayer, v.attackerLevel, v.victimLevel,
                                            v.armorPenetrationPct),
                 v.expected);
    }
}

TEST(CombatLeaf_SpellCriticalHealingBonus)
{
    for (size_t i = 0; i < golden::kSpellCriticalHealingBonusVectorCount; ++i)
    {
        const golden::SpellCriticalHealingBonusVector& v =
            golden::kSpellCriticalHealingBonusVectors[i];
        CHECK_EQ(Combat::SpellCriticalHealingBonus(v.damage, v.criticalHealingMultiplier),
                 v.expected);
    }
}

TEST(CombatLeaf_APMultiplier)
{
    for (size_t i = 0; i < golden::kAPMultiplierVectorCount; ++i)
    {
        const golden::APMultiplierVector& v = golden::kAPMultiplierVectors[i];
        CHECK(NearF(Combat::APMultiplier(v.attackTime, v.isPlayer, v.normalized, v.hasWeapon,
                                         v.weaponInventoryType, v.weaponSubClass),
                    v.expected));
    }
}

TEST(CombatLeaf_MeleeMissChance)
{
    for (size_t i = 0; i < golden::kMeleeMissChanceVectorCount; ++i)
    {
        const golden::MeleeMissChanceVector& v = golden::kMeleeMissChanceVectors[i];
        CHECK(NearF(Combat::MeleeMissChance(v.hasVictim, WeaponAttackType(v.attType),
                                            v.hasOffhandWeapon, v.isNormalSpellActive,
                                            v.hasMeleeSpell, v.attackerSkill,
                                            v.victimDefenseSkill, v.victimIsPlayer,
                                            v.modRangedHitChance, v.modMeleeHitChance,
                                            v.victimRangedHitChanceMod,
                                            v.victimMeleeHitChanceMod),
                    v.expected));
    }
}

TEST(CombatLeaf_UnitCriticalChance)
{
    for (size_t i = 0; i < golden::kUnitCriticalChanceVectorCount; ++i)
    {
        const golden::UnitCriticalChanceVector& v = golden::kUnitCriticalChanceVectors[i];
        CHECK(NearF(Combat::UnitCriticalChance(WeaponAttackType(v.attackType), v.isPlayer,
                                               v.playerOffhandCrit, v.playerMainhandCrit,
                                               v.playerRangedCrit, v.critAuraMod,
                                               v.victimRangedCritMod, v.victimMeleeCritMod,
                                               v.victimSpellAndWeaponCritMod),
                    v.expected));
    }
}

TEST(CombatLeaf_UnitDodgeChance)
{
    for (size_t i = 0; i < golden::kUnitDodgeChanceVectorCount; ++i)
    {
        const golden::UnitDodgeChanceVector& v = golden::kUnitDodgeChanceVectors[i];
        CHECK(NearF(Combat::UnitDodgeChance(v.isStunned, v.isPlayer, v.playerDodgePercentage,
                                            v.isTotem, v.dodgeAuraMod),
                    v.expected));
    }
}

TEST(CombatLeaf_UnitParryChance)
{
    for (size_t i = 0; i < golden::kUnitParryChanceVectorCount; ++i)
    {
        const golden::UnitParryChanceVector& v = golden::kUnitParryChanceVectors[i];
        CHECK(NearF(Combat::UnitParryChance(v.isCastingNonMeleeSpell, v.isStunned, v.isPlayer,
                                            v.isCreature, v.canParry, v.hasParryWeapon,
                                            v.playerParryPercentage, v.creatureType,
                                            v.parryAuraMod),
                    v.expected));
    }
}

TEST(CombatLeaf_UnitBlockChance)
{
    for (size_t i = 0; i < golden::kUnitBlockChanceVectorCount; ++i)
    {
        const golden::UnitBlockChanceVector& v = golden::kUnitBlockChanceVectors[i];
        CHECK(NearF(Combat::UnitBlockChance(v.isCastingNonMeleeSpell, v.isStunned, v.isPlayer,
                                            v.canBlock, v.canUseOffhandWeapon,
                                            v.hasUnbrokenOffhandItem, v.playerBlockPercentage,
                                            v.isTotem, v.blockAuraMod),
                    v.expected));
    }
}

TEST(CombatLeaf_MinMaxDamage)
{
    for (size_t i = 0; i < golden::kMinMaxDamageVectorCount; ++i)
    {
        const golden::MinMaxDamageVector& v = golden::kMinMaxDamageVectors[i];
        float minDamage = 0.0f;
        float maxDamage = 0.0f;
        Combat::CalculateMinMaxDamage(WeaponAttackType(v.attType), v.attackSpeedMultiplier,
                                      v.modifierBaseValue, v.modifierBasePct,
                                      v.modifierTotalValue, v.modifierTotalPct,
                                      v.totalAttackPower, v.weaponMinDamage, v.weaponMaxDamage,
                                      v.isInFeralForm, v.weaponDelay,
                                      v.canUseEquippedWeapon, v.attackTime, v.ammoDPS,
                                      v.baseMinDamage, v.baseMaxDamage, minDamage, maxDamage);
        CHECK(NearF(minDamage, v.expectedMin));
        CHECK(NearF(maxDamage, v.expectedMax));
    }
}

TEST(CombatLeaf_MinMaxDamageInAFeralFormIsTheWeaponsDamagePerSecondTimesTheFormsSpeed)
{
    // a 100 to 200 weapon of 3.6 s and of 2.0 s, in Cat Form (1.0 s) and in Bear Form (2.5 s), no attack power
    struct Case { uint32 weaponDelay; uint32 attackTime; float min; float max; };
    Case const cases[] =
    {
        { 3600, 1000, 100.0f / 3.6f, 200.0f / 3.6f },
        { 3600, 2500, 250.0f / 3.6f, 500.0f / 3.6f },
        { 2000, 1000, 50.0f, 100.0f },
        { 2000, 2500, 125.0f, 250.0f },
    };
    for (Case const& c : cases)
    {
        float minDamage = 0.0f;
        float maxDamage = 0.0f;
        Combat::CalculateMinMaxDamage(BASE_ATTACK, c.attackTime / 1000.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 100.0f,
                                      200.0f, true, c.weaponDelay, false, c.attackTime, 0.0f, 1.0f, 2.0f,
                                      minDamage, maxDamage);
        CHECK(NearF(minDamage, c.min));
        CHECK(NearF(maxDamage, c.max));
    }
}

TEST(CombatBlock_SpellCritDamageBonusBase)
{
    for (size_t i = 0; i < golden::kSpellCritDamageBonusBaseVectorCount; ++i)
    {
        const golden::SpellCritDamageBonusBaseVector& v =
            golden::kSpellCritDamageBonusBaseVectors[i];
        CHECK_EQ(Combat::SpellCritDamageBonusBase(v.damage, v.dmgClass, v.critDamageBonusPct),
                 v.expected);
    }
}

TEST(CombatBlock_CriticalBaseClass)
{
    // only a periodic tick of the ranged class (3) takes another class's base, the magic class's (1)
    for (uint32 dmgClass = 0; dmgClass < 4; ++dmgClass)
    {
        CHECK_EQ(Combat::CriticalBaseClass(dmgClass, false), dmgClass);
        CHECK_EQ(Combat::CriticalBaseClass(dmgClass, true), dmgClass == 3 ? 1u : dmgClass);
    }
    // a 3% meta on the 50% base: the captured 1.545
    CHECK_EQ(Combat::SpellCritDamageBonusBase(10000, Combat::CriticalBaseClass(3, true), 3), 5450);
}

TEST(CombatBlock_SpellCritDamageBonusTaken)
{
    for (size_t i = 0; i < golden::kSpellCritDamageBonusTakenVectorCount; ++i)
    {
        const golden::SpellCritDamageBonusTakenVector& v =
            golden::kSpellCritDamageBonusTakenVectors[i];
        CHECK_EQ(Combat::SpellCritDamageBonusTaken(v.damage, v.critBonus, v.hasVictim,
                                                   v.dmgClass, v.isRangedAttack,
                                                   v.victimRangedCritDamageMod,
                                                   v.victimMeleeCritDamageMod,
                                                   v.victimSpellCritDamageMod),
                 v.expected);
    }
}

TEST(CombatBlock_SpellDamageTakenPercent)
{
    for (size_t i = 0; i < golden::kSpellDamageTakenPercentVectorCount; ++i)
    {
        const golden::SpellDamageTakenPercentVector& v =
            golden::kSpellDamageTakenPercentVectors[i];
        CHECK(NearF(Combat::SpellDamageTakenPercent(v.takenTotalMod,
                                                    v.mechanicDamageTakenMultiplier,
                                                    v.isAreaOfEffectSpell,
                                                    v.aoeDamageAvoidanceMultiplier, v.isPet,
                                                    v.petAoeDamageAvoidanceMultiplier),
                    v.expected));
    }
}

TEST(CombatBlock_SpellHealingTakenPercent)
{
    for (size_t i = 0; i < golden::kSpellHealingTakenPercentVectorCount; ++i)
    {
        const golden::SpellHealingTakenPercentVector& v =
            golden::kSpellHealingTakenPercentVectors[i];
        CHECK(NearF(Combat::SpellHealingTakenPercent(v.healingPctNegative, v.healingPctPositive),
                    v.expected));
    }
}

TEST(CombatBlock_MeleeDamageTaken)
{
    for (size_t i = 0; i < golden::kMeleeDamageTakenVectorCount; ++i)
    {
        const golden::MeleeDamageTakenVector& v = golden::kMeleeDamageTakenVectors[i];
        const Combat::MeleeDamageTakenParts parts = Combat::MeleeDamageTaken(
                    WeaponAttackType(v.attType), v.rangedDamageTakenMod, v.meleeDamageTakenMod,
                    v.damageTakenSchoolMod, v.damagePercentTakenMultiplier,
                    v.mechanicDamageTakenMultiplier, v.rangedDamageTakenPct,
                    v.meleeDamageTakenPct, v.isAreaOfEffectSpell,
                    v.aoeDamageAvoidanceMultiplier, v.isPet, v.petAoeDamageAvoidanceMultiplier);
        CHECK_EQ(parts.TakenFlat, v.expectedTakenFlat);
        CHECK(NearF(parts.TakenPercent, v.expectedTakenPercent));
    }
}

TEST(CombatBlock_MeleeDamageDoneBase)
{
    for (size_t i = 0; i < golden::kMeleeDamageDoneBaseVectorCount; ++i)
    {
        const golden::MeleeDamageDoneBaseVector& v = golden::kMeleeDamageDoneBaseVectors[i];
        const Combat::MeleeDamageDoneParts parts = Combat::MeleeDamageDoneBase(
                    v.doneFlat, v.apBonus, WeaponAttackType(v.attType), v.damageDoneCreatureMod,
                    v.victimRangedApAttackerBonus, v.rangedApVersusMod,
                    v.victimMeleeApAttackerBonus, v.meleeApVersusMod);
        CHECK_EQ(parts.DoneFlat, v.expectedDoneFlat);
        CHECK_EQ(parts.APbonus, v.expectedApBonus);
        CHECK(NearF(parts.DonePercent, v.expectedDonePercent));
    }
}

TEST(CombatBlock_MeleeDamageDoneWeaponBased)
{
    for (size_t i = 0; i < golden::kMeleeDamageDoneWeaponBasedVectorCount; ++i)
    {
        const golden::MeleeDamageDoneWeaponBasedVector& v =
            golden::kMeleeDamageDoneWeaponBasedVectors[i];
        CHECK(NearF(Combat::MeleeDamageDoneWeaponBased(v.doneTotal, v.apBonus, v.doneFlat,
                                                       v.apMultiplier, v.damageTotalPct),
                    v.expected));
    }
}

TEST(CombatBlock_MagicSpellBaseHitChance)
{
    for (size_t i = 0; i < golden::kMagicSpellBaseHitChanceVectorCount; ++i)
    {
        const golden::MagicSpellBaseHitChanceVector& v =
            golden::kMagicSpellBaseHitChanceVectors[i];
        CHECK_EQ(Combat::MagicSpellBaseHitChance(v.victimIsPlayer, v.victimLevel,
                                                 v.attackerLevel),
                 v.expected);
    }
}

TEST(CombatBlock_SelectWeaponDamageRange)
{
    for (size_t i = 0; i < golden::kSelectWeaponDamageRangeVectorCount; ++i)
    {
        const golden::SelectWeaponDamageRangeVector& v =
            golden::kSelectWeaponDamageRangeVectors[i];
        const Combat::WeaponDamageRange range = Combat::SelectWeaponDamageRange(
                    WeaponAttackType(v.attType), v.isNormalizedPlayer, v.playerMinDamage,
                    v.playerMaxDamage, v.minRangedDamage, v.maxRangedDamage, v.minBaseDamage,
                    v.maxBaseDamage, v.minOffhandDamage, v.maxOffhandDamage);
        CHECK(NearF(range.min_damage, v.expectedMin));
        CHECK(NearF(range.max_damage, v.expectedMax));
    }
}

TEST(CombatLeaf_DotShareTick)
{
    // Ignite's three ranks, 13, 26 and 40 percent of a 10000 crit over its two ticks.
    CHECK_EQ(Combat::DotShareTick(10000.0f, 40, 2), int32(2000));
    CHECK_EQ(Combat::DotShareTick(10000.0f, 26, 2), int32(1300));
    CHECK_EQ(Combat::DotShareTick(10000.0f, 13, 2), int32(650));

    // The share is an integer before the ticks divide it: 40% of 12345 is 4938, two ticks of 2469.
    CHECK_EQ(Combat::DotShareTick(12345.0f, 40, 2), int32(2469));

    // A share below the tick count deals nothing: 13% of 1 is 0, and 40% of 3 is 1, below two ticks.
    CHECK_EQ(Combat::DotShareTick(1.0f, 13, 2), int32(0));
    CHECK_EQ(Combat::DotShareTick(3.0f, 40, 2), int32(0));

    // Deep Wounds' 16 and 48 percent of a weapon's average damage over its six ticks: 160 / 6, 480 / 6, and 159 / 6
    // for an average whose share has a fraction.
    CHECK_EQ(Combat::DotShareTick(1000.0f, 16, 6), int32(26));
    CHECK_EQ(Combat::DotShareTick(1000.0f, 48, 6), int32(80));
    CHECK_EQ(Combat::DotShareTick(999.9f, 16, 6), int32(26));

    // No ticks: nothing.
    CHECK_EQ(Combat::DotShareTick(10000.0f, 40, 0), int32(0));
}

TEST(CombatLeaf_BossHitCaps)
{
    // A unit of any level against a target three levels up: 17 percent spell miss, 8 percent melee miss.
    Combat::HitCaps const caps = Combat::BossHitCaps();
    CHECK(NearF(caps.spell, 17.0f));
    CHECK(NearF(caps.melee, 8.0f));
}

TEST(CombatLeaf_OwnerHitKind)
{
    Combat::HitCaps const caps = Combat::BossHitCaps();

    Combat::HitKind kind = Combat::OwnerHitKind(CLASS_HUNTER, false, caps);
    CHECK_EQ(int(kind.source), int(Combat::HIT_SOURCE_RANGED));
    CHECK(NearF(kind.cap, caps.melee));

    uint8 const meleeClasses[] = { CLASS_WARRIOR, CLASS_PALADIN, CLASS_ROGUE, CLASS_DEATH_KNIGHT };
    for (size_t i = 0; i < sizeof(meleeClasses); ++i)
    {
        kind = Combat::OwnerHitKind(meleeClasses[i], false, caps);
        CHECK_EQ(int(kind.source), int(Combat::HIT_SOURCE_MELEE));
        CHECK(NearF(kind.cap, caps.melee));
    }

    uint8 const spellClasses[] = { CLASS_MAGE, CLASS_WARLOCK, CLASS_PRIEST, CLASS_DRUID };
    for (size_t i = 0; i < sizeof(spellClasses); ++i)
    {
        kind = Combat::OwnerHitKind(spellClasses[i], false, caps);
        CHECK_EQ(int(kind.source), int(Combat::HIT_SOURCE_SPELL));
        CHECK(NearF(kind.cap, caps.spell));
    }

    // A shaman takes spell hit, and melee hit when his primary tree is the melee one.
    kind = Combat::OwnerHitKind(CLASS_SHAMAN, false, caps);
    CHECK_EQ(int(kind.source), int(Combat::HIT_SOURCE_SPELL));
    CHECK(NearF(kind.cap, caps.spell));
    kind = Combat::OwnerHitKind(CLASS_SHAMAN, true, caps);
    CHECK_EQ(int(kind.source), int(Combat::HIT_SOURCE_MELEE));
    CHECK(NearF(kind.cap, caps.melee));
}

TEST(CombatLeaf_SummonHitKind)
{
    Combat::HitCaps const caps = Combat::BossHitCaps();

    // An Enhancement shaman at 8 percent melee hit and 2 percent spell hit: his pets take the melee share, his totems
    // the spell one.
    Combat::HitKind kind = Combat::SummonHitKind(CLASS_SHAMAN, true, false, caps);
    CHECK_EQ(int(kind.source), int(Combat::HIT_SOURCE_MELEE));
    Combat::OwnerHitShare share = Combat::InheritedShare(kind, 8.0f, caps);
    CHECK(NearF(share.spell, caps.spell));

    kind = Combat::SummonHitKind(CLASS_SHAMAN, true, true, caps);
    CHECK_EQ(int(kind.source), int(Combat::HIT_SOURCE_SPELL));
    CHECK(NearF(kind.cap, caps.spell));
    share = Combat::InheritedShare(kind, 2.0f, caps);
    CHECK(NearF(share.spell, 2.0f));

    // Other owners are unchanged by the totem flag.
    kind = Combat::SummonHitKind(CLASS_WARRIOR, false, true, caps);
    CHECK_EQ(int(kind.source), int(Combat::HIT_SOURCE_MELEE));
}

TEST(CombatLeaf_InheritedHit)
{
    // At the owner cap a pet is at its own cap: a spell-capped owner has a melee-capped pet, and the other way round.
    CHECK(NearF(Combat::InheritedHit(17.0f, 17.0f, 8.0f), 8.0f));
    CHECK(NearF(Combat::InheritedHit(8.0f, 8.0f, 17.0f), 17.0f));
    CHECK(NearF(Combat::InheritedHit(8.5f, 17.0f, 17.0f), 8.5f));

    // Below the cap the pet is in the same proportion below its own.
    CHECK(NearF(Combat::InheritedHit(4.0f, 8.0f, 17.0f), 8.5f));
    CHECK(NearF(Combat::InheritedHit(0.0f, 17.0f, 8.0f), 0.0f));

    // Above the cap the pet is at its own cap, never above it.
    CHECK(NearF(Combat::InheritedHit(100.0f, 17.0f, 8.0f), 8.0f));

    // An owner debuffed below zero passes it on in proportion.
    CHECK(NearF(Combat::InheritedHit(-8.5f, 17.0f, 17.0f), -8.5f));

    // No cap, no share.
    CHECK(NearF(Combat::InheritedHit(5.0f, 0.0f, 8.0f), 0.0f));
    CHECK(NearF(Combat::InheritedHit(5.0f, -1.0f, 8.0f), 0.0f));
}

TEST(CombatLeaf_InheritedExpertise)
{
    // 26 expertise at the cap, each worth 25 hundredths of a percent.
    CHECK_EQ(Combat::InheritedExpertise(17.0f, 17.0f), int32(650));
    CHECK_EQ(Combat::InheritedExpertise(8.0f, 8.0f), int32(650));
    CHECK_EQ(Combat::InheritedExpertise(8.5f, 17.0f), int32(325));
    CHECK_EQ(Combat::InheritedExpertise(100.0f, 17.0f), int32(650));
    CHECK_EQ(Combat::InheritedExpertise(0.0f, 17.0f), int32(0));
    CHECK_EQ(Combat::InheritedExpertise(-5.0f, 17.0f), int32(0));
    CHECK_EQ(Combat::InheritedExpertise(5.0f, 0.0f), int32(0));
}

TEST(CombatLeaf_InheritedShare)
{
    Combat::HitCaps const caps = Combat::BossHitCaps();

    // A hit-capped caster has a pet with spell hit and melee hit at their caps and expertise capped.
    Combat::HitKind const spell = Combat::OwnerHitKind(CLASS_MAGE, false, caps);
    Combat::OwnerHitShare share = Combat::InheritedShare(spell, caps.spell, caps);
    CHECK(NearF(share.spell, caps.spell));
    CHECK(NearF(share.melee, caps.melee));
    CHECK(NearF(share.ranged, caps.melee));
    CHECK_EQ(share.expertise, int32(650));

    // A caster at half the cap: half of each.
    share = Combat::InheritedShare(spell, caps.spell / 2.0f, caps);
    CHECK(NearF(share.spell, caps.spell / 2.0f));
    CHECK(NearF(share.melee, caps.melee / 2.0f));
    CHECK_EQ(share.expertise, int32(325));

    // A hunter at his ranged cap has a pet that is capped on spell hit too, 17 from 8.
    Combat::HitKind const ranged = Combat::OwnerHitKind(CLASS_HUNTER, false, caps);
    share = Combat::InheritedShare(ranged, caps.melee, caps);
    CHECK(NearF(share.spell, caps.spell));
    CHECK(NearF(share.melee, caps.melee));
    CHECK_EQ(share.expertise, int32(650));
}

TEST(CombatLeaf_ChosenShare)
{
    Combat::OwnerHitShare live;
    live.spell = 17.0f;
    live.melee = 8.0f;
    live.ranged = 8.0f;
    live.expertise = 650;

    // A permanent pet took no snapshot and rolls with its owner hit now.
    Combat::OwnerHitSnapshot none;
    Combat::OwnerHitShare chosen = Combat::ChosenShare(none, live);
    CHECK(NearF(chosen.spell, 17.0f));
    CHECK_EQ(chosen.expertise, int32(650));

    // A temporary summon keeps what its owner had when it was summoned, whatever he has now.
    Combat::OwnerHitSnapshot taken;
    taken.taken = true;
    taken.share.spell = 8.5f;
    taken.share.melee = 4.0f;
    taken.share.ranged = 4.0f;
    taken.share.expertise = 325;
    chosen = Combat::ChosenShare(taken, live);
    CHECK(NearF(chosen.spell, 8.5f));
    CHECK(NearF(chosen.melee, 4.0f));
    CHECK_EQ(chosen.expertise, int32(325));
}

TEST(CombatLeaf_InAuraState)
{
    // 18 is the bleeding state: bit 17 of the field.
    uint32 const bleeding = 1u << 17;
    CHECK(!Combat::InAuraState(bleeding, 0));
    CHECK(!Combat::InAuraState(bleeding, 1));
    CHECK(Combat::InAuraState(bleeding, 18));
    CHECK(!Combat::InAuraState(bleeding, 32));
    CHECK(!Combat::InAuraState(bleeding, 33));

    uint32 const every = 0xFFFFFFFFu;
    CHECK(!Combat::InAuraState(every, 0));
    CHECK(Combat::InAuraState(every, 1));
    CHECK(Combat::InAuraState(every, 32));
    CHECK(!Combat::InAuraState(every, 33));
}

TEST(CombatLeaf_ExposeWeaknessStacksWithTheHighestMark)
{
    CHECK_EQ(Combat::RangedAttackerApBonus({}), int32(0));
    CHECK_EQ(Combat::RangedAttackerApBonus({ { 1130, 20 } }), int32(20));
    CHECK_EQ(Combat::RangedAttackerApBonus({ { 23577, 450 } }), int32(450));
    // two marks count once, the highest; Expose Weakness comes on top, itself once
    CHECK_EQ(Combat::RangedAttackerApBonus({ { 1130, 20 }, { 31615, 1500 }, { 88691, 20 } }), int32(1500));
    CHECK_EQ(Combat::RangedAttackerApBonus({ { 1130, 20 }, { 23577, 450 }, { 88691, 20 } }), int32(470));
    CHECK_EQ(Combat::RangedAttackerApBonus({ { 23577, 450 }, { 23577, 450 } }), int32(450));
}
