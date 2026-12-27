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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueRedirect.cpp
 * @brief The scenario of Redirect (2898).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2898 `rogue-redirect`: a level 85 orc rogue with no talents and three Camels. A Camel "dies" by
         * Creature::SetDeathState(JUST_DIED), which credits nobody with the kill.
         *
         * Redirect 73981 at the first without points (`none`); with 3 points on the first, at the first (`same`); at
         * the second (`moved`: the points on the second; `left`: those still on the first); then 3 points on the third,
         * which dies, and Redirect at the second (`dead`: the points on the second). The cooldown is taken off before a
         * cast only when the cast before it went through, so that a refused cast that spent it shows in the next.
         */
        class RogueRedirect : public RogueProofScenario
        {
        public:
            RogueRedirect() : RogueProofScenario("rogue-redirect", 2898, "rogueRedirect") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kEveryMs, kReadMs));
            }

            std::vector<uint32> KitSpells() const override { return { kRedirect }; }

            uint32 TargetCount() const override { return 3; }

            /// A Camel he aims at swings at him.
            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 73981: 26 fields, fnv 31bf630a
{ 73981, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || st.targets.size() < TargetCount())
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* first = Get(st.targets[0]);
                Creature* second = Get(st.targets[1]);
                Creature* third = Get(st.targets[2]);
                if (!first || !second)
                {
                    return;
                }
                if (!atRead)
                {
                    switch (k)
                    {
                        case 0:
                            reads["set"] = SetCombo(*p, *first, 0);
                            ReadyAgain(*p, kRedirect);
                            reads["cast"] = Strike(*p, *first, kRedirect);
                            break;
                        case 1:
                            reads["set"] = SetCombo(*p, *first, 3);
                            ReadyUnlessRefused(st, *p, 0);
                            reads["cast"] = Strike(*p, *first, kRedirect);
                            break;
                        case 2:
                            ReadyUnlessRefused(st, *p, 1);
                            reads["cast"] = Strike(*p, *second, kRedirect);
                            break;
                        case 3:
                            if (third)
                            {
                                reads["set"] = SetCombo(*p, *third, 3);
                                third->SetHealth(0);
                                third->SetDeathState(JUST_DIED);
                                ReadyAgain(*p, kRedirect);
                                reads["cast"] = Strike(*p, *second, kRedirect);
                            }
                            break;
                        default:
                            break;
                    }
                    return;
                }
                reads["first"] = ComboOn(*p, *first) ? p->GetComboPoints() : 0;
                reads["second"] = ComboOn(*p, *second) ? p->GetComboPoints() : 0;
                reads["cooling"] = p->HasSpellCooldown(kRedirect) ? 1 : 0;
                m_rec.Note("step " + U(k + 1) + ": cast " + CastName(int32(Kept(st, k, "cast"))) + ", on the first " +
                           U(uint32(reads["first"])) + ", on the second " + U(uint32(reads["second"])) +
                           ", cooldown running " + Word(reads["cooling"] != 0));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (Kept(st, 0, "set") != 0 || Kept(st, 1, "set") != 3 || Kept(st, 3, "set") != 3)
                {
                    return Invalid("the combo points were not staged");
                }
                std::string const value = "none=" + CastName(int32(Kept(st, 0, "cast"))) +
                                          ",same=" + CastName(int32(Kept(st, 1, "cast"))) +
                                          ",moved=" + std::to_string(Kept(st, 2, "second")) +
                                          ",left=" + std::to_string(Kept(st, 2, "first")) +
                                          ",dead=" + std::to_string(Kept(st, 3, "second"));
                bool const ok = value == "none=noPoints,same=badTargets,moved=3,left=0,dead=3";
                std::string const detail = "Redirect moves the points to the enemy it is aimed at, also from a dead "
                                           "one, and is refused without points or where they stand";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Redirect's cooldown off and his energy full when the cast of step `before` went through.
            static void ReadyUnlessRefused(St const& st, Player& p, uint32 before)
            {
                if (Kept(st, before, "cast") == SPELL_CAST_OK)
                {
                    ReadyAgain(p, kRedirect);
                }
            }

            /// The two refusals the line names; RefusalName's word for any other result.
            static std::string CastName(int32 result)
            {
                switch (result)
                {
                    case SPELL_FAILED_NO_COMBO_POINTS:            return "noPoints";
                    case SPELL_FAILED_BAD_TARGETS:                return "badTargets";
                    default:                                      return RefusalName(result);
                }
            }

            static constexpr uint32 kRedirect = 73981;
            static constexpr uint32 kEveryMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterRogueRedirectScenarios(Runner& r)
    {
        r.Register(new RogueRedirect());
    }
}
