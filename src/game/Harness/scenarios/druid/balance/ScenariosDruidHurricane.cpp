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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidHurricane.cpp
 * @brief Glyph of Hurricane (2432): the storm slows its victims by half.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2432 `druid-glyph-of-hurricane`: a level 85 night elf druid channels Hurricane (16914) on the ground under
         * the Camel twice, 12 s apart: with Glyph of Hurricane (54831) and then without it. The Camel's run speed is
         * read 2 s into each storm.
         *
         * `glyph=<percent of its run speed before the first storm>,bare=<the same without the glyph>`. OK at
         * `glyph=50,bare=100`: the glyph's 50 percent. BUG on a tree with no rule for the glyph: `glyph=100,bare=100`.
         */
        class DruidGlyphOfHurricane : public DruidProofScenario
        {
        public:
            DruidGlyphOfHurricane() : DruidProofScenario("druid-glyph-of-hurricane", 2432, "druidGlyphOfHurricane") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHurricane }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kStormMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 16914: 72 fields, fnv 800e3026
{ 16914, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 33 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 27 }, { "eff1.EffectAura", 138 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 28 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 1000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 42231 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 42231: 26 fields, fnv cb44682d
{ 42231, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1036160860 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54831: 26 fields, fnv dcca40ad
{ 54831, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["held"] = Holds(camel, kHurricane);
                    reads["speed"] = m_before > 0.0f
                                         ? int64(std::lround(camel->GetSpeedRate(MOVE_RUN) / m_before * 100.0f)) : -1;
                    m_rec.Note("the Camel holds the storm: " + std::string(Word(reads["held"] == 1)) +
                               ", its run speed in percent " + std::to_string(reads["speed"]));
                    return;
                }
                if (k == 0)
                {
                    m_before = camel->GetSpeedRate(MOVE_RUN);
                    p->CastSpell(p, kGlyph, true);
                    reads["glyph"] = Holds(p, kGlyph);
                }
                else
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                    camel->Auras().RemoveAurasDueToSpell(kHurricane);
                }
                SetMana(*p, 100);
                ReadyAgain(*p, kHurricane);
                p->CastSpell(camel->Where().X(), camel->Where().Y(), camel->Where().Z(), kHurricane, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "glyph") != 1 || Kept(st, 0, "held") != 1 ||
                    Kept(st, 1, "held") != 1)
                {
                    return "BUG(staging: the steps did not run, or a storm did not reach the Camel)";
                }
                std::string const value = "glyph=" + std::to_string(Kept(st, 0, "speed")) +
                                          ",bare=" + std::to_string(Kept(st, 1, "speed"));
                bool const ok = value == "glyph=50,bare=100";
                return value + (ok ? "(OK: " : "(BUG: ") + "with Glyph of Hurricane the storm slows its victims by "
                       "50 percent, and without it by nothing)";
            }

        private:
            static constexpr uint32 kHurricane = 16914;
            static constexpr uint32 kGlyph = 54831;
            static constexpr uint32 kStormMs = 12000;
            static constexpr uint32 kReadMs = 2000;
            static constexpr size_t kSteps = 2;

            float m_before = 0.0f;
        };
    }

    void RegisterDruidHurricaneScenarios(Runner& r)
    {
        r.Register(new DruidGlyphOfHurricane());
    }
}
