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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidEmpoweredTouch.cpp
 * @brief Empowered Touch: the Lifebloom a Nourish renews (2546), and which one after Tree of Life (2547).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kLifebloom = 33763;
        constexpr uint32 kNourish = 50464;
        constexpr uint32 kEmpoweredTouch = 33880;

        // --- 2546 --------------------------------------------------------------------------------------------------

        /**
         * S2546 `druid-empowered-touch`: a level 85 night elf Restoration druid with Empowered Touch (33880) and 10000
         * spell power puts three stacks of Lifebloom on a friend. 2.4 s after the casts, with 20000 spell power, he
         * casts Nourish on him. Harmony, which Nourish puts up, is at 10 percent.
         *
         * `stacks=<after Nourish>,tick=<the tick amount before>/<after>,left=<tenths of a second the holder has left
         * after>,beat=<kept when the time to the next tick is what it was, else moved>`. OK at
         * `stacks=3,tick=1732/2818,left=106,beat=kept`, one point allowed for each stack and a tenth of a second: the
         * stacks stay, ticks and bloom take the power he has now, and the holder lasts its 10 s and the 0.6 s left of
         * the running tick. At the base (BUG) `stacks=3,tick=1732/1732,left=76,beat=kept`.
         */
        class DruidEmpoweredTouch : public DruidProofScenario
        {
        public:
            DruidEmpoweredTouch() : DruidProofScenario("druid-empowered-touch", 2546, "druidEmpoweredTouch") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kEmpoweredTouch });
            }

            std::vector<uint32> KitSpells() const override { return { kLifebloom, kNourish }; }

            std::vector<Step> Steps() const override { return { Wait(kRenewMs), Wait(kReadMs) }; }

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
// 33880: 49 fields, fnv 4aab440e
{ 33880, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115188075855968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags", 144115188075855872 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50464: 26 fields, fnv d4969df0
{ 50464, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", -1 }, { "eff0.EffectBonusCoefficient", 1049112871 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 2 }, { "eff0.EffectRealPointsPerLevel", 1092301619 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88433: 26 fields, fnv 4ea98624
{ 88433, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                    m_mate = FriendCaster(CLASS_WARRIOR);
                    if (!m_mate)
                    {
                        m_rec.Note("the friend was not spawned");
                        return;
                    }
                    m_staged = StageSpellPower(*p, kPower);
                    for (uint32 n = 0; n < kStacks; ++n)
                    {
                        p->CastSpell(m_mate, kLifebloom, true);
                    }
                    return;
                }
                if (!m_mate)
                {
                    return;
                }
                SpellAuraHolder* holder = m_mate->Auras().GetSpellAuraHolder(kLifebloom, p->GetObjectGuid());
                Aura* heal = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (!heal)
                {
                    return;
                }
                int64 const before = heal->GetModifier()->m_amount;
                int32 const timer = heal->GetPeriodicTimer();
                m_staged = StageSpellPower(*p, 2 * kPower) && m_staged;
                p->SetFloatValue(PLAYER_MASTERY, kMasteryPoints);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                p->CastSpell(m_mate, kNourish, true);
                DropForced();

                holder = m_mate->Auras().GetSpellAuraHolder(kLifebloom, p->GetObjectGuid());
                heal = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (heal)
                {
                    m_stacks = holder->GetStackAmount();
                    m_before = before;
                    m_after = heal->GetModifier()->m_amount;
                    m_left = (holder->GetAuraDuration() + 50) / 100;
                    m_kept = heal->GetPeriodicTimer() == timer;
                }
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || !m_stacks || m_before <= 0)
                {
                    return "INVALID(the friend, the spell power or his Lifebloom did not hold)";
                }
                std::string const value = "stacks=" + std::to_string(m_stacks) + ",tick=" + std::to_string(m_before) +
                                          "/" + std::to_string(m_after) + ",left=" + std::to_string(m_left) +
                                          ",beat=" + (m_kept ? "kept" : "moved");
                bool const ok = m_stacks == kStacks && std::llabs(m_before - 1732) <= kStacks &&
                                std::llabs(m_after - 2818) <= kStacks && std::llabs(m_left - 106) <= 1 && m_kept;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Nourish renews his Lifebloom with its stacks, the power he has now and the running tick)";
            }

        private:
            static constexpr uint32 kStacks = 3;
            static constexpr int32 kPower = 10000;
            static constexpr float kMasteryPoints = 8.0f;       ///< Harmony's 10 percent
            static constexpr uint32 kRenewMs = 2400;
            static constexpr uint32 kReadMs = 500;
            static constexpr size_t kSteps = 2;

            Player* m_mate = NULL;
            uint32 m_stacks = 0;
            int64 m_before = 0;
            int64 m_after = 0;
            int64 m_left = 0;
            bool m_kept = false;
            bool m_staged = false;
        };

        // --- 2547 --------------------------------------------------------------------------------------------------

        /**
         * S2547 `druid-empowered-touch-last`: in Tree of Life a level 85 Restoration druid with Empowered Touch (33880)
         * casts Lifebloom on the friend A and 1.5 s later on B. 1.5 s after that he leaves the form and casts Nourish
         * on A, then on B.
         *
         * `a=<yes when A's Lifebloom was renewed>,b=<the same for B>`: renewed when it has more time left after the
         * Nourish than before. OK at `a=no,b=yes`: outside the form only the Lifebloom last cast is renewed. At the
         * base (BUG) `a=no,b=no`.
         */
        class DruidEmpoweredTouchLast : public DruidProofScenario
        {
        public:
            DruidEmpoweredTouchLast()
                : DruidProofScenario("druid-empowered-touch-last", 2547, "druidEmpoweredTouch") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kEmpoweredTouch });
            }

            std::vector<uint32> KitSpells() const override { return { kLifebloom, kNourish }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kEveryMs)); }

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
// 33880: 49 fields, fnv 4aab440e
{ 33880, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115188075855968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags", 144115188075855872 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50464: 26 fields, fnv d4969df0
{ 50464, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", -1 }, { "eff0.EffectBonusCoefficient", 1049112871 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 2 }, { "eff0.EffectRealPointsPerLevel", 1092301619 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88433: 26 fields, fnv 4ea98624
{ 88433, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33891: 49 fields, fnv 571e79d4
{ 33891, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5420: 49 fields, fnv 96c2f7bc
{ 5420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 136 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 101 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81097: 72 fields, fnv c1ec17d3
{ 81097, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81098: 49 fields, fnv 4a78d7be
{ 81098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 94447 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94447: 49 fields, fnv de1e3c17
{ 94447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1052099215 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                    m_a = FriendCaster(CLASS_WARRIOR);
                    m_b = FriendCaster(CLASS_WARRIOR);
                }
                if (!m_a || !m_b)
                {
                    return;
                }
                switch (k)
                {
                    case 0:
                        m_staged = EnterForm(*p, kTree);
                        p->CastSpell(m_a, kLifebloom, true);
                        break;
                    case 1:
                        p->CastSpell(m_b, kLifebloom, true);
                        break;
                    default:
                        m_staged = EnterForm(*p, 0) && m_staged && Left(*p, *m_a) > 0 && Left(*p, *m_b) > 0;
                        m_renewedA = Renewed(*p, *m_a);
                        m_renewedB = Renewed(*p, *m_b);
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
                if (!m_staged)
                {
                    return "INVALID(the friends, the form or a Lifebloom did not hold)";
                }
                std::string const value = std::string("a=") + Word(m_renewedA) + ",b=" + Word(m_renewedB);
                bool const ok = !m_renewedA && m_renewedB;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "after Tree of Life Nourish renews the Lifebloom last cast and no other)";
            }

        private:
            static constexpr uint32 kEveryMs = 1500;
            static constexpr size_t kSteps = 3;

            /// The milliseconds his Lifebloom on `mate` has left; 0 when there is none.
            static int32 Left(Player& p, Unit& mate)
            {
                SpellAuraHolder const* holder = mate.Auras().GetSpellAuraHolder(kLifebloom, p.GetObjectGuid());
                return holder ? holder->GetAuraDuration() : 0;
            }

            /// Whether a Nourish on `mate`, with no critical strike, gave his Lifebloom there more time.
            static bool Renewed(Player& p, Unit& mate)
            {
                int32 const before = Left(p, mate);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&mate, kNourish, true);
                DropForced();
                return Left(p, mate) > before;
            }

            Player* m_a = NULL;
            Player* m_b = NULL;
            bool m_renewedA = false;
            bool m_renewedB = false;
            bool m_staged = false;
        };
    }

    void RegisterDruidEmpoweredTouchScenarios(Runner& r)
    {
        r.Register(new DruidEmpoweredTouch());
        r.Register(new DruidEmpoweredTouchLast());
    }
}
