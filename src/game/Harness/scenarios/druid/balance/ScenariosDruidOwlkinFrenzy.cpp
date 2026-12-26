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
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidOwlkinFrenzy.cpp
 * @brief Owlkin Frenzy (2456): which hits against him start it.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2456 `druid-owlkin-frenzy`: a level 85 druid who knows Owlkin Frenzy (48393), its chance forced to land,
         * takes in Moonkin Form a Camel's swing, the Camel's Frostbolt (116, a class mask the talent's own does not
         * meet) and a tick of its Corruption (172), then a swing in caster form. Each answer is whether he holds the
         * Frenzy (48391) after it; it is taken off between them.
         *
         * OK at `swing=yes,spell=yes,tick=no,caster=no`. BUG with the talent's own class mask asked of the hit:
         * `swing=yes,spell=no,tick=no,caster=no`.
         */
        class DruidOwlkinFrenzy : public DruidProofScenario
        {
        public:
            DruidOwlkinFrenzy() : DruidProofScenario("druid-owlkin-frenzy", 2456, "druidOwlkinFrenzy") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kTalent }; }

            bool TakesDamage() const override { return true; }      // the Camel hits him

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 48393: 26 fields, fnv 93cf7d36
{ 48393, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.EffectTriggerSpell", 48391 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48391: 49 fields, fnv 9078f463
{ 48391, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 108649478456607495 }, { "eff0.EffectSpellClassMask.Flags2", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 116: 72 fields, fnv e7ba11a7
{ 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["frenzy"] = Holds(p, kFrenzy);
                    return;
                }
                if (k == 0)
                {
                    reads["form"] = EnterForm(*p, kMoonkin) ? 1 : 0;
                    reads["talent"] = Holds(p, kTalent);
                }
                p->Auras().RemoveAurasDueToSpell(kFrenzy);
                p->Auras().RemoveAurasDueToSpell(kFrostbolt);
                p->Auras().RemoveAurasDueToSpell(kCorruption);
                p->SetHealth(p->GetMaxHealth());
                DropForcedProcs();
                ForceProcs(*p, kTalent, true);
                if (k == 1)
                {
                    EnemyCastsAt(*camel, *p, kFrostbolt);
                    return;
                }
                if (k == 2)
                {
                    EnemyCastsAt(*camel, *p, kCorruption);
                    reads["dot"] = Holds(p, kCorruption);
                    return;
                }
                if (k == 3)
                {
                    CancelForm(*p);
                    reads["caster"] = p->GetShapeshiftForm() == FORM_NONE ? 1 : 0;
                }
                Swing(*p, *camel, reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "form") != 1 || Kept(st, 0, "talent") != 1 ||
                    Kept(st, 0, "swung") != 1 || Kept(st, 2, "dot") != 1 || Kept(st, 3, "caster") != 1 ||
                    Kept(st, 3, "swung") != 1)
                {
                    return "INVALID(the form, the talent, a swing or the Corruption did not hold)";
                }
                std::string const value = std::string("swing=") + Word(Kept(st, 0, "frenzy") == 1) +
                                          ",spell=" + Word(Kept(st, 1, "frenzy") == 1) +
                                          ",tick=" + Word(Kept(st, 2, "frenzy") == 1) +
                                          ",caster=" + Word(Kept(st, 3, "frenzy") == 1);
                return value + (value == "swing=yes,spell=yes,tick=no,caster=no" ? "(OK: " : "(BUG: ") +
                       "a direct hit of any kind starts the Frenzy, in Moonkin Form only)";
            }

        private:
            static constexpr uint32 kTalent = 48393;
            static constexpr uint32 kFrenzy = 48391;
            static constexpr uint32 kFrostbolt = 116;
            static constexpr uint32 kCorruption = 172;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kActMs = 4500;
            static constexpr uint32 kReadAtMs = 4000;      ///< after the Frostbolt has landed and Corruption has ticked
            static constexpr uint32 kBlow = 100;

            /// One swing of the Camel at him that hits.
            void Swing(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                uint32 const health = p.GetHealth();
                DropForced();
                Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                CamelDamage(camel, kBlow);
                camel.Combat().AttackerStateUpdate(&p);
                camel.Combat().AttackStop();
                DropForced();
                p.Combat().AttackStop();
                reads["swung"] = p.GetHealth() < health ? 1 : 0;
            }
        };
    }

    void RegisterDruidOwlkinFrenzyScenarios(Runner& r)
    {
        r.Register(new DruidOwlkinFrenzy());
    }
}
