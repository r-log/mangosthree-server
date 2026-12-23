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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRageRefund.cpp
 * @brief The scenario of the rage an avoided ability gives back (1982).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296,
        /// Two-Handed Weapon Specialization 12712, Strikes of Opportunity 76838, War Academy rank 3 84572) and of what
        /// the scenario casts or puts (Heroic Strike 78, Execute 5308, Divine Shield 642), as prints.py writes them
        /// from the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& RageRefundPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12712: 26 fields, fnv c15687bd
{ 12712, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76838: 49 fields, fnv d9a90c41
{ 76838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074580685 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 220 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5308: 49 fields, fnv 83719c47
{ 5308, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 57 }, { "eff0.EffectChainAmplitude", 1050253722 }, { "eff0.EffectRealPointsPerLevel", 1059850289 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 642: 72 fields, fnv 4b59fac0
{ 642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S1982 `warrior-rage-refund`: a level 85 human warrior in Battle Stance with a two-hander, the Arms staging, and
         * a Camel three yards ahead, both held in combat in the act of each cast (out of combat his rage would decay
         * before it is read). In each act his rage is set to 100 (1000 tenths), the cast's cooldown taken off, the roll
         * armed, the spell cast by call at the Camel from his own spell list, and his rage read right after it; the rage
         * the cast spent is what he held less what is left, in tenths. The casts:
         *  - Mortal Strike (12294, cost 200) at the Camel with a dodge, then a parry, then a miss forced on the special
         *    attack's hit roll (Force with SpecialHit);
         *  - Mortal Strike at the Camel under Divine Shield (642, put on it by call, taken off after), a dodge forced: the immunity is checked first, so
         *    a shield that did not hold would read 40;
         *  - Heroic Strike (78, cost 300) with a parry forced;
         *  - Execute (5308, cost 100 and up to 200 more) with a parry forced, the Camel's health set to 15% of its
         *    maximum, in the same act.
         *
         * A rage ability that missed or was dodged or parried costs 20% of its rage (the retail 4.3.4 sniff, build 15595:
         * ten clean avoided casts spent 0.16 to 0.19 of the cost and reported 0.80 to 0.83 of it left); a full immunity
         * gave back 0.01 to 0.08 and costs it all. An avoided Execute spends its extra rage (the capture's one parried
         * Execute).
         *
         * `rage`: `ms=<spent by the dodge>/<the parry>/<the miss>/<the immune>,hs=<spent>,execute=<spent>`, in tenths. OK at
         * `ms=40/40/40/200,hs=60,execute=220`: 20% of the cost, and the immune cast in full; the avoided Execute spends 20
         * of its base 100 and its extra 200. The master gave nothing back: `ms=200/200/200/200,hs=300,execute=100` (BUG).
         */
        class WarriorRageRefund : public WarriorStrikeScenario
        {
        public:
            WarriorRageRefund() : WarriorStrikeScenario("warrior-rage-refund", 1982, "rageRefund") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ArmsTalents({ kWarAcademyRank3 });
            }

            std::vector<uint32> KitSpells() const override { return { kMortalStrike, kHeroicStrike, kExecute }; }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return RageRefundPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                uint32 const spell = k < 4 ? kMortalStrike : (k == 4 ? kHeroicStrike : kExecute);
                Combat::ForcedOutcome const forced[kSteps] = { Combat::ForcedOutcome::Dodge, Combat::ForcedOutcome::Parry,
                                                               Combat::ForcedOutcome::Miss, Combat::ForcedOutcome::Dodge,
                                                               Combat::ForcedOutcome::Parry, Combat::ForcedOutcome::Parry };
                HoldInCombat(*p, *camel);
                SetRage(*p, kRageBefore);
                DropForced();
                ReadyAgain(*p, spell);
                camel->SetHealth(k == 5 ? camel->GetMaxHealth() * 15 / 100 : camel->GetMaxHealth());
                if (k == 5)
                {
                    // the state its next update would set: the cast is in this act, so no update comes between
                    camel->Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                }
                if (k == 3)
                {
                    PutAura(camel, kDivineShield, camel);
                }
                Force(*p, Combat::ForcedRoll::SpecialHit, forced[k]);
                p->CastSpell(camel, spell, false);
                m_spent[k] = int64(kRageBefore) - int64(p->GetPower(POWER_RAGE));
                DropForced();
                if (k == 3)
                {
                    camel->Auras().RemoveAurasDueToSpell(kDivineShield);
                }
                m_rec.Note("cast " + U(k) + " of " + U(spell) + ": his rage " + U(kRageBefore) + " before, " + U(p->GetPower(POWER_RAGE)) +
                           " after, the Camel at " + U(uint32(uint64(camel->GetHealth()) * 100 / camel->GetMaxHealth())) + "% of its health");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const value = "ms=" + std::to_string(m_spent[0]) + "/" + std::to_string(m_spent[1]) + "/" +
                                          std::to_string(m_spent[2]) + "/" + std::to_string(m_spent[3]) + ",hs=" +
                                          std::to_string(m_spent[4]) + ",execute=" + std::to_string(m_spent[5]);
                // 20% of the cost for a dodge, a parry and a miss, all of it for an immunity; Execute's 20% of its 100
                // and the 200 extra rage it takes
                bool const ok = m_spent[0] == 40 && m_spent[1] == 40 && m_spent[2] == 40 && m_spent[3] == 200 &&
                                m_spent[4] == 60 && m_spent[5] == 220;
                std::string const detail =
                    "a rage ability that missed or was dodged or parried gives 80% of its cost back, a full immunity gives none, and "
                    "an avoided Execute spends its extra rage as the retail 4.3.4 sniff shows";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kExecute = 5308;
            static constexpr uint32 kDivineShield = 642;
            static constexpr uint32 kWarAcademyRank3 = 84572;           ///< War Academy (10134), rank 3: tier 0
            static constexpr uint32 kRageBefore = 1000;
            static constexpr uint32 kStepMs = 500;
            static constexpr size_t kSteps = 6;

            bool m_weapon = false;
            int64 m_spent[kSteps] = {};
        };
    }

    void RegisterWarriorRageRefundScenarios(Runner& r)
    {
        r.Register(new WarriorRageRefund());
    }
}
