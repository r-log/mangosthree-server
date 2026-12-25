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
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightScarletFever.cpp
 * @brief The scenario of Scarlet Fever (2334): what puts it on a target, and for how long.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2334 `deathknight-scarlet-fever`: a two-hander, Scarlet Fever 81132 on him and a second Camel 4 yards aside.
         * Each value is Scarlet Fever 81130 of his on a Camel as amount/seconds left, read right after the cast:
         * `strike` after Plague Strike, `outbreak` after Outbreak on the same Camel cleared, `pest` on the second Camel
         * after Pestilence, and `again` on the first one after another Plague Strike 5 s later.
         *
         * OK at `strike=-10/21,outbreak=-10/21,pest=-10/21,again=-10/21`.
         */
        class DeathKnightScarletFever : public DeathKnightProofScenario
        {
        public:
            DeathKnightScarletFever()
                : DeathKnightProofScenario("deathknight-scarlet-fever", 2334, "deathknightScarletFever") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 4.0f) };
            }

            std::vector<uint32> KitSpells() const override { return { kPlagueStrike, kOutbreak, kPestilence }; }

            std::vector<Step> Steps() const override { return { Wait(kLaterMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 81132: 26 fields, fnv 3b0fefa1
{ 81132, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115188075855872 }, { "eff0.EffectTriggerSpell", 81130 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81130: 26 fields, fnv 8231c667
{ 81130, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 77575: 49 fields, fnv 12cc3cf4
{ 77575, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 55078 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50842: 72 fields, fnv 0675e98b
{ 50842, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 52 }, { "eff1.ImplicitTarget_0", 47 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 13 }, { "eff2.EffectRadiusIndex_1", 13 }, { "eff2.ImplicitTarget_0", 87 }, { "eff2.ImplicitTarget_1", 16 }, { "eff2.EffectIndex", 2 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (!second)
                {
                    return;
                }

                if (k == 1)
                {
                    m_left = Left(*p, *camel);
                    Strike(*p, *camel, kPlagueStrike);
                    m_again = Fever(*p, *camel);
                    m_done = true;
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                PutAura(p, kTalent, p);
                Clear(*camel);
                Clear(*second);
                Strike(*p, *camel, kPlagueStrike);
                m_strike = Fever(*p, *camel);

                Clear(*camel);
                Strike(*p, *camel, kOutbreak);
                m_outbreak = Fever(*p, *camel);

                m_clean = !second->Auras().HasAura(kDebuff);
                Strike(*p, *camel, kPestilence);
                m_pest = Fever(*p, *second);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_done)
                {
                    return "BUG(a step did not run)";
                }
                if (!m_armed || !m_clean)
                {
                    return "INVALID(the two-hander did not hold, or the second Camel had Scarlet Fever too soon)";
                }
                // 16 s are left of 21 after the wait: without that the last read would not show a renewal.
                if (m_left < 0 || m_left > 17)
                {
                    return "INVALID(Scarlet Fever was gone or had not run down before the second Plague Strike)";
                }
                std::string const value = "strike=" + m_strike + ",outbreak=" + m_outbreak + ",pest=" + m_pest +
                                          ",again=" + m_again;
                bool const ok = value == "strike=-10/21,outbreak=-10/21,pest=-10/21,again=-10/21";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "each Blood Plague of his, from Plague Strike, Outbreak or Pestilence, puts Scarlet Fever "
                       "on for 21 s)";
            }

        private:
            static constexpr uint32 kPlagueStrike = 45462;
            static constexpr uint32 kOutbreak = 77575;
            static constexpr uint32 kPestilence = 50842;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kTalent = 81132;
            static constexpr uint32 kDebuff = 81130;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kLaterMs = 5000;
            static constexpr uint32 kArmedHits = 8;
            static constexpr size_t kSteps = 2;

            static void Clear(Unit& camel)
            {
                camel.Auras().RemoveAurasDueToSpell(kBloodPlague);
                camel.Auras().RemoveAurasDueToSpell(kFrostFever);
                camel.Auras().RemoveAurasDueToSpell(kDebuff);
            }

            /// `spell` cast at `camel`, triggered, every hit of it and of the diseases it puts on armed to land.
            static void Strike(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                DropForced();
                for (uint32 n = 0; n < kArmedHits; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                }
                p.CastSpell(&camel, spell, true);
                DropForced();
                p.Combat().AttackStop();
            }

            /// The whole seconds left of his Scarlet Fever on `unit`; -1 without it.
            static int32 Left(Player const& p, Unit const& unit)
            {
                SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(kDebuff, p.GetObjectGuid());
                return holder ? holder->GetAuraDuration() / 1000 : -1;
            }

            static std::string Fever(Player const& p, Unit const& unit)
            {
                if (!unit.Auras().GetSpellAuraHolder(kDebuff, p.GetObjectGuid()))
                {
                    return "none";
                }
                return std::to_string(AmountOf(unit, kDebuff, EFFECT_INDEX_0, p.GetObjectGuid())) + "/" +
                       std::to_string(Left(p, unit));
            }

            std::string m_strike;
            std::string m_outbreak;
            std::string m_pest;
            std::string m_again;
            int32 m_left = 100;
            bool m_armed = false;
            bool m_clean = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightScarletFeverScenarios(Runner& r)
    {
        r.Register(new DeathKnightScarletFever());
    }
}
