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
 * @file ScenariosDruidNaturesWard.cpp
 * @brief Nature's Ward (2559): the free Rejuvenation at half health.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2559 `druid-natures-ward`: a level 85 night elf druid with Nature's Ward (33882) takes a creature's blow
         * that leaves him at 60 percent of his health, one that leaves him at 45, another while the Rejuvenation runs,
         * and, that Rejuvenation off him, the ticks of the creature's Corruption (172) from 40 percent.
         *
         * `60=<casts>,45=<casts>,again=<casts>,tick=<casts>`: his casts of Rejuvenation (774) on himself in each step.
         * OK at `60=0,45=1,again=0,tick=1`; BUG on a tree with no rule for the talent: `60=0,45=0,again=0,tick=0`.
         */
        class DruidNaturesWard : public DruidProofScenario
        {
        public:
            DruidNaturesWard() : DruidProofScenario("druid-natures-ward", 2559, "druidNaturesWard") {}

        protected:
            bool Heals() const override { return true; }
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kTalent });
            }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs),
                         WaitRead(kTickStepMs, kTickReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 33882: 26 fields, fnv 5a5777ef
{ 33882, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33881: 49 fields, fnv f0f98e55
{ 33881, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45281: 26 fields, fnv 06db94c4
{ 45281, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["casts"] = CastsSince(m_rec, m_from, *p, kRejuvenation);
                    reads["ticks"] = int64(TicksSince(m_rec, m_from, *camel, kCorruption).size());
                    reads["health"] = int64(uint64(p->GetHealth()) * 100 / p->GetMaxHealth());
                    m_rec.Note("casts of Rejuvenation " + std::to_string(reads["casts"]) + ", Corruption ticks " +
                               std::to_string(reads["ticks"]) + ", health now " + std::to_string(reads["health"]) +
                               " percent");
                    return;
                }
                if (k == 0)
                {
                    reads["talent"] = Holds(p, kTalent);
                }
                if (k == 3)
                {
                    p->Auras().RemoveAurasDueToSpell(kRejuvenation);
                }
                reads["runs"] = Holds(p, kRejuvenation);
                m_from = m_rec.Packets().size();
                if (k == 3)
                {
                    SetPercent(*p, 40);
                    EnemyCastsAt(*camel, *p, kCorruption);
                    reads["dot"] = Holds(p, kCorruption);
                    return;
                }
                SetPercent(*p, k == 2 ? 60 : 100);
                Strike(*camel, *p, k == 0 ? 40 : k == 1 ? 55 : 15);
                reads["left"] = int64((uint64(p->GetHealth()) * 100 + p->GetMaxHealth() / 2) / p->GetMaxHealth());
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "talent") != 1 || Kept(st, 0, "left") != 60 ||
                    Kept(st, 1, "left") != 45 || Kept(st, 2, "left") != 45 || Kept(st, 3, "dot") != 1 ||
                    Kept(st, 3, "ticks") < 1)
                {
                    return "INVALID(the talent, a blow or the Corruption did not hold)";
                }
                std::string const value = "60=" + std::to_string(Kept(st, 0, "casts")) +
                                          ",45=" + std::to_string(Kept(st, 1, "casts")) +
                                          ",again=" + std::to_string(Kept(st, 2, "casts")) +
                                          ",tick=" + std::to_string(Kept(st, 3, "casts"));
                return value + (value == "60=0,45=1,again=0,tick=1" ? "(OK: " : "(BUG: ") +
                       "a hit or tick that leaves him at or below half health starts a Rejuvenation on him, not while "
                       "his own runs)";
            }

        private:
            static constexpr uint32 kTalent = 33882;
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kReadMs = 1000;
            static constexpr uint32 kTickStepMs = 5000;
            static constexpr uint32 kTickReadMs = 4500;
            static constexpr size_t kSteps = 4;

            size_t m_from = 0;

            static void SetPercent(Player& p, uint32 percent)
            {
                p.SetHealth(uint32(uint64(p.GetMaxHealth()) * percent / 100u));
            }

            /// The creature's plain blow of `percent` of his maximum health, by the calls a hit makes.
            static void Strike(Creature& camel, Player& p, uint32 percent)
            {
                uint32 left = uint32(uint64(p.GetMaxHealth()) * percent / 100u);
                uint32 absorb = 0;
                camel.Combat().DealDamageMods(&p, left, &absorb);
                camel.Combat().DealDamage(&p, left, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
            }
        };
    }

    void RegisterDruidNaturesWardScenarios(Runner& r)
    {
        r.Register(new DruidNaturesWard());
    }
}
