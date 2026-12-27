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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "combat/HostileRefManager.h"
#include "entities/gameobject/GameObject.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterTraps.cpp
 * @brief The hunter's traps: Trap Launcher's five launches (2586), the arming time of a trap laid in combat (2587) and
 * the trap slots with the owner's hit roll (2588).
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> LauncherPrints()
        {
            return HunterPrints(
            {
// 77769: 72 fields, fnv 011c88e2
{ 77769, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 333 }, { "eff0.EffectBasePoints", 60192 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 333 }, { "eff1.EffectBasePoints", 82939 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 2097152 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 333 }, { "eff2.EffectBasePoints", 82941 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 82946: 49 fields, fnv 61547f60
{ 82946, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 333 }, { "eff0.EffectBasePoints", 82945 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 333 }, { "eff1.EffectBasePoints", 82948 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60192: 26 fields, fnv 885c263e
{ 60192, { { "eff0.present", 1 }, { "eff0.Effect", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.EffectRadiusIndex_1", 7 }, { "eff0.EffectTriggerSpell", 60202 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82939: 26 fields, fnv 4faa133f
{ 82939, { { "eff0.present", 1 }, { "eff0.Effect", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.EffectTriggerSpell", 82938 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82941: 26 fields, fnv 88e85786
{ 82941, { { "eff0.present", 1 }, { "eff0.Effect", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.EffectTriggerSpell", 82940 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82945: 26 fields, fnv cfec41aa
{ 82945, { { "eff0.present", 1 }, { "eff0.Effect", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.EffectTriggerSpell", 82944 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82948: 26 fields, fnv b4968e9f
{ 82948, { { "eff0.present", 1 }, { "eff0.Effect", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.EffectTriggerSpell", 82949 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 60202: 26 fields, fnv 16566616
{ 60202, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2561 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82938: 26 fields, fnv f7866ef0
{ 82938, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 164839 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82940: 26 fields, fnv c1d5f66b
{ 82940, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 164639 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82944: 26 fields, fnv 7b1b8f2d
{ 82944, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 164638 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82949: 26 fields, fnv ac671fa9
{ 82949, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 183957 }, { "eff0.EffectMiscValue_1", 2 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        std::vector<SpellPrint> ArmingPrints()
        {
            return HunterPrints(
            {
// 1499: 26 fields, fnv 7aa41b49
{ 1499, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2561 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3355: 49 fields, fnv e7e5fe0d
{ 3355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 308 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", -8610300841585804659 }, { "eff1.EffectSpellClassMask.Flags2", 4378441 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
        }

        std::vector<SpellPrint> SlotPrints()
        {
            return HunterPrints(
            {
// 1499: 26 fields, fnv 7aa41b49
{ 1499, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2561 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13795: 26 fields, fnv 162bfc94
{ 13795, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 164638 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13813: 26 fields, fnv a9886abd
{ 13813, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 164839 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3355: 49 fields, fnv e7e5fe0d
{ 3355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 308 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", -8610300841585804659 }, { "eff1.EffectSpellClassMask.Flags2", 4378441 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
        }

        /**
         * S2586 `hunter-trap-launcher`: Trap Launcher, then each of the five launched traps at one point 10 yards to his
         * side, Immolation first, Trap Launcher cast again before each of the others. The server casts the launched
         * spells: his client asks for the laid ones.
         *
         * `held=<the override amounts he holds after 77769>,left=<which of 77769 and 82946 he holds after Immolation>,
         * objects=<the trap at the point after each launch, in the order of the amounts; none where there is none>`.
         * BUG `held=60192+82939+82941,left=77769`, OK `held=60192+82939+82941+82945+82948,left=none`; objects
         * `2561/164839/164639/164638/183957` on both.
         */
        class HunterTrapLauncher : public HunterProofScenario
        {
        public:
            HunterTrapLauncher() : HunterProofScenario("hunter-trap-launcher", 2586, "hunterTrapLauncher") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kLauncher }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(1, WaitRead(500, 400));
                steps.insert(steps.end(), kLaunches, WaitRead(2000, 1800));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return LauncherPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k > kLaunches || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k == 0)
                {
                    if (!atRead)
                    {
                        ReadyCast(*p, kLauncher);
                        p->CastSpell(p, kLauncher, false);
                    }
                    else
                    {
                        m_held = Held(*p);
                        m_rec.Note("held " + m_held);
                    }
                    return;
                }

                Launch const& launch = kOrder[k - 1];
                float const x = p->Where().X();
                float const y = p->Where().Y() + 10.0f;
                float const z = Ground(x, y, p->Where().Z());
                if (!atRead)
                {
                    if (k > 1)
                    {
                        ReadyCast(*p, kLauncher);
                        p->CastSpell(p, kLauncher, true);
                    }
                    ReadyCast(*p, launch.spell);
                    p->CastSpell(x, y, z, launch.spell, false);
                    return;
                }
                GameObject* trap = TrapIn(*p, launch.slot);
                bool const there = trap && trap->Where().DistanceTo(Geometry::Vector3(x, y, z)) <= 3.0f;
                m_objects[launch.index] = there ? std::to_string(trap->GetEntry()) : std::string("none");
                m_rec.Note("launch " + std::to_string(launch.spell) + ": " + m_objects[launch.index] + ", refusal " +
                           RefusalName(CastFailedResult(k, launch.spell)));
                if (k == 1)
                {
                    m_left = "";
                    for (uint32 spell : { kLauncher, kSecond })
                    {
                        if (p->Auras().HasAura(spell))
                        {
                            m_left += (m_left.empty() ? "" : "+") + std::to_string(spell);
                        }
                    }
                    m_left = m_left.empty() ? std::string("none") : m_left;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kLaunches + 1))
                {
                    return "BUG(a step did not run)";
                }
                std::string objects;
                for (std::string const& object : m_objects)
                {
                    objects += (objects.empty() ? "" : "/") + object;
                }
                std::string const value = "held=" + m_held + ",left=" + m_left + ",objects=" + objects;
                bool const ok = value == "held=60192+82939+82941+82945+82948,left=none,"
                                         "objects=2561/164839/164639/164638/183957";
                std::string const detail = "Trap Launcher launches all five traps and each launch uses it up";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kLauncher = 77769;
            static constexpr uint32 kSecond = 82946;
            static constexpr size_t kLaunches = 5;

            /// A launch: the spell, the object slot its trap takes and its place in the objects of the line.
            struct Launch
            {
                uint32 spell;
                uint8 slot;
                uint32 index;
            };
            static constexpr Launch kOrder[kLaunches] =
            {
                { 82945, 1, 3 }, { 60192, 0, 0 }, { 82939, 1, 1 }, { 82941, 0, 2 }, { 82948, 2, 4 }
            };

            /// The amounts of the override auras of both halves, effect by effect.
            static std::string Held(Player const& p)
            {
                std::string held;
                for (uint32 spell : { kLauncher, kSecond })
                {
                    for (uint32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
                    {
                        int32 const amount = AmountOf(p, spell, SpellEffectIndex(eff));
                        if (amount > 0)
                        {
                            held += (held.empty() ? "" : "+") + std::to_string(amount);
                        }
                    }
                }
                return held.empty() ? std::string("none") : held;
            }

            std::string m_held;
            std::string m_left;
            std::string m_objects[kLaunches];
        };

        /**
         * S2587 `hunter-trap-arming`: Freezing Trap laid with the Camel 3 yards from it, once with him in combat and
         * once out of it, read every tenth of a second.
         *
         * `combat=<the reads, a tenth of a second apart, that saw no 3355 on the Camel before the first that did|none>,
         * calm=<the same>`. A trap is ready at its first map update and looks for an enemy from the next one, so the calm
         * one reads 1. BUG `combat=none,calm=1`: the trap laid in combat waited on the wall clock, which the stepped run
         * does not move. OK `combat=10,calm=1`; either count may be one read off with the map update's phase.
         */
        class HunterTrapArming : public HunterProofScenario
        {
        public:
            HunterTrapArming() : HunterProofScenario("hunter-trap-arming", 2587, "hunterTrapArming") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kCombatReads, WaitRead(100, 90));
                steps.push_back(WaitRead(500, 400));
                steps.insert(steps.end(), kCalmReads, WaitRead(100, 90));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ArmingPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k == 0 && !atRead)
                {
                    PlaceTarget(*p, *camel, 5.0f);
                    HoldInCombat(*p, *camel);
                    Lay(*p);
                }
                else if (k == kCombatReads && !atRead)
                {
                    camel->Auras().RemoveAurasDueToSpell(kFrozen);
                    p->Combat().CombatStop(true);
                    p->Combat().GetHostileRefManager().deleteReferences();
                    camel->Combat().DeleteThreatList();
                    camel->Combat().CombatStop(true);
                }
                else if (k == kCalmFirst && !atRead)
                {
                    m_rec.Note(std::string("in combat before the second trap: ") + Word(p->IsInCombat()));
                    Lay(*p);
                }
                if (!atRead || !camel->Auras().HasAura(kFrozen))
                {
                    return;
                }
                if (k < kCombatReads && m_combat < 0)
                {
                    m_combat = int32(k);
                }
                else if (k >= kCalmFirst && m_calm < 0)
                {
                    m_calm = int32(k - kCalmFirst);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "combat=" + Tenths(m_combat) + ",calm=" + Tenths(m_calm);
                bool const ok = m_combat >= 9 && m_combat <= 11 && m_calm >= 0 && m_calm <= 1;
                std::string const detail = "a trap laid in combat arms after one second, one laid out of it at once";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kTrap = 1499;
            static constexpr uint32 kFrozen = 3355;
            static constexpr uint32 kCombatReads = 16;
            static constexpr uint32 kCalmFirst = kCombatReads + 1;
            static constexpr uint32 kCalmReads = 5;
            static constexpr size_t kSteps = kCalmFirst + kCalmReads;

            static std::string Tenths(int32 value) { return value < 0 ? std::string("none") : std::to_string(value); }

            /// Freezing Trap laid at his feet, its hit on the Camel forced.
            static void Lay(Player& p)
            {
                ArmMagicShot(p, Combat::ForcedOutcome::Hit);
                ReadyCast(p, kTrap);
                p.CastSpell(&p, kTrap, false);
            }

            int32 m_combat = -1;
            int32 m_calm = -1;
        };

        /**
         * S2588 `hunter-trap-slots`: Immolation Trap, Explosive Trap and Freezing Trap laid, then the fire trap taken
         * away and the Camel moved onto the frost trap with a miss forced.
         *
         * `fire=<fire traps of his in the world>,frost=<frost traps>,caster=<hunter|none, who casts 3355>,
         * miss=<miss|hit|none>`. A guard, OK on both trees at `fire=1,frost=1,caster=hunter,miss=miss`.
         */
        class HunterTrapSlots : public HunterProofScenario
        {
        public:
            HunterTrapSlots() : HunterProofScenario("hunter-trap-slots", 2588, "hunterTrapSlots") {}

        protected:
            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(2000, 1800)); }

            std::vector<SpellPrint> Prints() const override { return SlotPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!atRead)
                {
                    if (k < kMiss)
                    {
                        uint32 const spell = k == 0 ? 13795u : k == 1 ? 13813u : 1499u;
                        ReadyCast(*p, spell);
                        p->CastSpell(p, spell, false);
                        return;
                    }
                    if (GameObject* fire = TrapIn(*p, kFireSlot))
                    {
                        p->Casting().RemoveGameObject(fire, true);
                    }
                    ArmMagicShot(*p, Combat::ForcedOutcome::Miss);
                    m_from = m_rec.Packets().size();
                    PlaceTarget(*p, *camel, 4.0f);
                    return;
                }
                if (k == 0)
                {
                    m_first = p->Casting().GetObjectSlotGuid(kFireSlot);
                }
                else if (k == kMiss - 1)
                {
                    GameObject* second = TrapIn(*p, kFireSlot);
                    GameObject* frost = TrapIn(*p, kFrostSlot);
                    m_fire = Standing(m_first.IsEmpty() ? NULL : p->GetMap()->GetGameObject(m_first));
                    if (second && second->GetObjectGuid() != m_first)
                    {
                        m_fire += Standing(second);
                    }
                    m_frost = frost && frost->GetEntry() == 2561 ? Standing(frost) : 0;
                }
                else if (k == kMiss)
                {
                    bool const cast = CastsSince(m_rec, m_from, *p, kFrozen) > 0;
                    m_caster = cast ? "hunter" : "none";
                    m_miss = !cast ? "none" : camel->Auras().HasAura(kFrozen) ? "hit" : "miss";
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "fire=" + std::to_string(m_fire) + ",frost=" + std::to_string(m_frost) +
                                          ",caster=" + m_caster + ",miss=" + m_miss;
                bool const ok = value == "fire=1,frost=1,caster=hunter,miss=miss";
                std::string const detail = "one trap a school, cast by him, with his hit roll";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFrozen = 3355;
            static constexpr uint8 kFrostSlot = 0;
            static constexpr uint8 kFireSlot = 1;
            static constexpr uint32 kMiss = 3;
            static constexpr size_t kSteps = kMiss + 1;

            static uint32 Standing(GameObject const* trap) { return trap && trap->isSpawned() ? 1u : 0u; }

            ObjectGuid m_first;
            size_t m_from = 0;
            uint32 m_fire = 0;
            uint32 m_frost = 0;
            std::string m_caster = "none";
            std::string m_miss = "none";
        };
    }

    void RegisterHunterTrapsScenarios(Runner& r)
    {
        r.Register(new HunterTrapLauncher());
        r.Register(new HunterTrapArming());
        r.Register(new HunterTrapSlots());
    }
}
