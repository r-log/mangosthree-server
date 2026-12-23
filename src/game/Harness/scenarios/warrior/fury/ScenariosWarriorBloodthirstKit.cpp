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
 * @file ScenariosWarriorBloodthirstKit.cpp @brief The scenario of what modifies Bloodthirst: Cruelty's critical chance,
 * Glyph of Bloodthirst's damage and Glyph of Bloody Healing's amount (1913).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1913 `warrior-bloodthirst-kit`: a level 85 human warrior in Battle Stance, staged as a Fury warrior
         * (FuryPath(), which holds Cruelty rank 2, 12852) with a one-hander in each hand and a Camel three yards ahead,
         * its armor taken to 0 by call. The first step reads the critical-chance spell modifier (operation 7) his
         * talents hold for Bloodthirst and for Heroic Strike, by call. Then he casts Bloodthirst three times at the
         * Camel, each cast made by call in the act of a wait (his rage set to the cost, 200 tenths, him and the Camel
         * held in combat, the cooldowns off, a plain hit forced), at the same attack power:
         *  1. with no glyph: the hit, and the amount the buff 23885 holds (the second effect's 500);
         *  2. with Glyph of Bloodthirst (58367: +10% damage, operation 0 on Bloodthirst's class mask) put on him by
         *     call at step 1's read, he its caster: the hit is 1.10 times the first (the armor, the attack power and
         *     every other done bonus are the same), the buff's amount is still 500;
         *  3. with Glyph of Bloody Healing (58369: +40%, operation 12, the second effect, on the same mask) put on him
         *     the same way at step 2's read: the buff's amount is 700.
         * Cruelty rank 2 reads +10 on Bloodthirst's critical chance (its mask holds the spell) and +0 on Heroic
         * Strike's.
         *
         * `bloodthirstKit`: `crit=<Bloodthirst>/<Strike>,glyph=<measured>/<wanted>,buff=<first>/<second>/<third>`
         * (the glyph's ratio in thousandths). OK at `crit=10/0,glyph=1100/1100,buff=500/500/700` (the measured ratio
         * within 1% of 1.10) on both trees: the modifiers reach the spell and its value by class mask and operation,
         * which the class row (warrior/fury/Bloodthirst.cpp) leaves as it was.
         */
        class WarriorBloodthirstKit : public WarriorBloodthirstScenario
        {
        public:
            WarriorBloodthirstKit() : WarriorBloodthirstScenario("warrior-bloodthirst-kit", 1913, "bloodthirstKit") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHeroicStrike }; }

            void AfterStage(Player& p) override
            {
                m_weapons = GiveDualWield(p);
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                // the three casts are made by call in the acts of steps 1 to 3, so these are waits of a cast's length
                return { Wait(500), Wait(kCastGapMs), Wait(kCastGapMs), Wait(kCastGapMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return BloodthirstPrints({
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58367: 49 fields, fnv 7871ecd3
{ 58367, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4398046511104 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58369: 26 fields, fnv 66f51b49
{ 58369, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 4398046511104 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                    // the glyph of the next cast, put on him by call with him as its caster
                    if (k == 1)
                    {
                        PutAura(p, kGlyphOfBloodthirst, p);
                        m_rec.Note("Glyph of Bloodthirst put on him by call: " + HolderOf(p, kGlyphOfBloodthirst));
                    }
                    else if (k == 2)
                    {
                        PutAura(p, kGlyphOfBloodyHealing, p);
                        m_rec.Note("Glyph of Bloody Healing put on him by call: " + HolderOf(p, kGlyphOfBloodyHealing));
                    }
                    return;
                }
                camel->SetArmor(0);
                if (k == 0)
                {
                    reads["crit"] = FlatModOf(*p, kBloodthirst, SPELLMOD_CRITICAL_CHANCE);
                    reads["critStrike"] = FlatModOf(*p, kHeroicStrike, SPELLMOD_CRITICAL_CHANCE);
                    reads["armor"] = int64(camel->GetArmor());
                    AddAttackPower(*p, kAddedAttackPower);
                    m_rec.Note("his critical-chance modifier: Bloodthirst " + std::to_string(reads["crit"]) + ", Heroic Strike " +
                               std::to_string(reads["critStrike"]) + "; the Camel's armor " + std::to_string(reads["armor"]) +
                               "; his attack power raised by " + U(uint32(kAddedAttackPower)) + " to " + U(uint32(AttackPowerOf(*p))));
                    return;
                }
                // in one act: held in combat, the cooldowns off, the rage at the cost, a plain hit armed, then the cast
                HoldInCombat(*p, *camel);
                ReadyAgain(*p, kBloodthirst);
                SetRage(*p, kCostRage);
                ForceCleanHit(*p);
                reads["cast"] = int64(CastAsHandler(p, kBloodthirst, camel, uint8(k + 1)));
                p->Combat().AttackStop();
                reads["amount"] = FirstAmountOf(p, kBloodthirstBuff);
                reads["ap"] = AttackPowerOf(*p);
                m_rec.Note("his Bloodthirst at the Camel: cast " + std::to_string(reads["cast"]) + ", attack power " + std::to_string(reads["ap"]) +
                           ", the buff's amount " + std::to_string(reads["amount"]));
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
                std::vector<int64> const firstHits = AmountsIn(1, kBloodthirst);
                std::vector<int64> const secondHits = AmountsIn(2, kBloodthirst);
                int64 const first = firstHits.empty() ? 0 : firstHits[0];
                int64 const second = secondHits.empty() ? 0 : secondHits[0];
                double const measured = first > 0 ? double(second) / double(first) : 0.0;
                int64 const crit = Kept(st, 0, "crit");
                int64 const critStrike = Kept(st, 0, "critStrike");
                int64 const buffFirst = Kept(st, 1, "amount");
                int64 const buffSecond = Kept(st, 2, "amount");
                int64 const buffThird = Kept(st, 3, "amount");
                std::string const value = "crit=" + std::to_string(crit) + "/" + std::to_string(critStrike) + ",glyph=" + Thousandths(measured) +
                                          "/" + Thousandths(kGlyphRatio) + ",buff=" + std::to_string(buffFirst) + "/" +
                                          std::to_string(buffSecond) + "/" + std::to_string(buffThird);
                bool const ok = crit == kCrueltyPoints && critStrike == 0 && first > 0 && second > 0 && Kept(st, 1, "ap") == Kept(st, 2, "ap") &&
                                NearTo(measured, kGlyphRatio, 1.0, 0.0) && buffFirst == kBuffAmount && buffSecond == kBuffAmount &&
                                buffThird == kGlyphBuffAmount && Kept(st, 1, "cast") == int64(kBloodthirst) &&
                                Kept(st, 2, "cast") == int64(kBloodthirst) && Kept(st, 3, "cast") == int64(kBloodthirst);
                std::string const detail =
                    "Cruelty rank 2 adds 10 to Bloodthirst's critical chance and nothing to Heroic Strike's; Glyph of Bloodthirst makes the "
                    "hit 1.10 times as great (" + std::to_string(first) + " then " + std::to_string(second) + " at attack power " +
                    std::to_string(Kept(st, 1, "ap")) + "); Glyph of Bloody Healing makes the buff's amount 700 instead of 500";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kGlyphOfBloodthirst = 58367;
            static constexpr uint32 kGlyphOfBloodyHealing = 58369;
            /// 23881's power cost in tenths of a rage: 200, 20 rage.
            static constexpr uint32 kCostRage = 200;
            /// Cruelty rank 2's critical chance points (12852's first effect, operation 7).
            static constexpr int64 kCrueltyPoints = 10;
            /// The buff's amount, as the second effect of 23881 holds it (500), and with the glyph's 40% (700).
            static constexpr int64 kBuffAmount = 500;
            static constexpr int64 kGlyphBuffAmount = 700;
            /// Glyph of Bloodthirst's +10% damage.
            static constexpr double kGlyphRatio = 1.10;
            static constexpr int32 kAddedAttackPower = 2000;
            static constexpr uint32 kCastGapMs = 2500;
            static constexpr uint32 kSteps = 4;

            bool m_weapons = false;
        };
    }

    void RegisterWarriorBloodthirstKitScenarios(Runner& r)
    {
        r.Register(new WarriorBloodthirstKit());
    }
}
