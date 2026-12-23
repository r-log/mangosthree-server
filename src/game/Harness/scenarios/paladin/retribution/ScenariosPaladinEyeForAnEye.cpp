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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Opcodes.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinEyeForAnEye.cpp
 * @brief The scenario of Eye for an Eye (2072): the hit it gives back for a magic hit taken, at each rank, and the
 * damage over time that gives none.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2072 casts, learns or puts on him beyond the base prints: the two ranks
        /// of Eye for an Eye (9799, 25988) and the hit they cast (25997), the Camel's two spells (Fire Blast 20623,
        /// Serpent Strike 54593), and the primary spells the Retribution tree teaches (the mastery Hand of Light 76672
        /// and its hit 96172, Sheath of Light 53503, Two-Handed Weapon Specialization 20113, Judgements of the Bold
        /// 89901 and its mana 89906), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& EyeForAnEyePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 9799: 26 fields, fnv 910e1656
{ 9799, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 25988: 26 fields, fnv 449a3c4c
{ 25988, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 25997: 26 fields, fnv 3284c579
{ 25997, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20623: 26 fields, fnv 0148e676
{ 20623, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1079 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 241 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54593: 26 fields, fnv 7299980c
{ 54593, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 212 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 35 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// `part` over `whole` in hundredths as a decimal with two places (`0.30`); `-` for a whole of 0.
        std::string RatioText(int64 part, int64 whole)
        {
            if (whole <= 0)
            {
                return "-";
            }
            int64 const hundredths = (part * 100 + whole / 2) / whole;
            char text[32];
            std::snprintf(text, sizeof(text), "%lld.%02lld", static_cast<long long>(hundredths / 100),
                          static_cast<long long>(hundredths % 100));
            return text;
        }

        /**
         * S2072 `paladin-eye-for-an-eye`: a level 85 human paladin who has learned Eye for an Eye (the second rank,
         * 25988: a tier 0 talent, so the first of the tree), and the Camel three yards ahead, which casts at him with
         * its own spells (EnemyCastsAt makes each cast certain to hit; the Camel is hostile for the cast alone). Three
         * steps, each acting at its start with his health full, the Camel's too, the rank's holder put on him by call
         * after the other's is taken off, the proc's own chance forced to land (ForceProc: 20 and 40 percent) and the
         * rolls of his own hit back made certain (ArmSealRolls):
         *  - 0 (2.5 s): rank 1 (9799): the Camel's Fire Blast (20623: instant, Fire, a magic hit that deals damage);
         *  - 1 (2.5 s): rank 2 (25988): the same;
         *  - 2 (5 s): rank 2: the Camel's Serpent Strike (54593: a damage over time of 8 s and a tick each 2 s), whose
         *    ticks are no hit that deals damage: Eye for an Eye's proc mask holds no periodic damage. The step arms
         *    one forced answer more for each of the two ticks and keeps them, and his own rolls, armed through its
         *    wait, so a tick that reached the proc's roll would land and show as a hit.
         * The cap (half his maximum health) is no step: 30 percent of a hit he survives is never more than 30 percent
         * of his maximum health, so the cap binds only on a hit that kills him; it is the unit test's.
         *
         * `eyeForAnEye`: `rank1=<ratio>,rank2=<ratio>,tick=<count>` (one line), each ratio the damage of Eye for an
         * Eye's hit (25997) at the Camel over the damage of the Camel's bolt in hundredths (the expected one when the
         * hit is within two points of 30 percent of the bolt, else the ratio dealt; `none` when no hit came) and `tick`
         * the hits of 25997 the damage over time brought (`none` for no hit). OK at `rank1=0.30,rank2=0.30,tick=none`:
         * the proc comes from a magic hit that is no crit, at both ranks, and from no tick. At the W3 master (world
         * 22.16.047, whose row deletion lets the first rank's dummy proc see any magic hit) the first rank gives its 30
         * percent through the legacy dummy-proc row and the second never casts, its trigger spell being none (BUG):
         * `rank1=0.30,rank2=none,tick=none`. INVALID when a rank's holder is not on him or a bolt does not come as one
         * hit of the Camel's.
         */
        class PaladinEyeForAnEye : public PaladinSealScenario
        {
        public:
            PaladinEyeForAnEye() : PaladinSealScenario("paladin-eye-for-an-eye", 2072, "eyeForAnEye") {}

        protected:
            /// The second rank: a tier 0 talent, the first of the tree; his stage learns it and the tree's primary
            /// spells. Each act puts the rank it judges on him by call after taking both off.
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents({ kRankTwo });
            }

            /// The Camel's bolt and damage over time take health off him.
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kShortMs), Wait(kShortMs), Wait(kTickMs) };
            }

            std::vector<SpellPrint> Prints() const override { return EyeForAnEyePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const rank = k == kRankOneStep ? kRankOne : kRankTwo;
                uint32 const enemySpell = k == kTickStep ? kSerpentStrike : kFireBlast;

                p->Auras().RemoveAurasDueToSpell(kRankOne);
                p->Auras().RemoveAurasDueToSpell(kRankTwo);
                PutAura(p, rank, p);
                reads["held"] = Holds(p, rank);
                p->SetHealth(p->GetMaxHealth());
                camel->SetHealth(camel->GetMaxHealth());
                HoldInCombat(*p, *camel);
                DropForced();
                DropForcedProcs();
                ArmSealRolls(*p);
                ForceProc(*p, rank, true);
                if (k == kTickStep)
                {
                    // one answer more for each tick, kept armed with his own rolls through the step's wait (Own's
                    // EndForced drops what no roll took): a tick that reached the roll would land, not draw
                    for (uint32 tick = 0; tick < kTicks; ++tick)
                    {
                        ForceProc(*p, rank, true);
                    }
                }
                EnemyCastsAt(*camel, *p, enemySpell);
                if (k != kTickStep)
                {
                    DropForced();
                    DropForcedProcs();
                }
                m_rec.Note("step " + U(k + 1) + ": rank " + (k == kRankOneStep ? "1" : "2") + " " +
                           (reads["held"] ? "on him" : "NOT on him") + ", the Camel's " +
                           (k == kTickStep ? "Serpent Strike" : "Fire Blast") + " at him");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "held") != 1)
                    {
                        return "INVALID(the rank's holder was not on him at step " + U(k + 1) + ")";
                    }
                }

                std::string ratios[2];
                std::string detail;
                for (uint32 k : { kRankOneStep, kRankTwoStep })
                {
                    Bolts const bolt = BoltsOf(k);
                    if (bolt.count != 1)
                    {
                        return "INVALID(the Camel's Fire Blast of step " + U(k + 1) + " is not one hit of its own: " +
                               U(bolt.count) + " damage logs)";
                    }
                    std::vector<HitLog> const hits = HitLogs(k, kHit);
                    int64 const want = bolt.damage * kPercent / 100;
                    if (hits.empty())
                    {
                        ratios[k] = "none";
                        detail += "step " + U(k + 1) + ": no hit of Eye for an Eye for a bolt of " +
                                  std::to_string(bolt.damage) + "; ";
                        continue;
                    }
                    int64 const seen = int64(hits[0].damage) + int64(hits[0].absorb) + int64(hits[0].resist);
                    bool const fits = std::llabs(seen - want) <= kSlack;
                    ratios[k] = fits ? RatioText(kPercent, 100) : RatioText(seen, bolt.damage);
                    detail += "step " + U(k + 1) + ": " + std::to_string(seen) + " back for a bolt of " +
                              std::to_string(bolt.damage) + " (" + std::to_string(want) + " wanted); ";
                }
                uint32 const ticks = uint32(HitLogs(kTickStep, kHit).size());

                std::string const value = "rank1=" + ratios[kRankOneStep] + ",rank2=" + ratios[kRankTwoStep] +
                                          ",tick=" + (ticks ? U(ticks) : std::string("none"));
                bool const ok = ratios[kRankOneStep] == "0.30" && ratios[kRankTwoStep] == "0.30" && ticks == 0;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a harmful magic hit that deals damage, crit or not, gives the attacker 30 percent of the "
                       "damage taken back at both ranks and none of a damage over time's ticks; " + detail +
                       "the damage over time's ticks brought " + U(ticks) + " hits)";
            }

        private:
            /// What the Camel's Fire Blast dealt him in step k's windows: how many damage logs it made and the
            /// damage of the first.
            struct Bolts
            {
                uint32 count = 0;
                int64 damage = 0;
            };

            /// The logs of the Camel's Fire Blast in step k's windows (the logs name the spell; its caster is the
            /// Camel).
            Bolts BoltsOf(uint32 k) const
            {
                Bolts bolts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellDamageLog log;
                    if (packet.opcode != SMSG_SPELLNONMELEEDAMAGELOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != kFireBlast)
                    {
                        continue;
                    }
                    if (bolts.count == 0)
                    {
                        bolts.damage = int64(log.damage);
                    }
                    ++bolts.count;
                }
                return bolts;
            }

            static constexpr uint32 kRankOne = 9799;
            static constexpr uint32 kRankTwo = 25988;
            /// The hit Eye for an Eye casts, and the Camel's two spells: an instant Fire damage spell (a magic hit) and
            /// a damage over time of 8 s with a tick each 2 s.
            static constexpr uint32 kHit = 25997;
            static constexpr uint32 kFireBlast = 20623;
            static constexpr uint32 kSerpentStrike = 54593;
            /// The percent of the damage taken the aura's first effect holds (both ranks).
            static constexpr int64 kPercent = 30;
            /// The points the hit may be off the engine's own reckoning of 30 percent of the bolt.
            static constexpr int64 kSlack = 2;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kRankOneStep = 0;
            static constexpr uint32 kRankTwoStep = 1;
            static constexpr uint32 kTickStep = 2;
            static constexpr uint32 kShortMs = 2500;
            /// The damage over time's two ticks at 2 s and 4 s after its cast, then a margin.
            static constexpr uint32 kTicks = 2;
            static constexpr uint32 kTickMs = 5000;
        };
    }

    void RegisterPaladinEyeForAnEyeScenarios(Runner& r)
    {
        r.Register(new PaladinEyeForAnEye());
    }
}
