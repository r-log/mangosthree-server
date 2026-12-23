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
 * @file ScenariosWarriorCharge.cpp
 * @brief The scenario of a warrior's Charge (1814): the stun, the rage and the speed of the cast.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Charge (100) and the spells it casts, Charge Stun (7922), Charge Rage Bonus (109128) and the
        /// old rage energize (34846), and of Charge's two glyphs (58097, 58355), as prints.py writes them from the client
        /// data.
        std::vector<SpellPrint> const& ChargePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 100: 49 fields, fnv e3496402
{ 100, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 36 }, { "eff1.EffectRadiusIndex_1", 36 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7922: 26 fields, fnv 4fd159da
{ 7922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109128: 49 fields, fnv bf83a848
{ 109128, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34846: 26 fields, fnv 17b30654
{ 34846, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58097: 26 fields, fnv 1e9490d7
{ 58097, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 16777217 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58355: 49 fields, fnv c721035a
{ 58355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1814 `warrior-charge`: a level 85 human warrior, out of combat in Battle Stance with no rage, taught Charge
         * (100), the Camel kCamelYards yards in front of him. One step, a wait whose act is his Charge at the Camel through
         * the cast handler's calls, read kReadMs after.
         *
         * `charge`: `stun=<7922 held on the Camel 1 or 0>/<its duration in ms>,rage=<the energize amount>/<109128 held on him
         * 1 or 0>/<its duration in ms>,old=<34846's energize 1 or 0>,speed=<yards a second>`, where the energize amount is
         * the first SMSG_SPELLENERGIZELOG of 109128 in the step's windows, else of 34846, `none` for neither; speed is the
         * first SMSG_MONSTER_MOVE of his in the windows, its 3D leg over its MoveTime, rounded. Retail (the retail 4.3.4
         * sniff, build 15595, 2012-05-28, packets 48621 to 48631, 83 of 83 Charges): Charge Stun for 1.5 s and Charge Rage
         * Bonus for 15 rage and 6 s of no decay in the same burst as the cast, the spline at 22.9 to 28.1 yards a second,
         * the median 27.7. OK at `stun=1/1500,rage=150/1/6000,old=0,speed=28` (the speed within half a yard of 28). Master
         * reads `stun=0/-1,rage=150/0/-1,old=1,speed=24` (BUG): no stun, the rage through 34846 with no decay hold, and the
         * charge's own 24.
         *
         * The Camel is staged at level 81 (TargetLevel), four below him: Charge Stun (7922) is a magic spell (DefenseType 1),
         * so SpellHitResult rolls MagicSpellHitResult, which misses a level 85 Camel 4% of the time; against a level 81 one
         * the base chance is 96 + 4 and clamps to 100%, `tmp` is 0 and no roll can miss. Nothing else this scenario reads
         * rests on the Camel's level (no melee roll is judged; the creature's flat 5% dodge of a lower level never enters).
         */
        class WarriorCharge : public WarriorMoveScenario
        {
        public:
            WarriorCharge() : WarriorMoveScenario("warrior-charge", 1814, "charge") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCharge }; }
            float TargetDistance() const override { return kCamelYards; }
            uint32 TargetLevel() const override { return kCamelLevel; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(ChargePrints()); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    m_rec.Note("he is in battle stance with " + U(p->GetPower(POWER_RAGE)) + " rage, out of combat; his " +
                               U(kCharge) + " at the Camel");
                    PlanExploration(st, camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                    reads["cast"] = CastAsHandler(p, kCharge, camel, uint8(k + 1)) ? 1 : 0;
                    return;
                }
                SpellAuraHolder* stun = camel->Auras().GetSpellAuraHolder(kChargeStun);
                SpellAuraHolder* bonus = p->Auras().GetSpellAuraHolder(kChargeRageBonus);
                reads["stun"] = stun ? 1 : 0;
                reads["stunMs"] = stun ? stun->GetAuraMaxDuration() : -1;
                reads["bonus"] = bonus ? 1 : 0;
                reads["bonusMs"] = bonus ? bonus->GetAuraMaxDuration() : -1;
                m_rec.Note("the Camel's " + U(kChargeStun) + ": " + HolderOf(camel, kChargeStun) + "; his " + U(kChargeRageBonus) +
                           ": " + HolderOf(p, kChargeRageBonus));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string const bonusAmount = EnergizeAmounts(0, kChargeRageBonus);
                std::string const oldAmount = EnergizeAmounts(0, kOldRage);
                std::string const amount = !bonusAmount.empty() ? bonusAmount : (!oldAmount.empty() ? oldAmount : std::string("none"));
                MoveRead const move = MoveIn(0, st.player);
                int64 const refused = CastFailedResult(0, kCharge);
                std::string const value = "stun=" + std::to_string(Kept(st, 0, "stun")) + "/" + std::to_string(Kept(st, 0, "stunMs")) +
                                          ",rage=" + amount + "/" + std::to_string(Kept(st, 0, "bonus")) + "/" +
                                          std::to_string(Kept(st, 0, "bonusMs")) + ",old=" + (oldAmount.empty() ? "0" : "1") +
                                          ",speed=" + WholeText(move.read, move.speed);
                bool const ok = Kept(st, 0, "cast") == 1 && refused < 0 && Kept(st, 0, "stun") == 1 &&
                                Kept(st, 0, "stunMs") == 1500 && amount == "150" && Kept(st, 0, "bonus") == 1 &&
                                Kept(st, 0, "bonusMs") == 6000 && oldAmount.empty() && move.read &&
                                Within(move.speed, kRetailSpeed, kSpeedSlack);
                std::string const detail =
                    "Charge stuns the Camel for 1.5 s (7922) and gives 15 rage and 6 s of no decay through 109128, with no 34846, and "
                    "its spline runs at 28 yards a second (within half a yard); the spline read " +
                    (move.read ? TenthsText(true, move.speed) + " yards a second over " + TenthsText(true, move.leg) + " yards in " +
                                     U(move.durationMs) + " ms"
                               : std::string("not at all"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCharge = 100;
            static constexpr uint32 kChargeStun = 7922;
            static constexpr uint32 kChargeRageBonus = 109128;
            static constexpr uint32 kOldRage = 34846;
            static constexpr float kCamelYards = 20.0f;
            static constexpr uint32 kCamelLevel = 81;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSteps = 1;
            static constexpr float kRetailSpeed = 28.0f;
            static constexpr float kSpeedSlack = 0.5f;
        };
    }

    void RegisterWarriorChargeScenarios(Runner& r)
    {
        r.Register(new WarriorCharge());
    }
}
