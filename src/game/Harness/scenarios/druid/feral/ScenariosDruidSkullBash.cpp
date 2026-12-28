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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidSkullBash.cpp
 * @brief Skull Bash (2417): the charge at the target and the interrupt of its cast, in Cat and in Bear Form; and Feral
 * Charge (Cat) of a rooted druid (3684).
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& SkullBashPrints()
        {
            static std::vector<SpellPrint> const prints = DruidPrints(
            {
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80964: 26 fields, fnv 486cb2c3
{ 80964, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 80965: 26 fields, fnv 486cb2c3
{ 80965, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93983: 26 fields, fnv b0a02fd5
{ 93983, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93985: 26 fields, fnv 4daf6710
{ 93985, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 686: 26 fields, fnv 6ec63164
{ 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45334: 26 fields, fnv 2e31d0d3
{ 45334, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2417 `druid-skull-bash`: a level 85 night elf druid with no talents, who knows both Skull Bashes, on the
         * flat ground of the harness stage with the Camel twelve yards ahead of him on +x (beyond melee reach, inside
         * the bash's 13 yards). The Camel casts Shadow Bolt (686, a plain cast left running) and he bashes it as the
         * client casts it, its special hit forced to land:
         *  1. in Cat Form (80965). Read 1.5 s later: how far he stands from the Camel, and whether a second Shadow
         *     Bolt of the Camel's starts (its Shadow school locked or not);
         *  2. 4.6 s after the bash: whether a third one starts;
         *  3. the Camel moved twelve yards ahead of him again, in Bear Form (80964), its cooldown cleared by call;
         *     read as step 1;
         *  4. as step 2;
         *  5. the Camel moved again, in Cat Form, the bash forced to be dodged: whether the Camel's cast stopped (an
         *     interrupt off the global cooldown cannot be dodged since patch 4.1, so it does);
         *  6. the Camel twelve yards ahead, in Cat Form, rooted by call (45334, a root with no damage): whether the
         *     bash is refused or takes its energy, and whether the Camel's cast runs on.
         * Every bolt he does not stop is interrupted by call before the next one starts, so that a read tells the
         * school's lock from a cast still running.
         *
         * `cat=<stopped|no>/<locked|open>/<open|locked>/<near|far>,bear=<the same>,dodged=<yes|no>,
         * rooted=<refused|spent>/<running|stopped>`: the bolt stopped, the second bolt and the third (`locked` when
         * the Camel's Shadow school is locked), whether he stands below 5 yards from the Camel. OK at
         * `cat=stopped/locked/open/near,bear=stopped/locked/open/near,dodged=yes,rooted=refused/running`: the
         * client's text (80964, 80965:
         * "You charge and skull bash the target, interrupting spellcasting and preventing any spell in that school
         * from being cast", 4000 ms on 93985), and no charge for a rooted druid. A tree whose bashes only spend their
         * power reads `cat=no/open/open/far,bear=no/open/open/far,dodged=no,rooted=spent/running`; one that lets the
         * bash be dodged reads `dodged=no`.
         */
        class DruidSkullBash : public DruidProofScenario
        {
        public:
            DruidSkullBash() : DruidProofScenario("druid-skull-bash", 2417, "skullBash") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBearBash, kCatBash }; }
            float TargetDistance() const override { return kStartYards; }
            bool TakesDamage() const override { return true; }
            std::vector<SpellPrint> Prints() const override { return SkullBashPrints(); }

            std::vector<Step> Steps() const override
            {
                // the third bash locks the Camel's school as well: the last step waits the lock out
                return { WaitRead(kLateMs, kReadMs), WaitRead(kShortMs, kShortReadMs), WaitRead(kLateMs, kReadMs),
                         WaitRead(kShortMs, kShortReadMs), WaitRead(kLateMs, kShortReadMs),
                         WaitRead(kShortMs, kShortReadMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                // each charge carries him to the Camel
                PlanExploration(st, *camel);
                PlanExploration(st, *p);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const bash = k == kCatStep || k == kBearStep;
                if (bash && atRead)
                {
                    float const yards = (camel->Where().Pos() - p->Where().Pos()).magnitude();
                    reads["near"] = yards < kNearYards ? 1 : 0;
                    reads["second"] = Bolt(*camel, *p);
                    char text[112];
                    snprintf(text, sizeof(text),
                             "he stands %.1f yd from the Camel; its second bolt starts unlocked: %s",
                             yards, Word(reads["second"] == 1));
                    m_rec.Note(text);
                }
                else if (bash)
                {
                    if (k == kBearStep)
                    {
                        MoveAhead(*p, *camel);
                    }
                    Bash(reads, *p, *camel, k == kBearStep ? kBear : kCat, Combat::ForcedOutcome::Hit);
                }
                else if (!atRead && (k == kDodgeStep || k == kRootedStep))
                {
                    MoveAhead(*p, *camel);
                    Bash(reads, *p, *camel, kCat,
                         k == kDodgeStep ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit,
                         k == kRootedStep);
                    StopBolt(*camel);
                }
                else if (!atRead)
                {
                    reads["third"] = Bolt(*camel, *p);
                    m_rec.Note(std::string("its third bolt starts unlocked: ") + Word(reads["third"] == 1));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k : { kCatStep, kBearStep, kDodgeStep, kRootedStep })
                {
                    if (Kept(st, k, "casting") != 1)
                    {
                        return "INVALID(the Camel did not start its cast)";
                    }
                    bool const hit = k == kCatStep || k == kBearStep;
                    if (k != kRootedStep && (Kept(st, k, "rolled") != 1 || (hit && Kept(st, k, "spent") != 1)))
                    {
                        return "INVALID(his bash was not cast or did not take the forced roll)";
                    }
                }
                int64 const taken = Kept(st, kRootedStep, "taken");
                if (Kept(st, kRootedStep, "rooted") != 1 || (taken != 0 && taken != kCatCost))
                {
                    return "INVALID(he was not rooted, or his energy moved by neither nothing nor the cost)";
                }
                std::string const value = "cat=" + Form(st, kCatStep) + ",bear=" + Form(st, kBearStep) +
                                          ",dodged=" + Word(Kept(st, kDodgeStep, "stopped") == 1) +
                                          ",rooted=" + (taken == 0 ? "refused" : "spent") + "/" +
                                          (Kept(st, kRootedStep, "stopped") == 1 ? "stopped" : "running");
                bool const ok = value == "cat=stopped/locked/open/near,bear=stopped/locked/open/near,dodged=yes,"
                                         "rooted=refused/running";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Skull Bash charges, stops the cast and locks its school for 4 s; "
                       "it cannot be dodged, and rooted it does nothing)";
            }

        private:
            static constexpr uint32 kCatBash = 80965;
            static constexpr uint32 kBearBash = 80964;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kRoot = 45334;          ///< Feral Charge Effect: a root alone
            static constexpr uint32 kCatCost = 25;          ///< energy
            static constexpr uint32 kBearCost = 150;        ///< rage in tenths
            static constexpr float kStartYards = 12.0f;
            static constexpr float kNearYards = 5.0f;
            static constexpr uint32 kReadMs = 800;          ///< the charge (0.3 s) is over, a bolt not stopped runs
            static constexpr uint32 kLateMs = 4600;         ///< from a bash to the bolt after its 4 s lock
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kShortReadMs = 200;

            static constexpr uint32 kCatStep = 0;
            static constexpr uint32 kBearStep = 2;
            static constexpr uint32 kDodgeStep = 4;
            static constexpr uint32 kRootedStep = 5;
            static constexpr size_t kSteps = kRootedStep + 1;

            /// 1 when a bolt of the Camel's at him starts with its Shadow school free, 0 with the school locked (a
            /// plain cast starts all the same: the lock is read by the creature's AI) or when none starts. One still
            /// running is interrupted first, and one that starts is interrupted again (no lock comes of either).
            int64 Bolt(Creature& camel, Player& p)
            {
                StopBolt(camel);
                bool const locked = camel.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_SHADOW);
                bool const started = EnemyStartsCast(camel, p, kShadowBolt);
                StopBolt(camel);
                return started && !locked ? 1 : 0;
            }

            static void StopBolt(Creature& camel)
            {
                camel.Casting().InterruptNonMeleeSpells(false);
                EnemyCastDone(camel);
            }

            /// The Camel moved by call twelve yards ahead of him on +x.
            void MoveAhead(Player& p, Creature& camel)
            {
                float const x = p.Where().X() + kStartYards;
                float const y = p.Where().Y();
                camel.NearTeleportTo(x, y, Ground(x, y, P0.z), camel.Where().Facing());
                p.SetInFront(&camel);
            }

            /// The Camel's bolt started, then his bash of the form `form` at it as the client casts it, its special hit
            /// forced to `hit`. Kept: `casting` the bolt ran, `rolled` the bash took that roll, `spent` it took its
            /// cost, `taken` what it took, `stopped` the bolt is gone afterwards. With `root` he is rooted by call
            /// before the cast and freed after it, `rooted` kept. His auto-attack, which the charge starts, is stopped.
            void Bash(std::map<std::string, int64>& reads, Player& p, Creature& camel, uint32 form,
                      Combat::ForcedOutcome hit, bool root = false)
            {
                uint32 const spell = form == kCat ? kCatBash : kBearBash;
                Powers const power = form == kCat ? POWER_ENERGY : POWER_RAGE;
                EnterForm(p, form);
                HoldInCombat(p, camel);
                SetEnergy(p, p.GetMaxPower(POWER_ENERGY));
                SetRage(p, p.GetMaxPower(POWER_RAGE));
                ReadyAgain(p, spell);
                if (root)
                {
                    PutAura(&p, kRoot, &camel);
                    reads["rooted"] = p.Blocked(Motion::ReasonRooted) ? 1 : 0;
                }
                reads["casting"] = EnemyStartsCast(camel, p, kShadowBolt) ? 1 : 0;
                uint32 const before = p.GetPower(power);
                ArmStrike(p, hit);
                size_t const logged = ForcedOutcomes::LogSize();
                CastAsClient(&p, spell, &camel, 1);
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(logged))
                {
                    if (ask.attacker == p.GetObjectGuid().GetRawValue() &&
                        ask.roll == Combat::ForcedRoll::SpecialHit && ask.answered && ask.outcome == hit)
                    {
                        reads["rolled"] = 1;
                    }
                }
                DropForced();
                p.Combat().AttackStop();
                p.Auras().RemoveAurasDueToSpell(kRoot);
                reads["taken"] = int64(before) - int64(p.GetPower(power));
                reads["spent"] = before - p.GetPower(power) == (form == kCat ? kCatCost : kBearCost) ? 1 : 0;
                Spell const* cast = camel.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                reads["stopped"] = cast && cast->m_spellInfo->ID == kShadowBolt ? 0 : 1;
                m_rec.Note("his " + std::to_string(spell) + ": the bolt ran " + Word(reads["casting"] == 1) +
                           ", took " + std::to_string(before - p.GetPower(power)) + " power, the roll " +
                           Word(reads["rolled"] == 1) + ", the bolt stopped " + Word(reads["stopped"] == 1));
            }

            /// One form's part of the line.
            static std::string Form(St const& st, uint32 step)
            {
                return std::string(Kept(st, step, "stopped") == 1 ? "stopped" : "no") + "/" +
                       (Kept(st, step, "second") == 1 ? "open" : "locked") + "/" +
                       (Kept(st, step + 1, "third") == 1 ? "open" : "locked") + "/" +
                       (Kept(st, step, "near") == 1 ? "near" : "far");
            }
        };

        /**
         * S3684 `druid-feral-charge-rooted`: a level 85 druid who knows Feral Charge (Cat) (49376) in Cat Form, the Camel
         * fifteen yards ahead of him. Step 0: he is rooted by call (45334) and casts the charge as the client does; then
         * he leaves the form and shifts back into it, which has not freed a druid of a root since patch 4.0.6, the root is
         * taken off by call, and he casts it again. Read 1 s later: how far he stands from the Camel.
         *
         * `feralRooted`: `rooted=<refused|spent>,shifted=<free|rooted>,leap=<energy the second charge took>/<near|far>`.
         * OK at `rooted=refused,shifted=rooted,leap=10/near`. BUG with no check of the root: `rooted=spent`.
         */
        class DruidFeralChargeRooted : public DruidProofScenario
        {
        public:
            DruidFeralChargeRooted() : DruidProofScenario("druid-feral-charge-rooted", 3684, "feralRooted") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCatCharge }; }
            float TargetDistance() const override { return kStartYards; }
            bool TakesDamage() const override { return true; }
            std::vector<SpellPrint> Prints() const override { return SkullBashPrints(); }
            std::vector<Step> Steps() const override { return { WaitRead(1500, 1000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                PlanExploration(st, *camel);
                PlanExploration(st, *p);
                if (atRead)
                {
                    m_near = (camel->Where().Pos() - p->Where().Pos()).magnitude() < kNearYards;
                    return;
                }
                m_staged = EnterForm(*p, kCat);
                HoldInCombat(*p, *camel);
                PutAura(p, kRoot, camel);
                m_staged = m_staged && p->Blocked(Motion::ReasonRooted);
                m_rootedCost = Leap(*p, *camel);
                EnterForm(*p, 0);
                SwapForm(*p, kCat);
                m_freed = !p->Blocked(Motion::ReasonRooted);
                p->Auras().RemoveAurasDueToSpell(kRoot);
                m_freeCost = Leap(*p, *camel);
                m_rec.Note("rooted the charge took " + std::to_string(m_rootedCost) + " energy; shifted he is " +
                           (m_freed ? "free" : "rooted") + "; with the root gone it took " + std::to_string(m_freeCost));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(he was not in Cat Form or not rooted)";
                }
                std::string const value = std::string("rooted=") + (m_rootedCost ? "spent" : "refused") +
                                          ",shifted=" + (m_freed ? "free" : "rooted") + ",leap=" +
                                          std::to_string(m_freeCost) + "/" + (m_near ? "near" : "far");
                bool const ok = value == "rooted=refused,shifted=rooted,leap=10/near";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a rooted druid cannot leap at his target, and shifting does not free him)";
            }

        private:
            static constexpr uint32 kCatCharge = 49376;
            static constexpr uint32 kRoot = 45334;          ///< Feral Charge Effect: a root alone
            static constexpr float kStartYards = 15.0f;
            static constexpr float kNearYards = 7.0f;

            /// The charge cast at the Camel with full energy and its cooldown cleared; the energy it took.
            int64 Leap(Player& p, Creature& camel)
            {
                SetEnergy(p, p.GetMaxPower(POWER_ENERGY));
                ReadyCast(p, kCatCharge);
                uint32 const before = p.GetPower(POWER_ENERGY);
                CastAsClient(&p, kCatCharge, &camel, 1);
                p.Combat().AttackStop();
                return int64(before) - int64(p.GetPower(POWER_ENERGY));
            }

            bool m_staged = false;
            bool m_freed = false;
            bool m_near = false;
            int64 m_rootedCost = -1;
            int64 m_freeCost = -1;
        };
    }

    void RegisterDruidSkullBashScenarios(Runner& r)
    {
        r.Register(new DruidSkullBash());
        r.Register(new DruidFeralChargeRooted());
    }
}
