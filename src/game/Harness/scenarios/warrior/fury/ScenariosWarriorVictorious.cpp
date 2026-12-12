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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorVictorious.cpp
 * @brief The scenario of the Victorious state Victory Rush needs (1811).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Victory Rush (34428), Victorious State (32215), Victorious (32216) and the Victorious of
        /// Impending Victory (82368), and of Defensive State (5301, 5302 is absent), which a level 85 warrior holds, as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& VictoriousPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 34428: 49 fields, fnv 2217e91d
{ 34428, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 56 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 136 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 32215: 26 fields, fnv 661fa801
{ 32215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 32216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32216: 26 fields, fnv ba87eed9
{ 32216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82368: 26 fields, fnv ba87eed9
{ 82368, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5301: 49 fields, fnv de636d32
{ 5301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5302 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5302: absent from the spell store
{ 5302, { { "absent", 1 } } },
            };
            return prints;
        }

        /**
         * S1811 `warrior-victorious-state`: a level 85 human warrior, taught Victory Rush (34428), with two Camels ahead of him.
         * He kills the first (a plain blow, no spell): Victorious (32216) comes on him and with it the aura state Victory Rush
         * needs (AURA_STATE_WARRIOR_VICTORY_RUSH). He casts Victory Rush at the second, a plain hit forced: it hits and the state
         * is cleared; he casts it again, which the client is told is refused for his missing aura state (V5). Victorious is
         * then given one second to run and ends by itself, and the state goes with it; then Victorious of Impending Victory
         * (82368) is put on him by call, and the state comes back with it.
         *
         * `victorious`: `kill=<32216 held><state>,cast=<the cast's word><state after>,again=<the refusal>,expired=<32216 held>
         * <state>,impending=<82368 held><state>`. OK at `kill=11,cast=hit0,again=caster-aurastate,expired=00,impending=11`, on
         * both trees: the rule is the same before and after the change; what changed is that the holder table gives it by spell id.
         */
        class WarriorVictorious : public WarriorProofScenario
        {
        public:
            WarriorVictorious() : WarriorProofScenario("warrior-victorious-state", 1811, "victorious") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kVictoryRush }; }

            bool Heals() const override { return true; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                // the second Camel, a yard and a half beside the first
                return { std::make_pair(0.0f, 1.5f) };
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(500));
                Step kill = Kill(1000);
                steps.push_back(kill);
                for (uint32 cast = 0; cast < 2; ++cast)
                {
                    Step victoryRush = Cast(kVictoryRush, false);
                    victoryRush.target = 1;
                    victoryRush.clearCooldown = true;
                    victoryRush.refusal = cast == 1;
                    steps.push_back(victoryRush);
                }
                steps.push_back(Wait(2000));
                steps.push_back(Wait(500));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return VictoriousPrints(); }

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
                    if (k == kLast)
                    {
                        // what stands before Victorious of Impending Victory is put on him
                        reads["heldBefore"] = Holds(p, kVictorious);
                        reads["stateBefore"] = p->HasAuraState(AURA_STATE_WARRIOR_VICTORY_RUSH) ? 1 : 0;
                        PutAura(p, kImpendingVictorious, p);
                    }
                    return;
                }
                reads["held"] = Holds(p, kVictorious);
                reads["impending"] = Holds(p, kImpendingVictorious);
                reads["state"] = p->HasAuraState(AURA_STATE_WARRIOR_VICTORY_RUSH) ? 1 : 0;
                m_rec.Note("step " + U(k) + ": Victorious " + U(uint32(reads["held"])) + ", Victorious of Impending Victory " +
                           U(uint32(reads["impending"])) + ", Victory Rush's state " + U(uint32(reads["state"])));
                if (k == kKill || k == kCast)
                {
                    // the next cast of Victory Rush: a plain hit forced, its cooldown off
                    ForceCleanHit(*p);
                    p->RemoveSpellCooldown(kVictoryRush, true);
                }
                else if (k == kAgain)
                {
                    // Victorious is given one second to run
                    if (SpellAuraHolder* holder = p->GetSpellAuraHolder(kVictorious))
                    {
                        holder->SetAuraMaxDuration(1000);
                        holder->SetAuraDuration(1000);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string const kill = U(uint32(Kept(st, kKill, "held"))) + U(uint32(Kept(st, kKill, "state")));
                std::string const cast = CastWord(st, kCast, kVictoryRush) + U(uint32(Kept(st, kCast, "state")));
                int32 const result = CastFailedResult(kAgain, kVictoryRush);
                std::string const again = RefusalName(result);
                std::string const expired = U(uint32(Kept(st, kLast, "heldBefore"))) + U(uint32(Kept(st, kLast, "stateBefore")));
                // the last step's read: the aura put by call and the state it gives
                std::string const given = U(uint32(Kept(st, kLast, "impending"))) + U(uint32(Kept(st, kLast, "state")));
                std::string const value = "kill=" + kill + ",cast=" + cast + ",again=" + again + ",expired=" + expired + ",impending=" + given;
                bool const ok = kill == "11" && cast == "hit0" && result == SPELL_FAILED_CASTER_AURASTATE && expired == "00" &&
                                given == "11";
                std::string const detail =
                    "the kill puts Victorious (32216) on him and the state with it, Victory Rush hits and clears the state, a second cast is "
                    "refused for his aura state, the state ends with Victorious, and Victorious of Impending Victory (82368) gives it back";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kVictoryRush = 34428;
            static constexpr uint32 kVictorious = 32216;
            static constexpr uint32 kImpendingVictorious = 82368;
            static constexpr uint32 kSteps = 6;
            static constexpr uint32 kKill = 1;
            static constexpr uint32 kCast = 2;
            static constexpr uint32 kAgain = 3;
            static constexpr uint32 kLast = 5;
        };
    }

    void RegisterWarriorVictoriousScenarios(Runner& r)
    {
        r.Register(new WarriorVictorious());
    }
}
