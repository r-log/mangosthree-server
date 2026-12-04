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

#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanImprovedShields.cpp
 * @brief Improved Shields on Water Shield (1705): the mana of a Water Shield orb, by the rank of the talent he holds.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Water Shield (52127, which triggers 52128 on a proc), its orb (52128) and Improved Shields
        /// ranks 1 (16261) and 3 (51881), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ImprovedShieldsPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 52127: 49 fields, fnv 7a1e3d3b
                { 52127, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.EffectTriggerSpell", 52128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 85 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 52128: 26 fields, fnv b2a06b8a
                { 52128, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51881: 49 fields, fnv 8a248063
                { 51881, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 4535485464576 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16261: 49 fields, fnv 71eeb575
                { 16261, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 4535485464576 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1705 `shaman-improved-shields-water`: a level 85 dwarf shaman with no talent tree (the crit aura at -100) and a
         * Camel 10 yards ahead. Three phases of one preparing step and four swings of the Camel at him, each preparing step
         * taking off the last phase's rank and Water Shield (52127), putting on the phase's rank by call with him as its
         * caster (none in the third phase) and casting Water Shield at himself, triggered (3 charges); each swing step sets
         * his mana to half and takes the orb's cooldown (52128, 3 s: a stepped clock never runs it out) off him after the
         * swing. What each orb gave him is read from the energize logs of 52128 in the swing step's windows. Phases:
         *  1. Improved Shields rank 3 (51881);
         *  2. rank 1 (16261);
         *  3. no rank.
         *
         * `improvedShields`: `improvedShields=r3=<amount>,r1=<amount>,none=<amount>`, each the amount of the phase's orbs
         * (`mixed` when the orbs of a phase differ by more than 1, `none` when no orb came). The client's rule ("the amount
         * of mana gained from your Water Shield orbs" raised by 15 / 5 percent): 52128's scaled base at level 85 (the
         * spell scaling row's coefficient 1.712 times the class table's level 85 value 443, cut: 758) raised by the rank's
         * percent, which the rank's effect 1 holds (15 for 51881, 5 for 16261, read from its entry), to within 1. OK at
         * `r3=871,r1=795,none=758`. The talent's second effect is an ADD_PCT_MODIFIER on the effect-0 value of the spells of
         * Water Shield's family mask, 52128 included (its class mask is 0x20 of the second word, as 52127's is, and the
         * rank's effect 1 mask names 0x420 of it), so the engine's own spell modifier is the rise: OK on the master too.
         * The orb cast without the rise reads `r3=758,r1=758,none=758`: BUG there.
         */
        class ShamanImprovedShieldsWater : public ShamanProofScenario
        {
        public:
            ShamanImprovedShieldsWater() : ShamanProofScenario("shaman-improved-shields-water", 1705, "improvedShields") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 phase = 0; phase < kPhases; ++phase)
                {
                    steps.push_back(Wait(kStepMs));
                    for (uint32 i = 0; i < kSwings; ++i)
                    {
                        steps.push_back(Swing());
                    }
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ImprovedShieldsPrints().begin(), ImprovedShieldsPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                uint32 const phase = k / (1 + kSwings);
                if (k % (1 + kSwings) == 0)
                {
                    p->RemoveAurasDueToSpell(kRanks[0]);
                    p->RemoveAurasDueToSpell(kRanks[1]);
                    p->RemoveAurasDueToSpell(kWaterShield);
                    uint32 const rank = kRanks[phase];
                    if (rank)
                    {
                        PutAura(p, rank, p);
                    }
                    p->CastSpell(p, kWaterShield, true);
                    reads["rank"] = rank ? Holds(p, rank) : 1;
                    reads["points"] = rank ? RankPoints(rank) : 0;
                    reads["shield"] = ChargesOf(p, kWaterShield);
                    reads["base"] = OrbBase(p->getLevel());
                    m_rec.Note("phase " + U(phase + 1) + ": " + (rank ? "Improved Shields " + U(rank) + (reads["rank"] ? " held" : " not held") + " (effect 1: " +
                               std::to_string(reads["points"]) + " percent)" : std::string("no rank")) + "; Water Shield holds " +
                               std::to_string(reads["shield"]) + " charges; the orb's scaled base " + std::to_string(reads["base"]));
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                p->RemoveSpellCooldown(kWaterShieldOrb, true);
                p->RemoveSpellCooldown(kWaterShield, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool staged = true;
                bool ok = true;
                std::string value = "improvedShields=";
                char const* const names[] = { "r3", "r1", "none" };
                for (uint32 phase = 0; phase < kPhases; ++phase)
                {
                    uint32 const first = phase * (1 + kSwings);
                    int64 const base = Kept(st, first, "base");
                    int64 const points = Kept(st, first, "points");
                    // The rank's rise as the engine's spell modifier takes it: the percent of the base added to it, cut.
                    int64 const want = base + base * points / 100;
                    staged = staged && Kept(st, first, "rank") == 1 && Kept(st, first, "shield") == kShieldCharges && base > 0 &&
                             (phase == kPhases - 1 ? points == 0 : points > 0);
                    std::vector<int64> amounts;
                    for (uint32 k = first + 1; k <= first + kSwings; ++k)
                    {
                        AddAmounts(amounts, EnergizeAmounts(k, kWaterShieldOrb));
                    }
                    bool phaseOk = !amounts.empty();
                    for (size_t i = 0; i < amounts.size(); ++i)
                    {
                        phaseOk = phaseOk && Within(amounts[i], want, 1);
                    }
                    ok = ok && phaseOk;
                    value += std::string(phase ? "," : "") + names[phase] + "=" + Shown(amounts);
                }
                ok = ok && staged;
                std::string const detail =
                    "each orb is 52128's scaled base " + std::to_string(Kept(st, 0, "base")) + " raised by the rank's percent (" +
                    std::to_string(Kept(st, 0, "points")) + " for rank 3, " + std::to_string(Kept(st, 1 + kSwings, "points")) + " for rank 1, " +
                    std::to_string(Kept(st, 2 * (1 + kSwings), "points")) + " for none, each read from the rank's effect 1), cut, to within 1; at least one orb in each phase; the staging held: " +
                    (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static bool Within(int64 value, int64 want, int64 slack)
            {
                int64 const gap = value > want ? value - want : want - value;
                return gap <= slack;
            }

            /// The amounts of the `+`-joined list `text` appended to `amounts`.
            static void AddAmounts(std::vector<int64>& amounts, std::string const& text)
            {
                size_t at = 0;
                while (at < text.size())
                {
                    size_t const end = text.find('+', at);
                    amounts.push_back(std::stoll(text.substr(at, end == std::string::npos ? std::string::npos : end - at)));
                    at = end == std::string::npos ? text.size() : end + 1;
                }
            }

            /// A phase's amounts as the line shows them: the first amount, `mixed` when one differs from it by more than 1,
            /// `none` for no orb.
            static std::string Shown(std::vector<int64> const& amounts)
            {
                if (amounts.empty())
                {
                    return "none";
                }
                for (size_t i = 1; i < amounts.size(); ++i)
                {
                    if (!Within(amounts[i], amounts[0], 1))
                    {
                        return "mixed";
                    }
                }
                return std::to_string(amounts[0]);
            }

            /// The percent the rank's effect 1 holds, read from its entry.
            static int64 RankPoints(uint32 rank)
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(rank);
                SpellEffectEntry const* effect = spell ? spell->GetSpellEffect(EFFECT_INDEX_1) : NULL;
                return effect ? int64(effect->CalculateSimpleValue()) : 0;
            }

            /// 52128's effect 0 as Unit::CalculateSpellDamage reckons a scaled effect at `level`: the scaling row's
            /// coefficient times the level's table value of the row's class, cut (no cast-time or nerf term at level 85).
            /// 0 when the spell has no scaling row or the level is not past the terms.
            static int64 OrbBase(uint32 level)
            {
                SpellEntry const* orb = sSpellStore.LookupEntry(kWaterShieldOrb);
                SpellScalingEntry const* scaling = orb ? orb->GetSpellScaling() : NULL;
                if (!scaling || !scaling->Coefficient[0] || scaling->CastTimeMax || level < scaling->NerfMaxLevel)
                {
                    return 0;
                }
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                return gt ? int64(int32(scaling->Coefficient[0] * gt->value)) : 0;
            }

            /// The charges of the holder of `spell` on `unit`; 0 for none.
            static int64 ChargesOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            static constexpr uint32 kWaterShield = 52127;              ///< 3 charges; its proc casts 52128
            static constexpr uint32 kWaterShieldOrb = 52128;           ///< the mana restore
            static constexpr uint32 kRanks[3] = { 51881, 16261, 0 };   ///< Improved Shields rank 3, rank 1, none
            static constexpr int64 kShieldCharges = 3;
            static constexpr uint32 kStepMs = 1200;
            static constexpr uint32 kSwings = 4;
            static constexpr uint32 kPhases = 3;
            static constexpr uint32 kSteps = kPhases * (1 + kSwings);
        };
    }

    void RegisterShamanImprovedShieldsScenarios(Runner& r)
    {
        r.Register(new ShamanImprovedShieldsWater());
    }
}
