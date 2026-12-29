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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/WorldClock.h"

#include <cmath>
#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRagingBlow.cpp
 * @brief The scenarios of Raging Blow (1930 to 1932): what its two weapon hits deal and cost, the one roll of miss,
 * dodge and parry that the blow itself makes for both of them, and the Enrage state that opens it.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Raging Blow (85288) and its two hits (96103, 85384), Glyph of Raging Blow (58370), Death
        /// Wish (12292), Berserker Rage (18499), the Enrage talent's buff (14202) and Unholy Frenzy (49016), as
        /// prints.py writes them from the client data, besides the Fury path's (FuryPathPrints, which holds 85288,
        /// 96103, 85384 and 12292: one the path holds is printed once).
        std::vector<SpellPrint> const& RagingBlowPrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 85288: 49 fields, fnv f8ce3fc8
{ 85288, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 96103 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 85384 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96103: 49 fields, fnv d355828e
{ 96103, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 72 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1060034839 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85384: 49 fields, fnv d355828e
{ 85384, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 72 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1060034839 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58370: 49 fields, fnv 66d0694d
{ 58370, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 35184372088832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12292: 49 fields, fnv f59de45c
{ 12292, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 18499: 72 fields, fnv 567c54a1
{ 18499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 30 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 14202: 26 fields, fnv 3ba14c2b
{ 14202, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49016: 49 fields, fnv 7bb3eb11
{ 49016, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 89 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * What the three Raging Blow scenarios share: the Fury staging with the 30-point path (WarriorEnrageScenario;
         * the mastery is not staged, so the blow's weapon percent is the data's 100 at level 85), a one-hander in each
         * hand and Berserker Stance, no rage. His blow (CastBlow) is made in the act of a wait step, by the cast
         * handler, so that nothing runs between the armed rolls and the cast: the Camel's armor taken to 0 and its
         * health filled by call, him and the Camel held in combat, the blow's cooldown and the global cooldown off
         * (ReadyAgain), his rage set to the blow's cost.
         *
         * Raging Blow 85288 (Berserker Stance only, cost 200 tenths of a rage, cooldown 6000 ms, global cooldown 1500
         * ms, caster aura state 17) triggers its two weapon hits at the target: 96103 with the main hand, 85384 with
         * the off hand (Attr3 REQ_OFFHAND), each a normalized weapon blow (effect 0, base points 0) at a weapon percent
         * (effect 1: 72 and 0.683 a level between levels 39 and 80, which is 100 at 85, 111 with the mastery's 2
         * points).
         */
        class RagingBlowScenario : public WarriorEnrageScenario
        {
        public:
            RagingBlowScenario(char const* name, int order, char const* ownCategory)
                : WarriorEnrageScenario(name, order, ownCategory) {}

        protected:
            /// Raging Blow, its main-hand hit and its off-hand hit, and Glyph of Raging Blow (op 7, +5 on the hits).
            static constexpr uint32 kRagingBlow = 85288;
            static constexpr uint32 kMainHit = 96103;
            static constexpr uint32 kOffHit = 85384;
            static constexpr uint32 kGlyphOfRagingBlow = 58370;
            /// 85288's power cost in tenths of a rage (200: 20 rage), its own cooldown in whole seconds (6000 ms) and
            /// its global cooldown in milliseconds.
            static constexpr int64 kCostRage = 200;
            static constexpr int64 kCooldownSeconds = 6;
            static constexpr int64 kGlobalCooldownMs = 1500;
            /// The attack power added to his own as an item's stat adds it, so that the spread of a weapon's damage is
            /// a slight part of a hit and 100 percent of the weapon cannot be taken for 72.
            static constexpr int32 kMoreAttackPower = 15000;
            /// The off hand's damage over the main hand's, in thousandths: the off hand's 0.5 (the game's rule, as 1916
            /// reads it) times Dual Wield Specialization's +25 percent (23588, aura 122), 0.625.
            static constexpr int64 kOffHandShare = 625;
            /// What a band is widened by: two percent and three points, for the engine's truncations.
            static constexpr double kBandPercent = 0.02;
            static constexpr int64 kBandPoints = 3;

            /// He holds a one-hander in each hand (the gear notes name what he holds), stands in Berserker Stance, with
            /// no rage.
            void AfterStage(Player& p) override
            {
                m_weapons = GiveDualWield(p);
                EnterStance(p, kBerserkerStance);
                SetRage(p, 0);
            }

            std::vector<SpellPrint> Prints() const override { return RagingBlowPrints(); }

            /// Armed for the next blow: a plain hit for each of three rolls of miss, dodge and parry (the blow's own,
            /// and the one each of its hits makes on a tree that rolls it again), and no block and no crit for each
            /// hit's rolls. What no roll took is dropped after the cast (CastBlow).
            static void ArmCleanBlow(Player& p)
            {
                DropForced();
                for (uint32 roll = 0; roll < 3; ++roll)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                }
                for (uint32 hit = 0; hit < 2; ++hit)
                {
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            /// His blow at `camel` in the act of step k, as the class comment says. Kept in `reads`: `cast` (what the
            /// cast handler answered), `rage` (the rage the cast took: the cost less what is left), `cooldown` (the
            /// stored cooldown of the blow in ms, read against the clock before and after the cast), `gcd` (his global
            /// cooldown after it) and `pending` (the outcomes armed and not taken by a roll). What was armed is
            /// dropped.
            void CastBlow(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                camel.SetArmor(0);
                camel.SetHealth(camel.GetMaxHealth());
                HoldInCombat(p, camel);
                ReadyAgain(p, kRagingBlow);
                SetRage(p, uint32(kCostRage));
                int64 const before = WorldClock::NowUnixMs();
                reads["cast"] = int64(CastAsHandler(&p, kRagingBlow, &camel, uint8(k + 1)));
                int64 const after = WorldClock::NowUnixMs();
                p.Combat().AttackStop();
                SpellEntry const* info = sSpellStore.LookupEntry(kRagingBlow);
                reads["rage"] = kCostRage - int64(p.GetPower(POWER_RAGE));
                reads["cooldown"] = StoredCooldownMsOf(p, kRagingBlow, before, after, kCooldownSeconds);
                reads["gcd"] = info ? int64(p.GetGlobalCooldownMgr().GetGlobalCooldown(info)) : -1;
                reads["pending"] = int64(ForcedOutcomes::Pending());
                DropForced();
                m_rec.Note("his Raging Blow at the Camel: cast " + std::to_string(reads["cast"]) + ", rage taken " +
                           std::to_string(reads["rage"]) + " tenths, cooldown stored " + std::to_string(reads["cooldown"]) +
                           " ms, global cooldown " + std::to_string(reads["gcd"]) + " ms, armed outcomes left " +
                           std::to_string(reads["pending"]));
            }

            /// The band that a hit of `spell` by his `hand` lands in at 100 percent of its weapon, kept in `reads` as
            /// `<name>Low` and `<name>High`: the damage range the engine reckons for the hand's normalized weapon (the
            /// weapon's range and his attack power at the weapon's normalized speed, times the hand's total percent,
            /// which is the off hand's 0.625), times the done step of the hit's own spell at the act, widened by
            /// kBandPercent and kBandPoints. The weapon percent and the off hand's share are read apart (`percent*`,
            /// `share`): a hit at 72 percent of the weapon falls below this band.
            static void ReadBand(Player& p, Creature& camel, WeaponAttackType hand, uint32 spell, std::string const& name,
                                 std::map<std::string, int64>& reads)
            {
                float low = 0.0f;
                float high = 0.0f;
                static_cast<Unit&>(p).CalculateMinMaxDamage(hand, true, low, high);
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                double const done = info ? double(p.Combat().MeleeDamageBonusDone(&camel, kDoneDamage, hand, info, SPELL_DIRECT_DAMAGE)) /
                                           double(kDoneDamage) : 0.0;
                reads[name + "Low"] = int64(std::floor(double(uint32(low)) * done * (1.0 - kBandPercent))) - kBandPoints;
                reads[name + "High"] = int64(std::ceil(double(uint32(high)) * done * (1.0 + kBandPercent))) + kBandPoints;
                reads[name + "Done"] = int64(std::lround(done * 1000.0));
            }

            /// The off hand's damage multiplier over the main hand's, in thousandths; -1 when the main hand's is 0.
            static int64 OffHandShareOf(Player& p)
            {
                double const main = double(p.GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT));
                double const off = double(p.GetModifierValue(UNIT_MOD_DAMAGE_OFFHAND, TOTAL_PCT));
                return main > 0.0 ? int64(std::lround(off / main * 1000.0)) : -1;
            }

            /// Whether step k logged exactly one hit of `spell` and its amount is inside the band `name` read at the
            /// act.
            bool HitInBand(St const& st, uint32 k, uint32 spell, char const* name) const
            {
                std::string const stem = name;
                std::vector<int64> const amounts = AmountsIn(k, spell);
                return amounts.size() == 1 && amounts[0] >= Kept(st, k, (stem + "Low").c_str()) &&
                       amounts[0] <= Kept(st, k, (stem + "High").c_str());
            }

            /// The hits of step k as a line prints them: the logs of the main-hand hit and of the off-hand hit.
            std::string HitsOf(uint32 k) const
            {
                return std::to_string(AmountsIn(k, kMainHit).size()) + "/" + std::to_string(AmountsIn(k, kOffHit).size());
            }

            /// How step k's blow ended, as a line prints it: `shapeshift` for a stance error, the number of any other
            /// refusal, `lands` when one of its hits was logged, `none` when neither a refusal nor a hit came.
            std::string BlowWord(uint32 k) const
            {
                int32 const refusal = CastFailedResult(k, kRagingBlow);
                if (IsShapeshiftError(refusal))
                {
                    return "shapeshift";
                }
                if (refusal >= 0)
                {
                    return std::to_string(refusal);
                }
                return AmountsIn(k, kMainHit).empty() && AmountsIn(k, kOffHit).empty() ? "none" : "lands";
            }

            /// Whether the cast handler took step k's cast (the spellbook knew the blow: it answers 0 for a spell it
            /// refuses, and then nothing is cast and no refusal is sent).
            static bool Took(St const& st, uint32 k) { return Kept(st, k, "cast") == int64(kRagingBlow); }

            /// `yes` or `no`, as a line prints a judged fact.
            static char const* Word(bool value) { return value ? "yes" : "no"; }

            bool m_weapons = false;             ///< the one-hander held in each hand
        };

        /**
         * S1930 `warrior-raging-blow`: a level 85 human warrior staged as a Fury warrior (FuryPath(), no mastery), a
         * one-hander in each hand, 15000 more attack power, Berserker Stance, a Camel three yards ahead with its armor
         * taken to 0. Five steps, each a wait whose act is his cast of Raging Blow at the Camel by the cast handler,
         * every roll of the blow armed a plain hit (ArmCleanBlow):
         *  1. enraged by Berserker Rage (EnrageBy; no Enrage talent, no Death Wish): the blow lands. The weapon percent
         *     of each hit as a cast reckons it (effect 1 of 96103 and of 85384 with their own base points and the level
         *     step), the off hand's damage over the main hand's, the rage the cast takes, the cooldown it stores and
         *     the global cooldown it starts are read; each hit's logged amount is judged against its band (ReadBand:
         *     the weapon's normalized range at 100 percent, the off hand's 0.625, the done step);
         *  2. in Battle Stance (entered by call, Berserker Rage on him): the cast is refused with a shapeshift error
         *     and takes no rage and deals nothing; he goes back to Berserker Stance;
         *  3. in Berserker Stance with no Enrage on him: the cast is refused with 23 (SPELL_FAILED_CASTER_AURASTATE);
         *  4. with the two-hander alone in his hands, enraged: the main-hand hit lands, inside the band of the
         *     two-hander's normalized range, and the off-hand hit is never cast (no off-hand weapon).
         *
         * `ragingBlow`: `percent=<main hit>/<off hit>,hits=<the main hit in its band>/<the off hit in its
         * band>,share=<off hand over main hand in thousandths>,rage=<tenths taken>,cd=<ms>,gcd=<ms>,battle=<how the
         * cast in Battle Stance ended>,calm=<how the cast with no Enrage ended>,twoHander=<main-only when the main hit
         * alone landed in its band>`. OK at
         * `percent=100/100,hits=yes/yes,share=625,rage=200,cd=6000,gcd=1500,battle=shapeshift,calm=23,
         * twoHander=main-only` on both trees: the hits' amounts and the gates are the data's and the engine's. WR23
         * changes only the hits' own roll of miss, dodge and parry, which 1931 judges: on master each hit rolls it
         * again, so the scenario arms a plain hit for the blow's roll and for each hit's; the head takes the first
         * and leaves the other two untaken (they are dropped after the cast).
         */
        class WarriorRagingBlow : public RagingBlowScenario
        {
        public:
            WarriorRagingBlow() : RagingBlowScenario("warrior-raging-blow", 1930, "ragingBlow") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                for (uint32 k = kLands; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        camel->SetArmor(0);
                        m_rec.Note("his attack power raised by " + U(uint32(kMoreAttackPower)) + " to " +
                                   U(uint32(AddAttackPower(*p, kMoreAttackPower))) + "; the Camel's armor taken to " + U(camel->GetArmor()));
                        break;
                    case kLands:
                        reads["enraged"] = EnrageBy(*p, kBerserkerRage) ? 1 : 0;
                        reads["percentMain"] = CastValueOf(*p, camel, kMainHit, EFFECT_INDEX_1);
                        reads["percentOff"] = CastValueOf(*p, camel, kOffHit, EFFECT_INDEX_1);
                        reads["share"] = OffHandShareOf(*p);
                        ReadBand(*p, *camel, BASE_ATTACK, kMainHit, "main", reads);
                        ReadBand(*p, *camel, OFF_ATTACK, kOffHit, "off", reads);
                        m_rec.Note(std::string("his hands: ") + (m_weapons ? "a one-hander in each" : "not a one-hander in each") + "; " +
                                   "the done steps " + std::to_string(reads["mainDone"]) + " and " + std::to_string(reads["offDone"]) +
                                   " thousandths; the weapon percents " +
                                   std::to_string(reads["percentMain"]) + " and " + std::to_string(reads["percentOff"]) +
                                   ", the off hand's share " + std::to_string(reads["share"]) + " thousandths; the bands " +
                                   std::to_string(reads["mainLow"]) + " to " + std::to_string(reads["mainHigh"]) + " and " +
                                   std::to_string(reads["offLow"]) + " to " + std::to_string(reads["offHigh"]));
                        ArmCleanBlow(*p);
                        CastBlow(*p, *camel, k, reads);
                        break;
                    case kBattle:
                        reads["enraged"] = EnrageBy(*p, kBerserkerRage) ? 1 : 0;
                        reads["battle"] = EnterStance(*p, kBattleStance) ? 1 : 0;
                        ArmCleanBlow(*p);
                        CastBlow(*p, *camel, k, reads);
                        reads["back"] = EnterStance(*p, kBerserkerStance) ? 1 : 0;
                        break;
                    case kCalm:
                        p->Auras().RemoveAurasDueToSpell(kBerserkerRage);
                        reads["state"] = Enraged(*p) ? 1 : 0;
                        ArmCleanBlow(*p);
                        CastBlow(*p, *camel, k, reads);
                        break;
                    default:
                        reads["held"] = GiveTwoHander(*p) ? 1 : 0;
                        reads["enraged"] = EnrageBy(*p, kBerserkerRage) ? 1 : 0;
                        ReadBand(*p, *camel, BASE_ATTACK, kMainHit, "main", reads);
                        ArmCleanBlow(*p);
                        CastBlow(*p, *camel, k, reads);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                bool const staged = m_weapons && read(kLands, "enraged") == 1 && read(kBattle, "enraged") == 1 && read(kBattle, "battle") == 1 &&
                                    read(kBattle, "back") == 1 && read(kCalm, "state") == 0 && read(kTwoHanderStep, "held") == 1 &&
                                    read(kTwoHanderStep, "enraged") == 1 && Took(st, kLands) && Took(st, kBattle) && Took(st, kCalm) &&
                                    Took(st, kTwoHanderStep);
                std::string const twoHander = AmountsIn(kTwoHanderStep, kMainHit).size() == 1 && AmountsIn(kTwoHanderStep, kOffHit).empty() &&
                                              HitInBand(st, kTwoHanderStep, kMainHit, "main") ? "main-only" : "main " + HitsOf(kTwoHanderStep);
                std::string const battle = read(kBattle, "rage") == 0 && HitsOf(kBattle) == "0/0" ? BlowWord(kBattle) : "cast " + HitsOf(kBattle);
                std::string const value = "percent=" + std::to_string(read(kLands, "percentMain")) + "/" + std::to_string(read(kLands, "percentOff")) +
                                          ",hits=" + Word(HitInBand(st, kLands, kMainHit, "main")) + "/" + Word(HitInBand(st, kLands, kOffHit, "off")) +
                                          ",share=" + std::to_string(read(kLands, "share")) + ",rage=" + std::to_string(read(kLands, "rage")) +
                                          ",cd=" + std::to_string(read(kLands, "cooldown")) + ",gcd=" + std::to_string(read(kLands, "gcd")) +
                                          ",battle=" + battle + ",calm=" + BlowWord(kCalm) + ",twoHander=" + twoHander;
                if (!staged)
                {
                    return "INVALID(a one-hander did not hold in each hand, he was not enraged where he had to be, or not in the stance or the "
                           "state the step needs, or the two-hander did not hold; the gear notes name what he holds: " + value + ")";
                }
                std::string const want = "percent=100/100,hits=yes/yes,share=" + std::to_string(kOffHandShare) + ",rage=" +
                                         std::to_string(kCostRage) + ",cd=" + std::to_string(kCooldownSeconds * 1000) + ",gcd=" +
                                         std::to_string(kGlobalCooldownMs) + ",battle=shapeshift,calm=23,twoHander=main-only";
                bool const ok = value == want;
                std::string const detail =
                    "Raging Blow's two hits land at 100 percent of each weapon (the data's 72 and 0.683 a level at level 85), the off hand's "
                    "at 0.625 of its weapon, the cast takes 20 rage, stores 6 s and starts the 1.5 s global cooldown; in Battle Stance it is "
                    "refused by its stance, with no Enrage by the aura state (23), and with the two-hander alone only the main-hand hit lands";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kLands, kBattle, kCalm, kTwoHanderStep,
                kSteps
            };
        };

        /**
         * S1931 `warrior-raging-blow-avoidance`: the staging of 1930 (without the attack power: no amount is judged),
         * Berserker Stance, enraged by Berserker Rage at each act. Four steps, each a wait whose act is his blow at the
         * Camel by the cast handler:
         *  1. the blow's roll of miss, dodge and parry forced a miss: the blow misses, so neither hit is cast, and
         *     20% of its 20 rage is spent (an avoided rage ability gives 80% back: the retail 4.3.4 sniff, build
         *     15595);
         *  2. the same forced a parry: neither hit, and the same 20% spent;
         *  3. the blow's roll forced a hit, and a miss and then a dodge armed behind it for the next two rolls of the
         *     same kind (ForceHands): on a tree whose hits roll again the main-hand hit takes the miss and the off-hand
         *     hit the dodge and neither lands; on the head the blow rolled once for both, the hits roll nothing, both
         *     land and the two armed outcomes stay untaken (the count of outcomes armed and not taken is read right
         *     after the cast).
         *
         * `ragingBlowAvoidance`: `miss=<main hit logs>/<off hit logs>,parry=<the same>,spent=<tenths taken after the
         * miss>/<after the parry>,taken=<outcomes left after the miss>/<after the
         * parry>,landed=<main>/<off>,untaken=<outcomes left>`. OK at
         * `miss=0/0,parry=0/0,spent=40/40,taken=0/0,landed=1/1,untaken=2` (head: ruling 21, the era model and the
         * data's pattern of the parent's flags; 40 tenths, the 20% an avoided blow keeps of its 200). A tree with no
         * refund reads `spent=200/200` (BUG); one whose hits roll again reads `landed=0/0,untaken=0` (BUG: the main
         * hand misses and the off hand is dodged).
         */
        class WarriorRagingBlowAvoidance : public RagingBlowScenario
        {
        public:
            WarriorRagingBlowAvoidance()
                : RagingBlowScenario("warrior-raging-blow-avoidance", 1931, "ragingBlowAvoidance") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                for (uint32 k = kMiss; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kStage)
                {
                    camel->SetArmor(0);
                    return;
                }
                reads["enraged"] = EnrageBy(*p, kBerserkerRage) ? 1 : 0;
                DropForced();
                switch (k)
                {
                    case kMiss:
                        Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Miss);
                        break;
                    case kParry:
                        Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Parry);
                        break;
                    default:
                        Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                        ForceHands(*p, Combat::ForcedOutcome::Miss, Combat::ForcedOutcome::Dodge);
                        break;
                }
                CastBlow(*p, *camel, k, reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return std::to_string(Kept(st, k, name)); };
                std::string const value = "miss=" + HitsOf(kMiss) + ",parry=" + HitsOf(kParry) + ",spent=" + read(kMiss, "rage") + "/" +
                                          read(kParry, "rage") + ",taken=" + read(kMiss, "pending") + "/" + read(kParry, "pending") +
                                          ",landed=" + HitsOf(kLands) + ",untaken=" + read(kLands, "pending");
                bool const staged = m_weapons && Kept(st, kMiss, "enraged") == 1 && Kept(st, kParry, "enraged") == 1 &&
                                    Kept(st, kLands, "enraged") == 1 && Took(st, kMiss) && Took(st, kParry) && Took(st, kLands) &&
                                    CastFailedResult(kMiss, kRagingBlow) < 0 &&
                                    CastFailedResult(kParry, kRagingBlow) < 0 && CastFailedResult(kLands, kRagingBlow) < 0;
                if (!staged)
                {
                    return "INVALID(a one-hander did not hold in each hand, he was not enraged, or a cast was refused: " + value + ")";
                }
                bool const ok = value == "miss=0/0,parry=0/0,spent=40/40,taken=0/0,landed=1/1,untaken=2";
                std::string const detail =
                    "Raging Blow rolls miss, dodge and parry once, on the blow: a miss or a parry on it casts neither hit "
                    "and 20% of its rage is spent (80% given back); "
                    "with a hit on it, a miss and a dodge armed for the next two rolls stay untaken and both hits land (a tree that rolls each "
                    "hit again gives the main hand the miss and the off hand the dodge)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kMiss, kParry, kLands,
                kSteps
            };
        };

        /**
         * S1932 `warrior-raging-blow-enraged`: the staging of 1931. Nine steps, each a wait whose act is his blow at
         * the Camel (every roll armed a plain hit, ArmCleanBlow):
         *  1 to 4. each of Death Wish (12292), Berserker Rage (18499), the Enrage talent's buff (14202) and Unholy
         *     Frenzy (49016, a death knight's spell, put on him as the Camel's aura) alone on him, the other three
         *     taken off first: the Enrage state is clear before, set with it on him, and the blow lands (a hit logged,
         *     20 rage taken);
         *  5. none of the four on him: the blow is refused with 23 (SPELL_FAILED_CASTER_AURASTATE) and takes no rage;
         *  6 and 7. Death Wish and Berserker Rage together (by call), the clock then 10500 ms on: Berserker Rage (10000
         *     ms) is gone, Death Wish stands, the state stands (WR22's re-count), and the blow lands;
         *  8. Glyph of Raging Blow (58370) put on him by call, he the caster: the critical chance modifier of each hit
         *     (op 7, as the engine's crit roll applies it to a spell) is 5, and was 0.
         *
         * `ragingBlowEnraged`: `alone=<the blow landed with each Enrage alone, in the order above>,none=<how the cast
         * with none ended>,later=<the state>/<Death Wish held>/<Berserker Rage held>/<how the cast ended>,glyph=<the
         * main hit's modifier before>/<the off hit's>><the main hit's after>/<the off hit's>`. OK at
         * `alone=1/1/1/1,none=23,later=1/1/0/lands,glyph=0/0>5/5` on both trees (the W5 master holds the state rule:
         * WR22).
         */
        class WarriorRagingBlowEnraged : public RagingBlowScenario
        {
        public:
            WarriorRagingBlowEnraged()
                : RagingBlowScenario("warrior-raging-blow-enraged", 1932, "ragingBlowEnraged") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps[k] = Wait(k == kStage ? kShortMs : k == kBoth ? kBothMs : kStepMs);
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kStage)
                {
                    camel->SetArmor(0);
                    reads["state"] = Enraged(*p) ? 1 : 0;
                    return;
                }
                if (k >= kAlone && k < kAlone + kEnrages)
                {
                    ReadAlone(*p, *camel, k, reads);
                }
                else if (k == kNone)
                {
                    RemoveEnrages(*p);
                    reads["state"] = Enraged(*p) ? 1 : 0;
                    ArmCleanBlow(*p);
                    CastBlow(*p, *camel, k, reads);
                }
                else if (k == kBoth)
                {
                    RemoveEnrages(*p);
                    reads["wish"] = EnrageBy(*p, kDeathWish) ? 1 : 0;
                    reads["rageSet"] = EnrageBy(*p, kBerserkerRage) ? 1 : 0;
                    reads["rageMs"] = HolderMsOf(p, kBerserkerRage);
                    m_rec.Note("Death Wish and Berserker Rage on him by call, the second for " + std::to_string(reads["rageMs"]) + " ms");
                }
                else if (k == kLater)
                {
                    reads["state"] = Enraged(*p) ? 1 : 0;
                    reads["wish"] = Holds(p, kDeathWish);
                    reads["rageHeld"] = Holds(p, kBerserkerRage);
                    ArmCleanBlow(*p);
                    CastBlow(*p, *camel, k, reads);
                }
                else
                {
                    reads["mainBefore"] = FlatModOf(*p, kMainHit, SPELLMOD_CRITICAL_CHANCE);
                    reads["offBefore"] = FlatModOf(*p, kOffHit, SPELLMOD_CRITICAL_CHANCE);
                    PutAura(p, kGlyphOfRagingBlow, p);
                    reads["glyph"] = Holds(p, kGlyphOfRagingBlow);
                    reads["mainAfter"] = FlatModOf(*p, kMainHit, SPELLMOD_CRITICAL_CHANCE);
                    reads["offAfter"] = FlatModOf(*p, kOffHit, SPELLMOD_CRITICAL_CHANCE);
                    m_rec.Note("Glyph of Raging Blow on him by call, he the caster: the hits' critical chance modifier " +
                               std::to_string(reads["mainBefore"]) + "/" + std::to_string(reads["offBefore"]) + " then " +
                               std::to_string(reads["mainAfter"]) + "/" + std::to_string(reads["offAfter"]));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                std::string alone;
                bool staged = m_weapons && read(kStage, "state") == 0;
                bool landed = true;
                for (uint32 i = 0; i < kEnrages; ++i)
                {
                    uint32 const k = kAlone + i;
                    bool const lands = BlowWord(k) == "lands" && read(k, "rage") == kCostRage;
                    alone += std::string(i ? "/" : "") + (lands ? "1" : "0");
                    landed = landed && lands;
                    staged = staged && read(k, "clear") == 1 && read(k, "state") == 1 && read(k, "held") == 1 && Took(st, k);
                }
                std::string const none = BlowWord(kNone);
                std::string const later = std::to_string(read(kLater, "state")) + "/" + std::to_string(read(kLater, "wish")) + "/" +
                                          std::to_string(read(kLater, "rageHeld")) + "/" + BlowWord(kLater);
                std::string const glyph = std::to_string(read(kGlyph, "mainBefore")) + "/" + std::to_string(read(kGlyph, "offBefore")) + ">" +
                                          std::to_string(read(kGlyph, "mainAfter")) + "/" + std::to_string(read(kGlyph, "offAfter"));
                std::string const value = "alone=" + alone + ",none=" + none + ",later=" + later + ",glyph=" + glyph;
                staged = staged && Took(st, kNone) && Took(st, kLater) && read(kNone, "state") == 0 && read(kNone, "rage") == 0 &&
                         read(kBoth, "wish") == 1 &&
                         read(kBoth, "rageSet") == 1 && read(kBoth, "rageMs") == kRageMs && read(kGlyph, "glyph") == 1;
                if (!staged)
                {
                    return "INVALID(an Enrage did not land on him by call, the state was not clear before it, Death Wish and Berserker Rage did "
                           "not land together, or the glyph did not: " + value + ")";
                }
                bool const ok = landed && value == "alone=1/1/1/1,none=23,later=1/1/0/lands,glyph=0/0>5/5";
                std::string const detail =
                    "Raging Blow needs the Enrage aura state (caster aura state 17): each of Death Wish, Berserker Rage, the Enrage talent's "
                    "buff and Unholy Frenzy alone opens it, none refuses it with 23, and with Berserker Rage gone and Death Wish standing it "
                    "still lands; Glyph of Raging Blow adds 5 to the critical chance of both hits";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order: the stage, one for each Enrage alone, none, the two together, the blow after the
            /// clock, the glyph.
            enum : uint32
            {
                kStage, kAlone, kAloneLast = kAlone + 3, kNone, kBoth, kLater, kGlyph,
                kSteps
            };

            static constexpr uint32 kEnrages = 4;               ///< the Enrages put on him one at a time
            static constexpr uint32 kBothMs = 10500;            ///< Berserker Rage's 10000 ms and a margin
            static constexpr int64 kRageMs = 10000;             ///< Berserker Rage's duration

            /// Each of the four Enrages taken off him.
            static void RemoveEnrages(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kDeathWish);
                p.Auras().RemoveAurasDueToSpell(kBerserkerRage);
                p.Auras().RemoveAurasDueToSpell(kEnrageBuff);
                p.Auras().RemoveAurasDueToSpell(kUnholyFrenzy);
            }

            /// The Enrage of step k alone on him (Death Wish, Berserker Rage, the talent's buff, Unholy Frenzy in that
            /// order), the other three taken off first: the state read clear, the Enrage put on and the state read set,
            /// the blow cast, the Enrage taken off again. Unholy Frenzy is the Camel's aura on him, as another class's
            /// Enrage reaches him; the other three are his own casts at himself (EnrageBy).
            void ReadAlone(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                static uint32 const enrages[kEnrages] = { kDeathWish, kBerserkerRage, kEnrageBuff, kUnholyFrenzy };
                uint32 const which = enrages[k - kAlone];
                RemoveEnrages(p);
                reads["clear"] = Enraged(p) ? 0 : 1;
                bool state = false;
                if (which == kUnholyFrenzy)
                {
                    PutAura(&p, kUnholyFrenzy, &camel);
                    state = Enraged(p);
                }
                else
                {
                    state = EnrageBy(p, which);
                }
                reads["state"] = state ? 1 : 0;
                reads["held"] = Holds(&p, which);
                ArmCleanBlow(p);
                CastBlow(p, camel, k, reads);
                p.Auras().RemoveAurasDueToSpell(which);
                m_rec.Note("alone: " + U(which) + " on him, the state " + (reads["state"] ? "set" : "clear") + ", the blow " +
                           std::to_string(reads["cast"]) + ", rage taken " + std::to_string(reads["rage"]) + " tenths");
            }
        };
    }

    void RegisterWarriorRagingBlowScenarios(Runner& r)
    {
        r.Register(new WarriorRagingBlow());
        r.Register(new WarriorRagingBlowAvoidance());
        r.Register(new WarriorRagingBlowEnraged());
    }
}
