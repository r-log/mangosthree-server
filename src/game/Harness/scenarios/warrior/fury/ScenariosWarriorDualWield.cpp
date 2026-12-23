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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorDualWield.cpp
 * @brief The scenario of Dual Wield Specialization and Precision (1916): how the Fury tree teaches dual wield, the off
 * hand's share of damage, the bonus the main hand does not get, Precision's reach and the misses and the rage of a
 * dual-wielding warrior.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Heroic Strike (78), the special attack the done step and the miss chance are read for,
        /// as prints.py writes them from the client data, besides the Fury path's (FuryPathPrints): Dual Wield
        /// Specialization (23588) and Precision (29592) come with the primary tree's.
        std::vector<SpellPrint> const& DualWieldPrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1916 `warrior-dual-wield`: a level 85 human warrior in no stance (his damage multipliers read clean), staged
         * as a Fury warrior (FuryPath(): the primary tree is Fury and teaches Dual Wield Specialization 23588 and
         * Precision 29592), and a level 88 Camel (Camel's level set in TargetLevel) three yards ahead. In five steps,
         * each a wait whose act reads by call:
         *  1. the staging and the gear: dual wield on before any gear set (no call of the scenario turns it on; his
         *     weapon skills teach Dual Wield 674 as well, so the flag alone is not the tree's, and the reset of the
         *     fifth step is the proof that 23588 holds it) and 23588 known; the one-hander in each hand
         *     (GiveDualWield), and then with the off hand's weapon and without it (the one-hander and a shield, then
         *     the one in each hand again): the multiplier of his off hand's damage (UNIT_MOD_DAMAGE_OFFHAND, the total
         *     percent group), the off-hand damage fields over what the weapon deals with no modifier (the weapon's own
         *     damage and its share of his attack power, the sum Player::CalculateMinMaxDamage multiplies), and the
         *     multiplier of his main hand's damage; the melee hit modifier (Precision's effect 0); the Camel's miss
         *     chances (UnitCombat::MeleeMissChanceCalc for a white swing with the off-hand weapon and with none,
         *     UnitCombat::MeleeSpellMissChance for a special attack, Heroic Strike's);
         *  2. the rage of three white swings of his hands at the Camel (StrikeRead, ForceHands with the white swing's
         *     roll, him held in combat, his rage 0 before each, noted): a forced hit of the main hand, a forced hit of
         *     the off hand and a forced miss;
         *  3. Precision: the done step of a fixed 10000 for a white swing and for Heroic Strike
         *     (UnitCombat::MeleeDamageBonusDone, no rage held) with 29592 on him and with 29592 taken off by call;
         *  4. Dual Wield Specialization taken off by call (dual wield kept by call): the off hand's multiplier and
         *     fields again, and the main hand's multiplier;
         *  5. the reset of his talents (Player::resetTalents, no cost): 23588 known and dual wield on before it, both
         *     gone after.
         *
         * The client's data (the 4.3.4 client data): 23588 effect 1 aura 122 +25 (the off hand's damage), effect 2 aura
         * 79 physical 0 (the main hand's bonus, which the 4.3.0 patch took to 0), effect 0 DUAL_WIELD; 29592 effect 0
         * aura 54 +3 (hit), effect 1 aura 318 -6, effect 2 aura 344 +40 (auto-attack damage); the off hand's 0.5 is the
         * game's rule, not data (`entities/unit/Unit.cpp`: the off hand's total percent group starts at 0.5). A white
         * swing's miss against a level 88 Camel (5 and 3 for the three levels, 19 more with an off-hand weapon, 3 less
         * for Precision), a special attack's (8 less 3), and a white swing's rage (65 a second of the weapon's base
         * 2600 ms, half for the off hand, none on a miss) are `combat/MeleeChances.cpp` and `combat/Rage.cpp`.
         *
         * `dualWield`: `native=<dual wield on before a gear set>/<23588 known>`, `share=<the off hand's multiplier with
         * 23588>/<without it>`, `fields=<the off hand's minimum field with 23588 over without it>/<over the weapon's
         * own>/<over the weapon's own, without 23588>`, `main=<the main hand's multiplier with the off-hand
         * weapon>/<without it>/<without 23588>`, `precision=<a white swing's done step with Precision over without
         * it>/<Heroic Strike's>`, `hit=<the melee hit modifier>`, `miss=<a white swing with an off-hand weapon>/<with
         * none>/<a special attack>`, `rage=<the main hand's swing>/<the off hand's>/<a miss>`, `reset=<23588
         * known>/<dual wield on>><known>/<on>`, joined by commas on the line. The shares and ratios are in thousandths,
         * the hit modifier and the misses in hundredths (a percent), the rage in the engine's tenths. OK at
         *   `native=1/1,share=625/500,fields=1250/625/500,main=1000/1000/1000,precision=1400/1000,hit=300,
         *   miss=2400/500/500,rage=169/84/0,reset=1/1>0/0`
         * on both trees: the rules are the data's and the engine's, no class script reads them. The main hand's
         * multiplier is printed as the engine holds it (1000 with no stance) and judged equal in the three reads.
         */
        class WarriorDualWield : public WarriorFuryScenario
        {
        public:
            WarriorDualWield() : WarriorFuryScenario("warrior-dual-wield", 1916, "dualWield") {}

        protected:
            uint32 TargetLevel() const override { return kCamelLevel; }

            void AfterStage(Player& p) override
            {
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kShortMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kShortMs) };
            }

            std::vector<SpellPrint> Prints() const override { return DualWieldPrints(); }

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
                switch (k)
                {
                    case kGear:     ReadGear(*p, *camel, reads); break;
                    case kSwings:   ReadSwings(*p, *camel, reads); break;
                    case kPrecision: ReadPrecision(*p, *camel, reads); break;
                    case kSpec:     ReadSpecRemoved(*p, reads); break;
                    default:        ReadReset(*p, reads); break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                int64 const withMin = read(kGear, "fieldMinWith");
                int64 const withoutMin = read(kSpec, "fieldMinWithout");
                int64 const fieldsRatio = withoutMin > 0 ? int64(std::lround(double(withMin) / double(withoutMin) * 1000.0)) : -1;
                int64 const whiteDone = read(kPrecision, "whiteWithout") > 0 ? int64(std::lround(double(read(kPrecision, "whiteWith")) /
                                                                                 double(read(kPrecision, "whiteWithout")) * 1000.0)) : -1;
                int64 const strikeDone = read(kPrecision, "strikeWithout") > 0 ? int64(std::lround(double(read(kPrecision, "strikeWith")) /
                                                                                   double(read(kPrecision, "strikeWithout")) * 1000.0)) : -1;
                std::string const value =
                    "native=" + std::to_string(read(kGear, "native")) + "/" + std::to_string(read(kGear, "known")) +
                    ",share=" + std::to_string(read(kGear, "shareWith")) + "/" + std::to_string(read(kSpec, "shareWithout")) +
                    ",fields=" + std::to_string(fieldsRatio) + "/" + std::to_string(OverOwn(read(kGear, "fieldMinWith"), read(kGear, "ownMinWith"))) +
                    "/" + std::to_string(OverOwn(read(kSpec, "fieldMinWithout"), read(kSpec, "ownMinWithout"))) +
                    ",main=" + std::to_string(read(kGear, "mainWith")) + "/" + std::to_string(read(kGear, "mainWithout")) + "/" +
                    std::to_string(read(kSpec, "mainNoSpec")) +
                    ",precision=" + std::to_string(whiteDone) + "/" + std::to_string(strikeDone) +
                    ",hit=" + std::to_string(read(kGear, "hit")) +
                    ",miss=" + std::to_string(read(kGear, "missDual")) + "/" + std::to_string(read(kGear, "missNone")) + "/" +
                    std::to_string(read(kGear, "missSpecial")) +
                    ",rage=" + std::to_string(read(kSwings, "rageMain")) + "/" + std::to_string(read(kSwings, "rageOff")) + "/" +
                    std::to_string(read(kSwings, "rageMiss")) +
                    ",reset=" + std::to_string(read(kReset, "knownBefore")) + "/" + std::to_string(read(kReset, "dualBefore")) + ">" +
                    std::to_string(read(kReset, "knownAfter")) + "/" + std::to_string(read(kReset, "dualAfter"));
                bool const staged = m_dualHeld && m_singleHeld && m_dualHeldAgain && read(kGear, "camelLevel") == kCamelLevel &&
                                    read(kSwings, "answeredMain") == 1 && read(kSwings, "answeredOff") == 1 && read(kSwings, "answeredMiss") == 1 &&
                                    read(kSwings, "pending") == 0 && read(kReset, "resetRan") == 1;
                if (!staged)
                {
                    return "INVALID(a gear set did not hold, the Camel's level or a forced swing was not as the scenario needs, or the reset did not "
                           "run; the gear notes name what he holds: " + value + ")";
                }
                bool const mainEqual = read(kGear, "mainWith") == read(kGear, "mainWithout") && read(kGear, "mainWith") == read(kSpec, "mainNoSpec") &&
                                       read(kGear, "mainWith") > 0;
                bool const ok = read(kGear, "native") == 1 && read(kGear, "known") == 1 && read(kGear, "shareWith") == 625 &&
                                read(kSpec, "shareWithout") == 500 && fieldsRatio >= 1245 && fieldsRatio <= 1255 &&
                                Near(OverOwn(read(kGear, "fieldMinWith"), read(kGear, "ownMinWith")), 625) &&
                                Near(OverOwn(read(kGear, "fieldMaxWith"), read(kGear, "ownMaxWith")), 625) &&
                                Near(OverOwn(read(kSpec, "fieldMinWithout"), read(kSpec, "ownMinWithout")), 500) &&
                                Near(OverOwn(read(kSpec, "fieldMaxWithout"), read(kSpec, "ownMaxWithout")), 500) && mainEqual &&
                                whiteDone == 1400 && strikeDone == 1000 && read(kGear, "hit") == 300 && read(kGear, "missDual") == 2400 &&
                                read(kGear, "missNone") == 500 && read(kGear, "missSpecial") == 500 && read(kSwings, "rageMain") == 169 &&
                                read(kSwings, "rageOff") == 84 && read(kSwings, "rageMiss") == 0 && read(kReset, "knownBefore") == 1 &&
                                read(kReset, "dualBefore") == 1 && read(kReset, "knownAfter") == 0 && read(kReset, "dualAfter") == 0;
                std::string const detail =
                    "Dual Wield Specialization is taught with the Fury tree and turns dual wield on, and a talent reset takes both away; the off "
                    "hand deals 0.5 of its weapon, 0.625 with the talent's 25 percent, and the talent adds 0 to the main hand; Precision adds 3 "
                    "to his hit and 40 percent to his white swings only; against a level 88 Camel a white swing with an off-hand weapon misses "
                    "24.00 percent (8, 19 more, 3 less), one with none and a special attack 5.00; a main-hand swing pays 169 tenths of rage, an "
                    "off-hand swing 84, a miss none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kGear, kSwings, kPrecision, kSpec, kReset,
                kSteps
            };

            static constexpr uint32 kDualWieldSpec = 23588;
            static constexpr uint32 kPrecisionSpell = 29592;
            static constexpr uint32 kCamelLevel = 88;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            bool m_dualHeld = false;            ///< the one-hander in each hand held
            bool m_singleHeld = false;          ///< the one-hander and the shield held
            bool m_dualHeldAgain = false;       ///< the one-hander in each hand held after the shield

            /// `value` over `own`, both in hundredths, in thousandths; -1 for an `own` of 0.
            static int64 OverOwn(int64 value, int64 own)
            {
                return own > 0 ? int64(std::lround(double(value) / double(own) * 1000.0)) : -1;
            }

            /// Whether `value` is within three thousandths of `want` (the fields are floats of whole hundredths).
            static bool Near(int64 value, int64 want) { return value >= want - 3 && value <= want + 3; }

            /// What his `hand` would deal at `type` with no modifier: the weapon's own damage and its share of his
            /// attack power, the sum Player::CalculateMinMaxDamage multiplies by the total percent group.
            static double OwnOf(Player& p, WeaponAttackType hand, WeaponDamageRange type)
            {
                return double(p.GetWeaponDamageRange(hand, type)) +
                       double(p.GetTotalAttackPowerValue(hand)) / 14.0 * double(p.Combat().GetAPMultiplier(hand, false));
            }

            /// The multiplier of his `unitMod` total percent group, in thousandths.
            static int64 MultiplierOf(Player& p, UnitMods unitMod)
            {
                return int64(std::lround(double(p.GetModifierValue(unitMod, TOTAL_PCT)) * 1000.0));
            }

            /// The off hand's multiplier, its damage fields and what its weapon would deal alone, read into `reads`
            /// under the names `<what><suffix>`, the fields and the sums in hundredths.
            static void ReadOffHand(Player& p, std::map<std::string, int64>& reads, std::string const& suffix)
            {
                reads["share" + suffix] = MultiplierOf(p, UNIT_MOD_DAMAGE_OFFHAND);
                reads["fieldMin" + suffix] = int64(std::lround(double(p.GetFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE)) * 100.0));
                reads["fieldMax" + suffix] = int64(std::lround(double(p.GetFloatValue(UNIT_FIELD_MAXOFFHANDDAMAGE)) * 100.0));
                reads["ownMin" + suffix] = int64(std::lround(OwnOf(p, OFF_ATTACK, MINDAMAGE) * 100.0));
                reads["ownMax" + suffix] = int64(std::lround(OwnOf(p, OFF_ATTACK, MAXDAMAGE) * 100.0));
            }

            /// The staging and the gear: dual wield from the tree, the off hand with 23588 and the main hand with and
            /// without the off-hand weapon, the hit modifier and the three miss chances.
            void ReadGear(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                reads["native"] = p.CanDualWield() ? 1 : 0;
                reads["known"] = p.HasSpell(kDualWieldSpec) ? 1 : 0;
                reads["camelLevel"] = int64(camel.getLevel());
                m_dualHeld = GiveDualWield(p);
                ReadOffHand(p, reads, "With");
                reads["mainWith"] = MultiplierOf(p, UNIT_MOD_DAMAGE_MAINHAND);
                reads["hit"] = int64(std::lround(double(p.Combat().m_modMeleeHitChance) * 100.0));
                int32 const skillDiff = int32(p.GetMaxSkillValueForLevel()) - int32(camel.GetMaxSkillValueForLevel(&p));
                SpellEntry const* strike = sSpellStore.LookupEntry(kHeroicStrike);
                reads["missDual"] = int64(std::lround(double(p.Combat().MeleeMissChanceCalc(&camel, BASE_ATTACK)) * 100.0));
                reads["missSpecial"] = strike ? int64(std::lround(double(p.Combat().MeleeSpellMissChance(&camel, BASE_ATTACK, skillDiff, strike)) * 100.0)) : -1;
                m_rec.Note("his skill " + U(p.GetMaxSkillValueForLevel()) + ", the Camel's defense " + U(camel.GetMaxSkillValueForLevel(&p)) +
                           " (a difference of " + std::to_string(skillDiff) + "); the off hand's multiplier " + std::to_string(reads["shareWith"]) +
                           " of 1000, its fields " + std::to_string(reads["fieldMinWith"]) + " over the weapon's own " + std::to_string(reads["ownMinWith"]) +
                           " (hundredths); the melee hit modifier " + std::to_string(reads["hit"]) + " hundredths");

                // no weapon in the off hand: the one-hander and a shield
                m_singleHeld = GiveOneHandAndShield(p);
                reads["mainWithout"] = MultiplierOf(p, UNIT_MOD_DAMAGE_MAINHAND);
                reads["missNone"] = int64(std::lround(double(p.Combat().MeleeMissChanceCalc(&camel, BASE_ATTACK)) * 100.0));
                m_rec.Note(std::string("with no off-hand weapon: the main hand's multiplier ") + std::to_string(reads["mainWithout"]) +
                           " of 1000, a white swing misses " + std::to_string(reads["missNone"]) + " hundredths of a percent");
                m_dualHeldAgain = GiveDualWield(p);
            }

            /// The rage of a forced hit of each hand and of a forced miss of the main hand, his rage 0 before each and
            /// read right after it, him held in combat with the Camel.
            void ReadSwings(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                DropForced();
                ForceHands(p, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit, Combat::ForcedRoll::WhiteSwing);
                SetRage(p, 0);
                SwingRead const main = StrikeRead(p, &camel, BASE_ATTACK);
                SetRage(p, 0);
                SwingRead const off = StrikeRead(p, &camel, OFF_ATTACK);
                SetRage(p, 0);
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Miss);
                SwingRead const miss = StrikeRead(p, &camel, BASE_ATTACK);
                reads["pending"] = int64(ForcedOutcomes::Pending());
                DropForced();
                reads["rageMain"] = main.rage;
                reads["rageOff"] = off.rage;
                reads["rageMiss"] = miss.rage;
                reads["answeredMain"] = main.answered && main.forced == Combat::ForcedOutcome::Hit && main.damage > 0 ? 1 : 0;
                reads["answeredOff"] = off.answered && off.forced == Combat::ForcedOutcome::Hit && off.damage > 0 ? 1 : 0;
                reads["answeredMiss"] = miss.answered && miss.forced == Combat::ForcedOutcome::Miss && miss.damage == 0 ? 1 : 0;
                m_rec.Note("his white swings, the rage each paid in tenths: the main hand's hit " + std::to_string(main.rage) + ", the off hand's hit " +
                           std::to_string(off.rage) + ", the main hand's miss " + std::to_string(miss.rage) + "; armed outcomes left " +
                           std::to_string(reads["pending"]));
            }

            /// The done step of kDoneDamage for a white swing and for Heroic Strike, with Precision on him and with it
            /// taken off by call, his rage 0 (no part of the done step reads his rage then).
            void ReadPrecision(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                SetRage(p, 0);
                reads["whiteWith"] = DoneStepOf(p, &camel, 0);
                reads["strikeWith"] = DoneStepOf(p, &camel, kHeroicStrike);
                p.Auras().RemoveAurasDueToSpell(kPrecisionSpell);
                reads["whiteWithout"] = DoneStepOf(p, &camel, 0);
                reads["strikeWithout"] = DoneStepOf(p, &camel, kHeroicStrike);
                m_rec.Note("the done step on " + U(kDoneDamage) + " with Precision: a white swing " + std::to_string(reads["whiteWith"]) +
                           ", Heroic Strike " + std::to_string(reads["strikeWith"]) + "; without it " + std::to_string(reads["whiteWithout"]) +
                           " and " + std::to_string(reads["strikeWithout"]));
            }

            /// Dual Wield Specialization taken off by call, dual wield kept by call: the off hand's multiplier and
            /// fields and the main hand's multiplier.
            void ReadSpecRemoved(Player& p, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kDualWieldSpec);
                p.SetCanDualWield(true);
                ReadOffHand(p, reads, "Without");
                reads["mainNoSpec"] = MultiplierOf(p, UNIT_MOD_DAMAGE_MAINHAND);
                m_rec.Note("Dual Wield Specialization's holder taken off, dual wield kept by call: the off hand's multiplier " +
                           std::to_string(reads["shareWithout"]) + " of 1000, its fields " + std::to_string(reads["fieldMinWithout"]) +
                           " over the weapon's own " + std::to_string(reads["ownMinWithout"]) + " (hundredths)");
            }

            /// The reset of his talents: 23588 and dual wield before and after.
            void ReadReset(Player& p, std::map<std::string, int64>& reads)
            {
                reads["knownBefore"] = p.HasSpell(kDualWieldSpec) ? 1 : 0;
                reads["dualBefore"] = p.CanDualWield() ? 1 : 0;
                reads["resetRan"] = p.resetTalents(true) ? 1 : 0;
                reads["knownAfter"] = p.HasSpell(kDualWieldSpec) ? 1 : 0;
                reads["dualAfter"] = p.CanDualWield() ? 1 : 0;
                m_rec.Note("his talents reset: 23588 known " + std::to_string(reads["knownBefore"]) + " then " + std::to_string(reads["knownAfter"]) +
                           ", dual wield on " + std::to_string(reads["dualBefore"]) + " then " + std::to_string(reads["dualAfter"]));
            }
        };
    }

    void RegisterWarriorDualWieldScenarios(Runner& r)
    {
        r.Register(new WarriorDualWield());
    }
}
