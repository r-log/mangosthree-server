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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosShamanNaturesBlessing.cpp
 * @brief Nature's Blessing (1721): his direct heals on a target holding his Earth Shield heal 18 percent more at rank 3.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of the heals the scenario casts (Healing Wave 331, Healing Surge 8004, Chain Heal 1064, Riptide
        /// 61295, Unleash Elements 73680 with Unleash Life 73685, Greater Healing Wave 77472), Earth Shield (974) with its
        /// heal (379), Nature's Blessing rank 3 (30869) and Earthliving Weapon (51730) with its equip spell (52007) and its
        /// heal over time (51945), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& NaturesBlessingPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1064: 26 fields, fnv 49ad2047
                { 1064, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 319 }, { "eff0.EffectBonusCoefficient", 1051931443 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 4 }, { "eff0.EffectDieSides", 49 }, { "eff0.EffectRealPointsPerLevel", 1075838976 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 61295: 72 fields, fnv 2851010d
                { 61295, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 638 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 53 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectBonusCoefficient", 1038509670 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 73680: 26 fields, fnv ece5df3e
                { 73680, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73685: 72 fields, fnv bd8e64e0
                { 73685, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1045287666 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 448 }, { "eff1.EffectSpellClassMask.Flags2", 65552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags2", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 77472: 26 fields, fnv 15b43baa
                { 77472, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1064799568 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 974: 49 fields, fnv cc4e5d79
                { 974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 149 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 15 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 379: 26 fields, fnv 9f4b84ba
                { 379, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30869: 26 fields, fnv aa686425
                { 30869, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 448 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51730: 49 fields, fnv d4d1ca2e
                { 51730, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3345 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 52007: 49 fields, fnv c895976c
                { 52007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 780 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1088841318 }, { "eff0.EffectTriggerSpell", 51945 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51945: 26 fields, fnv bfb00ac5
                { 51945, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 29 }, { "eff0.EffectBonusCoefficient", 1030590824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1721 `shaman-natures-blessing`: the Restoration stage, Nature's Blessing rank 3 (30869) put on him by call and
         * two friends A (15 yards from him) and B (10 yards from A), both in his group, at half health, Earth Shield cast
         * at A. Eight steps of 4 s, each acting at its start and read at its end; before each cast the two friends' health
         * is set to half again, so that Deep Healing is the same on both, and each heal is cast at A and then at B, triggered,
         * with its cooldown taken off by call (the stepped clock never runs out one):
         *  1. Earth Shield at A, Nature's Blessing on him; 2. Healing Wave; 3. Healing Surge; 4. Greater Healing Wave;
         *  5. Chain Heal, cast at B and then at A (a jump, when one lands, goes to the other); 6. Riptide, its
         *     holders' periodic amounts read at the step's end; 7. Earthliving Weapon on his main hand; 8. Unleash Elements
         *     (Unleash Life heals the friend it is cast at), the buff it leaves taken off him after each cast.
         * Each heal's unshielded range is taken from the engine before its casts: UnitCombat::SpellHealingBonusDone for B (who holds
         * no shield) of the lowest and the highest base 400 samples of the spell's effect 0 give, so that no die roll or
         * variance moves a judge.
         *
         * `naturesBlessing`: `blessed=<n>/6`. A heal counts when its heal on A lies within 18 percent above that range
         * (the client's 18 for rank 3, a point of rounding each side) and above the range's highest, and its heal on B lies
         * within the range itself; Chain Heal is judged on its two primary hits (the jumps are printed, not judged); Riptide also needs its periodic amount on A to be its amount on B raised by 18 percent within a point. OK
         * at `blessed=6/6`; the master raises no heal, BUG at `blessed=0/6`.
         */
        class ShamanNaturesBlessing : public RestorationProofScenario
        {
        public:
            ShamanNaturesBlessing() : RestorationProofScenario("shaman-natures-blessing", 1721, "naturesBlessing") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kHealingWave, kHealingSurge, kChainHealSpell, kRiptide, kUnleashElementsSpell, kGreaterHealingWave };
            }

            /// A, 15 yards from him in his group, and B, 10 yards beyond A, in the group too.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                bool const first = StageFriend(p, kAheadYards);
                Player* a = Friend();
                Player* b = first && a ? StageSecondFriend(kAheadYards + kApartYards) : NULL;
                m_second = b ? b->GetObjectGuid() : ObjectGuid();
                m_staged = first && b;
                m_rec.Note(std::string("A and B ") + (m_staged ? "spawned" : "not both spawned") + "; both in his group, B 10 yards beyond A");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), NaturesBlessingPrints().begin(), NaturesBlessingPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* a = Friend();
                Player* b = m_second ? sPlayerRegistry.Find(m_second) : NULL;
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kShieldStep)
                    {
                        reads["shield"] = Holds(a, kEarthShield) * 10 + Holds(b, kEarthShield);
                        reads["rank"] = Holds(p, kNaturesBlessingRankThree);
                    }
                    else if (k == kRiptideStep)
                    {
                        reads["ripA"] = AmountOf(a, kRiptide, EFFECT_INDEX_1);
                        reads["ripB"] = AmountOf(b, kRiptide, EFFECT_INDEX_1);
                    }
                    else if (k == kImbueStep)
                    {
                        Item* main = p ? p->GetWeaponForAttack(BASE_ATTACK, true, true) : NULL;
                        reads["enchant"] = TemporaryEnchantOf(main);
                    }
                    if (k == kSteps - 1)
                    {
                        if (b)
                        {
                            b->SetGroup(NULL);
                        }
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                bool const here = m_staged && a && b && a->GetGroup() == m_group.get() && b->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("A and B were not staged as wanted");
                    return;
                }
                if (k == kShieldStep)
                {
                    PutAura(p, kNaturesBlessingRankThree, p);
                    m_rec.Note(std::string("Nature's Blessing rank 3 put on him by call: ") + (p->Auras().HasAura(kNaturesBlessingRankThree) ? "held" : "not held"));
                    HalveHealth(a);
                    HalveHealth(b);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    p->Casting().RemoveSpellCooldown(kEarthShield, true);
                    p->CastSpell(a, kEarthShield, true);
                    m_rec.Note("Earth Shield cast at A, triggered");
                }
                else if (k == kHealingWaveStep)
                {
                    CastPair(*p, a, b, kHealingWave, kHealingWave, false, reads, "hw");
                }
                else if (k == kHealingSurgeStep)
                {
                    CastPair(*p, a, b, kHealingSurge, kHealingSurge, false, reads, "hs");
                }
                else if (k == kGreaterStep)
                {
                    CastPair(*p, a, b, kGreaterHealingWave, kGreaterHealingWave, false, reads, "ghw");
                }
                else if (k == kChainStep)
                {
                    CastPair(*p, a, b, kChainHealSpell, kChainHealSpell, true, reads, "ch");
                }
                else if (k == kRiptideStep)
                {
                    CastPair(*p, a, b, kRiptide, kRiptide, false, reads, "rip");
                }
                else if (k == kImbueStep)
                {
                    Item* main = MainHandWeapon(*p);
                    reads["imbue"] = Imbue(*p, main, kEarthlivingWeaponSpell) ? 1 : 0;
                    m_rec.Note("Earthliving Weapon cast at his main hand, triggered");
                }
                else if (k == kLifeStep)
                {
                    CastPair(*p, a, b, kUnleashElementsSpell, kUnleashLifeSpell, false, reads, "life");
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kShieldStep, "staged") != 1 || Kept(st, kShieldStep, "shield") != 10 ||
                    Kept(st, kShieldStep, "rank") != 1 || Kept(st, kImbueStep, "imbue") != 1 || Kept(st, kImbueStep, "enchant") != kEarthlivingEnchantment)
                {
                    return "BUG(staging: the steps did not all run, or A, B, Earth Shield, the rank or the imbue were not staged as wanted)";
                }
                ObjectGuid const a = m_friend;
                ObjectGuid const b = m_second;
                uint32 blessed = 0;
                std::string detail;
                struct Direct
                {
                    char const* name;
                    uint32 step;
                    uint32 spell;
                };
                Direct const directs[] =
                {
                    { "hw", kHealingWaveStep, kHealingWave },
                    { "hs", kHealingSurgeStep, kHealingSurge },
                    { "ghw", kGreaterStep, kGreaterHealingWave },
                    { "life", kLifeStep, kUnleashLifeSpell },
                };
                for (size_t i = 0; i < sizeof(directs) / sizeof(directs[0]); ++i)
                {
                    std::vector<HealLog> const onA = HealLogsOf(directs[i].step, directs[i].spell, a);
                    std::vector<HealLog> const onB = HealLogsOf(directs[i].step, directs[i].spell, b);
                    bool const ok = !onA.empty() && !onB.empty() && Raised(st, directs[i].step, directs[i].name, onA[0].heal, onB[0].heal);
                    blessed += ok ? 1 : 0;
                    detail += std::string(directs[i].name) + "=" + (ok ? "raised" : "not raised") + " (A " + (onA.empty() ? std::string("none") : U(onA[0].heal)) +
                              ", B " + (onB.empty() ? std::string("none") : U(onB[0].heal)) + "); ";
                }
                // Chain Heal: the cast at B comes first and the cast at A second, so A's last log is the hit of the cast at A
                // and B's first log the hit of the cast at B, whether a jump landed or not (a jump of the cast at B lands on A
                // before A's hit, a jump of the cast at A on B after B's hit; the box saw none land at 10 yards).
                std::vector<HealLog> const chainA = HealLogsOf(kChainStep, kChainHealSpell, a);
                std::vector<HealLog> const chainB = HealLogsOf(kChainStep, kChainHealSpell, b);
                bool chainOk = false;
                if (!chainA.empty() && !chainB.empty())
                {
                    // Judged on the two primary hits alone. The jumps are printed, not judged: SH29 changes their reach and
                    // scaling and judges them.
                    chainOk = Raised(st, kChainStep, "ch", chainA.back().heal, chainB.front().heal);
                    detail += std::string("ch=") + (chainOk ? "raised" : "not raised") + " (primary A " + U(chainA.back().heal) + ", B " +
                              U(chainB.front().heal) + "; jump A " + (chainA.size() >= 2 ? U(chainA.front().heal) : std::string("none")) +
                              ", B " + (chainB.size() >= 2 ? U(chainB.back().heal) : std::string("none")) + "); ";
                }
                else
                {
                    detail += "ch=not raised (the logs were " + U(uint32(chainA.size())) + " on A and " + U(uint32(chainB.size())) + " on B); ";
                }
                blessed += chainOk ? 1 : 0;
                // Riptide: its direct heal and its periodic amount.
                std::vector<HealLog> const ripA = HealLogsOf(kRiptideStep, kRiptide, a);
                std::vector<HealLog> const ripB = HealLogsOf(kRiptideStep, kRiptide, b);
                int64 const tickA = Kept(st, kRiptideStep, "ripA");
                int64 const tickB = Kept(st, kRiptideStep, "ripB");
                bool const direct = !ripA.empty() && !ripB.empty() && Raised(st, kRiptideStep, "rip", ripA[0].heal, ripB[0].heal);
                bool const tick = tickB > 0 && tickA > tickB && tickA >= tickB * 118 / 100 - 2 && tickA <= tickB * 118 / 100 + 2;
                // plus or minus 2, not 1: each amount is truncated on its own. B's 1005 is a true 1005.0 to 1005.99 and A's
                // is the truncation of 1.18 times the same unrounded value, up to 1186.99: tickB * 118 / 100 = 1185, so a correct
                // A of 1187 is 2 above it (1 would refuse it)
                blessed += direct && tick ? 1 : 0;
                detail += std::string("rip=") + (direct && tick ? "raised" : "not raised") + " (direct " + (direct ? "yes" : "no") + ", periodic A " +
                          std::to_string(tickA) + ", B " + std::to_string(tickB) + ")";
                bool const ok = blessed == kHeals;
                std::string const line = "blessed=" + U(blessed) + "/" + U(kHeals);
                return line + (ok ? "(OK: " : "(BUG: ") + std::string("a direct heal on the unit holding his Earth Shield is 18 percent above the range an unshielded unit's heal "
                    "lies in, with Nature's Blessing rank 3: ") + detail + ")";
            }

        private:
            static constexpr uint32 kStepMs = 4000;
            static constexpr uint32 kSteps = 8;
            static constexpr uint32 kHeals = 6;
            static constexpr uint32 kShieldStep = 0;
            static constexpr uint32 kHealingWaveStep = 1;
            static constexpr uint32 kHealingSurgeStep = 2;
            static constexpr uint32 kGreaterStep = 3;
            static constexpr uint32 kChainStep = 4;
            static constexpr uint32 kRiptideStep = 5;
            static constexpr uint32 kImbueStep = 6;
            static constexpr uint32 kLifeStep = 7;
            static constexpr float kAheadYards = 15.0f;        ///< A's distance ahead of him, in his +y direction
            static constexpr float kApartYards = 10.0f;        ///< B's distance beyond A
            static constexpr uint32 kSamples = 400;            ///< base samples taken for a heal's unshielded range
            static constexpr int64 kEarthlivingEnchantment = 3345;

            bool m_staged = false;
            ObjectGuid m_second;

            /// The healths of both friends set to half; B's unshielded range of `rangeSpell`'s heal taken from the engine;
            /// `castSpell` cast at A and then at B (at B and then at A when `chain`), each with the cooldown taken off by
            /// call and the healths halved again, and the buff of Unleash Life taken off him after each of its casts.
            void CastPair(Player& p, Player* a, Player* b, uint32 castSpell, uint32 rangeSpell, bool chain,
                          std::map<std::string, int64>& reads, char const* name)
            {
                HalveHealth(a);
                HalveHealth(b);
                Band(p, *b, rangeSpell, reads, name);
                Player* first = chain ? b : a;
                Player* second = chain ? a : b;
                for (uint32 cast = 0; cast < 2; ++cast)
                {
                    HalveHealth(a);
                    HalveHealth(b);
                    p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
                    p.Casting().RemoveSpellCooldown(castSpell, true);
                    p.CastSpell(cast == 0 ? first : second, castSpell, true);
                    if (castSpell == kUnleashElementsSpell)
                    {
                        p.Auras().RemoveAurasDueToSpell(kUnleashLifeSpell);
                        p.Casting().RemoveSpellCooldown(kUnleashLifeSpell, true);
                    }
                }
                m_rec.Note(std::string(name) + " cast at " + (chain ? "B and then at A" : "A and then at B") + ", triggered");
            }

            /// The lowest and the highest heal an unshielded `target` takes from `spell`'s effect 0 as the engine reckons it
            /// before a crit: `kSamples` samples of the effect's scaled value as a cast takes it (its own base points
            /// passed), each through UnitCombat::SpellHealingBonusDone for `target`. Kept in `reads` as lo.<name> and hi.<name>.
            void Band(Player& p, Player& target, uint32 spell, std::map<std::string, int64>& reads, char const* name)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellEffectEntry const* effect = info ? info->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                int64 lo = INT64_MAX;
                int64 hi = 0;
                for (uint32 i = 0; effect && i < kSamples; ++i)
                {
                    int32 points = effect->EffectBasePoints;
                    int32 const base = p.Combat().CalculateSpellDamage(&target, info, EFFECT_INDEX_0, &points);
                    int64 const healed = int64(p.Combat().SpellHealingBonusDone(&target, info, base, HEAL));
                    lo = std::min(lo, healed);
                    hi = std::max(hi, healed);
                }
                reads[std::string("lo.") + name] = effect ? lo : 0;
                reads[std::string("hi.") + name] = effect ? hi : 0;
                m_rec.Note(std::string(name) + ": B's unshielded range taken from " + U(kSamples) + " samples");
            }

            /// Whether the heal on A (`onA`) is Nature's Blessing's: within 18 percent above the range (a point of rounding
            /// each side) and above its highest, with the heal on B (`onB`) in the range itself.
            static bool Raised(St const& st, uint32 step, char const* name, uint32 onA, uint32 onB)
            {
                int64 const lo = Kept(st, step, (std::string("lo.") + name).c_str());
                int64 const hi = Kept(st, step, (std::string("hi.") + name).c_str());
                if (lo <= 0 || hi < lo)
                {
                    return false;
                }
                bool const aOk = int64(onA) >= lo * 118 / 100 - 2 && int64(onA) <= hi * 118 / 100 + 2 && int64(onA) > hi;
                bool const bOk = int64(onB) >= lo - 2 && int64(onB) <= hi + 2;
                return aOk && bOk;
            }
        };
    }

    void RegisterShamanNaturesBlessingScenarios(Runner& r)
    {
        r.Register(new ShamanNaturesBlessing());
    }
}
