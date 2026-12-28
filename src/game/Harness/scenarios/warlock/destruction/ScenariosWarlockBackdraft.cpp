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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockBackdraft.cpp
 * @brief Backdraft's scenarios: its buff's three charges and its cast times after a Conflagrate, and its charge against an
 * instant Shadow Bolt. Orders 1377 and 1389.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1377 `warlock-backdraft`: Backdraft's third rank (47260: a proc trigger of 54277, put on a level 85 Destruction
         * warlock by call, the warlock as its caster; not taught) on a warlock taught Immolate (348), Conflagrate (17962) and
         * Incinerate (29722). The buff (54277: ADD_PCT_MODIFIER -30 of the casting time, misc 10, on Shadow Bolt, Incinerate
         * and Chaos Bolt; 15,000 ms; 3 charges: `spell_info.py 54277`, auraOptions procCharges 3) is read after Conflagrate
         * and before each of four Incinerates at the Camel six yards ahead. His mana is set to its maximum before each cast,
         * which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Immolate at the Camel, a cast of about 1.9 s; the step lasts 4.5 s;
         *  2. at 4.8 s: Conflagrate, an instant cast whose cast end procs the buff; the step lasts 1.5 s;
         *  3. at 6.3 s: the buff's charges and time left read, then Incinerate; 3.0 s;
         *  4. at 9.3 s: the charges read, then Incinerate; 3.0 s;
         *  5. at 12.3 s: the charges read, then Incinerate; 3.0 s;
         *  6. at 15.3 s: the charges read, then Incinerate; 4.0 s;
         *  7. at 19.3 s: the step marks the end.
         *
         * `backdraft`: `backdraft=charges=<before the first>/<second>/<third>/<fourth Incinerate>,cast=<each Incinerate's cast
         * time in ms joined by />,left=<the buff's time left before the first, to the nearest 100 ms>`. OK at
         * `charges=3/2/1/0,cast=1750/1750/1750/2500` with a time left of 13500 or more: the buff stands with its 3 charges after Conflagrate,
         * one goes at the cast end of each of the three Incinerates (Backdraft's text: "the cast time of your next three Shadow
         * Bolt, Incinerate and Chaos Bolt spells is reduced by 30%"), each takes the buff's -30% of Incinerate's 2500 ms (the
         * client's base: `spell_info.py 29722`), and the fourth is cast in the full 2500 ms with the buff gone. The master reads
         * the same rows (this wave changes no engine code): the line proves the world's proc row and the engine's charge drop
         * on both trees.
         */
        class WarlockBackdraft : public WarlockProofScenario
        {
        public:
            WarlockBackdraft() : WarlockProofScenario("warlock-backdraft", 1377, "backdraft") {}

        protected:
            std::vector<uint32> Spells() const override { return { kImmolate, kConflagrate, kIncinerate }; }

            void AfterStage(Player& p) override
            {
                WarlockProofScenario::AfterStage(p);
                PutAura(&p, kBackdraft, &p);
                m_rec.Note("his Backdraft rank 3 (" + U(kBackdraft) + ") put on him by call: " + HolderOf(&p, kBackdraft));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kImmolateMs), Wait(kConflagrateMs), Wait(kIncinerateMs), Wait(kIncinerateMs), Wait(kIncinerateMs),
                         Wait(kLastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({ kImmolate, kConflagrate, kIncinerate }), Extra());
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
                reads["held"] = Holds(p, kBuff);
                reads["charges"] = ChargesOf(p, kBuff);
                reads["left"] = LeftOf(p, kBuff);
                uint32 const spell = k == 0 ? kImmolate : k == 1 ? kConflagrate : k < kSteps - 1 ? kIncinerate : 0;
                if (spell)
                {
                    m_rec.Note(std::string("his Backdraft buff (") + U(kBuff) + "): " + (reads["held"] ? "held" : "not held") + ", " +
                               std::to_string(reads["charges"]) + " charges, " + std::to_string(reads["left"]) + " ms left");
                    reads["cast"] = Cast(p, spell, camel, k);
                    m_rec.Note("he casts spell " + U(spell) + " at the Camel: cast " + U(uint32(reads["cast"])));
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
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, 0, "cast") == int64(kImmolate) && Kept(st, 1, "cast") == int64(kConflagrate);
                std::string charges, casts;
                bool wanted = true;
                for (uint32 i = 0; i < kIncinerates; ++i)
                {
                    uint32 const k = kFirstIncinerate + i;
                    int64 const have = Kept(st, k, "charges");
                    uint32 const time = CastTime(k);
                    ran = ran && Kept(st, k, "cast") == int64(kIncinerate);
                    wanted = wanted && have == int64(kCharges - i) && time == (i < kCharges ? kBuffedMs : kBaseMs);
                    charges += (i ? "/" : "") + std::to_string(have);
                    casts += (i ? "/" : "") + U(time);
                }
                int64 const left = Kept(st, kFirstIncinerate, "left");
                wanted = wanted && Kept(st, kFirstIncinerate, "held") == 1 && left >= kLeftAtLeastMs;
                std::string const value = "backdraft=charges=" + charges + ",cast=" + casts + ",left=" + std::to_string(left);
                std::string const detail =
                    "Conflagrate (" + U(kConflagrate) + ") procs Backdraft's buff (" + U(kBuff) + ") with its three charges (15000 ms), each of three Incinerates (" +
                    U(kIncinerate) + ") is cast in 70 percent of 2500 ms (1750) and takes one charge at its cast end, and the fourth is cast in the full 2500 ms with the "
                    "buff gone";
                return value + (ran && wanted ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBackdraft = 47260;         ///< rank 3: a proc trigger of the buff at the cast end of Conflagrate
            static constexpr uint32 kBuff = 54277;              ///< -30 percent of the casting time of Shadow Bolt, Incinerate and Chaos Bolt; 3 charges; 15,000 ms
            static constexpr uint32 kCharges = 3;
            static constexpr uint32 kBaseMs = 2500;             ///< Incinerate's cast time (29722)
            static constexpr uint32 kBuffedMs = kBaseMs * 70 / 100;
            static constexpr int64 kLeftAtLeastMs = 13500;      ///< 15,000 ms less the 1.5 s from Conflagrate to the first read
            static constexpr uint32 kImmolateMs = 4500;
            static constexpr uint32 kConflagrateMs = 1500;
            static constexpr uint32 kIncinerateMs = 3000;       ///< a cast of 1.75 s and a flight of 0.3 s
            static constexpr uint32 kLastMs = 4000;             ///< a cast of 2.5 s and a flight of 0.3 s
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kIncinerates = 4;
            static constexpr uint32 kFirstIncinerate = 2;
            static constexpr size_t kSteps = 7;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 47260: 26 fields, fnv 3a47e719
                    { 47260, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 281474976711172 }, { "eff0.EffectTriggerSpell", 54277 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 54277: 26 fields, fnv 79df0c26
                    { 54277, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 563224831328257 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * S1389 `warlock-backdraft-instant-shadow-bolt`: Backdraft's buff (54277, three charges) put on a level 85
         * Destruction warlock by call with Shadow Trance (17941: ADD_PCT_MODIFIER -100 of the casting time of Shadow Bolt, so
         * that his next Shadow Bolt is instant), taught Shadow Bolt (686), and his Shadow Bolt at the Camel six yards ahead.
         * His mana is set to its maximum before the cast, which is the cast handler's (CastAsHandler). Steps, each a wait
         * whose act is named:
         *  1. at 0.3 s: the buff put on him, then its charges read (3), then Shadow Bolt, an instant cast; the step lasts 2.0 s;
         *  2. at 2.3 s: the buff's charges read; the step marks the end.
         *
         * `backdraftbolt`: `backdraftbolt=cast=<the cast time in ms>,charges=<before>/<after>`. The claim (the hotfix of
         * 2011-02-18 named in the Warlock issue's left list: an instant Shadow Bolt from Shadow Trance does not take a
         * Backdraft charge) reads OK at `cast=0,charges=3/3`: the bolt is instant and the buff keeps its three charges. The
         * head takes a charge at the cast end of every spell its class mask names, whatever the cast time (`SpellAuras.cpp`
         * Aura::CanProcFrom accepts a cast-end event for a modifier aura with charges, and `UnitAuraProcs.cpp` drops
         * the charge): `cast=0,charges=3/2` (BUG expected; the master reads the same code). The retail hotfix has no
         * measured case, so the OK line is the claim as the issue words it.
         */
        class WarlockBackdraftInstantShadowBolt : public WarlockProofScenario
        {
        public:
            WarlockBackdraftInstantShadowBolt() : WarlockProofScenario("warlock-backdraft-instant-shadow-bolt", 1389, "backdraftbolt") {}

        protected:
            std::vector<uint32> Spells() const override { return { kShadowBolt }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBoltMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({}), Extra());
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
                    PutAura(p, kBuff, p);
                    PutAura(p, kShadowTrance, p);
                    reads["charges"] = ChargesOf(p, kBuff);
                    reads["trance"] = Holds(p, kShadowTrance);
                    m_rec.Note("his Backdraft buff put on him by call with " + std::to_string(reads["charges"]) + " charges; his Shadow Trance: " +
                               (reads["trance"] ? "held" : "not held"));
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note("he casts Shadow Bolt at the Camel: cast " + U(uint32(reads["cast"])));
                    return;
                }
                reads["charges"] = ChargesOf(p, kBuff);
                reads["held"] = Holds(p, kBuff);
                m_rec.Note("after the bolt his Backdraft buff: " + std::string(reads["held"] ? "held" : "not held") + ", " + std::to_string(reads["charges"]) + " charges");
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
                CastPath const path = CastPathOf(0);
                ran = ran && Kept(st, 0, "cast") == int64(kShadowBolt) && path.go == kShadowBolt && Kept(st, 0, "trance") == 1;
                int64 const before = Kept(st, 0, "charges");
                int64 const after = Kept(st, 1, "charges");
                bool const ok = ran && path.castTime == 0 && before == int64(kCharges) && after == int64(kCharges);
                std::string const value = "backdraftbolt=cast=" + U(path.castTime) + ",charges=" + std::to_string(before) + "/" + std::to_string(after);
                std::string const detail =
                    "an instant Shadow Bolt (" + U(kShadowBolt) + ", made so by Shadow Trance, " + U(kShadowTrance) + ") leaves Backdraft's buff (" + U(kBuff) +
                    ") its three charges (the hotfix of 2011-02-18 as the issue words it); the code takes a charge at the cast end of any spell the buff's mask names";
                return ok ? value + "(OK: " + detail + ")" : "BUG(" + value + "; " + detail + ")";
            }

        private:
            static constexpr uint32 kBuff = 54277;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kShadowTrance = 17941;      ///< -100 percent of Shadow Bolt's casting time, 10 s, one charge
            static constexpr uint32 kCharges = 3;
            static constexpr uint32 kBoltMs = 2000;             ///< an instant cast and a flight of 0.3 s
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17941: 26 fields, fnv c414789c
                    { 17941, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 54277: 26 fields, fnv 79df0c26
                    { 54277, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 563224831328257 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockBackdraftScenarios(Runner& r)
    {
        r.Register(new WarlockBackdraft());
        r.Register(new WarlockBackdraftInstantShadowBolt());
    }
}
