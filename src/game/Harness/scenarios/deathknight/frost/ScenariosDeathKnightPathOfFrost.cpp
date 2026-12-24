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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightPathOfFrost.cpp
 * @brief Path of Frost (2273): the glyph's safe fall, held with Path of Frost and gone when damage ends it.
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints of Path of Frost, the glyph and the safe fall, as prints.py writes them from client data.
        std::vector<SpellPrint> const& PathOfFrostPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 3714: 72 fields, fnv 2b1d6b4f
{ 3714, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 104 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 27 }, { "eff0.EffectRadiusIndex_1", 27 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 250 }, { "eff1.EffectBasePoints", 60068 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 93061 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 59307: 26 fields, fnv b8b88a37
{ 59307, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93061: 26 fields, fnv 28addd82
{ 93061, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 144 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S2273 `deathknight-path-of-frost`: a level 85 human death knight with a Camel three yards ahead. Path of
         * Frost (3714) is cast without and then with the Glyph of Path of Frost (59307), each a triggered self-cast;
         * then the Camel's swing strikes him, its hit forced; then Path of Frost is cast again with the glyph and taken
         * off by call.
         *
         * `plain=<93061 held without the glyph>,glyph=<93061 held with it>,after=<93061 held after the swing>,
         * removed=<93061 held after the removal>`. OK at `plain=no,glyph=yes,after=no,removed=no`, Path of Frost held
         * beside the safe fall after each cast and gone after the swing.
         */
        class DeathKnightPathOfFrost : public DeathKnightProofScenario
        {
        public:
            DeathKnightPathOfFrost() : DeathKnightProofScenario("deathknight-path-of-frost", 2273, "pathOfFrost") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kPath }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(2000, 1000), WaitRead(2000, 1000), Swing(),
                         WaitRead(2000, 1000) };
            }

            std::vector<SpellPrint> Prints() const override { return DeathKnightPrints(PathOfFrostPrints()); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    st.seen[k].reads["fall"] = Holds(p, kSafeFall);
                    st.seen[k].reads["path"] = Holds(p, kPath);
                    if (k == 1)
                    {
                        DropForced();
                        CamelDamage(*camel, kSwingDamage);
                        Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    }
                    return;
                }
                if (k == 2)
                {
                    return;
                }
                if (k == 3)
                {
                    ReadyCast(*p, kPath);
                    p->CastSpell(p, kPath, true);
                    st.seen[k].reads["held"] = Holds(p, kSafeFall);
                    p->Auras().RemoveAurasDueToSpell(kPath);
                    m_rec.Note("Path of Frost cast with the glyph and taken off by call");
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kPath);
                if (k == 1)
                {
                    PutAura(p, kGlyph, p);
                }
                ReadyCast(*p, kPath);
                p->CastSpell(p, kPath, true);
                m_rec.Note("Path of Frost cast " + std::string(k == 1 ? "with" : "without") + " the glyph");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "path") != 1 || Kept(st, 1, "path") != 1)
                {
                    return "BUG(a step did not run or Path of Frost was not on him)";
                }
                bool const plain = Kept(st, 0, "fall") == 1;
                bool const glyph = Kept(st, 1, "fall") == 1;
                bool const after = Kept(st, 2, "fall") == 1;
                bool const ended = Kept(st, 2, "path") == 0;
                bool const held = Kept(st, 3, "held") == 1;
                bool const removed = Kept(st, 3, "fall") == 1;
                std::string const value = "plain=" + std::string(Word(plain)) + ",glyph=" + Word(glyph) + ",after=" +
                                          Word(after) + ",removed=" + Word(removed);
                bool const ok = !plain && glyph && !after && ended && held && !removed;
                std::string const detail = "with its glyph Path of Frost holds the safe fall, which goes when damage "
                                           "or a removal ends Path of Frost";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kPath = 3714;
            static constexpr uint32 kGlyph = 59307;
            static constexpr uint32 kSafeFall = 93061;
            static constexpr uint32 kSwingDamage = 1000;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterDeathKnightPathOfFrostScenarios(Runner& r)
    {
        r.Register(new DeathKnightPathOfFrost());
    }
}
