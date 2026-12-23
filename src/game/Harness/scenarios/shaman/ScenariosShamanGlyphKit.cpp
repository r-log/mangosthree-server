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

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanGlyphKit.cpp
 * @brief The glyph kit (1745): the shaman's glyphs that are spell modifiers, each read as the engine reads it (the player's
 * SpellModMgr::ApplySpellMod on a base) in the act that puts its aura on him, and taken off before the next.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of the glyph auras the kit puts on him, as prints.py writes them from the client data: each a passive
        /// aura with no trigger, an add-flat or add-percent spell modifier on the spell it names.
        std::vector<SpellPrint> const& GlyphKitPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 55436: 49 fields, fnv c0f029a2
                { 55436, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 137438953472 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55442: 49 fields, fnv 26e60c77
                { 55442, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 576460754720391168 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55443: 49 fields, fnv 7b26c719
                { 55443, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 2147483648 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55445: 49 fields, fnv 88afa515
                { 55445, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55447: 49 fields, fnv 29e2aacd
                { 55447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55449: 49 fields, fnv 419dc83b
                { 55449, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775806 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16386 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55451: 49 fields, fnv a1969d4a
                { 55451, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55453: 49 fields, fnv d4ee4759
                { 55453, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55454: 26 fields, fnv 297ff78c
                { 55454, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 58058: 26 fields, fnv 2286d7fe
                { 58058, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -450000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4611686018427387904 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 59289: 26 fields, fnv 6e3d4289
                { 59289, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63291: 26 fields, fnv aa8effc5
                { 63291, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -10000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63270: 26 fields, fnv adc21635
                { 63270, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -10000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 35184372088832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55455: 49 fields, fnv 4323a565
                { 55455, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -300000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55446: 49 fields, fnv 6e2eb696
                { 55446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 72057594037927936 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55444: 49 fields, fnv 0c91f75e
                { 55444, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55439: 49 fields, fnv c8693536
                { 55439, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55438: 49 fields, fnv 3899a25a
                { 55438, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags2", 134217728 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55450: 49 fields, fnv 7edc958e
                { 55450, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 1125899906842624 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// One glyph of the kit: its aura, the spell and the modifier operation (SpellModOp) its first effect names, the base the read
        /// starts from and the value the client's data gives (a flat add of the effect's points, or a percent of the base), and, for
        /// Glyph of Chain Lightning, a second effect on the same spell.
        struct GlyphRow
        {
            char const* key;
            uint32 glyph;
            uint32 spell;
            uint32 op;
            float base;
            int64 want;
            int32 op2;                  ///< the second operation; -1 for none
            float base2;
            int64 want2;
        };

        /// The glyphs, each from the client's glyph data (its aura's effect: the operation is its misc value, the mask names the spell):
        /// Water Shield 55436 (effect 2 of 52127, +50 percent of 100), Shocking 55442 (the global cooldown of Earth Shock, -500 of 1500),
        /// Frost Shock 55443 (the duration of 8056, +2000 of 8000), Windfury Weapon 55445 (the chance of 33757, +2 of 20), Flame Shock
        /// 55447 (the duration of 8050, +50 percent of 18000), Chain Lightning 55449 (its jump targets +2 of 3 and its damage -10
        /// percent of 100), Flametongue Weapon 55451 (the third effect of 10400, +2 of 0), Lightning Bolt 55453 (the damage of 403, +4
        /// percent), Lava Burst 55454 (the damage of 51505, +10 percent), Astral Recall 58058 (the cooldown of 556, -450 000 of 900 000),
        /// Ghost Wolf 59289 (effect 2 of 2645, +5 of 30), Hex 63291 (the cooldown of 51514, -10 000 of 45 000), Thunder 63270 (the
        /// cooldown of 51490, -10 000 of 45 000), Fire Elemental Totem 55455 (the cooldown of 2894, -300 000 of 600 000), Stormstrike
        /// 55446 (effect 1 of 17364, +10 of 25), Lava Lash 55444 (the damage of 60103, +20 percent), Earthliving Weapon 55439 (the damage
        /// over time of 51945, +20 percent), Totemic Recall 55438 (effect 2 of 39104, +50 of 25) and Fire Nova 55450 (the radius of 8349,
        /// +5 of 10). No base equals its wanted value.
        constexpr GlyphRow kGlyphs[] =
        {
            { "waterShield", 55436, 52127, SPELLMOD_EFFECT2, 100.0f, 150, -1, 0.0f, 0 },
            { "shocking", 55442, 8042, SPELLMOD_GLOBAL_COOLDOWN, 1500.0f, 1000, -1, 0.0f, 0 },
            { "frostShock", 55443, 8056, SPELLMOD_DURATION, 8000.0f, 10000, -1, 0.0f, 0 },
            { "windfury", 55445, 33757, SPELLMOD_CHANCE_OF_SUCCESS, 20.0f, 22, -1, 0.0f, 0 },
            { "flameShock", 55447, 8050, SPELLMOD_DURATION, 18000.0f, 27000, -1, 0.0f, 0 },
            { "chainLightning", 55449, 421, SPELLMOD_JUMP_TARGETS, 3.0f, 5, SPELLMOD_DAMAGE, 100.0f, 90 },
            { "flametongue", 55451, 10400, SPELLMOD_EFFECT3, 0.0f, 2, -1, 0.0f, 0 },
            { "lightningBolt", 55453, 403, SPELLMOD_DAMAGE, 100.0f, 104, -1, 0.0f, 0 },
            { "lavaBurst", 55454, 51505, SPELLMOD_DAMAGE, 100.0f, 110, -1, 0.0f, 0 },
            { "astralRecall", 58058, 556, SPELLMOD_COOLDOWN, 900000.0f, 450000, -1, 0.0f, 0 },
            { "ghostWolf", 59289, 2645, SPELLMOD_EFFECT2, 30.0f, 35, -1, 0.0f, 0 },
            { "hex", 63291, 51514, SPELLMOD_COOLDOWN, 45000.0f, 35000, -1, 0.0f, 0 },
            { "thunder", 63270, 51490, SPELLMOD_COOLDOWN, 45000.0f, 35000, -1, 0.0f, 0 },
            { "fireElemental", 55455, 2894, SPELLMOD_COOLDOWN, 600000.0f, 300000, -1, 0.0f, 0 },
            { "stormstrike", 55446, 17364, SPELLMOD_EFFECT1, 25.0f, 35, -1, 0.0f, 0 },
            { "lavaLash", 55444, 60103, SPELLMOD_DAMAGE, 100.0f, 120, -1, 0.0f, 0 },
            { "earthliving", 55439, 51945, SPELLMOD_DOT, 100.0f, 120, -1, 0.0f, 0 },
            { "totemicRecall", 55438, 39104, SPELLMOD_EFFECT2, 25.0f, 75, -1, 0.0f, 0 },
            { "fireNova", 55450, 8349, SPELLMOD_RADIUS, 10.0f, 15, -1, 0.0f, 0 },
        };
        constexpr uint32 kGlyphCount = uint32(std::size(kGlyphs));

        /**
         * S1745 `shaman-glyph-kit`: the plain stage (no talents) at 3000 spell power with his crit at none, and no cast: a kit of
         * spell modifiers. Two steps of 1.5 s: step 0 is the stage read, step 1 reads every glyph, one after the other, in its act: the
         * base read through his modifiers with none of the glyph's (the base back, so that no standing modifier of his own is read as
         * the glyph's), the glyph's aura put on him by call (PutAura, as the GM aura command puts it), the same base read through
         * SpellModMgr::ApplySpellMod for the glyph's spell and operation, and the aura taken off him before the next.
         *
         * Nineteen keys, one for each glyph (the table above): the aura is held once put, the base is read back unchanged without it,
         * and with it the read is the value the client's data gives (a flat add of the glyph's points, or its percent of the base),
         * which is never the bare base; Glyph of Chain Lightning's key holds both its effects.
         *
         * `glyphKit`: `glyphKit=<ok|off>,keys=<n>/19,off=<the glyphs that failed, joined by +, or ->`. OK at `glyphKit=ok,keys=19/19,off=-`
         * on both trees (nothing of it is changed by the wave); a key off on the master names a defect.
         */
        class ShamanGlyphKit : public ShamanProofScenario
        {
        public:
            ShamanGlyphKit() : ShamanProofScenario("shaman-glyph-kit", 1745, "glyphKit") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kStageMs), Wait(kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), GlyphKitPrints().begin(), GlyphKitPrints().end());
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
                if (k == kStageStep)
                {
                    reads["crit"] = Holds(p, kCritAura);
                    reads["mods"] = p->GetSpellMods() ? 1 : 0;
                    reads["ok"] = reads["crit"] == 1 && reads["mods"] == 1 ? 1 : 0;
                    m_rec.Note(std::string("the crit aura ") + (reads["crit"] ? "held" : "not held") + "; his spell modifiers " + (reads["mods"] ? "present" : "absent"));
                    return;
                }
                for (uint32 i = 0; i < kGlyphCount; ++i)
                {
                    ReadGlyph(*p, i, reads);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStageStep, "ok") != 1)
                {
                    return "BUG(staging: the steps did not all run, or his crit aura or his spell modifiers were not staged as wanted)";
                }
                std::vector<std::pair<std::string, bool> > keys;
                std::string detail;
                for (uint32 i = 0; i < kGlyphCount; ++i)
                {
                    GlyphRow const& row = kGlyphs[i];
                    std::string const n = U(i);
                    bool ok = Kept(st, kReadStep, ("held" + n).c_str()) == 1 && Kept(st, kReadStep, ("before" + n).c_str()) == int64(row.base) && Kept(st, kReadStep, ("after" + n).c_str()) == row.want &&
                              row.want != int64(row.base);
                    detail += std::string(detail.empty() ? "" : "; ") + row.key + " " + U(row.glyph) + " on " + U(row.spell) + ": " + std::to_string(int64(row.base)) + " reads " +
                              std::to_string(Kept(st, kReadStep, ("before" + n).c_str())) + " without it and " + std::to_string(Kept(st, kReadStep, ("after" + n).c_str())) + " with it (wanted " +
                              std::to_string(row.want) + ")";
                    if (row.op2 >= 0)
                    {
                        ok = ok && Kept(st, kReadStep, ("before2_" + n).c_str()) == int64(row.base2) && Kept(st, kReadStep, ("after2_" + n).c_str()) == row.want2 && row.want2 != int64(row.base2);
                        detail += ", its second effect " + std::to_string(int64(row.base2)) + " reads " + std::to_string(Kept(st, kReadStep, ("after2_" + n).c_str())) + " (wanted " +
                                  std::to_string(row.want2) + ")";
                    }
                    keys.push_back(std::make_pair(std::string(row.key), ok));
                }
                return KitLine("glyphKit", keys, detail);
            }

        private:
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kReadStep = 1;
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kStageMs = 1500;
            static constexpr uint32 kReadMs = 1500;

            /// What his modifiers make of `base` for `spell` under `op`, rounded.
            static int64 Modified(Player& p, uint32 spell, uint32 op, float base)
            {
                float value = base;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, SpellModOp(op), value);
                }
                return int64(std::lround(value));
            }

            /// The glyph of row `i`: the reads without it, its aura put on him, the reads with it, the aura taken off.
            void ReadGlyph(Player& p, uint32 i, std::map<std::string, int64>& reads)
            {
                GlyphRow const& row = kGlyphs[i];
                std::string const n = U(i);
                reads["before" + n] = Modified(p, row.spell, row.op, row.base);
                if (row.op2 >= 0)
                {
                    reads["before2_" + n] = Modified(p, row.spell, uint32(row.op2), row.base2);
                }
                PutAura(&p, row.glyph, &p);
                reads["held" + n] = Holds(&p, row.glyph);
                reads["after" + n] = Modified(p, row.spell, row.op, row.base);
                if (row.op2 >= 0)
                {
                    reads["after2_" + n] = Modified(p, row.spell, uint32(row.op2), row.base2);
                }
                p.Auras().RemoveAurasDueToSpell(row.glyph);
                m_rec.Note(std::string(row.key) + " " + U(row.glyph) + ": " + std::to_string(reads["before" + n]) + " without it, " + std::to_string(reads["after" + n]) + " with it");
            }
        };
    }

    void RegisterShamanGlyphKitScenarios(Runner& r)
    {
        r.Register(new ShamanGlyphKit());
    }
}
