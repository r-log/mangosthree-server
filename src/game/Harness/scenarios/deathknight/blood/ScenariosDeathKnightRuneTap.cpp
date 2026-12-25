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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightRuneTap.cpp
 * @brief The scenario of Rune Tap, its glyph and Vampiric Blood's health (2333).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2333 `deathknight-rune-tap`: his maximum health set to 100000 and his health to 50000 before each Rune Tap
         * 48982, a warrior in his party at half health, all in one act. `tap` is the health Rune Tap gives him, `glyph`
         * the same with Glyph of Rune Tap 59327 on him (its party heal 59754 may not target its caster) and `friend`
         * what the warrior gains then, in percent of his maximum. `given` and `taken` are the health Vampiric Blood
         * 55233 adds at its start and takes at its removal, `raised` his maximum under it, and `vampiric` is Rune Tap
         * then: 10% of 115000, a quarter more.
         *
         * OK at `tap=10000,glyph=10000,friend=5,given=15000,taken=15000,raised=115000,vampiric=14375`.
         */
        class DeathKnightRuneTap : public DeathKnightProofScenario
        {
        public:
            DeathKnightRuneTap() : DeathKnightProofScenario("deathknight-rune-tap", 2333, "deathknightRuneTap") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kRuneTap, kVampiricBlood }; }

            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 48982: 26 fields, fnv 6a5ed4fe
{ 48982, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59327: 26 fields, fnv 0a3530bc
{ 59327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.EffectTriggerSpell", 59754 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59754: 49 fields, fnv f897c524
{ 59754, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 20 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55233: 49 fields, fnv b4ba733b
{ 55233, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 34 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }
                Player* mate = FriendCaster(CLASS_WARRIOR);
                if (!mate)
                {
                    return;
                }

                p->HandleStatModifier(UNIT_MOD_HEALTH, TOTAL_VALUE,
                                      float(kMaxHealth) - float(p->GetMaxHealth()), true);
                m_max = p->GetMaxHealth();

                m_tap = Tap(*p);

                PutAura(p, kGlyph, p);
                m_glyphHeld = p->Auras().HasAura(kGlyph);
                uint32 const mateMax = mate->GetMaxHealth();
                mate->SetHealth(mateMax / 2);
                m_glyph = Tap(*p);
                int64 const mateGain = int64(mate->GetHealth()) - int64(mateMax / 2);
                m_friend = (mateGain * 100 + mateMax / 2) / mateMax;
                p->Auras().RemoveAurasDueToSpell(kGlyph);

                p->SetHealth(kHealth);
                p->CastSpell(p, kVampiricBlood, true);
                m_given = int64(p->GetHealth()) - int64(kHealth);
                m_raised = p->GetMaxHealth();
                m_vampiric = Tap(*p);
                int64 const before = p->GetHealth();
                p->Auras().RemoveAurasDueToSpell(kVampiricBlood);
                m_taken = before - int64(p->GetHealth());

                GroupBreak(*p);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (m_max != kMaxHealth)
                {
                    return "INVALID(his maximum health is not 100000)";
                }
                if (!m_glyphHeld)
                {
                    return "INVALID(the glyph did not hold)";
                }
                if (!m_casts)
                {
                    return "INVALID(a Rune Tap did not go off)";
                }
                std::string const value = "tap=" + std::to_string(m_tap) + ",glyph=" + std::to_string(m_glyph) +
                                          ",friend=" + std::to_string(m_friend) + ",given=" + std::to_string(m_given) +
                                          ",taken=" + std::to_string(m_taken) +
                                          ",raised=" + std::to_string(m_raised) +
                                          ",vampiric=" + std::to_string(m_vampiric);
                bool const ok = value == "tap=10000,glyph=10000,friend=5,given=15000,taken=15000,raised=115000,"
                                         "vampiric=14375";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Rune Tap heals a tenth of maximum health, its glyph the others of the party, and Vampiric Blood "
                       "gives and takes its health)";
            }

        private:
            static constexpr uint32 kRuneTap = 48982;
            static constexpr uint32 kGlyph = 59327;
            static constexpr uint32 kVampiricBlood = 55233;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kHealth = 50000;
            static constexpr size_t kSteps = 1;

            /// Rune Tap cast with his health at kHealth: what he gained. A cast that did not go clears m_casts.
            int64 Tap(Player& p)
            {
                p.SetHealth(kHealth);
                ReadyCast(p, kRuneTap);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&p, kRuneTap, false);
                m_casts = m_casts && CastsSince(m_rec, from, p, kRuneTap) == 1;
                return int64(p.GetHealth()) - int64(kHealth);
            }

            uint32 m_max = 0;
            uint32 m_raised = 0;
            int64 m_tap = -1;
            int64 m_glyph = -1;
            int64 m_friend = -1;
            int64 m_given = -1;
            int64 m_taken = -1;
            int64 m_vampiric = -1;
            bool m_glyphHeld = false;
            bool m_casts = true;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightRuneTapScenarios(Runner& r)
    {
        r.Register(new DeathKnightRuneTap());
    }
}
