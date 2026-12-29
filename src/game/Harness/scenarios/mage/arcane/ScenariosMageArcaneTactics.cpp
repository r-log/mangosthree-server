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

#include "Harness/Harness.h"
#include "Harness/StagedCasterScenario.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "social/groups/Group.h"

#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosMageArcaneTactics.cpp
 * @brief Arcane Tactics (82930) on a party member, order 3897. The mage's own share is read by 1110.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3897 `mage-arcane-tactics-party`: Arcane Tactics is an area aura of the raid, +3% damage within 100 yards. A
         * level 85 human mage with no talents and a priest of level 85 beside him in one in-memory group. Steps:
         *  0. the priest's Fireball damage of 100000 is read (UnitCombat::SpellDamageBonusDone);
         *  1. the mage learns Arcane Tactics through Player::learnSpell;
         *  2. a wait, in which the area aura reaches the group; the priest's damage is read again.
         * `tacticsParty`: `held=<1 when the priest holds 82930>,dealt=<his damage in thousandths of the first read>`.
         * OK at `held=1,dealt=1030`.
         */
        class MageArcaneTacticsParty : public MageProcScenario
        {
        public:
            MageArcaneTacticsParty() : MageProcScenario("mage-arcane-tactics-party", 3897, "tacticsParty") {}

            void Prepare() override
            {
                m_party.reset();
                m_friend = ObjectGuid();
                m_before = 0;
                MageProcScenario::Prepare();
            }

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> SpellsLearnedLater() const override { return { kArcaneTactics }; }
            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) }; }

            void AfterStage(Player& p) override
            {
                float const y = P0.y + 3.0f;
                Player* mate = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST);
                if (!mate)
                {
                    m_rec.Note("the friend did not spawn");
                    return;
                }
                mate->SetLevel(85);
                mate->InitStatsForLevel(true);
                m_party.reset(new Group());
                p.SetGroup(m_party.get(), 0);
                mate->SetGroup(m_party.get(), 0);
                m_friend = mate->GetObjectGuid();
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // the mage's own passives that can proc, and what they trigger
                    // 71761: 26 fields, fnv 6b2bec1a
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71757: 26 fields, fnv 73f2d232
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79684: 26 fields, fnv 8068d7f8
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79683: 26 fields, fnv 0d0f7f9c
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 82930: 26 fields, fnv c5010f59
                    { 82930, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 133: 26 fields, fnv 81dba6e7
                    { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                SpellEntry const* fireball = sSpellStore.LookupEntry(133);
                if (!mate || !fireball)
                {
                    return;
                }
                if (k == 1 && !atRead)
                {
                    p->learnSpell(kArcaneTactics, false);
                    return;
                }
                if (!atRead)
                {
                    return;
                }
                uint32 const dealt = mate->Combat().SpellDamageBonusDone(target, fireball, 100000, SPELL_DIRECT_DAMAGE);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    m_before = dealt;
                }
                else if (k == 2)
                {
                    reads["held"] = mate->Auras().HasAura(kArcaneTactics) ? 1 : 0;
                    reads["dealt"] = m_before ? int64(std::lround(double(dealt) * 1000.0 / double(m_before))) : -1;
                    // the group ends before the players are taken out of the world
                    mate->SetGroup(NULL);
                    p->SetGroup(NULL);
                    m_party.reset();
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 3 || !st.seen[2].reads.count("dealt"))
                {
                    return "BUG(step not run)";
                }
                std::map<std::string, int64> const& reads = st.seen[2].reads;
                std::string const value = "held=" + std::to_string(reads.at("held")) + ",dealt=" +
                                          std::to_string(reads.at("dealt"));
                return value + (value == "held=1,dealt=1030" ? "(OK: " : "(BUG: ") +
                       "a party member holds Arcane Tactics and deals 3% more damage)";
            }

        private:
            static constexpr uint32 kArcaneTactics = 82930;
            static constexpr uint32 kStepMs = 2000;

            std::unique_ptr<Group> m_party;
            ObjectGuid m_friend;
            uint32 m_before = 0;
        };
    }

    void RegisterMageArcaneTacticsScenarios(Runner& r)
    {
        r.Register(new MageArcaneTacticsParty());
    }
}
