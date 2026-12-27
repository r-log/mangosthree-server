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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterAspects.cpp
 * @brief The hunter's aspects: the focus of Aspect of the Fox (2577) and what each aspect gives (2578).
 */

namespace Harness
{
    namespace
    {
        /// The blow of the Camel's swings, small against his health.
        constexpr uint32 kBlow = 100;

        /**
         * S2577 `hunter-fox`: a level 85 hunter, a Camel that swings twice at him under Aspect of the Fox and twice
         * under Aspect of the Hawk. Each value is the focus he gains from focus 0, read in the act of the swings, so
         * that no regeneration tick comes between.
         *
         * OK at `fox=4,hawk=0`; BUG with no focus from the Fox: `fox=0,hawk=0`.
         */
        class HunterFox : public HunterProofScenario
        {
        public:
            HunterFox() : HunterProofScenario("hunter-fox", 2577, "hunterFox") {}

        protected:
            bool TakesDamage() const override { return true; }      // the Camel hits him

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kActMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 82661: 72 fields, fnv ee78f93c
{ 82661, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 330 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4294967296 }, { "eff1.EffectSpellClassMask.Flags2", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 9 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 13165: 49 fields, fnv 01b55312
{ 13165, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 124 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 9 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || k >= kSteps || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["worn"] = WearAspect(*p, k == 0 ? kAspectFox : kAspectHawk) ? 1 : 0;
                p->SetHealth(p->GetMaxHealth());
                SetFocus(*p, 0);
                RestartRegen(*p);
                uint32 landed = 0;
                for (uint32 n = 0; n < kSwings; ++n)
                {
                    uint32 const health = p->GetHealth();
                    DropForced();
                    Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    CamelDamage(*camel, kBlow);
                    camel->Combat().AttackerStateUpdate(p);
                    camel->Combat().AttackStop();
                    DropForced();
                    p->Combat().AttackStop();
                    landed += p->GetHealth() < health ? 1u : 0u;
                }
                reads["landed"] = landed;
                reads["focus"] = FocusOf(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "worn") != 1 || Kept(st, k, "landed") != int64(kSwings))
                    {
                        return "INVALID(an aspect was not worn or a swing did not land)";
                    }
                }
                std::string const value = "fox=" + std::to_string(Kept(st, 0, "focus")) +
                                          ",hawk=" + std::to_string(Kept(st, 1, "focus"));
                return value + (value == "fox=4,hawk=0" ? "(OK: " : "(BUG: ") +
                       "each melee hit on him gives 2 focus under the Fox alone)";
            }

        private:
            static constexpr uint32 kSwings = 2;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kActMs = 1500;
        };

        /**
         * S2578 `hunter-aspects`: a guard. Aspect of the Hawk's ranged attack power; Aspect of the Cheetah's speed and
         * its daze (15571) when the Camel hits him; the Hawk gone when he casts the Fox; and a Steady Shot during which
         * he moves a yard, under the Fox, which he begins on the move, and then under the Hawk, which he begins standing
         * (on the move it is refused).
         *
         * OK on both trees at `hawk=2700,cheetah=30,daze=yes,one=yes,foxMoving=ok,hawkMoving=stopped`.
         */
        class HunterAspects : public HunterProofScenario
        {
        public:
            HunterAspects() : HunterProofScenario("hunter-aspects", 2578, "hunterAspects") {}

        protected:
            bool TakesDamage() const override { return true; }      // the Camel hits him

            std::vector<uint32> KitSpells() const override { return { kSteadyShot }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kFoxStep, Wait(kActMs));
                steps.insert(steps.end(), 2, WaitRead(kCastMs, kCastReadAtMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 13165: 49 fields, fnv 01b55312
{ 13165, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 124 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 9 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 5118: 49 fields, fnv 0400fa4d
{ 5118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 15571 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 15571: 26 fields, fnv 06493f9f
{ 15571, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82661: 72 fields, fnv ee78f93c
{ 82661, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 330 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4294967296 }, { "eff1.EffectSpellClassMask.Flags2", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 9 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 91954: 26 fields, fnv af1a61d7
{ 91954, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k >= kFoxStep)
                    {
                        reads["shots"] = CastsSince(m_rec, m_from, *p, kSteadyShot);
                        reads["started"] = StartedCastTime(m_rec, m_from, *p, kSteadyShot) > 0 ? 1 : 0;
                        reads["moving"] = p->isMoving() ? 1 : 0;
                        Move(*p, false);
                        p->GetMap()->PlayerRelocation(p, m_x, m_y, m_z, m_o);
                    }
                    return;
                }
                if (k == 0)
                {
                    reads["worn"] = WearAspect(*p, kAspectHawk) ? 1 : 0;
                    reads["hawk"] = AmountOf(*p, kAspectHawk, EFFECT_INDEX_0);
                    return;
                }
                if (k == 1)
                {
                    reads["worn"] = WearAspect(*p, kAspectCheetah) ? 1 : 0;
                    reads["cheetah"] = AmountOf(*p, kAspectCheetah, EFFECT_INDEX_0);
                    p->SetHealth(p->GetMaxHealth());
                    DropForced();
                    Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    CamelDamage(*camel, kBlow);
                    camel->Combat().AttackerStateUpdate(p);
                    camel->Combat().AttackStop();
                    DropForced();
                    p->Combat().AttackStop();
                    reads["daze"] = Holds(p, kDazed);
                    p->Auras().RemoveAurasDueToSpell(kDazed);
                    return;
                }
                if (k == 2)
                {
                    reads["worn"] = WearAspect(*p, kAspectHawk) ? 1 : 0;
                    ReadyAgain(*p, kAspectFox);
                    p->CastSpell(p, kAspectFox, false);
                    reads["one"] = Holds(p, kAspectFox) == 1 && Holds(p, kAspectHawk) == 0 ? 1 : 0;
                    return;
                }
                reads["worn"] = k == kFoxStep ? Holds(p, kAspectFox) : WearAspect(*p, kAspectHawk) ? 1 : 0;
                HoldInCombat(*p, *camel);
                ArmShot(*p, Combat::ForcedOutcome::Hit);
                ReadyAgain(*p, kSteadyShot);
                Move(*p, k == kFoxStep);
                m_from = m_rec.Packets().size();
                m_x = p->Where().X();
                m_y = p->Where().Y();
                m_z = p->Where().Z();
                m_o = p->Where().Facing();
                p->CastSpell(camel, kSteadyShot, false);
                At(kMoveAtMs, [this]() { StepAside(); });
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                bool worn = true;
                for (uint32 k = kFoxStep; k < kSteps; ++k)
                {
                    worn = worn && Kept(st, k, "moving") == 1 && Kept(st, k, "started") == 1;
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    worn = worn && Kept(st, k, "worn") == 1;
                }
                if (!worn)
                {
                    return "INVALID(an aspect was not worn, he was not moving or a cast did not start)";
                }
                std::string const value = "hawk=" + std::to_string(Kept(st, 0, "hawk")) +
                                          ",cheetah=" + std::to_string(Kept(st, 1, "cheetah")) +
                                          ",daze=" + Word(Kept(st, 1, "daze") == 1) +
                                          ",one=" + Word(Kept(st, 2, "one") == 1) + ",foxMoving=" +
                                          (Kept(st, kFoxStep, "shots") > 0 ? "ok" : "stopped") + ",hawkMoving=" +
                                          (Kept(st, kFoxStep + 1, "shots") > 0 ? "ok" : "stopped");
                bool const ok = value == "hawk=2700,cheetah=30,daze=yes,one=yes,foxMoving=ok,hawkMoving=stopped";
                return value + (ok ? "(OK: " : "(BUG: ") + "each aspect gives its own, one at a time)";
            }

        private:
            static constexpr uint32 kSteadyShot = 56641;
            static constexpr uint32 kDazed = 15571;
            static constexpr uint32 kFoxStep = 3;               ///< the cast under the Fox; under the Hawk the next
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kCastMs = 4500;
            static constexpr uint32 kCastReadAtMs = 3500;
            static constexpr uint32 kMoveAtMs = 500;            ///< into the cast

            /// A yard to his side, as a move of his own puts him there, his client's word at forward.
            void StepAside()
            {
                Player* p = StagedPlayer();
                if (p && !Finished())
                {
                    Move(*p, true);
                    p->GetMap()->PlayerRelocation(p, m_x, m_y + 1.0f, m_z, m_o);
                }
            }

            /// His client's movement word says he moves forward, or no longer does.
            static void Move(Player& p, bool forward)
            {
                MovementInfo info = p.ClientStatus();
                uint32 const word = uint32(info.GetMovementFlags());
                info.SetMovementFlags(MovementFlags(forward ? word | MOVEFLAG_FORWARD
                                                            : word & ~uint32(MOVEFLAG_FORWARD)));
                p.AcceptClientStatus(info);
            }

            size_t m_from = 0;                                  ///< packets before the moving cast
            float m_x = 0.0f, m_y = 0.0f, m_z = 0.0f, m_o = 0.0f; ///< where he stood as the cast began
        };
    }

    void RegisterHunterAspectsScenarios(Runner& r)
    {
        r.Register(new HunterFox());
        r.Register(new HunterAspects());
    }
}
