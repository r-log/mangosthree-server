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
 * @file ScenariosDeathKnightFortyFiveSeconds.cpp
 * @brief The "once every 45 sec" of Will of the Necropolis and of Kiss of Death (2361).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2361 `deathknight-once-in-45-seconds`: a maximum health of 100000 and the Camel's swings of 1000. For Will
         * of the Necropolis (rank 3, a swing at 30000 health, the cut 81162 read) and then for the tier 13 two piece
         * bonus 105552 (a swing at 35000, Kiss of Death 105582 read), with the started aura taken off before each:
         *  - `first`: whether it starts at the first crossing;
         *  - `again`: at a second one after the talent or the bonus was taken off and put on again;
         *  - `later`: at a third after that and after the started spell's cooldown was taken away.
         *
         * OK `will=yes/no/yes,kiss=yes/no/yes`. BUG where the 45 s live in the talent's or the bonus's own aura:
         * `will=yes/yes/yes,kiss=yes/yes/yes`.
         */
        class DeathKnightOnceIn45Seconds : public DeathKnightProofScenario
        {
        public:
            DeathKnightOnceIn45Seconds()
                : DeathKnightProofScenario("deathknight-once-in-45-seconds", 2361, "deathknightOnceIn45Seconds") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kWillRank3 }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kActMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 81164: 26 fields, fnv 29e8f197
{ 81164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectTriggerSpell", 81162 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81162: 26 fields, fnv bc3a5be3
{ 81162, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96171: 26 fields, fnv fa35cb84
{ 96171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 134217728 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105552: 49 fields, fnv 0c0ad4e8
{ 105552, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.EffectTriggerSpell", 105582 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 45 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 105582: 49 fields, fnv 3db51b8f
{ 105582, { { "eff0.present", 1 }, { "eff0.Effect", 146 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 249 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                bool const will = k < kKiss;
                uint32 const source = will ? kWillRank3 : kTierThirteenTwo;
                uint32 const started = will ? kWillCut : kKissOfDeath;
                uint32 const turn = will ? k : k - kKiss;

                if (k == kKiss)
                {
                    p->CastSpell(p, kTierThirteenTwo, true);
                }
                else if (turn)
                {
                    p->Auras().RemoveAurasDueToSpell(source);
                    p->CastSpell(p, source, true);
                }
                if (turn == 2)
                {
                    p->Casting().RemoveSpellCooldown(started, true);
                }
                p->Auras().RemoveAurasDueToSpell(started);

                bool const staged = StageMaxHealth(*p, kMaxHealth) == kMaxHealth && CamelDamage(*camel, kSwing) &&
                                    NoArmor(*p);
                StagedWarriorScenario::CamelSwing const swing =
                    SwingFrom(*camel, *p, will ? kWillHealth : kKissHealth, m_rec);
                m_staged = m_staged && staged && swing.logged && swing.damage > 0 && p->Auras().HasAura(source);
                m_started[k] = Word(p->Auras().HasAura(started));
                m_rec.Note("step " + U(k) + ": " + U(started) + " started: " + m_started[k]);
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
                    return "INVALID(the talent, the set bonus or a swing did not hold)";
                }
                std::string const value = "will=" + m_started[0] + "/" + m_started[1] + "/" + m_started[2] +
                                          ",kiss=" + m_started[3] + "/" + m_started[4] + "/" + m_started[5];
                return value + (value == "will=yes/no/yes,kiss=yes/no/yes" ? "(OK: " : "(BUG: ") +
                       "once in 45 s, whatever becomes of the talent or the set bonus)";
            }

        private:
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kKiss = 3;                  ///< the first step of Kiss of Death
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kWillHealth = 30000;        ///< any swing takes him below 30 percent
            static constexpr uint32 kKissHealth = 35000;        ///< any swing takes him below 35 percent, not 30
            static constexpr uint32 kSwing = 1000;
            static constexpr uint32 kWillRank3 = 81164;
            static constexpr uint32 kWillCut = 81162;
            static constexpr uint32 kTierThirteenTwo = 105552;
            static constexpr uint32 kKissOfDeath = 105582;

            std::string m_started[kSteps];
            bool m_staged = true;
        };
    }

    void RegisterDeathKnightFortyFiveSecondsScenarios(Runner& r)
    {
        r.Register(new DeathKnightOnceIn45Seconds());
    }
}
