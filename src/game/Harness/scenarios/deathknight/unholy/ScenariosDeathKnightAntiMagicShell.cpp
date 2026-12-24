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
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightAntiMagicShell.cpp
 * @brief The scenario of Anti-Magic Shell (2274): what the shell takes of magic blows, its end and its runic power.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2274 `deathknight-anti-magic-shell`: a level 85 human death knight with his maximum health set to 100000 and
         * a Camel three yards ahead, whose shadow damage is put through the absorbs by call
         * (UnitCombat::CalculateDamageAbsorbAndResist). One step (at 0.3 s):
         *  1. the shell 48707 cast on him, a blow of 20000 and the amounts its two effects hold then, blows of 80000 and
         *     10000, and whether the shell still stands;
         *  2. the shell cast anew, his runic power at 0, a blow of 2000 and the runic power it gave;
         *  3. Magic Suppression 49611 put on him, the shell cast anew, his runic power at 0, the same blow, the runic
         *     power and what the blow left.
         *
         * `took=<a>/<b>/<c>,shown=<effect 0>/<effect 1>,held=<yes|no>,power=<tenths>,talent=<tenths>,
         * suppress=<left of the last blow>`. OK at
         * `took=5000/45000/10000,shown=75/35000,held=no,power=0,talent=400,suppress=0`: 75 percent of each blow up to a
         * pool of half the maximum, the share and the pool left shown apart, runic power only with the talent, and with
         * it the whole blow taken.
         */
        class DeathKnightAntiMagicShell : public DeathKnightProofScenario
        {
        public:
            DeathKnightAntiMagicShell()
                : DeathKnightProofScenario("deathknight-anti-magic-shell", 2274, "antiMagicShell") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 48707: 49 fields, fnv 52cb22f8
{ 48707, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 267 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49088: 26 fields, fnv 807c9e56
{ 49088, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49224: 26 fields, fnv d96d8766
{ 49224, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49611: 26 fields, fnv a74d1755
{ 49611, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                m_health = StageMaxHealth(*p, kMaxHealth);

                PutShell(*p);
                m_first = Blow(*p, *camel, 20000);
                m_share = AmountOf(*p, kShell, EFFECT_INDEX_0);
                m_pool = AmountOf(*p, kShell, EFFECT_INDEX_1);
                m_second = Blow(*p, *camel, 80000);
                m_third = Blow(*p, *camel, 10000);
                m_held = p->Auras().HasAura(kShell);

                PutShell(*p);
                SetRunicPower(*p, 0);
                m_plainTaken = Blow(*p, *camel, kPowerBlow);
                m_power = RunicPower(*p);

                p->CastSpell(p, kSuppression, true);
                m_talentHeld = p->Auras().HasAura(kSuppression);
                PutShell(*p);
                SetRunicPower(*p, 0);
                m_suppressed = Blow(*p, *camel, kPowerBlow);
                m_talentPower = RunicPower(*p);
                p->Auras().RemoveAurasDueToSpell(kSuppression);
                p->Auras().RemoveAurasDueToSpell(kShell);

                m_rec.Note("maximum health " + U(m_health) + ", blows taken " + U(m_first) + "/" + U(m_second) + "/" +
                           U(m_third) + ", amounts after the first " + std::to_string(m_share) + "/" +
                           std::to_string(m_pool) + ", shell held " + Word(m_held) + ", plain blow left " + U(m_plainTaken) +
                           " for " + U(m_power) + " tenths, with the talent " + Word(m_talentHeld) + " left " +
                           U(m_suppressed) + " for " + U(m_talentPower) + " tenths");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || m_health != kMaxHealth || !m_talentHeld)
                {
                    return "BUG(the step did not run or the stage did not hold)";
                }
                std::string const value = "took=" + std::to_string(m_first) + "/" + std::to_string(m_second) + "/" +
                                          std::to_string(m_third) + ",shown=" + std::to_string(m_share) + "/" +
                                          std::to_string(m_pool) + ",held=" + Word(m_held) + ",power=" +
                                          std::to_string(m_power) + ",talent=" + std::to_string(m_talentPower) +
                                          ",suppress=" + std::to_string(m_suppressed);
                bool const ok = m_first == 5000 && m_second == 45000 && m_third == 10000 && m_share == 75 &&
                                m_pool == 35000 && !m_held && m_power == 0 && m_talentPower == 400 && m_suppressed == 0;
                std::string const detail = "75 percent of a blow up to half the maximum health, then the shell ends; "
                                           "runic power only with Magic Suppression";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The shell cast anew: its own cooldown would refuse the second cast.
            static void PutShell(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kShell);
                p.Casting().RemoveSpellCooldown(kShell, true);
                p.CastSpell(&p, kShell, true);
            }

            /// What a shadow blow of `damage` from the Camel leaves after the resist and the absorbs.
            static uint32 Blow(Player& p, Creature& camel, uint32 damage)
            {
                uint32 absorbed = 0, resisted = 0;
                p.Combat().CalculateDamageAbsorbAndResist(&camel, SPELL_SCHOOL_MASK_SHADOW, SPELL_DIRECT_DAMAGE,
                                                          damage, &absorbed, &resisted, false);
                return damage - absorbed - resisted;
            }

            static constexpr uint32 kShell = 48707;
            static constexpr uint32 kSuppression = 49611;
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kPowerBlow = 2000;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            uint32 m_health = 0;
            uint32 m_first = 0;
            uint32 m_second = 0;
            uint32 m_third = 0;
            uint32 m_plainTaken = 0;
            uint32 m_suppressed = 0;
            uint32 m_power = 0;
            uint32 m_talentPower = 0;
            int32 m_share = 0;
            int32 m_pool = 0;
            bool m_held = false;
            bool m_talentHeld = false;
        };
    }

    void RegisterDeathKnightAntiMagicShellScenarios(Runner& r)
    {
        r.Register(new DeathKnightAntiMagicShell());
    }
}
