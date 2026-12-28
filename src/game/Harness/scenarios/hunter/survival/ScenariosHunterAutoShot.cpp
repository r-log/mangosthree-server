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
#include "maps/Map.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/MovementHandlers.h"

#include <cstdint>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterAutoShot.cpp
 * @brief Auto Shot against the cast Aimed Shot and Steady Shot (2579), the casts that turn it off (2580) and Auto
 * Shot on the move (3570).
 */

namespace Harness
{
    namespace
    {
        /// The prints of the two scenarios' spells: Auto Shot, Aimed Shot, Steady Shot and its energize, Arcane Shot,
        /// Scatter Shot and its trigger, Disengage, Freezing Trap, Feign Death, Trap Launcher and its second half.
        std::vector<SpellPrint> AutoShotPrints()
        {
            return HunterPrints({
// 75: 26 fields, fnv 7bac6bf5
{ 75, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19434: 49 fields, fnv 639e3d4d
{ 19434, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1053609165 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 19503: 72 fields, fnv 2af1b3fd
{ 19503, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 5 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 2 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 37506 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 37506: 26 fields, fnv 486cb2c3
{ 37506, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 781: 26 fields, fnv f20d3f75
{ 781, { { "eff0.present", 1 }, { "eff0.Effect", 138 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 200 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1499: 26 fields, fnv 7aa41b49
{ 1499, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2561 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5384: 26 fields, fnv 5004de99
{ 5384, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 66 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77769
{ 77769, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 333 }, { "eff0.EffectBasePoints", 60192 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 333 }, { "eff1.EffectBasePoints", 82939 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 2097152 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 333 }, { "eff2.EffectBasePoints", 82941 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 82946
{ 82946, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 333 }, { "eff0.EffectBasePoints", 82945 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 333 }, { "eff1.EffectBasePoints", 82948 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
        }

        /**
         * S2579 `hunter-aimed-swing`: a level 85 orc hunter with a 3.0 s bow and no haste, a Camel 25 yards ahead. Two
         * steps with Auto Shot on. In the first, 200 ms after an auto, he casts Aimed Shot 19434: the autos sent while it
         * is cast, and the tenths of a second from its SPELL_GO to the next auto. In the second, Auto Shot started anew,
         * he casts Steady Shot 56641 1.5 s after an auto: the autos sent while it is cast. The reads poll every 100 ms,
         * so a time is good to a tenth.
         *
         * `aimed=<autos inside>/<tenths>,steady=<autos inside>`. OK `aimed=0/30,steady=1` (the swing waits for Aimed
         * Shot and starts anew at its GO); BUG `aimed=1/24,steady=1`.
         */
        class HunterAimedSwing : public HunterProofScenario
        {
        public:
            HunterAimedSwing() : HunterProofScenario("hunter-aimed-swing", 2579, "hunterAimedSwing") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kAutoShot, kAimed, kSteady }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kAimedStepMs, kAimedStepMs - 500), WaitRead(kSteadyStepMs, kSteadyStepMs - 500) };
            }

            std::vector<SpellPrint> Prints() const override { return AutoShotPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                StopAutoShot(*p);
                ++m_step;
                m_shot = k == 0 ? kAimed : kSteady;
                m_after = k == 0 ? kAimedAfterMs : kSteadyAfterMs;
                m_cast = false;
                m_gone = false;
                m_measured = false;
                m_from = m_rec.Packets().size();
                m_target = camel->GetObjectGuid();
                bool const on = StartAutoShot(*p, *camel);
                m_rec.Note(std::string("Auto Shot started: ") + Word(on));
                Poll(m_step);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                bool const ok = m_aimedInside == 0 && m_gap >= 29 && m_gap <= 31 && m_steadyInside == 1;
                std::string const line = "aimed=" + std::to_string(m_aimedInside) + "/" + std::to_string(m_gap) +
                                         ",steady=" + std::to_string(m_steadyInside);
                std::string const detail = "no auto inside the cast Aimed Shot and the next one a 3.0 s swing after "
                                           "its GO; Steady Shot keeps the swing running";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kAimed = 19434;
            static constexpr uint32 kSteady = 56641;
            static constexpr uint32 kAimedAfterMs = 200;    ///< from an auto to the Aimed Shot cast
            static constexpr uint32 kSteadyAfterMs = 1500;  ///< from an auto to the Steady Shot cast
            static constexpr uint32 kAimedStepMs = 10000;
            static constexpr uint32 kSteadyStepMs = 9000;
            static constexpr uint32 kPollMs = 100;
            static constexpr size_t kSteps = 2;

            /// One look at the packets of the step `step`, and the next one unless the step has all it needs.
            void Poll(uint32 step)
            {
                Player* p = StagedPlayer();
                if (step != m_step || !p || Finished())
                {
                    return;
                }
                uint32 const autos = CastsSince(m_rec, m_from, *p, kAutoShot);
                if (!m_cast && autos >= 1)
                {
                    m_cast = true;
                    At(m_after, [this, step]() { CastShot(step); });
                }
                if (m_cast && !m_gone && CastsSince(m_rec, m_from, *p, m_shot) >= 1)
                {
                    m_gone = true;
                    m_goAt = Now();
                    m_autosAtGo = autos;
                    int32 const inside = int32(autos) - int32(m_autosAtCast);
                    (m_shot == kAimed ? m_aimedInside : m_steadyInside) = inside;
                    m_rec.Note("SPELL_GO of " + U(m_shot) + " seen; autos while it was cast " + std::to_string(inside));
                }
                else if (m_gone && !m_measured && autos > m_autosAtGo)
                {
                    m_measured = true;
                    int32 const tenths = int32((Now() - m_goAt + kPollMs / 2) / kPollMs);
                    if (m_shot == kAimed)
                    {
                        m_gap = tenths;
                    }
                    m_rec.Note("the next auto " + std::to_string(tenths) + " tenths after the GO");
                }
                if (!m_measured)
                {
                    At(kPollMs, [this, step]() { Poll(step); });
                }
            }

            void CastShot(uint32 step)
            {
                Player* p = StagedPlayer();
                Creature* camel = p ? p->GetMap()->GetAnyTypeCreature(m_target) : NULL;
                if (step != m_step || !camel)
                {
                    return;
                }
                m_autosAtCast = CastsSince(m_rec, m_from, *p, kAutoShot);
                ReadyCast(*p, m_shot);
                p->CastSpell(camel, m_shot, false);
                m_rec.Note("he casts " + U(m_shot));
            }

            ObjectGuid m_target;
            size_t m_from = 0;
            uint32 m_step = 0;
            uint32 m_shot = 0;
            uint32 m_after = 0;
            uint32 m_autosAtCast = 0;
            uint32 m_autosAtGo = 0;
            uint32 m_goAt = 0;
            bool m_cast = false;
            bool m_gone = false;
            bool m_measured = false;
            int32 m_aimedInside = -1;
            int32 m_steadyInside = -1;
            int32 m_gap = -1;
        };

        /**
         * S2580 `hunter-auto-shot-off`: the same hunter. Six steps, each with Auto Shot started and then one cast at
         * once: Arcane Shot 3044, Scatter Shot 19503, Freezing Trap 1499, Feign Death 5384 (cancelled at the read),
         * Trap Launcher 77769, and Disengage 781, in combat. Each reads whether the autorepeat slot
         * still holds Auto Shot right after the cast.
         *
         * `scatter=<on|off>,disengage=..,trap=..,feign=..,launcher=..,arcane=..`; `refused` for a cast without
         * SPELL_GO, `noauto` when Auto Shot did not start. OK
         * `scatter=off,disengage=off,trap=off,feign=off,launcher=off,arcane=on`; BUG
         * `scatter=refused,disengage=on,trap=on,feign=off,launcher=on,arcane=refused` (a shot has half a second of cast
         * time there, so none goes off at once, and the feign's own aura already stops every cast).
         */
        class HunterAutoShotOff : public HunterProofScenario
        {
        public:
            HunterAutoShotOff() : HunterProofScenario("hunter-auto-shot-off", 2580, "hunterAutoShotOff") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kAutoShot, kArcane, kScatter, kTrap, kFeign, kLauncher, kDisengage };
            }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override { return AutoShotPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                uint32 const spell = kCasts[k];
                if (atRead)
                {
                    if (spell == kFeign)
                    {
                        p->Auras().RemoveAurasDueToSpell(kFeign);
                    }
                    return;
                }
                bool const self = spell == kTrap || spell == kFeign || spell == kLauncher || spell == kDisengage;
                if (spell == kDisengage)
                {
                    p->Combat().SetInCombatWith(camel);
                }
                ReadyCast(*p, spell);
                bool const started = StartAutoShot(*p, *camel);
                size_t const from = m_rec.Packets().size();
                p->CastSpell(self ? static_cast<Unit*>(p) : static_cast<Unit*>(camel), spell, false);
                bool const went = CastsSince(m_rec, from, *p, spell) >= 1;
                m_words[k] = !started ? "noauto" : !went ? "refused" : AutoShotOn(*p) ? "on" : "off";
                m_rec.Note("after " + U(spell) + ": Auto Shot " + m_words[k]);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const line = "scatter=" + m_words[1] + ",disengage=" + m_words[5] + ",trap=" + m_words[2] +
                                         ",feign=" + m_words[3] + ",launcher=" + m_words[4] + ",arcane=" + m_words[0];
                bool const ok = line == "scatter=off,disengage=off,trap=off,feign=off,launcher=off,arcane=on";
                std::string const detail = "Scatter Shot, Disengage, Freezing Trap, Feign Death and Trap Launcher turn "
                                           "Auto Shot off, Arcane Shot does not";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kArcane = 3044;
            static constexpr uint32 kScatter = 19503;
            static constexpr uint32 kTrap = 1499;
            static constexpr uint32 kFeign = 5384;
            static constexpr uint32 kDisengage = 781;
            static constexpr uint32 kLauncher = 77769;
            static constexpr uint32 kCasts[] = { kArcane, kScatter, kTrap, kFeign, kLauncher, kDisengage };
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 1000;
            static constexpr size_t kSteps = 6;

            std::string m_words[kSteps];
        };

        /**
         * S3570 `hunter-auto-shot-moving`: the same hunter. One step: Auto Shot started standing, then one movement
         * word with MOVEFLAG_FORWARD, so that he counts as moving until the read 8 s later.
         *
         * `moving=<autos>,slot=<on|off>`. A 3.0 s bow fires at the start and 3 and 6 s later: OK `moving=3,slot=on`;
         * BUG `moving=0,slot=on` (the shot waited for him to stop).
         */
        class HunterAutoShotMoving : public HunterProofScenario
        {
        public:
            HunterAutoShotMoving() : HunterProofScenario("hunter-auto-shot-moving", 3570, "hunterAutoShotMoving") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kAutoShot }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(1, WaitRead(kStepMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override { return AutoShotPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 1)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    uint32 const area = p->GetMap()->GetTerrain()->GetAreaId(p->Where().X(), p->Where().Y(),
                                                                             p->Where().Z());
                    if (area)
                    {
                        st.plan.exploredAreas.insert(area);
                    }
                    m_from = m_rec.Packets().size();
                    bool const on = StartAutoShot(*p, *camel);
                    Move(*p, MOVEFLAG_FORWARD);
                    m_rec.Note(std::string("Auto Shot started: ") + Word(on) + ", he moves");
                    return;
                }
                m_autos = CastsSince(m_rec, m_from, *p, kAutoShot);
                m_on = AutoShotOn(*p);
                Move(*p, MOVEFLAG_NONE);
                StopAutoShot(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(a step did not run)";
                }
                bool const ok = m_autos == 3 && m_on;
                std::string const line = "moving=" + std::to_string(m_autos) + ",slot=" + (m_on ? "on" : "off");
                std::string const detail = "Auto Shot is fired while the hunter moves";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kStepMs = 9000;
            static constexpr uint32 kReadMs = 8000;

            /// One movement word as his client sends it, one yard east of where he stands when he sets off.
            static void Move(Player& p, MovementFlags flags)
            {
                MovementInfo word = p.ClientStatus();
                word.SetMovementFlags(flags);
                float const x = p.Where().X() - (flags == MOVEFLAG_NONE ? 0.0f : 1.0f);
                word.ChangePosition(x, p.Where().Y(), p.Where().Z(), p.Where().Facing());
                MovementHandlers::HandleMoverRelocation(*SessionOf(p), &p, word);
            }

            size_t m_from = 0;
            uint32 m_autos = 0;
            bool m_on = false;
        };
    }

    void RegisterHunterAutoShotScenarios(Runner& r)
    {
        r.Register(new HunterAimedSwing());
        r.Register(new HunterAutoShotOff());
        r.Register(new HunterAutoShotMoving());
    }
}
