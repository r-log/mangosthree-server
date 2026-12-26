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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidShifting.cpp
 * @brief What a shift of form frees a druid of: slows and roots (2374) and, with Disentanglement, roots too (2375).
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two shift scenarios share: the slow and the root a Camel puts on him by call (Chilled 7321 and Frost
         * Nova 122, as the GM aura command puts an aura) and what he holds of them after a shift.
         */
        class DruidShiftScenario : public DruidProofScenario
        {
        public:
            DruidShiftScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kChilled = 7321;
            static constexpr uint32 kFrostNova = 122;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            /// Both taken off him and put on him again by `camel`; true when he holds both.
            static bool Hinder(Player& p, Creature& camel)
            {
                p.Auras().RemoveAurasDueToSpell(kChilled);
                p.Auras().RemoveAurasDueToSpell(kFrostNova);
                PutAura(&p, kChilled, &camel);
                PutAura(&p, kFrostNova, &camel);
                return p.Auras().HasAura(kChilled) && p.Auras().HasAura(kFrostNova);
            }

            /// `slow:<gone|held>+root:<gone|held>`
            static std::string Held(Player const& p)
            {
                return std::string("slow:") + (p.Auras().HasAura(kChilled) ? "held" : "gone") + "+root:" +
                       (p.Auras().HasAura(kFrostNova) ? "held" : "gone");
            }
        };

        /**
         * S2374 `druid-shift-movement`: a level 85 night elf druid with no talents and a Camel three yards ahead. One
         * step, the slow and the root put on him anew before each part: he enters Cat Form, he leaves it as the
         * client's cancel does, and he enters Moonkin Form.
         *
         * `cat=<held>,leave=<held>,moonkin=<held>`, each `slow:<gone|held>+root:<gone|held>`. OK at
         * `cat=slow:gone+root:held,leave=slow:gone+root:held,moonkin=slow:gone+root:gone`: a shift into or out of any
         * form ends slows, and only Moonkin Form ends roots for a druid without Disentanglement. BUG on a tree whose
         * engine ends roots at every shift and keeps a slow that slows his attacks too, as Chilled does (`slow:held`).
         */
        class DruidShiftMovement : public DruidShiftScenario
        {
        public:
            DruidShiftMovement() : DruidShiftScenario("druid-shift-movement", 2374, "druidShiftMovement") {}

        protected:
            /// Cat Form (768) with its passive (3025), Moonkin Form (24858) with what it casts (24905, 24907), Chilled
            /// (7321) and Frost Nova (122).
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 24858: 49 fields, fnv 3dcc313a
{ 24858, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24905: 72 fields, fnv 16ff8bb9
{ 24905, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectMiscValue_1", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 72 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 24907: 26 fields, fnv f53b5ad7
{ 24907, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 7321: 72 fields, fnv 80d7371c
{ 7321, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                bool staged = EnterForm(*p, 0) && Hinder(*p, *camel);
                staged = SwapForm(*p, kCat) && staged;
                std::string const cat = Held(*p);
                staged = Hinder(*p, *camel) && staged;
                CancelForm(*p);
                staged = p->GetShapeshiftForm() == FORM_NONE && staged;
                std::string const leave = Held(*p);
                staged = Hinder(*p, *camel) && staged;
                staged = SwapForm(*p, kMoonkin) && staged;
                m_value = "cat=" + cat + ",leave=" + leave + ",moonkin=" + Held(*p);
                m_staged = staged;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_staged)
                {
                    return "INVALID(the step did not run, or an aura or a form was not put on him)";
                }
                bool const ok = m_value == "cat=slow:gone+root:held,leave=slow:gone+root:held,"
                                           "moonkin=slow:gone+root:gone";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "a shift ends slows, and only Moonkin Form ends roots without Disentanglement)";
            }

        private:
            std::string m_value;
            bool m_staged = false;
        };

        /**
         * S2375 `druid-disentanglement`: a level 85 night elf druid of the Restoration tree, which teaches
         * Disentanglement (96429), and a Camel three yards ahead. One step, the slow and the root put on him anew
         * before each part: he enters Travel Form, and from caster form Tree of Life Form.
         *
         * `travel=<held>,tree=<held>`, each `slow:<gone|held>+root:<gone|held>`. OK at
         * `travel=slow:gone+root:gone,tree=slow:gone+root:gone`: with Disentanglement a shift ends roots too. BUG on a
         * tree that keeps a slow which slows his attacks too (`slow:held`).
         */
        class DruidDisentanglement : public DruidShiftScenario
        {
        public:
            DruidDisentanglement() : DruidShiftScenario("druid-disentanglement", 2375, "druidDisentanglement") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kRestoration); }

            /// Travel Form (783) with its speed (5419), Tree of Life Form (33891) with its passive (5420),
            /// Disentanglement (96429), Chilled (7321) and Frost Nova (122).
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 783: 49 fields, fnv 85574697
{ 783, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5419: 26 fields, fnv 8adc3189
{ 5419, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33891: 49 fields, fnv 571e79d4
{ 33891, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5420: 49 fields, fnv 96c2f7bc
{ 5420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 136 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 101 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 7321: 72 fields, fnv 80d7371c
{ 7321, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                bool staged = p->Auras().HasAura(kDisentanglement) && EnterForm(*p, 0) && Hinder(*p, *camel);
                staged = SwapForm(*p, kTravel) && staged;
                std::string const travel = Held(*p);
                staged = EnterForm(*p, 0) && Hinder(*p, *camel) && staged;
                staged = SwapForm(*p, kTree) && staged;
                m_value = "travel=" + travel + ",tree=" + Held(*p);
                m_staged = staged;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_staged)
                {
                    return "INVALID(the step did not run, he lacks Disentanglement, or an aura or a form was not put "
                           "on him)";
                }
                bool const ok = m_value == "travel=slow:gone+root:gone,tree=slow:gone+root:gone";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "with Disentanglement a shift ends slows and roots)";
            }

        private:
            static constexpr uint32 kDisentanglement = 96429;

            std::string m_value;
            bool m_staged = false;
        };
    }

    void RegisterDruidShiftingScenarios(Runner& r)
    {
        r.Register(new DruidShiftMovement());
        r.Register(new DruidDisentanglement());
    }
}
