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
#include "Opcodes.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorSecondWind.cpp
 * @brief The scenario of Second Wind: the buff a stun or a root casts, its rage and its heal with and without Field
 * Dressing, the snare that casts none, and the second stun that renews the buff (1875).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him and of what the scenario casts or reads: Mortal Strike
        /// (12294), Anger Management (12296), Two-Handed Weapon Specialization (12712), Strikes of Opportunity (76838),
        /// War Academy rank 3 (84572), Blitz rank 2 (80977), Second Wind's two ranks (29834, 29838) and their buffs (29841,
        /// 29842), Field Dressing's two ranks (84579, 84580), and the Camel's Charge Stun (7922), Frost Nova (122) and
        /// Hamstring (1715), as prints.py writes them from the client data; the base prints (the stances, Defensive State,
        /// Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& SecondWindPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12712: 26 fields, fnv c15687bd
{ 12712, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76838: 49 fields, fnv d9a90c41
{ 76838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074580685 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 220 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 80977: 49 fields, fnv 9d454427
{ 80977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 29834: 26 fields, fnv 3e6620be
{ 29834, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29838: 26 fields, fnv 3e6620be
{ 29838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29841: 49 fields, fnv f2c9a779
{ 29841, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 29842: 49 fields, fnv 8d7c5f42
{ 29842, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84579: 72 fields, fnv 642c4568
{ 84579, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84580: 72 fields, fnv 7ce72c5f
{ 84580, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 7922: 26 fields, fnv 4fd159da
{ 7922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1875 `warrior-second-wind`: a level 85 human warrior in Battle Stance with a two-hander and maximum health 150000
         * (StageMaxHealth), staged as an Arms warrior with Second Wind rank 2 (29838: the buff 29842, 10000 ms, a rage tick
         * of 40 and a heal tick of 5 percent over its five ticks, every 2000 ms; the talent is tier 1 and War Academy rank 3
         * with Blitz rank 2 are the five points it asks for), rage 0 and his health at half, and a Camel three yards ahead,
         * whose own casts at him are EnemyCastsAt's (the hit made certain):
         *  1. the Camel's Charge Stun (7922): 29842 on him for its whole 10000 ms at the cast, and five ticks of rage and
         *     of heal in the 11 s that follow (the energize logs carry the power, the heal logs do not);
         *  2. Field Dressing rank 2 (84580) put on him by call, he its caster (a talent put on by call: rule 22 of the
         *     Warlock round), then the same stun: the heal's amount takes the +20% once, from the caster's DoT operation
         *     (SecondWindAmount; the buffs have no damage class, so the done step never applies it), and the tick the 6%
         *     healing received once;
         *  3. the Camel's Frost Nova (122), whose second effect roots him: a proc (the buff held after the cast);
         *  4. the Camel's Hamstring (1715), whose aura slows him: no proc (a snare is neither a stun nor a root);
         *  5. the stun again, 3 s on, while the first buff runs: the one holder is replaced by the same caster's new one
         *     (CarryPeriodicTimers), which lasts its 10000 ms plus the old holder's time to its next tick, read in the
         *     same act just before the cast.
         * Each cast's own auras and the buff are taken off him before the next cast. His health is kept below its maximum
         * so that the heal ticks send their logs (a tick at the maximum sends none).
         *
         * Second Wind's text: "$29841s2% of your total health over $29841d": rank 2's 5% over five ticks is 1% of his
         * maximum health a tick, 1500 at 150000. Field Dressing (84580: effect 1 and effect 2 each +20% on the mask word
         * 0x8000000 the buffs carry, the first on the damage operation and the second on the DoT operation) reaches a
         * periodic heal through the DoT operation alone (UnitCombat::SpellHealingBonusDone), but the buffs' damage class is none and
         * that function returns before the step, so SecondWindAmount applies the operation once; with the +6% healing
         * received (effect 0) at the tick the tick is 1500 x 1.2 x 1.06 = 1908, the engine's rounding one point either side.
         *
         * `secondWind`: `stun=<buff>/<time left at the cast>,rage=<a tick's rage>x<ticks>,heal=<tick>,fd=<tick>,
         * root=<proc/none>,snare=<proc/none>,reproc=<time left after the second stun>/<the old holder's time to its next
         * tick>`. OK at `stun=29842/10000,rage=40x5,heal=1500,fd=1908,root=proc,snare=none,reproc=10<n>/<n>` (the Field
         * Dressing tick 1907 to 1909; the time left is 10000 plus the n the old holder had, n about 900 to 1000 after the
         * 3 s of step 4) on the head; the master's buff heals its flat 5 a tick whatever his health (heal=5 and fd=5: BUG;
         * its reproc reads as the head's, the engine's carry is the same).
         */
        class WarriorSecondWind : public WarriorProofScenario
        {
        public:
            WarriorSecondWind() : WarriorProofScenario("warrior-second-wind", 1875, "secondWind") {}

        protected:
            bool TakesDamage() const override { return true; }
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ArmsTalents({ kWarAcademyRank3, kBlitzRank2, kSecondWindRank2 });
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kBuffWindowMs));       // k0: the first stun at its act; the five ticks follow
                steps.push_back(Wait(kBuffWindowMs));       // k1: Field Dressing, then the second stun at its act
                steps.push_back(Wait(1500));                // k2: Frost Nova
                steps.push_back(Wait(1500));                // k3: Hamstring
                steps.push_back(Wait(3000));                // k4: the stun, its buff running for 3 s
                steps.push_back(Wait(600));                 // k5: the second stun at its act
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SecondWindPrints(); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_maxHealth = StageMaxHealth(p, kHealth);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped") + "; maximum health " + U(m_maxHealth));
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
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k != 5)
                {
                    Clean(*p);          // the second stun of step 5 meets the buff step 4 put on
                }
                p->SetHealth(p->GetMaxHealth() / 2);
                SetRage(*p, 0);
                switch (k)
                {
                    case 0:
                    case 1:
                        if (k == 1)
                        {
                            PutAura(p, kFieldDressingRank2, p);
                            reads["fieldDressing"] = Holds(p, kFieldDressingRank2);
                            m_rec.Note("Field Dressing rank 2 put on him by call, he its caster: " + HolderOf(p, kFieldDressingRank2));
                        }
                        Stun(*p, *camel, reads);
                        break;
                    case 2:
                        Enemy(*p, *camel, kFrostNova, reads);
                        break;
                    case 3:
                        Enemy(*p, *camel, kHamstring, reads);
                        break;
                    case 4:
                        Stun(*p, *camel, reads);
                        break;
                    case 5:
                    {
                        // the second stun while the first buff runs: the running holder's time to its next tick (effect 1's
                        // periodic timer, read in this act before the cast), then its time left after the cast and how many holders
                        SpellAuraHolder* const running = p->Auras().GetSpellAuraHolder(kBuff);
                        Aura* const heal = running ? running->GetAuraByEffectIndex(kHealEffect) : NULL;
                        reads["nextTick"] = heal ? int64(heal->GetPeriodicTimer()) : -1;
                        EnemyCastsAt(*camel, *p, kStun);
                        p->Auras().RemoveAurasDueToSpell(kStun);
                        SpellAuraHolder* const buff = p->Auras().GetSpellAuraHolder(kBuff);
                        reads["held"] = buff ? 1 : 0;
                        reads["left"] = buff ? int64(buff->GetAuraDuration()) : -1;
                        m_rec.Note("after the second stun: " + HolderOf(p, kBuff) + ", " + std::to_string(reads["left"]) +
                                   " ms left; the old holder's time to its next tick " + std::to_string(reads["nextTick"]) + " ms");
                        break;
                    }
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<Tick> const first = TicksOf(0);
                std::vector<Tick> const withFieldDressing = TicksOf(1);
                int64 const rageTick = FirstAmount(first, true);
                uint32 const rageTicks = Count(first, true);
                int64 const heal = FirstAmount(first, false);
                int64 const fd = FirstAmount(withFieldDressing, false);
                bool const stunned = Kept(st, 0, "held") == 1;
                int64 const left = Kept(st, 0, "left");
                bool const root = Kept(st, 2, "held") == 1;
                bool const snare = Kept(st, 3, "held") == 1;
                int64 const reproc = Kept(st, 5, "left");
                int64 const nextTick = Kept(st, 5, "nextTick");
                // the tick the texts and the data give at the maximum health the hook read, in the act of each stun
                int64 const wantHeal = Kept(st, 0, "maxHealth") / 100;
                int64 const wantFd = int64(double(Kept(st, 1, "maxHealth") / 100 * 12 / 10) * 1.06);
                std::string const value = std::string("stun=") + (stunned ? U(kBuff) : "0") + "/" + std::to_string(left) + ",rage=" +
                                          std::to_string(rageTick) + "x" + U(rageTicks) + ",heal=" + std::to_string(heal) + ",fd=" +
                                          std::to_string(fd) + ",root=" + (root ? "proc" : "none") + ",snare=" + (snare ? "proc" : "none") +
                                          ",reproc=" + std::to_string(reproc) + "/" + std::to_string(nextTick);
                bool const ok = stunned && left == 10000 && rageTick == 40 && rageTicks == 5 && Count(first, false) == 5 &&
                                Kept(st, 1, "fieldDressing") == 1 && Kept(st, 1, "held") == 1 && Count(withFieldDressing, false) == 5 &&
                                heal == wantHeal && fd >= wantFd - 1 && fd <= wantFd + 1 && root && !snare && nextTick > 0 && nextTick <= 2000 &&
                                reproc == 10000 + nextTick &&
                                Kept(st, 5, "held") == 1;
                std::string const detail =
                    "a stun puts Second Wind rank 2's buff on him for 10000 ms, five ticks of 40 rage and of 1% of his maximum health, "
                    "with Field Dressing the heal tick is 1.2 x 1.06 of that, each taken once; a root casts it, a snare does not, and a "
                    "second stun replaces the holder with one of 10000 ms plus the old holder's time to its next tick";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// One tick of the buff as the combat log gives it.
            struct Tick
            {
                int64 amount = 0;
                bool crit = false;
                bool energize = false;
            };

            /// The ticks of the buff he made in step k's windows, in order. The energize logs end with the power they
            /// fill; the heal logs carry the amount, the crit flag, the absorb and the overheal.
            std::vector<Tick> TicksOf(uint32 k) const
            {
                std::vector<Tick> ticks;
                std::string const head = "tick self.tick." + U(kBuff) + "=";
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> const fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &logs[i]->payload[0],
                                                                                       logs[i]->payload.size(), m_rec.Roles());
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            unsigned amount = 0, crit = 0;
                            if (fields[f].compare(0, head.size(), head) == 0 &&
                                sscanf(fields[f].c_str() + head.size(), "%u/%u", &amount, &crit) == 2)
                            {
                                Tick tick;
                                tick.amount = amount;
                                tick.crit = crit != 0;
                                tick.energize = fields[f].find(" power=") != std::string::npos;
                                ticks.push_back(tick);
                            }
                        }
                    }
                }
                return ticks;
            }

            /// The ticks of the energize (`energize` true) or of the heal.
            static uint32 Count(std::vector<Tick> const& ticks, bool energize)
            {
                uint32 count = 0;
                for (size_t i = 0; i < ticks.size(); ++i)
                {
                    count += ticks[i].energize == energize ? 1 : 0;
                }
                return count;
            }

            /// The amount of the first tick of the energize or of the heal that is no crit; -1 for none.
            static int64 FirstAmount(std::vector<Tick> const& ticks, bool energize)
            {
                for (size_t i = 0; i < ticks.size(); ++i)
                {
                    if (ticks[i].energize == energize && !ticks[i].crit)
                    {
                        return ticks[i].amount;
                    }
                }
                return -1;
            }

            /// Every aura the scenario's casts leave on him taken off.
            static void Clean(Player& p)
            {
                for (uint32 spell : { kBuff, kStun, kFrostNova, kHamstring })
                {
                    p.Auras().RemoveAurasDueToSpell(spell);
                }
            }

            /// The Camel's Charge Stun at him: the buff read at the cast, the stun taken off him.
            void Stun(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                EnemyCastsAt(camel, p, kStun);
                p.Auras().RemoveAurasDueToSpell(kStun);
                SpellAuraHolder* const buff = p.Auras().GetSpellAuraHolder(kBuff);
                reads["held"] = buff ? 1 : 0;
                reads["left"] = buff ? int64(buff->GetAuraDuration()) : -1;
                reads["maxHealth"] = int64(p.GetMaxHealth());       // what the hook read when it made the buff
                m_rec.Note("after the Camel's stun: " + HolderOf(&p, kBuff) + ", " + std::to_string(reads["left"]) + " ms left; his health " +
                           U(p.GetHealth()) + "/" + U(p.GetMaxHealth()));
            }

            /// The Camel's `spell` at him: the buff read after the cast, the spell's own aura taken off him.
            void Enemy(Player& p, Creature& camel, uint32 spell, std::map<std::string, int64>& reads)
            {
                EnemyCastsAt(camel, p, spell);
                bool const landed = p.Auras().HasAura(spell);
                p.Auras().RemoveAurasDueToSpell(spell);
                reads["landed"] = landed ? 1 : 0;
                reads["held"] = Holds(&p, kBuff);
                m_rec.Note("after the Camel's " + U(spell) + " (" + (landed ? "landed" : "did not land") + "): " + HolderOf(&p, kBuff));
            }

            static constexpr uint32 kBuff = 29842;                      ///< rank 2's buff: aura 24 bp 40, aura 8 bp 5, every 2000 ms, 10000 ms
            static constexpr uint32 kStun = 7922;                       ///< Charge Stun: aura 12
            static constexpr uint32 kFrostNova = 122;                   ///< Frost Nova: aura 26 (a root) on its second effect
            static constexpr uint32 kHamstring = 1715;                  ///< Hamstring: aura 33 (a snare)
            static constexpr uint32 kWarAcademyRank3 = 84572;           ///< War Academy (10134), rank 3
            static constexpr uint32 kBlitzRank2 = 80977;                ///< Blitz (9664), rank 2: with War Academy the five points of tier 0
            static constexpr uint32 kSecondWindRank2 = 29838;           ///< Second Wind (8190), rank 2: tier 1
            static constexpr SpellEffectIndex kHealEffect = EFFECT_INDEX_1;     ///< the buff's heal effect: its own period
            static constexpr uint32 kFieldDressingRank2 = 84580;        ///< Field Dressing (11163), rank 2: put on by call
            static constexpr uint32 kHealth = 150000;
            static constexpr uint32 kBuffWindowMs = 11000;              ///< the buff's 10000 ms and a margin
            static constexpr size_t kSteps = 6;

            bool m_weapon = false;
            uint32 m_maxHealth = 0;
        };
    }

    void RegisterWarriorSecondWindScenarios(Runner& r)
    {
        r.Register(new WarriorSecondWind());
    }
}
