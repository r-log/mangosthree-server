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
#include "combat/ThreatManager.h"
#include "data/world/ObjectMgr.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanNaturesGuardian.cpp
 * @brief Nature's Guardian (1726): the maximum health the shaman gains when a hit leaves him low, the cut of the
 * attacker's threat, and the cooldown. A moved mechanic: the master and the head read alike.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Nature's Guardian rank 3 (30884) with the trigger spell its effect names, which the client
        /// data lacks (18350), its buff (31616), Ancestral Resolve rank 2 (77830) and Healing Wave (331), as prints.py writes
        /// them from the client data (the stage's holders are printed beside them).
        std::vector<SpellPrint> const& NaturesGuardianPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 30884: 49 fields, fnv 7ac39a20
                { 30884, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 448 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18350 is absent from the client data
                { 18350, { { "absent", 1 } } },
                // 31616: 26 fields, fnv 8f86f00d
                { 31616, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 34 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77830: 26 fields, fnv dd00e443
                { 77830, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1726 `shaman-natures-guardian`: the Restoration stage (a level 85 dwarf shaman at 3000 spell power, the crit aura
         * at -100, Tidal Focus's rank, the Mastery passive learnt and a mastery rating added), a Camel 10 yards ahead that
         * holds 1000 threat on him (put on by call, UnitCombat::AddThreat, as Soulshatter's record does). Nature's Guardian rank 3
         * (30884) is put on him by call. Two steps of 3 s, each a wait whose act is a run of swings of the Camel at him
         * (UnitCombat::AttackerStateUpdate) until one landed (his health fell, or the Camel's threat on him was cut: the buff's
         * gain can lift his health back above where it was), at most eight, since a swing can miss, dodge or parry:
         *  1. his health set before each swing to the threshold's floor plus one point: the rule fires when his health less
         *     the hit's damage is under 30 percent of his maximum (rounded down), and with his health one above that floor
         *     every landed hit (a damage of 2 or more, which a level 85 Camel's hit always is) leaves him under it. His
         *     maximum, the Camel's threat on him before the landing swing and after it, and the holder of 31616 (its
         *     amount) are read in the act;
         *  2. the same again, 3 s later, at the floor of his new maximum (31616 raised it): the second landed hit is
         *     inside the 30 s proc cooldown (3 s of the world timer into 30), and the holder of 31616 must not be
         *     refreshed (its remaining time, read at the end of each step, is at least 1.5 s shorter than the first's, a
         *     step being 3 s) nor its amount changed, and the Camel's threat on him, read before and after that hit, must
         *     not be cut again.
         *
         * `naturesGuardian`: `guardian=<31616 held>/<its amount>,threat=<the cut>,second=<1 when the second hit renewed it>,
         * secondThreat=<the second hit's cut>`.
         * OK at `guardian=1/15pct,threat=-10pct,second=0,secondThreat=0pct`: the holder's amount is the rank's 15 percent of his maximum
         * before the hit (written `15pct` when it is, else `<amount>pts`), the Camel's threat on him after the hit is 90
         * percent of what it was (within a fifth of a percent), and the second hit renews nothing and cuts nothing
         * (within the same fifth of a percent). The master's arm cuts the threat before its cooldown check, so it reads
         * BUG at `guardian=1/15pct,threat=-10pct,second=0,secondThreat=-10pct`; the head reads OK.
         */
        class ShamanNaturesGuardian : public RestorationProofScenario
        {
        public:
            ShamanNaturesGuardian() : RestorationProofScenario("shaman-natures-guardian", 1726, "naturesGuardian") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), NaturesGuardianPrints().begin(), NaturesGuardianPrints().end());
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
                    SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kBuff);
                    reads["left"] = holder ? int64(holder->GetAuraDuration()) : -1;
                    reads["amountEnd"] = AmountOf(p, kBuff, EFFECT_INDEX_0);
                    return;
                }
                reads["ran"] = 1;
                reads["staged"] = camel ? 1 : 0;
                if (!camel)
                {
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kNaturesGuardian, p);
                    camel->Combat().AddThreat(p, kThreat);
                    reads["percent"] = AmountOf(p, kNaturesGuardian, EFFECT_INDEX_0);
                    SpellEntry const* rank = sSpellStore.LookupEntry(kNaturesGuardian);
                    reads["threshold"] = rank ? rank->CalculateSimpleValue(EFFECT_INDEX_1) : 0;
                    m_rec.Note("Nature's Guardian rank 3 put on him by call: " + std::string(p->Auras().HasAura(kNaturesGuardian) ? "held" : "not held") + ", its percent " +
                               std::to_string(Kept(st, 0, "percent")) + ", its threshold " + std::to_string(Kept(st, 0, "threshold")) +
                               "; the Camel holds " + std::to_string(int64(camel->Combat().GetThreatManager().getThreat(p) + 0.5f)) + " threat on him");
                }
                uint32 const threshold = uint32(Kept(st, 0, "threshold") > 0 ? Kept(st, 0, "threshold") : 30);
                int64 landed = 0;
                for (uint32 swing = 0; swing < kMaxSwings && !landed; ++swing)
                {
                    // the threshold's floor and one point: the rule needs health less damage under max x threshold / 100
                    uint32 const maxHealth = p->GetMaxHealth();
                    uint32 const health = uint32(uint64(maxHealth) * threshold / 100) + 1;
                    p->SetHealth(health);
                    reads["maxBefore"] = maxHealth;
                    reads["threatBefore"] = int64(camel->Combat().GetThreatManager().getThreat(p) * 1000.0f);
                    camel->Combat().AttackerStateUpdate(p);
                    reads["threatAfter"] = int64(camel->Combat().GetThreatManager().getThreat(p) * 1000.0f);
                    // a swing that landed lowered his health or, with the buff's gain added to it, cut the Camel's threat
                    // on him (a missed, dodged or parried swing does neither)
                    landed = p->GetHealth() < health || Kept(st, k, "threatAfter") != Kept(st, k, "threatBefore") ? 1 : 0;
                }
                reads["landed"] = landed;
                reads["buff"] = Holds(p, kBuff);
                reads["amount"] = AmountOf(p, kBuff, EFFECT_INDEX_0);
                m_rec.Note(std::string("the Camel's swing at him ") + (landed ? "landed" : "did not land in eight tries") + "; 31616 " +
                           (Kept(st, k, "buff") == 1 ? "held" : "not held") + "; his maximum health before the swing, the buff's amount and the Camel's threat before and after are kept");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "percent") <= 0 || Kept(st, 0, "landed") != 1 ||
                    Kept(st, 1, "landed") != 1)
                {
                    return "BUG(staging: the steps did not all run, the passive was not staged, or no swing landed in eight tries)";
                }
                int64 const percent = Kept(st, 0, "percent");
                int64 const maxBefore = Kept(st, 0, "maxBefore");
                int64 const amount = Kept(st, 0, "amount");
                bool const held = Kept(st, 0, "buff") == 1;
                bool const amountOk = held && amount == maxBefore * percent / 100;
                int64 const before = Kept(st, 0, "threatBefore");
                int64 const after = Kept(st, 0, "threatAfter");
                // 90 percent of the threat before, within a fifth of a percent of it (the thousandths the read keeps)
                bool const threatOk = before > 0 && after >= before * 9 / 10 - before / 500 && after <= before * 9 / 10 + before / 500;
                int64 const cutPercent = before > 0 ? int64(std::lround(double(after - before) * 100.0 / double(before))) : 0;
                // a second proc renews the holder: more time left than at the first read, or another amount
                bool const renewed = Kept(st, 1, "buff") != 1 || Kept(st, 1, "left") > Kept(st, 0, "left") - int64(kStepMs / 2) ||
                                     Kept(st, 1, "amountEnd") != Kept(st, 0, "amountEnd");
                int64 const beforeTwo = Kept(st, 1, "threatBefore");
                int64 const afterTwo = Kept(st, 1, "threatAfter");
                bool const secondKept = beforeTwo > 0 && afterTwo >= beforeTwo - beforeTwo / 500 && afterTwo <= beforeTwo + beforeTwo / 500;
                int64 const secondCut = beforeTwo > 0 ? int64(std::lround(double(afterTwo - beforeTwo) * 100.0 / double(beforeTwo))) : 0;
                std::string const line = "guardian=" + std::string(held ? "1" : "0") + "/" +
                                         (amountOk ? std::to_string(percent) + "pct" : std::to_string(amount) + "pts") +
                                         ",threat=" + std::to_string(cutPercent) + "pct,second=" + (renewed ? "1" : "0") +
                                         ",secondThreat=" + std::to_string(secondCut) + "pct";
                bool const ok = held && amountOk && threatOk && !renewed && secondKept;
                std::string const detail =
                    "a hit that leaves him under " + std::to_string(Kept(st, 0, "threshold")) + " percent of his maximum raises his maximum health by " +
                    std::to_string(percent) + " percent for 10 s (" + (amountOk ? "so it did" : "it did not") + ") and cuts the Camel's threat on him by a tenth (" +
                    (threatOk ? "so it did" : "it did not") + "), once in 30 s (the second landed hit " + (renewed ? "renewed the buff" : "renewed nothing") +
                    ", and " + (secondKept ? "cut no threat" : "cut the threat again") + "); the master's arm cuts the threat inside the cooldown, the class row does not";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kNaturesGuardian = 30884;      ///< rank 3: effect 0 holds 15, effect 1 holds the threshold 30
            static constexpr uint32 kBuff = 31616;                 ///< his maximum health up for 10 s
            static constexpr float kThreat = 1000.0f;              ///< the Camel's threat on him, put on by call
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kStepMs = 3000;
            static constexpr uint32 kMaxSwings = 8;
        };
    }

    void RegisterShamanNaturesGuardianScenarios(Runner& r)
    {
        r.Register(new ShamanNaturesGuardian());
    }
}
