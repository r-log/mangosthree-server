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
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorChargeInCombat.cpp
 * @brief The scenario of Charge in combat and in Berserker Stance with Juggernaut's aura (1815).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Charge (100) and the spells it casts (7922, 109128, 34846), and of Juggernaut's three spells
        /// (64976, 65156, 96216), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& InCombatPrints()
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
// 64976: 72 fields, fnv 977fe999
{ 64976, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 275 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 65156: 26 fields, fnv 3efd672e
{ 65156, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 35651584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96216: 26 fields, fnv 542a8aa6
{ 96216, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35651584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1815 `warrior-charge-in-combat`: a level 85 human warrior, taught Charge (100), in Battle Stance, the Camel
         * kCamelYards yards in front of him. Two steps, kStepMs apart, each a wait whose act is his Charge at the Camel through
         * the cast handler's calls, the two of them in combat (he and the Camel put in combat with each other by call):
         *  1. as he is: Charge is refused, for a spell that cannot be used in combat (SPELL_FAILED_AFFECTING_COMBAT);
         *  2. Juggernaut's aura (64976) put on him by call, he the caster, and he in Berserker Stance, Charge's cooldown taken
         *     off by call first: Charge is accepted in combat and in that stance (the aura's effects 262 and 275, which
         *     SpellChecks.cpp reads), and its cooldown is the 15 s of the client's data less the 2 s of the aura's effect 2.
         *
         * `chargeInCombat`: `first=<refusal>,second=<accepted or the refusal>,stance=<name>,cooldown=<seconds>`. OK at
         * `first=affecting-combat,second=accepted,stance=berserker,cooldown=13` on the head. The master has the lift too (aura
         * 262 is read at SpellChecks.cpp:116) but its Charge is interrupted by the combat its own charge starts
         * (UnitCombat::SetInCombatState cancelled a non-combat spell still in its own cast, which sent SMSG_CAST_FAILED 42, the
         * interrupt, after the GO), so it reads `second=result42` (BUG): a BUG/OK pair, not OK on both trees; the Arms wave's Juggernaut
         * script (the crit charge of 65156, the shared cooldown of 96216) builds on the lift. `accepted` is the cast's own SMSG_SPELL_GO with no SMSG_CAST_FAILED of Charge
         * in the step's windows, whatever Charge casts in turn. The cooldown's store and its read both take the raw time(NULL)
         * (Unit.cpp:1342, Player.h:2198), so a 12 is the same 13 s read a second tick later and is taken as 13 only when the
         * clock has moved between the step's start and the read; a 12 with the clock still is a real 12 s cooldown (BUG).
         */
        class WarriorChargeInCombat : public WarriorProofScenario
        {
        public:
            WarriorChargeInCombat() : WarriorProofScenario("warrior-charge-in-combat", 1815, "chargeInCombat") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCharge }; }
            float TargetDistance() const override { return kCamelYards; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(InCombatPrints()); }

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
                if (k == 1)
                {
                    PutAura(p, kJuggernaut, p);
                    EnterStance(*p, kBerserkerStance);
                    p->Casting().RemoveSpellCooldown(kCharge, true);
                    m_rec.Note("Juggernaut's " + U(kJuggernaut) + " put on him by call, he the caster: " + HolderOf(p, kJuggernaut) +
                               "; he is in " + StanceName(p->GetShapeshiftForm()) + " stance, his cooldown of Charge taken off by call");
                }
                p->Combat().SetInCombatWith(camel);
                camel->Combat().SetInCombatWith(p);
                reads["inCombat"] = p->IsInCombat() ? 1 : 0;
                reads["stance"] = int64(p->GetShapeshiftForm());
                m_rec.Note(std::string("he is ") + (reads["inCombat"] ? "in combat" : "not in combat") + " and in " +
                           StanceName(p->GetShapeshiftForm()) + " stance; his " + U(kCharge) + " at the Camel");
                PlanExploration(st, camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                reads["clockBefore"] = int64(WorldClock::NowUnix());
                reads["cast"] = CastAsHandler(p, kCharge, camel, uint8(k + 1)) ? 1 : 0;
                reads["cooldown"] = int64(p->GetSpellCooldownDelay(kCharge));
                reads["clockAfter"] = int64(WorldClock::NowUnix());
                m_rec.Note("his cooldown of Charge, in seconds: " + std::to_string(reads["cooldown"]));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int32 const firstResult = CastFailedResult(0, kCharge);
                int32 const secondResult = CastFailedResult(1, kCharge);
                std::string const first = Refusal(firstResult);
                std::string const second = secondResult >= 0 ? Refusal(secondResult)
                                                             : (CastPathOf(1).go == kCharge ? std::string("accepted") : std::string("none"));
                std::string const stance = StanceName(ShapeshiftForm(Kept(st, 1, "stance")));
                int64 const cooldown = Kept(st, 1, "cooldown");
                bool const clockMoved = Kept(st, 1, "clockAfter") > Kept(st, 1, "clockBefore");
                std::string const value = "first=" + first + ",second=" + second + ",stance=" + stance + ",cooldown=" +
                                          std::to_string(cooldown);
                bool const ok = Kept(st, 0, "inCombat") == 1 && Kept(st, 1, "inCombat") == 1 &&
                                firstResult == SPELL_FAILED_AFFECTING_COMBAT && second == "accepted" &&
                                Kept(st, 1, "stance") == int64(FORM_BERSERKERSTANCE) && (cooldown == 13 || (cooldown == 12 && clockMoved));
                std::string const detail =
                    "in combat Charge is refused until Juggernaut's aura (64976) is on him, and then it is accepted in combat and in "
                    "Berserker Stance, with the 15 s cooldown of the client's data cut by the aura's 2 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCharge = 100;
            static constexpr uint32 kJuggernaut = 64976;
            static constexpr float kCamelYards = 20.0f;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSteps = 2;

            /// A cast refusal's name as this scenario's line prints it.
            static std::string Refusal(int32 result)
            {
                return result == SPELL_FAILED_AFFECTING_COMBAT ? std::string("affecting-combat") : RefusalName(result);
            }
        };
    }

    void RegisterWarriorChargeInCombatScenarios(Runner& r)
    {
        r.Register(new WarriorChargeInCombat());
    }
}
