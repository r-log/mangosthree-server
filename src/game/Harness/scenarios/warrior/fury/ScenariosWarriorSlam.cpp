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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorSlam.cpp
 * @brief The scenario of the hit Slam casts and the crit chance of its glyph (1833).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Slam (1464), the hit it casts (50782) and Glyph of Slam (58385), as prints.py writes them from
        /// the client data; the base prints (the stances, Defensive State, Victorious State and Victorious) come from
        /// WarriorPrints.
        std::vector<SpellPrint> const& SlamPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 1464: 26 fields, fnv 2c6ccd5e
{ 1464, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50782: 49 fields, fnv 0b46d066
{ 50782, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1064900231 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58385: 49 fields, fnv 422380f3
{ 58385, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1833 `warrior-slam`: a level 85 human warrior in Battle Stance with a Camel three yards ahead. He casts Slam
         * (1464, a 1.5 s cast) twice at it, with a plain hit forced for the dummy cast and for the hit it casts (50782), rage
         * set to its maximum and the cooldown taken off him by call first: the second time with Glyph of Slam (58385) put on
         * him by call, he its caster. The client's log shows the hit of 50782 only (145% of the weapon's damage with a scaled
         * 250), never the dummy cast, so the judged amounts are 50782's.
         *
         * The glyph adds 5% to the crit chance of Slam's spells: his spell modifiers' critical chance for 50782 is read
         * before and after it is put on, in tenths of a percent.
         *
         * `slam`: `hits=<first>/<second>,amounts=<first>/<second>,crit=<first>/<second>` (tenths of a percent added to 50782's
         * crit chance). OK at a hit of 50782 in each cast and crit `0/50`; the same on both trees: Slam's cast moves to a class
         * file and does the same.
         */
        class WarriorSlam : public WarriorStrikeScenario
        {
        public:
            WarriorSlam() : WarriorStrikeScenario("warrior-slam", 1833, "slam") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSlam }; }

            // Slam's 1.5 s cast, its hit and the read after it
            uint32 CastEveryMs() const override { return 3200; }
            uint32 CastReadMs() const override { return 2400; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                for (uint32 cast = 0; cast < 2; ++cast)
                {
                    // the damage log is of 50782, not of the cast spell: the own category judges it
                    Step slam = Cast(kSlam, false);
                    slam.clearCooldown = true;
                    slam.refusal = true;
                    steps.push_back(slam);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SlamPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k > 0)
                    {
                        reads["crit"] = CritTenths(*p);
                    }
                    return;
                }
                if (k == 1)
                {
                    // the second cast: the glyph on him
                    PutAura(p, kGlyphOfSlam, p);
                    m_rec.Note("Glyph of Slam put on him by call, he its caster: " + HolderOf(p, kGlyphOfSlam));
                }
                if (k < kSteps - 1)
                {
                    // the next cast: all the rage, a plain hit forced for the dummy cast and the hit it casts
                    SetRage(*p, 1000);
                    ForceCleanHits(*p, 2);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::vector<int64> const first = AmountsIn(1, kSlamHit);
                std::vector<int64> const second = AmountsIn(2, kSlamHit);
                int64 const critFirst = Kept(st, 1, "crit");
                int64 const critSecond = Kept(st, 2, "crit");
                std::string const value = "hits=" + U(uint32(first.size())) + "/" + U(uint32(second.size())) + ",amounts=" +
                                          std::to_string(first.empty() ? 0 : first[0]) + "/" +
                                          std::to_string(second.empty() ? 0 : second[0]) + ",crit=" + std::to_string(critFirst) + "/" +
                                          std::to_string(critSecond);
                bool const ok = first.size() == 1 && second.size() == 1 && first[0] > 0 && second[0] > 0 && critFirst == 0 &&
                                critSecond == 50;
                std::string const detail =
                    "Slam (1464) casts the hit of 50782 at its target with its own value, and Glyph of Slam (58385) adds 5% to that hit's crit chance";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSlam = 1464;
            static constexpr uint32 kSlamHit = 50782;
            static constexpr uint32 kGlyphOfSlam = 58385;
            static constexpr uint32 kSteps = 3;

            /// What his spell modifiers add to the crit chance of the hit 50782, in tenths of a percent, rounded.
            static int64 CritTenths(Player& p)
            {
                float chance = 0.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(kSlamHit, SPELLMOD_CRITICAL_CHANCE, chance);
                }
                return int64(std::lround(chance * 10.0f));
            }
        };
    }

    void RegisterWarriorSlamScenarios(Runner& r)
    {
        r.Register(new WarriorSlam());
    }
}
