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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockSuppression.cpp
 * @brief Suppression's scenario, order 1429: a Shadow Bolt the Camel strikes, with and without the passive's pushback
 * reduction.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1429 `warlock-suppression-pushback`: Suppression (87330: REDUCE_PUSHBACK of 70, a Demonology passive; `spell_info.py
         * 87330`) put on a level 85 human warlock by call with him as its caster (not taught), whose Shadow Bolt (686, a cast of
         * 3 s at level 85, lesson 14) is struck by the Camel six yards ahead 0.5 s into the cast, first with no passive and
         * then with it. The pushback is the SMSG_SPELL_DELAYED the server sent him for the strike, as `CastDelays` reads it.
         * His health is set as for a swing before each strike (CastStruckAt). He holds Hit Me (100446: attacker melee hit +20,
         * his dodge -10, put on him in AfterStage) so that no swing misses or is dodged: a swing that does not land makes no
         * pushback. Steps, in order:
         *  1. Shadow Bolt struck at 0.5 s (no Suppression);
         *  2. a wait whose act puts Suppression on him;
         *  3. Shadow Bolt struck at 0.5 s again.
         *
         * `suppression`: `suppression=delay=<the pushbacks of step 1 joined by +>/<of step 3>,held=<the aura's amount on him>`
         * (`none` for no pushback). OK at `delay=500/150,held=70`: the plain pushback of 500 ms (the engine's own
         * `Spell::Delayed`) is cut by 70 percent to 150 ms (the client's data: "Reduces the pushback suffered from damaging
         * attacks while casting any spell by 70%"; issue #913 lists the passive). Units: milliseconds, percent. The master
         * reads the same pushback code: the line is the same on both trees.
         */
        class WarlockSuppressionPushback : public WarlockSpecProofScenario
        {
        public:
            WarlockSuppressionPushback() : WarlockSpecProofScenario("warlock-suppression-pushback", 1429, "suppression") {}

        protected:
            std::vector<uint32> Spells() const override { return { kShadowBolt }; }
            bool TakesDamage() const override { return true; }

            void AfterStage(Player& p) override
            {
                WarlockSpecProofScenario::AfterStage(p);
                // A level 85 warlock spawns holding Suppression already (the passive, slot 64, in the spawn state of the box run): the
                // first strike read 150 ms and the put made a second holder (his reduction read 140). Taken off here, so that step 1
                // is the plain pushback and the put at step 2 the only holder.
                p.Auras().RemoveAurasDueToSpell(kSuppression);
                m_rec.Note("Suppression (" + U(kSuppression) + ") taken off him by call: " + (p.Auras().HasAura(kSuppression) ? "still held" : "not held") +
                           ", his pushback reduction " + std::to_string(int64(p.Auras().GetTotalAuraModifier(SPELL_AURA_REDUCE_PUSHBACK))));
                PutAura(&p, kHitMe);
                m_rec.Note("Hit Me (" + U(kHitMe) + ") put on him by call, so that the Camel's swing cannot miss or be dodged: " + (p.Auras().HasAura(kHitMe) ? "held" : "not held"));
            }

            std::vector<Step> Steps() const override
            {
                return { CastStruckAt(kShadowBolt, kSwingAtMs), Wait(kWaitMs), CastStruckAt(kShadowBolt, kSwingAtMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 100446: 72 fields, fnv d831e1e8
                    { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 87330: 26 fields, fnv b52cb555
                    { 87330, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 149 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 38 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || k != kPut)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                PutAura(p, kSuppression, p);
                reads["held"] = int64(p->Auras().GetTotalAuraModifier(SPELL_AURA_REDUCE_PUSHBACK));
                m_rec.Note("Suppression (" + U(kSuppression) + ") put on him by call: " + HolderOf(p, kSuppression) + ", his pushback reduction " + std::to_string(reads["held"]));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps || st.seen.size() != kSteps)
                {
                    return "BUG(the steps did not run)";
                }
                std::vector<uint32> const plain = CastDelays(kPlain);
                std::vector<uint32> const with = CastDelays(kWith);
                auto joined = [](std::vector<uint32> const& delays)
                {
                    std::string out;
                    for (size_t i = 0; i < delays.size(); ++i)
                    {
                        out += (i ? "+" : "") + std::to_string(delays[i]);
                    }
                    return out.empty() ? std::string("none") : out;
                };
                int64 const held = Kept(st, kPut, "held");
                bool const cast = CastTime(kPlain) > 0 && CastTime(kWith) > 0;
                bool const ok = cast && joined(plain) == "500" && joined(with) == "150" && held == 70;
                std::string const value = "suppression=delay=" + joined(plain) + "/" + joined(with) + ",held=" + std::to_string(held);
                std::string const detail =
                    "a Shadow Bolt (" + U(kShadowBolt) + ") the Camel strikes is pushed back 500 ms, and 150 ms with Suppression (" + U(kSuppression) + "), which cuts the pushback by 70 percent";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kSuppression = 87330;
            static constexpr uint32 kHitMe = 100446;            ///< attacker melee hit +20 and dodge -10 on its holder
            static constexpr uint32 kSwingAtMs = 500;
            static constexpr uint32 kWaitMs = 500;
            static constexpr uint32 kPlain = 0;
            static constexpr uint32 kPut = 1;
            static constexpr uint32 kWith = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockSuppressionScenarios(Runner& r)
    {
        r.Register(new WarlockSuppressionPushback());
    }
}
