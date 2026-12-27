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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueEnergy.cpp
 * @brief Energy: the rate the server pays and tells the client (2851) and what an ability against an immune target
 * costs (2852).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kSinisterStrike = 1752;
        constexpr uint32 kEviscerate = 2098;
        constexpr uint32 kDivineShield = 642;
        constexpr uint32 kAdrenalineRush = 13750;
        constexpr uint32 kBladeFlurry = 13877;
        constexpr uint32 kOverkill = 58427;
        constexpr uint32 kBloodlust = 2825;

        /**
         * S2851 `rogue-energy-rate`: a Combat rogue (Vitality 61329). Five steps of 7.2 s, each with the energy at 0
         * and the regeneration timer started anew, then one aura cast on him: none, Adrenaline Rush (13750), Overkill
         * (58427), Blade Flurry (13877), Bloodlust (2825). Read at 7 s (three ticks of 2 s), Adrenaline Rush at 5 s
         * (two ticks, the bar holds 100), and the aura taken off at the read.
         *
         * `energy=<e>/...,field=<f>/...`: the energy of each read and the client's UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER
         * times 100. OK at `energy=75/89/92/57/97,field=250/1250/550/-50/250`: 10 a second times 1 plus the sum of the
         * energy auras, times haste; the first 100 ms after a cast still count at the old rate. BUG on a tree that
         * multiplies the auras and writes no field.
         */
        class RogueEnergyRate : public RogueProofScenario
        {
        public:
            RogueEnergyRate() : RogueProofScenario("rogue-energy-rate", 2851, "rogueEnergyRate") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kCombat); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, WaitRead(kEveryMs, kReadAtMs));
                steps[1] = WaitRead(kEveryMs, kRushReadAtMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(181, {
// 13741: 49 fields, fnv c1240e95
{ 13741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13750: 49 fields, fnv 8d9a42be
{ 13750, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 110 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 319 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13877: 26 fields, fnv c857b018
{ 13877, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 110 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58427: 26 fields, fnv 42afb3c5
{ 58427, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 110 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2825: 72 fields, fnv 9585b365
{ 2825, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 61 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
// 57724: 26 fields, fnv f73d524f
{ 57724, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p)
                {
                    return;
                }
                uint32 const aura = AuraOf(k);
                if (atRead)
                {
                    st.seen[k].reads["energy"] = p->GetPower(POWER_ENERGY);
                    st.seen[k].reads["field"] = EnergyField(*p);
                    m_rec.Note("step " + U(k) + ": energy " + U(p->GetPower(POWER_ENERGY)) + ", field " +
                               std::to_string(EnergyField(*p)));
                    if (aura)
                    {
                        p->Auras().RemoveAurasDueToSpell(aura);
                    }
                    return;
                }
                // a full bar paid with no time: no fraction and no paid time of the step before is left, and the timer
                // starts anew
                SetEnergy(*p, 100);
                p->RegenerateAll(0);
                SetEnergy(*p, 0);
                if (aura)
                {
                    p->CastSpell(p, aura, true);
                    m_missing += p->Auras().HasAura(aura) ? 0 : 1;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || m_missing)
                {
                    return "INVALID(a step did not run, or an aura did not go on)";
                }
                std::vector<int64> energy;
                std::vector<int64> field;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    energy.push_back(Kept(st, k, "energy"));
                    field.push_back(Kept(st, k, "field"));
                }
                std::string const value = "energy=" + Slashed(energy) + ",field=" + Slashed(field);
                bool const ok = value == "energy=75/89/92/57/97,field=250/1250/550/-50/250";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the energy auras add up, haste multiplies them, and the client is told the rate)";
            }

        private:
            static constexpr uint32 kEveryMs = 7200;
            static constexpr uint32 kReadAtMs = 7000;
            static constexpr uint32 kRushReadAtMs = 5000;
            static constexpr size_t kSteps = 5;

            uint32 m_missing = 0;

            /// The aura step `k` casts; 0 for the bare step.
            static uint32 AuraOf(uint32 k)
            {
                uint32 const auras[kSteps] = { 0, kAdrenalineRush, kOverkill, kBladeFlurry, kBloodlust };
                return k < kSteps ? auras[k] : 0;
            }
        };

        /**
         * S2852 `rogue-immune-refund`: an Assassination rogue and a Camel under Divine Shield (642). One step, 100
         * energy before each cast and his energy read right after it: Sinister Strike (1752, 45), then Eviscerate
         * (2098, 35) with 3 combo points.
         *
         * `strike=<e>,finisher=<e>+<combo>`. OK at `strike=91,finisher=93+3`: an immune target costs a fifth and the
         * finisher keeps its points. BUG on a tree where it costs in full (`55`, `65`).
         */
        class RogueImmuneRefund : public RogueProofScenario
        {
        public:
            RogueImmuneRefund() : RogueProofScenario("rogue-immune-refund", 2852, "rogueImmuneRefund") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kAssassination); }

            std::vector<uint32> KitSpells() const override { return { kSinisterStrike, kEviscerate }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 642: 72 fields, fnv 4b59fac0
{ 642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                camel->CastSpell(camel, kDivineShield, true);
                m_shielded = camel->Auras().HasAura(kDivineShield);
                ReadyAgain(*p, kSinisterStrike);
                RestartRegen(*p);       // a cast first pays the energy of the time since the last tick
                SpellCastResult const first = Strike(*p, *camel, kSinisterStrike);
                std::string const strike = std::to_string(p->GetPower(POWER_ENERGY));
                ReadyAgain(*p, kEviscerate);
                RestartRegen(*p);
                SetCombo(*p, *camel, 3);
                SpellCastResult const second = Strike(*p, *camel, kEviscerate);
                m_value = "strike=" + strike + ",finisher=" + std::to_string(p->GetPower(POWER_ENERGY)) + "+" +
                          std::to_string(uint32(p->GetComboPoints()));
                m_cast = first == SPELL_CAST_OK && second == SPELL_CAST_OK;
                p->Combat().CombatStop();
                m_rec.Note(m_value + ", casts " + RefusalName(first) + "/" + RefusalName(second));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_shielded || !m_cast)
                {
                    return "INVALID(the step did not run, the Camel has no Divine Shield, or a cast was refused)";
                }
                bool const ok = m_value == "strike=91,finisher=93+3";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "an energy ability its target is immune to gives 80% back)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;
            bool m_shielded = false;
            bool m_cast = false;
        };
    }

    void RegisterRogueEnergyScenarios(Runner& r)
    {
        r.Register(new RogueEnergyRate());
        r.Register(new RogueImmuneRefund());
    }
}
