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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterEssenceOfTheViper.cpp
 * @brief The scenario of Essence of the Viper on Explosive Trap (2781).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2781 `hunter-essence-of-the-viper`: a Survival hunter with his ranged attack power at 10000. With a mastery
         * of 20 points (Essence of the Viper's percent is 20) 10000 damage of Explosive Trap is taken through the done
         * bonus as the explosion and as a tick. Then, with no mastery, the tick of Immolation Trap is worked out
         * without and with Glyph of Immolation Trap.
         *
         * `direct=<damage>,tick=<damage>,glyph=<tick>/<tick>`. OK at `direct=12655,tick=12655,glyph=776/1552`: the
         * mastery counts once on both (10546 x 1.2), and the glyph doubles base and attack power share alike
         * (576 + 200, twice).
         */
        class HunterEssenceOfTheViper : public HunterProofScenario
        {
        public:
            HunterEssenceOfTheViper()
                : HunterProofScenario("hunter-essence-of-the-viper", 2781, "hunterEssenceOfTheViper") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kSurvival); }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 84729: 26 fields, fnv 437ec8f7
{ 84729, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectMiscValue_1", 2 }, { "eff0.EffectSpellClassMask.Flags", 4294975488 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76658: 72 fields, fnv 68f3a3ee
{ 76658, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 16384 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 19464: 49 fields, fnv 3d7bf0c6
{ 19464, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1099511644160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13812: 49 fields, fnv 4ec158b3
{ 13812, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 27 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 28 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13797: 26 fields, fnv 8d44a86d
{ 13797, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56846: 49 fields, fnv 64eaf6b1
{ 56846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -6000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags2", 131072 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    m_power = HoldRangedPower(*p, kPower);
                    HoldMastery(*p, 20.0f);
                    m_direct = ExplosiveTrap(*p, *camel, SPELL_DIRECT_DAMAGE);
                    m_tick = ExplosiveTrap(*p, *camel, DOT);
                }
                else
                {
                    HoldMastery(*p, 0.0f);
                    m_bare = ImmolationTick(*p, *camel);
                    p->CastSpell(p, kGlyph, true);
                    m_glyphHeld = p->Auras().HasAura(kGlyph);
                    m_glyphed = ImmolationTick(*p, *camel);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (m_power != kPower || !m_masteryHeld || !m_glyphHeld)
                {
                    return "INVALID(the attack power, the mastery or the glyph did not hold)";
                }
                std::string const value = "direct=" + std::to_string(m_direct) + ",tick=" + std::to_string(m_tick) +
                                          ",glyph=" + Slashed({ m_bare, m_glyphed });
                bool const ok = value == "direct=12655,tick=12655,glyph=776/1552";
                return value + (ok ? "(OK: " : "(BUG: ") + "Essence of the Viper raises Explosive Trap's explosion "
                       "once, as its ticks, and the glyph doubles the whole tick of Immolation Trap)";
            }

        private:
            static constexpr uint32 kMastery = 76658;
            static constexpr uint32 kExplosiveTrap = 13812;
            static constexpr uint32 kImmolationTrap = 13797;
            static constexpr uint32 kGlyph = 56846;
            static constexpr uint32 kDamage = 10000;
            static constexpr int32 kPower = 10000;
            static constexpr uint32 kStepMs = 1000;

            int32 m_power = 0;
            bool m_masteryHeld = true, m_glyphHeld = false;
            int64 m_direct = -1, m_tick = -1, m_bare = -1, m_glyphed = -1;

            /// His mastery field at `points` and Essence of the Viper put on anew, which reads it.
            void HoldMastery(Player& p, float points)
            {
                p.SetFloatValue(PLAYER_MASTERY, points);
                p.Auras().RemoveAurasDueToSpell(kMastery);
                p.CastSpell(&p, kMastery, true);
                int32 const school = AmountOf(p, kMastery, EFFECT_INDEX_0);
                m_masteryHeld = m_masteryHeld && school == int32(points);
                m_rec.Note("Essence of the Viper at " + std::to_string(int32(points)) + " points: effect 0 " +
                           std::to_string(school) + ", effect 2 " +
                           std::to_string(AmountOf(p, kMastery, EFFECT_INDEX_2)));
            }

            static int64 ExplosiveTrap(Player& p, Creature& camel, DamageEffectType type)
            {
                SpellEntry const* const trap = sSpellStore.LookupEntry(kExplosiveTrap);
                return trap ? int64(p.Combat().MeleeDamageBonusDone(&camel, kDamage, RANGED_ATTACK, trap, type)) : -1;
            }

            static int64 ImmolationTick(Player& p, Creature& camel)
            {
                SpellEntry const* const trap = sSpellStore.LookupEntry(kImmolationTrap);
                if (!trap)
                {
                    return -1;
                }
                int32 const base = p.Combat().CalculateSpellDamage(&camel, trap, EFFECT_INDEX_0);
                return int64(p.Combat().SpellDamageBonusDone(&camel, trap, uint32(base), DOT));
            }
        };
    }

    void RegisterHunterEssenceOfTheViperScenarios(Runner& r)
    {
        r.Register(new HunterEssenceOfTheViper());
    }
}
