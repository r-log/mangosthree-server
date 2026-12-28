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
#include "social/groups/Group.h"

#include <map>
#include <memory>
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
         * Fire (588), Power Word: Fortitude (21562) and Shadowform (15473) at himself and switches to the second
         * (Player::ActivateSpec, as Activate Specialization does). He is in a group of his own (linked to an in-memory
         * Group by Player::SetGroup, with no group row), so 21562 puts the raid buff 79105 on him, not the single
         * 79104; he leaves it after the switch is read. Retail 4.3.4 (build 15595) takes all of them off him,
         * Shadowform with its look (107903, or 107904 with its glyph).
         *
         * `specBuffs`: `before=<588>/<79105>/<15473>/<look>,after=<588>/<79105>/<15473>/<look>`, each 1 when held, else
         * 0, read right before and right after the switch. OK when the line is `before=1/1/1/1,after=0/0/0/0`; before
         * the change the switch left all of them (`after=1/1/1/1`).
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
            void AfterStage(Player& p) override
            {
                p.UpdateSpecCount(2);
                m_group.reset(new Group());
                p.SetGroup(m_group.get(), 0);
            }

            std::vector<Step> Steps() const override
            {
                return { SelfAura(kInnerFire, kStepMs), SelfAura(kFortitude, kStepMs), SelfAura(kShadowform, kStepMs),
                         Wait(kStepMs) };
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
                if (k != kSwitchStep)
                {
                    return;
                }
                if (atRead)
                {
                    if (m_group && p->GetGroup() == m_group.get())
                    {
                        p->SetGroup(NULL);
                        m_group.reset();
                    }
                    return;
                }
                Seen& seen = st.seen[k];
                seen.reads["before"] = Held(*p);
                p->ActivateSpec(1);
                seen.reads["after"] = Held(*p);
                m_rec.Note("his specialization switched to the second");
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() <= kSwitchStep || !st.seen[kSwitchStep].reads.count("after"))
                {
                    return "BUG(steps not run)";
                }
                std::map<std::string, int64> const& reads = st.seen[kSwitchStep].reads;
                std::string const line = "before=" + Spelled(reads.at("before")) +
                                         ",after=" + Spelled(reads.at("after"));
                bool const ok = line == "before=1/1/1/1,after=0/0/0/0";
                return line + (ok ? "(OK: " : "(BUG: ") +
                       "wanted before=1/1/1/1,after=0/0/0/0: the switch takes his own " +
                       U(kInnerFire) + ", " + U(kFortitudeBuff) + " and " + U(kShadowform) + " with its look)";
            }

        private:
            static constexpr uint32 kInnerFire = 588;
            static constexpr uint32 kFortitude = 21562;
            static constexpr uint32 kFortitudeBuff = 79105;
            static constexpr uint32 kShadowform = 15473;
            static constexpr uint32 kShadowformLook = 107903;
            static constexpr uint32 kShadowformGlyphedLook = 107904;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kSwitchStep = 3;

            std::unique_ptr<Group> m_group;     ///< the group of one he is linked to; never stored

            /// 588, 79105, 15473 and the look, a bit each from the highest, set when `p` holds it.
            static int64 Held(Player const& p)
            {
                bool const look = p.Auras().HasAura(kShadowformLook) || p.Auras().HasAura(kShadowformGlyphedLook);
                return (p.Auras().HasAura(kInnerFire) ? 8 : 0) + (p.Auras().HasAura(kFortitudeBuff) ? 4 : 0) +
                       (p.Auras().HasAura(kShadowform) ? 2 : 0) + (look ? 1 : 0);
            }

            /// Held()'s bits as the line spells them.
            static std::string Spelled(int64 held)
            {
                std::string out;
                for (int64 bit : { 8, 4, 2, 1 })
                {
                    out += (out.empty() ? "" : "/") + std::string(held & bit ? "1" : "0");
                }
                return out;
            }
        };
    }

    void RegisterPriestSpecSwitchScenarios(Runner& r)
    {
        r.Register(new PriestSpecSwitchBuffs());
    }
}
