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


#include "Harness/StagedCasterScenario.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestSpecSwitch.cpp
 * @brief The priest's own class buffs at a specialization switch, order 3005.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3005 `priest-spec-switch-buffs`: a level 85 human priest with two specializations, no talent, casts Inner
         * Fire (588) and Power Word: Fortitude (21562, which puts 79105 on him) at himself and switches to the second
         * (Player::ActivateSpec, as Activate Specialization does). Retail 4.3.4 (build 15595) takes both off him.
         *
         * `specBuffs`: `before=<588 held>/<79105 held>,after=<588 held>/<79105 held>`, each 1 or 0, read right before
         * and right after the switch. OK when the line is `before=1/1,after=0/0`; before the change the switch left
         * both
         * (`after=1/1`).
         */
        class PriestSpecSwitchBuffs : public StagedCasterScenario
        {
        public:
            PriestSpecSwitchBuffs() : StagedCasterScenario("priest-spec-switch-buffs", 3005, "specBuffs",
                CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kInnerFire, kFortitude }; }
            void AfterStage(Player& p) override { p.UpdateSpecCount(2); }

            std::vector<Step> Steps() const override
            {
                return { SelfAura(kInnerFire, kStepMs), SelfAura(kFortitude, kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    { 588, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 13 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    { 79105, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (atRead || k != kSwitchStep)
                {
                    return;
                }
                Seen& seen = st.seen[k];
                seen.reads["innerBefore"] = p->Auras().HasAura(kInnerFire) ? 1 : 0;
                seen.reads["fortitudeBefore"] = p->Auras().HasAura(kFortitudeBuff) ? 1 : 0;
                p->ActivateSpec(1);
                seen.reads["innerAfter"] = p->Auras().HasAura(kInnerFire) ? 1 : 0;
                seen.reads["fortitudeAfter"] = p->Auras().HasAura(kFortitudeBuff) ? 1 : 0;
                m_rec.Note("his specialization switched to the second");
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() <= kSwitchStep)
                {
                    return "BUG(steps not run)";
                }
                auto read = [&st](char const* name)
                {
                    auto const found = st.seen[kSwitchStep].reads.find(name);
                    return found == st.seen[kSwitchStep].reads.end() ? std::string("-") : std::to_string(found->second);
                };
                std::string const line = "before=" + read("innerBefore") + "/" + read("fortitudeBefore") + ",after=" +
                                         read("innerAfter") + "/" + read("fortitudeAfter");
                bool const ok = line == "before=1/1,after=0/0";
                return line + (ok ? "(OK: " : "(BUG: ") + "wanted before=1/1,after=0/0: the switch takes his own " +
                       U(kInnerFire) + " and " + U(kFortitudeBuff) + ")";
            }

        private:
            static constexpr uint32 kInnerFire = 588;
            static constexpr uint32 kFortitude = 21562;
            static constexpr uint32 kFortitudeBuff = 79105;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kSwitchStep = 2;
        };
    }

    void RegisterPriestSpecSwitchScenarios(Runner& r)
    {
        r.Register(new PriestSpecSwitchBuffs());
    }
}
