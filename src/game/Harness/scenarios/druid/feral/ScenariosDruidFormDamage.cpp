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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidFormDamage.cpp
 * @brief The damage a feral form swings for (2378) and the attack power its Agility gives (2379).
 */

namespace Harness
{
    namespace
    {
        /// Cat and Bear Form with what they cast (3025; 1178, 21178).
        std::vector<SpellPrint> FeralPrints(std::vector<SpellPrint> extras = std::vector<SpellPrint>())
        {
            std::vector<SpellPrint> const forms =
            {
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            extras.insert(extras.end(), forms.begin(), forms.end());
            return DruidPrints(extras);
        }

        /**
         * S2378 `druid-form-weapon`: a level 85 night elf druid with no talents holds a polearm (3.6 s) and then a
         * staff (2.0 s), each with its damage held to one value W, and takes Cat Form and Bear Form with it. Then, a
         * cat with the staff, he takes the polearm in hand.
         *
         * `polearm=<cat>/<bear>,staff=<cat>/<bear>,swap=<cat>`: the main hand's damage field less what his attack
         * power adds at the form's speed (attack power / 14 x seconds), in thousandths of W. OK at
         * `polearm=278/694,staff=500/1250,swap=278`: the weapon's damage per second times the form's speed, 1.0 s in
         * Cat Form and 2.5 s in Bear Form, and a weapon swapped in the form counts at once. BUG on a tree that divides
         * W by the form's own time in Cat Form and adds W / 2.5 to that in Bear Form (1000/800), and that leaves the
         * field at bare hands after the swap (0).
         */
        class DruidFormWeapon : public DruidProofScenario
        {
        public:
            DruidFormWeapon() : DruidProofScenario("druid-form-weapon", 2378, "druidFormWeapon") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override { return FeralPrints(); }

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
                std::string const polearm = WeaponParts(*p, kPolearm);
                std::string const staff = WeaponParts(*p, kStaff);
                std::string const swap = SwapInCat(*p, kPolearm);
                EnterForm(*p, 0);
                m_value = "polearm=" + polearm + ",staff=" + staff + ",swap=" + swap;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a weapon or a form did not hold)";
                }
                bool const ok = m_value == "polearm=278/694,staff=500/1250,swap=278";
                std::string const detail = "a feral form swings for the weapon's damage per second times its speed";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            /// `<cat>/<bear>` for the weapon `entry`, its damage held to one value in caster form.
            std::string WeaponParts(Player& p, uint32 entry)
            {
                EnterForm(p, 0);
                m_staged = GiveWeapon(p, entry) != NULL && m_staged;
                HoldWeaponDamage(p);
                float const held = p.GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE);
                m_staged = held > 0.0f && m_staged;
                std::string parts;
                for (uint32 form : { kCat, kBear })
                {
                    m_staged = EnterForm(p, form) && m_staged;
                    parts += (parts.empty() ? "" : "/") + std::to_string(WeaponPart(p, held));
                }
                return parts;
            }

            /// The part of the weapon `entry` in the damage field right after a cat took it in hand.
            std::string SwapInCat(Player& p, uint32 entry)
            {
                m_staged = EnterForm(p, kCat) && m_staged;
                m_staged = GiveWeapon(p, entry) != NULL && m_staged;
                return std::to_string(WeaponPart(p, p.GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE)));
            }

            /// The maximum damage field less attack power's share, the damage modifiers taken back out, in thousandths
            /// of `held`.
            int64 WeaponPart(Player& p, float held)
            {
                UnitMods const mod = UNIT_MOD_DAMAGE_MAINHAND;
                float const seconds = float(p.GetAttackTime(BASE_ATTACK)) / 1000.0f;
                float const power = p.GetTotalAttackPowerValue(BASE_ATTACK);
                float const field = p.GetFloatValue(UNIT_FIELD_MAXDAMAGE);
                float const weapon = (field / p.GetModifierValue(mod, TOTAL_PCT) -
                                      p.GetModifierValue(mod, TOTAL_VALUE)) / p.GetModifierValue(mod, BASE_PCT) -
                                     p.GetModifierValue(mod, BASE_VALUE) - power / 14.0f * seconds;
                m_rec.Note(FormOf(p) + ": damage field " + std::to_string(field) + ", attack power " +
                           std::to_string(power) + ", speed " + std::to_string(seconds) + ", weapon " +
                           std::to_string(held) + " leaves " + std::to_string(weapon));
                return held > 0.0f ? int64(std::llround(double(weapon) * 1000.0 / double(held))) : -1;
            }

            std::string m_value;
            bool m_staged = true;
        };

        /**
         * S2379 `druid-form-attack-power`: a level 85 night elf druid with no talents reads his base attack power in
         * caster form, then in Cat, Bear and Travel Form.
         *
         * `cat=<n>,bear=<n>,travel=<n>`: the form's base attack power less the caster's, in hundredths of
         * (Agility - 10). OK at `cat=200,bear=200,travel=0`: 2 attack power for each Agility above 10 in Cat and Bear
         * Form (patch 4.2.0), none in Travel Form. BUG on a tree that gives 1 (100/100).
         */
        class DruidFormAttackPower : public DruidProofScenario
        {
        public:
            DruidFormAttackPower() : DruidProofScenario("druid-form-attack-power", 2379, "druidFormAttackPower") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return FeralPrints({
// 783: 49 fields, fnv 85574697
{ 783, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5419: 26 fields, fnv 8adc3189
{ 5419, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                m_staged = EnterForm(*p, 0);
                int64 const caster = p->GetInt32Value(UNIT_FIELD_ATTACK_POWER);
                std::string const cat = Gain(*p, kCat, caster);
                std::string const bear = Gain(*p, kBear, caster);
                std::string const travel = Gain(*p, kTravel, caster);
                EnterForm(*p, 0);
                m_value = "cat=" + cat + ",bear=" + bear + ",travel=" + travel;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a form did not hold or his Agility is 10 or less)";
                }
                bool const ok = m_value == "cat=200,bear=200,travel=0";
                std::string const detail = "2 attack power for each Agility above 10 in Cat and Bear Form";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            /// The base attack power of `form` less `caster`, in hundredths of (Agility - 10).
            std::string Gain(Player& p, uint32 form, int64 caster)
            {
                m_staged = EnterForm(p, form) && m_staged;
                int64 const power = p.GetInt32Value(UNIT_FIELD_ATTACK_POWER);
                int64 const agility = int64(p.GetStat(STAT_AGILITY)) - 10;
                m_staged = agility > 0 && m_staged;
                m_rec.Note(FormOf(p) + ": base attack power " + std::to_string(power) + ", in caster form " +
                           std::to_string(caster) + ", Agility above 10 " + std::to_string(agility));
                return std::to_string(agility > 0 ? (power - caster) * 100 / agility : -1);
            }

            std::string m_value;
            bool m_staged = true;
        };
    }

    void RegisterDruidFormDamageScenarios(Runner& r)
    {
        r.Register(new DruidFormWeapon());
        r.Register(new DruidFormAttackPower());
    }
}
