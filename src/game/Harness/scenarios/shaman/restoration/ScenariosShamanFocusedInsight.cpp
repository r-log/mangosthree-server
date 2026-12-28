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
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanFocusedInsight.cpp
 * @brief Focused Insight (1724): a shock leaves a buff that cuts the cost of his next heal and raises the healing, on
 * Greater Healing Wave, Riptide and Healing Rain.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Focused Insight rank 3 (77796) with its buff (77800) and Healing Rain's carrier (96300), the
        /// shocks (Frost Shock 8056, Earth Shock 8042), the heals the scenario casts (Greater Healing Wave 77472, Riptide 61295) and
        /// Healing Rain (73920) with its heal (73921), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& FocusedInsightPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 77796: 49 fields, fnv 0528c51c
                { 77796, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77800: 72 fields, fnv aa4f953a
                { 77800, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 448 }, { "eff0.EffectSpellClassMask.Flags2", 1114128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 448 }, { "eff1.EffectSpellClassMask.Flags2", 65552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags2", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 96300: 26 fields, fnv 85591075
                { 96300, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8056: 49 fields, fnv a2b6460a
                { 8056, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 88 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 7 }, { "eff1.EffectRealPointsPerLevel", 1067030938 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8042: 49 fields, fnv f993f465
                { 8042, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 16 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77472: 26 fields, fnv 15b43baa
                { 77472, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1064799568 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 61295: 72 fields, fnv 2851010d
                { 61295, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 638 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 53 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectBonusCoefficient", 1038509670 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 73920: 49 fields, fnv 351054fa
                { 73920, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 88 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 73921: 26 fields, fnv 3ff05ca7
                { 73921, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1826 }, { "eff0.EffectBonusCoefficient", 1033610723 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 347 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1724 `shaman-focused-insight`: the Restoration stage with Focused Insight rank 3 (77796) put on him by call with
         * himself as its caster, the Camel 20 yards ahead and his friend 8 yards ahead of him (in front of him, so that his
         * own casts at the friend are in front) at half health, in his group. His shocks and his Greater Healing Wave and Riptide are
         * his own casts as the cast handler makes them (the spellbook check, the cost taken: a triggered cast costs nothing),
         * his mana at its maximum before each; Healing Rain is cast at the friend's place, triggered. His crit is none (the
         * stage's crit aura), and every cooldown he casts again is taken off by call. Steps (the friend's health halved before
         * every heal):
         *  1. stage: the percents his spell modifiers make of 100 for Greater Healing Wave, Riptide's heal over time and Healing
         *  Rain's heal, and the plain range of Greater Healing Wave and of Healing Rain's heal through the engine; 2. a plain Healing
         *  Wave: its cost and its heal; 3. a plain Riptide: its heal over time's amount; 4. Frost Shock at the Camel, whose cost
         *  is the mana it takes; 5. Greater Healing Wave: its cost and its heal; 6. Earth Shock; 7. Riptide (the old one off the
         *  friend); 8. Earth Shock; 9. Healing Rain, read before its second tick, the rain taken off at the read; 10. Healing Rain
         *  again with no buff standing: the first tick of this plain rain, read, the rain taken off at the read.
         *
         * The buff 77800 is judged by its three effects: effect 0 is minus the shock's cost times 75 percent (rank 3's effect
         * 0) within a point, effects 1 and 2 are rank 3's effect 1 (30). A heal under it is judged against the modifier
         * the engine's own spell modifiers hold at the cast (the Purification of the stage adds to the same percent: a heal
         * under the buff is the plain heal times (the stage's percent + 30) over the stage's percent, which is 1.24 and not 1.30
         * while Purification stands): the heal lies in the plain range scaled by that ratio (two points each side), and the cost
         * is the plain cost less the cut, of which his other cost percents take at most a twentieth. Riptide's amount is the plain one scaled by the ratio of its periodic
         * percents within two points; Healing Rain's first tick lies in its own plain range scaled by its percents with the
         * carrier (96300) standing, which holds the percent 30 for the rain; and a rain cast with no buff afterwards heals in the
         * plain range and the carrier is gone.
         *
         * `focusedInsight`: `buff=<held>/<effect 0>/<effect 1>/<effect 2>,greater=<plain|cut+30|other>,riptide=<plain|+30|other>,
         * rain=<carrier held>/<its effect 0>:<plain|+30|other>,plainRain=<plain|other>/<absent|held>`. OK at `buff=1/-<cut>/30/30,
         * greater=cut+30,riptide=+30,rain=1/30:+30,plainRain=plain/absent`. The master has no row on the shocks and none on
         * Healing Rain's cast: BUG at `buff=0,greater=plain,riptide=plain,rain=0,plainRain=plain/absent`.
         */
        class ShamanFocusedInsight : public RestorationProofScenario
        {
        public:
            ShamanFocusedInsight() : RestorationProofScenario("shaman-focused-insight", 1724, "focusedInsight") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kFrostShock, kEarthShock, kGreaterHealingWave, kRiptide, kHealingRainSpell };
            }

            float TargetDistance() const override { return 20.0f; }

            /// The friend, 8 yards ahead of him in his group.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                m_staged = StageFriendInFront(p, kAheadYards);
                m_rec.Note(std::string("the friend ") + (m_staged ? "spawned" : "not spawned") + ", 8 yards ahead of him, in his group");
            }

            std::vector<Step> Steps() const override
            {
                static uint32 const ms[kSteps] = { 1500, 4500, 4000, 2500, 4500, 2500, 4000, 2500, 1500, 1500 };
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(ms[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), FocusedInsightPrints().begin(), FocusedInsightPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* friendPlayer = Friend();
                if (atRead)
                {
                    ReadAtEnd(st, k, p, friendPlayer, reads);
                    return;
                }
                reads["ran"] = 1;
                bool const here = m_staged && friendPlayer && camel && friendPlayer->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("the friend was not staged as wanted");
                    return;
                }
                if (k == kStageStep)
                {
                    PutAura(p, kRankThree, p);
                    HalveHealth(friendPlayer);
                    reads["rank"] = Holds(p, kRankThree);
                    reads["modWave"] = ModifiedPercent(*p, kGreaterHealingWave, SPELLMOD_DAMAGE);
                    reads["modRip"] = ModifiedPercent(*p, kRiptide, SPELLMOD_DOT);
                    reads["modRain"] = ModifiedPercent(*p, kRainHeal, SPELLMOD_DAMAGE);
                    HealBand const wave = BandOf(*p, *friendPlayer, kGreaterHealingWave);
                    HealBand const rain = BandOf(*p, *friendPlayer, kRainHeal);
                    reads["waveKnown"] = wave.known ? 1 : 0;
                    reads["waveLow"] = wave.low;
                    reads["waveHigh"] = wave.high;
                    reads["rainKnown"] = rain.known ? 1 : 0;
                    reads["rainLow"] = rain.low;
                    reads["rainHigh"] = rain.high;
                    m_rec.Note("Focused Insight rank 3 put on him by call; the percents his modifiers make of 100: Greater Healing Wave " + std::to_string(Kept(st, 0, "modWave")) +
                               ", Riptide's periodic " + std::to_string(Kept(st, 0, "modRip")) + ", Healing Rain's heal " + std::to_string(Kept(st, 0, "modRain")) +
                               "; the plain range of Greater Healing Wave " + std::to_string(wave.low) + " to " + std::to_string(wave.high) + ", of Healing Rain's heal " +
                               std::to_string(rain.low) + " to " + std::to_string(rain.high));
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                HalveHealth(friendPlayer);
                if (k == kRainStep || k == kPlainRainStep)
                {
                    p->Casting().RemoveSpellCooldown(kHealingRainSpell, true);
                    reads["modRainBefore"] = ModifiedPercent(*p, kRainHeal, SPELLMOD_DAMAGE);
                    float const x = friendPlayer->Where().X();
                    float const y = friendPlayer->Where().Y();
                    float const z = friendPlayer->Where().Z();
                    m_rec.Note(std::string("Healing Rain cast at the friend's place, triggered, with ") + (p->Auras().HasAura(kBuff) ? "the buff standing" : "no buff standing"));
                    p->CastSpell(x, y, z, kHealingRainSpell, true);
                    return;
                }
                if (IsShockStep(k))
                {
                    p->Casting().RemoveSpellCooldown(kFrostShock, true);
                    p->Casting().RemoveSpellCooldown(kEarthShock, true);
                    p->Casting().RemoveSpellCooldown(kFlameShock, true);
                    uint32 const shock = k == kFrostStep ? kFrostShock : kEarthShock;
                    if (k == kEarthStep)
                    {
                        // Greater Healing Wave is a 2.5 s cast: it lands in the wait of the step before, after that step's read,
                        // so whether it spent the buff is read here, before this shock grants a new one
                        reads["waveBuffLeft"] = Holds(p, kBuff);
                    }
                    int64 const before = p->GetPower(POWER_MANA);
                    reads["cast"] = CastAsHandler(p, shock, camel, uint8(k + 1)) ? 1 : 0;
                    reads["cost"] = before - int64(p->GetPower(POWER_MANA));
                    m_rec.Note("his " + U(shock) + " at the Camel takes " + std::to_string(Kept(st, k, "cost")) + " mana");
                    return;
                }
                if (k == kRipplePlainStep || k == kRippleBuffStep)
                {
                    friendPlayer->Auras().RemoveAurasDueToSpell(kRiptide);
                    p->Casting().RemoveSpellCooldown(kRiptide, true);
                    reads["modRipBefore"] = ModifiedPercent(*p, kRiptide, SPELLMOD_DOT);
                    reads["cast"] = CastAsHandler(p, kRiptide, friendPlayer, uint8(k + 1)) ? 1 : 0;
                    m_rec.Note("his Riptide at the friend, cast as the handler makes it");
                    return;
                }
                // Greater Healing Wave, plain at the second step and under the buff at the fifth.
                reads["modWaveBefore"] = ModifiedPercent(*p, kGreaterHealingWave, SPELLMOD_DAMAGE);
                reads["cast"] = CastAsHandler(p, kGreaterHealingWave, friendPlayer, uint8(k + 1)) ? 1 : 0;
                Spell const* cast = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                reads["cost"] = cast && cast->m_spellInfo->ID == kGreaterHealingWave ? int64(cast->GetPowerCost()) : -1;
                m_rec.Note("his Greater Healing Wave at the friend takes " + std::to_string(Kept(st, k, "cost")) + " mana (-1 for no cast)");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "rank") != 1 || Kept(st, 0, "waveKnown") != 1 ||
                    Kept(st, 0, "rainKnown") != 1 || Kept(st, kFrostStep, "cast") != 1 || Kept(st, kEarthStep, "cast") != 1 ||
                    Kept(st, kWavePlainStep, "cast") != 1 || Kept(st, kWaveBuffStep, "cast") != 1 || Kept(st, kRipplePlainStep, "cast") != 1 ||
                    Kept(st, kRippleBuffStep, "cast") != 1 || Kept(st, kFrostStep, "cost") <= 0 || Kept(st, kWavePlainStep, "cost") <= 0 ||
                    Kept(st, kWaveBuffStep, "cost") < 0)
                {
                    return "BUG(staging: the steps did not all run, or the friend, the rank or a cast were not staged as wanted)";
                }
                // The buff, read at the end of the first shock.
                int64 const held = Kept(st, kFrostStep, "buff");
                int64 const e0 = Kept(st, kFrostStep, "e0");
                int64 const e1 = Kept(st, kFrostStep, "e1");
                int64 const e2 = Kept(st, kFrostStep, "e2");
                int64 const shockCost = Kept(st, kFrostStep, "cost");
                int64 const rankCut = Kept(st, kFrostStep, "rankCut");
                int64 const rankPercent = Kept(st, kFrostStep, "rankPercent");
                int64 const wantCut = shockCost * rankCut / 100;
                bool const buffOk = held == 1 && e0 >= -wantCut - 1 && e0 <= -wantCut + 1 &&
                                    e1 == rankPercent && e2 == rankPercent && rankPercent > 0;
                std::string const buff = held == 1 ? "1/" + std::to_string(e0) + "/" + std::to_string(e1) + "/" + std::to_string(e2) : std::string("0");

                // Greater Healing Wave: plain at the second step, under the buff at the fifth.
                int64 const plainCost = Kept(st, kWavePlainStep, "cost");
                int64 const buffCost = Kept(st, kWaveBuffStep, "cost");
                int64 const cut = held == 1 ? -e0 : 0;
                FoundHeal const plainWave = FirstOf(kWavePlainStep, kGreaterHealingWave);
                FoundHeal const buffWave = FirstOf(kWaveBuffStep, kGreaterHealingWave);
                int64 const modPlain = Kept(st, 0, "modWave");
                int64 const modBuff = Kept(st, kWaveBuffStep, "modWaveBefore");
                int64 const lo = Kept(st, 0, "waveLow");
                int64 const hi = Kept(st, 0, "waveHigh");
                std::string wave = "other";
                bool const costPlain = buffCost >= plainCost - 1 && buffCost <= plainCost + 1;
                // the plain cost less the cut, itself cut by the percent his other cost modifiers take off (the flat comes
                // first): Greater Healing Wave costs more than the cut (33 percent of base mana against 13.5), where Healing
                // Wave (9 percent) would cost nothing
                int64 const taken = plainCost - buffCost;
                bool const costCut = cut > 0 && plainCost > cut && taken <= cut + 1 && taken * 100 >= cut * 95;
                bool const healPlain = buffWave.found && InBand(int64(buffWave.amount), lo, hi, 1, 1);
                bool const healBuffed = buffWave.found && modBuff - modPlain == rankPercent && modPlain > 0 && InBand(int64(buffWave.amount), lo, hi, modBuff, modPlain);
                if (plainWave.found && InBand(int64(plainWave.amount), lo, hi, 1, 1))
                {
                    if (costCut && healBuffed)
                    {
                        wave = "cut+30";
                    }
                    else if (costPlain && healPlain)
                    {
                        wave = "plain";
                    }
                }
                bool const waveGone = Kept(st, kEarthStep, "waveBuffLeft") == 0;

                // Riptide: the periodic amount, plain at the third step and under the buff at the seventh.
                int64 const ripPlain = Kept(st, kRipplePlainStep, "tick");
                int64 const ripBuff = Kept(st, kRippleBuffStep, "tick");
                int64 const ripModPlain = Kept(st, 0, "modRip");
                int64 const ripModBuff = Kept(st, kRippleBuffStep, "modRipBefore");
                std::string riptide = "other";
                if (ripPlain > 0 && ripBuff > 0 && ripModPlain > 0)
                {
                    int64 const scaled = ripPlain * ripModBuff / ripModPlain;
                    if (ripModBuff - ripModPlain == rankPercent && ripBuff >= scaled - 2 && ripBuff <= scaled + 2)
                    {
                        riptide = "+30";
                    }
                    else if (ripBuff >= ripPlain - 1 && ripBuff <= ripPlain + 1)
                    {
                        riptide = "plain";
                    }
                }
                bool const ripGone = Kept(st, kRippleBuffStep, "buffHeld") == 0;

                // Healing Rain: the carrier and the first tick under it; then a plain rain.
                int64 const carrier = Kept(st, kRainStep, "carrier");
                int64 const carrierAmount = Kept(st, kRainStep, "carrierAmount");
                FoundHeal const rainTick = FirstOf(kRainStep, kRainHeal);
                int64 const rainLo = Kept(st, 0, "rainLow");
                int64 const rainHi = Kept(st, 0, "rainHigh");
                int64 const rainModPlain = Kept(st, 0, "modRain");
                int64 const rainModHeld = Kept(st, kRainStep, "modRainAfter");
                std::string rain = "other";
                if (rainTick.found)
                {
                    if (rainModHeld - rainModPlain == rankPercent && rainModPlain > 0 && InBand(int64(rainTick.amount), rainLo, rainHi, rainModHeld, rainModPlain))
                    {
                        rain = "+30";
                    }
                    else if (InBand(int64(rainTick.amount), rainLo, rainHi, 1, 1))
                    {
                        rain = "plain";
                    }
                }
                bool const rainGone = Kept(st, kRainStep, "buffHeld") == 0;
                std::string const rainToken = carrier == 1 ? "1/" + std::to_string(carrierAmount) + ":" + rain : std::string("0");
                FoundHeal const plainTick = FirstOf(kPlainRainStep, kRainHeal);
                bool const plainOk = plainTick.found && InBand(int64(plainTick.amount), rainLo, rainHi, 1, 1);
                bool const absent = Kept(st, kPlainRainStep, "carrier") == 0;
                std::string const plainToken = std::string(plainOk ? "plain" : "other") + "/" + (absent ? "absent" : "held");

                bool const ok = buffOk && wave == "cut+30" && waveGone && riptide == "+30" && ripGone && carrier == 1 && carrierAmount == rankPercent &&
                                rain == "+30" && rainGone && plainOk && absent;
                std::string const line = "buff=" + buff + ",greater=" + wave + ",riptide=" + riptide + ",rain=" + rainToken + ",plainRain=" + plainToken;
                return line + (ok ? "(OK: " : "(BUG: ") + std::string("after a shock that cost ") + std::to_string(shockCost) + " mana (rank 3 cuts " + std::to_string(rankCut) +
                       " percent of it: " + std::to_string(wantCut) + ") the buff holds the cut and +" + std::to_string(rankPercent) + " on the heal and on Riptide's heal over time; "
                       "his next Greater Healing Wave cost " + std::to_string(buffCost) + " against a plain " + std::to_string(plainCost) + " and healed " +
                       (buffWave.found ? U(buffWave.amount) : std::string("nothing")) + " against a plain range " + std::to_string(lo) + " to " + std::to_string(hi) +
                       " (the stage's modifier " + std::to_string(modPlain) + " percent, " + std::to_string(modBuff) + " with the buff), the buff gone after it (" + (waveGone ? "yes" : "no") +
                       "); Riptide's periodic amount " + std::to_string(ripBuff) + " against a plain " + std::to_string(ripPlain) + "; Healing Rain under the buff left the carrier (" +
                       (carrier == 1 ? "held" : "not held") + ") and its first tick healed " + (rainTick.found ? U(rainTick.amount) : std::string("nothing")) + " against a plain range " +
                       std::to_string(rainLo) + " to " + std::to_string(rainHi) + ", the buff gone (" + (rainGone ? "yes" : "no") + "); a rain cast after it with no buff healed " +
                       (plainTick.found ? U(plainTick.amount) : std::string("nothing")) + " and the carrier was " + (absent ? "gone" : "held") + ")";
            }

        private:
            static constexpr uint32 kRankThree = 77796;
            static constexpr uint32 kBuff = 77800;
            static constexpr uint32 kCarrier = 96300;
            static constexpr uint32 kFrostShock = 8056;
            static constexpr uint32 kEarthShock = 8042;
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kHealingRainSpell = 73920;
            static constexpr uint32 kRainHeal = 73921;
            static constexpr uint32 kSteps = 10;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kWavePlainStep = 1;
            static constexpr uint32 kRipplePlainStep = 2;
            static constexpr uint32 kFrostStep = 3;
            static constexpr uint32 kWaveBuffStep = 4;
            static constexpr uint32 kEarthStep = 5;
            static constexpr uint32 kRippleBuffStep = 6;
            static constexpr uint32 kRainShockStep = 7;
            static constexpr uint32 kRainStep = 8;
            static constexpr uint32 kPlainRainStep = 9;
            static constexpr float kAheadYards = 8.0f;         ///< the friend's distance ahead of him, in his +x direction

            bool m_staged = false;

            /// Whether step k is one of his shocks: the first (Frost Shock), the second and the third (Earth Shock).
            static bool IsShockStep(uint32 k)
            {
                return k == kFrostStep || k == kEarthStep || k == kRainShockStep;
            }

            /// Whether `amount` lies in the plain range `lo` to `hi` scaled by `numerator` / `denominator`, two points each side.
            static bool InBand(int64 amount, int64 lo, int64 hi, int64 numerator, int64 denominator)
            {
                if (lo <= 0 || hi < lo || denominator <= 0)
                {
                    return false;
                }
                return amount >= lo * numerator / denominator - 2 && amount <= hi * numerator / denominator + 2;
            }

            /// The first heal of `spell` the friend took in step k's windows.
            struct FoundHeal
            {
                bool found = false;
                uint32 amount = 0;
            };

            FoundHeal FirstOf(uint32 k, uint32 spell) const
            {
                FoundHeal first;
                std::vector<HealLog> const logs = HealLogsOf(k, spell, m_friend);
                if (!logs.empty())
                {
                    first.found = true;
                    first.amount = logs[0].heal;
                }
                return first;
            }

            /// What step k's read keeps: the buff's holder and effects, the carrier, the Riptide's periodic amount.
            void ReadAtEnd(St& st, uint32 k, Player* p, Player* friendPlayer, std::map<std::string, int64>& reads)
            {
                reads["read"] = 1;
                reads["buffHeld"] = Holds(p, kBuff);
                reads["carrier"] = Holds(p, kCarrier);
                reads["carrierAmount"] = AmountOf(p, kCarrier, EFFECT_INDEX_0);
                if (k == kFrostStep)
                {
                    reads["buff"] = Holds(p, kBuff);
                    reads["e0"] = AmountOf(p, kBuff, EFFECT_INDEX_0);
                    reads["e1"] = AmountOf(p, kBuff, EFFECT_INDEX_1);
                    reads["e2"] = AmountOf(p, kBuff, EFFECT_INDEX_2);
                    SpellEntry const* rank = sSpellStore.LookupEntry(kRankThree);
                    reads["rankCut"] = rank ? rank->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
                    reads["rankPercent"] = rank ? rank->CalculateSimpleValue(EFFECT_INDEX_1) : 0;
                }
                if (k == kRipplePlainStep || k == kRippleBuffStep)
                {
                    reads["tick"] = AmountOf(friendPlayer, kRiptide, EFFECT_INDEX_1);
                }
                if (k == kRainStep)
                {
                    reads["modRainAfter"] = ModifiedPercent(*p, kRainHeal, SPELLMOD_DAMAGE);
                }
                if (k == kRainStep || k == kPlainRainStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kHealingRainSpell);
                }
                if ((k == kRipplePlainStep || k == kRippleBuffStep) && friendPlayer)
                {
                    friendPlayer->Auras().RemoveAurasDueToSpell(kRiptide);
                }
                if (k == kSteps - 1)
                {
                    LeaveTheGroup(p);
                }
                (void)st;
            }
        };
    }

    void RegisterShamanFocusedInsightScenarios(Runner& r)
    {
        r.Register(new ShamanFocusedInsight());
    }
}
