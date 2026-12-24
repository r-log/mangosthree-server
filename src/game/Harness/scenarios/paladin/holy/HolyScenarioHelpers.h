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

#ifndef MANGOS_HARNESS_SCENARIOS_PALADIN_HOLY_HOLYSCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_PALADIN_HOLY_HOLYSCENARIOHELPERS_H

#include "Harness/Trace.h"
#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>
#include <vector>

/**
 * @file HolyScenarioHelpers.h
 * @brief What the Holy paladin scenarios share on top of PaladinScenarioHelpers.h, kept once here (in namespace
 * PaladinScenarios): the talent paths of the Holy tree and their prints, the scaled base of a spell effect, and
 * PaladinHolyScenario, the base of a scenario that heals friends: friends and strangers placed by yards and degrees,
 * the healing a unit takes, the heals and heal ticks of a step read from its packets, and the absorb of Illuminated
 * Healing.
 *
 * Like PaladinScenarioHelpers.h it names no spells/classes/paladin/ header and calls no Paladin:: leaf, so a scenario
 * of it builds on a tree without the fix it proves. Append only: later scenarios add below.
 */

namespace Harness
{
    namespace PaladinScenarios
    {
        /// The spells the Holy helpers cast or read, by id.
        constexpr uint32 kHolyShockSpell = 20473;               ///< Holy Shock
        constexpr uint32 kHolyShockHealSpell = 25914;           ///< the heal Holy Shock makes on a friend
        constexpr uint32 kBeaconSpell = 53563;                  ///< Beacon of Light
        constexpr uint32 kIlluminatedShieldSpell = 86273;       ///< Illuminated Healing's absorb
        constexpr uint32 kHealingGainSpell = 47179;             ///< one effect: aura 118 on every school, a gain
        constexpr uint32 kHealingLossSpell = 25646;             ///< one effect: aura 118 on every school, a loss (15 s)
        constexpr uint32 kHealAbsorbSpell = 73975;              ///< its first effect: the heal absorb, aura 301

        /// 15 points in the Holy tab, enough for a talent of the fourth row (tier 3): the primary tree becomes Holy,
        /// which teaches Holy Shock 20473, Walk in the Light 85102, Meditation 95859 and, with the mastery passive,
        /// 76669. The highest rank spell of each talent, in the order they are learned (each row needs five points in
        /// the rows above it): Arbiter of the Light 2/2, Judgements of the Pure 3/3 (row 0, 5 points), Clarity of
        /// Purpose 3/3, Blazing Light 2/2, Last Word 2/2 (row 1, 7 points), Denounce 2/2, Divine Favor (row 2, 3
        /// points). Last Word gives Word of Glory more crit on a target at 35 percent health or less, and Clarity of
        /// Purpose shortens Holy Light and Divine Light.
        inline std::vector<uint32> HolyPath()
        {
            return { 20360, 54151, 85464, 20238, 20235, 85510, 31842 };
        }

        /// HolyPath and ten more points, Beacon of Light among them: enough for a talent of the sixth row (tier 5).
        /// Beacon of Light 53563, Sacred Cleansing 53551, Enlightened Judgements 2/2 (53557, row 3), Infusion of Light
        /// 2/2 (53576, row 2, which adds Holy Shock crit), Aura Mastery 31821, Paragon of Virtue 2/2 (93417, row 4)
        /// and Speed of Light 1/3 (85495, row 3, which needs Infusion of Light 2/2).
        inline std::vector<uint32> HolyDeepPath()
        {
            std::vector<uint32> path = HolyPath();
            for (uint32 rank : { 53563u, 53551u, 53557u, 53576u, 31821u, 93417u, 85495u })
            {
                path.push_back(rank);
            }
            return path;
        }

        /// The Paladin Mastery passive (86474, 8 points) a Holy scenario lists among its spells.
        inline std::vector<uint32> HolyMasteryKit()
        {
            return { 86474 };
        }

        /**
         * PaladinPrints and what a paladin of HolyPath or HolyDeepPath with the mastery reaches besides: the talents of
         * either path that can proc (54151, 85510, 53557, 53576, 85495), Illuminated Healing 76669 and its absorb
         * 86273, Holy Shock 20473 with its strike 25912 and its heal 25914, and every spell these trigger. A step is
         * not run while he holds a proc holder that is not fingerprinted. `extras` are the scenario's own spells, put
         * after them.
         */
        inline std::vector<SpellPrint> HolyPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
        {
            std::vector<SpellPrint> prints =
            {
// 54151: 26 fields, fnv 9aa27c3f
{ 54151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 281477126291456 }, { "eff0.EffectTriggerSpell", 53657 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76669: 49 fields, fnv 0c0aeecf
{ 76669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1069547520 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85510: 49 fields, fnv 354af3ba
{ 85510, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4128 }, { "eff0.EffectTriggerSpell", 85509 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8589934592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85509: 26 fields, fnv bc976202
{ 85509, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53557: 72 fields, fnv a4c88532
{ 53557, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 87189 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 8388608 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 220 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 224 }, { "eff2.EffectMiscValue_1", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 53576: 49 fields, fnv daa1456f
{ 53576, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 54149 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 281474978807808 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85495: 49 fields, fnv 4ff2b632
{ 85495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20473: 26 fields, fnv 94077600
{ 20473, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 25912: 49 fields, fnv 6f04107d
{ 25912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 313 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 27 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 25914: 49 fields, fnv 25da9d47
{ 25914, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 480 }, { "eff0.EffectBonusCoefficient", 1049213534 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 39 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86273: 26 fields, fnv ed7ce762
{ 86273, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53657: 49 fields, fnv 6bd322ea
{ 53657, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 193 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 134 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87189: 26 fields, fnv a101379d
{ 87189, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBonusCoefficient", 1045354775 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54149: 26 fields, fnv 8e5fbe60
{ 54149, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 3221225472 }, { "eff0.EffectSpellClassMask.Flags2", 1536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53563: 26 fields, fnv a9e83fec
{ 53563, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1500 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 53651 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53651: 26 fields, fnv a3f72b96
{ 53651, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 48 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53652: 26 fields, fnv 5018fb79
{ 53652, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            prints.insert(prints.end(), extras.begin(), extras.end());
            return PaladinPrints(prints);
        }

        /// The scaled base of effect `eff` of `spellId` for a caster of `level`, as UnitCombat::CalculateSpellDamage
        /// reckons it: the class table's value with the cast-time and the nerf factors, times the effect's coefficient
        /// (a heal effect keeps the integer part), and the half range of its roll (the base runs from `mid - half` to
        /// `mid + half`).
        struct ScaledBase
        {
            bool ok = false;
            int32 mid = 0;
            int32 half = 0;
            float coefficient = 0.0f;       ///< the effect's spell power coefficient
        };

        inline ScaledBase ScaledBaseOf(uint32 spellId, SpellEffectIndex eff, uint32 level)
        {
            ScaledBase out;
            SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
            SpellScalingEntry const* scaling = spell ? spell->GetSpellScaling() : NULL;
            SpellEffectEntry const* effect = spell ? spell->GetSpellEffect(eff) : NULL;
            if (!scaling || !effect || !scaling->IsScalableEffect(eff))
            {
                return out;
            }
            uint32 const classRow = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : uint32(scaling->Class - 1);
            GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(classRow * GT_MAX_LEVEL + level - 1);
            if (!gt)
            {
                return out;
            }
            float scale = gt->value;
            if (uint32(scaling->CastTimeMax) > 0 && uint32(scaling->CastTimeMaxLevel) > level)
            {
                scale *= float(scaling->CastTimeMin + float(level - 1) * (scaling->CastTimeMax - scaling->CastTimeMin) /
                               (scaling->CastTimeMaxLevel - 1)) / float(scaling->CastTimeMax);
            }
            if (uint32(scaling->NerfMaxLevel) > level)
            {
                scale *= (1.0f - scaling->NerfFactor) * (level - 1) / (scaling->NerfMaxLevel - 1) + scaling->NerfFactor;
            }
            out.mid = int32(scaling->Coefficient[eff] * scale);
            out.half = int32(scaling->Coefficient[eff] * scale * scaling->Variance[eff]) / 2;
            out.coefficient = effect->EffectBonusCoefficient;
            out.ok = true;
            return out;
        }

        /// Percent of `whole` that `part` is, in hundredths, rounded: 1404 for 866 of 6169. 0 when `whole` is 0.
        inline int64 ShareHundredths(int64 part, int64 whole)
        {
            if (whole == 0)
            {
                return 0;
            }
            return int64(std::llround(double(part) * 10000.0 / double(whole)));
        }

        /**
         * What the Holy scenarios share on top of the proof base: friends of his group and strangers placed by yards
         * and degrees, a second Holy paladin, his Beacon, the healing a unit takes and the heal it cannot take, the
         * crit of his heals made certain or taken off, an enemy player for the enemy's part, and the heals, the heal
         * ticks and the absorb of a step read back. His heals and their ticks are declared (Heals).
         *
         * The harness has eight player guids: him and seven more. The in-memory group takes more than five members,
         * because it only links them, and the engine's raid fill walks those links, so the whole group counts as one
         * raid; GroupBreak ends it.
         */
        class PaladinHolyScenario : public PaladinProofScenario
        {
        public:
            PaladinHolyScenario(char const* name, int order, char const* ownCategory)
                : PaladinProofScenario(name, order, ownCategory) {}

        protected:
            /// His heals and their ticks are declared.
            bool Heals() const override { return true; }

            /// A friend in his group (FriendCaster), moved to `yards` from him at `degrees` from his facing (0 ahead,
            /// 90 to his left, 180 behind), left at `healthPct` percent of its health. NULL when the spawn failed.
            Player* InjuredFriend(uint8 classId, float yards, float degrees, float healthPct)
            {
                Player* him = StagedPlayer();
                Player* mate = him ? FriendCaster(classId) : NULL;
                if (!mate)
                {
                    return NULL;
                }
                PlaceAt(*him, *mate, yards, degrees);
                HealthTo(*mate, healthPct);
                return mate;
            }

            /// The same, but in no group: a friendly player who is a stranger to his party.
            Player* InjuredStranger(uint8 classId, float yards, float degrees, float healthPct)
            {
                Player* him = StagedPlayer();
                Player* mate = him ? SpawnLoose(classId) : NULL;
                if (!mate)
                {
                    return NULL;
                }
                PlaceAt(*him, *mate, yards, degrees);
                HealthTo(*mate, healthPct);
                return mate;
            }

            /// Moves `unit` to `yards` / `degrees` from `p` (Map::PlayerRelocation at the ground height).
            void PlaceAt(Player& p, Player& unit, float yards, float degrees)
            {
                float const angle = p.Where().Facing() + degrees * (3.14159265358979f / 180.0f);
                float const x = p.Where().X() + yards * std::cos(angle);
                float const y = p.Where().Y() + yards * std::sin(angle);
                Load(x, y);
                unit.GetMap()->PlayerRelocation(&unit, x, y, Ground(x, y, p.Where().Z()), unit.Where().Facing());
            }

            /// Health to `pct` percent of the maximum, rounded down, at least 1.
            static void HealthTo(Unit& unit, float pct)
            {
                double const whole = std::floor(double(unit.GetMaxHealth()) * double(pct) / 100.0);
                uint32 const value = whole < 1.0 ? 1u : uint32(whole);
                unit.SetHealth(std::min(value, unit.GetMaxHealth()));
            }

            /// A second Holy paladin in his group: HolyPath's primary spells and mastery taught as spells (20473,
            /// 76669, 86474), `kit` besides, one talent of the Holy tree (so that his mastery aura is worked out),
            /// mana full. NULL when the spawn or his staging failed, or his 76669 aura holds no amount above 0.
            Player* SecondHolyPaladin(std::vector<uint32> const& kit, float yards, float degrees)
            {
                Player* him = StagedPlayer();
                Player* mate = him ? FriendCaster(CLASS_PALADIN) : NULL;
                if (!mate)
                {
                    return NULL;
                }
                StagePlan plan;
                plan.level = him->getLevel();   // gives him the talent points of the level
                // One talent of the Holy tree (Arbiter of the Light) names Holy his primary tree: Player::
                // UpdateMasteryAuras (StatSystem.cpp) writes the amount of a mastery aura only for the mastery spells
                // of the primary tree, and a mastery aura holds 0 until it does (76669's own base points are 0).
                plan.talents = PaladinTalents({ 20360 });
                // 76669 before 86474: the update runs when the Mastery passive (aura 318) applies, and it finds the
                // 76669 holder to write only if that holder stands already.
                plan.spells = Appended({ kHolyShockSpell, 76669, 86474 }, kit);
                if (!StagePlayer(*mate, plan))
                {
                    return NULL;
                }
                Aura const* mastery = mate->Auras().GetAura(76669, EFFECT_INDEX_0);
                if (!mastery || mastery->GetModifier()->m_amount <= 0)
                {
                    m_rec.Note("the second Holy paladin's 76669 aura holds no amount (" +
                               std::to_string(mastery ? mastery->GetModifier()->m_amount : -1) +
                               "): his mastery was not worked out, so no scenario can read his shields");
                    return NULL;
                }
                SetMana(*mate, mate->GetMaxPower(POWER_MANA));
                PlaceAt(*him, *mate, yards, degrees);
                return mate;
            }

            /// His Beacon on `holder`: 53563 cast by `p` triggered, with no cost. True when the holder has it from
            /// him. The area aura 53651 is on the group only after its first pulse (1.5 s): act no sooner than 2 s
            /// later.
            bool BeaconOn(Player& p, Unit& holder)
            {
                p.Casting().RemoveSpellCooldown(kBeaconSpell, true);
                p.CastSpell(&holder, kBeaconSpell, true);
                return holder.Auras().GetSpellAuraHolder(kBeaconSpell, p.GetObjectGuid()) != NULL;
            }

            /// `unit` takes `pct` percent more (or less) healing: aura 118 on every school by one spell with that one
            /// effect, 47179 for a gain and 25646 (15 s) for a loss, cast on itself with its base points set. Both
            /// are taken off first; 0 leaves it with neither. True when the holder is on it.
            static bool HealingTaken(Unit& unit, int32 pct)
            {
                unit.Auras().RemoveAurasDueToSpell(kHealingGainSpell);
                unit.Auras().RemoveAurasDueToSpell(kHealingLossSpell);
                if (pct == 0)
                {
                    return true;
                }
                uint32 const spell = pct > 0 ? kHealingGainSpell : kHealingLossSpell;
                int32 points = pct;
                unit.CastCustomSpell(&unit, spell, &points, NULL, NULL, true);
                return unit.Auras().HasAura(spell);
            }

            /// The next `amount` points of heal on `unit` are absorbed (73975's heal absorb, aura 301). Its first
            /// effect holds the aura and takes the points; its second, a weapon strike, is given 0 so that the cast
            /// at himself does no damage. True when the holder is on it.
            static bool HealAbsorbOn(Unit& unit, int32 amount)
            {
                unit.Auras().RemoveAurasDueToSpell(kHealAbsorbSpell);
                int32 points = amount;
                int32 none = 0;
                unit.CastCustomSpell(&unit, kHealAbsorbSpell, &points, &none, NULL, true);
                return unit.Auras().HasAura(kHealAbsorbSpell);
            }

            /// No heal of `p` crits on its own (aura 23434 at -100, as the Holy Radiance scenario does). True when
            /// the aura is on him.
            static bool NoCrit(Player& p)
            {
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                return p.Auras().HasAura(kCritAura);
            }

            /// The next heal `p` lands crits: Force(p, ForcedRoll::SpecialCrit, ForcedOutcome::Crit).
            static void NextHealCrits(Player const& p)
            {
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
            }

            /// The next heal `p` lands does not crit: the same roll forced to ForcedOutcome::Hit.
            static void NextHealPlain(Player const& p)
            {
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
            }

            /// A player in no group for the enemy's part (a mage, a rogue, a priest), full of health and power. He is
            /// made hostile for each cast alone, by the seams that exist: EnemyCastsAt, or EnemyStartsCast and
            /// EnemyCastDone (Harness/ForcedSeams.h). The scenario names the spell. NULL when the spawn failed.
            Player* EnemyPlayer(uint8 classId, float yards, float degrees)
            {
                Player* him = StagedPlayer();
                Player* enemy = him ? SpawnLoose(classId) : NULL;
                if (!enemy)
                {
                    return NULL;
                }
                PlaceAt(*him, *enemy, yards, degrees);
                enemy->SetHealth(enemy->GetMaxHealth());
                Powers const power = enemy->GetPowerType();
                enemy->SetPower(power, enemy->GetMaxPower(power));
                return enemy;
            }

            /// One heal in the packets of a step's window.
            struct HealSeen
            {
                uint32 spell = 0;
                uint64 caster = 0;
                uint64 target = 0;
                uint32 heal = 0;            ///< as logged: after the heal absorb, overheal included
                uint32 absorbed = 0;
                uint32 overheal = 0;
                bool crit = false;
                uint32 Whole() const { return heal + absorbed; }
            };

            /// The heals the packets of step `k` hold, in order; `spell` 0 for all.
            std::vector<HealSeen> HealsOf(uint32 k, uint32 spell = 0) const
            {
                std::vector<HealSeen> heals;
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_SPELLHEALLOG))
                    {
                        Trace::SpellHealLog log;
                        if (!seen || seen->payload.empty() ||
                            !Trace::ReadSpellHealLog(&seen->payload[0], seen->payload.size(), log) ||
                            (spell != 0 && log.spell != spell))
                        {
                            continue;
                        }
                        HealSeen heal;
                        heal.spell = log.spell;
                        heal.caster = log.caster;
                        heal.target = log.target;
                        heal.heal = log.heal;
                        heal.absorbed = log.absorb;
                        heal.overheal = log.overheal;
                        heal.crit = log.critical != 0;
                        heals.push_back(heal);
                    }
                }
                return heals;
            }

            /// The first heal of `spell` on `target` in `heals`; NULL when there is none.
            static HealSeen const* FindHeal(std::vector<HealSeen> const& heals, uint32 spell, ObjectGuid target)
            {
                for (HealSeen const& heal : heals)
                {
                    if (heal.spell == spell && heal.target == target.GetRawValue())
                    {
                        return &heal;
                    }
                }
                return NULL;
            }

            /// Count and sum of the direct heals (SMSG_SPELLHEALLOG) of `spell` by `healer` on `target` in step `k`;
            /// `crit` when any crit. Beacon's copy is spell 53652 with the paladin as the healer.
            struct HealSum
            {
                uint32 count;
                int64 whole;
                int64 overheal;
                bool crit;
            };

            HealSum HealsBy(uint32 k, ObjectGuid healer, ObjectGuid target, uint32 spell) const
            {
                HealSum sum = { 0, 0, 0, false };
                for (HealSeen const& heal : HealsOf(k, spell))
                {
                    if (heal.caster == healer.GetRawValue() && heal.target == target.GetRawValue())
                    {
                        ++sum.count;
                        sum.whole += int64(heal.Whole());
                        sum.overheal += int64(heal.overheal);
                        sum.crit = sum.crit || heal.crit;
                    }
                }
                return sum;
            }

            /// The same for the ticks of a periodic heal, which come in another packet (SMSG_PERIODICAURALOG): one
            /// count for each entry of the heal aura.
            HealSum HealTicksBy(uint32 k, ObjectGuid healer, ObjectGuid target, uint32 spell) const
            {
                HealSum sum = { 0, 0, 0, false };
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_PERIODICAURALOG))
                    {
                        Trace::PeriodicAuraLog log;
                        if (!seen || seen->payload.empty() ||
                            !Trace::ReadPeriodicAuraLog(&seen->payload[0], seen->payload.size(), log) ||
                            log.spell != spell || log.caster != healer.GetRawValue() ||
                            log.target != target.GetRawValue())
                        {
                            continue;
                        }
                        for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                        {
                            if (entry.aura == SPELL_AURA_PERIODIC_HEAL || entry.aura == SPELL_AURA_OBS_MOD_HEALTH)
                            {
                                ++sum.count;
                                sum.whole += int64(entry.amount) + int64(entry.absorb);
                                sum.overheal += int64(entry.over);
                                sum.crit = sum.crit || entry.critical != 0;
                            }
                        }
                    }
                }
                return sum;
            }

            /// The absorb 86273 of `caster` on `unit`: whether it is there, its amount (the first effect's) and the
            /// milliseconds it has left.
            struct ShieldRead
            {
                bool present;
                int32 amount;
                int32 msLeft;
            };

            static ShieldRead ShieldOf(Unit const& unit, ObjectGuid caster)
            {
                ShieldRead read = { false, 0, 0 };
                SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(kIlluminatedShieldSpell, caster);
                if (!holder)
                {
                    return read;
                }
                read.present = true;
                read.msLeft = holder->GetAuraDuration();
                if (Aura const* aura = holder->GetAuraByEffectIndex(EFFECT_INDEX_0))
                {
                    read.amount = aura->GetModifier()->m_amount;
                }
                return read;
            }

            /// The 86273 holders on `unit`, whoever cast them.
            static uint32 ShieldsOn(Unit const& unit)
            {
                UnitAuras::SpellAuraHolderConstBounds const bounds =
                    unit.Auras().GetSpellAuraHolderBounds(kIlluminatedShieldSpell);
                return uint32(std::distance(bounds.first, bounds.second));
            }

        private:
            /// A level 85 player of `classId` in no group, at his own place, his stats those of the level.
            Player* SpawnLoose(uint8 classId)
            {
                float const x = P0.x;
                float const y = P0.y;
                Player* mate = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), classId);
                if (mate)
                {
                    mate->SetLevel(85);
                    mate->InitStatsForLevel(true);
                }
                return mate;
            }
        };
    }
}

#endif
