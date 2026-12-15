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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <cmath>
#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRevenge.cpp
 * @brief The scenario of Revenge (1978): what opens it, its damage at two attack powers, its glyph, Improved Revenge's
 * second target in both ranks, its cost and its cooldown.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Revenge (6572), Improved Revenge's two ranks (12797, 12799) and Glyph of Revenge
        /// (58364), as prints.py writes them from the client data; the Protection tree's own spells come from
        /// ProtectionPrints.
        std::vector<SpellPrint> const& RevengePrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPrints(
            {
// 6572: 26 fields, fnv 34f81a20
{ 6572, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12797: 72 fields, fnv ce65f49b
{ 12797, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1024 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 20 }, { "eff2.EffectSpellClassMask.Flags", 1024 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 12799: 49 fields, fnv bad7e868
{ 12799, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1024 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58364: 49 fields, fnv 2531047a
{ 58364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1978 `warrior-revenge`: a level 85 human warrior in Defensive Stance, staged as a Protection warrior
         * (ProtectionPath(): Improved Revenge rank 2, 12799, a talent of its fourth tier: +60% damage and two more
         * targets, no cut on them), his one-hander and shield in his hands, and two Camels of level 85 with their armor
         * taken to 0: the first three yards ahead of him, the second three yards beside it (inside Revenge's 5 yards).
         * Four pairs of steps, each pair the Camel's white swing at him forced to an avoidance (the defence state
         * Revenge needs is read in the same step and Revenge is cast in the next, as the state is set on the next
         * update) and
         * his Revenge (6572) at the first Camel, made by call (him and the Camels held in combat, its cooldown and the
         * global cooldown off, his rage full, plain hits forced for every target, his Vengeance taken off first so that
         * his attack power is the staged one):
         *  1. a dodge, then Revenge at his attack power as staged; its cooldown stored and the rage it spent read;
         *  2. a parry, then Revenge with 4000 more attack power added as an item's stat adds it;
         *  3. a block (no critical block), then Revenge with Glyph of Revenge (58364) put on him by call, he the
         *     caster;
         *  4. a dodge, then Revenge with the glyph taken off, Improved Revenge rank 2's aura taken off and rank 1's
         *     (12797) put on him by call, he the caster.
         * Each hit is placed by `amount / factor - 0.31 x attack power` inside the data's range 1618 to 1978 (Revenge's
         * scaling: 1.598 at level 85 with variance 0.2, 1798 plus or minus 180; the attack power share is the spell's
         * BonusCoefficient 0.31): the factor is 1.60 for rank 2 (+60%), 1.76 with the glyph (+10% more) and, for
         * rank 1, 1.30 (+30%) on the first target and 0.65 (the second target's -50% on top) on the second.
         *
         * `revenge`: `open=<the casts that landed after a dodge, a parry, a block and a dodge>,band=<ok or off for step
         * 1's first target>/<step 2's>,glyph=<ok or off>,second=<ok or off: step 1's second target at the full factor>,
         * rank1=<ok or off: step 4's first target>/<its second>,rage=<spent in tenths>,cd=<the stored cooldown in
         * ms>`. OK at `open=1/1/1/1,band=ok/ok,glyph=ok,second=ok,rank1=ok/ok,rage=50,cd=5000` on both trees (Revenge's
         * cost 50 and its 5000 ms cooldown are the client data's).
         */
        class WarriorRevenge : public WarriorStrikeScenario
        {
        public:
            WarriorRevenge() : WarriorStrikeScenario("warrior-revenge", 1978, "revenge") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; taught at creation, listed so that a stage change cannot lose it) and Revenge
            std::vector<uint32> KitSpells() const override { return { kBlockSpell, kRevenge }; }

            // the second Camel three yards to the side of the first: inside Revenge's 5 yards
            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(1); }

            bool TakesDamage() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_stance = EnterStance(p, kDefensiveStance);
                SetRage(p, 0);
                m_healthOk = StageMaxHealth(p, kHealth) == kHealth;
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") +
                           ", Defensive Stance " + (m_stance ? "entered" : "not entered"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kPrepMs));
                for (uint32 k = kAvoidFirst; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kGapMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return RevengePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || k == kPrepStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* const second = Get(st.targets[1]);
                if (!second)
                {
                    return;
                }
                if (IsAvoidStep(k))
                {
                    Combat::ForcedOutcome const outcome = AvoidOf(k);
                    p->ClearAllReactives();
                    DropForced();
                    if (outcome == Combat::ForcedOutcome::Block)
                    {
                        ForceCriticalBlock(*camel, false);
                    }
                    CamelSwing const swing = CamelSwingsAt(*camel, *p, outcome, m_rec);
                    reads["answered"] = swing.answered ? 1 : 0;
                    reads["state"] = p->HasAuraState(AURA_STATE_DEFENSE) ? 1 : 0;
                    m_rec.Note(std::string("the Camel's swing forced to ") + ForcedName(outcome) + ": " +
                               (swing.answered ? "answered" : "not answered") + ", his defence state " +
                               std::to_string(reads["state"]));
                    DropForced();
                    return;
                }
                p->RemoveAurasDueToSpell(kVengeanceBuff);
                if (k == kSecondCast)
                {
                    AddAttackPower(*p, kAddedAttackPower);
                }
                else if (k == kGlyphCast)
                {
                    PutAura(p, kGlyph, p);
                }
                else if (k == kRankOneCast)
                {
                    p->RemoveAurasDueToSpell(kGlyph);
                    p->RemoveAurasDueToSpell(kImprovedRankTwo);
                    PutAura(p, kImprovedRankOne, p);
                    m_rec.Note("the glyph taken off, Improved Revenge rank 2 taken off and rank 1 put on him by call: " +
                               HolderOf(p, kImprovedRankOne));
                }
                for (Creature* unit : { camel, second })
                {
                    HoldInCombat(*p, *unit);
                    unit->SetMaxHealth(kCamelHealth);
                    unit->SetHealth(kCamelHealth);
                    NoArmor(*unit);
                }
                ReadyAgain(*p, kRevenge);
                SetRage(*p, kRage);
                DropForcedProcs();
                ForceCleanHits(*p, kHitSets);
                reads["ap"] = int64(std::llround(p->GetTotalAttackPowerValue(BASE_ATTACK)));
                reads["rageBefore"] = int64(p->GetPower(POWER_RAGE));
                time_t const before = time(NULL);
                reads["cast"] = int64(CastAsHandler(p, kRevenge, camel, uint8(k + 1)));
                time_t const after = time(NULL);
                p->AttackStop();
                reads["rageAfter"] = int64(p->GetPower(POWER_RAGE));
                reads["cooldown"] = StoredMs(*p, kRevenge, before, after, kCooldownSeconds);
                DropForced();
                m_rec.Note("his Revenge at the Camel: attack power " + std::to_string(reads["ap"]) + ", cast " +
                           std::to_string(reads["cast"]) + ", rage " + std::to_string(reads["rageBefore"]) + " before and " +
                           std::to_string(reads["rageAfter"]) + " after, cooldown stored " + std::to_string(reads["cooldown"]) +
                           " ms");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string open;
                bool staged = m_shield && m_stance && m_healthOk;
                for (uint32 pair = 0; pair < kPairs; ++pair)
                {
                    uint32 const avoid = kAvoidFirst + 2 * pair;
                    uint32 const cast = avoid + 1;
                    bool const landed = Kept(st, avoid, "answered") == 1 && Kept(st, avoid, "state") == 1 &&
                                        Kept(st, cast, "cast") == int64(kRevenge) && CastFailedResult(cast, kRevenge) < 0 &&
                                        AmountsIn(cast, kRevenge).size() >= 2;
                    open += (pair ? "/" : "") + std::string(landed ? "1" : "0");
                    staged = staged && landed;
                }
                std::vector<int64> const first = AmountsIn(kAvoidFirst + 1, kRevenge);
                std::vector<int64> const again = AmountsIn(kAvoidFirst + 3, kRevenge);
                std::vector<int64> const glyph = AmountsIn(kAvoidFirst + 5, kRevenge);
                std::vector<int64> const rank = AmountsIn(kAvoidFirst + 7, kRevenge);
                if (!staged)
                {
                    return "open=" + open + "(INVALID: his staging, an avoidance or a Revenge did not hold as the scenario needs "
                           "it; the notes name each read)";
                }
                bool const bandOne = Inside(first, 0, kRankTwo, Kept(st, kAvoidFirst + 1, "ap"));
                bool const bandTwo = Inside(again, 0, kRankTwo, Kept(st, kAvoidFirst + 3, "ap"));
                bool const glyphOk = Inside(glyph, 0, kRankTwo * kGlyphFactor, Kept(st, kAvoidFirst + 5, "ap"));
                bool const secondOk = Inside(first, 1, kRankTwo, Kept(st, kAvoidFirst + 1, "ap"));
                bool const rankFirst = Inside(rank, 0, kRankOne, Kept(st, kAvoidFirst + 7, "ap"));
                bool const rankSecond = Inside(rank, 1, kRankOne * kPastFirst, Kept(st, kAvoidFirst + 7, "ap"));
                int64 const spent = Kept(st, kAvoidFirst + 1, "rageBefore") - Kept(st, kAvoidFirst + 1, "rageAfter");
                int64 const cooldown = Kept(st, kAvoidFirst + 1, "cooldown");
                std::string const value = "open=" + open + ",band=" + Word(bandOne) + "/" + Word(bandTwo) + ",glyph=" +
                                          Word(glyphOk) + ",second=" + Word(secondOk) + ",rank1=" + Word(rankFirst) + "/" +
                                          Word(rankSecond) + ",rage=" + std::to_string(spent) + ",cd=" +
                                          std::to_string(cooldown);
                bool const ok = bandOne && bandTwo && glyphOk && secondOk && rankFirst && rankSecond && spent == kCost &&
                                cooldown == kCooldownSeconds * 1000;
                std::string const detail =
                    "a dodge, a parry and a block each open Revenge (6572); its damage is its scaling 1618 to 1978 (1.598 and the "
                    "variance 0.2) and 0.31 of his attack power (read at " + std::to_string(Kept(st, kAvoidFirst + 1, "ap")) +
                    " and " + std::to_string(Kept(st, kAvoidFirst + 3, "ap")) + "), times 1.60 with Improved Revenge rank 2 "
                    "(1.10 more with Glyph of Revenge), the second Camel within 5 yards taking the full hit; rank 1 makes it "
                    "1.30 and the second target's half; it costs 50 and its cooldown is 5000 ms";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order: the prep, then four pairs of an avoidance and a Revenge.
            enum : uint32
            {
                kPrepStep, kAvoidFirst,
                kSecondCast = kAvoidFirst + 3, kGlyphCast = kAvoidFirst + 5, kRankOneCast = kAvoidFirst + 7,
                kSteps = kAvoidFirst + 8
            };

            static constexpr uint32 kPairs = 4;

            /// Whether step k is an avoidance (the first of a pair).
            static bool IsAvoidStep(uint32 k) { return k >= kAvoidFirst && (k - kAvoidFirst) % 2 == 0; }

            /// The outcome of the Camel's swing in the avoidance step k: a dodge, a parry, a block, a dodge.
            static Combat::ForcedOutcome AvoidOf(uint32 k)
            {
                switch ((k - kAvoidFirst) / 2)
                {
                    case 1:
                        return Combat::ForcedOutcome::Parry;
                    case 2:
                        return Combat::ForcedOutcome::Block;
                    default:
                        return Combat::ForcedOutcome::Dodge;
                }
            }

            static char const* Word(bool inside) { return inside ? "ok" : "off"; }

            /// Whether the hit `index` of `amounts` lies inside the range: `amount / factor - 0.31 x attackPower`
            /// between 1618 and 1978, less two for the truncations of the share and of the factors and plus one for the
            /// share's float product.
            static bool Inside(std::vector<int64> const& amounts, size_t index, double factor, int64 attackPower)
            {
                if (index >= amounts.size() || amounts[index] <= 0)
                {
                    return false;
                }
                double const excess = double(amounts[index]) / factor - kAttackPowerShare * double(attackPower);
                return excess >= kRangeLow - kTruncation && excess <= kRangeHigh + kFloatSlack;
            }

            /// The stored cooldown of `spell` in milliseconds, from the entry's end and the clock read before and after
            /// the cast (a cast takes no second): `wantSeconds` seconds when the whole cooldown fits both, else the
            /// longer of the two; -1 for none. No wall-clock value is kept or printed.
            static int64 StoredMs(Player& p, uint32 spell, time_t before, time_t after, int64 wantSeconds)
            {
                auto const& stored = p.GetSpellCooldownMgr().GetSpellCooldownMap();
                auto const entry = stored.find(spell);
                if (entry == stored.end())
                {
                    return -1;
                }
                int64 const upTo = int64(entry->second.end) - int64(before);
                int64 const from = int64(entry->second.end) - int64(after);
                return (from <= wantSeconds && wantSeconds <= upTo) ? wantSeconds * 1000 : upTo * 1000;
            }

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kRevenge = 6572;                ///< 50 power, category 65, 5000 ms
            static constexpr uint32 kImprovedRankOne = 12797;       ///< +30% damage, +2 targets, the second's -50%
            static constexpr uint32 kImprovedRankTwo = 12799;       ///< +60% damage, +2 targets
            static constexpr uint32 kGlyph = 58364;                 ///< Glyph of Revenge: +10% on its damage operation
            static constexpr uint32 kVengeanceBuff = 76691;
            static constexpr double kRankTwo = 1.60;
            static constexpr double kRankOne = 1.30;
            static constexpr double kPastFirst = 0.50;              ///< 12797's operation 20: -50 on the second target
            static constexpr double kGlyphFactor = 1.10;
            static constexpr double kAttackPowerShare = 0.31;       ///< Revenge's Spell.BonusCoefficient
            static constexpr double kRangeLow = 1618.0;             ///< 1798 less 180: 1.598 times the level 85 scaling
            static constexpr double kRangeHigh = 1978.0;            ///< 1798 plus 180 (variance 0.2, half each way)
            static constexpr double kTruncation = 2.0;
            static constexpr double kFloatSlack = 1.0;
            static constexpr int64 kCost = 50;                      ///< Revenge's power cost, in the engine's tenths
            static constexpr int64 kCooldownSeconds = 5;
            static constexpr int32 kAddedAttackPower = 4000;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kHealth = 1000000;
            static constexpr uint32 kRage = 1000;
            static constexpr uint32 kHitSets = 6;
            static constexpr uint32 kPrepMs = 500;
            static constexpr uint32 kGapMs = 1500;

            bool m_shield = false;
            bool m_stance = false;
            bool m_healthOk = false;
        };
    }

    void RegisterWarriorRevengeScenarios(Runner& r)
    {
        r.Register(new WarriorRevenge());
    }
}
