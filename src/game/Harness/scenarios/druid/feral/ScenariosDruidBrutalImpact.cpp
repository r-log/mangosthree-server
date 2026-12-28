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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidBrutalImpact.cpp
 * @brief Brutal Impact (2485): a Skull Bash that hits raises the mana cost of the target's spells for 10 s.
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& BrutalImpactPrints()
        {
            static std::vector<SpellPrint> const prints = DruidPrints(
            {
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16940: 72 fields, fnv d0c89863
{ 16940, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 500 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 139264 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -5000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -25000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags2", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 16941: 72 fields, fnv 17341e75
{ 16941, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 139264 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -10000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -50000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags2", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 80965: 26 fields, fnv 486cb2c3
{ 80965, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93983: 26 fields, fnv b0a02fd5
{ 93983, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93985: 26 fields, fnv 4daf6710
{ 93985, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82364: 26 fields, fnv 395473a4
{ 82364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectSpellClassMask.Flags", 2121728 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82365: 26 fields, fnv 6bd41524
{ 82365, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectSpellClassMask.Flags", 2121728 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 17002: 49 fields, fnv 3b176d67
{ 17002, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76691: 72 fields, fnv 86c7b8fe
{ 76691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 124 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S2485 `druid-brutal-impact`: a level 85 night elf druid of the Feral tree in Cat Form with Brutal Impact and
         * the Camel twelve yards ahead of him. He bashes it (80965) as the client casts it:
         *  1. with the first rank (16940), the bash forced to hit and a miss armed for the roll of the increase it
         *     casts, which is to make none;
         *  2. with the second rank (16941), the same;
         *  3. with the second rank, the bash forced to be dodged, which an interrupt off the global cooldown cannot
         *     be since patch 4.1: a miss is armed for the increase as before.
         * `rank1` and `rank2` are the percent of the mana cost increase the Camel holds (82364 or 82365), `secs` its
         * duration after step 2 and `dodged` the percent after step 3.
         *
         * OK at `rank1=5,rank2=10,secs=10,dodged=10`: the client's 82364 and 82365 ("Increases the mana cost of all
         * spells by 5% / 10% for 10 sec"). A tree without the talent's spell reads
         * `rank1=0,rank2=0,secs=0,dodged=0`.
         */
        class DruidBrutalImpact : public DruidProofScenario
        {
        public:
            DruidBrutalImpact() : DruidProofScenario("druid-brutal-impact", 2485, "druidBrutalImpact") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCatBash }; }
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kFeral, { kRankOne });
            }
            float TargetDistance() const override { return kStartYards; }
            bool TakesDamage() const override { return true; }
            std::vector<SpellPrint> Prints() const override { return BrutalImpactPrints(); }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                // a Skull Bash carries him to the Camel
                PlanExploration(st, *camel);
                PlanExploration(st, *p);
                if (atRead)
                {
                    return;
                }
                if (k == 0)
                {
                    m_staged = p->Auras().HasAura(kRankOne) && m_staged;
                }
                else if (k == 1)
                {
                    p->removeSpell(kRankOne, false, false);
                    p->learnSpell(kRankTwo, false);
                    m_staged = p->Auras().HasAura(kRankTwo) && !p->Auras().HasAura(kRankOne) && m_staged;
                }
                Bash(st.seen[k].reads, *p, *camel,
                     k == 2 ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < 3; ++k)
                {
                    if (Kept(st, k, "rolled") != 1)
                    {
                        return "INVALID(his bash was not cast or did not take the forced roll)";
                    }
                }
                if (!m_staged)
                {
                    return "INVALID(a rank of Brutal Impact did not hold)";
                }
                std::string const value = "rank1=" + std::to_string(Kept(st, 0, "percent")) +
                                          ",rank2=" + std::to_string(Kept(st, 1, "percent")) +
                                          ",secs=" + std::to_string(Kept(st, 1, "secs")) +
                                          ",dodged=" + std::to_string(Kept(st, 2, "percent"));
                bool const ok = value == "rank1=5,rank2=10,secs=10,dodged=10";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Brutal Impact's Skull Bash raises the mana cost of the target's spells for 10 s)";
            }

        private:
            static constexpr uint32 kCatBash = 80965;
            static constexpr uint32 kRankOne = 16940;
            static constexpr uint32 kRankTwo = 16941;
            static constexpr uint32 kCostOne = 82364;
            static constexpr uint32 kCostTwo = 82365;
            static constexpr float kStartYards = 12.0f;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kReadMs = 800;

            /// The Camel moved by call twelve yards ahead of him on +x, then his bash at it as the client casts it,
            /// its special hit forced to `hit` and a miss armed for a roll of the spell it casts, which makes
            /// none. Kept: `rolled` the bash took its roll, `percent` and `secs` of the increase the Camel holds
            /// afterwards (0 without one), which is then taken off.
            void Bash(std::map<std::string, int64>& reads, Player& p, Creature& camel, Combat::ForcedOutcome hit)
            {
                float const x = p.Where().X() + kStartYards;
                float const y = p.Where().Y();
                camel.NearTeleportTo(x, y, Ground(x, y, P0.z), camel.Where().Facing());
                p.SetInFront(&camel);
                EnterForm(p, kCat);
                HoldInCombat(p, camel);
                SetEnergy(p, p.GetMaxPower(POWER_ENERGY));
                ReadyAgain(p, kCatBash);
                ArmStrike(p, hit);
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Miss);
                size_t const logged = ForcedOutcomes::LogSize();
                CastAsClient(&p, kCatBash, &camel, 1);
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
                reads["percent"] = 0;
                reads["secs"] = 0;
                for (uint32 spell : { kCostOne, kCostTwo })
                {
                    if (SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(spell))
                    {
                        reads["percent"] = AmountOf(camel, spell, EFFECT_INDEX_0);
                        reads["secs"] = holder->GetAuraMaxDuration() / 1000;
                    }
                    camel.Auras().RemoveAurasDueToSpell(spell);
                }
                m_rec.Note("his bash: the Camel's mana cost increase " + std::to_string(reads["percent"]) + "% for " +
                           std::to_string(reads["secs"]) + " s, the roll " + Word(reads["rolled"] == 1));
            }

            bool m_staged = true;
        };
    }

    void RegisterDruidBrutalImpactScenarios(Runner& r)
    {
        r.Register(new DruidBrutalImpact());
    }
}
