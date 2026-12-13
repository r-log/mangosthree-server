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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorBearRage.cpp
 * @brief The scenario of the rage a bear-form druid's white swings pay (1807).
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints of what the scenario stages, as prints.py writes them from the client data: Bear Form (5487),
        /// and the Eclipse mastery driver (79577) every druid holds with the two spells it triggers (48517, 48518) and theirs (93430, 93431).
        std::vector<SpellPrint> const& BearRagePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
            // 5487: 72 fields, fnv 0ad8ba6e
            { 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            // 79577: 49 fields, fnv 18a81964
            { 79577, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 328 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectTriggerSpell", 48517 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 328 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.EffectTriggerSpell", 48518 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            // 48517: 49 fields, fnv a8458ac4
            { 48517, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93430 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            // 48518: 49 fields, fnv ebe63150
            { 48518, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93431 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            // 93430: 26 fields, fnv ba87eed9
            { 93430, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            // 93431: 26 fields, fnv ba87eed9
            { 93431, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1807 `warrior-bear-rage`: a level 85 night elf druid (the human race cannot be a druid: StagedRace) in Bear Form
         * (5487, put on him by a triggered self-cast), and a Camel three yards ahead of him. Rage is engine-wide: it is a
         * warrior's and a bear's alike (Unit::ModifyPower of the rage power type), and the form sets his base attack time to
         * its own (SpellShapeshiftForm.dbc's combat round time, 2.5 s). His white swing is made by call at the engine's own
         * function (Unit::AttackerStateUpdate), his rage set to 0 before and read right after, a forced hit and then a forced
         * crit.
         *
         * `bear`: `form=<his form>,base=<his base attack time>,hit=<rage after the hit>,crit=<rage after the crit>`. OK at
         * `form=bear,base=2500,hit=162,crit=162` (6.5 rage a second of 2.5 s, 162.5 in tenths; the same on a crit; no Anger
         * Management; a value may read 163, the half unit of the sniff's fit). On the master the swing pays by its damage and
         * the level, the crit doubled (BUG).
         */
        class WarriorBearRage : public StagedCasterScenario
        {
        public:
            WarriorBearRage() : StagedCasterScenario("warrior-bear-rage", 1807, "bearrage", CLASS_DRUID) {}

            /// The seam set and the store emptied, then the stage.
            void Prepare() override
            {
                ForcedOutcomes::Install();
                StagedCasterScenario::Prepare();
            }

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<uint32> Spells() const override { return { kBearForm }; }

            float TargetDistance() const override { return 3.0f; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return BearRagePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || k >= st.seen.size())
                {
                    return;
                }
                st.seen[k].reads[atRead ? "read" : "ran"] = 1;
                if (atRead || k != kActStep || !p || !camel)
                {
                    return;
                }
                m_ran = true;
                p->CastSpell(p, kBearForm, true);
                m_form = p->GetShapeshiftForm();
                m_powerRage = p->GetPowerType() == POWER_RAGE;
                m_base = p->GetAttackTime(BASE_ATTACK);
                m_hit = Swing(p, camel, Combat::ForcedOutcome::Hit);
                m_crit = Swing(p, camel, Combat::ForcedOutcome::Crit);
                m_rec.Note("his form " + std::to_string(uint32(m_form)) + ", his base attack time " + std::to_string(m_base) + " ms");
            }

            std::string Own(St const& st) const override
            {
                ForcedOutcomes::Remove();
                if (st.steps.size() != kSteps || !m_ran || !Ran(st))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const value = std::string("form=") + (m_form == FORM_BEAR ? "bear" : "form" + U(uint32(m_form))) + ",base=" +
                                          std::to_string(m_base) + ",hit=" + std::to_string(m_hit) + ",crit=" + std::to_string(m_crit);
                bool const ok = m_form == FORM_BEAR && m_powerRage && m_base == 2500 && (m_hit == 162 || m_hit == 163) &&
                                (m_crit == 162 || m_crit == 163);
                std::string const detail =
                    std::string("6.5 rage a second of the form's 2.5 s, the same on a crit, no Anger Management; his power type ") +
                    (m_powerRage ? "rage" : "not rage");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// His rage set to 0, then a white swing of his main hand at `camel` with `forced` armed; his rage after it.
            uint32 Swing(Player* p, Creature* camel, Combat::ForcedOutcome forced)
            {
                ForcedOutcomes::DropArmed();
                camel->SetHealth(camel->GetMaxHealth());
                p->SetPower(POWER_RAGE, 0);
                ForcedOutcomes::Arm(p->GetObjectGuid(), Combat::ForcedRoll::WhiteSwing, forced);
                p->AttackerStateUpdate(camel, BASE_ATTACK);
                p->AttackStop();    // the swing's damage started his own attack, which would swing again on the next tick
                uint32 const rage = p->GetPower(POWER_RAGE);
                ForcedOutcomes::DropArmed();
                return rage;
            }

            /// Whether every step ran and was read.
            static bool Ran(St const& st)
            {
                for (size_t k = 0; k < st.seen.size(); ++k)
                {
                    std::map<std::string, int64>::const_iterator ran = st.seen[k].reads.find("ran");
                    std::map<std::string, int64>::const_iterator read = st.seen[k].reads.find("read");
                    if (ran == st.seen[k].reads.end() || read == st.seen[k].reads.end() || ran->second != 1 || read->second != 1)
                    {
                        return false;
                    }
                }
                return true;
            }

            static constexpr uint32 kBearForm = 5487;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            bool m_ran = false;
            bool m_powerRage = false;
            ShapeshiftForm m_form = FORM_NONE;
            uint32 m_base = 0;
            uint32 m_hit = 0;
            uint32 m_crit = 0;
        };
    }

    void RegisterWarriorBearRageScenarios(Runner& r)
    {
        r.Register(new WarriorBearRage());
    }
}
