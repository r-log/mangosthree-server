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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidMoonkinAura.cpp
 * @brief Moonkin Aura (2373): the raid's 5% spell haste of a Moonkin, once beside a Shadowform priest's.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2373 `druid-moonkin-aura`: a level 85 night elf druid with Moonkin Form taught, a druid and a priest in his
         * group. Four steps: he enters Moonkin Form; the priest casts Mind Quickening (49868, Shadowform's raid aura)
         * on herself; he leaves the form; the priest's aura ends. `self`, `friend`: whether he and the other druid hold
         * Moonkin Aura (24907) in the form, `left` whether either does out of it. `haste`, `beside`, `after`, `gone`:
         * the spell haste his cast speed field holds at each step, in percent.
         *
         * OK at `self=yes,friend=yes,haste=5,beside=5,left=no,after=5,gone=0`: the Moonkin gives himself and his group
         * 5%, the two sources count once, and the priest's still counts when his goes.
         */
        class DruidMoonkinAura : public DruidProofScenario
        {
        public:
            DruidMoonkinAura() : DruidProofScenario("druid-moonkin-aura", 2373, "moonkinAura") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kMoonkin }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs),
                         WaitRead(kStepMs, kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 24858: 49 fields, fnv 3dcc313a
{ 24858, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24905: 72 fields, fnv 16ff8bb9
{ 24905, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectMiscValue_1", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 72 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 24907: 26 fields, fnv f53b5ad7
{ 24907, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49868: 26 fields, fnv f53b5ad7
{ 49868, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                if (!atRead)
                {
                    Act(k, *p);
                    return;
                }
                Player* const mate = sPlayerRegistry.Find(m_druid);
                if (k == 0)
                {
                    m_self = Holds(p, kAura) == 1;
                    m_friend = Holds(mate, kAura) == 1;
                    m_haste = Haste(*p);
                }
                else if (k == 1)
                {
                    m_beside = Haste(*p);
                    m_staged = Holds(p, kMindQuickening) == 1 && m_staged;
                }
                else if (k == 2)
                {
                    m_left = Holds(p, kAura) == 1 || Holds(mate, kAura) == 1;
                    m_after = Haste(*p);
                }
                else if (k == 3)
                {
                    m_gone = Haste(*p);
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 4))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a friend was not spawned, Moonkin Form did not hold or the priest's aura did not "
                           "reach him)";
                }
                std::string const value = std::string("self=") + Word(m_self) + ",friend=" + Word(m_friend) +
                    ",haste=" + m_haste + ",beside=" + m_beside + ",left=" + Word(m_left) + ",after=" + m_after +
                    ",gone=" + m_gone;
                bool const ok = value == "self=yes,friend=yes,haste=5,beside=5,left=no,after=5,gone=0";
                return value + (ok ? "(OK: " : "(BUG: ") + "a Moonkin gives his group 5% spell haste, once)";
            }

        private:
            static constexpr uint32 kAura = 24907;
            static constexpr uint32 kMindQuickening = 49868;
            static constexpr uint32 kStepMs = 3000;
            static constexpr uint32 kReadMs = 2000;

            /// The act of step k.
            void Act(uint32 k, Player& p)
            {
                if (k == 0)
                {
                    Player* const mate = FriendCaster(CLASS_DRUID);
                    Player* const priest = FriendCaster(CLASS_PRIEST);
                    m_druid = mate ? mate->GetObjectGuid() : ObjectGuid();
                    m_priest = priest ? priest->GetObjectGuid() : ObjectGuid();
                    m_unhasted = p.GetFloatValue(UNIT_MOD_CAST_SPEED);
                    m_staged = mate && priest && EnterForm(p, kMoonkin) && m_staged;
                }
                else if (k == 1 || k == 3)
                {
                    Player* const priest = sPlayerRegistry.Find(m_priest);
                    if (!priest)
                    {
                        m_staged = false;
                    }
                    else if (k == 1)
                    {
                        priest->CastSpell(priest, kMindQuickening, true);
                        m_staged = priest->Auras().HasAura(kMindQuickening) && m_staged;
                    }
                    else
                    {
                        priest->Auras().RemoveAurasDueToSpell(kMindQuickening);
                    }
                }
                else if (k == 2)
                {
                    CancelForm(p);
                }
            }

            /// The spell haste his cast speed field holds over the one he staged with, in percent, to the nearest.
            std::string Haste(Player const& p) const
            {
                float const now = p.GetFloatValue(UNIT_MOD_CAST_SPEED);
                return std::to_string(now > 0.0f ? int32(std::floor((m_unhasted / now - 1.0f) * 100.0f + 0.5f)) : -1);
            }

            ObjectGuid m_druid;
            ObjectGuid m_priest;
            float m_unhasted = 1.0f;
            std::string m_haste;
            std::string m_beside;
            std::string m_after;
            std::string m_gone;
            bool m_self = false;
            bool m_friend = false;
            bool m_left = false;
            bool m_staged = true;
        };
    }

    void RegisterDruidMoonkinAuraScenarios(Runner& r)
    {
        r.Register(new DruidMoonkinAura());
    }
}
