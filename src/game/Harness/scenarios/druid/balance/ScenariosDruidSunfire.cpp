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
 * @file ScenariosDruidSunfire.cpp
 * @brief Sunfire: the Moonfire button in Eclipse (Solar) (2441), and one slot a druid for Moonfire and Sunfire on a
 * target (2442).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2441 `druid-sunfire-button`: a level 85 night elf druid of the Balance tree with Sunfire (93401) on him. He
         * casts Moonfire (8921) as his client casts it, three times: with the bar at 0, with the bar set to 100 (which
         * brings Eclipse (Solar)) and with the bar set to 0 again. Each reading is the spell that went off; `value` is
         * the amount of the button's aura (94338) in the Eclipse, 0 for none; `visual` is whether the Eclipse's own
         * visual (93430) stands beside it.
         *
         * OK at `cast=8921/93402/8921,value=93402,visual=yes`. BUG on a tree that casts no 94338:
         * `cast=8921/8921/8921,value=0,visual=yes`.
         */
        class DruidSunfireButton : public DruidProofScenario
        {
        public:
            DruidSunfireButton() : DruidProofScenario("druid-sunfire-button", 2441, "druidSunfireButton") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kMoonfire, kStarsurge }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kBalance); }

            bool TakesDamage() const override { return true; }      // his casts draw the Camel

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93402: 49 fields, fnv 1aa220b6
{ 93402, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 78674: 72 fields, fnv 221ecc66
{ 78674, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067265819 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 93401: 26 fields, fnv 8de105ee
{ 93401, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444873286354 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94338: 26 fields, fnv 190e4453
{ 94338, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 332 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 67483: 26 fields, fnv ba87eed9
{ 67483, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 67484: 26 fields, fnv ba87eed9
{ 67484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    st.seen[k].reads["cast"] = CastsSince(m_rec, m_from, *p, kSunfire) ? int64(kSunfire)
                        : CastsSince(m_rec, m_from, *p, kMoonfire) ? int64(kMoonfire) : 0;
                    return;
                }
                if (k == 0)
                {
                    p->CastSpell(p, kTalent, true);
                    p->Combat().m_modSpellHitChance += 100.0f;
                }
                SetEclipse(*p, k == 1 ? 100 : 0);
                st.seen[k].reads["staged"] = Holds(p, kTalent) && Holds(p, kSolar) == (k == 1 ? 1 : 0) ? 1 : 0;
                int32 const swapped = AmountOf(*p, kSwap, EFFECT_INDEX_0);
                st.seen[k].reads["value"] = swapped < 0 ? 0 : swapped;
                st.seen[k].reads["visual"] = Holds(p, kVisual) ? 1 : 0;
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                ReadyCast(*p, kMoonfire);
                ReadyAgain(*p, kSunfire);
                m_from = m_rec.Packets().size();
                CastAsClient(p, kMoonfire, camel, uint8(k + 1));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "staged") != 1 || Kept(st, k, "cast") == 0)
                    {
                        return "INVALID(the talent did not hold, the Eclipse was not as set or nothing was cast)";
                    }
                }
                std::string const value = "cast=" + Slashed({ Kept(st, 0, "cast"), Kept(st, 1, "cast"),
                                                              Kept(st, 2, "cast") }) +
                                          ",value=" + std::to_string(Kept(st, 1, "value")) +
                                          ",visual=" + Word(Kept(st, 1, "visual") == 1);
                bool const ok = value == "cast=8921/93402/8921,value=93402,visual=yes";
                return value + (ok ? "(OK: " : "(BUG: ") + "in Eclipse (Solar) the Moonfire button casts Sunfire, and "
                       "only there)";
            }

        private:
            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kSunfire = 93402;
            static constexpr uint32 kStarsurge = 78674;
            static constexpr uint32 kTalent = 93401;
            static constexpr uint32 kSwap = 94338;
            static constexpr uint32 kSolar = 48517;
            static constexpr uint32 kVisual = 93430;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kReadMs = 900;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr size_t kSteps = 3;

            size_t m_from = 0;
        };

        /**
         * S2442 `druid-moonfire-slots`: a level 85 night elf druid (A) and a second druid (B) each put Moonfire (8921)
         * on the Camel; A casts Sunfire (93402), then Moonfire again, all triggered in one step, with hit chance so
         * that nothing misses. Each reading is what each druid holds on the Camel after A's cast.
         *
         * OK at `sunfire=A:sun,B:moon,back=A:moon,B:moon`: one druid's two spells replace each other, the other's
         * stays. BUG on a tree where either takes off every druid's other: `sunfire=A:sun,B:none,back=A:moon,B:none`.
         */
        class DruidMoonfireSlots : public DruidProofScenario
        {
        public:
            DruidMoonfireSlots() : DruidProofScenario("druid-moonfire-slots", 2442, "druidMoonfireSlots") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kMoonfire }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kBalance); }

            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93402: 49 fields, fnv 1aa220b6
{ 93402, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Player* other = FriendCaster(CLASS_DRUID);
                if (!other)
                {
                    m_rec.Note("the second druid was not spawned");
                    return;
                }
                ObjectGuid const mine = p->GetObjectGuid();
                ObjectGuid const his = other->GetObjectGuid();
                p->Combat().m_modSpellHitChance += 100.0f;
                other->Combat().m_modSpellHitChance += 100.0f;
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                auto holdings = [camel, mine, his]()
                {
                    return "A:" + HeldOf(*camel, mine) + ",B:" + HeldOf(*camel, his);
                };
                p->CastSpell(camel, kMoonfire, true);
                other->CastSpell(camel, kMoonfire, true);
                st.seen[k].reads["staged"] = HeldOf(*camel, mine) == "moon" && HeldOf(*camel, his) == "moon" ? 1 : 0;
                p->CastSpell(camel, kSunfire, true);
                std::string const sunfire = holdings();
                p->CastSpell(camel, kMoonfire, true);
                m_value = "sunfire=" + sunfire + ",back=" + holdings();
                m_rec.Note(m_value);
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || Kept(st, 0, "staged") != 1)
                {
                    return "BUG(staging: the step did not run, or a Moonfire did not land)";
                }
                bool const ok = m_value == "sunfire=A:sun,B:moon,back=A:moon,B:moon";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "a druid's Moonfire and Sunfire take each other off, "
                       "another druid's stays)";
            }

        private:
            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kSunfire = 93402;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kCamelHealth = 1000000;

            std::string m_value;

            /// What `caster` holds on `unit` of the two: `sun`, `moon`, `both` or `none`.
            static std::string HeldOf(Unit const& unit, ObjectGuid caster)
            {
                bool const sun = unit.Auras().GetSpellAuraHolder(kSunfire, caster) != NULL;
                bool const moon = unit.Auras().GetSpellAuraHolder(kMoonfire, caster) != NULL;
                return sun && moon ? "both" : sun ? "sun" : moon ? "moon" : "none";
            }
        };
    }

    void RegisterDruidSunfireScenarios(Runner& r)
    {
        r.Register(new DruidSunfireButton());
        r.Register(new DruidMoonfireSlots());
    }
}
