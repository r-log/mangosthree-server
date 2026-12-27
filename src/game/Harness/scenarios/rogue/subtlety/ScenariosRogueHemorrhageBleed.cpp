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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosRogueHemorrhageBleed.cpp
 * @brief Glyph of Hemorrhage (2887): the bleed a Hemorrhage leaves, its ticks, and no bleed without the glyph or from
 * a hit that was absorbed whole.
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kHemorrhage = 16511;
        constexpr uint32 kBleed = 89775;
        constexpr uint32 kGlyph = 56807;
        constexpr uint32 kAbsorb = 91629;       ///< Shield of Bones: 100000 of every school

        /**
         * S2887 `rogue-hemorrhage-glyph`: the Camel without armour, three landed Hemorrhages of a rogue, none of them
         * critical and no tick critical. Step 1 with the glyph, read after the bleed's 24 s; step 2 with the hit
         * absorbed whole; step 3 without the glyph.
         *
         * `ticks=<n>,match=<yes|no>,absorbed=<ticks>,bare=<ticks>,debuff=<0|1>`. A tick is 40% of the hit over eight
         * ticks, to the nearest, raised by the 30% of Hemorrhage's own bleed debuff.
         */
        class RogueHemorrhageGlyph : public RogueProofScenario
        {
        public:
            RogueHemorrhageGlyph() : RogueProofScenario("rogue-hemorrhage-glyph", 2887, "rogueHemorrhageGlyph") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kBleedMs + 500, kBleedMs), WaitRead(kShortMs + 500, kShortMs),
                         WaitRead(kShortMs + 500, kShortMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 16511: 72 fields, fnv fce42816
{ 16511, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1066443735 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 255 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 15 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 89775: 26 fields, fnv 0b36fab2
{ 89775, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectSpellClassMask.Flags", 1126033369589759 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56807: 26 fields, fnv a4c0af7b
{ 56807, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.EffectTriggerSpell", 89775 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91629: 26 fields, fnv a88e95e3
{ 91629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 100000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    camel->Auras().RemoveAurasDueToSpell(kBleed);
                    camel->Auras().RemoveAurasDueToSpell(kHemorrhage);
                    m_staged = m_staged && NoArmor(*camel);
                    if (k == 0)
                    {
                        PutAura(p, kGlyph);
                        m_staged = m_staged && Holds(p, kGlyph) == 1;
                    }
                    else if (k == kAbsorbStep)
                    {
                        camel->CastSpell(camel, kAbsorb, true);
                        m_staged = m_staged && Holds(camel, kAbsorb) == 1;
                    }
                    else
                    {
                        camel->Auras().RemoveAurasDueToSpell(kAbsorb);
                        p->Auras().RemoveAurasDueToSpell(kGlyph);
                    }
                    ReadyAgain(*p, kHemorrhage);
                    m_from = m_rec.Packets().size();
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    m_staged = m_staged && Strike(*p, *camel, kHemorrhage) == SPELL_CAST_OK;
                    // no white swing while the bleed runs
                    p->Combat().CombatStop();
                    DropForced();
                    for (uint32 n = 0; n < kTickRolls; ++n)
                    {
                        Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    }
                    return;
                }
                DropForced();
                std::vector<int64> const hits = DamagesSince(m_rec, m_from, *p, kHemorrhage);
                std::vector<int64> const ticks = TicksSince(m_rec, m_from, *p, kBleed);
                m_staged = m_staged && hits.size() == 1;
                int64 const hit = hits.empty() ? -1 : hits.front();
                if (k == 0)
                {
                    // 40% over eight ticks to the nearest, then the debuff's 30%
                    int64 const share = int64(double(hit) * 40.0 / 100.0 / 8.0 + 0.5);
                    int64 const tick = int64(double(share) * 1.3);
                    m_ticks = int64(ticks.size());
                    m_match = !ticks.empty();
                    for (int64 amount : ticks)
                    {
                        // within 1: the engine takes the 30% in float, which can come out one point lower
                        m_match = m_match && amount >= tick - 1 && amount <= tick + 1;
                    }
                    m_debuff = Holds(camel, kHemorrhage);
                    m_rec.Note("the hit " + std::to_string(hit) + ", a tick expected " + std::to_string(tick) +
                               ", the ticks " + Slashed(ticks));
                }
                else if (k == kAbsorbStep)
                {
                    m_staged = m_staged && hit == 0;
                    m_absorbed = int64(ticks.size());
                }
                else
                {
                    m_staged = m_staged && hit > 0;
                    m_bare = int64(ticks.size());
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(the glyph, the absorb or a Hemorrhage did not hold)";
                }
                std::string const value = "ticks=" + std::to_string(m_ticks) + ",match=" + Word(m_match) +
                                          ",absorbed=" + std::to_string(m_absorbed) + ",bare=" +
                                          std::to_string(m_bare) + ",debuff=" + std::to_string(m_debuff);
                bool const ok = value == "ticks=8,match=yes,absorbed=0,bare=0,debuff=1";
                return value + (ok ? "(OK: " : "(BUG: ") + "with the glyph a Hemorrhage bleeds for 40% of its damage "
                       "over 24 s, and not from a hit absorbed whole)";
            }

        private:
            static constexpr uint32 kBleedMs = 25500;
            static constexpr uint32 kShortMs = 4000;        ///< past the first tick, at 3 s
            static constexpr uint32 kTickRolls = 10;
            static constexpr uint32 kAbsorbStep = 1;
            static constexpr size_t kSteps = 3;

            size_t m_from = 0;
            bool m_staged = true;
            bool m_match = false;
            int64 m_ticks = -1;
            int64 m_absorbed = -1;
            int64 m_bare = -1;
            int64 m_debuff = -1;
        };
    }

    void RegisterRogueHemorrhageBleedScenarios(Runner& r)
    {
        r.Register(new RogueHemorrhageGlyph());
    }
}
