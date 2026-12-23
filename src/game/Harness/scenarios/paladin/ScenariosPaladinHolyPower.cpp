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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "data/dbc/DBCStores.h"

#include <string>
#include <vector>

/**
 * @file ScenariosPaladinHolyPower.cpp
 * @brief The scenarios of the paladin's Holy Power: what Crusader Strike gives and what Inquisition spends (2001), and
 * the decay of a bar left alone (2002).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2001 casts, puts on him or reads: Crusader Strike (35395), Inquisition
        /// (84963), Zealotry (85696), Divine Purpose (90174) and Word of Glory (85673, whose cost is read), as
        /// prints.py writes them from the client data; the base prints (the seals and the auras) come from
        /// PaladinPrints.
        std::vector<SpellPrint> const& HolyPowerPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84963: 26 fields, fnv 7eb9b96a
{ 84963, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85696: 26 fields, fnv 6ba34f06
{ 85696, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90174: 26 fields, fnv f71915b3
{ 90174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.EffectSpellClassMask.Flags2", 2154496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85673: 49 fields, fnv f03171dd
{ 85673, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1045824537 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1024363122 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2001 `paladin-holy-power`: a level 85 human paladin with no talents, a two-hander (3.6 s) in his
         * hands, and a Camel three yards ahead. Ten steps 2 s apart, each acting at its start with its own
         * cast made as the cast handler makes it (CastAsHandler: his cooldown, the category's and the global
         * cooldown off first, his mana full, the Camel's hit made certain by the forced outcomes of the
         * fixture) and read in the same act and at its read:
         *  - steps 0 to 3: Crusader Strike (35395) cast with his Holy Power set to 0, 1, 2 and 3: the Holy Power it
         *    gives (its third effect, an energize of 1 into power 9: the bar after less the bar before) and the amounts
         *    of its energize logs;
         *  - step 4: Zealotry (85696) put on him by call, his Holy Power 0, Crusader Strike cast: it gives 3 (Zealotry
         *    adds 2 to the energize; aura 107, misc 23, on Crusader Strike's third effect), and Zealotry taken off
         *    again;
         *  - steps 5 to 7: Inquisition (84963) cast with his Holy Power set to 1, 2 and 3: the holder's duration (4000
         *    ms for each Holy Power spent: UnitAuras::CalculateAuraDuration reads the cast's used Holy Power through the
         *    table Spells::LastsPerHolyPower) and his Holy Power after the cast (a spender spends all of it); the
         *    holder taken off again;
         *  - step 8: Divine Purpose (90174) put on him by call, his Holy Power 1, Inquisition cast: the cast counts 3
         *    (Spell::TakePower sets the used Holy Power to the bar's maximum) and spends none, so its duration is 12000
         *    ms and his Holy Power stays 1; whether 90174 is gone at the read is noted;
         *  - step 9: nothing (the read of step 8).
         * Word of Glory's cost (85673: 1 Holy Power) is read from the client data and noted.
         *
         * `holyPower`: `cs=<the four gains>,zealotry=<the gain>,inq=<the three durations>,left=<the three bars>,dp=<the
         * duration>/<kept or spent>`. OK at `cs=1/1/1/0,zealotry=3,inq=4000/8000/12000,left=0/0/0,dp=12000/kept`:
         * Crusader Strike gives 1 until the bar is full (the cap of 3; its log reads 1 each time, judged: the log of
         * the cast at a full bar proves that cast acted), 3 under Zealotry (its log 3),
         * and Inquisition lasts 4 s for each Holy Power spent and spends all of it, under Divine Purpose the bar's 3
         * and none. The line reads OK on both trees: the table keeps the rule the family switch held.
         */
        class PaladinHolyPower : public PaladinProofScenario
        {
        public:
            PaladinHolyPower() : PaladinProofScenario("paladin-holy-power", 2001, "holyPower") {}

        protected:
            /// Crusader Strike and Inquisition: the spells he casts, which his stage teaches.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike, kInquisition }; }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HolyPowerPrints(); }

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
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    // the bar and Divine Purpose a moment after the act
                    reads["late"] = int64(HolyPower(*p));
                    reads["dpHeld"] = Holds(p, kDivinePurpose);
                    if (k <= kZealotryStep)
                    {
                        reads["log"] = EnergizeAmounts(k, kCrusaderStrike).empty() ? -1 : 1;
                        m_logs[k] = EnergizeAmounts(k, kCrusaderStrike);
                    }
                    return;
                }
                if (k <= kZealotryStep)
                {
                    CastCrusaderStrike(st, k, *p, *camel);
                }
                else if (k <= kDivinePurposeStep)
                {
                    CastInquisition(st, k, *p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                if (!m_hands)
                {
                    return "INVALID(his two-hander did not hold in his hands; the gear notes name what he holds)";
                }
                bool cast = true;
                for (uint32 k = 0; k <= kDivinePurposeStep; ++k)
                {
                    cast = cast && Kept(st, k, "cast") != 0;
                }
                std::vector<int64> gains;
                std::vector<int64> durations;
                std::vector<int64> left;
                std::string logs;
                for (uint32 k = 0; k < kZealotryStep; ++k)
                {
                    gains.push_back(Kept(st, k, "late") - Kept(st, k, "before"));
                    logs += (logs.empty() ? "" : "/") + (m_logs[k].empty() ? std::string("none") : m_logs[k]);
                }
                int64 const zealotry = Kept(st, kZealotryStep, "late") - Kept(st, kZealotryStep, "before");
                for (uint32 k = kFirstInquisitionStep; k < kDivinePurposeStep; ++k)
                {
                    durations.push_back(Kept(st, k, "dur"));
                    left.push_back(Kept(st, k, "late"));
                }
                int64 const dpDuration = Kept(st, kDivinePurposeStep, "dur");
                bool const kept = Kept(st, kDivinePurposeStep, "late") == Kept(st, kDivinePurposeStep, "before");
                std::string const value = "cs=" + Slashed(gains) + ",zealotry=" + std::to_string(zealotry) + ",inq=" +
                                          Slashed(durations) + ",left=" + Slashed(left) + ",dp=" +
                                          std::to_string(dpDuration) + "/" + (kept ? "kept" : "spent");
                // each Crusader Strike acted: its energize log reads 1 even at a full bar (UnitCombat::EnergizeBySpell
                // sends the log before the cap), so a cast refused after the spellbook cannot pass as the cap's 0
                bool const logged = m_logs[0] == "1" && m_logs[1] == "1" && m_logs[2] == "1" && m_logs[3] == "1" &&
                                    m_logs[kZealotryStep] == "3";
                bool const ok = cast && logged && gains == std::vector<int64>({ 1, 1, 1, 0 }) && zealotry == 3 &&
                                durations == std::vector<int64>({ 4000, 8000, 12000 }) &&
                                left == std::vector<int64>({ 0, 0, 0 }) && dpDuration == 12000 && kept;
                std::string const detail =
                    std::string("every cast was taken by the spellbook: ") + Word(cast) + "; Crusader Strike's energize logs " +
                    logs + " (one of 1 each time, the cap leaves the bar at 3; judged: " + Word(logged) +
                    "); Zealotry added 2 to the energize; Inquisition lasts 4000 ms for each Holy Power spent and "
                    "spends all of it; under Divine Purpose the cast counts the "
                    "bar's 3 and spends none, 90174 gone at the read: " + Word(Kept(st, kDivinePurposeStep, "dpHeld") == 0) +
                    "; Word of Glory costs " + std::to_string(m_wordOfGloryCost) + " Holy Power";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Crusader Strike cast at the Camel at step k with his Holy Power at k (steps 0 to 3) or 0 under Zealotry
            /// (step 4): his cooldown, the category's and the global cooldown off, his mana full, the main hand held to
            /// one value, a hit armed for every roll the cast makes (three sets: the damage effects and the crit
            /// rolls), the cast made, the leftovers dropped and the auto-attack the hit starts stopped.
            void CastCrusaderStrike(St& st, uint32 k, Player& p, Creature& camel)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const zealous = k == kZealotryStep;
                p.Auras().RemoveAurasDueToSpell(kZealotry);
                if (zealous)
                {
                    PutAura(&p, kZealotry, &p);
                }
                ReadyAgain(p, kCrusaderStrike);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                reads["before"] = int64(SetHolyPower(p, zealous ? 0 : k));
                HoldWeaponDamage(p);
                ArmCleanHits(p);
                reads["cast"] = int64(CastAsHandler(&p, kCrusaderStrike, &camel, uint8(k + 1)));
                DropForced();
                p.Combat().AttackStop();
                reads["after"] = int64(HolyPower(p));
                p.Auras().RemoveAurasDueToSpell(kZealotry);
                m_rec.Note(std::string("Crusader Strike") + (zealous ? " under Zealotry" : "") + " at the Camel with his Holy Power at " +
                           std::to_string(reads["before"]) + ": cast " + std::to_string(reads["cast"]) + ", the bar " +
                           std::to_string(reads["after"]) + " after it");
            }

            /// Inquisition cast at himself at step k with his Holy Power at k - 4 (steps 5 to 7: 1, 2, 3) or at 1 under
            /// Divine Purpose (step 8): the holder of an earlier cast off, his cooldown, the category's and the global
            /// cooldown off, his mana full, the cast made, its holder's duration read and the holder taken off again.
            void CastInquisition(St& st, uint32 k, Player& p)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const divine = k == kDivinePurposeStep;
                p.Auras().RemoveAurasDueToSpell(kInquisition);
                p.Auras().RemoveAurasDueToSpell(kDivinePurpose);
                if (divine)
                {
                    PutAura(&p, kDivinePurpose, &p);
                }
                ReadyAgain(p, kInquisition);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                reads["before"] = int64(SetHolyPower(p, divine ? 1 : k - kFirstInquisitionStep + 1));
                reads["cast"] = int64(CastAsHandler(&p, kInquisition, &p, uint8(k + 1)));
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kInquisition);
                reads["dur"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads["after"] = int64(HolyPower(p));
                p.Auras().RemoveAurasDueToSpell(kInquisition);
                if (SpellEntry const* glory = sSpellStore.LookupEntry(kWordOfGlory))
                {
                    m_wordOfGloryCost = glory->PowerType == POWER_HOLY_POWER ? glory->GetManaCost() : 0;
                }
                m_rec.Note(std::string("Inquisition") + (divine ? " under Divine Purpose" : "") + " with his Holy Power at " +
                           std::to_string(reads["before"]) + ": cast " + std::to_string(reads["cast"]) + ", its holder lasts " +
                           std::to_string(reads["dur"]) + " ms, the bar " + std::to_string(reads["after"]) + " after it");
            }

            /// A hit, no block and no crit armed for each of the next kHitSets special attack rolls of his, whatever
            /// was armed and not taken dropped first (ForceCleanHit arms one set, the loop the rest).
            static void ArmCleanHits(Player& p)
            {
                ForceCleanHit(p);
                for (uint32 set = 1; set < kHitSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kInquisition = 84963;
            static constexpr uint32 kZealotry = 85696;
            static constexpr uint32 kDivinePurpose = 90174;
            static constexpr uint32 kWordOfGlory = 85673;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kHitSets = 3;
            /// Crusader Strike at 0 to 3 Holy Power (steps 0 to 3), then under Zealotry (4); Inquisition at 1 to 3 (5
            /// to 7) and under Divine Purpose (8); one step of rest (9).
            static constexpr uint32 kZealotryStep = 4;
            static constexpr uint32 kFirstInquisitionStep = 5;
            static constexpr uint32 kDivinePurposeStep = 8;
            static constexpr size_t kSteps = 10;

            bool m_hands = false;
            int64 m_wordOfGloryCost = -1;
            std::string m_logs[kSteps];
        };

        /**
         * S2002 `paladin-holy-power-decay`: a level 85 human paladin with no talents and a Camel three yards ahead; his
         * Holy Power read at the start of each of 46 steps, 2 s apart, in four phases:
         *  - steps 0 to 20, out of combat (both units' combat taken off by call at the first act): his Holy Power set
         *    to 3 at the first act (Unit::SetPower restarts the fade timer, REGEN_TIME_HOLY_POWER, 10 s), read 21 times
         *    over 40 s. The player's regeneration pass (Player::RegenerateAll) runs every 2 s and takes 2 s off the
         *    timer; at 0 it takes 1 Holy Power off and restarts the timer: 3, 2, 1, 0, each step 10 s from the last,
         *    the first one 8 to 10 s after the set (the set lands between two passes), seen at a read 8 to 12 s
         *    after it (the reads are 2 s apart; the retail 4.3.4 sniff's first steps fall 9.6 to 10.0 s after a
         *    change);
         *  - steps 21 to 31, in combat: his Holy Power set to 3 and held in combat with the Camel (HoldInCombat, at
         *    every act): the timer restarts on every pass, so the bar holds 3 for the 20 s;
         *  - steps 32 to 43, combat left (both units' combat taken off at step 32, the bar at 3): the first step 8 to
         *    10 s after the last pass in combat, seen at a read 8 to 12 s after, then each 10 s from the last;
         *  - steps 44 and 45, dead: his Holy Power set to 3, his health set to 0 and his death state to JUST_DIED by
         *    call (Player::SetDeathState, as the taxi scenario kills him): the bar read at once and 2 s later.
         *
         * `decay`: `decay=<the three first-seen times after the set, in seconds>,combat=<reads at 3 in combat>/<reads>,
         * left=<the first-seen time after combat left>,dead=<the bar when dead>`. OK at `decay=10/20/30,combat=11/11,
         * left=10,dead=0` (a first time of 8 or 12 instead of 10 is allowed: the set's place between two passes and the
         * 2 s reads move it). Player::SetDeathState empties the bar at death, the retail behaviour (the retail 4.3.4
         * sniff, build 15595, 2012-05-28: the bar drops to 0 in the update that ends the paladin's combat).
         */
        class PaladinHolyPowerDecay : public PaladinProofScenario
        {
        public:
            PaladinHolyPowerDecay() : PaladinProofScenario("paladin-holy-power-decay", 2002, "decay") {}

        protected:
            /// His death at the last phase is declared: the death criteria that fires is the scenario's own.
            bool Dies() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return PaladinPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0 || k == kCombatFirst || k == kLeftFirst)
                {
                    // each phase starts from a bar of 3, set at its first act: out of combat, held in combat, out again
                    p->Combat().CombatStop();
                    camel->Combat().CombatStop();
                    SetHolyPower(*p, kMaxHolyPower);
                }
                if (k == kDeadFirst)
                {
                    SetHolyPower(*p, kMaxHolyPower);
                    p->SetHealth(0);
                    p->SetDeathState(JUST_DIED);
                }
                if (k >= kCombatFirst && k < kLeftFirst)
                {
                    HoldInCombat(*p, *camel);
                }
                m_hp[k] = int32(HolyPower(*p));
                m_combat[k] = p->IsInCombat() ? 1 : 0;
                m_alive[k] = p->IsAlive() ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                // out of combat: the first step down of each value, in seconds after the set
                int32 const first2 = FirstBelow(0, kCombatFirst, 3);
                int32 const first1 = FirstBelow(0, kCombatFirst, 2);
                int32 const first0 = FirstBelow(0, kCombatFirst, 1);
                bool outOfCombat = true;
                bool never = true;
                for (uint32 k = 0; k < kCombatFirst; ++k)
                {
                    outOfCombat = outOfCombat && m_combat[k] == 0;
                    never = never && (k == 0 || (m_hp[k] <= m_hp[k - 1] && m_hp[k - 1] - m_hp[k] <= 1));
                }
                bool const decayOk = outOfCombat && never && m_hp[0] == int32(kMaxHolyPower) &&
                                     (first2 >= 4 && first2 <= 6) && first1 == first2 + 5 && first0 == first1 + 5;
                // in combat: three at every read
                uint32 held = 0;
                for (uint32 k = kCombatFirst; k < kLeftFirst; ++k)
                {
                    held += m_combat[k] == 1 && m_hp[k] == int32(kMaxHolyPower) ? 1 : 0;
                }
                uint32 const combatReads = kLeftFirst - kCombatFirst;
                // combat left: the first step down, in steps after the combat ended
                int32 const left = FirstBelow(kLeftFirst, kDeadFirst, 3) - int32(kLeftFirst);
                bool leftOk = m_hp[kLeftFirst] == int32(kMaxHolyPower) && (left >= 4 && left <= 6);
                for (uint32 k = kLeftFirst; k < kDeadFirst; ++k)
                {
                    leftOk = leftOk && m_combat[k] == 0;
                }
                // dead: the bar as the death left it
                bool const dead = m_alive[kDeadFirst] == 0 && m_alive[kDeadFirst + 1] == 0;
                int32 const deadBar = m_hp[kDeadFirst + 1];
                std::string const value = "decay=" + Seconds(first2) + "/" + Seconds(first1) + "/" + Seconds(first0) +
                                          ",combat=" + std::to_string(held) + "/" + std::to_string(combatReads) + ",left=" +
                                          Seconds(left) + ",dead=" + std::to_string(deadBar);
                bool const ok = decayOk && held == combatReads && leftOk && dead && deadBar == 0 && m_hp[kDeadFirst] == 0;
                std::string const detail =
                    "out of combat at every read of the first phase: " + std::string(Word(outOfCombat)) +
                    "; the bar steps down one at a time, each step 10 s from the last, the first 8 to 12 s after "
                    "the set; in combat the timer restarts at every pass and the bar holds 3; after combat the first "
                    "step comes 8 to 12 s after; the death state was set by call and read " + Word(dead) +
                    "; the bar when dead reads " + std::to_string(deadBar);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The first step in [from, to) whose bar reads below `above`, as a step index; -1 when none does.
            int32 FirstBelow(uint32 from, uint32 to, int32 above) const
            {
                for (uint32 k = from; k < to; ++k)
                {
                    if (m_hp[k] < above)
                    {
                        return int32(k);
                    }
                }
                return -1;
            }

            /// A step index as the seconds after the phase's first act, 2 s a step; `none` when the step was not found.
            static std::string Seconds(int32 steps)
            {
                return steps < 0 ? std::string("none") : std::to_string(steps * 2);
            }

            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kCombatFirst = 21;
            static constexpr uint32 kLeftFirst = 32;
            static constexpr uint32 kDeadFirst = 44;
            static constexpr size_t kSteps = 46;

            int32 m_hp[kSteps] = {};
            int32 m_combat[kSteps] = {};
            int32 m_alive[kSteps] = {};
        };
    }

    void RegisterPaladinHolyPowerScenarios(Runner& r)
    {
        r.Register(new PaladinHolyPower());
        r.Register(new PaladinHolyPowerDecay());
    }
}
