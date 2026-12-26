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
#include "data/dbc/DBCStructure.h"
#include "spells/SpellModMgr.h"
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidNaturesBounty.cpp
 * @brief Nature's Bounty: Nourish's cast time with Rejuvenation on three units (2553).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2553 `druid-natures-bounty`: a level 85 Restoration druid with Nature's Bounty rank 3 (17076) casts
         * Rejuvenation (774, triggered) on himself and on a friend, then on a player outside his group, and that one is
         * then taken off. Nourish's cast time is read after each.
         *
         * `two=<ms>,three=<ms>,less=<ms>`. OK at `two=3000,three=2100,less=3000`: 30 percent faster while three living
         * units hold his Rejuvenation. BUG `two=3000,three=3000,less=3000`.
         */
        class DruidNaturesBounty : public DruidProofScenario
        {
        public:
            DruidNaturesBounty() : DruidProofScenario("druid-natures-bounty", 2553, "druidNaturesBounty") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kBounty3 });
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50464: 26 fields, fnv d4969df0
{ 50464, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", -1 }, { "eff0.EffectBonusCoefficient", 1049112871 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 2 }, { "eff0.EffectRealPointsPerLevel", 1092301619 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 17076: 49 fields, fnv 1a668190
{ 17076, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17075: 49 fields, fnv aa60ea43
{ 17075, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17074: 49 fields, fnv 1b9621c2
{ 17074, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96206: 26 fields, fnv 638d9671
{ 96206, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 144115188075855872 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }
                Player* mate = FriendCaster(CLASS_PRIEST);
                float const y = P0.y - kStrangerSide;
                Player* stranger = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST);
                if (!mate || !stranger)
                {
                    return;
                }
                stranger->SetLevel(85);
                stranger->InitStatsForLevel(true);
                ObjectGuid const his = p->GetObjectGuid();

                p->CastSpell(p, kRejuvenation, true);
                p->CastSpell(mate, kRejuvenation, true);
                int64 const two = CastTimeOf(*p, kNourish);
                p->CastSpell(stranger, kRejuvenation, true);
                bool const third = stranger->Auras().GetSpellAuraHolder(kRejuvenation, his) != NULL;
                int64 const three = CastTimeOf(*p, kNourish);
                stranger->Auras().RemoveAurasByCasterSpell(kRejuvenation, his);
                int64 const less = CastTimeOf(*p, kNourish);

                m_staged = third && p->Auras().GetSpellAuraHolder(kRejuvenation, his) &&
                           mate->Auras().GetSpellAuraHolder(kRejuvenation, his) && !stranger->GetGroup();
                GroupBreak(*p);
                m_value = "two=" + std::to_string(two) + ",three=" + std::to_string(three) + ",less=" +
                          std::to_string(less);
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || m_value.empty())
                {
                    return "INVALID(a player did not spawn or a Rejuvenation did not land)";
                }
                bool const ok = m_value == "two=3000,three=2100,less=3000";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "Nourish is cast faster while three or more living units hold his Rejuvenation)";
            }

        private:
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kNourish = 50464;
            static constexpr uint32 kBounty3 = 17076;
            static constexpr float kStrangerSide = 4.0f;
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kActMs = 1500;

            /// The casting time of `spell` by the client's rule: the SpellScaling cast time at his level (the data's
            /// cast time below it), through his casting-time modifiers, times his cast speed.
            static int64 CastTimeOf(Player& p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return -1;
                }
                SpellScalingEntry const* scaling = info->GetSpellScaling();
                int32 time = scaling && p.getLevel() >= uint32(scaling->CastTimeMaxLevel) ?
                             int32(scaling->CastTimeMax) : int32(GetSpellCastTime(info));
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, SPELLMOD_CASTING_TIME, time);
                }
                return int64(float(std::max(time, 0)) * p.GetFloatValue(UNIT_MOD_CAST_SPEED));
            }

            std::string m_value;
            bool m_staged = false;
        };
    }

    void RegisterDruidNaturesBountyScenarios(Runner& r)
    {
        r.Register(new DruidNaturesBounty());
    }
}
