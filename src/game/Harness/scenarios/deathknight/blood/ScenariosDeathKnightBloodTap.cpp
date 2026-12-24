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
 * @file ScenariosDeathKnightBloodTap.cpp
 * @brief The death runes of Blood Tap (2226) and of Blood of the North (2228).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenarios below stage (Spell.dbc).
        constexpr uint32 kBloodStrike = 45902;
        constexpr uint32 kBloodTap = 45529;
        constexpr uint32 kBloodOfTheNorth = 54637;

        // --- 2226 --------------------------------------------------------------------------------------------------

        /**
         * S2226 `deathknight-blood-tap`: a two-hander. The blood runes spent with 6000 and 10000 ms left, Blood Tap
         * 45529 cast, then Blood Strike 45902 with slot 1 still spent, then Blood Tap's aura removed, all in one act
         * so that nothing recharges in between. `told` counts SMSG_ADD_RUNE_POWER of the Blood Tap. Then, with all
         * runes ready again, a second Blood Tap, Blood of the North 54637 on him while it lasts, and Blood Tap removed:
         * `north` is the runes left.
         */
        class DeathKnightBloodTap : public DeathKnightProofScenario
        {
        public:
            DeathKnightBloodTap() : DeathKnightProofScenario("deathknight-blood-tap", 2226, "bloodTap") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBloodStrike, kBloodTap }; }

            bool TakesDamage() const override { return true; }      // Blood Tap costs health

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 45529: 49 fields, fnv 3db51b8f
{ 45529, { { "eff0.present", 1 }, { "eff0.Effect", 146 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 249 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54637: 49 fields, fnv 6f476ebc
{ 54637, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 249 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 249 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                ReadyCast(*p, kBloodTap);
                SetRune(*p, 0, RUNE_BLOOD, 6000);
                SetRune(*p, 1, RUNE_BLOOD, kRuneMs);

                size_t from = m_rec.Packets().size();
                p->CastSpell(p, kBloodTap, false);
                m_tapWent = p->Auras().HasAura(kBloodTap);
                m_told = PacketsSince(m_rec, from, SMSG_ADD_RUNE_POWER);
                m_tap = RuneText(ReadRunes(*p));

                ReadyAgain(*p, kBloodStrike);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                from = m_rec.Packets().size();
                p->CastSpell(camel, kBloodStrike, false);
                m_spent = CastsSince(m_rec, from, *p, kBloodStrike) ? RuneText(ReadRunes(*p)) : "refused";

                p->Auras().RemoveAurasDueToSpell(kBloodTap);
                m_end = RuneText(ReadRunes(*p));

                ReadyCast(*p, kBloodTap);
                p->CastSpell(p, kBloodTap, false);
                m_tapWent = m_tapWent && p->Auras().HasAura(kBloodTap);
                p->CastSpell(p, kBloodOfTheNorth, true);
                p->Auras().RemoveAurasDueToSpell(kBloodTap);
                m_north = RuneText(ReadRunes(*p));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_tapWent)
                {
                    return "INVALID(the two-hander or Blood Tap did not hold)";
                }
                std::string const value = "tap=" + m_tap + ",spent=" + m_spent + ",end=" + m_end +
                                          ",told=" + std::to_string(m_told) + ",north=" + m_north;
                bool const ok = value == "tap=DbUUFF,spent=dbUUFF,end=bbUUFF,told=1,north=DDUUFF";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Blood Tap readies a spent blood rune and makes it a death rune while it lasts)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            std::string m_tap;
            std::string m_spent;
            std::string m_end;
            std::string m_north;
            uint32 m_told = 0;
            bool m_tapWent = false;
            bool m_armed = false;
        };

        // --- 2228 --------------------------------------------------------------------------------------------------

        /**
         * S2228 `deathknight-blood-of-the-north`: a two-hander, Blood of the North 54637 (both blood runes are death
         * runes). Blood Strike 45902 once, then slot 0 readied as the rune it is and a second one.
         */
        class DeathKnightBloodOfTheNorth : public DeathKnightProofScenario
        {
        public:
            DeathKnightBloodOfTheNorth()
                : DeathKnightProofScenario("deathknight-blood-of-the-north", 2228, "bloodOfTheNorth") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBloodStrike }; }

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 54637: 49 fields, fnv 6f476ebc
{ 54637, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 249 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 249 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                ReadyRunes(*p);
                p->CastSpell(p, kBloodOfTheNorth, true);
                m_start = RuneText(ReadRunes(*p));
                m_once = Strike(*p, *camel);
                SetRune(*p, 0, p->GetRuneMgr().GetCurrentRune(0), 0);
                m_twice = Strike(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || m_start != "DDUUFF")
                {
                    return "INVALID(the two-hander did not hold, or the blood runes did not turn)";
                }
                std::string const value = "start=" + m_start + ",once=" + m_once + ",twice=" + m_twice;
                return value + (value == "start=DDUUFF,once=dDUUFF,twice=dDUUFF" ? "(OK: " : "(BUG: ") +
                       "the death runes of Blood of the North stay death runes when spent)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            /// One Blood Strike that hits, and the runes after it.
            std::string Strike(Player& p, Creature& camel)
            {
                ReadyAgain(p, kBloodStrike);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kBloodStrike, false);
                return CastsSince(m_rec, from, p, kBloodStrike) ? RuneText(ReadRunes(p)) : "refused";
            }

            std::string m_start;
            std::string m_once;
            std::string m_twice;
            bool m_armed = false;
        };
    }

    void RegisterDeathKnightBloodTapScenarios(Runner& r)
    {
        r.Register(new DeathKnightBloodTap());
        r.Register(new DeathKnightBloodOfTheNorth());
    }
}
