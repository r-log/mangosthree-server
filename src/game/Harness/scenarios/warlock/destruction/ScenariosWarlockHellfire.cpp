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
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockHellfire.cpp
 * @brief Hellfire's scenario: the hit each second on an enemy within ten yards of the warlock, none on one outside them,
 * and the damage over time on the warlock himself. Order 1376.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1376 `warlock-hellfire`: Hellfire (1949: a channel of 15,000 ms whose first effect triggers 5857 every 1,000 ms,
         * a hit of Fire damage at the enemies within the 10 yards of SpellRadius 13 about the caster, and whose second effect
         * is a damage over time on the caster, every 1,000 ms) channelled by a level 85 Destruction warlock who is taught
         * it, with Camel A six yards ahead and Camel C fourteen yards ahead, outside the ten yards. His mana is set to its
         * maximum before the cast. A channel is cast at the next update, so it is judged at its read. Steps, each a wait
         * whose act is named:
         *  1. at 0.3 s: Hellfire at himself; the step lasts 3.5 s, which holds the ticks at about 1.1, 2.1 and 3.1 s after
         *     the act;
         *  2. at 3.8 s: the channel ended by call (UnitCasting::InterruptSpell), so that no fourth tick falls; the step marks the
         *     end.
         *
         * `hellfire`: `hellfire=hits=<damage logs of 5857 in step 1's windows>,self=<ticks of 1949 on him in them>`. OK at
         * `hits=3,self=3`: three ticks each hit the one Camel in the ten yards (the text: "$5857s1 Fire damage to all nearby
         * enemies every $1949t2 sec"; C, fourteen yards out, takes none: with it the count would be six) and the channel's own
         * damage over time on the caster ticks as often (the text: "$1949s2 Fire damage to himself"). The master reads the
         * same rows (this wave changes no engine code): the line proves the channel on both trees.
         */
        class WarlockHellfire : public WarlockProofScenario
        {
        public:
            WarlockHellfire() : WarlockProofScenario("warlock-hellfire", 1376, "hellfire") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHellfire }; }
            bool TakesDamage() const override { return true; }

            /// Camel C eight yards beyond A, fourteen from him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { kBeyondYards, 0.0f } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kChannelMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({}), Extra());
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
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
                if (k == 0)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kHellfire, p, uint8(k + 1)));
                    m_rec.Note("he casts Hellfire at himself: cast " + U(uint32(reads["cast"])));
                    return;
                }
                p->Casting().InterruptSpell(CURRENT_CHANNELED_SPELL);
                m_rec.Note("his Hellfire ended by call");
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, 0, "cast") == int64(kHellfire);
                size_t const hits = HitAmounts(0, kHellfireHit).size();
                size_t const self = TickAmounts(0, kHellfire).size();
                bool const ok = ran && hits == 3 && self == 3;
                std::string const value = "hellfire=hits=" + U(uint32(hits)) + ",self=" + U(uint32(self));
                std::string const detail =
                    "three ticks of Hellfire (" + U(kHellfire) + ") hit the Camel inside its ten yards with " + U(kHellfireHit) + ", none the Camel fourteen yards out, "
                    "and its own damage over time on the caster ticks three times";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHellfire = 1949;
            static constexpr uint32 kHellfireHit = 5857;        ///< the tick the channel triggers: Fire damage at the enemies within 10 yards
            static constexpr float kBeyondYards = 8.0f;
            static constexpr uint32 kChannelMs = 3500;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 1949: 49 fields, fnv 4cf4460f
                    { 1949, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5857 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1036160860 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 5857: 26 fields, fnv 0bdae182
                    { 5857, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1036160860 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockHellfireScenarios(Runner& r)
    {
        r.Register(new WarlockHellfire());
    }
}
