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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinSealOfRighteousness.cpp
 * @brief The scenario of Seal of Righteousness (2020): the damage of its strike (25742) at the two staged weapons,
 * whole
 * from the text's product and not cut to a whole number before the weapon's speed multiplies it.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /**
         * S2020 `paladin-seal-of-righteousness`: a level 85 human paladin with no talents, 2000 spell power, and a
         * Camel three yards ahead. Four steps 2.5 s apart, each acting at its start, Seal of Righteousness entered at
         * step 0 and his attack power written to its field (the multiplier and the bonus on it taken off) as the
         * first whole number from 9000 up that gives 0.011 AP + 0.022 SP a fraction of 0.6 to 0.95 at his Holy spell
         * power: the weapon's speed times the whole number the old arm cut it to differs from the speed times the
         * number at both speeds:
         *  - 1: the two-hander (3.6 s) equipped, one white swing forced to a plain hit (every roll of the swing and of
         *    the strike made a plain hit); 2: the one-hander (2.6 s) and a shield, the same swing; 3: nothing.
         * Each strike is read from its damage log (25742: its amount before the Camel's taken bonus, which a Camel of
         * no Holy resistance leaves whole) against the number the text gives, `$MWS*(0.011*$AP+0.022*$SPH)`, reckoned
         * in float from the unhasted base speed, the attack power and the Holy spell power the act read.
         *
         * `sealOfRighteousness`: `dmg3.6=<the strike with the two-hander>,dmg2.6=<with the one-hander>`. OK at the
         * numbers the text gives (the detail names them and the old arm's cut numbers): the weapon's speed times the
         * text's whole product. At the W1a master the damage is the cut one (BUG). INVALID when the staged powers give
         * the cut and the whole product the same number.
         */
        class PaladinSealOfRighteousness : public PaladinSealScenario
        {
        public:
            PaladinSealOfRighteousness()
                : PaladinSealScenario("paladin-seal-of-righteousness", 2020, "sealOfRighteousness") {}

        protected:
            /// Holy spell power for the text's other term.
            int32 SpellPower() const override { return kSpellPower; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return PaladinPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act (the swing's, the cast's, the seal's own spells') was made by its read, 300
                    // ms
                    // after it: what is left armed is dropped
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kSetupStep)
                {
                    SealsOff(*p);
                    reads["seal"] = EnterSeal(*p, kSealOfRighteousness) ? 1 : 0;
                    return;
                }
                if (k > kOneHandStep)
                {
                    return;
                }
                bool const hands = k == kTwoHandStep ? GiveTwoHander(*p) != NULL : GiveOneHandAndShield(*p);
                reads["hands"] = hands ? 1 : 0;
                HoldWeaponDamage(*p);
                int32 const spellPower = std::max(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0);
                int32 const power = PowerWithAFraction(spellPower);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, power);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                p->SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
                reads["ap"] = int64(p->GetTotalAttackPowerValue(BASE_ATTACK));
                reads["sp"] = int64(spellPower);
                reads["speedMs"] = int64(p->GetAttackTime(BASE_ATTACK));
                WhiteHit(*p, *camel);
                m_rec.Note("step " + U(k) + ": weapon speed " + U(uint32(reads["speedMs"])) + " ms, attack power " +
                           U(uint32(reads["ap"])) + ", Holy spell power " + U(uint32(reads["sp"])));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kSetupStep, "seal") != 1 || Kept(st, kTwoHandStep, "hands") != 1 ||
                    Kept(st, kOneHandStep, "hands") != 1)
                {
                    return "INVALID(his gear or Seal of Righteousness did not hold; the notes name which)";
                }
                std::string amounts[2];
                bool ok = true;
                bool apart = true;
                std::string wants;
                std::string cuts;
                uint32 const steps[2] = { kTwoHandStep, kOneHandStep };
                for (uint32 i = 0; i < 2; ++i)
                {
                    std::vector<std::string> const logs = HitAmounts(steps[i], kStrike);
                    amounts[i] = logs.size() == 1 ? logs[0] : std::string(logs.empty() ? "none" : "many");
                    int64 const speedMs = Kept(st, steps[i], "speedMs");
                    int64 const power = Kept(st, steps[i], "ap");
                    int64 const spell = Kept(st, steps[i], "sp");
                    int64 const whole = TextDamage(speedMs, power, spell);
                    int64 const cut = CutDamage(speedMs, power, spell);
                    apart = apart && whole > cut;
                    ok = ok && amounts[i] == std::to_string(whole);
                    wants += (i ? "/" : "") + std::to_string(whole);
                    cuts += (i ? "/" : "") + std::to_string(cut);
                }
                if (!apart)
                {
                    return "INVALID(the staged powers give the cut and the whole product too close together: " +
                           wants + " against " + cuts + ")";
                }
                std::string const value = "dmg3.6=" + amounts[0] + ",dmg2.6=" + amounts[1];
                std::string const detail =
                    "the strike is the weapon's speed times 0.011 of his attack power plus 0.022 of his Holy spell "
                    "power, whole: " + wants + " wanted (3.6 s / 2.6 s), where the old arm's cut gave " + cuts;
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The first whole attack power from 9000 up that gives 0.011 AP + 0.022 SP, in float, a fraction of 0.6 to
            /// 0.95 at the Holy spell power `spellPower`.
            static int32 PowerWithAFraction(int32 spellPower)
            {
                for (int32 power = 9000; power < 12000; ++power)
                {
                    float const sum = kAttackPowerShare * float(power) + kSpellPowerShare * float(spellPower);
                    float const fraction = sum - std::floor(sum);
                    if (fraction >= 0.6f && fraction <= 0.95f)
                    {
                        return power;
                    }
                }
                return 9000;
            }

            /// The strike the text gives: the weapon's speed in seconds times the sum, whole, in float.
            static int64 TextDamage(int64 speedMs, int64 attackPower, int64 spellPower)
            {
                float const speed = float(speedMs) / 1000.0f;
                return int64(speed * (kAttackPowerShare * float(attackPower) + kSpellPowerShare * float(spellPower)));
            }

            /// The strike the old arm gave: the sum cut to a whole number, then the speed in milliseconds over 1000.
            static int64 CutDamage(int64 speedMs, int64 attackPower, int64 spellPower)
            {
                int32 const cut = int32(float(attackPower) * kAttackPowerShare + kSpellPowerShare * float(spellPower));
                return speedMs * cut / 1000;
            }

            /// 20154's text: $MWS*(0.011*$AP+0.022*$SPH).
            static constexpr float kAttackPowerShare = 0.011f;
            static constexpr float kSpellPowerShare = 0.022f;
            /// Seal of Righteousness' strike.
            static constexpr uint32 kStrike = 25742;
            static constexpr int32 kSpellPower = 2000;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kTwoHandStep = 1;
            static constexpr uint32 kOneHandStep = 2;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterPaladinSealOfRighteousnessScenarios(Runner& r)
    {
        r.Register(new PaladinSealOfRighteousness());
    }
}
