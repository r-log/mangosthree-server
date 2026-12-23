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
 * @file ScenariosWarriorRetaliation.cpp
 * @brief The scenario of Retaliation's counterattack (1852).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Retaliation (20230), its counterattack (20240), the spell the master casts instead
        /// (22858) and Disciplines Excluded (98836), as prints.py writes them from the client data; the base prints
        /// (the stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& RetaliationPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 20230: 26 fields, fnv 33087cbd
{ 20230, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20240: 26 fields, fnv 7bac6bf5
{ 20240, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 22858: 26 fields, fnv 7bac6bf5
{ 22858, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98836: 26 fields, fnv ba87eed9
{ 98836, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1852 `warrior-retaliation`: a level 85 human warrior in Battle Stance, taught Retaliation (20230), with a Camel
         * three yards ahead of him. He casts Retaliation (cooldown taken off by call), a hit forced for his counterattack and
         * for the Camel's swing in each of the next four steps:
         *  - three swings of the Camel at him from the front, each a forced plain hit (the Camel stands ahead of him);
         *  - a fourth with his back to the Camel (his facing turned half a circle by call), the same forced hit.
         * The client's text of 20230 reads "Instantly counterattack any enemy that strikes you in melee ... Melee attacks made
         * from behind cannot be counterattacked. A maximum of 20 attacks will cause retaliation"; the retail 4.3.4 sniff (build
         * 15595, 2012-05-28) shows 20240 cast four times with 13 damage lines and 22858 never, and the charges falling from 20
         * to 15. Each swing's damage logs of 20240 and of 22858 are counted in its step's windows.
         *
         * `retaliation`: `front=<20240 logs>/<22858 logs>,behind=<20240>/<22858>,swings=<20240 logs of each swing>,
         * charges=<charges left>`. OK at `front=3/0,behind=0/0,swings=1/1/1/0,charges=17`: three counterattacks with 20240, none
         * with 22858, none from behind, and the aura's charge spent only by the three. The master casts 22858 (front=0/3): BUG.
         */
        class WarriorRetaliation : public WarriorProofScenario
        {
        public:
            WarriorRetaliation() : WarriorProofScenario("warrior-retaliation", 1852, "retaliation") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kRetaliation }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kPrep] = Wait(kShortMs);
                steps[kCast] = Wait(kStepMs);
                steps[kFront1] = Wait(kStepMs);
                steps[kFront2] = Wait(kStepMs);
                steps[kFront3] = Wait(kStepMs);
                steps[kBehind] = Wait(kStepMs);
                steps[kEnd] = Wait(kShortMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return RetaliationPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == kCast)
                    {
                        p->Casting().RemoveSpellCooldown(kRetaliation, true);
                        reads["cast"] = int64(CastAsHandler(p, kRetaliation, p, uint8(k + 1)));
                        m_rec.Note("his Retaliation cast: spell " + U(uint32(reads["cast"])));
                    }
                    else if (k >= kFront1 && k <= kBehind)
                    {
                        if (k == kBehind)
                        {
                            p->Place().Face(float(M_PI));
                            m_rec.Note("his back turned to the Camel by call, his facing half a circle round");
                        }
                        reads["front"] = p->Where().HasInArc(camel->Where(), float(M_PI)) ? 1 : 0;
                        Swing(*p, camel);
                    }
                    return;
                }
                SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kRetaliation);
                reads["held"] = holder ? 1 : 0;
                reads["charges"] = holder ? int64(holder->GetAuraCharges()) : -1;
                m_rec.Note("step " + U(k) + ": Retaliation held " + U(uint32(reads["held"])) + ", the Camel in front of him " +
                           U(uint32(std::max<int64>(Kept(st, k, "front"), 0))));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                uint32 const swing[4] = { kFront1, kFront2, kFront3, kBehind };
                uint32 counter = 0;
                uint32 other = 0;
                uint32 behindCounter = 0;
                uint32 behindOther = 0;
                std::string swings;
                for (uint32 i = 0; i < 4; ++i)
                {
                    uint32 const mine = Count(swing[i], kStrike);
                    uint32 const old = Count(swing[i], kOldStrike);
                    swings += (i ? "/" : "") + U(mine);
                    if (i < 3)
                    {
                        counter += mine;
                        other += old;
                    }
                    else
                    {
                        behindCounter = mine;
                        behindOther = old;
                    }
                }
                int64 const charges = Kept(st, kBehind, "charges");
                std::string const value = "front=" + U(counter) + "/" + U(other) + ",behind=" + U(behindCounter) + "/" + U(behindOther) +
                                          ",swings=" + swings + ",charges=" + std::to_string(charges);
                bool const staged = Kept(st, kCast, "cast") == int64(kRetaliation) && Kept(st, kFront1, "front") == 1 &&
                                    Kept(st, kFront2, "front") == 1 && Kept(st, kFront3, "front") == 1 && Kept(st, kBehind, "front") == 0;
                bool const ok = staged && value == "front=3/0,behind=0/0,swings=1/1/1/0,charges=17";
                std::string const detail =
                    "Retaliation (20230) counterattacks a melee attacker in front of him with 20240 and none from behind, each counterattack "
                    "spending one of its 20 charges (the retail 4.3.4 sniff, build 15595, shows 20240 and never 22858); the master casts "
                    "22858";
                if (!staged)
                {
                    return "INVALID(the Retaliation cast or the facing of a swing was not as staged: " + value + ")";
                }
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPrep, kCast, kFront1, kFront2, kFront3, kBehind, kEnd,
                kSteps
            };

            static constexpr uint32 kRetaliation = 20230;
            static constexpr uint32 kStrike = 20240;
            static constexpr uint32 kOldStrike = 22858;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            /// The Camel's swing at him, a forced plain hit, with a plain hit forced for what he answers it with; his own
            /// attack stopped after it.
            static void Swing(Player& p, Creature* camel)
            {
                ForceCleanHit(p);
                Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                camel->Combat().AttackerStateUpdate(&p);
                p.Combat().AttackStop();
            }

            /// The damage logs of `spell` he dealt in step k's windows.
            uint32 Count(uint32 k, uint32 spell) const
            {
                return uint32(HitAmounts(k, spell).size());
            }
        };
    }

    void RegisterWarriorRetaliationScenarios(Runner& r)
    {
        r.Register(new WarriorRetaliation());
    }
}
