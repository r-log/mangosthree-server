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
#include <vector>

/**
 * @file ScenariosDruidEclipseBar.cpp
 * @brief The Eclipse bar: its two ends (2384), the Eclipse each end gives and 0 takes (2385) and what empties it
 * (2386).
 */

namespace Harness
{
    namespace
    {
        /// What the three scenarios share: the Eclipse held, by name.
        class DruidEclipseScenario : public DruidProofScenario
        {
        public:
            DruidEclipseScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kSolar = 48517;
            static constexpr uint32 kLunar = 48518;
            static constexpr uint32 kActMs = 1500;

            /// "none", "solar", "lunar" or "both": the Eclipse auras `p` holds.
            static std::string EclipseHeld(Player& p)
            {
                bool const solar = p.Auras().HasAura(kSolar);
                bool const lunar = p.Auras().HasAura(kLunar);
                return solar && lunar ? "both" : solar ? "solar" : lunar ? "lunar" : "none";
            }
        };

        /**
         * S2384 `druid-eclipse-bar`: a level 85 night elf druid with no talents. His Eclipse maximum is read, then the
         * bar is set to -40, +150 and -150, each read back with the value the last SMSG_POWER_UPDATE of power 8 carried
         * (`none` when none was sent).
         *
         * `max=<n>,minus=<value>:<packet>,over=<value>:<packet>,under=<value>:<packet>`. OK at
         * `max=100,minus=-40:-40,over=100:100,under=-100:-100`: the bar runs from 100 lunar to 100 solar
         * (ChrClassesXPowerTypes.dbc gives the druid power 8; 79577 answers at 100 and -100). BUG on a bar with no
         * maximum.
         */
        class DruidEclipseBar : public DruidEclipseScenario
        {
        public:
            DruidEclipseBar() : DruidEclipseScenario("druid-eclipse-bar", 2384, "druidEclipseBar") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override { return DruidPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                m_value = "max=" + std::to_string(p->GetMaxPower(POWER_ECLIPSE));
                m_value += ",minus=" + SetAndRead(*p, -40);
                m_value += ",over=" + SetAndRead(*p, 150);
                m_value += ",under=" + SetAndRead(*p, -150);
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                bool const ok = m_value == "max=100,minus=-40:-40,over=100:100,under=-100:-100";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "the Eclipse bar runs from -100 to 100)";
            }

        private:
            /// The bar set to `value`: what it then holds and what the last power update of it carried.
            std::string SetAndRead(Player& p, int32 value)
            {
                size_t const from = m_rec.Packets().size();
                int32 const held = SetEclipse(p, value);
                std::vector<int32> const sent = PowerUpdatesSince(m_rec, from, p, POWER_ECLIPSE);
                return std::to_string(held) + ":" + (sent.empty() ? std::string("none") : std::to_string(sent.back()));
            }

            std::string m_value;
        };

        /**
         * S2385 `druid-eclipse-ends`: the bar set to 60, 100, 40, 0, -100 and 0 in turn, the Eclipse held read after
         * each.
         *
         * OK at `none/solar/solar/none/lunar/none`: 79577 gives Eclipse (Solar) 48517 at 100 and Eclipse (Lunar) 48518
         * at -100, and each is "Cancelled when Balance Energy reaches 0". BUG when the bar gives no Eclipse.
         */
        class DruidEclipseEnds : public DruidEclipseScenario
        {
        public:
            DruidEclipseEnds() : DruidEclipseScenario("druid-eclipse-ends", 2385, "druidEclipseEnds") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override { return DruidPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                for (int32 value : { 60, 100, 40, 0, -100, 0 })
                {
                    SetEclipse(*p, value);
                    m_value += (m_value.empty() ? "" : "/") + EclipseHeld(*p);
                }
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                bool const ok = m_value == "none/solar/solar/none/lunar/none";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "an Eclipse starts at an end of the bar and ends at 0)";
            }

        private:
            std::string m_value;
        };

        /**
         * S2386 `druid-eclipse-reset`: a level 85 night elf druid who knows Moonkin Form (24858). The bar is set to 60
         * in the form and the form left (`left`); read again 10 s later, out of combat (`idle`); the Camel kills him
         * and he is resurrected (`death`); 60 again, then SendInitialPacketsAfterAddToMap, which a login and a change
         * of map send (`map`); last, Eclipse (Solar) cast over the empty bar, as a login restores a saved one, and
         * those packets again (`login`, the Eclipse held).
         *
         * OK at `left=60,idle=60,death=0,map=0,login=none`, with 60 on the bar before the death and before the map
         * packets: it does not decay, a form left does not touch it, and it is empty after death (4.1.0), after a
         * change of map and at login (4.3.0), with no Eclipse left on an empty bar. BUG on a bar that holds nothing or
         * keeps an Eclipse over it.
         */
        class DruidEclipseReset : public DruidEclipseScenario
        {
        public:
            DruidEclipseReset() : DruidEclipseScenario("druid-eclipse-reset", 2386, "druidEclipseReset") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kMoonkin }; }

            std::vector<Step> Steps() const override { return { Wait(kIdleMs), Wait(kActMs), Wait(kActMs) }; }

            bool TakesDamage() const override { return true; }

            bool Dies() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 24858: 49 fields, fnv 3dcc313a
{ 24858, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24905: 72 fields, fnv 16ff8bb9
{ 24905, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectMiscValue_1", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 72 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 24907: 26 fields, fnv f53b5ad7
{ 24907, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                if (k == 0)
                {
                    m_formed = EnterForm(*p, kMoonkin);
                    SetEclipse(*p, 60);
                    CancelForm(*p);
                    m_left = Eclipse(*p);
                }
                else if (k == 1)
                {
                    m_idle = Eclipse(*p);
                    camel->Combat().DealDamage(p, p->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL,
                                               false);
                    m_died = !p->IsAlive();
                }
                else
                {
                    Finish(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_formed || !m_died || !m_raised || !m_restored)
                {
                    return "INVALID(no Moonkin Form, no death and resurrection, or no Eclipse over the empty bar)";
                }
                std::string const value = "left=" + std::to_string(m_left) + ",idle=" + std::to_string(m_idle) +
                                          ",death=" + std::to_string(m_death) + ",map=" + std::to_string(m_map) +
                                          ",login=" + m_login;
                bool const ok = value == "left=60,idle=60,death=0,map=0,login=none" && m_beforeMap == 60;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the bar keeps its energy out of combat and is empty after death, a map change and a login)";
            }

        private:
            static constexpr uint32 kIdleMs = 10000;
            static constexpr size_t kSteps = 3;

            /// The resurrection, the map change and the login.
            void Finish(Player& p)
            {
                p.ResurrectPlayer(1.0f);
                m_raised = p.IsAlive();
                m_death = Eclipse(p);

                m_beforeMap = SetEclipse(p, 60);
                p.SendInitialPacketsAfterAddToMap();
                m_map = Eclipse(p);

                SetEclipse(p, 0);
                p.CastSpell(&p, kSolar, true);
                m_restored = p.Auras().HasAura(kSolar);
                p.SendInitialPacketsAfterAddToMap();
                m_login = EclipseHeld(p);
                m_rec.Note("before the map packets " + std::to_string(m_beforeMap) + ", after them " +
                           std::to_string(m_map) + "; Eclipse after the login's " + m_login);
            }

            bool m_formed = false;
            bool m_died = false;
            bool m_raised = false;
            bool m_restored = false;
            int32 m_left = 0;
            int32 m_idle = 0;
            int32 m_death = 0;
            int32 m_beforeMap = 0;
            int32 m_map = 0;
            std::string m_login;
        };
    }

    void RegisterDruidEclipseBarScenarios(Runner& r)
    {
        r.Register(new DruidEclipseBar());
        r.Register(new DruidEclipseEnds());
        r.Register(new DruidEclipseReset());
    }
}
