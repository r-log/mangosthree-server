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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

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
         * his mana to half and takes the orb's proc cooldown (52128) off him by call after the swing. What each orb gave him
         * is read from the energize logs of 52128 in the swing step's windows. Phases:
         *  1. Improved Shields rank 3 (51881);
         *  2. rank 1 (16261);
         *  3. no rank;
         *  4. rank 3 again, three swing steps and no clearing: the first gives an orb, the second 3400 ms after it (the stepped
         *     clock advances the world timer) is refused and the third 200 ms later, 3600 ms after the orb, gives one:
         *     Water Shield's proc cooldown is 3500 ms (the 4.2.0 note's 3.5 s; the capture's orbs lie 3682 ms or more apart
         *     and a hit at +3011 ms after an orb gave none).
         *
         * `improvedShields`: `improvedShields=r3=<amount>,r1=<amount>,none=<amount>,swings=<a>/<b>/<c>,cd=<second swing>/<third swing>`, each
         * amount that of the phase's orbs (`mixed` when the orbs of a phase differ by more than 1, `none` when no orb came),
         * `cd` `refused` or `granted` for the 3400 ms and 3600 ms swings (`none` as a whole when the first swing gave no
         * orb); `swings` the Camel's swings each of the three cooldown steps took to land one (at most eight, all in the
         * step's act at one clock value, -1 for none landed), so a missed swing is retried and never reads as a refusal. The client's rule ("the amount of mana gained from your Water Shield orbs" raised by 15 / 5 percent): 52128's
         * scaled base at level 85 (the spell scaling row's coefficient 1.712 times the class table's level 85 value 443:
         * 758.416) raised by the rank's percent, which the rank's effect 1 holds (15 for 51881, 5 for 16261, read from its
         * entry), and cut once, at the end: 872 / 796 / 758, exact. OK at `r3=872,r1=796,none=758,cd=refused/granted`. On the
         * master at world 037 the engine cuts the base before the percent (`r3=871,r1=795`) and reads the cooldown as 3500
         * seconds, so the third swing is refused too (`cd=refused/refused`): BUG there.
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
                // The cooldown phase: the swing after the orb waits 3400 ms for the next and that one 200 ms for the last.
                steps.push_back(Wait(kStepMs));
                Step first = Swing();
                first.everyMs = kRefusedAfterMs;
                steps.push_back(first);
                Step second = Swing();
                second.everyMs = kGrantedAfterMs - kRefusedAfterMs;
                steps.push_back(second);
                steps.push_back(Swing());
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ImprovedShieldsPrints().begin(), ImprovedShieldsPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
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
                bool const cdPhase = k >= kCdFirst;
                uint32 const phase = cdPhase ? 0 : k / (1 + kSwings);
                if (k % (1 + kSwings) == 0 || k == kCdFirst)
                {
                    p->Auras().RemoveAurasDueToSpell(kRanks[0]);
                    p->Auras().RemoveAurasDueToSpell(kRanks[1]);
                    p->Auras().RemoveAurasDueToSpell(kWaterShield);
                    uint32 const rank = kRanks[phase];
                    if (rank)
                    {
                        PutAura(p, rank, p);
                    }
                    p->CastSpell(p, kWaterShield, true);
                    reads["rank"] = rank ? Holds(p, rank) : 1;
                    reads["points"] = rank ? RankPoints(rank) : 0;
                    reads["shield"] = ChargesOf(p, kWaterShield);
                    reads["baseMilli"] = OrbBaseMilli(p->getLevel());
                    m_rec.Note("phase " + U(phase + 1) + ": " + (rank ? "Improved Shields " + U(rank) + (reads["rank"] ? " held" : " not held") + " (effect 1: " +
                               std::to_string(reads["points"]) + " percent)" : std::string("no rank")) + "; Water Shield holds " +
                               std::to_string(reads["shield"]) + " charges; the orb's scaled base " + std::to_string(reads["baseMilli"]) + " thousandths");
                    return;
                }
                if (cdPhase && k > kCdFirst)
                {
                    // the step's own swing may miss, dodge or be parried: swing again, at the same clock value, until one
                    // lands (his health fell below its maximum, which the swing step sets before it swings), at most eight
                    uint32 taken = 1;
                    bool landed = p->GetHealth() < p->GetMaxHealth();
                    for (; !landed && taken < kMaxSwings; ++taken)
                    {
                        p->SetHealth(p->GetMaxHealth());
                        camel->Combat().AttackerStateUpdate(p);
                        landed = p->GetHealth() < p->GetMaxHealth();
                    }
                    reads["swings"] = landed ? int64(taken) : -1;
                    m_rec.Note(std::string("the Camel's swing at him ") + (landed ? "landed" : "did not land in eight tries") + " after " + U(taken) +
                               " swing" + (taken == 1 ? "" : "s"));
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                if (!cdPhase)
                {
                    p->Casting().RemoveSpellCooldown(kWaterShieldOrb, true);
                    p->Casting().RemoveSpellCooldown(kWaterShield, true);
                }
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
                    int64 const baseMilli = Kept(st, first, "baseMilli");
                    int64 const points = Kept(st, first, "points");
                    // The rank's rise on the unrounded base, cut once: 758.416 x 115 / 100 is 872.
                    int64 const want = baseMilli * (100 + points) / 100000;
                    staged = staged && Kept(st, first, "rank") == 1 && Kept(st, first, "shield") == kShieldCharges && baseMilli > 0 &&
                             (phase == kPhases - 1 ? points == 0 : points > 0);
                    std::vector<int64> amounts;
                    for (uint32 k = first + 1; k <= first + kSwings; ++k)
                    {
                        AddAmounts(amounts, EnergizeAmounts(k, kWaterShieldOrb));
                    }
                    bool phaseOk = !amounts.empty();
                    for (size_t i = 0; i < amounts.size(); ++i)
                    {
                        phaseOk = phaseOk && Within(amounts[i], want, 0);
                    }
                    ok = ok && phaseOk;
                    value += std::string(phase ? "," : "") + names[phase] + "=" + Shown(amounts);
                }
                // The cooldown phase: an orb at its first swing, none 3400 ms after it, one 3600 ms after it.
                std::vector<int64> cd[3];
                for (uint32 i = 0; i < 3; ++i)
                {
                    AddAmounts(cd[i], EnergizeAmounts(kCdFirst + 1 + i, kWaterShieldOrb));
                }
                bool const cdStaged = Kept(st, kCdFirst, "rank") == 1 && Kept(st, kCdFirst, "shield") == kShieldCharges;
                bool const cdFirst = cd[0].size() == 1;
                bool const cdRefused = cd[1].empty();
                bool const cdGranted = cd[2].size() == 1;
                std::string swings;
                for (uint32 i = 0; i < 3; ++i)
                {
                    swings += (i ? "/" : "") + std::to_string(Kept(st, kCdFirst + 1 + i, "swings"));
                }
                value += ",swings=" + swings + std::string(",cd=") + (cdFirst ? std::string(cdRefused ? "refused" : "granted") + "/" + (cdGranted ? "granted" : "refused") : std::string("none"));
                ok = ok && staged && cdStaged && cdFirst && cdRefused && cdGranted;
                std::string const detail =
                    "each orb is 52128's scaled base " + std::to_string(Kept(st, 0, "baseMilli")) + " thousandths raised by the rank's percent (" +
                    std::to_string(Kept(st, 0, "points")) + " for rank 3, " + std::to_string(Kept(st, 1 + kSwings, "points")) + " for rank 1, " +
                    std::to_string(Kept(st, 2 * (1 + kSwings), "points")) + " for none, each read from the rank's effect 1), cut once, exactly; at least one orb in each phase; the staging held: " +
                    (staged && cdStaged ? "yes" : "no") + "; Water Shield's proc cooldown of 3500 ms refuses the swing 3400 ms after an orb and grants the one 3600 ms after it";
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

            /// 52128's effect 0 as UnitCombat::CalculateSpellDamage reckons a scaled effect at `level`, uncut and in thousandths:
            /// the scaling row's coefficient times the level's table value of the row's class (no cast-time or nerf term at
            /// level 85). 0 when the spell has no scaling row or the level is not past the terms.
            static int64 OrbBaseMilli(uint32 level)
            {
                SpellEntry const* orb = sSpellStore.LookupEntry(kWaterShieldOrb);
                SpellScalingEntry const* scaling = orb ? orb->GetSpellScaling() : NULL;
                if (!scaling || !scaling->Coefficient[0] || scaling->CastTimeMax || level < scaling->NerfMaxLevel)
                {
                    return 0;
                }
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                return gt ? int64(double(scaling->Coefficient[0] * gt->value) * 1000.0 + 0.5) : 0;
            }

            /// The charges of the holder of `spell` on `unit`; 0 for none.
            static int64 ChargesOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            static constexpr uint32 kWaterShield = 52127;              ///< 3 charges; its proc casts 52128
            static constexpr uint32 kWaterShieldOrb = 52128;           ///< the mana restore
            static constexpr uint32 kRanks[3] = { 51881, 16261, 0 };   ///< Improved Shields rank 3, rank 1, none
            static constexpr int64 kShieldCharges = 3;
            static constexpr uint32 kStepMs = 1200;
            static constexpr uint32 kSwings = 4;
            static constexpr uint32 kPhases = 3;
            static constexpr uint32 kCdFirst = kPhases * (1 + kSwings);       ///< the cooldown phase's preparing step
            static constexpr uint32 kRefusedAfterMs = 3400;                    ///< the second swing after the first's orb
            static constexpr uint32 kGrantedAfterMs = 3600;                    ///< the third swing after it
            static constexpr uint32 kSteps = kCdFirst + 4;
            static constexpr uint32 kMaxSwings = 8;                            ///< the swings a cooldown step may take to land one
        };
    }

    void RegisterShamanImprovedShieldsScenarios(Runner& r)
    {
        r.Register(new ShamanImprovedShieldsWater());
    }
}
