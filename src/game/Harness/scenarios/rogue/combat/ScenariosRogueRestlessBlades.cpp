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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueRestlessBlades.cpp
 * @brief Restless Blades (79095, 79096): the cooldowns a finisher shortens.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3002 `rogue-restless-blades`: a Combat rogue with Restless Blades rank 2; Adrenaline Rush, Killing Spree,
         * Redirect and Sprint are put on cooldown by call before each case, and each case reads the seconds taken off.
         *
         * `evis`: Eviscerate of 5 points, the four cuts and the cooldown packets. `rupture`: Rupture of 3 points.
         * `tick`: its first tick. `kidney`: Kidney Shot of 5. `dodged`: a dodged Eviscerate. `kill`: one that kills.
         * `rank1`: rank 1, Eviscerate of 5. One number stands for four equal cuts.
         *
         * OK at `evis=10/10/10/10:4,rupture=6,tick=0,kidney=0,dodged=0,kill=10,rank1=5`; BUG at
         * `evis=0/0/0/0:0,rupture=0,tick=0,kidney=0,dodged=0,kill=0,rank1=0`.
         */
        class RogueRestlessBlades : public RogueProofScenario
        {
        public:
            RogueRestlessBlades()
                : RogueProofScenario("rogue-restless-blades", 3002, "rogueRestlessBlades") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kCombat, { kRank2 });
            }

            std::vector<uint32> KitSpells() const override { return { kEviscerate, kRupture, kKidneyShot }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps =
                {
                    Wait(kActMs),                       // evis
                    Wait(kBleedReadMs),                 // rupture
                    WaitRead(kTickEveryMs, kTickReadMs),  // tick
                    Wait(kActMs),                       // kidney
                    Wait(kActMs),                       // dodged
                    Wait(kActMs),                       // rank 1
                    Wait(kActMs)                        // kill
                };
                steps[kKill].killing = true;
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kCombat, {
// 13741: 49 fields, fnv c1240e95
{ 13741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79096: 26 fields, fnv a969cd67
{ 79096, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79095: 26 fields, fnv a9b16314
{ 79095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 408: 49 fields, fnv e61c2a97
{ 408, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 13750: 49 fields, fnv 8d9a42be
{ 13750, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 110 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 319 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51690: 72 fields, fnv 0fcff76c
{ 51690, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 18 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 263 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 73981: 26 fields, fnv 31bf630a
{ 73981, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2983: 26 fields, fnv 017eb7d4
{ 2983, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    Read(k, *p, *camel);
                    return;
                }
                if (k == kTick)
                {
                    Cool(*p);       // the Rupture's ticks keep their armed rolls
                    return;
                }
                DropForced();
                if (k == 0)
                {
                    NoArmor(*camel);
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                    m_staged = p->Auras().HasAura(kRank2);
                }
                if (k == kRank1Step)
                {
                    p->Auras().RemoveAurasDueToSpell(kRank2);
                    p->CastSpell(p, kRank1, true);
                    m_staged = m_staged && p->Auras().HasAura(kRank1);
                }
                if (k == kKill)
                {
                    p->Auras().RemoveAurasDueToSpell(kRank1);
                    p->CastSpell(p, kRank2, true);
                    m_staged = m_staged && p->Auras().HasAura(kRank2);
                    camel->SetHealth(1);
                }
                uint32 const spell = k == kBleed ? kRupture : k == kKidney ? kKidneyShot : kEviscerate;
                ReadyAgain(*p, spell);
                SetCombo(*p, *camel, k == kBleed ? 3 : 5);
                Cool(*p);
                ArmStrike(*p, k == kDodged ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                SpellCastResult const result = Strike(*p, *camel, spell);
                DropForced();
                p->Combat().AttackStop();
                if (result != SPELL_CAST_OK)
                {
                    m_refused = true;
                    m_rec.Note("cast of " + U(spell) + " refused: " + RefusalName(int32(result)));
                }
                if (k == kBleed)
                {
                    for (uint32 n = 0; n < 6; ++n)
                    {
                        Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || m_refused || !m_ticked || !m_landed)
                {
                    return "INVALID(a talent, a cast, a tick, a dodge or the kill did not hold)";
                }
                std::string const value = "evis=" + m_cuts[0] + ":" + std::to_string(m_packets) +
                                          ",rupture=" + m_cuts[kBleed] + ",tick=" + m_cuts[kTick] +
                                          ",kidney=" + m_cuts[kKidney] + ",dodged=" + m_cuts[kDodged] +
                                          ",kill=" + m_cuts[kKill] + ",rank1=" + m_cuts[kRank1Step];
                bool const ok = value == "evis=10/10/10/10:4,rupture=6,tick=0,kidney=0,dodged=0,kill=10,rank1=5";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a damaging finisher that lands takes 1 or 2 s a point off Adrenaline Rush, Killing Spree, "
                       "Redirect and Sprint)";
            }

        private:
            static constexpr uint32 kEviscerate = 2098;
            static constexpr uint32 kRupture = 1943;
            static constexpr uint32 kKidneyShot = 408;
            static constexpr uint32 kRank1 = 79095;
            static constexpr uint32 kRank2 = 79096;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kBleed = 1;
            static constexpr uint32 kTick = 2;
            static constexpr uint32 kKidney = 3;
            static constexpr uint32 kDodged = 4;
            static constexpr uint32 kRank1Step = 5;
            static constexpr uint32 kKill = 6;
            static constexpr uint32 kSteps = 7;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kBleedReadMs = 500;
            static constexpr uint32 kTickEveryMs = 3000;
            static constexpr uint32 kTickReadMs = 2500;
            static constexpr size_t kCooled = 4;

            /// Adrenaline Rush, Killing Spree, Redirect and Sprint, and the seconds of their cooldowns.
            static uint32 CooledSpell(size_t n)
            {
                uint32 const spells[kCooled] = { 13750, 51690, 73981, 2983 };
                return spells[n];
            }

            static time_t CooledSeconds(size_t n)
            {
                time_t const seconds[kCooled] = { 180, 120, 60, 60 };
                return seconds[n];
            }

            void Cool(Player& p)
            {
                m_base = WorldClock::NowUnixMs();
                for (size_t n = 0; n < kCooled; ++n)
                {
                    p.Casting().GetSpellCooldownMgr().AddSpellCooldown(CooledSpell(n), 0, m_base + int64(CooledSeconds(n)) * 1000);
                }
            }

            /// The seconds taken off since Cool, whatever time has passed; one number for four equal ones unless `all`.
            std::string Taken(Player& p, bool all) const
            {
                std::vector<int64> taken;
                for (size_t n = 0; n < kCooled; ++n)
                {
                    int64 const left = p.Casting().GetSpellCooldownMgr().GetSpellCooldownDelayMs(CooledSpell(n), m_base) / 1000;
                    taken.push_back(int64(CooledSeconds(n)) - int64(left));
                }
                bool const same = taken[0] == taken[1] && taken[0] == taken[2] && taken[0] == taken[3];
                return same && !all ? std::to_string(taken[0]) : Slashed(taken);
            }

            void Read(uint32 k, Player& p, Creature const& camel)
            {
                m_cuts[k] = Taken(p, k == 0);
                if (k == 0)
                {
                    m_packets = PacketsSince(m_rec, m_from, SMSG_MODIFY_COOLDOWN);
                }
                else if (k == kTick)
                {
                    m_ticked = !TicksSince(m_rec, m_from, p, kRupture).empty();
                    DropForced();
                }
                else if (k == kDodged)
                {
                    m_landed = m_landed && p.GetComboPoints() == 5;
                }
                else if (k == kKill)
                {
                    m_landed = m_landed && !camel.IsAlive();
                }
            }

            int64 m_base = 0;
            size_t m_from = 0;
            uint32 m_packets = 0;
            bool m_staged = false;
            bool m_refused = false;
            bool m_ticked = false;
            bool m_landed = true;
            std::string m_cuts[kSteps];
        };
    }

    void RegisterRogueRestlessBladesScenarios(Runner& r)
    {
        r.Register(new RogueRestlessBlades());
    }
}
