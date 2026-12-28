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
#include "entities/creature/TemporarySummon.h"
#include "maps/Map.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueComboPoints.cpp
 * @brief The scenarios of the combo points on a dead target (2853) and on one that comes back (3070).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2853 `rogue-dead-points`: a level 85 orc rogue with no talents and four Camels. A Camel "dies" by
         * Creature::SetDeathState(JUST_DIED), which credits nobody with the kill.
         *
         * 3 points on the first, which dies (`dead`: the points he still has on it); Slice and Dice 5171 (`slice`:
         * `ok` for the 15 s of 3 points, `noPoints` for the 6 s of none; `left`: the points after it). 3 points on the
         * dead one again, then 1 on the second (`moved`: the points on the second). 3 points on the third, which dies
         * and respawns (`respawn`). 3 points on the fourth, which dies and is despawned (`gone`).
         */
        class RogueDeadPoints : public RogueProofScenario
        {
        public:
            RogueDeadPoints() : RogueProofScenario("rogue-dead-points", 2853, "rogueDeadPoints") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kEveryMs, kReadMs));
            }

            std::vector<uint32> KitSpells() const override { return { kSliceAndDice }; }

            uint32 TargetCount() const override { return 4; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 5171: 26 fields, fnv 59188506
{ 5171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                Creature* fourth = Get(st.targets[3]);
                switch (k)
                {
                    case 0:
                        if (!atRead && first)
                        {
                            reads["set"] = SetCombo(*p, *first, 3);
                            Die(*first);
                        }
                        else if (atRead && first)
                        {
                            reads["points"] = ComboOn(*p, *first) ? p->GetComboPoints() : 0;
                        }
                        break;
                    case 1:
                        if (!atRead)
                        {
                            ReadyAgain(*p, kSliceAndDice);
                            reads["cast"] = Strike(*p, *p, kSliceAndDice);
                        }
                        else
                        {
                            SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kSliceAndDice);
                            reads["duration"] = holder ? holder->GetAuraMaxDuration() : 0;
                            reads["points"] = p->GetComboPoints();
                        }
                        break;
                    case 2:
                        if (!atRead && first && second)
                        {
                            reads["set"] = SetCombo(*p, *first, 3);
                            p->AddComboPoints(second, 1);
                        }
                        else if (atRead && second)
                        {
                            reads["points"] = ComboOn(*p, *second) ? p->GetComboPoints() : 0;
                        }
                        break;
                    case 3:
                        if (!atRead && third)
                        {
                            reads["set"] = SetCombo(*p, *third, 3);
                            Die(*third);
                        }
                        else if (atRead)
                        {
                            reads["points"] = p->GetComboPoints();
                        }
                        break;
                    case 4:
                        if (!atRead && third)
                        {
                            third->SetDeathState(JUST_ALIVED);
                        }
                        else if (atRead && third)
                        {
                            reads["alive"] = third->IsAlive() ? 1 : 0;
                            reads["points"] = p->GetComboPoints();
                        }
                        break;
                    case 5:
                        if (!atRead && fourth)
                        {
                            reads["set"] = SetCombo(*p, *fourth, 3);
                            Die(*fourth);
                            static_cast<TemporarySummon*>(fourth)->UnSummon();      // every spawn of the harness is one
                        }
                        break;
                    case 6:
                        if (atRead)
                        {
                            reads["despawned"] = fourth ? 0 : 1;
                            reads["points"] = p->GetComboPoints();
                        }
                        break;
                    default:
                        break;
                }
                if (atRead)
                {
                    m_rec.Note("step " + U(k + 1) + ": he holds " + U(uint32(p->GetComboPoints())) + " combo points");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (Kept(st, 0, "set") != 3 || Kept(st, 2, "set") != 3 || Kept(st, 3, "set") != 3 ||
                    Kept(st, 5, "set") != 3 || Kept(st, 4, "alive") != 1 || Kept(st, 6, "despawned") != 1)
                {
                    return Invalid("the points, the respawn or the despawn were not staged");
                }
                int64 const duration = Kept(st, 1, "duration");
                std::string const slice =
                    duration == 15000 ? std::string("ok")
                    : duration == 6000 ? std::string("noPoints")
                    : duration ? "ms" + std::to_string(duration) : RefusalName(int32(Kept(st, 1, "cast")));
                std::string const value = "dead=" + std::to_string(Kept(st, 0, "points")) + ",slice=" + slice +
                                          ",left=" + std::to_string(Kept(st, 1, "points")) +
                                          ",moved=" + std::to_string(Kept(st, 2, "points")) +
                                          ",respawn=" + std::to_string(Kept(st, 4, "points")) +
                                          ",gone=" + std::to_string(Kept(st, 6, "points"));
                bool const ok = value == "dead=3,slice=ok,left=0,moved=1,respawn=0,gone=3";
                std::string const detail = "points on a dead or despawned target stay until another target gets one, "
                                           "and go when it respawns";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `creature` dies with no killer.
            static void Die(Creature& creature)
            {
                creature.SetHealth(0);
                creature.SetDeathState(JUST_DIED);
            }

            static constexpr uint32 kSliceAndDice = 5171;
            static constexpr uint32 kEveryMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr size_t kSteps = 7;
        };
    }

    namespace
    {
        /**
         * S3070 `rogue-points-anew`: 3 points on the Camel, which dies (`dead`: the points he still has on it) and is
         * then taken out of the map and added again with its guid, as a creature loaded anew is (`anew`: the points).
         *
         * BUG on the base: `dead=3,anew=3`. OK `dead=3,anew=0`.
         */
        class RoguePointsAnew : public RogueProofScenario
        {
        public:
            RoguePointsAnew() : RogueProofScenario("rogue-points-anew", 3070, "roguePointsAnew") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1000), Wait(1000) }; }

            std::vector<SpellPrint> Prints() const override { return RoguePrints(0); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    m_set = SetCombo(*p, *camel, 3) == 3;
                    camel->SetDeathState(JUST_DIED);
                    return;
                }
                m_dead = ComboOn(*p, *camel) ? p->GetComboPoints() : 0;
                Map* const map = camel->GetMap();
                map->Remove(camel, false);
                map->Add(camel);
                m_anew = p->GetComboPoints();
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_set)
                {
                    return "INVALID(the points were not set)";
                }
                std::string const value = "dead=" + std::to_string(m_dead) + ",anew=" + std::to_string(m_anew);
                return value + (value == "dead=3,anew=0" ? "(OK: " : "(BUG: ") +
                       "points stay on a dead target, and a creature new in the world holds none)";
            }

        private:
            bool m_set = false;
            int64 m_dead = -1;
            int64 m_anew = -1;
        };
    }

    void RegisterRogueComboPointsScenarios(Runner& r)
    {
        r.Register(new RoguePointsAnew());
        r.Register(new RogueDeadPoints());
    }
}
