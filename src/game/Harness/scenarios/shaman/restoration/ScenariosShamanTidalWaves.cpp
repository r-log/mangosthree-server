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
#include "spells/data/SpellMgr.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanTidalWaves.cpp
 * @brief Tidal Waves (1727): a Riptide or a Chain Heal gives two charges that shorten the next Healing Wave or Greater
 * Healing Wave and raise a Healing Surge's critical chance, one charge to each cast end.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Tidal Waves rank 3 (51564), its buff (53390), Nature's Swiftness (16188) and the six heals the
        /// scenario casts (Healing Wave 331, Healing Surge 8004, Chain Heal 1064, Riptide 61295, Unleash Life 73685 with
        /// Unleash Elements 73680, Greater Healing Wave 77472), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& TidalWavesPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51564: 26 fields, fnv 98af4f75
                { 51564, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 35184372089024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 53390: 49 fields, fnv de400938
                { 53390, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.EffectSpellClassMask.Flags2", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16188: 26 fields, fnv 12c6ceaa
                { 16188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 140737488357827 }, { "eff0.EffectSpellClassMask.Flags2", 1114240 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1064: 26 fields, fnv 49ad2047
                { 1064, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 319 }, { "eff0.EffectBonusCoefficient", 1051931443 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 4 }, { "eff0.EffectDieSides", 49 }, { "eff0.EffectRealPointsPerLevel", 1075838976 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 61295: 72 fields, fnv 2851010d
                { 61295, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 638 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 53 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectBonusCoefficient", 1038509670 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 73685: 72 fields, fnv bd8e64e0
                { 73685, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1045287666 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 448 }, { "eff1.EffectSpellClassMask.Flags2", 65552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags2", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 73680: 26 fields, fnv ece5df3e
                { 73680, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77472: 26 fields, fnv 15b43baa
                { 77472, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1064799568 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1727 `shaman-tidal-waves`: the Restoration stage, Tidal Waves rank 3 (51564) put on him by call with himself as its
         * caster, and his friend 15 yards away in his group at half health. His spell crit stays at none (the stage's crit aura),
         * so the crit modifier of the buff is its presence, not a roll. Eight steps, each acting at its start and read at its
         * end; every cast with a casting time is a cast as the cast handler makes it (a Healing Wave, a Healing Surge and a
         * Greater Healing Wave), so that the start packet tells his client its casting time, and each lands in the wait of its
         * step: the state it leaves is read in the next step's act, before that act changes it. 0. the stage (Tidal Waves put
         * on, the engine's casting times of the two waves with no buff reckoned); 1. a Healing Wave, the plain casting time
         * told; 2. a Riptide at the friend, triggered, the buff read at the step's read; 3. a Healing Wave, the casting time
         * told; 4. a Healing Surge; 5. a Chain Heal, triggered, the buff read at the step's read, and the jumps counted;
         * 6. a Greater Healing Wave, the casting time told; 7. Nature's Swiftness at himself, triggered, then a Greater Healing
         * Wave, whose casting time is told and whose charge is read at the step's read (Nature's Swiftness cast by its own
         * spell, its cooldown taken off by call, so that the aura it leaves is the real one).
         *
         * The casting time of a wave with the buff is judged against the engine's own sum: the casting time of the spell at his
         * level, taken through his modifier manager as Spell::Prepare takes it (SpellModMgr::ApplySpellMod, the percent
         * modifiers summed against the base and the flat ones added, Purification's -500 among them), then his cast speed.
         * It must be below the plain casting time told in step 1 (the Greater Healing Wave's below its own sum with the buff
         * off, reckoned in step 0) and equal to that sum; both are printed.
         *
         * `tidal`: `tidal=<held>[/<charges>/<effect 0>/<effect 1>/<ms>],wave=<told>/<charges>,surge=<charges>,chain=<charges>,
         * ghw=<told>/<charges>,ns=<told>/<charges>`, a charge count of `-` for a buff that is gone. OK at `tidal=1/2/-30/30/
         * 15000,wave=1600/1,surge=-,chain=2,ghw=1600/1,ns=0/1` at his cast speed of 1 (3000 less 30 percent less Purification's
         * 500): the Greater Healing Wave Nature's Swiftness makes instant leaves the charge the buff held (the buff's cast-time
         * effect has nothing to shorten: the retail 4.3.4 sniff, build 15595, one such cast left both charges). The master
         * spends the charge: BUG at `tidal=1/2/-30/30/15000,wave=1600/1,surge=-,chain=2,ghw=1600/1,ns=0/-`.
         */
        class ShamanTidalWaves : public RestorationProofScenario
        {
        public:
            ShamanTidalWaves() : RestorationProofScenario("shaman-tidal-waves", 1727, "tidalWaves") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kRiptide, kChainHealSpell, kHealingWave, kHealingSurge, kGreaterHealingWave, kNaturesSwiftness };
            }

            /// The friend, 15 yards from him in his group.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                m_staged = StageFriend(p, kAheadYards);
                m_rec.Note(std::string("the friend ") + (m_staged ? "spawned" : "not spawned") + ", 15 yards from him, in his group");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), TidalWavesPrints().begin(), TidalWavesPrints().end());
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
                    reads["heldNow"] = Holds(p, kTidalWavesBuff);
                    reads["chargesNow"] = ChargesOfHolder(p, kTidalWavesBuff);
                    if (k == 2)
                    {
                        reads["amount0"] = AmountOf(p, kTidalWavesBuff, EFFECT_INDEX_0);
                        reads["amount1"] = AmountOf(p, kTidalWavesBuff, EFFECT_INDEX_1);
                        SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kTidalWavesBuff);
                        reads["duration"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    }
                    if (k == kSteps - 1)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                Player* friendPlayer = Friend();
                bool const here = m_staged && friendPlayer && friendPlayer->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("the friend was not staged as wanted");
                    return;
                }
                // the state the step before left, read before this act changes it
                reads["held"] = Holds(p, kTidalWavesBuff);
                reads["charges"] = ChargesOfHolder(p, kTidalWavesBuff);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                HalveHealth(friendPlayer);
                if (k == 0)
                {
                    PutAura(p, kTidalWaves, p);
                    reads["percent"] = AmountOf(p, kTidalWaves, EFFECT_INDEX_0);
                    reads["castSpeed"] = int64(std::lround(p->GetFloatValue(UNIT_MOD_CAST_SPEED) * 1000.0f));
                    reads["engineWave"] = EngineCastTime(*p, kHealingWave);
                    reads["engineGhw"] = EngineCastTime(*p, kGreaterHealingWave);
                    m_rec.Note("Tidal Waves rank 3 put on him by call: " + std::string(p->Auras().HasAura(kTidalWaves) ? "held" : "not held") + ", its percent " +
                               std::to_string(Kept(st, 0, "percent")) + "; his cast speed " + std::to_string(Kept(st, 0, "castSpeed")) +
                               " thousandths; with no buff the engine's casting time is " + std::to_string(Kept(st, 0, "engineWave")) +
                               " ms for a Healing Wave and " + std::to_string(Kept(st, 0, "engineGhw")) + " ms for a Greater Healing Wave");
                    return;
                }
                m_rec.Note("the buff now: " + std::string(Kept(st, k, "held") == 1 ? "held" : "gone") + ", " + std::to_string(Kept(st, k, "charges")) + " charges");
                switch (k)
                {
                    case 1:
                    case 3:
                    case 6:
                    {
                        uint32 const spell = k == 6 ? kGreaterHealingWave : kHealingWave;
                        reads["engine"] = EngineCastTime(*p, spell);
                        p->Casting().RemoveSpellCooldown(spell, true);
                        reads["cast"] = CastAsHandler(p, spell, friendPlayer, uint8(k + 1)) ? 1 : 0;
                        m_rec.Note("his " + U(spell) + " at the friend, cast as the handler makes it; the engine's casting time with the buff as it stands " +
                                   std::to_string(Kept(st, k, "engine")) + " ms");
                        break;
                    }
                    case 2:
                    case 5:
                    {
                        uint32 const spell = k == 2 ? kRiptide : kChainHealSpell;
                        p->Casting().RemoveSpellCooldown(spell, true);
                        m_rec.Note("his " + U(spell) + " at the friend, triggered");
                        p->CastSpell(friendPlayer, spell, true);
                        break;
                    }
                    case 4:
                    {
                        p->Casting().RemoveSpellCooldown(kHealingSurge, true);
                        reads["cast"] = CastAsHandler(p, kHealingSurge, friendPlayer, uint8(k + 1)) ? 1 : 0;
                        m_rec.Note("his Healing Surge at the friend, cast as the handler makes it");
                        break;
                    }
                    case 7:
                    {
                        p->Casting().RemoveSpellCooldown(kNaturesSwiftness, true);
                        p->CastSpell(p, kNaturesSwiftness, true);
                        reads["swiftness"] = Holds(p, kNaturesSwiftness);
                        p->Casting().RemoveSpellCooldown(kGreaterHealingWave, true);
                        reads["cast"] = CastAsHandler(p, kGreaterHealingWave, friendPlayer, uint8(k + 1)) ? 1 : 0;
                        m_rec.Note(std::string("Nature's Swiftness cast at himself, triggered: ") + (Kept(st, 7, "swiftness") == 1 ? "held" : "not held") +
                                   "; his Greater Healing Wave at the friend, cast as the handler makes it");
                        break;
                    }
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "percent") <= 0 || Kept(st, 0, "engineWave") <= 0 ||
                    Kept(st, 0, "engineGhw") <= 0)
                {
                    return "BUG(staging: the steps did not all run, or the friend, Tidal Waves or the engine's casting times were not staged as wanted)";
                }
                // each cast with a casting time went off as a cast of the spell it names
                bool cast = true;
                for (uint32 k : { 1u, 3u, 4u, 6u, 7u })
                {
                    cast = cast && Kept(st, k, "cast") == 1;
                }
                CastPath const plain = CastPathOf(1);
                CastPath const wave = CastPathOf(3);
                CastPath const surge = CastPathOf(4);
                CastPath const ghw = CastPathOf(6);
                CastPath const swift = CastPathOf(7);
                cast = cast && plain.go == kHealingWave && wave.go == kHealingWave && surge.go == kHealingSurge && ghw.go == kGreaterHealingWave &&
                       swift.go == kGreaterHealingWave;
                if (!cast)
                {
                    return "BUG(staging: a cast of the scenario did not go off as the spell it names)";
                }
                int64 const percent = Kept(st, 0, "percent");

                // the buff Riptide gave, at the read of step 2
                bool const held = Kept(st, 2, "heldNow") == 1;
                int64 const charges = Kept(st, 2, "chargesNow");
                bool const shaped = held && charges == 2 && Kept(st, 2, "amount0") == -percent && Kept(st, 2, "amount1") == percent &&
                                    Kept(st, 2, "duration") == 15000;
                std::string const tidal = held ? "1/" + std::to_string(charges) + "/" + std::to_string(Kept(st, 2, "amount0")) + "/" +
                                                     std::to_string(Kept(st, 2, "amount1")) + "/" + std::to_string(Kept(st, 2, "duration"))
                                               : std::string("0");

                // each wave's told time against the engine's sum and the plain time, and the charge left
                int64 const plainTold = plain.castTime;
                int64 const waveTold = wave.castTime;
                int64 const ghwTold = ghw.castTime;
                bool const waveOk = waveTold == Kept(st, 3, "engine") && waveTold < plainTold && plainTold == Kept(st, 1, "engine") &&
                                    Kept(st, 4, "charges") == 1;
                bool const ghwOk = ghwTold == Kept(st, 6, "engine") && ghwTold < Kept(st, 0, "engineGhw") && Kept(st, 7, "charges") == 1;
                bool const surgeOk = Kept(st, 5, "held") == 0 && Kept(st, 5, "charges") == 0;
                bool const chainOk = Kept(st, 5, "heldNow") == 1 && Kept(st, 5, "chargesNow") == 2;
                // the instant Greater Healing Wave spends no charge: the buff stands with the charge it held
                bool const swiftOk = swift.castTime == 0 && Kept(st, 7, "heldNow") == 1 && Kept(st, 7, "chargesNow") == Kept(st, 7, "charges");

                std::string const line = "tidal=" + tidal + ",wave=" + std::to_string(waveTold) + "/" + Left(Kept(st, 4, "held"), Kept(st, 4, "charges")) +
                                         ",surge=" + Left(Kept(st, 5, "held"), Kept(st, 5, "charges")) + ",chain=" +
                                         Left(Kept(st, 5, "heldNow"), Kept(st, 5, "chargesNow")) + ",ghw=" + std::to_string(ghwTold) + "/" +
                                         Left(Kept(st, 7, "held"), Kept(st, 7, "charges")) + ",ns=" + std::to_string(swift.castTime) + "/" +
                                         Left(Kept(st, 7, "heldNow"), Kept(st, 7, "chargesNow"));
                bool const ok = shaped && waveOk && ghwOk && surgeOk && chainOk && swiftOk;
                std::string detail =
                    "Riptide gives Tidal Waves' buff with its two charges, the cut and the crit of the rank's percent and its 15 seconds; a Healing Wave "
                    "with the buff is told to his client in " + std::to_string(waveTold) + " ms against " + std::to_string(plainTold) + " ms plain, "
                    "the engine's own sum for it with the buff held being " + std::to_string(Kept(st, 3, "engine")) + " ms (his cast speed " +
                    std::to_string(Kept(st, 0, "castSpeed")) + " thousandths), and takes one charge; a Healing Surge takes the other; Chain Heal gives it "
                    "back with two; a Greater Healing Wave is told in " + std::to_string(ghwTold) + " ms against " + std::to_string(Kept(st, 0, "engineGhw")) +
                    " ms plain, its sum with the buff " + std::to_string(Kept(st, 6, "engine")) + " ms, and takes one; under Nature's Swiftness a Greater "
                    "Healing Wave is instant (told in " + std::to_string(swift.castTime) + " ms) and takes none. Chain Heal's jumps, not judged: " +
                    std::to_string(JumpsOf(5)) + " heals of it landed on units other than the friend in the step's windows";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kTidalWaves = 51564;
            static constexpr uint32 kTidalWavesBuff = 53390;
            static constexpr uint32 kNaturesSwiftness = 16188;
            static constexpr uint32 kSteps = 8;
            static constexpr float kAheadYards = 15.0f;        ///< the friend's distance ahead of him, in his +y direction

            /// The time each step lasts: the stage; a plain Healing Wave of 2.5 s; a Riptide; the Healing Wave, the Healing
            /// Surge, the Chain Heal and the Greater Healing Wave, each with room for its casting time and a margin; the last.
            static constexpr uint32 kStepMs[kSteps] = { 1500, 3200, 2000, 2500, 2500, 2500, 2500, 1500 };

            bool m_staged = false;

            /// `charges` of a buff that was `held`, or `-` for a buff that was not.
            static std::string Left(int64 held, int64 charges)
            {
                return held == 1 ? std::to_string(charges) : std::string("-");
            }

            /// The casting time the engine gives `spell` for him as it stands, as Spell::Prepare reckons it (GetSpellCastTime
            /// of a cast): the spell's time at his level (its SpellScaling row for a player, the cast-times store otherwise),
            /// taken through his modifier manager (SpellModMgr::ApplySpellMod: the percent modifiers summed against the base,
            /// the flat ones added) to 0 at the lowest, then his cast speed; -1 for no such spell.
            static int64 EngineCastTime(Player& p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return -1;
                }
                uint32 base = GetSpellCastTime(info);
                if (SpellScalingEntry const* scaling = info->GetSpellScaling())
                {
                    uint32 const level = p.getLevel();
                    if (level >= uint32(scaling->CastTimeMaxLevel))
                    {
                        base = uint32(scaling->CastTimeMax);
                    }
                }
                int32 modified = int32(base);
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, SPELLMOD_CASTING_TIME, modified);
                }
                uint32 const time = modified > 0 ? uint32(modified) : 0;
                return int64(uint32(time * p.GetFloatValue(UNIT_MOD_CAST_SPEED)));
            }

            /// The heals of Chain Heal that landed on a unit but the friend in step k's windows: the jumps, whichever landed.
            uint32 JumpsOf(uint32 k) const
            {
                uint32 jumps = 0;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                Player const* friendPlayer = Friend();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == kChainHealSpell &&
                        (!friendPlayer || log.target != friendPlayer->GetObjectGuid().GetRawValue()))
                    {
                        ++jumps;
                    }
                }
                return jumps;
            }
        };
    }

    void RegisterShamanTidalWavesScenarios(Runner& r)
    {
        r.Register(new ShamanTidalWaves());
    }
}
