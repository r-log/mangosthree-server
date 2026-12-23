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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestShadowform.cpp
 * @brief The Shadow priest's Shadowform scenario, order 1247: the look Shadowform shows beside the form, which the
 * glyph changes.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1247 `priest-shadowform-look`: the 4.3.4 client shows a priest in Shadowform with a second aura beside the
         * form: 107903, or 107904 when he holds Glyph of Shadow (107906, "Alters the appearance of your Shadowform"),
         * and the look goes with the form. The retail 4.3.4 sniff (build 15595, 2012-05-28), packets 8176 to 8178, shows
         * 107903 cast with the form and listed beside it in one aura update, and packet 17569 another priest's form
         * shown with 107904. On master nothing casts either.
         * Staged: a level 85 human priest with Darkness 3 (talent 9032) as his first talent, which makes Shadow his
         * primary tree and teaches its mastery, and Shadowform 1 with the tree's points before it (thirteen: Darkness 3,
         * Improved Shadow Word: Pain 2, Veiled Shadows 2, Improved Psychic Scream 2, Improved Mind Blast 3); a Camel ten
         * yards ahead. Shadowform is cast at himself, triggered.
         * Steps:
         *  1. a wait: nothing held;
         *  2. Shadowform at himself, read kSpellsReadMs later: which of the form and the two looks he holds;
         *  3. the form cancelled as the client's right-click does, read at its read: the same;
         *  4. a wait at whose act Glyph of Shadow is put on him as the GM aura command puts it;
         *  5. Shadowform again, its cooldown taken off him by call first, read as step 2 is;
         *  6. a wait.
         *
         * `shadowformLook`: `plain=<the form>/<107903>/<107904 held at the first read>,ended=<the same after the cancel>,
         * glyphed=<the same at the second form's read>,glyph=<Glyph of Shadow held>`. OK when plain reads 1/1/0, ended
         * 0/0/0, glyphed 1/0/1 and the glyph was held. On master the looks are never cast: plain reads 1/0/0 and glyphed
         * 1/0/0, which is BUG.
         */
        class PriestShadowformLook : public PriestShadowSpellsScenario
        {
        public:
            PriestShadowformLook() : PriestShadowSpellsScenario("priest-shadowform-look", 1247, "shadowformLook") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDarkness, 2 }, { kImprovedPain, 1 }, { kVeiledShadows, 1 }, { kImprovedScream, 1 },
                         { kImprovedMindBlast, 2 }, { kShadowformTalent, 0 } };
            }

            std::vector<Step> Steps() const override
            {
                Step again = SelfAura(kShadowform, kFormMs);
                again.clearCooldown = true;
                return { Wait(kSetupMs), SelfAura(kShadowform, kFormMs), SelfRemoval(kShadowform, kCancelMs), Wait(kGlyphMs), again,
                         Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
                    // 15473: 72 fields, fnv a3081c6d
                    { 15473, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", -15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 49868: 26 fields, fnv f53b5ad7
                    { 49868, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 107903: 26 fields, fnv adf591f1
                    { 107903, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 107904: 26 fields, fnv adf591f1
                    { 107904, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 107906: 26 fields, fnv de41404b
                    { 107906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead && k == kGlyphStep)
                {
                    PutAura(p, kGlyphOfShadow, p);
                    reads["glyph"] = p->Auras().HasAura(kGlyphOfShadow) ? 1 : 0;
                    m_rec.Note("his " + U(kGlyphOfShadow) + " put on him as the GM aura command puts it: " + Shown(reads["glyph"]));
                }
                else if (atRead && (k == kFirst || k == kCancel || k == kSecond))
                {
                    reads["form"] = p->Auras().HasAura(kShadowform) ? 1 : 0;
                    reads["look"] = p->Auras().HasAura(kLook) ? 1 : 0;
                    reads["glyphLook"] = p->Auras().HasAura(kGlyphedLook) ? 1 : 0;
                    m_rec.Note("his Shadowform " + Shown(reads["form"]) + ", " + U(kLook) + " " + Shown(reads["look"]) + ", " +
                               U(kGlyphedLook) + " " + Shown(reads["glyphLook"]));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const std::string plain = Held(st, kFirst);
                const std::string ended = Held(st, kCancel);
                const std::string glyphed = Held(st, kSecond);
                const int64 glyph = Kept(st, kGlyphStep, "glyph");
                const bool ok = plain == "1/1/0" && ended == "0/0/0" && glyphed == "1/0/1" && glyph == 1;
                const std::string value = "plain=" + plain + ",ended=" + ended + ",glyphed=" + glyphed + ",glyph=" + Shown(glyph);
                const std::string detail =
                    "wanted the form with " + U(kLook) + " beside it and not " + U(kGlyphedLook) + " (1/1/0), all three gone once the form " +
                    "is cancelled (0/0/0), and with Glyph of Shadow held the form with " + U(kGlyphedLook) + " and not " + U(kLook) +
                    " (1/0/1)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowform = 15473;
            static constexpr uint32 kLook = 107903;
            static constexpr uint32 kGlyphedLook = 107904;
            static constexpr uint32 kGlyphOfShadow = 107906;
            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kFormMs = 2000;
            static constexpr uint32 kCancelMs = 900;
            static constexpr uint32 kGlyphMs = 900;
            static constexpr uint32 kEndMs = 600;

            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kFirst = 1;
            static constexpr uint32 kCancel = 2;
            static constexpr uint32 kGlyphStep = 3;
            static constexpr uint32 kSecond = 4;
            static constexpr uint32 kEnd = 5;
            static constexpr size_t kSteps = kEnd + 1;

            /// What step k's read kept of the form, the plain look and the glyphed look, as `<form>/<look>/<glyphed>`.
            static std::string Held(St const& st, uint32 k)
            {
                return Shown(Kept(st, k, "form")) + "/" + Shown(Kept(st, k, "look")) + "/" + Shown(Kept(st, k, "glyphLook"));
            }
        };
    }

    void RegisterPriestShadowformScenarios(Runner& r)
    {
        r.Register(new PriestShadowformLook());
    }
}
