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
 * @brief The scenarios of the force cast effects, 140 and 141 (3830, 3834).
 */

#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "entities/creature/Vehicle.h"
#include "maps/GridMap.h"
#include "maps/Map.h"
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
         *  2. he casts 90285, triggered, at the Camel: a force cast of 90280, a spell of implicit target 25 that is no
         *     ride, which the unit hit casts at itself. The aura is taken off the Camel when read;
         *  3. his Leap of Faith at the Camel through the cast handler's calls: its dummy makes the jump and its force
         *     cast has the Camel cast the aura 92572.
         *
         * `force`: `self=<46424 on the Camel>/<on him>,other=<90280 on the Camel>/<on him>,leap=<SMSG_SPELL_GO of 92572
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
                    target->Auras().RemoveAurasDueToSpell(kOtherSpell);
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
                    ",other=" + Read(st, 1, "camel") + "/" + Read(st, 1, "priest") +
                    ",leap=" + U(uint32(std::count(casts.begin(), casts.end(), kLeapAura))) +
                    ",jumps=" + Read(st, 2, "jumps");
                bool const ok = value == "self=1/0,other=1/0,leap=1,jumps=1";
                return value + (ok ? "(OK: " : "(BUG: ") + "the unit a force cast hits casts its spell, at itself, " +
                       "and Leap of Faith's aura is cast once)";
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

        /**
         * S3834 `engine-force-cast-caster`: a level 85 human priest and a Camel 3 yards in front of him, made hostile
         * and given 100000 health and no armour (41067 is physical damage) by call. Three steps, each a wait, step 1 read after
         * its bolt has landed and step 2 after 72039's 4.5 second cast, which a triggered cast keeps:
         *  1. he casts 41065, triggered, at the Camel: a force cast with a value (141) of 41067, which the Camel casts at
         *     itself and the friends around it, the value as its damage;
         *  2. the Camel casts 72039, triggered, at him: a force cast of 72038, an area on the caster's friends, which
         *     is the priest's cast and passes the Camel by;
         *  3. a Demolisher raised beside him casts 50073, triggered, at him: a force cast of the ride 49256, which he
         *     casts at the Demolisher and boards it. The ride is taken off when read.
         *
         * `forced`: `value=<whether the Camel lost 3237 health or more in step 1>,friendly=<health the Camel lost in
         * step 2>,area=<SMSG_SPELL_GO of 72038 in step 2>,rider=<whether he holds a seat of the Demolisher>`. OK at
         * `value=1,friendly=0,area=1,rider=1`; a kept force caster hurts the Camel in step 2 and seats no one in
         * step 3.
         */
        class EngineForceCastCaster : public StagedCasterScenario
        {
        public:
            EngineForceCastCaster()
                : StagedCasterScenario("engine-force-cast-caster", 3834, "forced", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            float TargetDistance() const override { return 3.0f; }
            bool TakesDamage() const override { return true; }  // 72039 and the area 72038 strike him

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kBoltReadMs), WaitRead(kCastStepMs, kCastReadMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
// 41065: 26 fields, fnv dca1177b
{ 41065, { { "eff0.present", 1 }, { "eff0.Effect", 141 }, { "eff0.EffectBasePoints", 3237 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 525 }, { "eff0.EffectTriggerSpell", 41067 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 41067: 26 fields, fnv 426a5750
{ 41067, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 72039: 49 fields, fnv 3c66738f
{ 72039, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 5000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 28 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 140 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 10 }, { "eff1.EffectRadiusIndex_1", 28 }, { "eff1.EffectTriggerSpell", 72038 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 72038: 49 fields, fnv ae9beca3
{ 72038, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 5000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 32 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 1 }, { "eff1.Effect", 98 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 175 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 30 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50073: 26 fields, fnv c9d1304c
{ 50073, { { "eff0.present", 1 }, { "eff0.Effect", 140 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 49256 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49256: 49 fields, fnv b545647a
{ 49256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 236 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                    // the knockback and the boarding move him a few yards, which explores the ground he stands on
                    if (uint32 area = p->GetMap()->GetTerrain()->GetAreaId(p->Where().X(), p->Where().Y(),
                                                                           p->Where().Z()))
                    {
                        st.plan.exploredAreas.insert(area);
                    }
                    if (k < 2)
                    {
                        target->setFaction(kHostile);
                        target->SetMaxHealth(kCamelHealth);
                        target->SetHealth(kCamelHealth);
                        target->SetArmor(0);
                        if (k == 0)
                        {
                            p->CastSpell(target, kForceValue, true);
                        }
                        else
                        {
                            p->SetHealth(p->GetMaxHealth());
                            target->CastSpell(p, kForceFriendly, true);
                        }
                    }
                    else if (Creature* vehicle = p->SummonCreature(kDemolisher, p->Where().X(), p->Where().Y() + 3.0f,
                                                                   p->Where().Z(), 0.0f, TEMPSPAWN_TIMED_DESPAWN,
                                                                   2 * kStepMs))
                    {
                        m_vehicle = vehicle->GetObjectGuid();
                        vehicle->CastSpell(p, kForceRide, true);
                    }
                    return;
                }
                if (k == 0)
                {
                    reads["value"] = kCamelHealth - target->GetHealth() >= kValue ? 1 : 0;
                }
                else if (k == 1)
                {
                    reads["friendly"] = kCamelHealth - target->GetHealth();
                }
                else
                {
                    Creature* vehicle = p->GetMap()->GetCreature(m_vehicle);
                    VehicleInfo* seats = vehicle ? vehicle->GetVehicleInfo() : NULL;
                    bool rider = false;
                    for (uint8 seat = 0; seats && seat < 8; ++seat)
                    {
                        rider = rider || seats->GetPassenger(seat) == p;
                    }
                    reads["rider"] = rider ? 1 : 0;
                    if (vehicle)
                    {
                        vehicle->Auras().RemoveSpellsCausingAura(SPELL_AURA_CONTROL_VEHICLE);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                std::vector<uint32> const& casts = st.seen[1].triggered;
                std::string const value =
                    "value=" + Read(st, 0, "value") + ",friendly=" + Read(st, 1, "friendly") +
                    ",area=" + U(uint32(std::count(casts.begin(), casts.end(), kFriendlyArea))) +
                    ",rider=" + Read(st, 2, "rider");
                bool const ok = value == "value=1,friendly=0,area=1,rider=1";
                return value + (ok ? "(OK: " : "(BUG: ") + "a force cast passes its value on, the unit hit casts as " +
                       "itself, and a forced ride seats it on the force caster)";
            }

        private:
            static std::string Read(St const& st, uint32 k, char const* name)
            {
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? std::string("-") : std::to_string(i->second);
            }

            static constexpr uint32 kForceValue = 41065;
            static constexpr uint32 kForceFriendly = 72039;
            static constexpr uint32 kForceRide = 50073;
            static constexpr uint32 kFriendlyArea = 72038;
            static constexpr uint32 kDemolisher = 28094;
            static constexpr uint32 kHostile = 14;
            static constexpr uint32 kCamelHealth = 100000;
            static constexpr uint32 kValue = 3237;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kBoltReadMs = 1500;
            static constexpr uint32 kCastReadMs = 5500;     ///< past the 4.5 seconds of 72039
            static constexpr uint32 kCastStepMs = 6000;
            static constexpr size_t kSteps = 3;
            ObjectGuid m_vehicle;       ///< the raised Demolisher
        };
    }

    void RegisterForceCastScenarios(Runner& r)
    {
        r.Register(new EngineForceCast());
        r.Register(new EngineForceCastCaster());
    }
}
