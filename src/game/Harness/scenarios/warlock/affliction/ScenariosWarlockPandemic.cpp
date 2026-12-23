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
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockPandemic.cpp
 * @brief Pandemic's scenario: its second rank (85100) refreshing an Unstable Affliction. Orders 1329 and 1494 (the shorter global cooldown of the Banes and the Curses).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1329 `warlock-pandemic`: Pandemic rank 2 (85100: a chance of 100), Unstable Affliction (30108) at the Camel
         * ten yards ahead by a level 85 human warlock with no haste (15 s whole, a tick every 3 s) and no spell power, then
         * Drain Soul (1120) at the Camel with its health set to 20% of its maximum, below the 25% of the spell's third
         * effect. His mana is set to its maximum before each cast. Unstable Affliction is cast for 1.5 s and ticks at about
         * 4.8 s and every 3 s after it; Drain Soul ticks every 3 s from about 9.3 s, about 1.5 s from each of its ticks.
         * Steps, each a wait whose act is named:
         *  1. at 0.3 s: Unstable Affliction at the Camel;                               the step lasts 6 s;
         *  2. at 6.3 s: the word and the tick of his Unstable Affliction read, his spell power raised by 1000 by call, the
         *     Camel's health set to 20%, then Drain Soul at the Camel; read 0.3 s after;
         *                                                                              the step lasts 3.4 s;
         *  3. at 9.7 s: Unstable Affliction read, after the first tick of Drain Soul; the step lasts 3 s;
         *  4. at 12.7 s: read, after the second tick;                                  the step lasts 3 s;
         *  5. at 15.7 s: read, after the third tick, then the Camel's health set to 30%, above the 25%;
         *                                                                              the step lasts 3 s;
         *  6. at 18.7 s: read, after the fourth tick, which finds the Camel at 30%;    the step lasts 1 s;
         *  7. at 19.7 s: the channel ended by call.
         *
         * `pandemic`: `pandemic=ua=<whole>/<carry>/<due>/<left>,ticks=<age>:<carry>/<age>:<carry>/<age>:<carry>,
         * above=<the age after the fourth tick>,word=<the word before>/<its rise after each of the three ticks>,
         * tick=<the tick before>/<the tick after the first>`, the times to the nearest 100 ms. OK when, after each of the
         * first three ticks of Drain Soul (the Camel at 20%), Unstable Affliction is young (its age under a second) and its
         * whole duration is its 15 s plus the time its next tick had when the refresh came (the time to that tick at the
         * read plus the time since the refresh, within 900 ms), its word has risen by 1,800 (9 x 0.2 x the 1,000 spell
         * power he gained after the cast: the backlash reckoned again, within two points) and its tick has risen; and
         * after the fourth (the Camel at 30%) it is not refreshed: its age is the time since the third refresh, over 3 s.
         * The master has no refresh: the whole duration stays 15 s, the age grows, the word is not kept and the tick does
         * not rise (BUG), and the holder is gone at its 15 s, before the fourth tick's read.
         */
        class WarlockPandemicRefresh : public WarlockRefreshScenario
        {
        public:
            WarlockPandemicRefresh() : WarlockRefreshScenario("warlock-pandemic", 1329, "pandemic") {}

        protected:
            std::vector<uint32> Spells() const override { return { kUnstableAffliction, kDrainSoul, kPandemic }; }

            /// The word of the periodic effect of the warlock's Unstable Affliction on the Camel (the backlash a dispel
            /// of it will cast, which the holder keeps there where the engine's own legacy case keeps none: 0) and the
            /// aura's amount (a tick), kept in step k's reads as `word` and `amount`; -1 for no holder.
            void KeepWord(St& st, uint32 k, Creature* camel, Player* p)
            {
                SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kUnstableAffliction, p->GetObjectGuid());
                Aura* aura = holder ? holder->GetAuraByEffectIndex(kPeriodic) : NULL;
                st.seen[k].reads["word"] = holder ? int64(holder->ScriptWord(kPeriodic)) : -1;
                st.seen[k].reads["amount"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
                m_rec.Note("the word of his " + U(kUnstableAffliction) + " " + std::to_string(st.seen[k].reads["word"]) + ", its tick " +
                           std::to_string(st.seen[k].reads["amount"]) + " (-1 for none)");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kAfflictionMs), Wait(kSoulMs), Wait(kThirdMs), Wait(kThirdMs), Wait(kThirdMs), Wait(kLastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return RefreshPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kAffliction)
                    {
                        KeepDot(st, k, "post", camel, kUnstableAffliction);
                    }
                    return;
                }
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kAffliction)
                {
                    reads["pandemic"] = p->HasSpell(kPandemic) ? 1 : 0;
                    reads["cast"] = int64(CastAsHandler(p, kUnstableAffliction, camel, uint8(k + 1)));
                    m_rec.Note(std::string("he knows Pandemic (") + U(kPandemic) + "): " + (reads["pandemic"] ? "yes" : "no") + "; he casts Unstable Affliction: cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kSoul)
                {
                    KeepDot(st, k, "pre", camel, kUnstableAffliction);
                    KeepWord(st, k, camel, p);
                    p->ApplySpellPowerBonus(kExtraPower, true);
                    m_rec.Note("his spell power raised by " + std::to_string(kExtraPower) + " by call, after the Unstable Affliction was made");
                    camel->SetHealth(camel->GetMaxHealth() * kLowPercent / 100);
                    reads["camelHealth"] = camel->GetHealth();
                    reads["camelMax"] = camel->GetMaxHealth();
                    reads["cast"] = int64(CastAsHandler(p, kDrainSoul, camel, uint8(k + 1)));
                    m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " set to " + U(kLowPercent) +
                               "% by call; he casts Drain Soul: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kFirst || k == kSecond || k == kThird || k == kFourth)
                {
                    KeepDot(st, k, "tick", camel, kUnstableAffliction);
                    KeepWord(st, k, camel, p);
                    if (k == kThird)
                    {
                        camel->SetHealth(camel->GetMaxHealth() * kHighPercent / 100);
                        reads["camelHealth"] = camel->GetHealth();
                        reads["camelMax"] = camel->GetMaxHealth();
                        m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " set to " + U(kHighPercent) +
                                   "% by call, between two ticks of the channel");
                    }
                }
                else if (k == kEnd)
                {
                    p->Casting().InterruptNonMeleeSpells(false);
                    reads["ended"] = camel->Auras().HasAura(kDrainSoul) ? 0 : 1;
                    m_rec.Note(std::string("his channel ended by call: ") + (reads["ended"] ? "the Camel no longer holds Drain Soul" : "the Camel still holds Drain Soul"));
                }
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
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                Dot const first = KeptDot(st, kSoul, "pre");
                ran = ran && Kept(st, kAffliction, "pandemic") == 1 && Kept(st, kAffliction, "cast") == int64(kUnstableAffliction) &&
                      Kept(st, kSoul, "cast") == int64(kDrainSoul) && first.held && first.whole == kWholeMs && first.period == kPeriodMs;

                // After each of the first three ticks (the Camel at 20%) the dot is refreshed; after the fourth (30%) it is not.
                Dot const tick1 = KeptDot(st, kFirst, "tick");
                Dot const tick2 = KeptDot(st, kSecond, "tick");
                Dot const tick3 = KeptDot(st, kThird, "tick");
                Dot const tick4 = KeptDot(st, kFourth, "tick");
                bool const refreshed = Refreshed(tick1, first.whole) && Refreshed(tick2, first.whole) && Refreshed(tick3, first.whole);
                bool const above = tick4.held && tick4.Age() >= 3000;

                // The refresh re-reads his numbers: the word his Unstable Affliction keeps rises by what the spell power he
                // gained adds to the backlash (within two points: the fraction is cut off), and the tick rises with it.
                int64 const word0 = Kept(st, kSoul, "word");
                int64 const amount0 = Kept(st, kSoul, "amount");
                bool reread = word0 > 0 && amount0 > 0;
                for (uint32 k = kFirst; k <= kThird; ++k)
                {
                    int64 const gain = Kept(st, k, "word") - word0;
                    reread = reread && gain >= kBacklashGain - 2 && gain <= kBacklashGain + 2 && Kept(st, k, "amount") > amount0;
                }

                bool const ok = ran && refreshed && above && reread;
                std::string const value = "pandemic=ua=" + std::to_string(Round(tick1.whole)) + "/" + std::to_string(Round(tick1.whole - first.whole)) + "/" +
                                          std::to_string(Round(tick1.timer)) + "/" + std::to_string(Round(tick1.left)) + ",ticks=" +
                                          std::to_string(Round(tick1.Age())) + ":" + std::to_string(Round(tick1.whole - first.whole)) + "/" +
                                          std::to_string(Round(tick2.Age())) + ":" + std::to_string(Round(tick2.whole - first.whole)) + "/" +
                                          std::to_string(Round(tick3.Age())) + ":" + std::to_string(Round(tick3.whole - first.whole)) + ",above=" +
                                          (tick4.held ? std::to_string(Round(tick4.Age())) : std::string("none")) + ",word=" +
                                          std::to_string(word0) + "/" + std::to_string(Kept(st, kFirst, "word") - word0) + "/" +
                                          std::to_string(Kept(st, kSecond, "word") - word0) + "/" + std::to_string(Kept(st, kThird, "word") - word0) +
                                          ",tick=" + std::to_string(amount0) + "/" + std::to_string(Kept(st, kFirst, "amount"));
                std::string const detail =
                    "each damaging tick of Drain Soul (" + U(kDrainSoul) + ") at the Camel below 25% of its health, with Pandemic (" + U(kPandemic) +
                    ") at its chance of 100, refreshes his Unstable Affliction (" + U(kUnstableAffliction) + "): the whole duration 15 s plus the time to its next tick " +
                    "at the refresh, its age under a second after the tick, the word that keeps the backlash a dispel casts and the tick both reckoned again "
                    "with the spell power he gained after the cast (nine times 0.2 of it more in the word); a tick at the Camel at 30% refreshes nothing; "
                    "the 3.3.5 code has no such refresh";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int32 kWholeMs = 15000;            ///< Unstable Affliction's duration, the client's
            static constexpr int32 kPeriodMs = 3000;            ///< and its period
            static constexpr SpellEffectIndex kPeriodic = EFFECT_INDEX_1;   ///< its periodic damage effect, whose word keeps the backlash
            static constexpr int32 kExtraPower = 1000;          ///< the spell power he gains after the Unstable Affliction is made
            /// The backlash gained by that spell power: nine times 0.2, the coefficient of the periodic effect, of it.
            static constexpr int64 kBacklashGain = 1800;
            static constexpr uint32 kLowPercent = 20;           ///< under the 25% of Drain Soul's third effect
            static constexpr uint32 kHighPercent = 30;          ///< over it
            static constexpr uint32 kAfflictionMs = 6000;       ///< Unstable Affliction's 1.5 s cast, and its ticks at about 4.8 s
            static constexpr uint32 kSoulMs = 3400;             ///< to 9.7 s, 0.4 s after the first tick of Drain Soul
            static constexpr uint32 kThirdMs = 3000;            ///< one tick of Drain Soul
            static constexpr uint32 kLastMs = 1000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kAffliction = 0;
            static constexpr uint32 kFirst = 2;
            static constexpr uint32 kSecond = 3;
            static constexpr uint32 kThird = 4;
            static constexpr uint32 kFourth = 5;
            static constexpr uint32 kEnd = 6;
            static constexpr uint32 kSoul = 1;
        };

        /**
         * S1494 `warlock-pandemic-gcd`: Pandemic's shorter global cooldown on his Banes and Curses (issue #925, To prove 2/3,
         * "Pandemic's shorter global cooldown on Banes and Curses (998, 999 ms)": the retail sniff's 998 and 999 ms are the 1,500
         * ms less 500 under haste's rounding; here no haste). Pandemic's rank 2 (85100: ADD_FLAT_MODIFIER of -500, misc 21, the
         * global cooldown, on a class mask that names the Banes and the Curses; `spell_info.py 85100`) is put on him by call with
         * him as its caster (lesson 22; not taught). A level 85 human warlock (3000 spell power, Precision, no crit, no talent)
         * casts three instant spells at the Camel six yards ahead, each with its global cooldown read right after the call
         * (`Unit::GetGlobalCooldownMgr().GetGlobalCooldown(info)`, as 1314 reads Life Tap's): Bane of Agony (980), Curse of the
         * Elements (1490) and Corruption (172, the control: not a Bane, not a Curse), first with no talent and then with it. His
         * mana is set to its maximum before each cast. Steps of 2 s each, so that the global cooldown of one has run out
         * (`SpellCooldown.cpp:99`, the global cooldown is the spell's 1,500 ms less the modifier of its class mask):
         *  1. 0.3 s Agony;  2. 2.3 s Elements;  3. 4.3 s Corruption;  (plain)
         *  4. 6.3 s the talent put on him, Agony;  5. 8.3 s Elements;  6. 10.3 s Corruption;  7. 12.3 s the step marks the end.
         *
         * `pandemicgcd`: `pandemicgcd=agony=<plain>/<with>,elements=<plain>/<with>,corruption=<plain>/<with>`, milliseconds. OK at
         * `agony=1500/1000,elements=1500/1000,corruption=1500/1500`: the modifier takes 500 ms off the Banes' and the Curses'
         * global cooldown and none off Corruption's. Units: milliseconds. A cast the handler refused is a BUG (it holds no read).
         * The master reads the same modifier: the line is the same on both trees.
         */
        class WarlockPandemicGcd : public WarlockSpecProofScenario
        {
        public:
            WarlockPandemicGcd() : WarlockSpecProofScenario("warlock-pandemic-gcd", 1494, "pandemicgcd") {}

        protected:
            std::vector<uint32> Spells() const override { return { kAgony, kElements, kCorruption }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 980: 49 fields, fnv 1bdfccfd
{ 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1490: 72 fields, fnv 4bc3085d
{ 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85100: 49 fields, fnv 3d781a84
{ 85100, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719477762 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 2207618466816 }, { "eff1.EffectSpellClassMask.Flags2", 2560 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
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
                if (k == kEnd)
                {
                    return;
                }
                if (k == 3)
                {
                    PutAura(p, kPandemic, p);
                    m_rec.Note("Pandemic (" + U(kPandemic) + ") put on him by call: " + HolderOf(p, kPandemic));
                }
                uint32 const spell = kSpells[k % 3];
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, spell, camel, k);
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                reads["gcd"] = info ? int64(p->GetGlobalCooldownMgr().GetGlobalCooldown(info)) : -1;
                m_rec.Note("he casts " + U(spell) + ": cast " + U(uint32(reads["cast"])) + ", his global cooldown of it " + std::to_string(reads["gcd"]) + " ms");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool cast = true;
                for (uint32 k = 0; k < 6; ++k)
                {
                    cast = cast && Kept(st, k, "cast") == int64(kSpells[k % 3]);
                }
                bool const ok = cast && Kept(st, 0, "gcd") == 1500 && Kept(st, 1, "gcd") == 1500 && Kept(st, 2, "gcd") == 1500 && Kept(st, 3, "gcd") == 1000 &&
                                Kept(st, 4, "gcd") == 1000 && Kept(st, 5, "gcd") == 1500;
                std::string const value = "pandemicgcd=agony=" + std::to_string(Kept(st, 0, "gcd")) + "/" + std::to_string(Kept(st, 3, "gcd")) +
                                          ",elements=" + std::to_string(Kept(st, 1, "gcd")) + "/" + std::to_string(Kept(st, 4, "gcd")) +
                                          ",corruption=" + std::to_string(Kept(st, 2, "gcd")) + "/" + std::to_string(Kept(st, 5, "gcd"));
                std::string const detail =
                    "Pandemic (" + U(kPandemic) + ") takes 500 ms off the global cooldown of Bane of Agony and Curse of the Elements and none off Corruption's";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kAgony = 980;
            static constexpr uint32 kElements = 1490;
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kPandemic = 85100;          ///< rank 2: -500 ms on the global cooldown of the Banes and the Curses
            static constexpr uint32 kSpells[3] = { kAgony, kElements, kCorruption };
            static constexpr uint32 kRunMs = 2000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 6;
            static constexpr size_t kSteps = 7;
        };
    }

    void RegisterWarlockPandemicScenarios(Runner& r)
    {
        r.Register(new WarlockPandemicRefresh());
        r.Register(new WarlockPandemicGcd());
    }
}
