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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidBloom.cpp
 * @brief Lifebloom's bloom (2545): the druid's bonuses at the bloom and its critical strike.
 */

namespace Harness
{
    namespace
    {
        // --- 2545 --------------------------------------------------------------------------------------------------

        /**
         * S2545 `druid-bloom`: a level 85 night elf Restoration druid with Gift of the Earthmother (51181) and 10000
         * spell power puts three stacks of Lifebloom on a friend and lets them run out, three times: with no critical
         * strike; with every critical roll of his forced to succeed; and with no critical strike again and Harmony, at
         * 10 percent, put up by a Nourish on another friend a second before the end.
         *
         * `held=<the bloom the first aura holds>,bloom=<the first bloom>,crit=<the second>,harmony=<the third>`. OK at
         * `held=17576,bloom=20212,crit=40424,harmony=21970`, one point allowed for each stack and twice that on the
         * critical one: the aura holds base and spell power with Gift of Nature (3 x (1847 + 2840) x 1.25), the bloom
         * adds Gift of the Earthmother (x 1.15), can be a critical strike, and takes Harmony (x (1 + 0.15 + 0.10)). At
         * the base (BUG) `held=14061,bloom=14061,crit=14061,harmony=14061`.
         */
        class DruidBloom : public DruidProofScenario
        {
        public:
            DruidBloom() : DruidProofScenario("druid-bloom", 2545, "druidBloom") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kEarthmother });
            }

            std::vector<uint32> KitSpells() const override { return { kLifebloom, kNourish }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51181: 49 fields, fnv c960cfa2
{ 51181, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50464: 26 fields, fnv d4969df0
{ 50464, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", -1 }, { "eff0.EffectBonusCoefficient", 1049112871 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 2 }, { "eff0.EffectRealPointsPerLevel", 1092301619 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }
                if (k == 0)
                {
                    Player* first = FriendCaster(CLASS_WARRIOR);
                    Player* second = FriendCaster(CLASS_WARRIOR);
                    if (!first || !second)
                    {
                        m_rec.Note("the friends were not all spawned");
                        return;
                    }
                    m_first = first->GetObjectGuid();
                    m_second = second->GetObjectGuid();
                    m_staged = StageSpellPower(*p, kPower);
                }
                Player* first = m_first ? sPlayerRegistry.Find(m_first) : NULL;
                Player* second = m_second ? sPlayerRegistry.Find(m_second) : NULL;
                if (!first || !second)
                {
                    return;
                }

                switch (k)
                {
                    case 0:
                        ThreeStacks(*p, *first, Combat::ForcedOutcome::Hit);
                        m_held = AmountOf(*first, kLifebloom, EFFECT_INDEX_1);
                        break;
                    case 1:
                        m_bloom = Bloom(*p);
                        ThreeStacks(*p, *first, Combat::ForcedOutcome::Crit);
                        break;
                    case 2:
                        m_crit = Bloom(*p);
                        ThreeStacks(*p, *first, Combat::ForcedOutcome::Hit);
                        break;
                    case 3:
                        p->SetFloatValue(PLAYER_MASTERY, kMasteryPoints);
                        p->CastSpell(second, kNourish, true);
                        m_staged = m_staged && p->Auras().HasAura(kHarmony);
                        break;
                    default:
                        m_harmony = Bloom(*p);
                        DropForced();
                        GroupBreak(*p);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || m_held <= 0 || m_bloom <= 0 || m_crit <= 0 || m_harmony <= 0)
                {
                    return "INVALID(the friends, the spell power, the three stacks, Harmony or a bloom did not hold)";
                }
                std::string const value = "held=" + std::to_string(m_held) + ",bloom=" + std::to_string(m_bloom) +
                                          ",crit=" + std::to_string(m_crit) + ",harmony=" + std::to_string(m_harmony);
                bool const ok = Near(m_held, 17576, kStacks) && Near(m_bloom, 20212, kStacks) &&
                                Near(m_crit, 40424, 2 * kStacks) && Near(m_harmony, 21970, kStacks);
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the bloom takes Gift of Nature, Gift of the Earthmother and Harmony, and can be a critical "
                       "strike)";
            }

        private:
            static constexpr uint32 kLifebloom = 33763;
            static constexpr uint32 kBloomSpell = 33778;
            static constexpr uint32 kNourish = 50464;
            static constexpr uint32 kHarmony = 100977;
            static constexpr uint32 kEarthmother = 51181;
            static constexpr uint32 kStacks = 3;
            static constexpr int32 kPower = 10000;
            static constexpr float kMasteryPoints = 8.0f;       ///< Harmony's 10 percent
            static constexpr uint32 kForcedRolls = 16;          ///< more than the ticks and the bloom of one run
            static constexpr size_t kSteps = 5;
            /// Two runs past Lifebloom's 10 s; the third with Nourish 9 s in and the read past its end.
            static constexpr uint32 kStepMs[kSteps] = { 11500, 11500, 9000, 2500, 500 };

            static bool Near(int64 value, int64 expected, int64 allowed)
            {
                return std::llabs(value - expected) <= allowed;
            }

            /// Three triggered casts on `mate`, with every critical roll of his until the next call forced to `crit`.
            void ThreeStacks(Player& p, Unit& mate, Combat::ForcedOutcome crit)
            {
                DropForced();
                for (uint32 n = 0; n < kForcedRolls; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, crit);
                }
                for (uint32 n = 0; n < kStacks; ++n)
                {
                    p.CastSpell(&mate, kLifebloom, true);
                }
                SpellAuraHolder const* holder = mate.Auras().GetSpellAuraHolder(kLifebloom, p.GetObjectGuid());
                m_staged = m_staged && holder && holder->GetStackAmount() == kStacks;
                m_from = m_rec.Packets().size();
            }

            /// His one bloom since the last three casts; 0 when there is none or more than one.
            int64 Bloom(Player& p) const
            {
                std::vector<int64> const blooms = HealsSince(m_rec, m_from, p, kBloomSpell);
                return blooms.size() == 1 ? blooms[0] : 0;
            }

            ObjectGuid m_first;
            ObjectGuid m_second;
            size_t m_from = 0;
            int64 m_held = 0;
            int64 m_bloom = 0;
            int64 m_crit = 0;
            int64 m_harmony = 0;
            bool m_staged = false;
        };
    }

    void RegisterDruidBloomScenarios(Runner& r)
    {
        r.Register(new DruidBloom());
    }
}
