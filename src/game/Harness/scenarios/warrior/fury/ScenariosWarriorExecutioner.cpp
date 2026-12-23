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
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorExecutioner.cpp
 * @brief The scenario of Executioner: the haste five Executes stack, and its 9000 ms (1906).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1906: Mortal Strike (12294), Anger Management (12296), Two-Handed Weapon Specialization
        /// (12712), Strikes of Opportunity (76838) and War Academy rank 3 (84572) the Arms staging puts on him,
        /// Executioner rank 2 (20503) and the buff it casts (90806), and Execute (5308), as prints.py writes them from
        /// the client data; the base prints (the stances, Defensive State, Victorious State and
        /// Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& ExecutionerPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12712: 26 fields, fnv c15687bd
{ 12712, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76838: 49 fields, fnv d9a90c41
{ 76838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074580685 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 220 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20503: 26 fields, fnv 914c0ee7
{ 20503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.EffectTriggerSpell", 90806 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90806: 26 fields, fnv 0dc65185
{ 90806, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5308: 49 fields, fnv 83719c47
{ 5308, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 57 }, { "eff0.EffectChainAmplitude", 1050253722 }, { "eff0.EffectRealPointsPerLevel", 1059850289 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1906 `warrior-executioner`: a level 85 human warrior in Battle Stance with a two-hander and a Camel three
         * yards ahead, staged as an Arms warrior (War Academy rank 3 names the tree) with Executioner rank 2 (20503, a
         * Fury rank taught by its spell: the passive only, a 100 percent proc of 90806 from Execute) and Execute, he
         * and the Camel held in combat. Five steps, each an Execute (5308) at the Camel held at 15 percent of its
         * health (a Camel of a large maximum health, so that no cast kills it), a plain hit forced, rage 50: the stacks
         * of 90806 on him and its duration after each.
         *
         * The client's text reads "Your Execute hits have a $h% chance to improve your melee attack speed by $90806s1%
         * for $90806d. This effect stacks up to $90806u times": 90806 is 5 percent melee haste for 9000 ms, up to 5
         * stacks, and the rank's proc chance is 100.
         *
         * `executioner`: `stacks=<after each Execute>,ms=<the buff's duration after the last>`. OK at
         * `stacks=1/2/3/4/5,ms=9000` on both trees (the proc is the database row's and the engine's).
         */
        class WarriorExecutioner : public WarriorStrikeScenario
        {
        public:
            WarriorExecutioner() : WarriorStrikeScenario("warrior-executioner", 1906, "executioner") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kExecutionerRank2, kExecute }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 cast = 0; cast < kSteps; ++cast)
                {
                    steps.push_back(Wait(2200));            // k0 to k4: an Execute at the Camel at 15 percent
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ExecutionerPrints(); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    SpellAuraHolder* const buff = p->Auras().GetSpellAuraHolder(kBuff);
                    reads["stacks"] = buff ? int64(buff->GetStackAmount()) : 0;
                    reads["ms"] = HolderDuration(p, kBuff);
                    m_rec.Note("after the Execute: " + HolderOf(p, kBuff) + ", " + std::to_string(reads["stacks"]) + " stacks");
                    return;
                }
                // he and the Camel in combat first, the Camel put at 15 percent of a large maximum health, the rage set
                camel->Combat().AddThreat(p, 100.0f);
                p->Combat().SetInCombatWith(camel);
                camel->Combat().SetInCombatWith(p);
                DropForced();
                DropForcedProcs();
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth * 15 / 100);
                // the state its next update would set
                camel->Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                p->Casting().RemoveSpellCooldown(kExecute, true);
                SetRage(*p, 500);
                ForceCleanHits(*p, 1);
                reads["cast"] = int64(CastAsHandler(p, kExecute, camel, uint8(k + 1)));
                p->Combat().AttackStop();
                DropForced();
                m_rec.Note("his Execute at the Camel at " + U(uint32(uint64(camel->GetHealth()) * 100 / camel->GetMaxHealth())) +
                           "%: cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string stacks;
                bool casts = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    stacks += (k ? "/" : "") + std::to_string(Kept(st, k, "stacks"));
                    // no Execute was refused: the cast read alone is the spell's id once the spellbook has it
                    casts = casts && Kept(st, k, "cast") == int64(kExecute) && CastFailedResult(k, kExecute) == -1;
                }
                int64 const ms = Kept(st, kSteps - 1, "ms");
                std::string const value = "stacks=" + stacks + ",ms=" + std::to_string(ms);
                bool const ok = casts && stacks == "1/2/3/4/5" && ms == 9000;
                std::string const detail =
                    "each Execute hit puts Executioner's buff (90806, 5 percent melee haste, 9000 ms) on him or adds a stack, up to "
                    "five, and keeps its 9000 ms";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Executioner's buff: aura 319 bp 5, 9000 ms, 5 stacks
            static constexpr uint32 kBuff = 90806;
            /// Executioner (Fury), rank 2: the proc of 90806
            static constexpr uint32 kExecutionerRank2 = 20503;
            static constexpr uint32 kExecute = 5308;
            /// War Academy (10134), rank 3: names the Arms tree
            static constexpr uint32 kWarAcademyRank3 = 84572;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kSteps = 5;

            bool m_weapon = false;
        };
    }

    void RegisterWarriorExecutionerScenarios(Runner& r)
    {
        r.Register(new WarriorExecutioner());
    }
}
