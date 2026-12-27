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
#include "entities/unit/UnitCombat.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueCombatReadiness.cpp
 * @brief The scenario of Combat Readiness's stacks and end (2883).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kReadiness = 74001;
        constexpr uint32 kInsight = 74002;

        /**
         * S2883 `rogue-combat-readiness`: a Camel's plain swing of 1000 at the rogue, who wears no armour, 1.0, 1.3 and
         * 2.5 s after Combat Readiness; no more, the state read at 12.0 and 12.7 s; cast anew, the first swing 10.5 s
         * after it.
         *
         * `stacks=<a>/<b>/<c>,hits=<a>/<b>/<c>,at12.7=<up|gone>,late=<stacks>`. BUG on the base:
         * `stacks=1/2/3,hits=1000/900/800,at12.7=up,late=1`. OK:
         * `stacks=1/1/2,hits=1000/900/900,at12.7=gone,late=0` (needs the spell_proc_event row of 74001).
         */
        class RogueCombatReadiness : public RogueProofScenario
        {
        public:
            RogueCombatReadiness()
                : RogueProofScenario("rogue-combat-readiness", 2883, "rogueCombatReadiness") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kReadiness }; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(1000, kReadMs), WaitRead(300, 100), WaitRead(1200, kReadMs),
                         WaitRead(9500, kReadMs), WaitRead(700, 100), WaitRead(10500, kReadMs),
                         Wait(kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 74001: 26 fields, fnv f358fcaf
{ 74001, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 74002 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 74002: 26 fields, fnv cee7118c
{ 74002, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["stacks"] = Doses(*p, kInsight, p->GetObjectGuid());
                    return;
                }
                if (k == 0)
                {
                    Cast(*p);
                }
                else if (k <= 3 || k == 6)
                {
                    reads["hit"] = Blow(*p, *camel);
                }
                else if (k == 4)
                {
                    reads["up"] = Holds(p, kReadiness);
                }
                else if (k == 5)
                {
                    reads["up"] = Holds(p, kReadiness);
                    p->Auras().RemoveAurasDueToSpell(kInsight);
                    p->Auras().RemoveAurasDueToSpell(kReadiness);
                    Cast(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value =
                    "stacks=" + Slashed({ Kept(st, 1, "stacks"), Kept(st, 2, "stacks"), Kept(st, 3, "stacks") }) +
                    ",hits=" + Slashed({ Kept(st, 1, "hit"), Kept(st, 2, "hit"), Kept(st, 3, "hit") }) +
                    ",at12.7=" + (Kept(st, 5, "up") ? "up" : "gone") +
                    ",late=" + std::to_string(Kept(st, 6, "stacks"));
                if (Kept(st, 4, "up") != 1)
                {
                    return value + "(BUG: the state was gone at 12.0)";
                }
                bool const ok = value == "stacks=1/1/2,hits=1000/900/900,at12.7=gone,late=0";
                std::string const detail = "one stack a second at most, and the state ends when ten seconds pass with "
                                           "no strike";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            void Cast(Player& p)
            {
                ReadyAgain(p, kReadiness);
                SpellCastResult const result = Strike(p, p, kReadiness);
                m_rec.Note("Combat Readiness: " + RefusalName(int32(result)));
            }

            /// One white swing of the Camel of 1000 that lands, his armour taken off; the health he lost.
            static int64 Blow(Player& p, Creature& camel)
            {
                p.SetHealth(p.GetMaxHealth());
                CamelDamage(camel, 1000);
                NoArmor(p);
                DropForced();
                Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                uint32 const before = p.GetHealth();
                camel.Combat().AttackerStateUpdate(&p, BASE_ATTACK);
                camel.Combat().AttackStop();
                return int64(before) - int64(p.GetHealth());
            }

            static constexpr uint32 kReadMs = 300;
            static constexpr size_t kSteps = 7;
        };
    }

    void RegisterRogueCombatReadinessScenarios(Runner& r)
    {
        r.Register(new RogueCombatReadiness());
    }
}
