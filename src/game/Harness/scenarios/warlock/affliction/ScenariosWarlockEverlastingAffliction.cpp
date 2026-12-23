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
#include "spells/data/SpellMgr.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockEverlastingAffliction.cpp
 * @brief Everlasting Affliction's scenario: its third rank (47203) refreshing a Corruption at the Camel. Orders 1328, 1458 (the refresh's timeline), 1495 (its crit chance) and 1496 (Haunt as a refresh source).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1328 `warlock-everlasting-refresh`: Everlasting Affliction rank 3 (47203, a chance of 100 and a proc at the
         * cast's hit of Drain Life, Drain Soul's out of the world's row since 22.16.026), Corruption (172) at the Camel
         * ten yards ahead by a level 85 human warlock with no haste (18 s whole, a tick every 3 s) and no spell power;
         * his mana is set to its maximum before each cast and his health to half before Drain Life (so that no heal is
         * cut by his full health), which makes it a scenario that heals. A channel is cast at the next update, so each
         * step is long enough for its ticks. Steps, each a wait whose act is named; Corruption ticks at about 3.3 s and
         * every 3 s after it:
         *  1. at 0.3 s: Corruption at the Camel;                                       the step lasts 4 s;
         *  2. at 4.3 s: Corruption read (about 2 s to its next tick), his health to half, then Drain Life at the Camel,
         *     a channel of 3 s with a tick every second whose hit procs Everlasting Affliction; read 0.3 s after;
         *                                                                              the step lasts 4 s;
         *  3. at 8.3 s: Corruption read (4 s old), then Shadow Bolt at the Camel (1.7 s and its flight);
         *                                                                              the step lasts 4.4 s;
         *  4. at 12.7 s: Corruption read, then Drain Soul at the Camel, a channel of 15 s with a tick every 3 s; read 0.3
         *     s after, at its hit;                                                    the step lasts 3.6 s;
         *  5. at 16.3 s: Corruption read, after the first tick of Drain Soul;         the step lasts 3 s;
         *  6. at 19.3 s: Corruption read, after its second tick;                      the step lasts 1 s;
         *  7. at 20.3 s: the channel ended by call.
         *
         * `everlasting`: `everlasting=life=<whole>/<carry>/<due>/<left of it>,shadowbolt=<what its age gained>,
         * soul=<what the age gained at the hit>/<age after the first tick>:<carry>/<age after the second tick>:<carry>`,
         * the times to the nearest 100 ms. OK when a Drain Life cast at a Corruption 2 s from its next tick makes the
         * Corruption last its 18 s again after that tick (the whole duration 18 s plus the time to the tick, which the
         * read before the cast names: within 300 ms, the cast and its hit being within 300 ms of each other), with a
         * time left within 300 ms of it, and no second refresh at its ticks; a Shadow Bolt at the Corruption 4 s after
         * that refresh leaves its age growing by the 4.4 s that passed (nothing refreshed it); a Drain Soul does not
         * refresh it at its hit (the age grows by the 0.3 s) and refreshes it after each of its first two ticks (the age
         * under a second, the whole duration 18 s plus the time to the next tick the refresh found, which the time to that
         * tick at the read names within 900 ms). The master's script refreshed by the holder's maximum and carried no
         * tick (the whole duration stays 18 s: BUG), and at world 22.16.026 neither Shadow Bolt nor Drain Soul's hit
         * procs the talent, and nothing refreshes at Drain Soul's ticks (BUG): the Shadow Bolt line is unchanged.
         */
        class WarlockEverlastingRefresh : public WarlockRefreshScenario
        {
        public:
            WarlockEverlastingRefresh() : WarlockRefreshScenario("warlock-everlasting-refresh", 1328, "everlasting") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption, kDrainLife, kDrainSoul, kShadowBolt, kEverlasting }; }
            uint32 PassiveTalent() const override { return kEverlasting; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCorruptionMs), Wait(kLifeMs), Wait(kBoltMs), Wait(kSoulMs), Wait(kFirstTickMs), Wait(kSecondTickMs), Wait(kEndMs) };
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
                    if (k == kCorruption0 || k == kLife || k == kSoul)
                    {
                        KeepDot(st, k, "post", camel, kCorruption);
                    }
                    return;
                }
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kCorruption0)
                {
                    reads["passive"] = p->Auras().HasAura(kEverlasting) ? 1 : 0;
                    reads["cast"] = int64(CastAsHandler(p, kCorruption, camel, uint8(k + 1)));
                    m_rec.Note("he casts Corruption: cast " + U(uint32(reads["cast"])) + "; his " + U(kEverlasting) + " " + HolderOf(p, kEverlasting));
                }
                else if (k == kLife)
                {
                    KeepDot(st, k, "pre", camel, kCorruption);
                    p->SetHealth(p->GetMaxHealth() / 2);
                    reads["cast"] = int64(CastAsHandler(p, kDrainLife, camel, uint8(k + 1)));
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call; he casts Drain Life: cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kBolt)
                {
                    KeepDot(st, k, "pre", camel, kCorruption);
                    reads["cast"] = int64(CastAsHandler(p, kShadowBolt, camel, uint8(k + 1)));
                    m_rec.Note("he casts Shadow Bolt: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSoul)
                {
                    KeepDot(st, k, "pre", camel, kCorruption);
                    reads["cast"] = int64(CastAsHandler(p, kDrainSoul, camel, uint8(k + 1)));
                    m_rec.Note("he casts Drain Soul: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kFirstTick || k == kSecondTick)
                {
                    KeepDot(st, k, "tick", camel, kCorruption);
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
                Dot const first = KeptDot(st, kCorruption0, "post");
                ran = ran && Kept(st, kCorruption0, "cast") == int64(kCorruption) && Kept(st, kCorruption0, "passive") == 1 &&
                      Kept(st, kLife, "cast") == int64(kDrainLife) && Kept(st, kBolt, "cast") == int64(kShadowBolt) &&
                      Kept(st, kSoul, "cast") == int64(kDrainSoul) && first.held && first.whole == 6 * kCorruptionPeriod &&
                      first.period == kCorruptionPeriod;

                // Drain Life at a Corruption about 2 s from its next tick: the whole duration again after that tick.
                Dot const before = KeptDot(st, kLife, "pre");
                Dot const after = KeptDot(st, kLife, "post");
                Dot const later = KeptDot(st, kBolt, "pre");
                int64 const lifeCarry = later.whole - first.whole;
                bool const life = before.held && after.held && later.held && before.whole == first.whole && lifeCarry >= before.timer - 600 &&
                                  lifeCarry <= before.timer && later.Age() > after.Age();

                // Shadow Bolt 4 s on: nothing refreshes the Corruption, whose age grows by what passed.
                Dot const boltBefore = KeptDot(st, kBolt, "pre");
                Dot const boltAfter = KeptDot(st, kSoul, "pre");
                int64 const boltGain = boltAfter.Age() - boltBefore.Age();
                bool const bolt = boltBefore.held && boltAfter.held && boltGain >= int64(kBoltMs) - 400;

                // Drain Soul: none at its hit, one after each of its first two ticks.
                Dot const hitBefore = KeptDot(st, kSoul, "pre");
                Dot const hitAfter = KeptDot(st, kSoul, "post");
                Dot const tick1 = KeptDot(st, kFirstTick, "tick");
                Dot const tick2 = KeptDot(st, kSecondTick, "tick");
                int64 const hitGain = hitAfter.Age() - hitBefore.Age();
                bool const atHit = hitBefore.held && hitAfter.held && hitGain >= 200;
                bool const soul = atHit && Refreshed(tick1, first.whole) && Refreshed(tick2, first.whole);

                bool const ok = ran && life && bolt && soul;
                std::string const value = "everlasting=life=" + std::to_string(Round(after.whole)) + "/" + std::to_string(Round(lifeCarry)) + "/" +
                                          std::to_string(Round(before.timer)) + "/" + std::to_string(Round(after.left)) + ",shadowbolt=" +
                                          std::to_string(Round(boltGain)) + ",soul=" + std::to_string(Round(hitGain)) + "/" +
                                          std::to_string(Round(tick1.Age())) + ":" + std::to_string(Round(tick1.whole - first.whole)) + "/" +
                                          std::to_string(Round(tick2.Age())) + ":" + std::to_string(Round(tick2.whole - first.whole));
                std::string const detail =
                    "a Drain Life (" + U(kDrainLife) + ") at the Camel's Corruption (" + U(kCorruption) + ") two seconds from its next tick makes it last its " +
                    "18 s again after that tick (the whole duration 18 s plus the time to the tick, within 600 ms of the read before the cast), with no "
                    "second refresh at the channel's ticks; a Shadow Bolt (" + U(kShadowBolt) + ") four seconds on refreshes nothing; a Drain Soul (" + U(kDrainSoul) +
                    ") refreshes it after each damaging tick and not at its hit, the whole duration being 18 s plus the time to the next tick the refresh " +
                    "found; the 3.3.5 code refreshed by the holder's maximum and carried no tick, and nothing refreshes at Drain Soul's ticks";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int32 kCorruptionPeriod = 3000;    ///< Corruption's period, the client's: its 18 s are six of them
            static constexpr uint32 kCorruptionMs = 4000;       ///< the first step: Corruption cast, its tick at about 3.3 s passed by the next step's act
            static constexpr uint32 kLifeMs = 4000;             ///< Drain Life's channel of 3 s and the Corruption's tick at about 6.3 s
            static constexpr uint32 kBoltMs = 4400;             ///< Shadow Bolt's 1.7 s and flight, and the ticks at about 9.3 s and 12.3 s
            static constexpr uint32 kSoulMs = 3600;             ///< to 16.3 s, 0.5 s after the first tick of Drain Soul
            static constexpr uint32 kFirstTickMs = 3000;        ///< to 19.3 s, 0.5 s after its second tick
            static constexpr uint32 kSecondTickMs = 1000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kCorruption0 = 0;
            static constexpr uint32 kLife = 1;
            static constexpr uint32 kBolt = 2;
            static constexpr uint32 kSoul = 3;
            static constexpr uint32 kFirstTick = 4;
            static constexpr uint32 kSecondTick = 5;
            static constexpr uint32 kEnd = 6;
        };

        /**
         * S1458 `warlock-everlasting-timeline`: the timeline of Everlasting Affliction's refresh (issue #925, Left: "refresh
         * timing vs damage lines, read on the box"; the claim of its [x] line: "keeps the Corruption tick that was due and then
         * runs the whole duration again"), by a level 85 human warlock (3000 spell power, no haste, Precision, no crit) with
         * Everlasting Affliction rank 3 (47203, put on him by call with him as its caster, lesson 22) who casts Corruption
         * (172) at the Camel six yards ahead, 18 s whole, a tick every 3 s. The refresh itself is cast by call, as Drain Soul
         * casts it at each damaging tick: the script spell 47422 at the Camel, triggered (a deterministic stage; no proc is
         * rolled). Remember lesson 3: a same-caster refresh carries the old holder's time to its next tick
         * (CarryPeriodicTimers), so the refreshed holder lasts longer than the spell's 18 s. Steps, each a wait whose act is
         * named; the Camel's health is set to its maximum before the cast:
         *  1. at 0.3 s: Corruption, whose first tick is due 3 s after (at 3.3 s);                   the step lasts 1.5 s;
         *  2. at 1.8 s: the holder's time left read, the refresh 47422 cast at the Camel, the time left read again; the step
         *     lasts 2.4 s and holds the tick due at 3.3 s;
         *  3. at 4.2 s: the time left read; the step lasts 3 s and holds the tick at 6.3 s;
         *  4. at 7.2 s: the time left read; the step marks the end.
         *
         * `everlastingtimeline`: `everlastingtimeline=ticks=<damage ticks of Corruption in steps 1, 2, 3>,left=<ms left before
         * the refresh>/<right after it>/<at 4.2 s>/<at 7.2 s>` (times to the nearest 100). OK at `ticks=0/1/1` and a time left
         * after the refresh between 17,700 and 21,000 (the whole 18,000 less a map update, up to a period more by the carry),
         * at least 1,000 more than before it, the later reads each a drop of 3,000 within 700 from the one before (the holder
         * runs on, it is not made whole again): the tick due at 3.3 s lands in the step that holds it (a refresh that drops it
         * would put the next tick at 4.8 s, so `ticks=0/0/1`) and then one tick every 3 s. Units: ticks as counts, time in
         * milliseconds. The master holds the row of 47422 (EverlastingAffliction.cpp:33,41) and the same engine: the line is
         * the same on both trees.
         */
        class WarlockEverlastingTimeline : public WarlockSpecProofScenario
        {
        public:
            WarlockEverlastingTimeline() : WarlockSpecProofScenario("warlock-everlasting-timeline", 1458, "everlastingtimeline") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBeforeMs), Wait(kTickMs), Wait(kLaterMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47203: 49 fields, fnv d133a6ed
{ 47203, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 47422 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 141905719459842 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47422: 26 fields, fnv c8898861
{ 47422, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                if (k == 0)
                {
                    PutAura(p, kTalent, p);
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["cast"] = Cast(p, kCorruption, camel, k);
                    m_rec.Note("Everlasting Affliction rank 3 (" + U(kTalent) + ") put on him by call: " + HolderOf(p, kTalent) + "; he casts Corruption: cast " + U(uint32(reads["cast"])));
                    return;
                }
                reads["left"] = LeftOf(camel, kCorruption);
                m_rec.Note("his Corruption on the Camel: " + HolderOf(camel, kCorruption) + ", left " + std::to_string(reads["left"]) + " ms");
                if (k == 1)
                {
                    camel->SetHealth(camel->GetMaxHealth());
                    p->CastSpell(camel, kRefresh, true);
                    reads["after"] = LeftOf(camel, kCorruption);
                    m_rec.Note("he casts the refresh " + U(kRefresh) + " at the Camel by call: left " + std::to_string(reads["after"]) + " ms");
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                size_t const t0 = TickAmounts(0, kCorruption).size(), t1 = TickAmounts(1, kCorruption).size(), t2 = TickAmounts(2, kCorruption).size();
                int64 const before = Kept(st, 1, "left"), after = Kept(st, 1, "after"), l2 = Kept(st, 2, "left"), l3 = Kept(st, 3, "left");
                bool const ticks = t0 == 0 && t1 == 1 && t2 == 1;
                bool const refreshed = before > 0 && after >= 17700 && after <= 21000 && after - before >= 1000;
                bool const runs = l2 > 0 && l3 > 0 && after - l2 >= 1700 && after - l2 <= 3100 && l2 - l3 >= 2300 && l2 - l3 <= 3700;
                bool const ok = Kept(st, 0, "cast") == int64(kCorruption) && ticks && refreshed && runs;
                std::string const value = "everlastingtimeline=ticks=" + U(uint32(t0)) + "/" + U(uint32(t1)) + "/" + U(uint32(t2)) + ",left=" + std::to_string(before) + "/" +
                                          std::to_string(after) + "/" + std::to_string(l2) + "/" + std::to_string(l3);
                std::string const detail =
                    "the refresh (" + U(kRefresh) + ") keeps the tick of Corruption (" + U(kCorruption) + ") that was due, then runs the whole 18 s again (with the carry) and ticks every 3 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kTalent = 47203;            ///< rank 3
            static constexpr uint32 kRefresh = 47422;           ///< the script spell Drain Soul casts at the target for the refresh
            static constexpr uint32 kBeforeMs = 1500;
            static constexpr uint32 kTickMs = 2400;
            static constexpr uint32 kLaterMs = 3000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S1495 `warlock-everlasting-crit`: Everlasting Affliction's crit chance (issue #925, To prove 3, "+5/10/15 percent
         * crit"). The talent's three ranks (47201, 47202, 47203; `spell_info.py 47201 47202 47203`) each hold, as their effect 1,
         * ADD_FLAT_MODIFIER of 5, 10 and 15 on the critical chance (misc 7, SPELLMOD_CRITICAL_CHANCE) of a class mask that names
         * Corruption and Unstable Affliction (effect 0 is the proc that refreshes, 1458 and 1496). A level 85 human warlock (3000
         * spell power, Precision, no crit, no talent) holds in turn, by call and with him as caster (lesson 22; not taught), none
         * and then each rank, the one before taken off it, and one step reads what his spell modifiers of the critical chance make
         * of 0 for Corruption (172), Unstable Affliction (30108) and Shadow Bolt (686, the control, not in the mask)
         * (`SpellModMgr::ApplySpellMod`, the call the engine's own steps make; the stage's own crit aura at -100 is an aura of
         * his, not a spell modifier, so it does not enter). Steps, one wait whose act is the reads:
         *  1. at 0.3 s: the three reads with no rank, with 47201, with 47202, with 47203;  2. the step marks the end.
         *
         * `everlastingcrit`: `everlastingcrit=corruption=<none>/<rank 1>/<rank 2>/<rank 3>,ua=<...>,bolt=<...>`. OK at
         * `corruption=0/5/10/15,ua=0/5/10/15,bolt=0/0/0/0`: 5, 10 and 15 percent for the two Afflictions and none for the control.
         * Units: percent of crit chance (the modifier's base 0 plus the flat amount). The master reads the same rows: the line is
         * the same on both trees.
         */
        class WarlockEverlastingCrit : public WarlockSpecProofScenario
        {
        public:
            WarlockEverlastingCrit() : WarlockSpecProofScenario("warlock-everlasting-crit", 1495, "everlastingcrit") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47201: 49 fields, fnv 755ddd5e
{ 47201, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 47422 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 141905719459842 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47202: 49 fields, fnv 5695bb98
{ 47202, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 47422 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 141905719459842 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47203: 49 fields, fnv d133a6ed
{ 47203, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 47422 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 141905719459842 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47422: 26 fields, fnv c8898861
{ 47422, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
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
                if (k == kEnd)
                {
                    return;
                }
                for (uint32 rank = 0; rank < 4; ++rank)
                {
                    if (rank > 0)
                    {
                        if (rank > 1)
                        {
                            p->Auras().RemoveAurasDueToSpell(kRanks[rank - 2]);
                        }
                        PutAura(p, kRanks[rank - 1], p);
                    }
                    std::string const tag = std::to_string(rank);
                    reads["corruption" + tag] = ModifiedBy(p, kCorruption, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                    reads["ua" + tag] = ModifiedBy(p, kUa, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                    reads["bolt" + tag] = ModifiedBy(p, kShadowBolt, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                    m_rec.Note(std::string("rank ") + (rank ? U(kRanks[rank - 1]) : std::string("none")) + " held: " + (rank ? HolderOf(p, kRanks[rank - 1]) : std::string("-")) +
                               "; the modifier of the crit chance for Corruption " + std::to_string(reads["corruption" + tag]) + ", Unstable Affliction " +
                               std::to_string(reads["ua" + tag]) + ", Shadow Bolt " + std::to_string(reads["bolt" + tag]));
                }
                p->Auras().RemoveAurasDueToSpell(kRanks[2]);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string corruption, ua, bolt;
                bool ok = true;
                int64 const want[4] = { 0, 5, 10, 15 };
                for (uint32 rank = 0; rank < 4; ++rank)
                {
                    std::string const tag = std::to_string(rank);
                    int64 const c = Kept(st, 0, ("corruption" + tag).c_str()), a = Kept(st, 0, ("ua" + tag).c_str()), b = Kept(st, 0, ("bolt" + tag).c_str());
                    corruption += (rank ? "/" : "") + std::to_string(c);
                    ua += (rank ? "/" : "") + std::to_string(a);
                    bolt += (rank ? "/" : "") + std::to_string(b);
                    ok = ok && c == want[rank] && a == want[rank] && b == 0;
                }
                std::string const value = "everlastingcrit=corruption=" + corruption + ",ua=" + ua + ",bolt=" + bolt;
                std::string const detail =
                    "Everlasting Affliction's ranks (" + U(kRanks[0]) + ", " + U(kRanks[1]) + ", " + U(kRanks[2]) + ") add 5, 10 and 15 percent crit chance to Corruption and Unstable "
                    "Affliction and nothing to Shadow Bolt";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kUa = 30108;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kRanks[3] = { 47201, 47202, 47203 };
            static constexpr uint32 kRunMs = 500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 1;
            static constexpr size_t kSteps = 2;
        };

        /**
         * S1496 `warlock-everlasting-haunt`: Haunt as a source of Everlasting Affliction's refresh (issue #925, To prove 3,
         * "Haunt as a refresh source"). Everlasting Affliction's third rank (47203: effect 0 PROC_TRIGGER_SPELL of 47422 at 100
         * percent, a proc row of the world database names the spells that roll it, `spell_info.py 47203`) is put on a level 85
         * human warlock by call with him as its caster (lesson 22; not taught), who casts Corruption (172) at the Camel six
         * yards ahead (Hit Me, 100446, held from its spawn so that Haunt lands), then Haunt (48181), whose hit rolls the
         * proc and so refreshes the Corruption (a same-caster refresh runs the whole 18 s again with the due tick's carry, as
         * 1458 reads it). His mana is set to its maximum and the Camel's health to its maximum before each cast. Taking Haunt
         * off the Camel would heal him, so his healing is declared (`Heals()`). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Corruption; 4 s, which holds its first tick (3 s);
         *  2. at 4.3 s: the Corruption's time left read, then Haunt (lands about 2.2 s after); 3 s;
         *  3. at 7.3 s: the Corruption's time left and maximum duration read, the world row read; the step marks the end.
         *
         * `everlastinghaunt`: `everlastinghaunt=left=<ms left before Haunt>/<ms left after its landing>,whole=<the holder's maximum
         * duration, ms>,row=<1 when the proc row's first family mask fits Haunt's family flags>`, the times to the nearest 100.
         * OK when the time left rose by at least 1,000 and the whole lies between 17,700 and 21,000 (the 18,000 of the spell and
         * the due tick's carry, up to a period more, 1458's band): Haunt's hit refreshed it. `row` is a print of the world row
         * (`sSpellMgr.GetSpellProcEvent(47203)->spellFamilyMask[0]` against Haunt's class mask word 1, 0x40000): the server
         * repository holds no world rows, so a `row=0` is the world data's lack (DB-W3), reported as a BUG. Units: milliseconds.
         * The master holds the same engine and the same world row: the line is the same on both trees.
         */
        class WarlockEverlastingHaunt : public WarlockSpecProofScenario
        {
        public:
            WarlockEverlastingHaunt() : WarlockSpecProofScenario("warlock-everlasting-haunt", 1496, "everlastinghaunt") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption, kHaunt }; }
            uint32 TargetAura() const override { return kHitMe; }
            bool Heals() const override { return true; }    ///< Haunt's end casts the soul's heal 48210 at him

            std::vector<Step> Steps() const override
            {
                return { Wait(kTickMs), Wait(kHauntMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 48181: 72 fields, fnv 4258b409
{ 48181, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1181116023818 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 48210: 26 fields, fnv 8eea3265
{ 48210, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47203: 49 fields, fnv d133a6ed
{ 47203, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 47422 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 141905719459842 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47422: 26 fields, fnv c8898861
{ 47422, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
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
                    reads["left"] = LeftOf(camel, kCorruption);
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kCorruption, p->GetObjectGuid());
                    reads["whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    SpellProcEventEntry const* event = sSpellMgr.GetSpellProcEvent(kTalent);
                    SpellEntry const* haunt = sSpellStore.LookupEntry(kHaunt);
                    reads["row"] = event && haunt && haunt->IsFitToFamilyMask(event->spellFamilyMask[0]) ? 1 : 0;
                    m_rec.Note("his Corruption on the Camel: " + HolderOf(camel, kCorruption) + ", left " + std::to_string(reads["left"]) + " ms, maximum " +
                               std::to_string(reads["whole"]) + " ms; the proc row of " + U(kTalent) + (event ? " held" : " missing") + ", its first family mask " +
                               (event ? std::to_string(event->spellFamilyMask[0].Flags) : std::string("-")) + ", fits Haunt: " + std::to_string(reads["row"]));
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kTalent, p);
                    m_rec.Note("Everlasting Affliction rank 3 (" + U(kTalent) + ") put on him by call: " + HolderOf(p, kTalent));
                }
                else
                {
                    reads["left"] = LeftOf(camel, kCorruption);
                    m_rec.Note("his Corruption on the Camel: " + HolderOf(camel, kCorruption) + ", left " + std::to_string(reads["left"]) + " ms");
                }
                camel->SetHealth(camel->GetMaxHealth());
                uint32 const spell = k == 0 ? kCorruption : kHaunt;
                reads["cast"] = Cast(p, spell, camel, k);
                m_rec.Note("he casts " + U(spell) + ": cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const before = Kept(st, 1, "left"), after = Kept(st, kEnd, "left"), whole = Kept(st, kEnd, "whole"), row = Kept(st, kEnd, "row");
                bool const ok = Kept(st, 0, "cast") == int64(kCorruption) && Kept(st, 1, "cast") == int64(kHaunt) && before > 0 && after - before >= 1000 &&
                                whole >= 17700 && whole <= 21000 && row == 1;
                std::string const value = "everlastinghaunt=left=" + std::to_string(before) + "/" + std::to_string(after) + ",whole=" + std::to_string(whole) +
                                          ",row=" + std::to_string(row);
                std::string const detail =
                    "Haunt's (" + U(kHaunt) + ") hit rolls Everlasting Affliction (" + U(kTalent) + ") and refreshes his Corruption (" + U(kCorruption) +
                    "), which runs its whole 18 s again with the due tick's carry; the proc row names Haunt";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kHaunt = 48181;
            static constexpr uint32 kTalent = 47203;            ///< rank 3
            static constexpr uint32 kHitMe = 100446;            ///< +20 percent spell hit against its holder, which the Camel holds from its spawn
            static constexpr uint32 kTickMs = 4000;
            static constexpr uint32 kHauntMs = 3000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockEverlastingAfflictionScenarios(Runner& r)
    {
        r.Register(new WarlockEverlastingRefresh());
        r.Register(new WarlockEverlastingTimeline());
        r.Register(new WarlockEverlastingCrit());
        r.Register(new WarlockEverlastingHaunt());
    }
}
