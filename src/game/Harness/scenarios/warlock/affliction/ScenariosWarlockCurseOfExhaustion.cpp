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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockCurseOfExhaustion.cpp
 * @brief Curse of Exhaustion's scenario, order 1497: its talent spell, the curse row that replaces another curse, its duration and slow on a creature.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1497 `warlock-curse-of-exhaustion`: Curse of Exhaustion's talent rows (issue #925, To prove 3, "Curse of Exhaustion's
         * talent rows"). The talent is the spell itself (18223: a talent of the Affliction tab 871 at its second tier, learned
         * by call as 1315 teaches it; MOD_DECREASE_SPEED of -30 percent, a duration of 30 s, 6 percent of his base mana;
         * `spell_info.py 18223`), a Curse: the curse row of the spell tables (`StackingTables.cpp:114`) makes it replace his other
         * curse on a target but leave his Bane. On a player the engine cuts its duration to 10 s (`CurseOfExhaustion.cpp:38-50`,
         * which 1315 proves on a hostile player); a creature keeps the data's 30 s, which this scenario reads on the Camel. A
         * level 85 human warlock (3000 spell power, Precision, no talent) who knows Curse of Exhaustion, Curse of the Elements
         * (1490) and Bane of Agony (980) casts at the Camel six yards ahead (Hit Me, 100446, held from its spawn so that no
         * curse can miss), his mana set to its maximum before each cast. Each read is of his holders on the Camel right after the
         * instant cast. Steps of 2 s, each a wait whose act is named:
         *  1. at 0.3 s: Curse of the Elements; the holders read;
         *  2. at 2.3 s: his run speed rate on the Camel read, Curse of Exhaustion; the holders read, its whole duration, its
         *     effect 0 amount, the cost the engine reckons (`Spell::CalculatePowerCost`) and the base mana it is a percent of;
         *  3. at 4.3 s: the Camel's run speed rate read again (the slow is applied, 2 s on), Bane of Agony; the holders read;
         *  4. at 6.3 s: the step marks the end.
         *
         * `exhaustion`: `exhaustion=held=<after step 1>/<after 2>/<after 3>,whole=<ms>,amount=<percent>,speed=<the Camel's run speed
         * rate after over before, in thousandths>,cost=<engine's>/<6 percent of his base mana>`, the holders each a list joined by
         * +, in the order 1490, 18223, 980. OK at `held=1490/18223/18223+980,whole=30000,amount=-30,speed=700` and the two costs
         * equal: the curse replaces the Elements (one Curse per Warlock), the Bane stands beside it, the duration is the data's
         * 30 s on a creature and the run speed falls to 70 percent. The costs are a print (the claim holds no number): equal and
         * above 0. Units: ms, percent, thousandths, points of mana. The master has each kind remove the other (`held=1490/18223/980`
         * and the Bane replacing the curse): BUG.
         */
        class WarlockCurseOfExhaustion : public WarlockSpecProofScenario
        {
        public:
            WarlockCurseOfExhaustion() : WarlockSpecProofScenario("warlock-curse-of-exhaustion", 1497, "exhaustion") {}

        protected:
            std::vector<uint32> Spells() const override { return { kExhaustion, kElements, kAgony }; }
            uint32 TargetAura() const override { return kHitMe; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 18223: 26 fields, fnv 0f8f87b6
{ 18223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1490: 72 fields, fnv 4bc3085d
{ 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 980: 49 fields, fnv 1bdfccfd
{ 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            /// His holders of the Elements (bit 1), Exhaustion (bit 2) and Agony (bit 4) on the Camel.
            static int64 HeldMask(Player* p, Creature* camel)
            {
                return (camel->Auras().GetSpellAuraHolder(kElements, p->GetObjectGuid()) ? 1 : 0) | (camel->Auras().GetSpellAuraHolder(kExhaustion, p->GetObjectGuid()) ? 2 : 0) |
                       (camel->Auras().GetSpellAuraHolder(kAgony, p->GetObjectGuid()) ? 4 : 0);
            }

            /// The mask as a list of spell ids joined by +, in the order Elements, Exhaustion, Agony.
            static std::string HeldText(int64 mask)
            {
                std::vector<int64> held;
                if (mask & 1)
                {
                    held.push_back(int64(kElements));
                }
                if (mask & 2)
                {
                    held.push_back(int64(kExhaustion));
                }
                if (mask & 4)
                {
                    held.push_back(int64(kAgony));
                }
                return JoinedWith(held);
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == kEnd)
                {
                    return;
                }
                uint32 const spells[3] = { kElements, kExhaustion, kAgony };
                uint32 const spell = spells[k];
                if (k == 1 || k == 2)
                {
                    reads["speed"] = int64(std::llround(double(camel->GetSpeedRate(MOVE_RUN)) * 1000000.0));
                }
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, spell, camel, k);
                reads["held"] = HeldMask(p, camel);
                m_rec.Note("he casts " + U(spell) + ": cast " + U(uint32(reads["cast"])) + ", his holders on the Camel [" + HeldText(reads["held"]) + "]");
                if (k == 1)
                {
                    reads["whole"] = int64(HolderDuration(camel, kExhaustion));
                    reads["amount"] = AmountOf(camel, kExhaustion, p->GetObjectGuid(), EFFECT_INDEX_0);
                    SpellEntry const* info = sSpellStore.LookupEntry(kExhaustion);
                    reads["cost"] = info ? int64(Spell::CalculatePowerCost(info, p)) : -1;
                    reads["base"] = int64(p->GetCreateMana()) * 6 / 100;
                    m_rec.Note("Exhaustion on the Camel: whole " + std::to_string(reads["whole"]) + " ms, amount " + std::to_string(reads["amount"]) + ", cost " +
                               std::to_string(reads["cost"]) + " (6 percent of his base mana is " + std::to_string(reads["base"]) + ")");
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const before = Kept(st, 1, "speed"), after = Kept(st, 2, "speed");
                bool const reads = before > 0 && after > 0;
                int64 const speed = reads ? (after * 1000 + before / 2) / before : -1;
                std::string const held = HeldText(Kept(st, 0, "held")) + "/" + HeldText(Kept(st, 1, "held")) + "/" + HeldText(Kept(st, 2, "held"));
                int64 const cost = Kept(st, 1, "cost"), base = Kept(st, 1, "base");
                bool const ok = reads && Kept(st, 0, "cast") == int64(kElements) && Kept(st, 1, "cast") == int64(kExhaustion) && Kept(st, 2, "cast") == int64(kAgony) &&
                                held == "1490/18223/18223+980" && Kept(st, 1, "whole") == 30000 && Kept(st, 1, "amount") == -30 && speed == 700 &&
                                cost > 0 && cost == base;
                std::string const value = "exhaustion=held=" + held + ",whole=" + std::to_string(Kept(st, 1, "whole")) + ",amount=" + std::to_string(Kept(st, 1, "amount")) +
                                          ",speed=" + std::to_string(speed) + ",cost=" + std::to_string(cost) + "/" + std::to_string(base);
                std::string const detail =
                    "Curse of Exhaustion (" + U(kExhaustion) + ") replaces his Curse of the Elements (" + U(kElements) + ") and stands beside his Bane of Agony (" + U(kAgony) +
                    "), lasts the data's 30 s on a creature and slows it to 70 percent";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kExhaustion = 18223;        ///< the Affliction talent that is a spell: -30 percent speed, 30 s
            static constexpr uint32 kElements = 1490;
            static constexpr uint32 kAgony = 980;
            static constexpr uint32 kHitMe = 100446;            ///< +20 percent spell hit against its holder, which the Camel holds from its spawn
            static constexpr uint32 kRunMs = 2000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockCurseOfExhaustionScenarios(Runner& r)
    {
        r.Register(new WarlockCurseOfExhaustion());
    }
}
