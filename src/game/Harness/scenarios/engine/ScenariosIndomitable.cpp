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

#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <string>
#include <vector>

/**
 * @file ScenariosIndomitable.cpp
 * @brief Indomitable Pride's shield (4107): an attack that takes its wearer below half health, once in 60 s.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        constexpr uint32 kPride = 108007;
        constexpr uint32 kPrideFinder = 109785;
        constexpr uint32 kPrideHeroic = 109786;
        constexpr uint32 kIndomitableShield = 108008;
        constexpr uint32 kPowerWordShield = 17;

        std::vector<SpellPrint> const& IndomitablePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 108007: 72 fields, fnv 45be92eb
{ 108007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 60 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 109785: 72 fields, fnv 18aee3bb
{ 109785, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 43 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 60 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 109786: 72 fields, fnv 44650fad
{ 109786, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 60 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 108008: 26 fields, fnv c8659eae
{ 108008, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S4107 `engine-indomitable`: the player, 100000 maximum health and no armor, holds the trinket's equip
         * spell by call and the Camel swings at him for 2000. Each read is 108008's points after the swing, or `none`:
         *  - `whole`: at 50000, under Power Word: Shield (17) of 1,000,000: the swing is absorbed whole;
         *  - `above`: at 60000, no shield on him;
         *  - `cross`: at 50000, right after, so `whole` spent no gate; then `drain`: a second swing, of 400;
         *  - `again`: at 50000, 108008 taken off him, its cooldown running;
         *  - `finder` and `heroic`: at 50000 with 109785 and then 109786 alone, the cooldown taken off before each.
         *
         * OK at `whole=none,above=none,cross=1000,drain=600,again=none,finder=860,heroic=1120`. At the base (BUG) every
         * read is `none`.
         */
        class Indomitable : public WarriorProofScenario
        {
        public:
            Indomitable() : WarriorProofScenario("engine-indomitable", 4107, "indomitable") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(1000, 500) }; }
            std::vector<SpellPrint> Prints() const override { return IndomitablePrints(); }
            bool TakesDamage() const override { return true; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                p->CastSpell(p, kPride, true);
                int32 const absorb = 1000000;
                p->CastCustomSpell(p, kPowerWordShield, &absorb, NULL, NULL, true);
                std::string const whole = Swung(*p, *camel, 50000, 2000, 0);
                p->Auras().RemoveAurasDueToSpell(kPowerWordShield);
                std::string const above = Swung(*p, *camel, 60000, 2000, 2000);
                std::string const cross = Swung(*p, *camel, 50000, 2000, 2000);
                std::string const drain = Swung(*p, *camel, 48000, 400, 0);
                p->Auras().RemoveAurasDueToSpell(kIndomitableShield);
                std::string const again = Swung(*p, *camel, 50000, 2000, 2000);
                std::string const finder = Worn(*p, *camel, kPride, kPrideFinder);
                std::string const heroic = Worn(*p, *camel, kPrideFinder, kPrideHeroic);
                m_value = "whole=" + whole + ",above=" + above + ",cross=" + cross + ",drain=" + drain + ",again=" +
                          again + ",finder=" + finder + ",heroic=" + heroic;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(" + m_value + ": his health, a trinket or a swing did not hold)";
                }
                bool const ok = m_value ==
                                "whole=none,above=none,cross=1000,drain=600,again=none,finder=860,heroic=1120";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "the shield comes from the hit that crosses half health, once in 60 s)";
            }

        private:
            /// One landed swing of `size` at him at `health` that takes `lost` of it; the shield's points after it.
            std::string Swung(Player& p, Creature& camel, uint32 health, uint32 size, int64 lost)
            {
                bool const staged = StageMaxHealth(p, 100000) == 100000 && CamelDamage(camel, size) && NoArmor(p);
                p.SetHealth(health);
                CamelSwing const swing = CamelSwingsAt(camel, p, Combat::ForcedOutcome::Hit, m_rec);
                m_staged = m_staged && staged && swing.logged && swing.damage == lost;
                bool const closed = p.Casting().GetSpellCooldownMgr().HasSpellCooldown(kIndomitableShield,
                                                                                       WorldClock::NowUnixMs());
                m_rec.Note("a swing of " + U(size) + " at " + U(health) + " took " + std::to_string(swing.damage) +
                           ", absorbed " + std::to_string(swing.absorbed) + ", the gate " +
                           (closed ? "closed" : "open"));
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kIndomitableShield);
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? std::to_string(aura->GetModifier()->m_amount) : "none";
            }

            /// The trinket `off` changed for `on`, the shield and its cooldown taken off him, and a crossing swing.
            std::string Worn(Player& p, Creature& camel, uint32 off, uint32 on)
            {
                p.Auras().RemoveAurasDueToSpell(off);
                p.Auras().RemoveAurasDueToSpell(kIndomitableShield);
                p.Casting().RemoveSpellCooldown(kIndomitableShield, true);
                p.CastSpell(&p, on, true);
                m_staged = m_staged && Holds(&p, on) == 1 && Holds(&p, off) == 0;
                return Swung(p, camel, 50000, 2000, 2000);
            }

            std::string m_value;
            bool m_staged = true;
        };
    }

    void RegisterIndomitableScenarios(Runner& r)
    {
        r.Register(new Indomitable());
    }
}
