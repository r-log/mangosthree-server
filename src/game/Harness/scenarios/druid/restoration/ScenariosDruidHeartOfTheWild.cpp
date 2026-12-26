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
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidHeartOfTheWild.cpp
 * @brief Heart of the Wild (2380): the stamina it adds in Bear Form and the attack power it adds in Cat Form.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2380 `druid-heart-of-the-wild`: a level 85 night elf druid with Heart of the Wild rank 3 (17005) and no
         * other talent takes Bear Form, Cat Form and caster form again. Then a second druid without it takes Bear
         * Form and learns it there, drops it, takes Cat Form and learns it there. Both get 10000 stamina first, so
         * that a whole percent is not lost to rounding.
         *
         * `bear=<stamina>,cat=<multiplier>,caster=<stamina>:<multiplier>,late=<bear stamina>:<cat multiplier>`:
         * stamina in percent of the same druid's caster form, the attack power multiplier field in percent. OK at
         * `bear=127,cat=10,caster=100:0,late=127:10`: Bear Form's 20 percent and the talent's 6 multiplied, 10 percent
         * attack power in Cat Form, nothing outside them, and the same for a talent learned in the form. BUG on a tree
         * that gives the talent no effect in a form (`bear=120,cat=0,caster=100:0,late=120:0`).
         */
        class DruidHeartOfTheWild : public DruidProofScenario
        {
        public:
            DruidHeartOfTheWild() : DruidProofScenario("druid-heart-of-the-wild", 2380, "druidHeartOfTheWild") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return DruidTalents({ kHeartOfTheWild });
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            /// The talent with its tree's spells (18562, 85101, 87305, 96429, the mastery 77495) and the two forms.
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 17005: 72 fields, fnv 14cb73c5
{ 17005, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                m_staged = p->Auras().HasAura(kHeartOfTheWild) && EnterForm(*p, 0);
                int64 const stamina = Stamina(*p);
                m_staged = EnterForm(*p, kBear) && m_staged;
                int64 const bear = Percent(*p, stamina);
                m_staged = EnterForm(*p, kCat) && m_staged;
                int64 const cat = Multiplier(*p);
                m_staged = EnterForm(*p, 0) && m_staged;
                std::string const caster = std::to_string(Percent(*p, stamina)) + ":" + std::to_string(Multiplier(*p));
                std::string const late = Late();
                GroupBreak(*p);
                m_value = "bear=" + std::to_string(bear) + ",cat=" + std::to_string(cat) + ",caster=" + caster +
                          ",late=" + late;
                m_rec.Note(m_value);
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
                    return "INVALID(the talent, a form or the second druid did not hold)";
                }
                bool const ok = m_value == "bear=127,cat=10,caster=100:0,late=127:10";
                std::string const detail = "Heart of the Wild adds stamina in Bear Form and attack power in Cat Form";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHeartOfTheWild = 17005;
            static constexpr float kExtraStamina = 10000.0f;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            /// `unit`'s stamina, after kExtraStamina is put on him.
            static int64 Stamina(Player& unit)
            {
                unit.HandleStatModifier(UNIT_MOD_STAT_STAMINA, BASE_VALUE, kExtraStamina, true);
                return int64(unit.GetStat(STAT_STAMINA));
            }

            /// His stamina in percent of `caster`, rounded.
            static int64 Percent(Unit const& unit, int64 caster)
            {
                return caster > 0 ? (int64(unit.GetStat(STAT_STAMINA)) * 100 + caster / 2) / caster : -1;
            }

            /// His melee attack power multiplier field, in percent.
            static int64 Multiplier(Unit const& unit)
            {
                return int64(std::lround(unit.GetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER) * 100.0f));
            }

            /// `<bear stamina>:<cat multiplier>` of a second druid who learns the talent while each form is worn.
            std::string Late()
            {
                Player* mate = FriendCaster(CLASS_DRUID);
                if (!mate)
                {
                    m_staged = false;
                    return "none";
                }
                int64 const stamina = Stamina(*mate);
                m_staged = !mate->Auras().HasAura(kHeartOfTheWild) && EnterForm(*mate, kBear) && m_staged;
                mate->learnSpell(kHeartOfTheWild, false);
                m_staged = mate->Auras().HasAura(kHeartOfTheWild) && m_staged;
                int64 const bear = Percent(*mate, stamina);
                mate->removeSpell(kHeartOfTheWild, false, false);
                m_staged = !mate->Auras().HasAura(kHeartOfTheWild) && EnterForm(*mate, kCat) && m_staged;
                mate->learnSpell(kHeartOfTheWild, false);
                m_staged = mate->Auras().HasAura(kHeartOfTheWild) && m_staged;
                int64 const cat = Multiplier(*mate);
                EnterForm(*mate, 0);
                return std::to_string(bear) + ":" + std::to_string(cat);
            }

            std::string m_value;
            bool m_staged = true;
        };
    }

    void RegisterDruidHeartOfTheWildScenarios(Runner& r)
    {
        r.Register(new DruidHeartOfTheWild());
    }
}
