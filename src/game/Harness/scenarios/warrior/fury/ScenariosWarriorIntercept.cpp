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
 * @file ScenariosWarriorIntercept.cpp
 * @brief The scenario of a warrior's Intercept (1816): the stun with and without Glyph of Intercept, and the speed.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Intercept (20252), its stun (20253) and Glyph of Intercept (94372), as prints.py writes them
        /// from the client data.
        std::vector<SpellPrint> const& InterceptPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 20252: 49 fields, fnv 473bb6be
{ 20252, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 20253 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20253: 49 fields, fnv 783ac60a
{ 20253, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94372: 26 fields, fnv d44fc684
{ 94372, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 4 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1816 `warrior-intercept`: a level 85 human warrior in Berserker Stance, taught Intercept (20252), with two Camels
         * about kCamelYards yards in front of him (the second kBesideYards to the side of the first, so that no stun is a
         * second one under diminishing returns). Intercept's 8 to 25 yard range is a combat distance, the centres' distance
         * less both reaches and 1.33 (about 4.3 yards here), and his own spline moves him between the two casts: the
         * second Camel stands about 24.4 yards (20.1 of combat distance) from where he starts and about 14.9 (10.5) from
         * where the first charge leaves him, about 5 yards short of the first Camel, and in front of him both times
         * (Intercept checks its caster's facing). Two steps, kStepMs apart, each a wait whose act is his rage set to its
         * maximum and his
         * Intercept at that step's Camel through the cast handler's calls:
         *  1. as he is: the first Camel;
         *  2. Glyph of Intercept (94372) put on him by call, he the caster, and his cooldown of Intercept taken off by call: the
         *     second Camel.
         *
         * `intercept`: `plain=<20253's duration in ms on the first Camel>,glyph=<its duration on the second>,speed=<the first
         * spline's yards a second>/<the second's>`, each speed the 3D leg of the first SMSG_MONSTER_MOVE of his in the step's
         * windows over its MoveTime, rounded. The cast's own damage of 20253 is noted, not judged. Retail: patch 4.1.0 made
         * the stun 1.5 s; the glyph adds 1 s (94372's effect 0, 1000 ms on 20253); the charge spells' splines run at
         * 22.9 to 28.1 yards a second, the median 27.7 (the retail 4.3.4 sniff, build 15595, 2012-05-28, the Charges of packets
         * 48621 to 48631). OK at `plain=1500,glyph=2500,speed=28/28` (each speed within half a yard of 28). Master reads the
         * same stuns and `speed=24/24` (BUG): the stun is right on both trees, the charge runs at its 24.
         *
         * Both Camels are staged at level 81 (TargetLevel), four below him: Intercept's stun (20253) is a magic spell
         * (DefenseType 1), so SpellHitResult rolls MagicSpellHitResult, which misses a level 85 Camel 4% of the time; against
         * a level 81 one the base chance is 96 + 4 and clamps to 100%, `tmp` is 0 and no roll can miss. Nothing else this
         * scenario judges rests on the Camels' level (no melee roll is judged or forced).
         */
        class WarriorIntercept : public WarriorMoveScenario
        {
        public:
            WarriorIntercept() : WarriorMoveScenario("warrior-intercept", 1816, "intercept") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kIntercept }; }
            float TargetDistance() const override { return kCamelYards; }
            uint32 TargetLevel() const override { return kCamelLevel; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                // the second Camel, to the side of the first and level with it
                return { std::make_pair(0.0f, -kBesideYards) };
            }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBerserkerStance);
                SetRage(p, 1000);
            }

            std::vector<Step> Steps() const override
            {
                Step first = Wait(kStepMs);
                Step second = Wait(kStepMs);
                second.target = 1;
                return { first, second };
            }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(InterceptPrints()); }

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
                    SpellAuraHolder* stun = camel->Auras().GetSpellAuraHolder(kStun);
                    reads["stunMs"] = stun ? stun->GetAuraMaxDuration() : -1;
                    reads["healthAfter"] = camel->GetHealth();
                    m_rec.Note("the Camel's " + U(kStun) + ": " + HolderOf(camel, kStun) + "; its health " + U(camel->GetHealth()) +
                               " of " + std::to_string(reads["healthBefore"]) + " (the cast's damage of " + U(kStun) + ", not judged)");
                    return;
                }
                if (k == 1)
                {
                    PutAura(p, kGlyph, p);
                    p->Casting().RemoveSpellCooldown(kIntercept, true);
                    m_rec.Note("Glyph of Intercept " + U(kGlyph) + " put on him by call, he the caster: " + HolderOf(p, kGlyph) +
                               "; his cooldown of Intercept taken off by call");
                }
                SetRage(*p, 1000);
                reads["healthBefore"] = camel->GetHealth();
                m_rec.Note("he is in " + StanceName(p->GetShapeshiftForm()) + " stance with " + U(p->GetPower(POWER_RAGE)) +
                           " rage; his " + U(kIntercept) + " at the Camel");
                PlanExploration(st, camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                reads["cast"] = CastAsHandler(p, kIntercept, camel, uint8(k + 1)) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                MoveRead const first = MoveIn(0, st.player);
                MoveRead const second = MoveIn(1, st.player);
                std::string const value = "plain=" + std::to_string(Kept(st, 0, "stunMs")) + ",glyph=" +
                                          std::to_string(Kept(st, 1, "stunMs")) + ",speed=" + WholeText(first.read, first.speed) + "/" +
                                          WholeText(second.read, second.speed);
                bool const ok = Kept(st, 0, "cast") == 1 && Kept(st, 1, "cast") == 1 && Kept(st, 0, "stunMs") == 1500 &&
                                Kept(st, 1, "stunMs") == 2500 && first.read && second.read &&
                                Within(first.speed, kRetailSpeed, kSpeedSlack) && Within(second.speed, kRetailSpeed, kSpeedSlack);
                std::string const detail =
                    "Intercept's stun is 1.5 s and 2.5 s with Glyph of Intercept, and its spline runs at 28 yards a second (within half a "
                    "yard); the splines read " + TenthsText(first.read, first.speed) + " and " + TenthsText(second.read, second.speed) +
                    " yards a second";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kIntercept = 20252;
            static constexpr uint32 kStun = 20253;
            static constexpr uint32 kGlyph = 94372;
            static constexpr float kCamelYards = 20.0f;
            static constexpr float kBesideYards = 14.0f;
            static constexpr uint32 kCamelLevel = 81;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSteps = 2;
            static constexpr float kRetailSpeed = 28.0f;
            static constexpr float kSpeedSlack = 0.5f;
        };
    }

    void RegisterWarriorInterceptScenarios(Runner& r)
    {
        r.Register(new WarriorIntercept());
    }
}
