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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "Opcodes.h"
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockImprovedSoulFire.cpp
 * @brief Improved Soul Fire's and Soul Leech's scenario: their second ranks (18120 and 30295) on a Destruction
 * warlock. Orders 1363 and 1381 (the first rank's chance).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1363 `warlock-improved-soul-fire-soul-leech`: Improved Soul Fire's second rank (18120: 8 percent, a proc chance
         * of 100) and Soul Leech's second rank (30295: 4 percent of the maximum health and of the maximum mana, a chance of
         * 100) taught as spells, their auras put on him by call when learning left him without them, on the same warlock,
         * with Soul Fire (6353). His mana is set to its maximum before the cast, which is the cast handler's
         * (CastAsHandler); his health and his mana are set to half of their maxima by call just before it (setup). Steps,
         * each a wait whose act is named:
         *  1. at 0.3 s: his maxima read and his health and mana set to half, then Soul Fire at the Camel, a cast of 4.0 s and
         *     a flight of 0.3 s; the step lasts 5.0 s;
         *  2. at 5.3 s: what he holds of 85383 and of 57669 read; the step marks the end.
         * The heal and the energize are read as the logs of 30294 in the first step's windows (the heal about him, the
         * energize of his mana), which the regeneration of Replenishment and his own cannot blur.
         *
         * `isfleech`: `isf=buff=<85383's amount>/<its whole duration in ms>;leech=health=<the heal in thousandths of his
         * maximum health>,mana=<the energize in thousandths of his maximum mana>,replenishment=<1/ its whole duration in ms
         * when he holds 57669, else 0>`. OK at `isf=buff=8/20000;leech=health=40,mana=40,replenishment=1/15000`: Soul Fire's
         * hit puts the buff of the talent's 8 percent on him for 20000 ms (the client's text: "Increases your Fire and Shadow
         * damage done by $s1% for $85383d after you deal damage with Soul Fire"; the buff's first effect holds the points the
         * row hands it), heals him for 4 percent of his maximum health and gives him 4 percent of his maximum mana (the heal's
         * two effects, each the aura's 4, the fraction cut off as the engine cuts it: maximum x 4 / 100), and casts
         * Replenishment on him (15000 ms; alone in a group of one, as the engine's targeting leaves him). The master, at world
         * 22.16.028, reaches the talent's dummy aura in the legacy handler, which casts nothing, and Soul Leech's aura in the
         * engine's own handler, which hands the aura's value to the heal's first effect alone:
         * `isf=buff=none;leech=health=40,mana=0,replenishment=0` (BUG).
         */
        class WarlockImprovedSoulFireSoulLeech : public WarlockDestructionProcsScenario
        {
        public:
            WarlockImprovedSoulFireSoulLeech() : WarlockDestructionProcsScenario("warlock-improved-soul-fire-soul-leech", 1363, "isfleech") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kImprovedSoulFire, kSoulLeech }; }
            std::vector<uint32> Spells() const override { return { kSoulFire, kImprovedSoulFire, kSoulLeech }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulFireMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kSoulFire, kImprovedSoulFire, kSoulFireBuff, kSoulLeech, kSoulLeechHeal, kReplenishment });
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
                ObjectGuid const own = p->GetObjectGuid();
                if (k == kSoulFireStep)
                {
                    reads["maxHealth"] = int64(p->GetMaxHealth());
                    reads["maxMana"] = int64(p->GetMaxPower(POWER_MANA));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    p->SetHealth(p->GetMaxHealth() / 2);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                    ReadHolder(reads, p, kSoulFireBuff, own, "before");
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " and mana " + U(p->GetPower(POWER_MANA)) + " of " +
                               U(p->GetMaxPower(POWER_MANA)) + " set to half by call; his 85383 before the cast: " + (reads["before.held"] ? "held" : "not held"));
                    reads["cast"] = int64(CastAsHandler(p, kSoulFire, camel, uint8(k + 1)));
                    m_rec.Note("he casts Soul Fire at the Camel: cast " + U(uint32(reads["cast"])));
                    return;
                }
                ReadHolder(reads, p, kSoulFireBuff, own, "isf");
                ReadHolder(reads, p, kReplenishment, own, "rep");
                m_rec.Note("after Soul Fire his 85383: " + std::string(reads["isf.held"] ? "held" : "not held") + ", amount " + std::to_string(reads["isf.amount"]) +
                           ", whole " + std::to_string(reads["isf.whole"]) + " ms; his 57669: " + (reads["rep.held"] ? "held" : "not held") + ", whole " +
                           std::to_string(reads["rep.whole"]) + " ms");
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, kSoulFireStep, "cast") == int64(kSoulFire) && Kept(st, kSoulFireStep, "before.held") == 0;
                std::vector<std::string> const hit = HitAmounts(kSoulFireStep, kSoulFire);
                bool const landed = hit.size() == 1;
                int64 const maxHealth = Kept(st, kSoulFireStep, "maxHealth");
                int64 const maxMana = Kept(st, kSoulFireStep, "maxMana");
                std::vector<uint32> const heals = HealsOf(kSoulFireStep, kSoulLeechHeal);
                std::string const energize = EnergizeAmounts(kSoulFireStep, kSoulLeechHeal);
                bool const oneEnergize = energize.find('+') == std::string::npos;
                int64 const heal = heals.size() == 1 ? int64(heals[0]) : -1;
                int64 const mana = energize.empty() ? 0 : oneEnergize ? std::atoll(energize.c_str()) : -1;
                int64 const isfHeld = Kept(st, kEndStep, "isf.held");
                int64 const isfAmount = Kept(st, kEndStep, "isf.amount");
                int64 const isfWhole = Kept(st, kEndStep, "isf.whole");
                int64 const repHeld = Kept(st, kEndStep, "rep.held");
                int64 const repWhole = Kept(st, kEndStep, "rep.whole");
                bool const buffed = isfHeld == 1 && isfAmount == kBuffPercent && isfWhole == kBuffMs;
                bool const healed = heal >= 0 && Within(heal, maxHealth * kLeechPercent / 100, 1);
                bool const energized = mana == maxMana * kLeechPercent / 100;
                bool const replenished = repHeld == 1 && repWhole == kReplenishmentMs;
                bool const ok = ran && landed && buffed && healed && energized && replenished;
                std::string const value = std::string("isf=buff=") + (isfHeld == 1 ? std::to_string(isfAmount) + "/" + std::to_string(isfWhole) : std::string("none")) +
                                          ";leech=health=" + std::to_string(Permille(heal, maxHealth)) + ",mana=" + std::to_string(Permille(mana, maxMana)) +
                                          ",replenishment=" + (repHeld == 1 ? "1/" + std::to_string(repWhole) : std::string("0"));
                std::string const detail =
                    "Soul Fire (" + U(kSoulFire) + ") with Improved Soul Fire's second rank (" + U(kImprovedSoulFire) + ") puts the buff (" + U(kSoulFireBuff) + ") on him with the "
                    "talent's 8 percent for 20000 ms, and with Soul Leech's second rank (" + U(kSoulLeech) + ") the heal (" + U(kSoulLeechHeal) + ") restores 4 percent of his maximum "
                    "health and of his maximum mana (maximum x 4 / 100, cut) and Replenishment (" + U(kReplenishment) + ") lands on him for 15000 ms; the 3.3.5 code casts nothing for the "
                    "talent's dummy aura and hands the leech's value to the heal's first effect alone";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulFireMs = 5000;         ///< a cast of 4.0 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kSoulFireStep = 0;
            static constexpr uint32 kEndStep = 1;

            /// The heals of `spell` about him in step k's windows, in order: each heal with its overheal.
            std::vector<uint32> HealsOf(uint32 k, uint32 spell) const
            {
                std::vector<uint32> amounts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == spell && log.target == m_rec.Roles().self)
                    {
                        amounts.push_back(log.heal + log.overheal);
                    }
                }
                return amounts;
            }
        };

        /**
         * S1381 `warlock-improved-soul-fire-rank-1`: Improved Soul Fire's first rank (18119: a dummy aura of 4 percent whose aura
         * options give a proc chance of 50: `spell_info.py 18119`), put on a level 85 Destruction warlock by call (the warlock as
         * its caster; not taught), whose Soul Fire (6353) is cast sixteen times at the Camel six yards ahead, each cast short
         * by Emberstorm's second rank (17955, a flat -1000 ms) and Decimation's buff (63167, a percent of -40: 1400 ms with
         * both, as 1379 reads), both put on him by call afresh before each cast. His mana is set to its maximum before each
         * cast, which is the cast handler's (CastAsHandler), and the buff (85383) is taken off him before each cast, so that
         * each hit is read for the buff it alone gives. Steps, each a wait whose act is named:
         *  1. to 16. at 0.3 s and every 2.3 s: the buff left by the cast before read, then its holder taken off, the Camel's
         *     health set to its maximum (it would die by the 14th hit of about 6,000 each), then Soul Fire;
         *  17. at 37.1 s: the buff left by the sixteenth cast read; the step marks the end.
         *
         * `isf1`: `isf1=chance=<effective chance>,procs=<casts after which the buff stands>/<casts>,buff=<the amounts of the buffs read joined by +>/<its
         * whole duration in ms>`. OK when the procs lie from 2 to 14 of the 16 casts (the chance is 50 percent: a roll that
         * never or always won would lie outside the band with a chance of about 0.05 percent), each buff holds the talent's 4
         * percent and the whole 20,000 ms of 85383, Soul Fire landed each time, and the effective chance read (the proc row's own chance or else
         * the spell's) is exactly 50 (`chance=`; the band alone would also accept 25 or 75 percent). Rank 2 (18120, a chance of 100) is
         * 1363's. The master reads the same world row: the line proves the roll on both trees.
         */
        class WarlockImprovedSoulFireRank1 : public WarlockProofScenario
        {
        public:
            WarlockImprovedSoulFireRank1() : WarlockProofScenario("warlock-improved-soul-fire-rank-1", 1381, "isf1") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSoulFire }; }

            void AfterStage(Player& p) override
            {
                WarlockProofScenario::AfterStage(p);
                PutAura(&p, kRank1, &p);
                PutAura(&p, kEmberstorm, &p);
                m_rec.Note("his Improved Soul Fire rank 1 (" + U(kRank1) + ") put on him by call: " + HolderOf(&p, kRank1) + "; Emberstorm rank 2 (" + U(kEmberstorm) +
                           "): " + HolderOf(&p, kEmberstorm));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kCasts; ++k)
                {
                    steps.push_back(Wait(kCastMs));
                }
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({ kSoulFire, kImprovedSoulFire, kSoulFireBuff }), Extra());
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
                    SpellProcEventEntry const* event = sSpellMgr.GetSpellProcEvent(kRank1);
                    SpellEntry const* rank = sSpellStore.LookupEntry(kRank1);
                    reads["chance"] = (event && event->customChance) ? int64(event->customChance) : int64(rank ? rank->GetProcChance() : 0);
                    m_rec.Note("the effective proc chance of " + U(kRank1) + ": " + std::to_string(reads["chance"]));
                }
                if (k > 0)
                {
                    ReadHolder(reads, p, kSoulFireBuff, p->GetObjectGuid(), "before");
                    m_rec.Note("the buff after cast " + U(k) + ": " + std::string(reads["before.held"] ? "held" : "not held") + ", amount " +
                               std::to_string(reads["before.amount"]) + ", whole " + std::to_string(reads["before.whole"]) + " ms");
                }
                if (k == kCasts)
                {
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kSoulFireBuff);
                p->Auras().RemoveAurasDueToSpell(kDecimation);
                PutAura(p, kDecimation, p);
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kSoulFire, camel, k);
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                uint32 procs = 0;
                bool buffs = true;
                std::string amounts;
                int64 whole = -1;
                for (uint32 k = 0; k < kCasts; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kSoulFire) && HitAmounts(k, kSoulFire).size() == 1;
                    if (Kept(st, k + 1, "before.held") == 1)
                    {
                        ++procs;
                        buffs = buffs && Kept(st, k + 1, "before.amount") == kRank1Percent && Kept(st, k + 1, "before.whole") == kBuffMs;
                        amounts += (amounts.empty() ? "" : "+") + std::to_string(Kept(st, k + 1, "before.amount"));
                        whole = Kept(st, k + 1, "before.whole");
                    }
                }
                bool const ok = ran && buffs && Kept(st, 0, "chance") == 50 && procs >= kProcsLow && procs <= kProcsHigh;
                std::string const value = "isf1=chance=" + std::to_string(Kept(st, 0, "chance")) + ",procs=" + U(procs) + "/" + U(kCasts) + ",buff=" + (amounts.empty() ? std::string("none") : amounts) + "/" + std::to_string(whole);
                std::string const detail =
                    "with Improved Soul Fire's first rank (" + U(kRank1) + ", a chance of 50 percent) Soul Fire's hit (" + U(kSoulFire) + ") puts the buff (" + U(kSoulFireBuff) +
                    ") on him after about half of sixteen casts, from 2 to 14 (the effective chance is 50), each with the talent's 4 percent for 20000 ms";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRank1 = 18119;             ///< Improved Soul Fire rank 1: 4 percent at a proc chance of 50
            static constexpr uint32 kEmberstorm = 17955;        ///< rank 2: -1000 ms on Soul Fire
            static constexpr uint32 kDecimation = 63167;        ///< Decimation rank 2's buff: -40 percent on Soul Fire's casting time, 10,000 ms
            static constexpr int64 kRank1Percent = 4;          ///< 18119's first effect
            static constexpr uint32 kCasts = 16;
            static constexpr uint32 kProcsLow = 2;
            static constexpr uint32 kProcsHigh = 14;
            static constexpr uint32 kCastMs = 2300;             ///< a cast of 1.4 s, a flight of 0.3 s and the margin
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = kCasts + 1;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 18119: 72 fields, fnv 6518167d
                    { 18119, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 36592571606106980 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 17955: 49 fields, fnv 85fdb5f7
                    { 17955, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -250 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 274877906944 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 63167: 49 fields, fnv 6dbd521f
                    { 63167, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 256 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockImprovedSoulFireScenarios(Runner& r)
    {
        r.Register(new WarlockImprovedSoulFireSoulLeech());
        r.Register(new WarlockImprovedSoulFireRank1());
    }
}
