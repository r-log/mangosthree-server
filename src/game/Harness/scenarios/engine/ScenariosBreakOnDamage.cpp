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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosBreakOnDamage.cpp
 * @brief The scenarios of the break chance of a root (915) and of a fear (916): a hit breaks one by a chance of its
 * counted damage over 8% of the holder's maximum health, and never in the holder's first half second.
 *
 * Both stage a level 85 human warrior (StagedWarriorScenario, so that the forced proc seam is installed) whose maximum
 * health is 150000 and whose armor is off, and the Camel as the attacker. Each control is put on him by a triggered
 * self-cast with the Camel as its original caster (as the server's own 83302 is cast: no hit roll for a self-cast), the
 * old holder taken off first, and its age is then set by call (the holder's maximum duration 60000 and its duration
 * short of that by the age: the holder's own reading, whatever diminishing returns cut the cast to). Every forced
 * answer is armed for him and the aura's spell, and what no roll took is dropped after the act.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of the root 83302, Fear (5782), Shadow Shock (29712) and Precision (13843), as prints.py
        /// writes them from the client data.
        std::vector<SpellPrint> const& BreakPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 83302: 26 fields, fnv c1d55c6d
{ 83302, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5782: 72 fields, fnv 0a17642c
{ 5782, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 29712: 26 fields, fnv 077f6c86
{ 29712, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 3699 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 601 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13843: 49 fields, fnv c66a1548
{ 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// What both scenarios share: the control put on him and aged, the proc answers armed for it, his health.
        class BreakScenario : public WarriorProofScenario
        {
        public:
            BreakScenario(char const* name, int order, char const* ownCategory)
                : WarriorProofScenario(name, order, ownCategory) {}

        protected:
            bool TakesDamage() const override { return true; }
            float TargetDistance() const override { return 5.0f; }

            /// Every step is a wait whose act is in ReadOwn.
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < StepCount(); ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            virtual uint32 StepCount() const = 0;
            std::vector<SpellPrint> Prints() const override { return BreakPrints(); }

            /// The control `spell` put on him by a triggered self-cast with `camel` as its original caster, the old
            /// holder taken off first, then aged `ageMs` by call; 1 when he holds it, else 0.
            static int64 PutControl(Player& p, Creature& camel, uint32 spell, int32 ageMs)
            {
                p.Auras().RemoveAurasDueToSpell(spell);
                p.Auras().ClearDiminishings();          // the fourth in a row would find him immune
                p.CastSpell(&p, spell, true, NULL, NULL, camel.GetObjectGuid());
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(spell);
                if (!holder)
                {
                    return 0;
                }
                holder->SetAuraMaxDuration(kHoldMs);
                holder->SetAuraDuration(kHoldMs - ageMs);
                return 1;
            }

            /// The age of his holder of `spell`, as the engine reads it (its maximum duration less its duration); -1
            /// when he holds none.
            static int64 AgeOf(Player& p, uint32 spell)
            {
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(spell);
                return holder ? int64(holder->GetAuraMaxDuration() - holder->GetAuraDuration()) : -1;
            }

            /// His maximum health set to kHealth and his health to it; the maximum read back.
            static int64 StageHealth(Player& p)
            {
                return int64(StageMaxHealth(p, kHealth));
            }

            /// `answers` answers of `lands` armed for the roll of `spell`'s break chance on him (a fear holds two auras
            /// that take the proc, so the roll is asked once for each of them).
            static void ArmBreak(Player& p, uint32 spell, bool lands, uint32 answers)
            {
                for (uint32 i = 0; i < answers; ++i)
                {
                    ForceProc(p, spell, lands);
                }
            }

            /// How many times the break roll of `spell` on him asked the seam from the `from`th ask of the log on, and
            /// how many of those it answered; the first answer's value is `lands`.
            struct Asks
            {
                uint32 asked = 0;
                uint32 answered = 0;
                bool lands = false;
            };
            static Asks AsksOf(Player& p, uint32 spell, size_t from)
            {
                Asks asks;
                uint64 const owner = p.GetObjectGuid().GetRawValue();
                for (ForcedProcs::Asked const& ask : ForcedProcs::LogFrom(from))
                {
                    if (ask.owner == owner && ask.aura == spell)
                    {
                        ++asks.asked;
                        if (ask.answered)
                        {
                            if (!asks.answered)
                            {
                                asks.lands = ask.lands;
                            }
                            ++asks.answered;
                        }
                    }
                }
                return asks;
            }

            static constexpr uint32 kRoot = 83302;
            static constexpr uint32 kFear = 5782;
            static constexpr uint32 kShadowShock = 29712;
            static constexpr uint32 kPrecision = 13843;
            static constexpr uint32 kHealth = 150000;           ///< his maximum health: 8% of it is 12000
            static constexpr uint32 kSureDamage = 12000;        ///< 8% of kHealth
            static constexpr int32 kHoldMs = 60000;             ///< the holder's maximum duration, so that none runs out
            static constexpr int32 kYoungMs = 200;              ///< inside the first half second
            static constexpr int32 kOldMs = 700;                ///< past it
            static constexpr uint32 kStepMs = 2500;
        };

        /**
         * S915 `cc-break-root`: a root breaks on a hit by a chance of the hit's counted damage over 8% of the holder's
         * maximum health, and never in its first half second (the retail 4.3.4 sniff, build 15595: 62 hits inside half
         * a second broke nothing, and later the chance fits the damage over 0.080 of the maximum health). The root is
         * 83302 (MOD_ROOT, 4000 ms, proc chance 100), the hit the Camel's white swing at him (forced to a plain hit,
         * his armor off, its damage pinned), his maximum health 150000 (StageMaxHealth), set before each swing. Steps,
         * each acting first:
         *  1. the Camel's Precision put on it, his maximum health staged;
         *  2. the root put on him aged kYoungMs, a 20000 swing: held, with the seam asked nothing;
         *  3. the root aged kOldMs, a 2000 swing (a chance of 2000 / 12000, 16.7%) with a failed answer armed: held;
         *  4. the same with a landed answer armed: gone;
         *  5. the root aged kOldMs, a 13000 swing (8% of his maximum health or more: 100%), no answer armed: gone,
         *     with the seam asked nothing (a sure chance never asks).
         * 13000 stands for the 12000 that is 8% of 150000, so that no rounding of the swing's damage can leave it
         * short.
         *
         * `root`: `young=<held>,fail=<held>,land=<held>,sure=<held>`, 1 when he still holds 83302 right after the
         * swing, else 0. OK at `young=1,fail=1,land=0,sure=0`: the window, the chance asked and failed, asked and
         * landed, and a sure break without an ask. On a build that breaks a root by the hit over 25 x level - 150
         * (1975 at 85) at once, every swing of 2000 or more breaks it, the seam is never asked and
         * `young=0,fail=0,land=0,sure=0` reads BUG.
         */
        class CcBreakRoot : public BreakScenario
        {
        public:
            CcBreakRoot() : BreakScenario("cc-break-root", 915, "root") {}

        protected:
            uint32 StepCount() const override { return kSteps; }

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
                        PutAura(camel, kPrecision, camel);
                        reads["precision"] = Holds(camel, kPrecision);
                        reads["max"] = StageHealth(*p);
                        reads["armorOff"] = NoArmor(*p) ? 1 : 0;
                        m_rec.Note("the Camel's Precision " + HolderOf(camel, kPrecision) + ", his maximum health " + std::to_string(reads["max"]));
                        break;
                    case kYoung:
                        Swing(st, k, *p, *camel, kYoungMs, 20000, 1975, false, false);
                        break;
                    case kFail:
                        Swing(st, k, *p, *camel, kOldMs, 2000, 1975, true, false);
                        break;
                    case kLand:
                        Swing(st, k, *p, *camel, kOldMs, 2000, 1975, true, true);
                        break;
                    default:
                        Swing(st, k, *p, *camel, kOldMs, 13000, kSureDamage, false, false);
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
                std::string const value = "young=" + std::to_string(Kept(st, kYoung, "held")) + ",fail=" + std::to_string(Kept(st, kFail, "held")) +
                                          ",land=" + std::to_string(Kept(st, kLand, "held")) + ",sure=" + std::to_string(Kept(st, kSure, "held"));
                bool staged = Kept(st, kStage, "precision") == 1 && Kept(st, kStage, "max") == int64(kHealth) && Kept(st, kStage, "armorOff") == 1;
                for (uint32 k = kYoung; k <= kSure; ++k)
                {
                    staged = staged && Kept(st, k, "put") == 1 && Kept(st, k, "logged") == 1 && Kept(st, k, "max") == int64(kHealth) &&
                             Kept(st, k, "total") >= Kept(st, k, "want");
                }
                staged = staged && Kept(st, kYoung, "age") < 500 && Kept(st, kFail, "age") >= 500 && Kept(st, kLand, "age") >= 500 &&
                         Kept(st, kSure, "age") >= 500;
                if (!staged)
                {
                    return "INVALID(the Camel did not hold Precision, his maximum health was not " + U(kHealth) + ", a root did not land at its age, or a swing was not logged at its pinned damage: " + value + ")";
                }
                bool const ok = Kept(st, kYoung, "held") == 1 && Kept(st, kFail, "held") == 1 && Kept(st, kLand, "held") == 0 &&
                                Kept(st, kSure, "held") == 0 && Kept(st, kYoung, "asked") == 0 &&
                                Kept(st, kFail, "asked") == 1 && Kept(st, kFail, "answered") == 1 && Kept(st, kFail, "lands") == 0 &&
                                Kept(st, kLand, "asked") == 1 && Kept(st, kLand, "answered") == 1 && Kept(st, kLand, "lands") == 1 &&
                                Kept(st, kSure, "asked") == 0;
                std::string const detail =
                    "a root breaks on a hit by the hit's counted damage over 8% of his maximum health (" + U(kHealth) + "), never in its first half second: a " +
                    std::to_string(Kept(st, kYoung, "total")) + " swing at age " + std::to_string(Kept(st, kYoung, "age")) + " ms left it with " +
                    std::to_string(Kept(st, kYoung, "asked")) + " asks; at age " + std::to_string(Kept(st, kFail, "age")) + " ms a " +
                    std::to_string(Kept(st, kFail, "total")) + " swing asked " + std::to_string(Kept(st, kFail, "asked")) + " time, answered failed, and " +
                    "asked " + std::to_string(Kept(st, kLand, "asked")) + " time, answered landed; a " + std::to_string(Kept(st, kSure, "total")) +
                    " swing broke it with " + std::to_string(Kept(st, kSure, "asked")) + " asks; wanted young=1,fail=1,land=0,sure=0";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The root put on him aged `ageMs`, the Camel's white swing of `amount` at him (his health at its maximum
            /// first), a failed or a landed proc answer armed when `armed`, and what he holds right after it read.
            void Swing(St& st, uint32 k, Player& p, Creature& camel, int32 ageMs, uint32 amount, uint32 least, bool armed, bool lands)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["put"] = PutControl(p, camel, kRoot, ageMs);
                reads["age"] = AgeOf(p, kRoot);
                reads["max"] = StageHealth(p);
                NoArmor(p);
                CamelDamage(camel, amount);
                reads["want"] = int64(least);
                size_t const mark = ForcedProcs::LogSize();
                if (armed)
                {
                    ArmBreak(p, kRoot, lands, 1);
                }
                CamelSwing const swing = CamelSwingsAt(camel, p, Combat::ForcedOutcome::Hit, m_rec);
                Asks const asks = AsksOf(p, kRoot, mark);
                DropForcedProcs();
                reads["held"] = Holds(&p, kRoot);
                reads["logged"] = swing.logged && swing.answered ? 1 : 0;
                reads["total"] = swing.total;
                reads["asked"] = int64(asks.asked);
                reads["answered"] = int64(asks.answered);
                reads["lands"] = asks.lands ? 1 : 0;
                m_rec.Note("the root " + HolderOf(&p, kRoot) + " aged " + std::to_string(reads["age"]) + " ms, his maximum health " +
                           std::to_string(reads["max"]) + "; the Camel's swing of " + std::to_string(swing.total) + ": the break roll asked " +
                           U(asks.asked) + " time" + (asks.asked == 1 ? "" : "s") + ", " + (asks.answered ? (asks.lands ? "answered landed" : "answered failed") : "no answer armed") +
                           "; he " + (reads["held"] ? "still holds" : "no longer holds") + " it");
            }

            /// The steps, in order.
            enum : uint32
            {
                kStage, kYoung, kFail, kLand, kSure,
                kSteps
            };
        };

        /**
         * S916 `cc-break-fear`: a fear breaks the same way: Fear (5782) on him aged kOldMs, the Camel's Shadow Shock
         * (29712, one shadow damage effect, instant: speed 0, so its hit and the break roll land inside the cast, where
         * a missile such as Ice Lance, speed 38, lands them after the reads) at him with its base points set to
         * kShockBase (a damage of 3001 to 3601: over 1975 and under 8% of his maximum health, 12000), made as
         * EnemyCastsAt makes a cast of the Camel's (hostile for the cast alone, its spell hit raised by 100, the magic
         * hit, resist and partial rolls forced to a plain hit and Precision on it, so that nothing misses or resists).
         * A fear holds two auras that take the proc (the fear and its root), so two answers are armed for each cast.
         * Steps, each acting first:
         *  1. the Camel's Precision put on it, his maximum health staged;
         *  2. the fear put on him, the Shock at him with a failed answer armed: held, then taken off him (a held
         *     fear would move him for the rest of the step);
         *  3. the same with a landed answer armed: gone.
         *
         * `fear`: `fail=<held>,land=<held>,hit=<the Shock's damage, taken off his health, of the failed cast>/<of the
         * landed one>`, 1 when he still holds 5782 right after the cast. OK at `fail=1,land=0` with each hit between
         * 1975 and 12000 (the chance about 3300 / 12000, 27%, asked and answered). On a build that breaks a fear by the
         * hit over 25 x level - 150 (1975 at 85) at once, both break and `fail=0,land=0` reads BUG.
         */
        class CcBreakFear : public BreakScenario
        {
        public:
            CcBreakFear() : BreakScenario("cc-break-fear", 916, "fear") {}

        protected:
            uint32 StepCount() const override { return kSteps; }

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
                    PutAura(camel, kPrecision, camel);
                    reads["precision"] = Holds(camel, kPrecision);
                    reads["max"] = StageHealth(*p);
                    m_rec.Note("the Camel's Precision " + HolderOf(camel, kPrecision) + ", his maximum health " + std::to_string(reads["max"]));
                    return;
                }
                bool const lands = k == kLand;
                reads["put"] = PutControl(*p, *camel, kFear, kOldMs);
                reads["age"] = AgeOf(*p, kFear);
                reads["max"] = StageHealth(*p);
                p->SetHealth(p->GetMaxHealth());
                int64 const before = int64(p->GetHealth());
                size_t const mark = ForcedProcs::LogSize();
                ArmBreak(*p, kFear, lands, 2);
                ShockAt(*camel, *p);
                int64 const hit = before - int64(p->GetHealth());
                Asks const asks = AsksOf(*p, kFear, mark);
                DropForcedProcs();
                DropForced();
                reads["held"] = Holds(p, kFear);
                reads["hit"] = hit;
                reads["asked"] = int64(asks.asked);
                reads["answered"] = int64(asks.answered);
                reads["lands"] = asks.lands ? 1 : 0;
                m_rec.Note("the fear " + HolderOf(p, kFear) + " aged " + std::to_string(reads["age"]) + " ms, his maximum health " + std::to_string(reads["max"]) +
                           "; the Camel's Shadow Shock took " + std::to_string(hit) + " off his health: the break roll asked " + U(asks.asked) + " time" +
                           (asks.asked == 1 ? "" : "s") + ", " + (asks.answered ? (asks.lands ? "answered landed" : "answered failed") : "no answer armed") +
                           "; he " + (reads["held"] ? "still holds" : "no longer holds") + " it");
                // a fear that holds moves him for the rest of the step, into areas the plan does not explore
                // (noPersistence reads each EXPLORE_AREA criteria the run fires): it is taken off once read
                p->Auras().RemoveAurasDueToSpell(kFear);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const value = "fail=" + std::to_string(Kept(st, kFail, "held")) + ",land=" + std::to_string(Kept(st, kLand, "held")) +
                                          ",hit=" + std::to_string(Kept(st, kFail, "hit")) + "/" + std::to_string(Kept(st, kLand, "hit"));
                bool staged = Kept(st, kStage, "precision") == 1 && Kept(st, kStage, "max") == int64(kHealth);
                for (uint32 k = kFail; k <= kLand; ++k)
                {
                    staged = staged && Kept(st, k, "put") == 1 && Kept(st, k, "max") == int64(kHealth) && Kept(st, k, "age") >= 500;
                }
                if (!staged)
                {
                    return "INVALID(the Camel did not hold Precision, his maximum health was not " + U(kHealth) + ", or a fear did not land at its age: " + value + ")";
                }
                bool const hitsInBand = HitInBand(Kept(st, kFail, "hit")) && HitInBand(Kept(st, kLand, "hit"));
                bool const ok = Kept(st, kFail, "held") == 1 && Kept(st, kLand, "held") == 0 && hitsInBand &&
                                Kept(st, kFail, "asked") >= 1 && Kept(st, kFail, "answered") >= 1 && Kept(st, kFail, "lands") == 0 &&
                                Kept(st, kLand, "asked") >= 1 && Kept(st, kLand, "answered") >= 1 && Kept(st, kLand, "lands") == 1;
                std::string const detail =
                    "a fear breaks on a hit by the hit's counted damage over 8% of his maximum health (" + U(kHealth) + "): the Shock's hits of " +
                    std::to_string(Kept(st, kFail, "hit")) + " and " + std::to_string(Kept(st, kLand, "hit")) + " are " + (hitsInBand ? "between" : "not between") +
                    " 1975 and " + U(kSureDamage) + "; the failed answer kept the fear (asked " + std::to_string(Kept(st, kFail, "asked")) +
                    "), the landed one broke it (asked " + std::to_string(Kept(st, kLand, "asked")) + "); wanted fail=1,land=0";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Whether a hit is over the 1975 the master's rule breaks at and under the 8% that breaks it for certain.
            static bool HitInBand(int64 hit)
            {
                return hit >= 1975 && hit < int64(kSureDamage);
            }

            /// The Camel's Shadow Shock at him with its base points set to kShockBase, as EnemyCastsAt makes a cast of
            /// the Camel's (hostile for the cast alone, its spell hit raised by 100, the Camel's own armed outcomes
            /// dropped first) with the magic hit, resist and partial rolls forced to a plain hit.
            static void ShockAt(Creature& camel, Player& victim)
            {
                float const owned = camel.Combat().m_modSpellHitChance;
                uint32 const native = camel.getFaction();
                int32 const base = kShockBase;
                camel.Combat().m_modSpellHitChance = owned + 100.0f;
                camel.setFaction(kHostileCasterFaction);
                ForcedOutcomes::DropArmedOf(camel.GetObjectGuid());
                Force(camel, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                camel.CastCustomSpell(&victim, kShadowShock, &base, NULL, NULL, true, NULL, NULL, camel.GetObjectGuid());
                ForcedOutcomes::DropArmedOf(camel.GetObjectGuid());
                camel.setFaction(native);
                camel.Combat().m_modSpellHitChance = owned;
            }

            static constexpr int32 kShockBase = 3000;

            /// The steps, in order.
            enum : uint32
            {
                kStage, kFail, kLand,
                kSteps
            };
        };
    }

    void RegisterBreakOnDamageScenarios(Runner& r)
    {
        r.Register(new CcBreakRoot());
        r.Register(new CcBreakFear());
    }
}
