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
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanLavaSurge.cpp
 * @brief Lava Surge (1689): the Lava Burst cooldown a Flame Shock tick resets, counted over thirty-six ticks.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Flame Shock (8050), Lava Burst (51505), Lava Surge rank 2 (77756) and its notice (77762), the Glyph
        /// of Flame Shock (55447), the Elemental overload (77222), the Mastery passive (86478) and the Elemental tree's primary
        /// spells (60188, 62099), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& LavaSurgePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8050: 49 fields, fnv 82ea7a2a
                { 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51505: 26 fields, fnv a7771e5a
                { 51505, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77756: 26 fields, fnv ba87eed9
                { 77756, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77762: 26 fields, fnv 1b2f1172
                { 77762, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55447: 49 fields, fnv 29e2aacd
                { 55447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86478: 26 fields, fnv d7de8265
                { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 60188: 49 fields, fnv 480072b3
                { 60188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 1178679974560771 }, { "eff0.EffectSpellClassMask.Flags2", 2654208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 62099: 72 fields, fnv 6ebbb652
                { 62099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 17592186044419 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 17592186044419 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1689 `shaman-lava-surge`: a level 85 dwarf shaman at 3000 spell power with one point in the Elemental tree, Precision
         * (13843), his spell crit at -100, Lava Surge rank 2 (77756: 20 percent) and the Glyph of Flame Shock (55447: +50 percent
         * duration, a 27 s Flame Shock) put on him by call with him as their caster (lesson 22), and four Camels in a line (A ten
         * yards ahead, B, C and D four yards apart: nothing here needs them close). Each step lasts 732 ms: the first four cast a
         * Flame Shock (8050) at one Camel each, triggered, so that the four shocks tick 732 ms apart and no two ticks of a 3 s
         * period land in one step (a step is shorter than a quarter of the period); every step, after reading the one before,
         * puts Lava Burst's (51505) 8 s cooldown on him by call (the store runs on time(NULL), which the harness does not
         * advance: a cooldown is never over by itself). The read of the step before, at the next step's act: whether the cooldown
         * is gone, how many cuts of it (SMSG_MODIFY_COOLDOWN of 51505, which the proc's cut sends once for each proc that finds the
         * cooldown running) its windows hold and how many Flame Shock ticks (SMSG_PERIODICAURALOG of 8050). The notice
         * (77762) is a triggered dummy with no visual and no aura: it sends no packet, so the cut packet is the proc's evidence.
         * 42 steps: the shocks run 27 s from their casts, the last tick at 29.2 s, and the last step reads the one before it.
         *
         * `lavaSurge`: `ticks=<the Flame Shock ticks counted>,procs=<the cuts counted>,resets=<the steps whose cooldown was
         * gone>`. A shock of 27 s ticks nine times (8050's attributes hold no tick at the apply), so thirty-six ticks come of
         * four shocks; the count is printed and at least 32 are wanted (the tick at an aura's last moment may fall either side
         * of its removal), each a roll of 20 percent. OK at `ticks=36,procs=<n>,resets=<n>` with n of 1 or more (the chance of
         * no proc in 36 rolls is 0.03 percent, ruling 5), every step with a cut finding its cooldown gone at the next act and
         * every step with none finding it still running, the shocks lasting 27 s. The master has no row: nothing resets, BUG at
         * `ticks=36,procs=0,resets=0`.
         */
        class ShamanLavaSurge : public ElementalProofScenario
        {
        public:
            ShamanLavaSurge() : ElementalProofScenario("shaman-lava-surge", 1689, "lavaSurge") {}

        protected:
            std::vector<uint32> Spells() const override { return { kFlameShock }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 4.0f }, { 0.0f, 8.0f }, { 0.0f, 12.0f } };
            }

            void AfterStage(Player& p) override
            {
                ElementalProofScenario::AfterStage(p);
                PutAura(&p, kLavaSurgeRankTwo, &p);
                PutAura(&p, kGlyphOfFlameShock, &p);
                m_rec.Note(U(kLavaSurgeRankTwo) + " put on him with him as its caster: " + HolderOf(&p, kLavaSurgeRankTwo) + "; " +
                           U(kGlyphOfFlameShock) + ": " + HolderOf(&p, kGlyphOfFlameShock));
            }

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
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), LavaSurgePrints().begin(), LavaSurgePrints().end());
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
                if (k > 0)
                {
                    // The step before, read now that it is over: its windows hold what it saw.
                    reads["gone"] = p->HasSpellCooldown(kLavaBurst) ? 0 : 1;
                    reads["cuts"] = int64(CutsIn(k - 1));
                    reads["ticks"] = int64(TickAmounts(k - 1, kFlameShock).size());
                    if (reads["gone"] || reads["cuts"] || reads["ticks"])
                    {
                        m_rec.Note("the step before: " + std::to_string(reads["ticks"]) + " ticks, " + std::to_string(reads["cuts"]) +
                                   " cuts of Lava Burst's cooldown; the cooldown is " + (reads["gone"] ? "gone" : "running"));
                    }
                }
                if (k < kCamels)
                {
                    Creature* shocked = k < st.targets.size() ? Get(st.targets[k]) : NULL;
                    PutPrecision(*p);
                    if (!shocked)
                    {
                        m_rec.Note("the Camel was not spawned");
                    }
                    else
                    {
                        p->Casting().RemoveSpellCooldown(kFlameShock, true);
                        p->CastSpell(shocked, kFlameShock, true);
                        SpellAuraHolder* holder = shocked->Auras().GetSpellAuraHolder(kFlameShock, p->GetObjectGuid());
                        reads["shocked"] = holder ? 1 : 0;
                        reads["seconds"] = holder ? int64(holder->GetAuraMaxDuration() / 1000) : -1;
                        m_rec.Note(std::string("his Flame Shock on Camel ") + char('A' + k) + ": " + (holder ? "held" : "not held") + ", " +
                                   std::to_string(reads["seconds"]) + " s");
                    }
                }
                // Lava Burst's cooldown, 8 s from now.
                p->Casting().GetSpellCooldownMgr().AddSpellCooldown(kLavaBurst, 0, WorldClock::NowUnixMs() + int64(kCooldownSeconds) * 1000);
                reads["armed"] = p->HasSpellCooldown(kLavaBurst) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool staged = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    staged = staged && Kept(st, k, "armed") == 1;
                    if (k < kCamels)
                    {
                        staged = staged && Kept(st, k, "shocked") == 1 && Kept(st, k, "seconds") == kShockSeconds;
                    }
                }
                int64 ticks = 0;
                int64 procs = 0;
                int64 resets = 0;
                bool consequence = true;
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    int64 const cuts = Kept(st, k, "cuts");
                    int64 const gone = Kept(st, k, "gone");
                    ticks += Kept(st, k, "ticks");
                    procs += cuts;
                    resets += gone;
                    consequence = consequence && (cuts > 0) == (gone == 1);
                }
                bool const ok = staged && ticks >= kTicksLeast && procs >= 1 && procs == resets && consequence;
                std::string const line = "ticks=" + std::to_string(ticks) + ",procs=" + std::to_string(procs) + ",resets=" + std::to_string(resets);
                std::string const detail =
                    "Lava Surge (77756: 20 percent) gives each tick of his Flame Shock a chance to reset the cooldown of Lava Burst (51505): "
                    "four Flame Shocks (27 s with the glyph, so nine ticks each) were put on four Camels with the cooldown armed for 8 s at each "
                    "step; the ticks counted were " + std::to_string(ticks) + " (at least " + std::to_string(kTicksLeast) + " wanted); the cooldown was cut " +
                    std::to_string(procs) + " times and found gone at " + std::to_string(resets) + " steps (wanted at least one, and one for the other: the ticks "
                    "land in steps of their own, so each proc is one cut and each cut leaves the cooldown gone by the next step; every step agreed: " +
                    (consequence ? "yes" : "no") + "); the staging held, the four shocks cast and lasting 27 s and the cooldown armed each step: " +
                    (staged ? "yes" : "no") + "; the notice (77762) sends no packet and is not counted";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kLavaBurst = 51505;
            static constexpr uint32 kLavaSurgeRankTwo = 77756;
            static constexpr uint32 kGlyphOfFlameShock = 55447;
            static constexpr uint32 kStepMs = 732;                 ///< under a quarter of Flame Shock's 3 s period
            static constexpr uint32 kSteps = 42;
            static constexpr uint32 kCamels = 4;
            static constexpr int64 kShockSeconds = 27;             ///< Flame Shock's 18 s and the glyph's 50 percent
            static constexpr int64 kTicksLeast = 32;
            static constexpr time_t kCooldownSeconds = 8;          ///< Lava Burst's 8 s

            /// How many SMSG_MODIFY_COOLDOWN packets of Lava Burst's cooldown step k's windows hold: a proc's cut. The packet is
            /// the spell (uint32), the owner's raw guid (uint64) and the signed milliseconds (int32), 16 bytes.
            uint32 CutsIn(uint32 k) const
            {
                uint32 count = 0;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> cuts = m_rec.SeenIn(windows[w], SMSG_MODIFY_COOLDOWN);
                    for (size_t i = 0; i < cuts.size(); ++i)
                    {
                        std::vector<uint8> const& payload = cuts[i]->payload;
                        if (payload.size() != 16)
                        {
                            continue;
                        }
                        uint32 spell = 0;
                        for (uint32 b = 0; b < 4; ++b)
                        {
                            spell |= uint32(payload[b]) << (8 * b);
                        }
                        if (spell == kLavaBurst)
                        {
                            ++count;
                        }
                    }
                }
                return count;
            }
        };
    }

    void RegisterShamanLavaSurgeScenarios(Runner& r)
    {
        r.Register(new ShamanLavaSurge());
    }
}
