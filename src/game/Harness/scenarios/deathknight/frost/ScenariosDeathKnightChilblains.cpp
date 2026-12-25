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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "spells/data/SpellMgr.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightChilblains.cpp
 * @brief Chilblains (2302): Chains of Ice roots the target too, sharing diminishing returns with other roots.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2302 `deathknight-chilblains-root`: a level 85 human death knight and a Camel ahead. Chains of Ice 45524 is
         * cast at it, triggered, with Chilblains rank 1 (50040) and then rank 2 (50041), each put as the GM aura
         * command puts it. After each the whole duration of the rank's root (96293, 96294) is read, whether the slow of
         * Chains of Ice stands beside it, and the diminishing group of the second beside Frost Nova's (122).
         *
         * `rank1=<ms>,rank2=<ms>,slow=<yes when both casts left it>,group=<shared, separate or none>`, 0 for no root.
         * OK at `rank1=1500,rank2=3000,slow=yes,group=shared`.
         */
        class DeathKnightChilblainsRoot : public DeathKnightProofScenario
        {
        public:
            DeathKnightChilblainsRoot()
                : DeathKnightProofScenario("deathknight-chilblains-root", 2302, "chilblains") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kChains }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 45524: 72 fields, fnv de508580
{ 45524, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50040: 26 fields, fnv 1533adcf
{ 50040, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.EffectTriggerSpell", 50434 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50041: 26 fields, fnv 574e2d0c
{ 50041, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.EffectTriggerSpell", 50435 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96293: 26 fields, fnv 73d36d68
{ 96293, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96294: 26 fields, fnv 73d36d68
{ 96294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50434: 26 fields, fnv 66b1714e
{ 50434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50435: 26 fields, fnv 5ca4e43e
{ 50435, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                m_rank1 = Chain(*p, *camel, kRank1, kRoot1);
                bool const slowed = Holds(camel, kChains) == 1;
                m_rank2 = Chain(*p, *camel, kRank2, kRoot2);
                m_slow = slowed && Holds(camel, kChains) == 1;
                if (SpellAuraHolder const* root = camel->Auras().GetSpellAuraHolder(kRoot2))
                {
                    SpellEntry const* nova = sSpellStore.LookupEntry(kFrostNova);
                    DiminishingGroup const group = GetDiminishingReturnsGroupForSpell(root->GetSpellProto(), false);
                    if (nova && group != DIMINISHING_NONE)
                    {
                        m_group = group == GetDiminishingReturnsGroupForSpell(nova, false) ? "shared" : "separate";
                    }
                }
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                std::string const value = "rank1=" + std::to_string(m_rank1) + ",rank2=" + std::to_string(m_rank2) +
                                          ",slow=" + Word(m_slow) + ",group=" + m_group;
                bool const ok = m_rank1 == 1500 && m_rank2 == 3000 && m_slow && m_group == "shared";
                std::string const detail = "with Chilblains Chains of Ice slows and roots for 1.5 or 3 sec, on the "
                                           "diminishing returns of the other roots";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kChains = 45524;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kRank1 = 50040;
            static constexpr uint32 kRank2 = 50041;
            static constexpr uint32 kRoot1 = 96293;
            static constexpr uint32 kRoot2 = 96294;
            static constexpr uint32 kFrostNova = 122;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr uint32 kRolls = 6;
            static constexpr size_t kSteps = 1;

            /// Chains of Ice with the Chilblains rank `talent` on a clean Camel: the whole duration of `root` on it.
            static int64 Chain(Player& p, Creature& camel, uint32 talent, uint32 root)
            {
                for (uint32 spell : { kChains, kFrostFever, kRoot1, kRoot2 })
                {
                    camel.Auras().RemoveAurasDueToSpell(spell);
                }
                camel.Auras().ClearDiminishings();
                p.Auras().RemoveAurasDueToSpell(kRank1);
                p.Auras().RemoveAurasDueToSpell(kRank2);
                PutAura(&p, talent, &p);
                DropForced();
                for (uint32 n = 0; n < kRolls; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                ReadyCast(p, kChains);
                p.CastSpell(&camel, kChains, true);
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(root);
                return holder ? holder->GetAuraMaxDuration() : 0;
            }

            int64 m_rank1 = 0;
            int64 m_rank2 = 0;
            std::string m_group = "none";
            bool m_slow = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightChilblainsScenarios(Runner& r)
    {
        r.Register(new DeathKnightChilblainsRoot());
    }
}
