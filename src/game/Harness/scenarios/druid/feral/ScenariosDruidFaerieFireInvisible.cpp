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
#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidFaerieFireInvisible.cpp
 * @brief Faerie Fire's debuff (91565) on an invisible player (3579).
 */

namespace Harness
{
    namespace
    {
        /**
         * S3579 `druid-faerie-fire-invisible`: a level 85 druid and a second level 85 player, both in free-for-all PvP.
         * One step, by call: Invisibility (32612) is put on the other, then the druid's Faerie Fire debuff (91565) is
         * cast at him, triggered.
         *
         * `faerieinvisible=held=<32612 before>/<after>,debuff=<91565 after>`. OK at `held=1/0,debuff=1`; BUG at
         * `held=1/1`.
         */
        class DruidFaerieFireInvisible : public StagedCasterScenario
        {
        public:
            DruidFaerieFireInvisible()
                : StagedCasterScenario("druid-faerie-fire-invisible", 3579, "faerieFire", CLASS_DRUID) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            void AfterStage(Player& p) override
            {
                m_other = ObjectGuid();
                float const x = P0.x + TargetDistance();
                float const y = P0.y + 6.0f;
                Player* other = SpawnPlayer(x, y, Ground(x, y, P0.z), 3.14159f);
                if (!other)
                {
                    m_rec.Note("the second player did not spawn");
                    return;
                }
                StagePlan plan;
                plan.level = 85;
                bool const staged = StagePlayer(*other, plan);
                m_other = other->GetObjectGuid();
                p.SetFFAPvP(true);
                other->SetFFAPvP(true);
                m_rec.Note(std::string("the second player ") + (staged ? "staged" : "not staged"));
            }

            std::vector<Step> Steps() const override { return { Wait(1500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
                    // 91565: 49 fields, fnv f0db3011
                    { 91565, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 32612: 72 fields, fnv c904b48b
                    { 32612, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 18 }, { "eff1.EffectBasePoints", 340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 335 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                Player* const other = sPlayerRegistry.Find(m_other);
                if (atRead || k != 0 || !other)
                {
                    return;
                }
                PutAura(other, 32612, other);
                m_before = other->Auras().HasAura(32612) ? 1 : 0;
                p->CastSpell(other, 91565, true);
                m_after = other->Auras().HasAura(32612) ? 1 : 0;
                m_debuff = other->Auras().HasAura(91565) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                std::string const value = "faerieinvisible=held=" + std::to_string(m_before) + "/" +
                                          std::to_string(m_after) + ",debuff=" + std::to_string(m_debuff);
                bool const ok = st.steps.size() == 1 && m_before == 1 && m_after == 0 && m_debuff == 1;
                return value + (ok ? "(OK: " : "(BUG: ") + "Faerie Fire takes a player out of invisibility)";
            }

        private:
            ObjectGuid m_other;
            int m_before = 0;
            int m_after = 0;
            int m_debuff = 0;
        };
    }

    void RegisterDruidFaerieFireInvisibleScenarios(Runner& r)
    {
        r.Register(new DruidFaerieFireInvisible());
    }
}
