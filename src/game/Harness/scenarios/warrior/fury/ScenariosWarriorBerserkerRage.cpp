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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorBerserkerRage.cpp
 * @brief The scenario of Berserker Rage and its glyph (1854).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Berserker Rage (18499), Glyph of Berserker Rage (58096), its energize (23690) and Howl of Terror
        /// (5484, the fear put on him), as prints.py writes them from the client data; the base prints (the stances, Defensive
        /// State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& BerserkerRagePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 18499: 72 fields, fnv 567c54a1
{ 18499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 30 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 58096: 26 fields, fnv 5d135361
{ 58096, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.EffectTriggerSpell", 23690 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23690: 26 fields, fnv 55577244
{ 23690, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5484: 49 fields, fnv a5eb681f
{ 5484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1854 `warrior-berserker-rage`: a level 85 human warrior in Battle Stance, taught Berserker Rage (18499), with a Camel
         * three yards ahead. Twice he is put under a fear by call (Howl of Terror, 5484, the Camel its caster, mechanic 5) with
         * his rage set to 0, and casts Berserker Rage at once (its cooldown taken off by call), his rage and his fear read right
         * after the cast, before any update can decay the rage:
         *  - plain: no glyph;
         *  - glyph: Glyph of Berserker Rage (58096) put on him by call first, Berserker Rage's own aura taken off so that the
         *    fear can land.
         * The client's text of 18499 reads "removing and granting immunity to Fear, Sap and Incapacitate effects, generating 5 Rage
         * instantly" with the glyph (23690, an energize of 50 in the engine's tenths); the retail 4.3.4 sniff (build 15595,
         * 2012-05-28) has 23690 after 14 of 16 Berserker Rages.
         *
         * `berserkerRage`: `fear=<held before>/<held after>` for each cast `plain=...,glyph=...,rage=<plain>/<glyph>`. OK at
         * `plain=1/0,glyph=1/0,rage=0/50`. The master gives the glyph no rage (rage=0/0): BUG.
         */
        class WarriorBerserkerRage : public WarriorProofScenario
        {
        public:
            WarriorBerserkerRage() : WarriorProofScenario("warrior-berserker-rage", 1854, "berserkerRage") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBerserkerRage }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kPrep] = Wait(kShortMs);
                steps[kPlain] = Wait(kStepMs);
                steps[kGlyph] = Wait(kStepMs);
                steps[kEnd] = Wait(kShortMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BerserkerRagePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["held"] = Holds(p, kBerserkerRage);
                    m_rec.Note("step " + U(k) + ": Berserker Rage held " + U(uint32(reads["held"])) + ", rage " + U(p->GetPower(POWER_RAGE)));
                    return;
                }
                if (k != kPlain && k != kGlyph)
                {
                    return;
                }
                if (k == kGlyph)
                {
                    p->Auras().RemoveAurasDueToSpell(kBerserkerRage);
                    PutAura(p, kGlyphOfBerserkerRage, p);
                    reads["glyph"] = Holds(p, kGlyphOfBerserkerRage);
                    m_rec.Note("Glyph of Berserker Rage put on him by call: " + U(uint32(reads["glyph"])));
                }
                SetRage(*p, 0);
                PutAura(p, kFear, camel);
                reads["fearBefore"] = Holds(p, kFear);
                p->Casting().RemoveSpellCooldown(kBerserkerRage, true);
                reads["cast"] = int64(CastAsHandler(p, kBerserkerRage, p, uint8(k + 1)));
                reads["fearAfter"] = Holds(p, kFear);
                reads["rage"] = int64(p->GetPower(POWER_RAGE));
                m_rec.Note("his Berserker Rage cast: spell " + U(uint32(reads["cast"])) + "; the fear held " + U(uint32(reads["fearBefore"])) +
                           " before and " + U(uint32(reads["fearAfter"])) + " after; his rage right after, in the engine's tenths: " +
                           std::to_string(reads["rage"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string const plain = std::to_string(Kept(st, kPlain, "fearBefore")) + "/" + std::to_string(Kept(st, kPlain, "fearAfter"));
                std::string const glyph = std::to_string(Kept(st, kGlyph, "fearBefore")) + "/" + std::to_string(Kept(st, kGlyph, "fearAfter"));
                int64 const plainRage = Kept(st, kPlain, "rage");
                int64 const glyphRage = Kept(st, kGlyph, "rage");
                std::string const value = "plain=" + plain + ",glyph=" + glyph + ",rage=" + std::to_string(plainRage) + "/" +
                                          std::to_string(glyphRage);
                bool const staged = Kept(st, kGlyph, "glyph") == 1 && Kept(st, kPlain, "cast") == int64(kBerserkerRage) &&
                                    Kept(st, kGlyph, "cast") == int64(kBerserkerRage);
                if (!staged)
                {
                    return "INVALID(the glyph was not put on him or a Berserker Rage was not cast: " + value + ")";
                }
                bool const ok = value == "plain=1/0,glyph=1/0,rage=0/50";
                std::string const detail =
                    "Berserker Rage (18499) removes the fear he is under, and with Glyph of Berserker Rage (58096) gives him 5 rage "
                    "(23690, an energize of 50 in tenths); the master gives the glyph no rage";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPrep, kPlain, kGlyph, kEnd,
                kSteps
            };

            static constexpr uint32 kBerserkerRage = 18499;
            static constexpr uint32 kGlyphOfBerserkerRage = 58096;
            static constexpr uint32 kFear = 5484;       ///< Howl of Terror, a fear (mechanic 5)
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;
        };
    }

    void RegisterWarriorBerserkerRageScenarios(Runner& r)
    {
        r.Register(new WarriorBerserkerRage());
    }
}
