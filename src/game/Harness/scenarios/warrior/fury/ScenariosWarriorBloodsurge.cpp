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
 * @file ScenariosWarriorBloodsurge.cpp
 * @brief The scenario of Bloodsurge (1936): the buff a Bloodthirst hit gives, the Slam it makes instant, free and
 * stronger, and the abilities that do not give it.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1936 `warrior-bloodsurge`: a level 85 human warrior in Battle Stance staged as a Fury warrior (FuryPath(),
         * which holds Bloodsurge rank 3, 46915), a two-hander in his hands, 15000 more attack power so that the
         * weapon's spread is a minor part of a hit, Slam, Heroic Strike and Whirlwind in his kit, and a Camel three
         * yards ahead with its armor taken to 0. Every cast is made in the act of a wait, by the cast handler, him and
         * the Camel held in combat, the cooldowns off, his rage set, a plain hit armed for each roll in the order they
         * ask (ArmSlam), and every answer of Bloodsurge's chance armed to fail except where the step names it:
         *  1. Slam (1464), no buff: a cast time of 1500 ms, the 150 tenths of rage its live cast fixed at its start,
         *     the hit 50782 logged, its amount inside the band the engine's own pieces give for it;
         *  2. Bloodthirst (23881), every answer of Bloodsurge's chance armed to land: the buff 46916 on him (10000
         *     ms, one charge);
         *  3. Slam with the buff: a cast time of 0, no rage taken, and the hit 50783 (the data's twin of 50782 whose
         *     weapon percent is 174 against 145 at level 85) logged with its amount inside its own band; the buff gone
         *     at the call's end;
         *  4. Slam with the buff put on him by call and its own roll armed to miss (Slam's attributes make it
         *     impossible to dodge or parry, so a forced dodge would let it through): a cast time of 0, the roll asked
         *     once and answered with the miss, none of the four hits logged, and the buff gone at the call's end: the
         *     cast spends the buff, hit or miss;
         *  5. Heroic Strike (78), every answer armed to land: its hit logged, and no buff on him (the proc row names
         *     Bloodthirst alone);
         *  6. Whirlwind (1680, Berserker Stance), every answer armed to land: its hit logged, and no buff on him.
         *
         * The client's text of Bloodsurge reads "Your Bloodthirst hits have a chance of making your next Slam instant,
         * free, and deal 20% more damage for 10 sec": the buff 46916 holds -100 percent on the cast time and the cost
         * of Slam's class mask, one charge, 10000 ms. With the database rows of Rel22_16_042 (world 22.16.042, which
         * gives Bloodsurge's proc to Bloodthirst alone and its buff no row of its own) the buff is spent by Slam's cast
         * end on the master, before the dummy effect that casts the hit looks for it, and the hit is 50782: the Slam is
         * instant and free but deals the plain amount. On the head Slam's cast end spends the buff too (the row lets
         * the cast through and refuses the hits), and the dummy, which reads the cast's own cast time (0 when the buff
         * made it instant), casts 50783 in place of 50782.
         *
         * `bloodsurge`: `land=<buff's length ms>/<its charges>,plain=<cast time ms>/<rage cost in tenths>/<the hit
         * logged>/<its amount in band>,surge=<cast time ms>/<rage taken in tenths>/<the hit logged>/<its amount in
         * band>,percent=<the surge hit's weapon percent over the plain hit's in thousandths>,gone=<buff held after the
         * Slam>,avoid=<cast time ms>/<hits logged>/<seam asks>/<last outcome armed>/<buff held after>, strike=<held
         * after Heroic Strike>,whirl=<held after Whirlwind>`. Master (world 22.16.042):
         * `land=10000/1,plain=1500/150/50782/yes,surge=0/0/50782/yes,percent=1000,gone=0,avoid=0/none/1/miss/0,
         * strike=0,whirl=0` (BUG: the hit is 50782 at 1.000). Head:
         * `land=10000/1,plain=1500/150/50782/yes,surge=0/0/50783/yes,percent=1200,gone=0,avoid=0/none/1/miss/0,
         * strike=0,whirl=0` (OK: 174 over 145, 1.200; the avoided Slam reads the same on both trees).
         */
        class WarriorBloodsurge : public WarriorSlamScenario
        {
        public:
            WarriorBloodsurge() : WarriorSlamScenario("warrior-bloodsurge", 1936, "bloodsurge") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSlam, kHeroicStrike, kWhirlwind }; }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                for (uint32 k = kPlain; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return SlamPrints({
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1680: 72 fields, fnv a49cb74a
{ 1680, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 44949 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.EffectIndex", 2 } } },
// 44949: 49 fields, fnv cde1b4d1
{ 44949, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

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
                SettleSlam(st, k, *p);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        camel->SetArmor(0);
                        reads["talent"] = Holds(p, kBloodsurgeRank3);
                        reads["known"] = p->HasSpell(kSlam) ? 1 : 0;
                        m_rec.Note("his attack power raised by " + U(uint32(kMoreAttackPower)) + " to " +
                                   U(uint32(AddAttackPower(*p, kMoreAttackPower))) + "; the Camel's armor taken to " + U(camel->GetArmor()) +
                                   "; his two-hander " + (m_weapon ? "equipped" : "not equipped") + ", Bloodsurge held " +
                                   std::to_string(reads["talent"]));
                        break;
                    case kPlain:
                    case kSurge:
                        CastSlam(*p, *camel, k, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit, reads);
                        break;
                    case kBloodthirstStep:
                        CastBloodthirst(*p, *camel, k, reads);
                        break;
                    case kAvoided:
                        // the buff by call: this step judges the Slam's cast end, not the proc that gave it
                        PutAura(p, kBloodsurgeBuff, p);
                        reads["put"] = Holds(p, kBloodsurgeBuff);
                        CastSlam(*p, *camel, k, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit, reads,
                                 Combat::ForcedOutcome::Miss);
                        break;
                    case kStrike:
                        CastSpecial(*p, *camel, k, kHeroicStrike, reads);
                        break;
                    default:
                        // Whirlwind needs Berserker Stance; a switch trims the rage, which the cast sets again
                        reads["stance"] = EnterStance(*p, kBerserkerStance) ? 1 : 0;
                        CastSpecial(*p, *camel, k, kWhirlwind, reads);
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
                SlamLogs const plain = LogsOf(st, kPlain);
                SlamLogs const surge = LogsOf(st, kSurge);
                SlamLogs const avoided = LogsOf(st, kAvoided);
                int64 const plainMs = CastMsOf(kPlain);
                int64 const surgeMs = CastMsOf(kSurge);
                int64 const avoidedMs = CastMsOf(kAvoided);
                int64 const taken = read(kSurge, "rageBefore") - read(kSurge, "rageAfter");
                int64 const percent = plain.hits.size() == 1 && surge.hits.size() == 1
                                          ? PercentRatio(st, kSurge, surge.hits[0], kPlain, plain.hits[0])
                                          : -1;
                std::string const land = std::to_string(read(kBloodthirstStep, "ms")) + "/" + std::to_string(read(kBloodthirstStep, "charges"));
                std::string const value =
                    "land=" + land + ",plain=" + std::to_string(plainMs) + "/" + std::to_string(read(kPlain, "cost")) + "/" + plain.spells +
                    "/" + Word(plain.inBand) + ",surge=" + std::to_string(surgeMs) + "/" + std::to_string(taken) + "/" + surge.spells + "/" +
                    Word(surge.inBand) + ",percent=" + std::to_string(percent) + ",gone=" + std::to_string(read(kSurge, "bloodsurgeAfter")) +
                    ",avoid=" + std::to_string(avoidedMs) + "/" + avoided.spells + "/" + std::to_string(read(kAvoided, "asked")) + "/" +
                    OutcomeOf(read(kAvoided, "lastOutcome")) + "/" + std::to_string(read(kAvoided, "bloodsurgeAfter")) +
                    ",strike=" + std::to_string(read(kStrike, "buff")) + ",whirl=" + std::to_string(read(kWhirl, "buff"));
                bool const staged = m_weapon && read(kStage, "talent") == 1 && read(kStage, "known") == 1 &&
                                    read(kPlain, "cast") == int64(kSlam) && read(kBloodthirstStep, "cast") == int64(kBloodthirst) &&
                                    read(kSurge, "cast") == int64(kSlam) && read(kAvoided, "cast") == int64(kSlam) &&
                                    read(kAvoided, "put") == 1 && read(kAvoided, "bloodsurgeBefore") == 1 && avoidedMs == 0 &&
                                    read(kAvoided, "asked") == 1 && read(kAvoided, "lastOutcome") == int64(Combat::ForcedOutcome::Miss) &&
                                    read(kStrike, "cast") == int64(kHeroicStrike) && !AmountsIn(kStrike, kHeroicStrike).empty() &&
                                    read(kWhirl, "cast") == int64(kWhirlwind) && !AmountsIn(kWhirl, kWhirlwind).empty() &&
                                    read(kWhirl, "stance") == 1;
                if (!staged)
                {
                    return "INVALID(his two-hander did not hold, Bloodsurge or Slam was not his, a cast was not taken by the spellbook, the "
                           "avoided Slam was not instant, did not roll its miss once or had no buff to spend, a Heroic Strike or Whirlwind "
                           "hit did not land, or Berserker Stance was not entered; the notes name which: " + value + ")";
                }
                bool const ok = land == "10000/1" && plainMs == 1500 && read(kPlain, "cost") == 150 && plain.spells == "50782" &&
                                plain.inBand && surgeMs == 0 && taken == 0 && surge.spells == "50783" && surge.inBand && percent == 1200 &&
                                read(kSurge, "bloodsurgeAfter") == 0 && avoided.spells == "none" && read(kAvoided, "bloodsurgeAfter") == 0 &&
                                read(kStrike, "buff") == 0 && read(kWhirl, "buff") == 0;
                std::string const detail =
                    "a Bloodthirst hit that the proc lands on gives Bloodsurge's buff (10 s, one charge); the next Slam is instant and free, "
                    "casts 50783 (a weapon percent of 174 against 50782's 145, 1.200) and spends the buff, and so does a Slam whose own roll "
                    "misses (no hit follows); Heroic Strike and Whirlwind hits give none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kPlain, kBloodthirstStep, kSurge, kAvoided, kStrike, kWhirl,
                kSteps
            };

            /// His Bloodthirst at the Camel, every answer of Bloodsurge's chance armed to land. Kept in `reads`:
            /// `cast`, `buff` (held), `ms` (its length) and `charges` (-1 for none) of the buff, read in the act.
            void CastBloodthirst(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                DropForced();
                DropForcedProcs();
                ReadyFoe(p, camel, kFullRage);
                ReadyAgain(p, kBloodthirst);
                ForceCleanHit(p);
                ArmBloodsurge(p, true);
                reads["cast"] = int64(CastAsHandler(&p, kBloodthirst, &camel, uint8(k + 1)));
                p.Combat().AttackStop();
                reads["buff"] = Holds(&p, kBloodsurgeBuff);
                reads["ms"] = HolderMsOf(&p, kBloodsurgeBuff);
                reads["charges"] = ChargesOf(&p, kBloodsurgeBuff);
                m_rec.Note("his Bloodthirst at the Camel: cast " + std::to_string(reads["cast"]) + ", Bloodsurge's buff " +
                           std::to_string(reads["buff"]) + ", its length " + std::to_string(reads["ms"]) + " ms, its charges " +
                           std::to_string(reads["charges"]));
            }

            /// His `spell` (Heroic Strike or Whirlwind) at the Camel, a plain hit armed for each hit it rolls and every
            /// answer of Bloodsurge's chance armed to land. Kept in `reads`: `cast`, `asked` (the asks of Bloodsurge's
            /// chance the cast made) and `buff` (held right after).
            void CastSpecial(Player& p, Creature& camel, uint32 k, uint32 spell, std::map<std::string, int64>& reads)
            {
                DropForced();
                DropForcedProcs();
                ReadyFoe(p, camel, kFullRage);
                ReadyAgain(p, spell);
                ForceCleanHits(p, 2);
                ArmBloodsurge(p, true);
                size_t const mark = ForcedProcs::LogSize();
                reads["cast"] = int64(CastAsHandler(&p, spell, &camel, uint8(k + 1)));
                p.Combat().AttackStop();
                reads["asked"] = int64(ForcedProcs::LogSize() - mark);
                reads["buff"] = Holds(&p, kBloodsurgeBuff);
                m_rec.Note("his " + U(spell) + " at the Camel: cast " + std::to_string(reads["cast"]) + ", Bloodsurge's chance asked " +
                           std::to_string(reads["asked"]) + " times, its buff " + std::to_string(reads["buff"]));
            }

            bool m_weapon = false;              ///< the two-hander held in his main hand
        };
    }

    void RegisterWarriorBloodsurgeScenarios(Runner& r)
    {
        r.Register(new WarriorBloodsurge());
    }
}
