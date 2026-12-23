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
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockCorruption.cpp
 * @brief Corruption's proof scenarios, orders 1420 to 1423: its ticks under haste, Improved Corruption's third rank,
 * the proc rows of Glyph of Corruption and Siphon Life read from the world, and Siphon Life's heals over 36 ticks.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1420 `warlock-corruption-haste`: Corruption (172: 18,000 ms, a tick every 3,000 ms, Attr5 0x2000 "haste affects
         * periodic", no Attr8 0x20000) at the Camel six yards ahead, by a level 85 human warlock with no talents, once with
         * no haste and once with 2561 haste rating put on him by call as an item's is (2561 / 128.05716 rating a percent at
         * level 85, gtCombatRatings, is 20.0 percent). His mana is set to its maximum and the Camel's health to its maximum
         * before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Corruption with no haste; the step lasts 19 s, past its last tick;
         *  2. at 19.3 s: the haste put on him, then Corruption again; 19 s;
         *  3. at 38.3 s: the step marks the end.
         * The ticks are the periodic logs of 172 in the step's windows; the period is the aura's own at the step's read.
         *
         * `corruptionhaste`: `corruptionhaste=haste=<his haste in hundredths of a percent>,period=<ms at no haste>/<ms
         * hasted>,ticks=<ticks at no haste>/<ticks hasted>`. OK at `period=3000/2500,ticks=6/7` with the haste between 1990
         * and 2010 hundredths: the hasted period 3000 x (1 / 1.2) is 2500 ms and the duration is not shortened (no Attr8
         * 0x20000), so 18,000 / 2,500 is seven ticks (issue #913's claim: "7 ticks of 2,500 ms at 114270", the capture),
         * where the plain spell makes 18,000 / 3,000 = six. Units: the period in milliseconds, the haste in hundredths of a
         * percent. The master reads the same pipeline (`Aura` constructor, `PeriodicTiming.cpp` HastedPeriod): the line is
         * the same on both trees.
         */
        class WarlockCorruptionHaste : public WarlockSpecProofScenario
        {
        public:
            WarlockCorruptionHaste() : WarlockSpecProofScenario("warlock-corruption-haste", 1420, "corruptionhaste") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                    if (k != kEnd)
                    {
                        SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kCorruption, p->GetObjectGuid());
                        Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                        reads["period"] = aura ? int64(aura->GetModifier()->periodictime) : -1;
                        m_rec.Note("Corruption's period on the Camel: " + std::to_string(reads["period"]) + " ms (-1 for no holder)");
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kEnd)
                {
                    return;
                }
                if (k == kHasted)
                {
                    reads["haste"] = ApplyHasteRating(p, kHasteRating);
                    m_rec.Note("his haste rating " + U(uint32(kHasteRating)) + " put on him by call: " + std::to_string(reads["haste"]) + " hundredths of a percent");
                }
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kCorruption, camel, k);
                m_rec.Note("the Camel's health set to its maximum by call; he casts Corruption: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const cast = Kept(st, kPlain, "cast") == int64(kCorruption) && Kept(st, kHasted, "cast") == int64(kCorruption);
                uint32 const plain = uint32(TickAmounts(kPlain, kCorruption).size());
                uint32 const hasted = uint32(TickAmounts(kHasted, kCorruption).size());
                int64 const haste = Kept(st, kHasted, "haste");
                int64 const periodPlain = Kept(st, kPlain, "period"), periodHasted = Kept(st, kHasted, "period");
                bool const ok = cast && haste >= 1990 && haste <= 2010 && periodPlain == 3000 && periodHasted == 2500 && plain == 6 && hasted == 7;
                std::string const value = "corruptionhaste=haste=" + std::to_string(haste) + ",period=" + std::to_string(periodPlain) + "/" +
                                          std::to_string(periodHasted) + ",ticks=" + U(plain) + "/" + U(hasted);
                std::string const detail =
                    "Corruption (" + U(kCorruption) + ") ticks every 3000 ms six times in its 18 s, and at 20 percent haste every 2500 ms, seven times (its duration "
                    "is not shortened)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr int32 kHasteRating = 2561;         ///< 2561 / 128.05716 = 20.0 percent at level 85
            static constexpr uint32 kRunMs = 19000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kPlain = 0;
            static constexpr uint32 kHasted = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };

        /**
         * S1421 `warlock-improved-corruption`: Improved Corruption's third rank (17812: ADD_PCT_MODIFIER of 12 on the damage over
         * time, misc 22, class mask [2, 0, 0], which names Corruption; `spell_info.py 17812`), put on a level 85 human warlock
         * by call with him as its caster (lesson 22; not taught) who casts Corruption (172) at the Camel six yards ahead,
         * first with no talent and then with it, 3000 spell power, no crit. His mana is set to its maximum and the Camel's
         * health to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Corruption; the step lasts 4 s, which holds its first tick (3 s);
         *  2. at 4.3 s: the Corruption taken off the Camel, the talent put on him, then Corruption again; 4 s;
         *  3. at 8.3 s: the step marks the end.
         *
         * `impcorruption`: `impcorruption=tick=<the first tick with no talent>/<with it>,ratio=<the second over the first, in
         * thousandths>`. OK when each step holds one tick and the ratio lies between 1115 and 1125 thousandths: the talent
         * multiplies the damage over time by 1.12 (the client's data; the issue's claim "Improved Corruption" has no number
         * of its own), within the rounding of the two whole amounts. Units: the tick in points of damage, the ratio in
         * thousandths. The master reads the same modifier: the line is the same on both trees.
         */
        class WarlockImprovedCorruption : public WarlockSpecProofScenario
        {
        public:
            WarlockImprovedCorruption() : WarlockSpecProofScenario("warlock-improved-corruption", 1421, "impcorruption") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 17812: 26 fields, fnv aaf6727f
                    { 17812, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                if (k == kWith)
                {
                    camel->Auras().RemoveAurasDueToSpell(kCorruption);
                    PutAura(p, kTalent, p);
                    reads["talent"] = Holds(p, kTalent);
                    m_rec.Note("Corruption taken off the Camel; Improved Corruption rank 3 (" + U(kTalent) + ") put on him by call: " + HolderOf(p, kTalent));
                }
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kCorruption, camel, k);
                m_rec.Note("he casts Corruption: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<uint32> const plain = TickAmounts(kPlain, kCorruption);
                std::vector<uint32> const with = TickAmounts(kWith, kCorruption);
                int64 const first = plain.empty() ? 0 : int64(plain[0]);
                int64 const second = with.empty() ? 0 : int64(with[0]);
                int64 const ratio = Permille(second, first);
                bool const ok = Kept(st, kPlain, "cast") == int64(kCorruption) && Kept(st, kWith, "cast") == int64(kCorruption) && Kept(st, kWith, "talent") == 1 &&
                                plain.size() == 1 && with.size() == 1 && first > 0 && ratio >= 1115 && ratio <= 1125;
                std::string const value = "impcorruption=tick=" + std::to_string(first) + "/" + std::to_string(second) + ",ratio=" + std::to_string(ratio);
                std::string const detail =
                    "Improved Corruption's third rank (" + U(kTalent) + ") makes Corruption's tick 1.12 times as large (1115 to 1125 thousandths for the rounding)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kTalent = 17812;            ///< rank 3: +12 percent damage over time on Corruption
            static constexpr uint32 kRunMs = 4000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kPlain = 0;
            static constexpr uint32 kWith = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };

        /**
         * S1422 `warlock-corruption-proc-rows`: the proc chances of what Corruption's ticks can roll, read from the world as
         * the engine rolls them (the proc row's own chance, else the spell's): Glyph of Corruption (56218: 4, `spell_info.py
         * 56218`, a Shadow Trance on a Corruption tick, the same handler as Nightfall's second rank 18095), Siphon Life's two
         * ranks (63108: 25, 86667: 50). A level 85 human warlock with Glyph of Corruption staged (the glyph properties 274,
         * its aura 56218 then on him) and no talent; the steps are two waits (no cast). 1423 counts Siphon Life's heals.
         *
         * `corruptionprocs`: `corruptionprocs=glyph=<chance>/<held>,siphon=<rank 1>/<rank 2>,nightfall2=<18095's chance>`. OK
         * at `glyph=4/1,siphon=25/50,nightfall2=4`: the numbers of the client's aura options (issue #925 holds the sniffed
         * rates, "3 procs in 100 ticks" for the glyph and 17 heals of 2 percent in 74 ticks for Siphon Life rank 1, which fit 4
         * and 25). The roll itself is not judged here: a rate beside a chance needs hundreds of ticks (1423 counts the heals
         * of 36). The master reads the same world rows: the line is the same on both trees.
         */
        class WarlockCorruptionProcRows : public WarlockSpecProofScenario
        {
        public:
            WarlockCorruptionProcRows() : WarlockSpecProofScenario("warlock-corruption-proc-rows", 1422, "corruptionprocs") {}

        protected:
            std::vector<uint32> Glyphs() const override { return { kGlyphProperties }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kWaitMs), Wait(kWaitMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 56218: 26 fields, fnv 9febfe88
                    { 56218, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                if (k == 0)
                {
                    reads["glyph"] = ProcChanceOf(kGlyph);
                    reads["held"] = Holds(p, kGlyph);
                    reads["siphon1"] = ProcChanceOf(kSiphon1);
                    reads["siphon2"] = ProcChanceOf(kSiphon2);
                    reads["nightfall"] = ProcChanceOf(kNightfall2);
                    m_rec.Note("the effective proc chances: Glyph of Corruption " + std::to_string(reads["glyph"]) + " (held " + std::to_string(reads["held"]) +
                               "), Siphon Life " + std::to_string(reads["siphon1"]) + " and " + std::to_string(reads["siphon2"]) + ", Nightfall rank 2 " +
                               std::to_string(reads["nightfall"]));
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const ok = Kept(st, 0, "glyph") == 4 && Kept(st, 0, "held") == 1 && Kept(st, 0, "siphon1") == 25 && Kept(st, 0, "siphon2") == 50 &&
                                Kept(st, 0, "nightfall") == 4;
                std::string const value = "corruptionprocs=glyph=" + std::to_string(Kept(st, 0, "glyph")) + "/" + std::to_string(Kept(st, 0, "held")) +
                                          ",siphon=" + std::to_string(Kept(st, 0, "siphon1")) + "/" + std::to_string(Kept(st, 0, "siphon2")) +
                                          ",nightfall2=" + std::to_string(Kept(st, 0, "nightfall"));
                std::string const detail =
                    "Glyph of Corruption (" + U(kGlyph) + ") rolls 4 percent, Siphon Life (" + U(kSiphon1) + ", " + U(kSiphon2) + ") 25 and 50 percent, and Nightfall's second rank (" +
                    U(kNightfall2) + ") 4 percent, as the client's data holds them";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kGlyphProperties = 274;     ///< GlyphProperties.dbc id of Glyph of Corruption
            static constexpr uint32 kGlyph = 56218;
            static constexpr uint32 kSiphon1 = 63108;
            static constexpr uint32 kSiphon2 = 86667;
            static constexpr uint32 kNightfall2 = 18095;
            static constexpr uint32 kWaitMs = 500;
            static constexpr size_t kSteps = 2;
        };

        /**
         * S1423 `warlock-siphon-life`: Siphon Life's first rank (63108: a proc of 25 percent on the damage a Corruption tick
         * deals, which triggers 63106, a heal of 2 percent of his maximum health; `spell_info.py 63108 63106`), put on a level 85
         * human warlock by call with him as its caster, who casts Corruption (172) at each of six Camels in a line six yards
         * ahead, 2 s apart, his health set to half before each cast; 36 ticks in all. His mana is set to its maximum and the
         * Camel's health to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. to 6. at 0.3 s and every 2 s: Corruption at Camel 1 to 6 (the first step also puts the talent on him);
         *  7. at 12.3 s: nothing done; the step lasts 19 s, past the last tick (the sixth Corruption ends at 28.3 s);
         *  8. at 31.3 s: the step marks the end.
         * The heals are the SMSG_SPELLHEALLOG of 63106 about him in the windows of steps 1 to 7. His own heals are declared (`Heals()`): the proc casts 63106 at him.
         *
         * `siphonlife`: `siphonlife=chance=<the effective chance>,heals=<count>/36 ticks,each=<the amounts joined by +>/<2
         * percent of his maximum health>`. OK when the chance is 25, at least one heal and at most 20 came (the expected 9 of
         * 36, a standard deviation of 2.6: none has a chance of 3 in 100,000 and above 20 is beyond 4 standard deviations) and
         * every heal is 2 percent of his maximum health within a point. Unit: points of health. The master reads the same
         * rows; if no handler drives 63108's trigger the count is 0: BUG. The world row of 63108 (spell_proc_event.sql:498)
         * replaces the client's mask, and the generic proc handler casts 63106 at him.
         */
        class WarlockSiphonLife : public WarlockSpecProofScenario
        {
        public:
            WarlockSiphonLife() : WarlockSpecProofScenario("warlock-siphon-life", 1423, "siphonlife") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption }; }
            uint32 TargetCount() const override { return kCamels; }
            bool Heals() const override { return true; }    ///< every Siphon Life proc casts 63106 at him

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kCamels; ++k)
                {
                    steps.push_back(WaitAt(kGapMs, k));
                }
                steps.push_back(WaitAt(kRunMs, 0));
                steps.push_back(WaitAt(kEndMs, 0));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 63108: 26 fields, fnv 38e89c1a
                    { 63108, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.EffectTriggerSpell", 63106 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63106: 26 fields, fnv c10f662b
                    { 63106, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                if (k >= kCamels)
                {
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kSiphon, p);
                    reads["chance"] = ProcChanceOf(kSiphon);
                    reads["maxhealth"] = int64(p->GetMaxHealth());
                    m_rec.Note("Siphon Life (" + U(kSiphon) + ") put on him by call: " + HolderOf(p, kSiphon) + "; its effective chance " + std::to_string(reads["chance"]) +
                               ", his maximum health " + std::to_string(reads["maxhealth"]));
                }
                p->SetHealth(p->GetMaxHealth() / 2);
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kCorruption, camel, k);
                m_rec.Note("his health set to half by call; he casts Corruption at Camel " + U(k + 1) + ": cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool ran = true;
                for (uint32 k = 0; k < kCamels; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kCorruption);
                }
                std::vector<uint32> heals;
                for (uint32 k = 0; k <= kCamels; ++k)
                {
                    std::vector<uint32> const part = HealsOnHim(k, kHeal);
                    heals.insert(heals.end(), part.begin(), part.end());
                }
                int64 const want = Kept(st, 0, "maxhealth") * 2 / 100;
                bool each = true;
                std::vector<int64> shown;
                for (uint32 amount : heals)
                {
                    shown.push_back(int64(amount));
                    each = each && int64(amount) + 1 >= want && int64(amount) <= want + 1;
                }
                bool const ok = ran && Kept(st, 0, "chance") == 25 && !heals.empty() && heals.size() <= 20 && each;
                std::string const value = "siphonlife=chance=" + std::to_string(Kept(st, 0, "chance")) + ",heals=" + U(uint32(heals.size())) +
                                          "/36 ticks,each=" + JoinedWith(shown) + "/" + std::to_string(want);
                std::string const detail =
                    "Siphon Life's first rank (" + U(kSiphon) + ", 25 percent) heals him (" + U(kHeal) + ") for 2 percent of his maximum health on some of 36 Corruption ticks, at least one and at most 20";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kSiphon = 63108;            ///< rank 1: 25 percent a Corruption tick
            static constexpr uint32 kHeal = 63106;              ///< the heal: 2 percent of his maximum health
            static constexpr uint32 kCamels = 6;
            static constexpr uint32 kGapMs = 2000;
            static constexpr uint32 kRunMs = 19000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = kCamels + 2;
        };
    }

    void RegisterWarlockCorruptionScenarios(Runner& r)
    {
        r.Register(new WarlockCorruptionHaste());
        r.Register(new WarlockImprovedCorruption());
        r.Register(new WarlockCorruptionProcRows());
        r.Register(new WarlockSiphonLife());
    }
}
