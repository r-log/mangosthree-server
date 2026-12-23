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
 * @file ScenariosWarriorBattleTranceBloodthirst.cpp @brief The scenario of Battle Trance from Bloodthirst's hit: the
 * buff it gives, the abilities that spend it and the ones that do not (1914).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1914 `warrior-battle-trance-bloodthirst`: a level 85 human warrior, staged as a Fury warrior (FuryPath())
         * with a one-hander in each hand, taught Battle Trance rank 3 (85742, a Fury rank taught by its spell: the
         * passive only, 15 percent to proc), Pummel (6552), Whirlwind (1680) and Heroic Strike (78), and a Camel three
         * yards ahead. He and the Camel are held in combat in each act (rage decays only out of combat, and a cast
         * regenerates before its cost is taken). Every cast is made by call in the act of a wait; the proc of Battle
         * Trance is answered by the proc seam (ForceProc: the cast end of Bloodthirst and its hit ask the chance;
         * the cast end of its buff does not, its events carrying the positive-spell flag, which 85742 does not take;
         * four answers are armed and the rest dropped after the cast), the hit of each
         * Bloodthirst a plain hit:
         *  1. Bloodthirst in Battle Stance, the roll landed: Battle Trance's buff (12964: one charge, 15000 ms) is on
         *     him; he then enters Berserker Stance (Whirlwind needs it);
         *  2. Pummel (10 rage, rage 60): it costs its rage, and the buff stays on him (12964's class mask leaves Pummel
         *     out);
         *  3. Death Wish (10 rage, rage 60, its cooldown off): it costs its rage, and the buff stays (its mask leaves
         *     it out);
         *  4. Whirlwind (rage 60, its cooldown off): it costs nothing (the buff's -100% on the cost, the mask holds it)
         *     and spends the buff's one charge at its cast end;
         *  5. Bloodthirst, the roll failed: no buff;
         *  6. Bloodthirst, the roll landed: the buff again;
         *  7. Heroic Strike (rage 60): it costs nothing, and the buff is gone.
         *
         * The client's text of Battle Trance reads "Your Bloodthirst, Mortal Strike and Shield Slam hits have a $h%
         * chance to make your next special attack that costs more than 5 Rage consume no Rage": 12964 holds -100% on
         * the cost operation (class mask [0x266040e2, 0x5040e664, 0x1]: Heroic Strike and Whirlwind in, Pummel and
         * Death Wish out) with one charge. Bloodthirst's own buff (23885) heals from the hits of Whirlwind and Heroic
         * Strike here, which the scenario does not judge. With the database row of Rel22_16_039 (world 22.16.039) the
         * proc starts from Bloodthirst, Mortal Strike and Shield Slam hits only.
         *
         * `tranceBloodthirst`: `land=<buff after the first Bloodthirst: length ms/charges>,pummel=<rage before>/<rage
         * after>/<buff 0|1>,wish=<rage before>/<rage after>/<buff 0|1>,whirlwind=<rage before>/<rage after>/<buff 0|1>,
         * fail=<buff 0|1>,again=<buff 0|1>,strike=<rage before>/<rage after>/<buff 0|1>` (the rage in tenths). OK at
         * `land=15000/1,pummel=600/500/1,wish=600/500/1,whirlwind=600/600/0,fail=0,again=1,strike=600/600/0` on both
         * trees on world 22.16.039.
         */
        class WarriorBattleTranceBloodthirst : public WarriorBloodthirstScenario
        {
        public:
            WarriorBattleTranceBloodthirst()
                : WarriorBloodthirstScenario("warrior-battle-trance-bloodthirst", 1914, "tranceBloodthirst") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBattleTranceRank3, kPummel, kWhirlwind, kHeroicStrike }; }

            void AfterStage(Player& p) override
            {
                m_weapons = GiveDualWield(p);
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                // one cast a step by call, in the act; the buff lasts 15 s and the steps are 2.2 s apart
                std::vector<Step> steps;
                for (uint32 step = 0; step < kSteps; ++step)
                {
                    steps.push_back(Wait(kCastGapMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return BloodthirstPrints({
// 85742: 26 fields, fnv 8757486b
{ 85742, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12964 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12964: 26 fields, fnv 5fc04b5d
{ 12964, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 5782875239358677218 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1680: 72 fields, fnv a49cb74a
{ 1680, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 44949 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.EffectIndex", 2 } } },
// 44949: 49 fields, fnv cde1b4d1
{ 44949, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6552: 26 fields, fnv 4daf6710
{ 6552, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                    return;
                }
                // he and the Camel in combat first, then the rage set, the cooldowns off and every outcome and proc
                // answer armed
                HoldInCombat(*p, *camel);
                DropForced();
                DropForcedProcs();
                switch (k)
                {
                    case kLandStep:
                    case kFailStep:
                    case kAgainStep:
                        CastBloodthirst(k, *p, *camel, k != kFailStep, reads);
                        break;
                    case kPummelStep:
                        CastRagePaid(k, *p, *camel, kPummel, reads);
                        break;
                    case kWishStep:
                        CastRagePaid(k, *p, *camel, kDeathWish, reads);
                        break;
                    case kWhirlwindStep:
                        CastRagePaid(k, *p, *camel, kWhirlwind, reads);
                        break;
                    case kStrikeStep:
                        CastRagePaid(k, *p, *camel, kHeroicStrike, reads);
                        break;
                    default:
                        break;
                }
                reads["trance"] = Holds(p, kBuff);
                reads["length"] = int64(HolderDuration(p, kBuff));
                reads["charges"] = ChargesOf(p, kBuff);
                m_rec.Note("Battle Trance's buff " + std::string(reads["trance"] ? "on him" : "not on him") + ", its length " +
                           std::to_string(reads["length"]) + " ms, its charges " + std::to_string(reads["charges"]));
                if (k == kLandStep)
                {
                    // Whirlwind needs Berserker Stance; a switch trims the rage, which each cast sets again
                    m_rec.Note(std::string("he enters Berserker Stance: ") + (EnterStance(*p, kBerserkerStance) ? "in it" : "not in it"));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapons)
                {
                    return "INVALID(his one-hander did not hold in each hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const land = std::to_string(Kept(st, kLandStep, "length")) + "/" + std::to_string(Kept(st, kLandStep, "charges"));
                std::string const pummel = Paid(st, kPummelStep);
                std::string const wish = Paid(st, kWishStep);
                std::string const whirlwind = Paid(st, kWhirlwindStep);
                std::string const strike = Paid(st, kStrikeStep);
                int64 const fail = Kept(st, kFailStep, "trance");
                int64 const again = Kept(st, kAgainStep, "trance");
                std::string const value = "land=" + land + ",pummel=" + pummel + ",wish=" + wish + ",whirlwind=" + whirlwind + ",fail=" +
                                          std::to_string(fail) + ",again=" + std::to_string(again) + ",strike=" + strike;
                bool const lands = Kept(st, kLandStep, "trance") == 1 && Kept(st, kLandStep, "length") == kBuffMs && Kept(st, kLandStep, "charges") == 1;
                bool const kept = Spent(st, kPummelStep) == kPummelRage && Kept(st, kPummelStep, "trance") == 1 &&
                                  Spent(st, kWishStep) == kDeathWishRage && Kept(st, kWishStep, "trance") == 1;
                bool const spends = Spent(st, kWhirlwindStep) == 0 && Kept(st, kWhirlwindStep, "trance") == 0 && Spent(st, kStrikeStep) == 0 &&
                                  Kept(st, kStrikeStep, "trance") == 0;
                bool const casts = Kept(st, kLandStep, "cast") == int64(kBloodthirst) && Kept(st, kPummelStep, "cast") == int64(kPummel) &&
                                   Kept(st, kWishStep, "cast") == int64(kDeathWish) && Kept(st, kWhirlwindStep, "cast") == int64(kWhirlwind) &&
                                   Kept(st, kFailStep, "cast") == int64(kBloodthirst) && Kept(st, kAgainStep, "cast") == int64(kBloodthirst) &&
                                   Kept(st, kStrikeStep, "cast") == int64(kHeroicStrike);
                bool const ok = lands && kept && spends && casts && CastFailedResult(kFailStep, kBloodthirst) == -1 &&
                                fail == 0 && again == 1;
                std::string const detail =
                    "a Bloodthirst hit that the proc lands on gives Battle Trance's buff (12964, 15 s, one charge); Pummel and Death Wish (10 "
                    "rage each, outside the buff's class mask) cost their rage and leave it; Whirlwind (25 rage) costs nothing and spends the "
                    "charge; a hit whose roll fails gives none; after a new land Heroic Strike (30 rage) costs nothing and the buff is gone";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Battle Trance rank 3 (85742: the proc, 15 percent) and the buff it casts (12964: -100% on the cost, one
            /// charge, 15000 ms).
            static constexpr uint32 kBattleTranceRank3 = 85742;
            static constexpr uint32 kBuff = 12964;
            static constexpr int64 kBuffMs = 15000;
            static constexpr uint32 kPummel = 6552;
            static constexpr uint32 kDeathWish = 12292;
            static constexpr uint32 kWhirlwind = 1680;
            /// The rage the casts cost, in tenths, from their power costs: Pummel 100, Death Wish 100.
            static constexpr int64 kPummelRage = 100;
            static constexpr int64 kDeathWishRage = 100;
            /// Bloodthirst's cost, 200 tenths, and the rage each other cast starts from.
            static constexpr uint32 kBloodthirstRage = 200;
            static constexpr uint32 kStartRage = 600;
            /// How many answers are armed for a Bloodthirst's proc rolls: its cast end and its hit take one each, the
            /// rest are spares.
            static constexpr uint32 kAnswers = 4;
            static constexpr uint32 kLandStep = 0;
            static constexpr uint32 kPummelStep = 1;
            static constexpr uint32 kWishStep = 2;
            static constexpr uint32 kWhirlwindStep = 3;
            static constexpr uint32 kFailStep = 4;
            static constexpr uint32 kAgainStep = 5;
            static constexpr uint32 kStrikeStep = 6;
            static constexpr uint32 kSteps = 7;
            static constexpr uint32 kCastGapMs = 2200;

            /// His Bloodthirst at the Camel: the cooldowns off, rage for it, a plain hit, and `lands` armed for each
            /// ask of Battle Trance's chance; the answers no roll took are dropped after the cast.
            void CastBloodthirst(uint32 k, Player& p, Creature& camel, bool lands, std::map<std::string, int64>& reads)
            {
                ReadyAgain(p, kBloodthirst);
                SetRage(p, kBloodthirstRage);
                ForceCleanHit(p);
                for (uint32 answer = 0; answer < kAnswers; ++answer)
                {
                    ForceProc(p, kBattleTranceRank3, lands);
                }
                reads["cast"] = int64(CastAsHandler(&p, kBloodthirst, &camel, uint8(k + 1)));
                p.Combat().AttackStop();
                DropForcedProcs();
            }

            /// His cast of `spell` at the Camel with rage set to kStartRage, the cooldown off and a plain hit forced
            /// for each of his two hands; the rage before and after kept.
            void CastRagePaid(uint32 k, Player& p, Creature& camel, uint32 spell, std::map<std::string, int64>& reads)
            {
                ReadyAgain(p, spell);
                SetRage(p, kStartRage);
                ForceCleanHits(p, 2);
                reads["before"] = int64(p.GetPower(POWER_RAGE));
                reads["cast"] = int64(CastAsHandler(&p, spell, &camel, uint8(k + 1)));
                p.Combat().AttackStop();
                reads["after"] = int64(p.GetPower(POWER_RAGE));
                m_rec.Note("his " + U(spell) + " at the Camel: cast " + std::to_string(reads["cast"]) + ", rage " + std::to_string(reads["before"]) +
                           " before and " + std::to_string(reads["after"]) + " after");
            }

            /// The rage step k took: before less after; -1 when it kept none.
            static int64 Spent(St const& st, uint32 k)
            {
                int64 const before = Kept(st, k, "before");
                int64 const after = Kept(st, k, "after");
                return before >= 0 && after >= 0 ? before - after : -1;
            }

            /// `<rage before>/<rage after>/<buff on him 0|1>` of step k, as the line prints it.
            static std::string Paid(St const& st, uint32 k)
            {
                return std::to_string(Kept(st, k, "before")) + "/" + std::to_string(Kept(st, k, "after")) + "/" + std::to_string(Kept(st, k, "trance"));
            }

            bool m_weapons = false;
        };
    }

    void RegisterWarriorBattleTranceBloodthirstScenarios(Runner& r)
    {
        r.Register(new WarriorBattleTranceBloodthirst());
    }
}
