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
#include <vector>

/**
 * @file ScenariosWarriorSingleMindedFury.cpp
 * @brief The scenario of Single-Minded Fury's 20 percent (1939): the one-handed weapons that take it, the two-handers
 * that do not, and the modifiers of War Academy and Glyph of Slam that reach Slam's off-hand blow.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1939 `warrior-single-minded-fury`: a level 85 human warrior in no stance (his damage multipliers read
         * clean), staged as a Fury warrior with Single-Minded Fury (FuryPath() and 81099: 31 points), a one-hander in
         * each hand, and a Camel three yards ahead. In four steps, each a wait whose act reads by call:
         *  1. the staging: the talent held and the weapon in each hand fitting its requirement;
         *  2. dual wield, the talent on him: the done step of a fixed 10000 for Bloodthirst
         *     (UnitCombat::MeleeDamageBonusDone) and the damage fields of both hands (the minimum of each), then the
         *     same with the talent's aura taken off by call, each over the other in thousandths; at the step's read War
         *     Academy rank 3 (84572) and Glyph of Slam (58385) are taught by call (TeachRank);
         *  3. the modifiers of those two on Slam's off-hand blow (81101) and its Bloodsurge twin (97992), and on
         *     Bloodthirst for a control: what the spell modifiers of the damage operation make of 10000 and of the
         *     critical chance operation of 0, in thousandths and tenths of a percent;
         *  4. the talent's aura put back, then a two-hander in each hand (Titan's Grip turned on by call, the engine's
         *     penalty 49152 on him): the same reads as the second step, with and without the talent's aura.
         *
         * The client's text of Single-Minded Fury reads "When you dual-wield one-handed weapons, you deal 20%
         * additional damage and Slam hits with both weapons": 81099 holds aura 79 +20 under its weapon requirement
         * (class 2, the one-handed axes, maces, swords, fist weapons and daggers; the aura is a damage percent for
         * every spell, as the engine reads no class mask there), so a hand whose weapon does not fit it takes none: the
         * two-handers of Titan's Grip give 1.000. War Academy rank 3 (84572) holds +15 on the damage operation and
         * Glyph of Slam +5 on the critical chance operation, each on Slam's class mask, which the off-hand blows carry
         * as 50782 does.
         *
         * `singleMindedFury`: `dual=<Bloodthirst's done step with the talent over without it>/<the main hand's damage
         * field with over without>/<the off hand's>,mods=<the damage operation on 81101 in thousandths>/<the critical
         * chance operation on it in tenths>/<the same two on 97992>/<the same two on Bloodthirst>,titan=<the done step
         * ratio>/<the main hand's field ratio>/<the off hand's>/<49152 held>`, the ratios in thousandths. OK at
         * `dual=1200/1200/1200,mods=1150/50/1150/50/1000/100,titan=1000/1000/1000/1` on both trees: the 20 percent and
         * the modifiers are the engine's and the data's, no class script reads them. The control's 100 is Cruelty rank
         * 2's +10 on Bloodthirst (on the path; 1913 reads it): War Academy and Glyph of Slam reach only Slam's blows.
         */
        class WarriorSingleMindedFury : public WarriorSlamScenario
        {
        public:
            WarriorSingleMindedFury() : WarriorSlamScenario("warrior-single-minded-fury", 1939, "singleMindedFury") {}

        protected:
            bool StagesSingleMindedFury() const override { return true; }

            std::vector<uint32> SpellsLearnedLater() const override { return { kWarAcademyRank3, kGlyphOfSlam }; }

            void AfterStage(Player& p) override
            {
                m_weapons = GiveDualWield(p);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                for (uint32 k = kDual; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return SlamPrints({
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58385: 49 fields, fnv 422380f3
{ 58385, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 46917: 49 fields, fnv 473cc8b4
{ 46917, { { "eff0.present", 1 }, { "eff0.Effect", 155 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 49152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 140 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 50483 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49152: 26 fields, fnv ef79b7d4
{ 49152, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 76163433104484 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50483: 26 fields, fnv ff7b3bdd
{ 50483, { { "eff0.present", 1 }, { "eff0.Effect", 155 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 49152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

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
                    if (k == kDual)
                    {
                        // the next step's two spells, taught by call after the stage read (TeachRank)
                        reads["academy"] = TeachRank(*p, kWarAcademyRank3) ? 1 : 0;
                        reads["glyph"] = TeachRank(*p, kGlyphOfSlam) ? 1 : 0;
                        m_rec.Note("War Academy rank 3 " + U(kWarAcademyRank3) + " taught: " + std::to_string(reads["academy"]) +
                                   ", Glyph of Slam " + U(kGlyphOfSlam) + " taught: " + std::to_string(reads["glyph"]));
                    }
                    return;
                }
                switch (k)
                {
                    case kStage:
                        reads["talent"] = Holds(p, kSingleMindedFury);
                        reads["fitMain"] = HandFits(*p, BASE_ATTACK) ? 1 : 0;
                        reads["fitOff"] = HandFits(*p, OFF_ATTACK) ? 1 : 0;
                        m_rec.Note(std::string("his hands: ") + (m_weapons ? "a one-hander in each" : "not a one-hander in each") +
                                   "; Single-Minded Fury held " + std::to_string(reads["talent"]) + ", the hands fit it " +
                                   std::to_string(reads["fitMain"]) + "/" + std::to_string(reads["fitOff"]));
                        break;
                    case kDual:
                        ReadWithAndWithout(*p, *camel, reads);
                        break;
                    case kMods:
                        ReadMods(*p, kOffHit, "damageOff", "critOff", reads);
                        ReadMods(*p, kOffHitSurge, "damageSurge", "critSurge", reads);
                        ReadMods(*p, kBloodthirst, "damageBlood", "critBlood", reads);
                        break;
                    default:
                        // the talent's aura back (no penalty is on him yet, so its exclusion lets it in), then the set
                        p->CastSpell(p, kSingleMindedFury, true);
                        reads["restored"] = Holds(p, kSingleMindedFury);
                        reads["gear"] = GiveTitanGrip(*p) ? 1 : 0;
                        reads["penalty"] = Holds(p, kTitansGripPenalty);
                        ReadWithAndWithout(*p, *camel, reads);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                std::string const value =
                    "dual=" + std::to_string(Ratio(read(kDual, "doneWith"), read(kDual, "doneWithout"))) + "/" +
                    std::to_string(Ratio(read(kDual, "mainWith"), read(kDual, "mainWithout"))) + "/" +
                    std::to_string(Ratio(read(kDual, "offWith"), read(kDual, "offWithout"))) + ",mods=" + std::to_string(read(kMods, "damageOff")) + "/" +
                    std::to_string(read(kMods, "critOff")) + "/" + std::to_string(read(kMods, "damageSurge")) + "/" +
                    std::to_string(read(kMods, "critSurge")) + "/" + std::to_string(read(kMods, "damageBlood")) + "/" +
                    std::to_string(read(kMods, "critBlood")) + ",titan=" +
                    std::to_string(Ratio(read(kTitan, "doneWith"), read(kTitan, "doneWithout"))) + "/" +
                    std::to_string(Ratio(read(kTitan, "mainWith"), read(kTitan, "mainWithout"))) + "/" +
                    std::to_string(Ratio(read(kTitan, "offWith"), read(kTitan, "offWithout"))) + "/" + std::to_string(read(kTitan, "penalty"));
                bool const staged = m_weapons && read(kStage, "talent") == 1 && read(kStage, "fitMain") == 1 && read(kStage, "fitOff") == 1 &&
                                    read(kDual, "removed") == 1 && read(kDual, "academy") == 1 && read(kDual, "glyph") == 1 &&
                                    read(kTitan, "restored") == 1 && read(kTitan, "gear") == 1 && read(kTitan, "removed") == 1 &&
                                    read(kDual, "doneWithout") > 0 && read(kTitan, "doneWithout") > 0;
                if (!staged)
                {
                    return "INVALID(a gear set did not hold, Single-Minded Fury or a weapon that fits it was not his, the aura was not taken off or "
                           "put back, or War Academy or the glyph was not taught; the notes name which: " + value + ")";
                }
                bool const ok = Ratio(read(kDual, "doneWith"), read(kDual, "doneWithout")) == 1200 &&
                                Ratio(read(kDual, "mainWith"), read(kDual, "mainWithout")) == 1200 &&
                                Ratio(read(kDual, "offWith"), read(kDual, "offWithout")) == 1200 && read(kMods, "damageOff") == 1150 &&
                                read(kMods, "critOff") == 50 && read(kMods, "damageSurge") == 1150 && read(kMods, "critSurge") == 50 &&
                                read(kMods, "damageBlood") == 1000 && read(kMods, "critBlood") == 100 &&
                                Ratio(read(kTitan, "doneWith"), read(kTitan, "doneWithout")) == 1000 &&
                                Ratio(read(kTitan, "mainWith"), read(kTitan, "mainWithout")) == 1000 &&
                                Ratio(read(kTitan, "offWith"), read(kTitan, "offWithout")) == 1000 && read(kTitan, "penalty") == 1;
                std::string const detail =
                    "with a fitting one-hander in each hand Single-Minded Fury's 20 percent reaches Bloodthirst's damage and both hands' damage "
                    "fields, two-handers under Titan's Grip take none, and War Academy's 15 percent and Glyph of Slam's 5 on the critical chance "
                    "reach Slam's off-hand blows as they reach its main hand's";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kDual, kMods, kTitan,
                kSteps
            };

            /// War Academy rank 3 (an Arms tier-0 talent: +15 on the damage operation of Slam's mask), Glyph of Slam
            /// (+5 on the critical chance operation of Slam's mask), and the Bloodthirst of the control.
            static constexpr uint32 kWarAcademyRank3 = 84572;
            static constexpr uint32 kGlyphOfSlam = 58385;

            /// `top` over `bottom` in thousandths; -1 when `bottom` is not above 0.
            static int64 Ratio(int64 top, int64 bottom)
            {
                return bottom > 0 ? int64(std::lround(double(top) / double(bottom) * 1000.0)) : -1;
            }

            /// A damage field of his as a number of hundredths.
            static int64 Hundredths(float value) { return int64(std::lround(double(value) * 100.0)); }

            /// Bloodthirst's done step and the minimum damage field of each hand with the talent's aura on him
            /// (`doneWith`, `mainWith`, `offWith`), then with it taken off by call (`removed` 1 when it is gone;
            /// `doneWithout`, `mainWithout`, `offWithout`).
            void ReadWithAndWithout(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                reads["doneWith"] = DoneStepOf(p, &camel, kBloodthirst);
                reads["mainWith"] = Hundredths(p.GetFloatValue(UNIT_FIELD_MINDAMAGE));
                reads["offWith"] = Hundredths(p.GetFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE));
                p.Auras().RemoveAurasDueToSpell(kSingleMindedFury);
                reads["removed"] = Holds(&p, kSingleMindedFury) ? 0 : 1;
                reads["doneWithout"] = DoneStepOf(p, &camel, kBloodthirst);
                reads["mainWithout"] = Hundredths(p.GetFloatValue(UNIT_FIELD_MINDAMAGE));
                reads["offWithout"] = Hundredths(p.GetFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE));
                m_rec.Note("Bloodthirst's done step of " + U(kDoneDamage) + ": " + std::to_string(reads["doneWith"]) + " with the talent's aura, " +
                           std::to_string(reads["doneWithout"]) + " without; the minimum damage fields (hundredths) main " +
                           std::to_string(reads["mainWith"]) + "/" + std::to_string(reads["mainWithout"]) + ", off " +
                           std::to_string(reads["offWith"]) + "/" + std::to_string(reads["offWithout"]));
            }

            /// What his spell modifiers make of `spell`: the damage operation of 10000 as thousandths, kept in `reads`
            /// as `damageName`, and the critical chance operation of 0 as tenths of a percent, kept as `critName`.
            void ReadMods(Player& p, uint32 spell, char const* damageName, char const* critName, std::map<std::string, int64>& reads)
            {
                float damage = 10000.0f;
                float crit = 0.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, SPELLMOD_DAMAGE, damage);
                    mods->ApplySpellMod(spell, SPELLMOD_CRITICAL_CHANCE, crit);
                }
                reads[damageName] = int64(std::lround(double(damage) / 10.0));
                reads[critName] = int64(std::lround(double(crit) * 10.0));
                m_rec.Note("the spell modifiers on " + U(spell) + ": the damage operation of 10000 makes " + std::to_string(reads[damageName]) +
                           " thousandths, the critical chance operation of 0 makes " + std::to_string(reads[critName]) + " tenths");
            }

            bool m_weapons = false;             ///< the one-hander held in each hand
        };
    }

    void RegisterWarriorSingleMindedFuryScenarios(Runner& r)
    {
        r.Register(new WarriorSingleMindedFury());
    }
}
