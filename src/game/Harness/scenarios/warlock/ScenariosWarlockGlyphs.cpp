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
 * @file ScenariosWarlockGlyphs.cpp
 * @brief The warlock glyphs whose whole effect is a spell modifier, read through the warlock's own spell modifiers with
 * the glyph and without it: Death Coil, Howl of Terror, Shadow Bolt, Life Tap, Health Funnel, Enslave Demon, Ritual of
 * Souls and Lash of Pain (the Lash of Pain glyph's hit on the Succubus is 1410's). Order 1407; the glyphs' spells stand in
 * several spec lines, so the bundle stays at the class root with the glyph items.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1407 `warlock-glyph-modifiers`: eight glyphs of the class list of #913 (To prove 4), each an ADD_FLAT_MODIFIER or
         * an ADD_PCT_MODIFIER whose class mask names its spell (`spell_info.py` of each glyph spell): the number each makes
         * of a base for its spell, read as the engine's own steps read it (SpellModMgr::ApplySpellMod), with no glyph on a
         * level 85 Destruction warlock and then with all eight put on him by call. The glyph auras (one of them each, no
         * talent) stand together: their class masks name one spell each. Steps, each a wait whose act is named:
         *  1. at 0.3 s: none of the eight held; the eight numbers read; the eight put on him; the eight read again; the step
         *     lasts 0.3 s;
         *  2. at 0.6 s: the step marks the end.
         *
         * `glyphs`: `glyphs=coil=<with>/<without>,howl=...,bolt=...,tap=...,funnel=...,enslave=...,souls=...,lash=...`. OK at
         *  - `coil=3500/3000`: Glyph of Death Coil (56232, duration +500, mask 0x80000) on Death Coil's 3,000 ms duration;
         *  - `howl=32000/40000`: Glyph of Howl of Terror (56217, cooldown -8,000) on Howl's 40,000 ms category cooldown;
         *  - `bolt=85/100`: Glyph of Shadow Bolt (56240, cost -15 percent) on a cost of 100;
         *  - `tap=1000/1500`: Glyph of Life Tap (63320, global cooldown -500) on 1,500 ms;
         *  - `funnel=200/100`: Glyph of Health Funnel (56238, +100 percent to the share of pushback not lost) on 100: the
         *    engine's channel pushback line (`Spell.cpp:549`: `delayReduce` is 100 plus the modifier, plus the aura's
         *    REDUCE_PUSHBACK total less 100) then reaches 100 and Health Funnel loses no time. Without the glyph it reaches
         *    0 and loses all of it, for a warlock without REDUCE_PUSHBACK auras: Suppression (87330, +70, Warlock - General)
         *    would take 70 of the 100 off the loss;
         *  - `enslave=1500/3000`: Glyph of Enslave Demon (58107, cast time -50 percent) on 3,000 ms;
         *  - `souls=30/100`: Glyph of Ritual of Souls (58094, cost -70 percent) on a cost of 100;
         *  - `lash=125/100`: Glyph of Lash of Pain (70947, damage +25 percent) on a base of 100.
         * The bases are the spells' own values (`spell_info.py`) or 100 for a percent. Source: #913's To prove 4 (Incinerate,
         * Immolate and Imp are 1373, 1374 and 1378; Corruption and Bane of Agony are the other part's; Unending Breath is
         * 1400; Shadowflame's and Fear's, Soul Link's and Shadowburn's glyphs are in scenarios of their own). The master reads the same rows: the line is
         * the same on both trees.
         */
        class WarlockGlyphModifiers : public WarlockProofScenario
        {
        public:
            WarlockGlyphModifiers() : WarlockProofScenario("warlock-glyph-modifiers", 1407, "glyphs") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({}), Extra());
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
                if (k != 0)
                {
                    return;
                }
                int64 held = 0;
                for (uint32 glyph : kGlyphs)
                {
                    held += Holds(p, glyph);
                }
                reads["heldBefore"] = held;
                ReadNumbers(p, reads, "without");
                for (uint32 glyph : kGlyphs)
                {
                    PutAura(p, glyph, p);
                }
                held = 0;
                for (uint32 glyph : kGlyphs)
                {
                    held += Holds(p, glyph);
                }
                reads["heldAfter"] = held;
                ReadNumbers(p, reads, "with");
                m_rec.Note("glyphs held before " + std::to_string(reads["heldBefore"]) + ", after " + std::to_string(reads["heldAfter"]) + " of 8");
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
                ran = ran && Kept(st, 0, "heldBefore") == 0 && Kept(st, 0, "heldAfter") == 8;
                struct Want { char const* name; int64 with; int64 without; };
                Want const wants[] = {
                    { "coil", 3500, 3000 }, { "howl", 32000, 40000 }, { "bolt", 85, 100 }, { "tap", 1000, 1500 },
                    { "funnel", 200, 100 }, { "enslave", 1500, 3000 }, { "souls", 30, 100 }, { "lash", 125, 100 },
                };
                bool all = ran;
                std::string value = "glyphs=";
                bool first = true;
                for (Want const& want : wants)
                {
                    int64 const with = Kept(st, 0, (std::string("with.") + want.name).c_str());
                    int64 const without = Kept(st, 0, (std::string("without.") + want.name).c_str());
                    all = all && with == want.with && without == want.without;
                    value += std::string(first ? "" : ",") + want.name + "=" + std::to_string(with) + "/" + std::to_string(without);
                    first = false;
                }
                std::string const detail =
                    "each glyph's modifier changes the number of its spell by the amount its text names (the Death Coil duration +500, the Howl cooldown -8,000, the Shadow Bolt cost -15 percent, "
                    "the Life Tap global cooldown -500, the Health Funnel pushback share +100 percent, the Enslave Demon cast time -50 percent, the Ritual of Souls cost -70 percent, "
                    "the Lash of Pain damage +25 percent), and none without the glyph";
                return value + (all ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The eight numbers, kept under `prefix`.<name>.
            static void ReadNumbers(Player* p, std::map<std::string, int64>& reads, std::string const& prefix)
            {
                reads[prefix + ".coil"] = ModifiedBySpellMods(p, kDeathCoil, SPELLMOD_DURATION, 3000.0f);
                reads[prefix + ".howl"] = ModifiedBySpellMods(p, kHowl, SPELLMOD_COOLDOWN, 40000.0f);
                reads[prefix + ".bolt"] = ModifiedBySpellMods(p, kShadowBolt, SPELLMOD_COST, 100.0f);
                reads[prefix + ".tap"] = ModifiedBySpellMods(p, kLifeTap, SPELLMOD_GLOBAL_COOLDOWN, 1500.0f);
                reads[prefix + ".funnel"] = ModifiedBySpellMods(p, kHealthFunnel, SPELLMOD_NOT_LOSE_CASTING_TIME, 100.0f);
                reads[prefix + ".enslave"] = ModifiedBySpellMods(p, kEnslaveDemon, SPELLMOD_CASTING_TIME, 3000.0f);
                reads[prefix + ".souls"] = ModifiedBySpellMods(p, kRitualOfSouls, SPELLMOD_COST, 100.0f);
                reads[prefix + ".lash"] = ModifiedBySpellMods(p, kLashOfPain, SPELLMOD_DAMAGE, 100.0f);
            }

            static constexpr uint32 kDeathCoil = 6789;
            static constexpr uint32 kHowl = 5484;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kLifeTap = 1454;
            static constexpr uint32 kHealthFunnel = 755;
            static constexpr uint32 kEnslaveDemon = 1098;
            static constexpr uint32 kRitualOfSouls = 29893;
            static constexpr uint32 kLashOfPain = 7814;
            static constexpr uint32 kGlyphs[8] = { 56232, 56217, 56240, 63320, 56238, 58107, 58094, 70947 };
            static constexpr uint32 kReadMs = 300;
            static constexpr uint32 kEndMs = 300;
            static constexpr size_t kSteps = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 56232: 26 fields, fnv 76ee3f34
                    { 56232, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56217: 26 fields, fnv 6cee2a4d
                    { 56217, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -8000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56240: 26 fields, fnv a07177df
                    { 56240, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63320: 26 fields, fnv e6df5d85
                    { 63320, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56238: 26 fields, fnv 0f94f68b
                    { 56238, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 58107: 26 fields, fnv 3dbbdbbf
                    { 58107, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 58094 (Glyph of Ritual of Souls) is not printed: its class mask has bit 63 set, whose literal the compiler warns of, and
                    // a glyph aura holds no proc flags, so that no guard asks for it.
                    // 70947: 26 fields, fnv a152d4f1
                    { 70947, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockGlyphsScenarios(Runner& r)
    {
        r.Register(new WarlockGlyphModifiers());
    }
}
