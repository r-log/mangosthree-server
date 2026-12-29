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
#include "data/dbc/DBCStores.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorDeathWish.cpp
 * @brief The scenario of Death Wish and its glyph (1922): the cast's cost, cooldown, duration and amounts.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprint of Glyph of Death Wish (94374), as prints.py writes it from the client data, besides the
        /// Fury path's (FuryPathPrints), which holds Death Wish (12292) and Intensify Rage (46909).
        std::vector<SpellPrint> const& DeathWishPrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 94374: 26 fields, fnv 83ce4811
{ 94374, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 1048576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1922 `warrior-death-wish`: a level 85 human warrior in Defensive Stance, staged as a Fury warrior
         * (FuryPath()), with the warrior's Mastery passive (86479) in his kit so that his mastery is 2.00 (8 - 6, at no
         * rating), and a Camel three yards ahead, held in combat. Death Wish (12292, taught with the path) is cast by
         * him through the cast handler, twice: with rage 100 (1000 tenths) and its cooldown and the global cooldown
         * off, the Camel's hit read through his damage-taken step on a fixed 10000 (UnitCombat::MeleeDamageBonusTaken,
         * a white swing's) before the cast and after it, and then the same with Glyph of Death Wish (94374) put on him
         * by call, he its caster (a glyph's aura, with Death Wish taken off first). Each cast reads, in the act:
         *  - the rage spent (the data's cost of 100 tenths, read from his rage before and after the cast);
         *  - the holder's duration (30000 ms) and the global cooldown after the cast (0: the data's global cooldown is
         *    0);
         *  - effect 0's amount (aura 79, physical damage done: 20, raised by the mastery's 2.00 points to 22: the
         *    mastery's modifier is 5.6 a point on the effect's integer, 11.2 percent, the fraction dropped) and effect
         *    2's (aura 87, all damage taken: 5; the glyph's modifier, op 23 on Death Wish's mask, takes 5 off it);
         *  - the damage-taken step after the cast over the step before it, in thousandths (1.05 with Death Wish);
         *  - the cooldown stored, in ms: the data's 180000 less Intensify Rage rank 2's 20 percent (46909, op 11 on
         *    Death Wish's mask, on the path), 144000.
         *
         * `deathWish`: `cast=<rage spent>/<duration>/<global cooldown>/<effect 0>/<effect 2>/<taken x1000>/<cooldown>,
         * glyph=<the same with the glyph>`. OK at
         * `cast=100/30000/0/22/5/1050/144000,glyph=100/30000/0/22/0/1000/144000` on both trees (T3.5: the glyph takes
         * the damage he takes off, the amount of effect 2 and the step ratio); the stored cooldown is read from the
         * stored entry's end and the clock before and after the cast, never printed as a clock value.
         */
        class WarriorDeathWish : public WarriorEnrageScenario
        {
        public:
            WarriorDeathWish() : WarriorEnrageScenario("warrior-death-wish", 1922, "deathWish") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kMasteryPassive }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kDefensiveStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                steps[kCast] = Wait(kStepMs);
                steps[kGlyph] = Wait(kStepMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return DeathWishPrints(); }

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
                if (k == kStage)
                {
                    reads["stance"] = int64(p->GetShapeshiftForm());
                    reads["mastery"] = MasteryHundredths(*p);
                    m_rec.Note("his stance " + StanceName(p->GetShapeshiftForm()) + ", his mastery " + MasteryText(*p) + ", his health " + U(p->GetHealth()));
                    return;
                }
                if (k == kGlyph)
                {
                    PutAura(p, kGlyphOfDeathWish, p);
                    reads["glyph"] = Holds(p, kGlyphOfDeathWish);
                    m_rec.Note("Glyph of Death Wish " + U(kGlyphOfDeathWish) + " put on him by call, he its caster: " + HolderOf(p, kGlyphOfDeathWish));
                }
                ReadCast(*p, *camel, k, reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string const cast = Line(st, kCast);
                std::string const glyph = Line(st, kGlyph);
                std::string const value = "cast=" + cast + ",glyph=" + glyph;
                bool const staged = Kept(st, kStage, "stance") == int64(FORM_DEFENSIVESTANCE) && Kept(st, kStage, "mastery") == kMastery &&
                                    Kept(st, kGlyph, "glyph") == 1 && Kept(st, kCast, "held") == 1 && Kept(st, kGlyph, "held") == 1 &&
                                    CastFailedResult(kCast, kDeathWish) < 0 && CastFailedResult(kGlyph, kDeathWish) < 0;
                if (!staged)
                {
                    return "INVALID(he was not in Defensive Stance with mastery 2.00, the glyph was not put on him, or a Death Wish cast was refused: " + value + ")";
                }
                bool const ok = cast == "100/30000/0/22/5/1050/144000" && glyph == "100/30000/0/22/0/1000/144000";
                std::string const detail =
                    "Death Wish (12292) costs 100 tenths of rage, starts no global cooldown, lasts 30000 ms, raises his physical damage by 20 plus the mastery's "
                    "2 points (22) and the damage he takes by 5 (a step of 10000 reads 1.05 times), and starts a cooldown of 180000 ms less Intensify Rage's "
                    "20 percent; with Glyph of Death Wish the damage taken is not raised (effect 2 holds 0, the step reads 1.00)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kCast, kGlyph,
                kSteps
            };

            static constexpr uint32 kMasteryPassive = 86479;        ///< the warrior's Mastery: aura 318 bp 8
            /// Aura 107, op 23 (effect 3), -5, on Death Wish's mask.
            static constexpr uint32 kGlyphOfDeathWish = 94374;
            static constexpr int64 kMastery = 200;                  ///< 8 - 6, in hundredths
            static constexpr int64 kCooldownSeconds = 144;          ///< 180 s less Intensify Rage rank 2's 20 percent

            /// The seven values step k read, as the line prints them.
            static std::string Line(St const& st, uint32 k)
            {
                static char const* const names[] = { "rage", "ms", "gcd", "effect0", "effect2", "taken", "cooldown" };
                std::string text;
                for (char const* name : names)
                {
                    text += (text.empty() ? "" : "/") + std::to_string(Kept(st, k, name));
                }
                return text;
            }

            /// His damage-taken step on a fixed 10000 for a white swing of the Camel's: the done side's counterpart
            /// (UnitCombat::MeleeDamageBonusTaken), which Death Wish's third effect (aura 87) raises.
            static int64 TakenStepOf(Player& p, Creature& camel)
            {
                return int64(p.Combat().MeleeDamageBonusTaken(&camel, kDoneDamage, BASE_ATTACK, NULL, DIRECT_DAMAGE));
            }

            /// Death Wish cast as the client casts it (held in combat, rage 100 tenths over the cost, the cooldown and
            /// the global cooldown off first), the values read in the same act: nothing runs between the cast and the
            /// reads.
            void ReadCast(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kDeathWish);
                p.Auras().RemoveAurasDueToSpell(kDeathWish);
                HoldInCombat(p, camel);
                ReadyAgain(p, kDeathWish);
                SetRage(p, kRageBefore);
                int64 const stepBefore = TakenStepOf(p, camel);
                int64 const before = WorldClock::NowUnixMs();
                CastAsHandler(&p, kDeathWish, &p, uint8(k + 1));
                int64 const after = WorldClock::NowUnixMs();
                reads["held"] = Holds(&p, kDeathWish);
                reads["rage"] = int64(kRageBefore) - int64(p.GetPower(POWER_RAGE));
                reads["ms"] = HolderMsOf(&p, kDeathWish);
                reads["gcd"] = info ? int64(p.GetGlobalCooldownMgr().GetGlobalCooldown(info)) : -1;
                reads["effect0"] = FirstAmountOf(&p, kDeathWish);
                Aura const* taken = p.Auras().GetAura(kDeathWish, EFFECT_INDEX_2);
                reads["effect2"] = taken ? int64(taken->GetModifier()->m_amount) : -1;
                int64 const stepAfter = TakenStepOf(p, camel);
                reads["taken"] = stepBefore > 0 ? std::lround(double(stepAfter) * 1000.0 / double(stepBefore)) : -1;
                reads["cooldown"] = StoredCooldownMsOf(p, kDeathWish, before, after, kCooldownSeconds);
                m_rec.Note("Death Wish cast in " + StanceName(p.GetShapeshiftForm()) + ": " + HolderOf(&p, kDeathWish) + ", rage spent " + std::to_string(reads["rage"]) +
                           " tenths, global cooldown " + std::to_string(reads["gcd"]) + " ms, effect 0 " + std::to_string(reads["effect0"]) + ", effect 2 " +
                           std::to_string(reads["effect2"]) + ", the damage-taken step on " + U(kDoneDamage) + " " + std::to_string(stepBefore) + " before and " +
                           std::to_string(stepAfter) + " after");
            }

            static constexpr uint32 kRageBefore = 1000;             ///< his rage before a cast: the most
        };
    }

    void RegisterWarriorDeathWishScenarios(Runner& r)
    {
        r.Register(new WarriorDeathWish());
    }
}
