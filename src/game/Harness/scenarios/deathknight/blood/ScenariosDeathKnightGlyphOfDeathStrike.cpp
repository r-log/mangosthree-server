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
 * @file ScenariosDeathKnightGlyphOfDeathStrike.cpp
 * @brief The scenario of Glyph of Death Strike, and of the two other glyphs that add nothing to their strikes (2265).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2265 `deathknight-glyph-of-death-strike`: Death Strike under the glyph 59336 at 0, 25, 100 and 130 runic
         * power (his maximum staged to 130), cast as triggered by the glyph's aura, so that it spends and
         * gains nothing; then Plague Strike with 58657 and Blood Strike with 59332 on the Camel under Chains of Ice,
         * each over the strike without the glyph. All in percent.
         *
         * OK at `rp=100/110/140/140,plague=100,blood=100`.
         */
        class DeathKnightGlyphOfDeathStrike : public DeathKnightProofScenario
        {
        public:
            DeathKnightGlyphOfDeathStrike()
                : DeathKnightProofScenario("deathknight-glyph-of-death-strike", 2265,
                                           "deathknightGlyphOfDeathStrike") {}

        protected:
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49998: 72 fields, fnv 7d397963
{ 49998, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 112 }, { "eff0.EffectChainAmplitude", 1101004800 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45470: 26 fields, fnv a24523ad
{ 45470, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 630 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59336: 49 fields, fnv b48e78f0
{ 59336, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 58657: 49 fields, fnv c5d751a9
{ 58657, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 281474976710656 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 59332: 26 fields, fnv b48ab76c
{ 59332, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45524: 72 fields, fnv de508580
{ 45524, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                PutAura(p, kGlyph, p);
                SpellAuraHolder* glyph = p->Auras().GetSpellAuraHolder(kGlyph);
                Aura* trigger = glyph ? glyph->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (!trigger)
                {
                    return;
                }
                p->SetMaxPower(POWER_RUNIC_POWER, 1300);
                uint32 const power[] = { 0, 250, 1000, 1300 };
                int64 base = 0;
                for (uint32 i = 0; i < 4; ++i)
                {
                    m_power[i] = SetRunicPower(*p, power[i]);
                    int64 const damage = Strike(*p, *camel, kDeathStrike, trigger);
                    base = i == 0 ? damage : base;
                    m_death[i] = Percent(damage, base);
                    m_rec.Note("Death Strike at " + U(m_power[i]) + " tenths of runic power: " +
                               std::to_string(damage));
                }
                p->Auras().RemoveAurasDueToSpell(kGlyph);
                SetRunicPower(*p, 0);

                DropForced();
                Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kChainsOfIce, true);
                m_snared = camel->Auras().HasAura(kChainsOfIce);
                camel->Auras().RemoveAurasDueToSpell(kFrostFever);
                m_plague = Compared(*p, *camel, kPlagueStrike, kPestilenceGlyph);
                m_blood = Compared(*p, *camel, kBloodStrike, kBloodBoilGlyph);
                camel->Auras().RemoveAurasDueToSpell(kChainsOfIce);
                camel->Auras().RemoveAurasDueToSpell(kBloodPlague);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (!m_hands || !m_snared)
                {
                    return "INVALID(his two-hander or the Chains of Ice did not hold)";
                }
                if (m_power[1] != 250 || m_power[2] != 1000 || m_power[3] != 1300)
                {
                    return "INVALID(his runic power did not take the staged value)";
                }
                std::string const value = "rp=" + Slashed({ m_death[0], m_death[1], m_death[2], m_death[3] }) +
                                          ",plague=" + std::to_string(m_plague) + ",blood=" + std::to_string(m_blood);
                bool const ok = m_death[0] == 100 && m_death[1] == 110 && m_death[2] == 140 && m_death[3] == 140 &&
                                m_plague == 100 && m_blood == 100;
                std::string const detail = "Death Strike gains 2% for every 5 runic power up to 40%, the other two "
                                           "glyphs add nothing";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDeathStrike = 49998;
            static constexpr uint32 kPlagueStrike = 45462;
            static constexpr uint32 kBloodStrike = 45902;
            static constexpr uint32 kChainsOfIce = 45524;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kGlyph = 59336;
            static constexpr uint32 kPestilenceGlyph = 58657;
            static constexpr uint32 kBloodBoilGlyph = 59332;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr size_t kSteps = 1;

            /// The damage of the strike `spell` on the Camel with no disease on it, cast triggered (by `trigger` when
            /// one is given), a plain hit armed and the weapon damage held.
            static int64 Strike(Player& p, Creature& camel, uint32 spell, Aura* trigger = NULL)
            {
                camel.Auras().RemoveAurasDueToSpell(kBloodPlague);
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
                HoldWeaponDamage(p);
                ReadyCast(p, spell);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                // Plague Strike's Blood Plague takes a second melee hit roll
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, true, NULL, trigger);
                DropForced();
                p.Combat().AttackStop();
                return int64(kCamelHealth) - int64(camel.GetHealth());
            }

            /// The strike with the glyph held over the strike without it, in percent.
            static int64 Compared(Player& p, Creature& camel, uint32 spell, uint32 glyph)
            {
                int64 const without = Strike(p, camel, spell);
                PutAura(&p, glyph, &p);
                int64 const with = Strike(p, camel, spell);
                p.Auras().RemoveAurasDueToSpell(glyph);
                return Percent(with, without);
            }

            static int64 Percent(int64 value, int64 base)
            {
                return base > 0 ? (value * 100 + base / 2) / base : -1;
            }

            uint32 m_power[4] = {};
            int64 m_death[4] = { -1, -1, -1, -1 };
            int64 m_plague = -1;
            int64 m_blood = -1;
            bool m_hands = false;
            bool m_snared = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightGlyphOfDeathStrikeScenarios(Runner& r)
    {
        r.Register(new DeathKnightGlyphOfDeathStrike());
    }
}
