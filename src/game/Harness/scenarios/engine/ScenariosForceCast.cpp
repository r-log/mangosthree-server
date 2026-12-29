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


/**
 * @file ScenariosForceCast.cpp
 * @brief The scenario of the force cast effects, 140 and 141 (3830).
 */

#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "Opcodes.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Harness
{
    using namespace SpellScenarioTools;

    namespace
    {
        /**
         * S3830 `engine-force-cast`: a level 85 human priest with Leap of Faith (73325) learned and a Camel 20 yards in
         * front of him, given his faction by call. Three steps, each a wait:
         *  1. he casts 46429, triggered, at the Camel: a force cast of 46424, a spell its caster casts at itself;
         *  2. he casts 90285, triggered, at the Camel: a force cast of 90280, a spell of implicit target 25, which the
         *     unit hit casts at the force cast's caster. The aura is taken off him when read;
         *  3. his Leap of Faith at the Camel through the cast handler's calls: its dummy makes the jump and its force
         *     cast has the Camel cast the aura 92572.
         *
         * `force`: `self=<46424 on the Camel>/<on him>,other=<90280 on him>/<on the Camel>,leap=<SMSG_SPELL_GO of 92572
         * in step 3>,jumps=<SMSG_MONSTER_MOVE in step 3>`. OK at `self=1/0,other=1/0,leap=1,jumps=1`; a force cast that
         * casts nothing reads `self=0/0,other=0/0,leap=0`.
         */
        class EngineForceCast : public StagedCasterScenario
        {
        public:
            EngineForceCast() : StagedCasterScenario("engine-force-cast", 3830, "force", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kLeap }; }
            float TargetDistance() const override { return 20.0f; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
// 46429: 26 fields, fnv e8f0e424
{ 46429, { { "eff0.present", 1 }, { "eff0.Effect", 140 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 46424 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46424: 26 fields, fnv ba87eed9
{ 46424, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90285: 26 fields, fnv 0910b0ef
{ 90285, { { "eff0.present", 1 }, { "eff0.Effect", 140 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 90280 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90280: 26 fields, fnv 53529f7e
{ 90280, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 90279 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90279: 26 fields, fnv 40a4eb27
{ 90279, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1092616192 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 73325: 49 fields, fnv c18f422e
{ 73325, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 140 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 92572 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 92572: 26 fields, fnv 94682854
{ 92572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 36 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92832: 26 fields, fnv e4528559
{ 92832, { { "eff0.present", 1 }, { "eff0.Effect", 42 }, { "eff0.EffectAmplitude", 1077936128 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 150 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92833: 26 fields, fnv 644f4b9b
{ 92833, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 92832 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 6 }, { "eff0.EffectRadiusIndex_1", 16 }, { "eff0.ImplicitTarget_0", 57 }, { "eff0.ImplicitTarget_1", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps || !target)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == 0)
                    {
                        target->setFaction(p->getFaction());
                        p->CastSpell(target, kForceSelf, true);
                    }
                    else if (k == 1)
                    {
                        p->CastSpell(target, kForceOther, true);
                    }
                    else
                    {
                        p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                        CastAsHandler(p, kLeap, target, uint8(k + 1));
                    }
                    return;
                }
                if (k < 2)
                {
                    uint32 const spell = k == 0 ? kSelfSpell : kOtherSpell;
                    reads["camel"] = target->Auras().HasAura(spell) ? 1 : 0;
                    reads["priest"] = p->Auras().HasAura(spell) ? 1 : 0;
                    p->Auras().RemoveAurasDueToSpell(kOtherSpell);
                    return;
                }
                uint32 moves = 0;
                for (std::string const& window : StepWindows(k))
                {
                    moves += uint32(m_rec.SeenIn(window, SMSG_MONSTER_MOVE).size());
                }
                reads["jumps"] = moves;
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                std::vector<uint32> const& casts = st.seen[2].triggered;
                std::string const value =
                    "self=" + Read(st, 0, "camel") + "/" + Read(st, 0, "priest") +
                    ",other=" + Read(st, 1, "priest") + "/" + Read(st, 1, "camel") +
                    ",leap=" + U(uint32(std::count(casts.begin(), casts.end(), kLeapAura))) +
                    ",jumps=" + Read(st, 2, "jumps");
                bool const ok = value == "self=1/0,other=1/0,leap=1,jumps=1";
                return value + (ok ? "(OK: " : "(BUG: ") + "the unit a force cast hits casts its spell, at itself or, " +
                       "for a spell of another unit, at the force cast's caster, and Leap of Faith's aura is cast once)";
            }

        private:
            static std::string Read(St const& st, uint32 k, char const* name)
            {
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? std::string("-") : std::to_string(i->second);
            }

            static constexpr uint32 kForceSelf = 46429;
            static constexpr uint32 kSelfSpell = 46424;
            static constexpr uint32 kForceOther = 90285;
            static constexpr uint32 kOtherSpell = 90280;
            static constexpr uint32 kLeap = 73325;
            static constexpr uint32 kLeapAura = 92572;
            static constexpr uint32 kStepMs = 2000;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterForceCastScenarios(Runner& r)
    {
        r.Register(new EngineForceCast());
    }
}
