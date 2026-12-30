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

/// The global cooldown rules of spells/pipeline/SpellRules.h against the 4.3.4 client's Spell_C_StartSpellCooldown:
/// the modifiers apply first; then, only for a spell of start recovery category 133 that is no physical attack and
/// whose modified time is above 1000 ms, the cast-haste multiplier applies, truncated, and the result is held to
/// 1000..1500 ms. A physical attack is a spell of damage class melee (2) or ranged (3), or one whose attributes hold
/// SPELL_ATTR_RANGED (0x2) or SPELL_ATTR_ABILITY (0x10). Frostbolt (116) has category 133, damage class magic and a
/// start recovery time of 1500; Early Frost's two ranks take 300 and 600 off it, and their lockouts give them back.

#include "support/TestHarness.h"

#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "spells/pipeline/SpellRules.h"

#include <cstring>

TEST(SpellRules_GlobalCooldownHastesAndHoldsOnlyWhenAsked)
{
    CHECK_EQ(Spells::GlobalCooldown(1500, true, 1.0f), int32(1500));
    CHECK_EQ(Spells::GlobalCooldown(1500, true, 0.8f), int32(1200));
    // 1200 x 0.769 = 922.8, held to 1000: Early Frost's first rank at 30% haste
    CHECK_EQ(Spells::GlobalCooldown(1200, true, 0.769f), int32(1000));
    // Early Frost's second rank: 900 is not above 1000, so no haste and no hold
    CHECK_EQ(Spells::GlobalCooldown(900, false, 0.769f), int32(900));
    // a slowed caster: 1500 x 1.3 = 1950, held to 1500
    CHECK_EQ(Spells::GlobalCooldown(1500, true, 1.3f), int32(1500));
    // 2000 x 0.9 = 1800, held to 1500
    CHECK_EQ(Spells::GlobalCooldown(2000, true, 0.9f), int32(1500));
    // a spell outside the hasted category keeps its time
    CHECK_EQ(Spells::GlobalCooldown(500, false, 0.8f), int32(500));
    // the product is truncated, not rounded: 1234 x 0.9 = 1110.6
    CHECK_EQ(Spells::GlobalCooldown(1234, true, 0.9f), int32(1110));
}

TEST(SpellRules_TheHastedGlobalCooldownIsCategory133AboveOneSecondAndNoPhysicalAttack)
{
    CHECK_EQ(Spells::kHastedGlobalCooldownCategory, uint32(133));
    CHECK(Spells::GlobalCooldownHasted(133, false, 1500));
    CHECK(Spells::GlobalCooldownHasted(133, false, 1001));
    CHECK(!Spells::GlobalCooldownHasted(133, false, 1000));
    CHECK(!Spells::GlobalCooldownHasted(133, false, 900));
    CHECK(!Spells::GlobalCooldownHasted(133, true, 1500));
    CHECK(!Spells::GlobalCooldownHasted(0, false, 1500));
    CHECK(!Spells::GlobalCooldownHasted(134, false, 1500));
}

TEST(SpellRules_APhysicalAttackIsAMeleeOrRangedSpellOrARangedOrAbilityOne)
{
    CHECK(Spells::IsPhysicalAttack(SPELL_DAMAGE_CLASS_MELEE, 0));
    CHECK(Spells::IsPhysicalAttack(SPELL_DAMAGE_CLASS_RANGED, 0));
    CHECK(!Spells::IsPhysicalAttack(SPELL_DAMAGE_CLASS_MAGIC, 0));
    CHECK(!Spells::IsPhysicalAttack(SPELL_DAMAGE_CLASS_NONE, 0));
    CHECK(Spells::IsPhysicalAttack(SPELL_DAMAGE_CLASS_MAGIC, SPELL_ATTR_RANGED));
    CHECK(Spells::IsPhysicalAttack(SPELL_DAMAGE_CLASS_NONE, SPELL_ATTR_ABILITY));
    // Frostbolt's attributes (0x10000) hold neither
    CHECK(!Spells::IsPhysicalAttack(SPELL_DAMAGE_CLASS_MAGIC, 0x10000));
}

TEST(SpellRules_FrostboltsGlobalCooldownWithoutEarlyFrostWithEachRankAndUnderTheLockout)
{
    // Frostbolt's 1500 after its modifiers: none, Early Frost's first rank (-300), its second (-600), and either rank
    // under its lockout, whose modifier gives the time back
    struct Case
    {
        int32 modified;
        float castHaste;
        int32 expected;
    };
    Case const cases[] =
    {
        { 1500, 1.0f, 1500 },       // no modifier, no haste
        { 1500, 0.8f, 1200 },       // no modifier, 25% haste
        { 1200, 1.0f, 1200 },       // first rank, no haste
        { 1200, 0.8f, 1000 },       // first rank, 25% haste: 960 held to 1000
        { 900, 1.0f, 900 },         // second rank, no haste: 0.9 s
        { 900, 0.8f, 900 },         // second rank, 25% haste: not hasted, 0.9 s
        { 900, 1.3f, 900 },         // second rank, slowed: not slowed either
    };
    bool const physical = Spells::IsPhysicalAttack(SPELL_DAMAGE_CLASS_MAGIC, 0x10000);
    for (Case const& c : cases)
    {
        bool const hasted = Spells::GlobalCooldownHasted(133, physical, c.modified);
        CHECK_EQ(Spells::GlobalCooldown(c.modified, hasted, c.castHaste), c.expected);
    }
}

TEST(SpellRules_EnteringCombatInterruptsAWaitingNonCombatSpellButNotOneRunningItsOwnCast)
{
    CHECK(Spells::CombatEntryInterrupts(true, false));    // a mount with a cast time, still waiting
    CHECK(!Spells::CombatEntryInterrupts(true, true));    // Charge: its own effect starts the attack
    CHECK(!Spells::CombatEntryInterrupts(false, false));  // a spell that may be used in combat
    CHECK(!Spells::CombatEntryInterrupts(false, true));
}

TEST(SpellRules_ACastTimeRowIsHeldToItsMinimumAndNeverBelowZero)
{
    // SpellCastTimes rows: id, base, per level, minimum
    CHECK_EQ(Spells::LevelledCastTime({ 5, 2000, 0, 2000 }, 10), uint32(2000));
    CHECK_EQ(Spells::LevelledCastTime({ 0, 2000, -100, 1000 }, 3), uint32(1700));
    CHECK_EQ(Spells::LevelledCastTime({ 0, 2000, -100, 1000 }, 20), uint32(1000));
    CHECK_EQ(Spells::LevelledCastTime({ 18, -1000000, 0, -1000000 }, 0), uint32(0));
    CHECK_EQ(Spells::LevelledCastTime({ 194, -1000000, 0, 1500 }, 0), uint32(1500));
}

TEST(SpellRules_ACastTimeRowReadsItsPerLevelColumnAsAnInteger)
{
    // the client's row 10 as its file holds it: id, base, per level, minimum, every column an integer
    uint32 const columns[4] = { 10, 1000, uint32(-100), 500 };
    SpellCastTimesEntry row;
    static_assert(sizeof(row) == sizeof(columns), "the row is its four columns");
    std::memcpy(&row, columns, sizeof(row));
    CHECK_EQ(Spells::LevelledCastTime(row, 3), uint32(700));
}

TEST(SpellRules_TheFirstWeaponEffectWithTargetsReckonsTheHit)
{
    auto const effectOf = [](uint32 effect, uint32 targetA, uint32 targetB)
    {
        SpellEffectEntry e = {};
        e.Effect = effect;
        e.ImplicitTarget_0 = targetA;
        e.ImplicitTarget_1 = targetB;
        return e;
    };
    // Sinister Strike's kind: both effects at the enemy, the first reckons.
    CHECK(Spells::EarlierWeaponEffectReckons(effectOf(SPELL_EFFECT_NORMALIZED_WEAPON_DMG, 6, 0),
                                             effectOf(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE, 6, 0)));
    // Whirlwind (1680): both at the enemies around him.
    CHECK(Spells::EarlierWeaponEffectReckons(effectOf(SPELL_EFFECT_NORMALIZED_WEAPON_DMG, 22, 15),
                                             effectOf(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE, 22, 15)));
    // Multi-Shot (2643): the first names no target and never runs, so the second reckons.
    CHECK(!Spells::EarlierWeaponEffectReckons(effectOf(SPELL_EFFECT_NORMALIZED_WEAPON_DMG, 0, 0),
                                              effectOf(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE, 53, 16)));
    // Neither names a target: both go to the default one, and the first reckons.
    CHECK(Spells::EarlierWeaponEffectReckons(effectOf(SPELL_EFFECT_WEAPON_DAMAGE, 0, 0),
                                             effectOf(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE, 0, 0)));
    // An effect that deals no weapon damage reckons nothing.
    CHECK(!Spells::EarlierWeaponEffectReckons(effectOf(SPELL_EFFECT_APPLY_AURA, 6, 0),
                                              effectOf(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE, 6, 0)));
}

TEST(SpellRules_APlayersAreaDamageIsFullUpToTenEnemiesAndTheSameWholeAbove)
{
    CHECK_EQ(Spells::AreaDamageShare(1), 1.0f);
    CHECK_EQ(Spells::AreaDamageShare(10), 1.0f);
    CHECK_EQ(Spells::AreaDamageShare(20), 0.5f);
    CHECK_EQ(Spells::AreaDamageShare(40), 0.25f);

    // the effects are looked up by spell id; 94470 to 94472 are used by no other test of this binary
    alignas(SpellEntry) static unsigned char rows[3][sizeof(SpellEntry)] = {};
    SpellEntry& area = *reinterpret_cast<SpellEntry*>(rows[0]);
    SpellEntry& chain = *reinterpret_cast<SpellEntry*>(rows[1]);
    SpellEntry& split = *reinterpret_cast<SpellEntry*>(rows[2]);
    static SpellEffectEntry areaDamage, areaAura, chainDamage, splitDamage;
    auto const put = [](SpellEntry& spell, uint32 id, SpellEffectEntry& effect, uint32 index, uint32 kind, uint32 chained)
    {
        spell.ID = id;
        effect.SpellID = id;
        effect.EffectIndex = index;
        effect.Effect = kind;
        effect.EffectChainTargets = chained;
        effect.ImplicitTarget_0 = TARGET_CASTER_COORDINATES;
        effect.ImplicitTarget_1 = TARGET_ALL_ENEMY_IN_AREA;
        AddSpellEffectEntry(&effect);
    };
    put(area, 94470, areaDamage, 1, SPELL_EFFECT_SCHOOL_DAMAGE, 0);
    put(area, 94470, areaAura, 0, SPELL_EFFECT_APPLY_AURA, 0);
    put(chain, 94471, chainDamage, 0, SPELL_EFFECT_SCHOOL_DAMAGE, 3);
    put(split, 2812, splitDamage, 0, SPELL_EFFECT_SCHOOL_DAMAGE, 0);

    CHECK_EQ(Spells::CappedAreaDamageEffects(area), uint32(1 << 1));
    CHECK_EQ(Spells::CappedAreaDamageEffects(chain), uint32(0));
    CHECK_EQ(Spells::CappedAreaDamageEffects(split), uint32(0));
}

TEST(SpellRules_ATriggeredCastThatDrawsNothingIsStillToldToTheClients)
{
    using Spells::CastNotice;
    // a bare Spell.dbc row, not in the store: no visual, no missile speed, no channel
    alignas(SpellEntry) static unsigned char row[sizeof(SpellEntry)] = {};
    SpellEntry& spell = *reinterpret_cast<SpellEntry*>(row);
    uint32 const damage[MAX_EFFECT_INDEX] = { SPELL_EFFECT_SCHOOL_DAMAGE, 0, 0 };

    CHECK(Spells::CastNoticeFor(spell, true, damage) == CastNotice::HiddenStartAndGo);
    CHECK(Spells::CastNoticeFor(spell, false, damage) == CastNotice::Shown);
    spell.Speed = 24.0f;
    CHECK(Spells::CastNoticeFor(spell, true, damage) == CastNotice::Shown);
    spell.Speed = 0.0f;
    spell.SpellVisualID[1] = 1;
    CHECK(Spells::CastNoticeFor(spell, true, damage) == CastNotice::Shown);
    spell.SpellVisualID[1] = 0;
    spell.AttributesEx = SPELL_ATTR_EX_CHANNELED_1;
    CHECK(Spells::CastNoticeFor(spell, true, damage) == CastNotice::Shown);
}

TEST(SpellRules_APassiveCastThatDrawsNothingIsToldOnlyForInstantProcWork)
{
    using Spells::CastNotice;
    alignas(SpellEntry) static unsigned char row[sizeof(SpellEntry)] = {};
    SpellEntry& spell = *reinterpret_cast<SpellEntry*>(row);
    spell.Attributes = SPELL_ATTR_PASSIVE;
    auto const noticeOf = [&spell](uint32 first, uint32 second)
    {
        uint32 const effects[MAX_EFFECT_INDEX] = { first, second, 0 };
        return Spells::CastNoticeFor(spell, true, effects);
    };

    CHECK(noticeOf(SPELL_EFFECT_ENERGIZE, 0) == CastNotice::HiddenGo);             // Chill of the Grave's gain
    CHECK(noticeOf(SPELL_EFFECT_SCRIPT_EFFECT, 0) == CastNotice::HiddenGo);        // Strength of Soul's effect
    CHECK(noticeOf(SPELL_EFFECT_APPLY_AURA, 0) == CastNotice::Unannounced);        // a talent's aura at login
    CHECK(noticeOf(SPELL_EFFECT_ENERGIZE, SPELL_EFFECT_APPLY_AURA) == CastNotice::Unannounced);
    CHECK(noticeOf(SPELL_EFFECT_LANGUAGE, 0) == CastNotice::Unannounced);
    CHECK(noticeOf(0, 0) == CastNotice::Unannounced);
}

TEST(SpellRules_EmpowerWillsCharmEffectTakesOneCharm)
{
    CHECK_EQ(Spells::DispelMechanicCount(16171, 1, 0), int32(1));
    CHECK_EQ(Spells::DispelMechanicCount(16171, 0, 1), int32(1));
    // another spell's 0, and another effect's, take none
    CHECK_EQ(Spells::DispelMechanicCount(31643, 2, 0), int32(0));
    CHECK_EQ(Spells::DispelMechanicCount(22891, 1, 0), int32(0));
    CHECK_EQ(Spells::DispelMechanicCount(16171, 2, 0), int32(0));
}

TEST(SpellRules_ACharmTookAnAllyOnlyWhenAnotherSidePutItOn)
{
    CHECK(Spells::CharmTookAlly(true, false, true));
    CHECK(!Spells::CharmTookAlly(true, true, true));       // the caster's own side charmed it: the charm stays
    CHECK(!Spells::CharmTookAlly(true, false, false));     // never an ally of the caster's
    CHECK(!Spells::CharmTookAlly(false, false, true));     // no charm: the area's own fill decides
}
