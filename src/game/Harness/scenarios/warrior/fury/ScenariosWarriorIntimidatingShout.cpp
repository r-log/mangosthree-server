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

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorIntimidatingShout.cpp
 * @brief The scenario of Intimidating Shout and its glyph (1860): the main target cowers, up to five others flee, and with
 * the glyph every target cowers.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Intimidating Shout (5246), its cower (20511), Glyph of Intimidating Shout (63327) and Precision
        /// (13843), as prints.py writes them from the client data; the base prints (the stances, Defensive State, Victorious
        /// State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& IntimidatingShoutPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 5246: 72 fields, fnv a314866f
{ 5246, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 20511 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 31 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 14 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
// 20511: 26 fields, fnv 67da24d9
{ 20511, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63327: 26 fields, fnv 3154dacb
{ 63327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13843: 49 fields, fnv c66a1548
{ 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1860 `warrior-intimidating-shout`: a level 85 human warrior in Battle Stance, taught Intimidating Shout (5246), with
         * Precision (13843) on him so that the fear cannot miss, and seven Camels within eight yards of him: A three yards ahead
         * (the cast's target) and six more, each between three and six yards from him. Steps:
         *  1. the places of the seven read; the shout at A, his rage set first and its cooldown taken off him by call: which
         *     Camels hold the cower (20511, a stun) and which a fear, read at the cast;
         *  2. the cower and the fear taken off the seven and each put back at its place (Unit::NearTeleportTo: the fear sent the
         *     fleeing ones off, and the shout reaches only the units within 8 yards); a wait step of its own, so that the Camels
         *     (silenced: none holds a victim) reach home and leave evade before the next shout lands;
         *  3. Glyph of Intimidating Shout (63327) put on him by call, a Camel other than A selected by him (so that a shout
         *     reading his selection and not the cast's target would miss A), the shout at A again, the same reads. A feared unit
         *     runs on the harness's seeded random numbers: no place it reaches is judged.
         * The client's text of 5246 is "causes the targeted enemy to cower in fear, and up to 5 additional enemies within 8
         * yards to flee" and, with the glyph (63327), "causes the targeted enemy, and up to 5 additional enemies within 8 yards,
         * to cower in fear" (patch 4.0.3a; the retail 4.3.4 text).
         *
         * `intimidatingShout`: `plain=A <cowers>/<flees>,six <cowering>/<fleeing>;glyph=A <cowers>/<flees>,six <cowering>/<fleeing>`.
         * OK at `plain=A 1/0,six 0/5;glyph=A 1/0,six 5/0`. The master puts A in the fear too and lets the cast's target take one of
         * the five places, and the glyph changes nothing: `plain=A 1/1,six 0/4;glyph=A 1/1,six 0/4` (BUG). A shout that read his
         * selection (the second Camel) and not the cast's target would let that Camel flee: `glyph=A 1/0,six 4/1` (BUG).
         */
        class WarriorIntimidatingShout : public WarriorProofScenario
        {
        public:
            WarriorIntimidatingShout() : WarriorProofScenario("warrior-intimidating-shout", 1860, "intimidatingShout") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kIntimidatingShout }; }

            /// Six Camels around the warrior, each within eight yards of him (A stands three yards ahead of him; the offsets are
            /// from A): at (-3, 0), (0, 5), (0, -5), (4, 4), (4, -4) and (6, 0) of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(-6.0f, 0.0f), std::make_pair(-3.0f, 5.0f), std::make_pair(-3.0f, -5.0f),
                         std::make_pair(1.0f, 4.0f), std::make_pair(1.0f, -4.0f), std::make_pair(3.0f, 0.0f) };
            }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                PutAura(&p, kPrecision, &p);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kPrep] = Wait(kShortMs);
                steps[kPlain] = Wait(kStepMs);
                steps[kReset] = Wait(kStepMs);
                steps[kGlyph] = Wait(kStepMs);
                steps[kEnd] = Wait(kShortMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return IntimidatingShoutPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kPrep)
                {
                    int64 within = 0;
                    for (size_t i = 0; i < st.targets.size(); ++i)
                    {
                        Creature* unit = Get(st.targets[i]);
                        within += unit && p->Where().DistanceTo(unit->Where()) <= kRadius ? 1 : 0;
                    }
                    m_places.clear();
                    for (size_t i = 0; i < st.targets.size(); ++i)
                    {
                        Creature* unit = Get(st.targets[i]);
                        m_places.push_back(unit ? std::make_pair(unit->Where().X(), unit->Where().Y()) : std::make_pair(0.0f, 0.0f));
                    }
                    reads["within"] = within;
                    reads["camels"] = int64(st.targets.size());
                    reads["stance"] = p->GetShapeshiftForm() == FORM_BATTLESTANCE ? 1 : 0;
                    m_rec.Note(std::to_string(within) + " of " + std::to_string(st.targets.size()) + " Camels within " + std::to_string(int(kRadius)) +
                               " yards of him");
                    return;
                }
                if (k == kReset)
                {
                    for (size_t i = 0; i < st.targets.size(); ++i)
                    {
                        if (Creature* unit = Get(st.targets[i]))
                        {
                            unit->Auras().RemoveAurasDueToSpell(kIntimidatingShout);
                            unit->Auras().RemoveAurasDueToSpell(kCower);
                            if (i < m_places.size())
                            {
                                unit->NearTeleportTo(m_places[i].first, m_places[i].second, Ground(m_places[i].first, m_places[i].second, P0.z),
                                                     unit->Where().Facing());
                            }
                        }
                    }
                    m_rec.Note("the cower and the fear taken off the seven by call and each put back at its place");
                    return;
                }
                if (k == kGlyph)
                {
                    PutAura(p, kGlyphOfIntimidatingShout, p);
                    reads["glyph"] = Holds(p, kGlyphOfIntimidatingShout);
                    m_rec.Note("Glyph of Intimidating Shout put on him by call: " + U(uint32(reads["glyph"])));
                    // his selection is a Camel other than A: the shout's target is the cast's, not the selection
                    if (st.targets.size() > 1)
                    {
                        p->SetSelectionGuid(st.targets[1]);
                    }
                }
                if (k == kPlain || k == kGlyph)
                {
                    p->Casting().RemoveSpellCooldown(kIntimidatingShout, true);
                    SetRage(*p, 1000);
                    reads["cast"] = int64(CastAsHandler(p, kIntimidatingShout, camel, uint8(k + 1)));
                    int64 cowering = 0;
                    int64 fleeing = 0;
                    for (size_t i = 1; i < st.targets.size(); ++i)
                    {
                        Creature* unit = Get(st.targets[i]);
                        cowering += Cowers(unit);
                        fleeing += Flees(unit);
                    }
                    reads["aCowers"] = Cowers(camel);
                    reads["aFlees"] = Flees(camel);
                    reads["sixCower"] = cowering;
                    reads["sixFlee"] = fleeing;
                    m_rec.Note("his shout at A: cast " + std::to_string(reads["cast"]) + "; A cowers " + std::to_string(reads["aCowers"]) +
                               ", flees " + std::to_string(reads["aFlees"]) + "; of the six " + std::to_string(cowering) + " cower, " +
                               std::to_string(fleeing) + " flee");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string const line = "plain=" + Word(st, kPlain) + ";glyph=" + Word(st, kGlyph);
                bool const staged = Kept(st, kPrep, "stance") == 1 && Kept(st, kPrep, "camels") == 7 && Kept(st, kPrep, "within") == 7 &&
                                    Kept(st, kGlyph, "glyph") == 1 && Kept(st, kPlain, "cast") == int64(kIntimidatingShout) &&
                                    Kept(st, kGlyph, "cast") == int64(kIntimidatingShout);
                if (!staged)
                {
                    return "INVALID(the seven Camels, the glyph or the casts were not staged as the scenario needs them: " + line + ")";
                }
                bool const ok = line == "plain=A 1/0,six 0/5;glyph=A 1/0,six 5/0";
                std::string const detail =
                    "Intimidating Shout (5246) makes the cast's target cower (20511, a stun) and sends up to five other enemies "
                    "within 8 yards fleeing; with Glyph of Intimidating Shout (63327) the target and up to five more all cower and none flees; "
                    "the master puts the target in the fear too and the glyph changes nothing";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPrep, kPlain, kReset, kGlyph, kEnd,
                kSteps
            };

            static constexpr uint32 kIntimidatingShout = 5246;
            static constexpr uint32 kCower = 20511;
            static constexpr uint32 kGlyphOfIntimidatingShout = 63327;
            static constexpr uint32 kPrecision = 13843;
            static constexpr float kRadius = 8.0f;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            std::vector<std::pair<float, float> > m_places;     ///< where each Camel stands (x, y), read at the first step

            /// 1 when `unit` holds the cower, else 0.
            static int64 Cowers(Unit const* unit)
            {
                return unit && unit->Auras().HasAura(kCower) ? 1 : 0;
            }

            /// 1 when `unit` is under a fear, else 0.
            static int64 Flees(Unit const* unit)
            {
                return unit && unit->Auras().HasAuraType(SPELL_AURA_MOD_FEAR) ? 1 : 0;
            }

            /// Step k's reads as the line prints them: `A <cowers>/<flees>,six <cowering>/<fleeing>`.
            static std::string Word(St const& st, uint32 k)
            {
                return "A " + std::to_string(Kept(st, k, "aCowers")) + "/" + std::to_string(Kept(st, k, "aFlees")) + ",six " +
                       std::to_string(Kept(st, k, "sixCower")) + "/" + std::to_string(Kept(st, k, "sixFlee"));
            }
        };
    }

    void RegisterWarriorIntimidatingShoutScenarios(Runner& r)
    {
        r.Register(new WarriorIntimidatingShout());
    }
}
