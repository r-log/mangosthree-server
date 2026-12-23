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
        /// The fingerprints of Victory Rush (34428) and the Victorious of Impending Victory (82368), as prints.py writes
        /// them from the client data; the base prints (the stances, Defensive State, Victorious State and Victorious) come
        /// from WarriorPrints.
        std::vector<SpellPrint> const& VictoriousPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 34428: 49 fields, fnv 2217e91d
{ 34428, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 56 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 136 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 82368: 26 fields, fnv ba87eed9
{ 82368, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1811 `warrior-victorious-state`: a level 85 human warrior, taught Victory Rush (34428), with two Camels ahead of him.
         * He kills the first (a plain blow, no spell): Victorious (32216) comes on him and with it the aura state Victory Rush
         * needs (AURA_STATE_WARRIOR_VICTORY_RUSH). He casts Victory Rush at the second, a plain hit forced: it hits,
         * the state is cleared and Victorious (32216) goes with it, as the retail 4.3.4 sniff (build 15595, 2012-05-28)
         * shows after each of its 14 Victory Rush casts (the buff's slot is cleared within 0 to 405 ms); he casts it
         * again, which the client is told is refused for his missing aura state (V5). Victorious of Impending Victory
         * (82368) is then put on him by call, and the state comes back with it; one step later 82368 is taken off by
         * call and the state goes with it, which proves the clear on its own, since Victory Rush had already cleared
         * it.
         *
         * `victorious`: `kill=<32216 held><state>,cast=<the cast's word><state after>,spent=<32216 held after the
         * cast>, again=<the refusal>,before=<32216 held><state, just before 82368 is put on>,impending=<82368
         * held><state>, removed=<82368 held><state>`. OK at
         * `kill=11,cast=hit0,spent=0,again=caster-aurastate,before=00, impending=11,removed=00`. At master the buff
         * stays on him after the cast (its first effect clears the state alone):
         * `kill=11,cast=hit0,spent=1,again=caster-aurastate,before=10,impending=11,removed=01`, BUG on `spent` and
         * `before`, and on `removed` (32216 still stands, so taking 82368 off leaves the state).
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
                        reads["stateBefore"] = p->Auras().HasAuraState(AURA_STATE_WARRIOR_VICTORY_RUSH) ? 1 : 0;
                        PutAura(p, kImpendingVictorious, p);
                    }
                    else if (k == kRemoved)
                    {
                        // Victorious of Impending Victory is taken off, and the state with it
                        p->Auras().RemoveAurasDueToSpell(kImpendingVictorious);
                    }
                    return;
                }
                reads["held"] = Holds(p, kVictorious);
                reads["impending"] = Holds(p, kImpendingVictorious);
                reads["state"] = p->Auras().HasAuraState(AURA_STATE_WARRIOR_VICTORY_RUSH) ? 1 : 0;
                m_rec.Note("step " + U(k) + ": Victorious " + U(uint32(reads["held"])) + ", Victorious of Impending Victory " +
                           U(uint32(reads["impending"])) + ", Victory Rush's state " + U(uint32(reads["state"])));
                if (k == kKill || k == kCast)
                {
                    // the next cast of Victory Rush: a plain hit forced, its cooldown off
                    ForceCleanHit(*p);
                    p->Casting().RemoveSpellCooldown(kVictoryRush, true);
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
                // the buff the cast's own read finds: the cast has spent it
                int64 const spent = Kept(st, kCast, "held");
                // what stands on him before Victorious of Impending Victory is put on: 32216 held and the state
                std::string const before = U(uint32(Kept(st, kLast, "heldBefore"))) +
                                           U(uint32(Kept(st, kLast, "stateBefore")));
                // the last step's read: the aura put by call and the state it gives
                std::string const given = U(uint32(Kept(st, kLast, "impending"))) + U(uint32(Kept(st, kLast, "state")));
                // the step after: the aura taken off by call and the state it gave
                std::string const removed = U(uint32(Kept(st, kRemoved, "impending"))) + U(uint32(Kept(st, kRemoved, "state")));
                std::string const value = "kill=" + kill + ",cast=" + cast + ",spent=" + std::to_string(spent) +
                                          ",again=" + again + ",before=" + before + ",impending=" + given +
                                          ",removed=" + removed;
                bool const ok = kill == "11" && cast == "hit0" && spent == 0 &&
                                result == SPELL_FAILED_CASTER_AURASTATE && before == "00" && given == "11" &&
                                removed == "00";
                std::string const detail =
                    "the kill puts Victorious (32216) on him and the state with it, Victory Rush hits, clears the "
                    "state and takes Victorious off him, a second cast is refused for his aura state, Victorious of "
                    "Impending Victory (82368) gives the state back, and taking it off by call takes the state away "
                    "again";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kVictoryRush = 34428;
            static constexpr uint32 kVictorious = 32216;
            static constexpr uint32 kImpendingVictorious = 82368;
            static constexpr uint32 kSteps = 7;
            static constexpr uint32 kKill = 1;
            static constexpr uint32 kCast = 2;
            static constexpr uint32 kAgain = 3;
            static constexpr uint32 kLast = 5;
            static constexpr uint32 kRemoved = 6;
        };
    }

    void RegisterWarriorVictoriousScenarios(Runner& r)
    {
        r.Register(new WarriorVictorious());
    }
}
