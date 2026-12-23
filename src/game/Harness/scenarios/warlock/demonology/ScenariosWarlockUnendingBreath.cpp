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
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockUnendingBreath.cpp
 * @brief Unending Breath (5697) and Glyph of Unending Breath, read from the holder the cast makes. Order 1400.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1400 `warlock-unending-breath`: Unending Breath (5697: a water breathing aura of 600,000 ms with a swim speed
         * aura beside it, base points 0) cast by a level 85 Destruction warlock at himself, taught it, with Glyph of
         * Unending Breath (58079: ADD_FLAT_MODIFIER of the second effect, +20, class mask word 2 bit 4) put on him by call
         * between two casts. His mana is set to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Unending Breath at himself; its holder is read at once (it is instant); the step lasts 1.8 s,
         *     past the global cooldown;
         *  2. at 2.1 s: the glyph put on him, Unending Breath at himself again, its holder read; the step lasts 1.8 s;
         *  3. at 3.9 s: the step marks the end.
         *
         * `unendingbreath`: `unendingbreath=whole=<the holder's whole duration, ms>,water=<1 when effect 0 is the water
         * breathing aura>,swim=<effect 1's amount without the glyph>/<with it>`. OK at `whole=600000,water=1,swim=0/20`:
         * 5697's duration is 600,000 ms and effect 0 is aura 82 (`spell_info.py 5697`), its second effect holds 0 points,
         * and the glyph's +20 of the second effect makes it 20 ("Increases the swim speed of targets affected by your
         * Unending Breath spell by $58079s1%", the glyph's text). Source: #913's To prove 1 and 4. The master reads the
         * same rows (this wave changes no engine code): the line proves the spell and the glyph on both trees.
         */
        class WarlockUnendingBreath : public WarlockProofScenario
        {
        public:
            WarlockUnendingBreath() : WarlockProofScenario("warlock-unending-breath", 1400, "unendingbreath") {}

        protected:
            std::vector<uint32> Spells() const override { return { kBreath }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kEndMs) };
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
                if (k == kEndStep)
                {
                    return;
                }
                if (k == kGlyphStep)
                {
                    PutAura(p, kGlyph);
                    reads["glyph"] = Holds(p, kGlyph);
                }
                reads["cast"] = Cast(p, kBreath, p, k);
                SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kBreath);
                Aura const* first = p->Auras().GetAura(kBreath, EFFECT_INDEX_0);
                Aura const* second = p->Auras().GetAura(kBreath, EFFECT_INDEX_1);
                reads["held"] = holder ? 1 : 0;
                reads["whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads["water"] = first && first->GetModifier()->m_auraname == SPELL_AURA_WATER_BREATHING ? 1 : 0;
                reads["swim"] = second ? int64(second->GetModifier()->m_amount) : -1;
                m_rec.Note("he casts Unending Breath at himself: cast " + U(uint32(reads["cast"])) + "; held " + std::to_string(reads["held"]) + ", whole " +
                           std::to_string(reads["whole"]) + " ms, effect 0 water breathing " + std::to_string(reads["water"]) + ", effect 1 amount " +
                           std::to_string(reads["swim"]) + (k == kGlyphStep ? "; the glyph held " + std::to_string(reads["glyph"]) : std::string()));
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
                ran = ran && Kept(st, 0, "cast") == int64(kBreath) && Kept(st, 1, "cast") == int64(kBreath) && Kept(st, 1, "glyph") == 1 &&
                      Kept(st, 0, "held") == 1 && Kept(st, 1, "held") == 1;
                int64 const whole = Kept(st, 0, "whole");
                int64 const without = Kept(st, 0, "swim");
                int64 const with = Kept(st, 1, "swim");
                bool const ok = ran && whole == kWholeMs && Kept(st, 0, "water") == 1 && Kept(st, 1, "water") == 1 && without == 0 && with == kGlyphPoints;
                std::string const value = "unendingbreath=whole=" + std::to_string(whole) + ",water=" + std::to_string(Kept(st, 0, "water")) + ",swim=" +
                                          std::to_string(without) + "/" + std::to_string(with);
                std::string const detail =
                    "Unending Breath (" + U(kBreath) + ") holds the water breathing aura for 600,000 ms and its second effect (the swim speed) holds 0 points, "
                    "20 once Glyph of Unending Breath (" + U(kGlyph) + ") is on him";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBreath = 5697;
            static constexpr uint32 kGlyph = 58079;
            static constexpr int64 kWholeMs = 600000;           ///< 5697's duration (`spell_info.py 5697`)
            static constexpr int64 kGlyphPoints = 20;           ///< 58079's one effect
            static constexpr uint32 kStepMs = 1800;
            static constexpr uint32 kEndMs = 300;
            static constexpr uint32 kGlyphStep = 1;
            static constexpr uint32 kEndStep = 2;
            static constexpr size_t kSteps = 3;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 5697: 49 fields, fnv 4f113570
                    { 5697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 82 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 58 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 58079: 26 fields, fnv b3800f72
                    { 58079, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags2", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockUnendingBreathScenarios(Runner& r)
    {
        r.Register(new WarlockUnendingBreath());
    }
}
