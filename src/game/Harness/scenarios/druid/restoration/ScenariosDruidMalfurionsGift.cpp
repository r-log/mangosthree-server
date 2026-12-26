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
 * @file ScenariosDruidMalfurionsGift.cpp
 * @brief Malfurion's Gift (2555): Clearcasting from Lifebloom's ticks, not from a direct heal or the bloom.
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kGift2 = 92364;
        constexpr uint32 kClearcasting = 16870;
        constexpr uint32 kHealingTouch = 5185;
        constexpr uint32 kLifebloom = 33763;
        constexpr uint32 kRejuvenation = 774;
        constexpr uint32 kBloom = 33778;

        /**
         * S2555 `druid-malfurions-gift`: a druid with Malfurion's Gift rank 2 and no Omen of Clarity, the proc's
         * chance forced to land. He casts Healing Touch on a friend; then Lifebloom, Clearcasting taken off after the
         * cast, and waits for its ticks. Then, Lifebloom and Clearcasting taken off, his Rejuvenation ticks once on
         * the friend. Then, Clearcasting off again, a new Lifebloom is dispelled and blooms.
         *
         * `touch=<Clearcasting after Healing Touch>,tick=<after the Lifebloom ticks>,rejuv=<after the Rejuvenation
         * tick>,bloom=<after the bloom>`. OK at `touch=0,tick=1,rejuv=0,bloom=0`. At the base on world 062 (BUG)
         * `touch=1,tick=0,rejuv=0,bloom=0`. The world row alone lets every heal tick through, so the base with the
         * row reads `rejuv=1`: the refusal of the other ticks is the script's.
         */
        class DruidMalfurionsGift : public DruidProofScenario
        {
        public:
            DruidMalfurionsGift() : DruidProofScenario("druid-malfurions-gift", 2555, "druidMalfurionsGift") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kGift2 });
            }

            std::vector<Step> Steps() const override { return { Wait(kTicksMs), Wait(kRejuvenationMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 92363: 72 fields, fnv 3e008920
{ 92363, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115265385267424 }, { "eff0.EffectTriggerSpell", 16870 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -150000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 9007199254740992 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 92364: 72 fields, fnv b02bb163
{ 92364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115265385267424 }, { "eff0.EffectTriggerSpell", 16870 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -300000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 9007199254740992 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 16870: 26 fields, fnv 0f08cd48
{ 16870, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4512125146085997 }, { "eff0.EffectSpellClassMask.Flags2", 465830912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5185: 26 fields, fnv 75b6df2a
{ 5185, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1062098436 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94447: 49 fields, fnv de1e3c17
{ 94447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1052099215 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    m_friend = FriendCaster(CLASS_PRIEST);
                }
                if (!m_friend)
                {
                    return;
                }

                if (k == 0)
                {
                    m_staged = p->Auras().HasAura(kGift2);
                    Arm(*p);
                    p->CastSpell(m_friend, kHealingTouch, true);
                    m_touch = Holds(p, kClearcasting);
                    p->Auras().RemoveAurasDueToSpell(kClearcasting);
                    Arm(*p);
                    m_from = m_rec.Packets().size();
                    p->CastSpell(m_friend, kLifebloom, true);
                    p->Auras().RemoveAurasDueToSpell(kClearcasting);
                    return;
                }

                if (k == 1)
                {
                    m_tick = Holds(p, kClearcasting);
                    m_staged = m_staged && !TicksSince(m_rec, m_from, *p, kLifebloom).empty();
                    m_friend->Auras().RemoveAurasDueToSpell(kLifebloom);
                    p->Auras().RemoveAurasDueToSpell(kClearcasting);
                    Arm(*p);
                    m_from = m_rec.Packets().size();
                    p->CastSpell(m_friend, kRejuvenation, true);
                    p->Auras().RemoveAurasDueToSpell(kClearcasting);
                    return;
                }

                m_rejuv = Holds(p, kClearcasting);
                m_staged = m_staged && TicksSince(m_rec, m_from, *p, kRejuvenation).size() == 1;
                m_friend->Auras().RemoveAurasDueToSpell(kRejuvenation);
                Arm(*p);
                p->CastSpell(m_friend, kLifebloom, true);
                p->Auras().RemoveAurasDueToSpell(kClearcasting);
                size_t const from = m_rec.Packets().size();
                m_friend->Auras().RemoveAuraHolderDueToSpellByDispel(kLifebloom, 1, p->GetObjectGuid(), camel);
                m_staged = m_staged && !HealsSince(m_rec, from, *p, kBloom).empty();
                m_bloom = Holds(p, kClearcasting);
                GroupBreak(*p);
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
                    return "INVALID(he did not hold the talent, or a heal over time did not tick, or Lifebloom did not "
                           "bloom)";
                }
                std::string const value = "touch=" + std::to_string(m_touch) + ",tick=" + std::to_string(m_tick) +
                                          ",rejuv=" + std::to_string(m_rejuv) +
                                          ",bloom=" + std::to_string(m_bloom);
                bool const ok = value == "touch=0,tick=1,rejuv=0,bloom=0";
                return value + (ok ? "(OK: " : "(BUG: ") + "Clearcasting comes from a Lifebloom tick, not from a "
                       "direct heal, a Rejuvenation tick or the bloom)";
            }

        private:
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kTicksMs = 3500;
            static constexpr uint32 kRejuvenationMs = 4000;     ///< one tick of Rejuvenation
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kForced = 12;       ///< a cast rolls at its end and at its hit
            static constexpr uint32 kHurt = 1000;

            /// The chance forced and the friend hurt (a tick on a full friend sends no log).
            void Arm(Player& p)
            {
                DropForcedProcs();
                ForceProcs(p, kGift2, true, kForced);
                m_friend->SetHealth(kHurt);
            }

            Player* m_friend = NULL;
            size_t m_from = 0;
            int64 m_touch = 0;
            int64 m_tick = 0;
            int64 m_rejuv = 0;
            int64 m_bloom = 0;
            bool m_staged = false;
        };
    }

    void RegisterDruidMalfurionsGiftScenarios(Runner& r)
    {
        r.Register(new DruidMalfurionsGift());
    }
}
