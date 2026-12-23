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

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanTelluricCurrents.cpp
 * @brief Telluric Currents (1734): a Lightning Bolt returns a percent of its damage as mana.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Telluric Currents (82984 rank 1, 82988 rank 2), its energize (82987), Lightning Bolt (403) and
        /// Precision (13843), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& TelluricCurrentsPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 82984: 26 fields, fnv 1db8dbc8
                { 82984, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 35184372089024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82988: 26 fields, fnv cfe594fe
                { 82988, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 35184372089024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82987: 26 fields, fnv f0025c2c
                { 82987, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1734 `shaman-telluric-currents`: the Restoration stage, Telluric Currents rank 2 (82988) put on him by call with himself
         * as its caster and Precision (13843, +6% spell hit) so that his bolt does not miss a level 85 Camel, his crit taken to none
         * by the stage's aura (-100) so that the bolt is one plain hit, no Elemental mastery staged (so no overload copy). Two
         * steps, each acting at its start:
         *  0. the stage (1 s): the rank and Precision put on him;
         *  1. (5 s): his mana set to half its maximum (a full bar would hold the energize back), his auto-attack stopped, and
         *     Lightning Bolt (403) cast at the Camel as the spellbook casts it (the cast handler), full cast time.
         * The bolt lands in the step's wait (a 2.5 s cast and its flight) and its two logs, the damage and the energize, are read
         * from the step's windows.
         *
         * `telluric`: `mana=<energize logs of 82987>/<percent>pct`, the percent being the rank's own (the held aura's effect 0, read
         * in the act), or `mana=0` for no log. OK at `mana=1/40pct`: one energize of 82987 whose amount is the held percent of the
         * bolt's damage log (the damage after absorbs: the Camel holds none), within one point, the bolt having hit once. The
         * master has no Telluric Currents handler: BUG at `mana=0`. A bolt that did not hit once, or a staging that did not hold
         * (the rank, an absorb on the Camel, a crit), reads BUG (staging).
         */
        class ShamanTelluricCurrents : public RestorationProofScenario
        {
        public:
            ShamanTelluricCurrents() : RestorationProofScenario("shaman-telluric-currents", 1734, "telluric") {}

        protected:
            std::vector<uint32> Spells() const override { return { kLightningBolt }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStageMs), Wait(kBoltMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), TelluricCurrentsPrints().begin(), TelluricCurrentsPrints().end());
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
                if (k == 0)
                {
                    PutAura(p, kRankTwo, p);
                    PutAura(p, kPrecision, p);
                    reads["rank"] = Holds(p, kRankTwo);
                    reads["percent"] = AmountOf(p, kRankTwo, EFFECT_INDEX_0);
                    reads["precision"] = Holds(p, kPrecision);
                    m_rec.Note("Telluric Currents rank 2 put on him by call: " + std::string(Kept(st, 0, "rank") == 1 ? "held" : "not held") + ", its percent " +
                               std::to_string(Kept(st, 0, "percent")) + "; Precision " + (Kept(st, 0, "precision") == 1 ? "held" : "not held"));
                    return;
                }
                reads["camel"] = camel ? 1 : 0;
                if (!camel)
                {
                    m_rec.Note("no Camel to cast at");
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                p->Combat().AttackStop();
                p->Casting().RemoveSpellCooldown(kLightningBolt, true);
                reads["manaBefore"] = int64(p->GetPower(POWER_MANA));
                reads["absorbOnCamel"] = camel->Auras().HasAuraType(SPELL_AURA_SCHOOL_ABSORB) ? 1 : 0;
                reads["cast"] = int64(CastAsHandler(p, kLightningBolt, camel, uint8(k + 1)));
                m_rec.Note("he casts " + U(kLightningBolt) + " at the Camel in full, his mana " + std::to_string(Kept(st, k, "manaBefore")) + " of " +
                           std::to_string(int64(p->GetMaxPower(POWER_MANA))));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "rank") != 1 || Kept(st, 0, "percent") <= 0 || Kept(st, 0, "precision") != 1 ||
                    Kept(st, kBoltStep, "camel") != 1 || Kept(st, kBoltStep, "cast") != int64(kLightningBolt) || Kept(st, kBoltStep, "absorbOnCamel") != 0)
                {
                    return "BUG(staging: the steps did not all run, or the rank, Precision, the Camel, the cast or the Camel's lack of absorbs were not staged as wanted)";
                }
                std::vector<HitLog> const hits = HitLogsOf(kBoltStep, kLightningBolt);
                std::string const amounts = EnergizeAmounts(kBoltStep, kEnergize);
                uint32 const logs = amounts.empty() ? 0 : 1 + uint32(std::count(amounts.begin(), amounts.end(), '+'));
                if (hits.size() != 1 || hits[0].crit || hits[0].absorbed != 0)
                {
                    return "BUG(staging: " + U(uint32(hits.size())) + " damage logs of " + U(kLightningBolt) + " (one plain hit wanted), the first " +
                           (hits.empty() ? std::string("none") : std::string(hits[0].crit ? "a crit" : "no crit") + " with " + U(hits[0].absorbed) + " absorbed") + ")";
                }
                int64 const percent = Kept(st, 0, "percent");
                int64 const damage = int64(hits[0].damage);
                int64 const want = damage * percent / 100;
                int64 const amount = logs == 1 ? int64(std::atoll(amounts.c_str())) : -1;
                bool const ok = logs == 1 && amount >= want - 1 && amount <= want + 1 && want > 0;
                std::string const value = logs == 0 ? std::string("mana=0") : "mana=" + U(logs) + "/" + std::to_string(percent) + "pct";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       std::string("a Lightning Bolt returns the rank's percent of its damage as mana (82987, its energize log): the bolt hit for ") +
                       std::to_string(damage) + " (after absorbs: none on the Camel) and the energize " + (logs == 0 ? std::string("did not come") : "was " + amounts) +
                       ", the held percent of the damage being " + std::to_string(want) + ")";
            }

        private:
            static constexpr uint32 kLightningBolt = 403;
            static constexpr uint32 kRankTwo = 82988;
            static constexpr uint32 kEnergize = 82987;
            static constexpr uint32 kPrecision = 13843;
            static constexpr uint32 kStageMs = 1000;
            static constexpr uint32 kBoltMs = 5000;
            static constexpr uint32 kBoltStep = 1;
            static constexpr uint32 kSteps = 2;
        };
    }

    void RegisterShamanTelluricCurrentsScenarios(Runner& r)
    {
        r.Register(new ShamanTelluricCurrents());
    }
}
