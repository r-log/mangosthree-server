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
 * @file ScenariosWarriorCleave.cpp
 * @brief The scenario of Cleave's targets and attack power share (1831).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Cleave (845) and of Glyph of Cleaving (58366), as prints.py writes them from the client data;
        /// the base prints (the stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& CleavePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 845: 49 fields, fnv ed261d3c
{ 845, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58366: 49 fields, fnv 6ee572e3
{ 58366, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1831 `warrior-cleave`: a level 85 human warrior in Battle Stance with three Camels in reach (the second and third
         * a yard and a half to each side of the first, three yards ahead of him). He casts Cleave (845) twice, each with a
         * plain hit forced for every target and rage set to its maximum, the cooldown taken off him by call first:
         *  1. as he is, at the attack power he is staged with: Cleave's chain of 2 reaches two Camels;
         *  2. with Glyph of Cleaving (58366) put on him by call, he its caster, and kAddedAttackPower more attack power
         *     added as an item's stat adds it: the glyph's extra jump target makes it three Camels.
         *
         * The client's text reads "strikes the target and $?s58366[two nearby allies][a nearby ally], dealing
         * ${6+$ap*0.45} physical damage": each target takes the value. The armor is the same on every Camel and both
         * casts, so the ratio of the first amount of each cast is the ratio of the values, (6 + 0.45 x the second attack
         * power) over (6 + 0.45 x the first).
         *
         * `cleave`: `ap=<first>/<second>,targets=<first>/<second>,amounts=<first cast's, joined by +>/<second cast's>,
         * ratio=<measured>/<wanted>` (thousandths). OK at two targets, then three, every amount of a cast within a point
         * of its first, and the ratio within 1% of the wanted one. The master's Cleave deals its effect's own 2 on each
         * target at any attack power (ratio 1000, BUG); the head's is the text's (OK).
         */
        class WarriorCleave : public WarriorStrikeScenario
        {
        public:
            WarriorCleave() : WarriorStrikeScenario("warrior-cleave", 1831, "cleave") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCleave }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                // the second and third Camel, a yard and a half to each side of the first
                return { std::make_pair(0.0f, 1.5f), std::make_pair(0.0f, -1.5f) };
            }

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
                    Step cleave = Cast(kCleave, false);
                    cleave.clearCooldown = true;
                    steps.push_back(cleave);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return CleavePrints(); }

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
                        reads["ap"] = AttackPowerOf(*p);
                        reads["glyph"] = Holds(p, kGlyphOfCleaving);
                    }
                    return;
                }
                if (k == 1)
                {
                    // the second cast: the glyph on him, more attack power
                    PutAura(p, kGlyphOfCleaving, p);
                    AddAttackPower(*p, kAddedAttackPower);
                    m_rec.Note("Glyph of Cleaving put on him by call, he its caster: " + HolderOf(p, kGlyphOfCleaving) +
                               "; his attack power raised by " + U(uint32(kAddedAttackPower)) + " to " + U(uint32(AttackPowerOf(*p))));
                }
                if (k < kSteps - 1)
                {
                    // the next cast: all the rage, a plain hit forced for each of the three Camels
                    SetRage(*p, 1000);
                    ForceCleanHits(*p, kCamels);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::vector<int64> const first = AmountsIn(1, kCleave);
                std::vector<int64> const second = AmountsIn(2, kCleave);
                int64 const apFirst = Kept(st, 1, "ap");
                int64 const apSecond = Kept(st, 2, "ap");
                double const wanted = (6.0 + 0.45 * double(apSecond)) / (6.0 + 0.45 * double(apFirst));
                double const measured = !first.empty() && first[0] > 0 && !second.empty() ? double(second[0]) / double(first[0]) : 0.0;
                bool const level = Level(first) && Level(second);
                std::string const value = "ap=" + std::to_string(apFirst) + "/" + std::to_string(apSecond) + ",targets=" +
                                          U(uint32(first.size())) + "/" + U(uint32(second.size())) + ",amounts=" + Joined(first) +
                                          "/" + Joined(second) + ",ratio=" + Thousandths(measured) + "/" + Thousandths(wanted);
                bool const ok = first.size() == 2 && second.size() == 3 && level && Kept(st, 2, "glyph") == 1 && apSecond > apFirst &&
                                NearTo(measured, wanted, 1.0, 0.0);
                std::string const detail =
                    "Cleave (845) strikes two Camels, and three with Glyph of Cleaving (58366), each for 6 and 45% of attack power as the "
                    "client's text reads: the second cast, made at " + std::to_string(kAddedAttackPower) +
                    " more attack power, deals the ratio of the two values of the first";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCleave = 845;
            static constexpr uint32 kGlyphOfCleaving = 58366;
            static constexpr int32 kAddedAttackPower = 1000;
            static constexpr uint32 kCamels = 3;
            static constexpr uint32 kSteps = 3;

            /// The amounts of a cast joined by `+`; `-` for none.
            static std::string Joined(std::vector<int64> const& amounts)
            {
                std::string text;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    text += (i ? "+" : "") + std::to_string(amounts[i]);
                }
                return text.empty() ? std::string("-") : text;
            }

            /// Whether every amount of a cast is within a point of its first (one armor, one value for each target).
            static bool Level(std::vector<int64> const& amounts)
            {
                for (size_t i = 1; i < amounts.size(); ++i)
                {
                    if (amounts[i] > amounts[0] + 1 || amounts[i] + 1 < amounts[0])
                    {
                        return false;
                    }
                }
                return !amounts.empty() && amounts[0] > 0;
            }
        };
    }

    void RegisterWarriorCleaveScenarios(Runner& r)
    {
        r.Register(new WarriorCleave());
    }
}
