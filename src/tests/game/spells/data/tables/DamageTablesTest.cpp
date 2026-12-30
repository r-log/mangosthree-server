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

#include "support/TestHarness.h"

#include "Auth/BigNumber.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/HealTables.h"

#include <algorithm>
#include <cstddef>
#include <vector>

TEST(SpellTables_DamageOfAReactiveDamageProcDoesNotBreakAuras)
{
    CHECK(!DamageBreaksAuras(SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC));
    CHECK(!DamageBreaksAuras(0xc080));
    CHECK(DamageBreaksAuras(0));
    CHECK(DamageBreaksAuras(0x8080));
    CHECK(DamageBreaksAuras(~uint32(SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC)));
}

namespace
{
    // the aura interrupt flags of Polymorph (118), Wyvern Sting (19386) and Ring of Frost (82691), SpellInterrupts.dbc
    const uint32 kPolymorphFlags = 0x08080000;
    const uint32 kWyvernStingFlags = 0x00480002;
    const uint32 kRingOfFrostFlags = 0x08480000;
    // the Ex4 attributes of Molten Armor's hit (34913), Spell.dbc
    const uint32 kMoltenArmorHitEx4 = 0xc080;
}

TEST(SpellTables_PolymorphBreaksOnAnyDamageThatGetsThrough)
{
    // a direct hit or a periodic tick that deals damage
    CHECK(BreaksOnDamageProc(1, true, 0, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(BreaksOnDamageProc(355, true, 0, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));

    // a hit whose Ex4 attributes hold bits other than SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC
    CHECK(BreaksOnDamageProc(355, true, 0, false, 0x8080, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));

    // a hit the absorbs take whole, or one that deals nothing
    CHECK(!BreaksOnDamageProc(0, true, 0, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(!BreaksOnDamageProc(0, false, 0, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));

    // a heal is not damage taken, whatever its amount
    CHECK(!BreaksOnDamageProc(5000, false, 0, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));

    // Molten Armor's hit and any other reactive damage proc
    CHECK(!BreaksOnDamageProc(244, true, 0, false, kMoltenArmorHitEx4, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(!BreaksOnDamageProc(244, true, 0, false, SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC, kPolymorphFlags,
                              SPELL_AURA_MOD_CONFUSE));

    // the aura's own spell
    CHECK(!BreaksOnDamageProc(500, true, 0, true, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
}

TEST(SpellTables_AConfuseWithChargesKeepsItsChargeModel)
{
    // Dragon's Breath (one charge): the charge goes on the hit, not this rule
    CHECK(!BreaksOnDamageProc(500, true, 1, false, 0, 0, SPELL_AURA_MOD_CONFUSE));
    CHECK(!BreaksOnDamageProc(500, true, 2, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
}

TEST(SpellTables_AStunBreaksOnDamageOnlyWhenItsInterruptFlagsSaySo)
{
    // Wyvern Sting: "Any damage will cancel the effect"
    CHECK(BreaksOnDamageProc(500, true, 0, false, 0, kWyvernStingFlags, SPELL_AURA_MOD_STUN));
    CHECK(BreaksOnDamageProc(500, true, 0, false, 0, AURA_INTERRUPT_FLAG_DAMAGE, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnDamageProc(0, true, 0, false, 0, kWyvernStingFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnDamageProc(500, true, 0, false, kMoltenArmorHitEx4, kWyvernStingFlags, SPELL_AURA_MOD_STUN));

    // Ring of Frost (no AURA_INTERRUPT_FLAG_DAMAGE, no charges: it breaks by a chance, CountsPreventedDamage) and a
    // stun with no flags at all
    CHECK(!BreaksOnDamageProc(500, true, 0, false, 0, kRingOfFrostFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnDamageProc(500, true, 0, false, 0, 0, SPELL_AURA_MOD_STUN));

    // Gouge and Repentance (one charge) keep their charge
    CHECK(!BreaksOnDamageProc(500, true, 1, false, 0, AURA_INTERRUPT_FLAG_DAMAGE, SPELL_AURA_MOD_STUN));
}

TEST(SpellTables_NoOtherAuraTypeBreaksOnAnyDamage)
{
    // Polymorph's and Hex's transform, Hex's pacify-silence, a fear and a root: none breaks through this rule
    for (uint32 auraType : { uint32(SPELL_AURA_TRANSFORM), uint32(SPELL_AURA_MOD_PACIFY_SILENCE),
                             uint32(SPELL_AURA_MOD_FEAR), uint32(SPELL_AURA_MOD_ROOT), uint32(SPELL_AURA_MOD_PACIFY),
                             uint32(SPELL_AURA_NONE) })
    {
        CHECK(!BreaksOnDamageProc(500, true, 0, false, 0, kPolymorphFlags, auraType));
        CHECK(!BreaksOnDamageProc(500, true, 0, false, 0, kWyvernStingFlags, auraType));
    }
}

namespace
{
    // the aura interrupt flags of Dragon's Breath (31661), Sap (6770), Hammer of Justice (853) and Frost Nova (122),
    // SpellInterrupts.dbc
    const uint32 kDragonsBreathFlags = 0x00480000;
    const uint32 kSapFlags = 0x00480002;
    const uint32 kHammerOfJusticeFlags = 0x00480000;
    const uint32 kFrostNovaFlags = 0x00480000;
}

TEST(SpellTables_AnyDamageBreaksAConfuseAndAStunWhoseFlagsSaySoAtOnce)
{
    // Polymorph's and Dragon's Breath's confuse, whose flags hold no AURA_INTERRUPT_FLAG_DAMAGE
    CHECK(BreaksOnAnyDamage(kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(BreaksOnAnyDamage(kDragonsBreathFlags, SPELL_AURA_MOD_CONFUSE));

    // a stun with AURA_INTERRUPT_FLAG_DAMAGE (Sap, Wyvern Sting) and one without it (Hammer of Justice, Ring of Frost)
    CHECK(BreaksOnAnyDamage(kSapFlags, SPELL_AURA_MOD_STUN));
    CHECK(BreaksOnAnyDamage(kWyvernStingFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnAnyDamage(kHammerOfJusticeFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnAnyDamage(kRingOfFrostFlags, SPELL_AURA_MOD_STUN));

    // Frost Nova's root, Polymorph's transform and Fear's fear, whatever their flags
    CHECK(!BreaksOnAnyDamage(kFrostNovaFlags, SPELL_AURA_MOD_ROOT));
    CHECK(!BreaksOnAnyDamage(kSapFlags, SPELL_AURA_MOD_ROOT));
    CHECK(!BreaksOnAnyDamage(kPolymorphFlags, SPELL_AURA_TRANSFORM));
    CHECK(!BreaksOnAnyDamage(kSapFlags, SPELL_AURA_MOD_FEAR));

    // the same answer BreaksOnDamageProc gives a hit of another spell that gets through, on a holder with no charges
    for (uint32 flags : { kPolymorphFlags, kDragonsBreathFlags, kSapFlags, kHammerOfJusticeFlags, kRingOfFrostFlags })
    {
        for (uint32 auraType : { uint32(SPELL_AURA_MOD_CONFUSE), uint32(SPELL_AURA_MOD_STUN),
                                 uint32(SPELL_AURA_MOD_ROOT) })
        {
            CHECK(BreaksOnAnyDamage(flags, auraType) == BreaksOnDamageProc(500, true, 0, false, 0, flags, auraType));
        }
    }
}

namespace
{
    // the aura interrupt flags of Gouge (1776) and Repentance (20066), SpellInterrupts.dbc; the proc flags of Gouge,
    // Repentance, Dragon's Breath (31661), Polymorph (118) and Ring of Frost (82691), SpellAuraOptions.dbc, whose proc
    // charges are 1, 1, 1, 0 and 0
    const uint32 kGougeFlags = 0x08000000;
    const uint32 kRepentanceFlags = 0x08000000;
    const uint32 kGougeProcFlags = 0x000A22A8;
    const uint32 kRepentanceProcFlags = 0x000AAAA8;
    const uint32 kDragonsBreathProcFlags = 0x000222A8;
    const uint32 kPolymorphProcFlags = 0x000AAAA8;
    const uint32 kRingOfFrostProcFlags = 0x000A2AA8;
}

TEST(SpellTables_AStunWhoseOneChargeEveryDamageSpendsBreaksOnTheFirst)
{
    // Gouge's and Repentance's stun: one charge, and every kind of damage taken among their proc flags; their aura
    // interrupt flags (AURA_INTERRUPT_FLAG_DAMAGE2 alone) do not say so
    CHECK(BreaksOnFirstDamageByCharge(1, kGougeProcFlags, SPELL_AURA_MOD_STUN));
    CHECK(BreaksOnFirstDamageByCharge(1, kRepentanceProcFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnAnyDamage(kGougeFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnAnyDamage(kRepentanceFlags, SPELL_AURA_MOD_STUN));

    // the same flags on a holder with no charge left, or with two
    CHECK(!BreaksOnFirstDamageByCharge(0, kGougeProcFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnFirstDamageByCharge(2, kRepentanceProcFlags, SPELL_AURA_MOD_STUN));

    // Polymorph and Ring of Frost hold no charge; Dragon's Breath holds one, but no periodic damage among its flags
    // (its confuse breaks on any damage by BreaksOnAnyDamage)
    CHECK(!BreaksOnFirstDamageByCharge(0, kPolymorphProcFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(!BreaksOnFirstDamageByCharge(0, kRingOfFrostProcFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnFirstDamageByCharge(1, kDragonsBreathProcFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(BreaksOnAnyDamage(kDragonsBreathFlags, SPELL_AURA_MOD_CONFUSE));

    // one charge on a confuse whose flags take every damage, and Gouge's flags short of a melee swing or a harmful
    // spell hit
    CHECK(BreaksOnFirstDamageByCharge(1, kGougeProcFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(!BreaksOnFirstDamageByCharge(1, kGougeProcFlags & ~uint32(PROC_FLAG_TAKEN_MELEE_HIT), SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnFirstDamageByCharge(1, kGougeProcFlags & ~uint32(PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT),
                                       SPELL_AURA_MOD_STUN));

    // Gouge's charge and flags on a fear, a root, a transform or a pacify-silence
    for (uint32 auraType : { uint32(SPELL_AURA_MOD_FEAR), uint32(SPELL_AURA_MOD_ROOT), uint32(SPELL_AURA_TRANSFORM),
                             uint32(SPELL_AURA_MOD_PACIFY_SILENCE) })
    {
        CHECK(!BreaksOnFirstDamageByCharge(1, kGougeProcFlags, auraType));
    }
}

TEST(SpellTables_TheThresholdEffectsAreFearRootAndPacifySilenceAndNoOther)
{
    // Fear, Entangling Roots and Frost Nova, and Hex's pacify-silence, whatever their flags and charges
    for (uint32 auraType : { uint32(SPELL_AURA_MOD_FEAR), uint32(SPELL_AURA_MOD_ROOT),
                             uint32(SPELL_AURA_MOD_PACIFY_SILENCE) })
    {
        CHECK(CountsPreventedDamage(auraType, 0, 0));
        CHECK(CountsPreventedDamage(auraType, kWyvernStingFlags, 0));
        CHECK(CountsPreventedDamage(auraType, kRingOfFrostFlags, 1));
    }

    // Polymorph's confuse (whose flags hold AURA_INTERRUPT_FLAG_DAMAGE2 alone too) and transform, a pacify and no aura
    for (uint32 auraType : { uint32(SPELL_AURA_MOD_CONFUSE), uint32(SPELL_AURA_TRANSFORM),
                             uint32(SPELL_AURA_MOD_PACIFY), uint32(SPELL_AURA_NONE) })
    {
        CHECK(!CountsPreventedDamage(auraType, kPolymorphFlags, 0));
        CHECK(!CountsPreventedDamage(auraType, kRingOfFrostFlags, 0));
    }
}

TEST(SpellTables_AStunWhoseFlagsHoldOnlyTheSecondDamageFlagIsAThresholdEffect)
{
    // Ring of Frost's freeze: AURA_INTERRUPT_FLAG_DAMAGE2 and not AURA_INTERRUPT_FLAG_DAMAGE, no charges
    CHECK(CountsPreventedDamage(SPELL_AURA_MOD_STUN, kRingOfFrostFlags, 0));
    CHECK(CountsPreventedDamage(SPELL_AURA_MOD_STUN, AURA_INTERRUPT_FLAG_DAMAGE2, 0));

    // the same stun on a holder with charges spends them; Wyvern Sting's stun and a stun that holds both flags break
    // on any damage (BreaksOnDamageProc); a stun with neither flag never breaks on damage
    CHECK(!CountsPreventedDamage(SPELL_AURA_MOD_STUN, kRingOfFrostFlags, 1));
    CHECK(!CountsPreventedDamage(SPELL_AURA_MOD_STUN, kWyvernStingFlags, 0));
    CHECK(!CountsPreventedDamage(SPELL_AURA_MOD_STUN, AURA_INTERRUPT_FLAG_DAMAGE | AURA_INTERRUPT_FLAG_DAMAGE2, 0));
    CHECK(!CountsPreventedDamage(SPELL_AURA_MOD_STUN, 0, 0));
}

TEST(SpellTables_ABreakOnDamageChanceIsTheHitOverEightPercentOfTheHoldersHealthAfterHalfASecond)
{
    auto closeTo = [](float got, float want) { return got > want - 0.01f && got < want + 0.01f; };

    // 2000 on a 150000-health holder past the window: one time in six
    CHECK(closeTo(BreakOnDamageChance(2000, 150000, 600), 16.67f));
    CHECK(closeTo(BreakOnDamageChance(2000, 150000, 500), 16.67f));

    // no hit breaks inside the first half second, whatever its size
    CHECK(closeTo(BreakOnDamageChance(20000, 150000, 400), 0.0f));
    CHECK(closeTo(BreakOnDamageChance(20000, 150000, 499), 0.0f));

    // 8% of the maximum health or more breaks for certain, a point less does not
    CHECK(closeTo(BreakOnDamageChance(12000, 150000, 600), 100.0f));
    CHECK(closeTo(BreakOnDamageChance(11999, 150000, 600), 99.99f));

    // no maximum health, or no damage, never breaks
    CHECK(closeTo(BreakOnDamageChance(5000, 0, 600), 0.0f));
    CHECK(closeTo(BreakOnDamageChance(0, 150000, 600), 0.0f));
}

TEST(SpellTables_AThresholdEffectCountsTheDamageAbsorbsAndReductionEffectsTook)
{
    // no absorb and no reduction effect: the damage that got through
    CHECK_EQ(ThresholdDamage(500, 0, 1.0f), 500u);
    CHECK_EQ(ThresholdDamage(0, 0, 1.0f), 0u);

    // a shield that took the hit whole, and one that took part of it
    CHECK_EQ(ThresholdDamage(0, 3518, 1.0f), 3518u);
    CHECK_EQ(ThresholdDamage(1518, 2000, 1.0f), 3518u);

    // Pain Suppression (-40%), and Pain Suppression with Shield Wall (-40%, -40%), after a shield
    CHECK_EQ(ThresholdDamage(600, 0, 0.6f), 1000u);
    CHECK_EQ(ThresholdDamage(160, 200, 0.6f * 0.6f), 1000u);

    // a multiplier that is no reduction, or that left nothing to take back, counts the sum
    CHECK_EQ(ThresholdDamage(500, 200, 1.0f), 700u);
    CHECK_EQ(ThresholdDamage(500, 200, 1.25f), 700u);
    CHECK_EQ(ThresholdDamage(500, 200, 0.0f), 700u);

    // a count past the largest uint32 stops there
    CHECK_EQ(ThresholdDamage(4294967295u, 4294967295u, 0.5f), 4294967295u);
}

TEST(SpellTables_IncantersAbsorptionCountsManaShieldAndMageWardAlone)
{
    CHECK(CountsForIncantersAbsorption(543));
    CHECK(CountsForIncantersAbsorption(1463));

    // Ice Barrier (11426), the creatures' Mana Shields (17740, 17741, 56778), Incanter's Absorption's own buff (44413)
    // and any other id count nothing.
    for (uint32 spellId : { 11426u, 17740u, 17741u, 56778u, 44413u, 0u, 12345u })
    {
        CHECK(!CountsForIncantersAbsorption(spellId));
    }
}

TEST(SpellTables_AncestralResolveThenDivineAegisAreTheShieldsAHitSpendsFirst)
{
    // Ancestral Resolve's percent (77829, 77830) comes off before any shield takes a point, then Divine Aegis (47753).
    CHECK_EQ(Spells::AbsorbSpendOrder(77829), uint32(0));
    CHECK_EQ(Spells::AbsorbSpendOrder(77830), uint32(1));
    CHECK_EQ(Spells::AbsorbSpendOrder(47753), uint32(2));

    // Power Word: Shield (17), Ice Barrier (11426), Mage Ward (543), Mana Shield (1463) and any other id share the
    // place after them.
    for (uint32 spellId : { 17u, 11426u, 543u, 1463u, 0u, 12345u })
    {
        CHECK_EQ(Spells::AbsorbSpendOrder(spellId), uint32(3));
    }

    // Sorted stably by it, the shields a unit holds in the order they were applied put those three first, however
    // late they came, and keep the rest in their order.
    std::vector<uint32> held = { 17, 11426, 47753, 543, 77830 };
    std::stable_sort(held.begin(), held.end(), [](uint32 first, uint32 second)
    {
        return Spells::AbsorbSpendOrder(first) < Spells::AbsorbSpendOrder(second);
    });
    const std::vector<uint32> spent = { 77830, 47753, 17, 11426, 543 };
    CHECK(held == spent);
}

TEST(SpellTables_TheDeathPreventionRowsAreCheatDeathArdentDefenderGuardianSpiritAndCauterize)
{
    // Cauterize: effect 0 holds the chance (50/100), effect 1 the health percent (40); 87023 heals through its effect 1;
    // "once per minute"
    DeathPreventionRow const* cauterize = DeathPreventionFor(86949);
    CHECK(cauterize != NULL);
    if (cauterize)
    {
        CHECK_EQ(int32(cauterize->chanceEffect), int32(0));
        CHECK_EQ(int32(cauterize->percentEffect), int32(1));
        CHECK(cauterize->shape == DEATH_PREVENTION_FLOOR_AND_HEAL);
        CHECK_EQ(cauterize->followUpSpell, uint32(87023));
        CHECK_EQ(int32(cauterize->healEffect), int32(1));
        CHECK_EQ(cauterize->lockoutSeconds, uint32(60));
        CHECK(!cauterize->consumed);
    }
    DeathPreventionRow const* cauterizeRank1 = DeathPreventionFor(86948);
    CHECK(cauterizeRank1 != NULL);
    if (cauterizeRank1)
    {
        CHECK_EQ(int32(cauterizeRank1->chanceEffect), int32(0));
    }

    // Cheat Death: effect 0 holds the chance (33/66/100), the floor is 10%; "once per 90 seconds"
    DeathPreventionRow const* cheatDeath = DeathPreventionFor(31230);
    CHECK(cheatDeath != NULL);
    if (cheatDeath)
    {
        CHECK_EQ(int32(cheatDeath->percentEffect), int32(-1));
        CHECK_EQ(cheatDeath->percent, uint32(10));
        CHECK(cheatDeath->shape == DEATH_PREVENTION_FLOOR);
        CHECK_EQ(cheatDeath->followUpSpell, uint32(31231));
        CHECK_EQ(int32(cheatDeath->healEffect), int32(-1));
        CHECK_EQ(cheatDeath->lockoutSeconds, uint32(90));
        CHECK(!cheatDeath->consumed);
    }

    // Guardian Spirit: always saves, effect 1 holds the percent (50), 48153 heals through its effect 0, and the save
    // uses the aura up
    DeathPreventionRow const* guardianSpirit = DeathPreventionFor(47788);
    CHECK(guardianSpirit != NULL);
    if (guardianSpirit)
    {
        CHECK_EQ(int32(guardianSpirit->chanceEffect), int32(-1));
        CHECK_EQ(int32(guardianSpirit->percentEffect), int32(1));
        CHECK(guardianSpirit->shape == DEATH_PREVENTION_HEAL_PERCENT);
        CHECK_EQ(guardianSpirit->followUpSpell, uint32(48153));
        CHECK_EQ(int32(guardianSpirit->healEffect), int32(0));
        CHECK_EQ(guardianSpirit->lockoutSeconds, uint32(0));
        CHECK(guardianSpirit->consumed);
        CHECK_EQ(guardianSpirit->casterHealCapPercent, uint32(200));
    }

    // Ardent Defender: always saves, effect 1 holds the percent (15), 66235 heals through its effect 0 and the save
    // uses the aura up
    DeathPreventionRow const* ardentDefender = DeathPreventionFor(31850);
    CHECK(ardentDefender != NULL);
    if (ardentDefender)
    {
        CHECK_EQ(int32(ardentDefender->chanceEffect), int32(-1));
        CHECK_EQ(int32(ardentDefender->percentEffect), int32(1));
        CHECK(ardentDefender->shape == DEATH_PREVENTION_FLOOR_AND_HEAL);
        CHECK_EQ(ardentDefender->followUpSpell, uint32(66235));
        CHECK_EQ(int32(ardentDefender->healEffect), int32(0));
        CHECK_EQ(ardentDefender->lockoutSeconds, uint32(0));
        CHECK(ardentDefender->consumed);
    }

    // The follow-ups, Ignite's DoT and an id no table holds have no row
    for (uint32 spellId : { 87023u, 31231u, 48153u, 66235u, 12654u, 12345u, 0u })
    {
        CHECK(DeathPreventionFor(spellId) == NULL);
    }

    // The table holds exactly its seven rows
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (DeathPreventionFor(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(7));
    for (uint32 spellId : { 31228u, 31229u, 31230u, 31850u, 47788u, 86948u, 86949u })
    {
        DeathPreventionRow const* row = DeathPreventionFor(spellId);
        CHECK(row != NULL && row->spellId == spellId);
    }
}

TEST(SpellTables_ImprovedDevouringPlaguesHitAndConflagratesHitAreTheDamageSpellsThatTakeNoDoneBonus)
{
    CHECK(Spells::DamageTakesNoDoneBonus(12723));
    CHECK(Spells::DamageTakesNoDoneBonus(63675));
    CHECK(Spells::DamageTakesNoDoneBonus(17962));
    CHECK(Spells::DamageTakesNoDoneBonus(22482));
    CHECK(Spells::DamageTakesNoDoneBonus(83077));
    CHECK(Spells::DamageTakesNoDoneBonus(85421));
    CHECK(Spells::DamageTakesNoDoneBonus(85455));
    CHECK(Spells::DamageTakesNoDoneBonus(99000));

    // The plague whose tick it is cast for, the talent's ranks, other shadow damage, the heals the heal table names,
    // Immolate whose tick Conflagrate's hit is a share of, Shadowflame's cone, Bane of Havoc's bane and tracker (the copy
    // is the one spell of the three that deals damage) and an id no table holds take their casters' bonus as before.
    for (uint32 spellId : { 2944u, 63625u, 63626u, 589u, 8092u, 15407u, 49821u, 63544u, 56160u, 348u, 47897u, 47960u, 80240u, 85466u, 12345u, 0u })
    {
        CHECK(!Spells::DamageTakesNoDoneBonus(spellId));
    }

    // The damage table and the heal table are two tables: neither holds a row of the other.
    CHECK(!Spells::HealTakesNoDoneBonus(63675));
    CHECK(!Spells::HealTakesNoDoneBonus(17962));
    CHECK(!Spells::DamageTakesNoDoneBonus(63544));
    CHECK(!Spells::DamageTakesNoDoneBonus(56160));

    // The table holds exactly its eight rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::DamageTakesNoDoneBonus(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(8));
}

TEST(SpellTables_HitsThatFollowALandedHitRollNoAvoidanceOfTheirOwn)
{
    // The main-hand hit (96103) and the off-hand hit (85384): the blow (85288) rolled miss, dodge and parry for both.
    CHECK(Spells::RollsNoAvoidance(96103));
    CHECK(Spells::RollsNoAvoidance(85384));
    // Hand of Light's hit (96172): never dodged or parried, whatever its parent's hit rolled.
    CHECK(Spells::RollsNoAvoidance(96172));
    // Glyph of Hemorrhage's bleed (89775): cast by a Hemorrhage that landed.
    CHECK(Spells::RollsNoAvoidance(89775));
    // Burning Blood (98957): cast by a melee attack that landed.
    CHECK(Spells::RollsNoAvoidance(98957));
    // Scourge Strike's Shadow part (70890): the weapon hit it shares in landed.
    CHECK(Spells::RollsNoAvoidance(70890));
    // Brutal Impact's debuffs (82364, 82365): cast by a Skull Bash that landed.
    CHECK(Spells::RollsNoAvoidance(82364));
    CHECK(Spells::RollsNoAvoidance(82365));

    // The blow itself rolls, as do Slam's hits, Whirlwind's, Mutilate's and Stormstrike's hits (the data's same
    // pattern, not built), Bloodthirst, the parents of Hand of Light (Templar's Verdict, Crusader Strike, Divine
    // Storm), and an id no table holds.
    for (uint32 spellId : { 85288u, 50782u, 50783u, 81101u, 97992u, 44949u, 5374u, 27576u, 32175u, 32176u, 23881u,
                            85256u, 35395u, 53385u, 12345u, 0u })
    {
        CHECK(!Spells::RollsNoAvoidance(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::RollsNoAvoidance(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(8));
}

TEST(SpellTables_ShieldBlockAlonePutsTheExcessOfItsHoldersAvoidanceIntoCriticalBlock)
{
    // Shield Block (2565): its effect 2 is the critical block aura (base points 0) and its text names the excess
    CHECK(Spells::ExcessToCriticalBlock(2565));

    // Defensive Stance, the stances, the mastery's Critical Block (76857), Hold the Line's buff (84620) and an id no
    // table holds do not
    for (uint32 spellId : { 2457u, 71u, 2458u, 76857u, 84620u, 12975u, 12345u, 0u })
    {
        CHECK(!Spells::ExcessToCriticalBlock(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::ExcessToCriticalBlock(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));

    // the table by index: Shield Block at 0, nothing after
    CHECK_EQ(Spells::ExcessToCriticalBlockSpellAt(0), uint32(2565));
    CHECK_EQ(Spells::ExcessToCriticalBlockSpellAt(1), uint32(0));
    CHECK_EQ(Spells::ExcessToCriticalBlockSpellAt(100), uint32(0));
}

TEST(SpellTables_HandOfSacrificeIsTheOnlySplitDamageSpellWithACap)
{
    // Hand of Sacrifice 6940 holds its cap at effect 1, an effect of no type whose 100 base points are the percent of
    // the caster's maximum health the Hand may move to him.
    CHECK_EQ(Spells::SplitDamageCapEffect(6940), int32(EFFECT_INDEX_1));
    CHECK_EQ(Spells::NoSplitDamageCap, int32(-1));

    // The ids beside it, Hand of Salvation (1038), Avenging Wrath (31884) and ids no table holds have none.
    for (uint32 spellId : { 6939u, 6941u, 1038u, 31884u, 86150u, 12345u, 0u })
    {
        CHECK_EQ(Spells::SplitDamageCapEffect(spellId), Spells::NoSplitDamageCap);
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::SplitDamageCapEffect(spellId) != Spells::NoSplitDamageCap)
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));
}

TEST(SpellTables_ASplitDamageWordAddsWhatTheCasterTookAndStopsAtTheMostAWordHolds)
{
    CHECK_EQ(Spells::SplitDamageWord(0, 500), int32(500));
    CHECK_EQ(Spells::SplitDamageWord(500, 250), int32(750));
    CHECK_EQ(Spells::SplitDamageWord(500, 0), int32(500));

    // The word is a signed 32-bit number: a sum past it stays at the most one holds, and a damage that would not fit
    // in it at all does the same.
    int32 const most = 2147483647;
    CHECK_EQ(Spells::SplitDamageWord(most - 10, 5), most - 5);
    CHECK_EQ(Spells::SplitDamageWord(most - 10, 10), most);
    CHECK_EQ(Spells::SplitDamageWord(most - 10, 100), most);
    CHECK_EQ(Spells::SplitDamageWord(0, 4000000000u), most);
    CHECK_EQ(Spells::SplitDamageWord(most, 4000000000u), most);
}

TEST(SpellTables_ASplitDamageHolderReachesItsCapAtTheSharesOfTheCastersMaximumHealth)
{
    // 100% of 70000 maximum health: 69999 is short of it, 70000 and more reach it.
    CHECK(!Spells::SplitDamageCapReached(69999, 70000, 100));
    CHECK(Spells::SplitDamageCapReached(70000, 70000, 100));
    CHECK(Spells::SplitDamageCapReached(70001, 70000, 100));

    // 30% of 100000: 30000; and the share is of the caster's maximum health as it is when the damage is moved.
    CHECK(!Spells::SplitDamageCapReached(29999, 100000, 30));
    CHECK(Spells::SplitDamageCapReached(30000, 100000, 30));
    CHECK(!Spells::SplitDamageCapReached(30000, 110000, 30));
    CHECK(Spells::SplitDamageCapReached(33000, 110000, 30));

    // A large maximum health and percent do not overflow a 32-bit product: 4000000000 of it at 100% is 4000000000.
    CHECK(!Spells::SplitDamageCapReached(2147483647, 4000000000u, 100));
    CHECK(Spells::SplitDamageCapReached(2147483647, 2147483647u, 100));

    // Nothing moved, or no share, reaches nothing.
    CHECK(!Spells::SplitDamageCapReached(0, 70000, 100));
    CHECK(!Spells::SplitDamageCapReached(0, 0, 100));
    CHECK(!Spells::SplitDamageCapReached(50000, 70000, 0));
    CHECK(!Spells::SplitDamageCapReached(50000, 70000, -10));
}

TEST(SpellTables_OnlyTheListedSharesTakeNoTakenStep)
{
    CHECK(Spells::ShareTakesNoTakenStep(50536));
    CHECK(Spells::ShareTakesNoTakenStep(70890));
    CHECK(Spells::ShareTakesNoTakenStep(99000));
    CHECK(!Spells::ShareTakesNoTakenStep(50535));
    CHECK(!Spells::ShareTakesNoTakenStep(50537));
    CHECK(!Spells::ShareTakesNoTakenStep(70889));
    CHECK(!Spells::ShareTakesNoTakenStep(70891));
    CHECK(!Spells::ShareTakesNoTakenStep(98999));
    CHECK(!Spells::ShareTakesNoTakenStep(99001));
    // Hand of Light's hit
    CHECK(Spells::ShareTakesNoTakenStep(96172));
    CHECK(!Spells::ShareTakesNoTakenStep(96171));
    CHECK(!Spells::ShareTakesNoTakenStep(96173));

    CHECK(Spells::ShareTakesNoTakenStep(63468));
    CHECK(!Spells::ShareTakesNoTakenStep(63467));
    CHECK(!Spells::ShareTakesNoTakenStep(63469));
}

TEST(SpellTables_VanishOutlastsEveryHitButFaerieFire)
{
    // 11327, Vanish's 3 s: Faerie Fire's debuff (91565) alone takes it off
    CHECK(Spells::HitTakesStealth(11327, 91565));
    for (uint32 hitId : { 8921u, 770u, 1784u, 2098u, 11327u, 0u })
    {
        CHECK(!Spells::HitTakesStealth(11327, hitId));
    }

    // Stealth, Prowl, Shadowmeld and an id no table holds are taken off by any hit
    for (uint32 stealthId : { 1784u, 5215u, 58984u, 0u })
    {
        for (uint32 hitId : { 8921u, 91565u, 0u })
        {
            CHECK(Spells::HitTakesStealth(stealthId, hitId));
        }
    }
}

TEST(SpellTables_StealthAndShadowDanceAreTheOnlyFormsThatStandTogether)
{
    CHECK(Spells::FormsStandTogether(FORM_STEALTH, FORM_SHADOW_DANCE));
    CHECK(Spells::FormsStandTogether(FORM_SHADOW_DANCE, FORM_STEALTH));
    CHECK(!Spells::FormsStandTogether(FORM_STEALTH, FORM_STEALTH));
    CHECK(!Spells::FormsStandTogether(FORM_SHADOW_DANCE, FORM_SHADOW_DANCE));

    uint32 pairs = 0;
    for (uint32 one = 0; one < 64; ++one)
    {
        for (uint32 other = 0; other < 64; ++other)
        {
            if (Spells::FormsStandTogether(ShapeshiftForm(one), ShapeshiftForm(other)))
            {
                ++pairs;
            }
        }
    }
    CHECK_EQ(pairs, uint32(2));
}

TEST(DamageTables_HandOfSacrificesDamageBreaksAMagesPolymorphOnly)
{
    CHECK(Spells::SplitDamageBreaks(6940, DISPEL_MAGIC, MECHANIC_POLYMORPH));
    // Another split-damage spell, a shaman's Hex (a curse) of the same mechanic, and magic of another mechanic.
    CHECK(!Spells::SplitDamageBreaks(19236, DISPEL_MAGIC, MECHANIC_POLYMORPH));
    CHECK(!Spells::SplitDamageBreaks(6940, DISPEL_CURSE, MECHANIC_POLYMORPH));
    CHECK(!Spells::SplitDamageBreaks(6940, DISPEL_MAGIC, MECHANIC_ROOT));
}

TEST(DamageTables_AResistedMindSoothePullsAndALandedOneDoesNot)
{
    // two bare Spell.dbc rows, neither in the store
    alignas(SpellEntry) static unsigned char rows[2][sizeof(SpellEntry)] = {};
    SpellEntry& soothe = *reinterpret_cast<SpellEntry*>(rows[0]);
    SpellEntry& other = *reinterpret_cast<SpellEntry*>(rows[1]);
    soothe.ID = 453;
    soothe.AttributesExC = SPELL_ATTR_EX3_NO_INITIAL_AGGRO;
    CHECK(Spells::ResistDrawsIntoCombat(soothe));
    CHECK(!Spells::DrawsIntoCombat(soothe));

    // another spell with the attribute pulls neither way
    other.ID = 94472;
    other.AttributesExC = SPELL_ATTR_EX3_NO_INITIAL_AGGRO;
    CHECK(!Spells::ResistDrawsIntoCombat(other));
}

TEST(DamageTables_TwoCreaturesTakeAnAttackPowerShareOfOneSpellEach)
{
    CHECK(Spells::CreatureAttackPowerShare(2038, 1822) == 0.147f);
    CHECK(Spells::CreatureAttackPowerShare(38518, 69304) == 0.228f);
    // the other's spell, another creature and another spell take none
    CHECK(Spells::CreatureAttackPowerShare(2038, 69304) == 0.0f);
    CHECK(Spells::CreatureAttackPowerShare(38518, 6343) == 0.0f);
    CHECK(Spells::CreatureAttackPowerShare(2039, 1822) == 0.0f);
}

TEST(DamageTables_AHitThatDealtNoDamageLeavesAChargedControlsCharge)
{
    // a swing, a spell hit and a tick the absorbs took whole
    CHECK(!SpendsBreakCharge(PROC_FLAG_TAKEN_MELEE_HIT | PROC_FLAG_TAKEN_ANY_DAMAGE, 0));
    CHECK(!SpendsBreakCharge(PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT, 0));
    CHECK(!SpendsBreakCharge(PROC_FLAG_ON_TAKE_PERIODIC | PROC_FLAG_TAKEN_ANY_DAMAGE, 0));
    // real damage spends it
    CHECK(SpendsBreakCharge(PROC_FLAG_TAKEN_MELEE_HIT | PROC_FLAG_TAKEN_ANY_DAMAGE, 1));
    // the holder's own events carry no taken flag: a charge spent on a cast or a hit dealt stays spent
    CHECK(SpendsBreakCharge(PROC_FLAG_SUCCESSFUL_MELEE_HIT, 0));
}
