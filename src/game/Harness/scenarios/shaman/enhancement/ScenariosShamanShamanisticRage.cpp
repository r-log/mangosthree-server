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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanShamanisticRage.cpp
 * @brief Shamanistic Rage (1710): its dispel of harmful Magic effects, which only Glyph of Shamanistic Rage (63280) gives
 * it.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Shamanistic Rage (30823), its glyph (63280) and Hunter's Mark (1130, the Magic debuff put on
        /// him), as prints.py writes them from the client data; the stage's holders come with the stage.
        std::vector<SpellPrint> const& RagePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 30823: 72 fields, fnv f7ea45cb
                { 30823, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", -8581731062739250145 }, { "eff0.EffectSpellClassMask.Flags2", 16909732 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 38 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 63280: 26 fields, fnv 45410520
                { 63280, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1130: 49 fields, fnv 356adf57
                { 1130, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 127 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1710 `shaman-shamanistic-rage`: the Enhancement stage (a level 85 dwarf shaman; the crit aura at -100) with
         * Shamanistic Rage (30823) learnt by call, and a Camel 3 yards ahead.
         * Steps (2.0 s, past the 1.5 s global cooldown of the cast before):
         *  1. the staging;
         *  2. Hunter's Mark (1130: a harmful Magic effect, dispel type 1, 300 s, no damage) put on him by call with the Camel
         *     as its caster, the cooldown of 30823 taken off by call, Shamanistic Rage cast through the cast handler; at the
         *     read the debuff, his 30823 holder, its duration and its damage-taken amount are read;
         *  3. the holder taken off him, Glyph of Shamanistic Rage (63280) put on him by call, the debuff put back, the
         *     cooldown taken off, Shamanistic Rage cast again; the same reads.
         *
         * `rage`: `plain=<kept|removed>,glyph=<kept|removed>`: whether the debuff stood after each cast. The 4.3.4 text of
         * 30823 ("removes harmful magical effects" only with the glyph): its third effect is a Magic dispel of value 0, which
         * Spell::EffectDispel reads as 1 for every other spell and, since 30823 is in ZeroDispelTakesNone, as none; the
         * glyph's modifier (op 23, +100, on effect index 2) makes it 100. OK on the head when the staging held (the spell
         * learnt, the debuff put, the glyph held in the second cast), `plain=kept,glyph=removed`, the holder held in both
         * casts with a maximum duration of 15000 and its damage-taken effect at -30. Master reads `plain=removed`: the
         * unglyphed dispel takes one effect.
         */
        class ShamanShamanisticRage : public EnhancementProofScenario
        {
        public:
            ShamanShamanisticRage() : EnhancementProofScenario("shaman-shamanistic-rage", 1710, "rage") {}

        protected:
            float TargetDistance() const override { return 3.0f; }

            std::vector<uint32> Spells() const override { return { kStormstrike, kPrimalStrike, kRage }; }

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
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), RagePrints().begin(), RagePrints().end());
                return prints;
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
                    if (k != kStageStep)
                    {
                        SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kRage);
                        reads["debuff"] = Holds(p, kDebuff);
                        reads["rage"] = holder ? 1 : 0;
                        reads["duration"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                        reads["taken"] = AmountOf(p, kRage, EFFECT_INDEX_1);
                        m_rec.Note("after the cast he holds " + U(kRage) + ": " + (holder ? "yes" : "no") + ", the debuff " + U(kDebuff) + ": " +
                                   (reads["debuff"] ? "held" : "gone") + ", the damage-taken amount " + std::to_string(reads["taken"]));
                    }
                    return;
                }
                reads["ran"] = 1;
                camel->SetHealth(camel->GetMaxHealth());
                if (k == kStageStep)
                {
                    reads["known"] = p->HasActiveSpell(kRage) ? 1 : 0;
                    PutPrecision(*p);
                    m_rec.Note(std::string("he ") + (reads["known"] ? "knows " : "does not know ") + U(kRage));
                    return;
                }
                if (k == kGlyphStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kRage);
                    p->Auras().RemoveAurasDueToSpell(kDebuff);
                    PutAura(p, kGlyph, p);
                    reads["glyph"] = Holds(p, kGlyph);
                    m_rec.Note("his glyph " + U(kGlyph) + " put by call: " + (reads["glyph"] ? "held" : "not held"));
                }
                PutAura(p, kDebuff, camel);
                reads["put"] = Holds(p, kDebuff);
                p->Casting().RemoveSpellCooldown(kRage, true);
                reads["cast"] = int64(CastAsHandler(p, kRage, p, uint8(k + 1)));
                m_rec.Note("his debuff " + U(kDebuff) + " put by call: " + (reads["put"] ? "held" : "not held") + "; he casts " + U(kRage));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kStageStep, "known") == 1 && Kept(st, kPlainStep, "put") == 1 && Kept(st, kGlyphStep, "put") == 1 &&
                                    Kept(st, kPlainStep, "cast") == int64(kRage) && Kept(st, kGlyphStep, "cast") == int64(kRage) &&
                                    Kept(st, kGlyphStep, "glyph") == 1;
                bool const held = Kept(st, kPlainStep, "rage") == 1 && Kept(st, kGlyphStep, "rage") == 1 &&
                                  Kept(st, kPlainStep, "duration") == kDurationMs && Kept(st, kGlyphStep, "duration") == kDurationMs &&
                                  Kept(st, kPlainStep, "taken") == kTaken && Kept(st, kGlyphStep, "taken") == kTaken;
                std::string const plain = Kept(st, kPlainStep, "debuff") == 1 ? "kept" : "removed";
                std::string const glyph = Kept(st, kGlyphStep, "debuff") == 1 ? "kept" : "removed";
                bool const ok = staged && held && plain == "kept" && glyph == "removed";
                std::string const value = "plain=" + plain + ",glyph=" + glyph;
                std::string const detail =
                    "Shamanistic Rage (" + U(kRage) + ") with no glyph leaves the Magic debuff (" + U(kDebuff) + ") and with Glyph of Shamanistic Rage (" +
                    U(kGlyph) + ") takes it; the holder stood in both casts at a maximum duration of " + std::to_string(Kept(st, kPlainStep, "duration")) +
                    " and " + std::to_string(Kept(st, kGlyphStep, "duration")) + " ms, its damage-taken amount " + std::to_string(Kept(st, kPlainStep, "taken")) +
                    " and " + std::to_string(Kept(st, kGlyphStep, "taken")) + ": " + (held ? "as the data has them" : "not as the data has them") +
                    "; the staging held: " + (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRage = 30823;                     ///< 15 s, -30 percent damage taken (effect 1), a Magic dispel of 0 (effect 2)
            static constexpr uint32 kGlyph = 63280;                    ///< op 23 +100 on effect index 2 of 30823
            static constexpr uint32 kDebuff = 1130;                    ///< Hunter's Mark: dispel type 1, 300 s, harmful, no damage
            static constexpr int64 kDurationMs = 15000;
            static constexpr int64 kTaken = -30;
            static constexpr uint32 kStepMs = 2000;                    ///< past the 1.5 s global cooldown of the cast before
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kPlainStep = 1;
            static constexpr uint32 kGlyphStep = 2;
            static constexpr uint32 kSteps = 3;
        };
    }

    void RegisterShamanShamanisticRageScenarios(Runner& r)
    {
        r.Register(new ShamanShamanisticRage());
    }
}
