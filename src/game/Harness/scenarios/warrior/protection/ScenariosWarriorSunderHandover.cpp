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
 * @file ScenariosWarriorSunderHandover.cpp
 * @brief The scenario of a second warrior's Sunder Armor over the first one's stacks (3036).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S3036 `warrior-sunder-handover`: a level 85 warrior casts the Sunder Armor debuff (58567, triggered) twice on
         * a Camel, then a second warrior casts it once; each cast's hit forced.
         *
         * `sunder=<stacks on the Camel>/<whose: first or second>`. OK at `sunder=3/second`: the second warrior takes
         * the stacks over and adds to them. BUG `sunder=1/second`.
         */
        class WarriorSunderHandover : public WarriorProofScenario
        {
        public:
            WarriorSunderHandover() : WarriorProofScenario("warrior-sunder-handover", 3036, "sunderHandover") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return WarriorPrints({
// 7386: 26 fields, fnv fbd68618
{ 7386, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 58567 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58567: 72 fields, fnv d76dbc39
{ 58567, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 63 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                float const y = P0.y + kSideYards;
                Player* second = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_WARRIOR);
                if (!second)
                {
                    return;
                }
                second->SetLevel(85);
                second->InitStatsForLevel(true);

                Sunder(*p, *camel);
                Sunder(*p, *camel);
                Sunder(*second, *camel);

                SpellAuraHolder* debuff = camel->Auras().GetSpellAuraHolder(kSunder);
                if (debuff)
                {
                    m_value = "sunder=" + std::to_string(debuff->GetStackAmount()) + "/" +
                              (debuff->GetCasterGuid() == second->GetObjectGuid() ? "second" : "first");
                    m_rec.Note(m_value);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (m_value.empty())
                {
                    return "INVALID(the second warrior did not spawn or the debuff did not land)";
                }
                bool const ok = m_value == "sunder=3/second";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "a second warrior's Sunder Armor takes the stacks over and adds to them)";
            }

        private:
            static constexpr uint32 kSunder = 58567;
            static constexpr float kSideYards = 3.0f;
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kActMs = 1500;

            std::string m_value;

            /// `caster`'s debuff on `target`, its hit forced.
            void Sunder(Player& caster, Unit& target)
            {
                DropForced();
                Force(caster, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                caster.CastSpell(&target, kSunder, true);
                DropForced();
            }
        };
    }

    void RegisterWarriorSunderHandoverScenarios(Runner& r)
    {
        r.Register(new WarriorSunderHandover());
    }
}
