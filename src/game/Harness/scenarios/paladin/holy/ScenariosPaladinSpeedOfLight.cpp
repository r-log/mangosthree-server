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

#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"
#include "spells/hooks/AuraHandle.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinSpeedOfLight.cpp
 * @brief The scenario of Speed of Light (2144): the run speed Divine Protection gives for 4 seconds, at the third
 * rank, and none from Divine Shield.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2144 casts or reaches beyond the Holy prints: the three ranks of Speed of
        /// Light (85495, 85498, 85499), the run speed it casts (85497), Divine Protection (498) and Divine Shield
        /// (642), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& SpeedOfLightPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 85499: 49 fields, fnv c3b244fc
{ 85499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85498: 49 fields, fnv d5dd2349
{ 85498, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85497: 26 fields, fnv fdeb653a
{ 85497, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17582522880 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 498: 72 fields, fnv c1866d72
{ 498, { { "eff0.present", 1 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 642: 72 fields, fnv 4b59fac0
{ 642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 85495: 49 fields, fnv 4ff2b632
{ 85495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// A run speed rate as `1.60`.
        std::string RateText(int64 hundredths)
        {
            char text[32];
            std::snprintf(text, sizeof(text), "%lld.%02lld", static_cast<long long>(hundredths / 100),
                          static_cast<long long>(hundredths % 100));
            return text;
        }

        /**
         * S2144 `paladin-speed-of-light`: a level 85 human paladin with the Holy path (HolyPath), Speed of Light's
         * third
         * rank (85499: its second effect holds 60) put on him by call, taught Divine Protection (498) and Divine Shield
         * (642). Two steps, 3 s apart, each acting at its start with the run speed read first, the cast made as the
         * cast
         * handler makes it at himself with its cooldowns off, and read 1.8 s after:
         *  - 0: Divine Protection;
         *  - 1: Divine Shield, with the speed buff and Divine Protection's own off him first.
         * Each read: whether the buff (85497) stands, its amount, the milliseconds it holds in all, and his run speed
         * rate against what it was before the cast.
         *
         * `speedOfLight`: `498: <85497 <n>% <s> s|none>, 642: <85497 <n>% <s> s|none>, run speed <before> to
         * <after>` (one line). OK at `498: 85497 60% 4 s, 642: none, run speed 1.00 to 1.60`: Divine Protection casts
         * the buff at him with the rank's 60 percent for 4 seconds, which his run speed follows, and Divine Shield
         * casts none. On a tree without this change neither does: `498: none, 642: none, run speed 1.00 to 1.00`
         * (BUG). INVALID
         * when a cast was refused or the rank was not on him.
         */
        class PaladinSpeedOfLight : public PaladinHolyScenario
        {
        public:
            PaladinSpeedOfLight() : PaladinHolyScenario("paladin-speed-of-light", 2144, "speedOfLight") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyPath()); }

            std::vector<uint32> KitSpells() const override { return { kDivineProtection, kDivineShield }; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kRankThree, &p);
                m_rec.Note(std::string("Speed of Light (rank 3) on him by call: ") +
                           (Holds(&p, kRankThree) ? "held" : "NOT held"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override { return SpeedOfLightPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kBuff);
                    reads["has"] = holder ? 1 : 0;
                    reads["amount"] = AmountOf(*p);
                    reads["ms"] = int64(HolderDuration(p, kBuff));
                    reads["after"] = RateOf(*p);
                    m_rec.Note("step " + U(k + 1) + ": the buff " + (holder ? "stands" : "does not stand") + ", its amount " +
                               std::to_string(reads["amount"]) + ", " + std::to_string(reads["ms"]) + " ms, run speed " +
                               RateText(reads["after"]));
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kBuff);
                p->Auras().RemoveAurasDueToSpell(kDivineProtection);
                p->Auras().RemoveAurasDueToSpell(kDivineShield);
                reads["held"] = Holds(p, kRankThree);
                reads["before"] = RateOf(*p);
                uint32 const spell = k == kProtectionStep ? kDivineProtection : kDivineShield;
                ReadyAgain(*p, spell);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                reads["cast"] = CastAsHandler(p, spell, p, uint8(k + 1)) != 0 ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "INVALID(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != 1 || Kept(st, k, "held") != 1)
                    {
                        return "INVALID(the spellbook refused the cast of step " + U(k + 1) + " or the rank was not on him)";
                    }
                }
                std::string const first = ReadOf(st, kProtectionStep);
                std::string const second = ReadOf(st, kShieldStep);
                std::string const value = "498: " + first + ", 642: " + second + ", run speed " +
                                          RateText(Kept(st, kProtectionStep, "before")) + " to " +
                                          RateText(Kept(st, kProtectionStep, "after"));
                bool const ok = Kept(st, kProtectionStep, "has") == 1 && Kept(st, kProtectionStep, "amount") == kPercent &&
                                Kept(st, kProtectionStep, "ms") == kBuffMs && Kept(st, kShieldStep, "has") == 0 &&
                                Kept(st, kProtectionStep, "after") == Kept(st, kProtectionStep, "before") + kPercent;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Divine Protection gives the run speed buff of the rank's 60 percent for 4 seconds and his run "
                       "speed follows it, and Divine Shield gives none)";
            }

        private:
            /// The step's buff as the line writes it: `85497 <n>% <s> s`, or `none`.
            static std::string ReadOf(St const& st, uint32 k)
            {
                if (Kept(st, k, "has") != 1)
                {
                    return "none";
                }
                int64 const ms = Kept(st, k, "ms");
                return "85497 " + std::to_string(Kept(st, k, "amount")) + "% " + std::to_string(ms / 1000) + " s";
            }

            /// The amount of the buff's first effect on `p`; 0 when it does not stand.
            static int64 AmountOf(Player& p)
            {
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kBuff);
                return holder ? int64(AuraHandle(*holder).Amount(EFFECT_INDEX_0)) : 0;
            }

            /// His run speed rate in hundredths.
            static int64 RateOf(Player& p)
            {
                return int64(std::lround(p.GetSpeedRate(MOVE_RUN) * 100.0f));
            }

            static constexpr uint32 kDivineProtection = 498;
            static constexpr uint32 kDivineShield = 642;
            static constexpr uint32 kRankThree = 85499;
            static constexpr uint32 kBuff = 85497;
            static constexpr int64 kPercent = 60;
            static constexpr int64 kBuffMs = 4000;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kProtectionStep = 0;
            static constexpr uint32 kShieldStep = 1;
            static constexpr uint32 kStepMs = 3000;
        };
    }

    void RegisterPaladinSpeedOfLightScenarios(Runner& r)
    {
        r.Register(new PaladinSpeedOfLight());
    }
}
