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

#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Vehicle.h"
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"
#include "movement/typedefs.h"
#include "spells/data/SpellMgr.h"
#include "wire/MonsterMoveCodec.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestLeapOfFaith.cpp
 * @brief The priest's Leap of Faith scenario, order 1211: his Leap of Faith at a friendly Camel twenty yards in front
 * of him, and where the Camel stands two seconds later.
 * Also order 1441: Leap of Faith at a rooted and at a mounted friend.
 */

namespace Harness
{
    namespace
    {
        /**
         * S1211 `priest-leap-of-faith`: Leap of Faith (73325) pulls the friendly unit it is cast at to the priest: its
         * dummy effect has the unit cast, triggered, the jump 92832 at the point the radius of 92833's effect 0 (1
         * yard) ahead of him, whose jump effect moves the unit there and sends its spline, then the dummy aura 92572
         * at itself. The jump moves at kRetailSpeed, the speed the retail 4.3.4 sniff (kerhong/Sniffs15595,
         * 2012-05-28) measures in its five pulls (packets 21369, 39813, 67099, 99028 and 133404: the 3D leg over the
         * MoveTime, 49.95 to 50.00), on one parabolic leg of the client's gravity, as each of those splines carries
         * it.
         * Staged: a level 85 human priest (StagedCasterScenario with CLASS_PRIEST) with no talents and Leap of Faith
         * learned, facing the Camel kCamelYards yards in front of him. Steps, kStepMs apart, each a wait whose own read
         * comes right after it acts:
         *  1. the Camel given his faction by call, so it is friendly to him; its distance from him noted; his mana set
         *     to its maximum by call; then his Leap of Faith at it through the cast handler's calls;
         *  2. the Camel's distance from him noted.
         * A distance is the one between the two units' centres on the ground plane, in whole yards, rounded.
         *
         * `leap`: `casts=<casts>,jump=<moves>,speed=<speed>,gravity=<gravity>,points=<points>,start=<yards>,
         * end=<yards>`, where <casts> is the spells of 73325, 92832 and 92572 whose SMSG_SPELL_GO step 1's windows
         * hold, in that order and joined by `+`, `none` for none of them; <moves> is the number of SMSG_MONSTER_MOVE
         * packets in those windows; <speed>, <gravity> and <points> are read from the first of them that the wire
         * codec decodes (Wire::DecodeMonsterMove) with a trajectory (Wire::kSplineFlagTrajectory): its 3D leg, start
         * to destination, over its duration, in whole yards a second; its vertical acceleration, in whole yards a
         * second squared; its path's point count; each `-` when no such packet came; <yards> is the Camel's distance
         * from him at step 1, before the cast, then at step 2. 92832, triggered with no visual and no speed, is
         * announced as a hidden cast; its jump is the move. OK at casts holding 73325 and 92572, a
         * trajectory read with one point, a speed within kSpeedSlack of kRetailSpeed, a vertical acceleration within
         * kGravitySlack (a fraction) of the client's gravity (Movement::gravity), a start of at least kStartYards and
         * an end of at most kPulledYards, with the Camel friendly to him at the cast. The detail text names the
         * unrounded duration, leg, speed and vertical acceleration, and the landing distance, the radius of 92833's
         * effect 0 in the client's data; 92833's print pins the radius index that effect holds.
         */
        class PriestLeapOfFaith : public StagedCasterScenario
        {
        public:
            PriestLeapOfFaith() : StagedCasterScenario("priest-leap-of-faith", 1211, "leap", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kLeapOfFaith }; }
            float TargetDistance() const override { return kCamelYards; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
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
                if (atRead || k >= kSteps)
                {
                    return;
                }
                if (!target)
                {
                    m_rec.Note("no Camel");
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    target->setFaction(p->getFaction());
                    reads["friendly"] = p->IsFriendlyTo(target) ? 1 : 0;
                    reads["yards"] = Yards(p, target);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    m_rec.Note("the Camel given his faction " + U(p->getFaction()) + " by call: " +
                               (reads["friendly"] ? "friendly to him" : "not friendly to him") + "; " +
                               std::to_string(reads["yards"]) + " yards from him; his " + U(kLeapOfFaith) + " at it");
                    CastAsHandler(p, kLeapOfFaith, target, uint8(k + 1));
                    m_rec.Note("after the cast: the Camel " + std::to_string(Yards(p, target)) + " yards from him");
                }
                else
                {
                    reads["yards"] = Yards(p, target);
                    m_rec.Note("the Camel " + std::to_string(reads["yards"]) + " yards from him");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                Seen const& seen = st.seen[0];
                std::string casts;
                for (const uint32 spell : { kLeapOfFaith, kJump, kJumpAura })
                {
                    if (Triggered(seen, spell))
                    {
                        casts += (casts.empty() ? "" : "+") + U(spell);
                    }
                }
                if (casts.empty())
                {
                    casts = "none";
                }
                const uint32 moves = MovesIn(0);
                const JumpRead jump = JumpIn(0);
                const float gravity = float(Movement::gravity);
                const bool flies = jump.read && jump.points == 1 &&
                                   std::fabs(jump.speed - kRetailSpeed) <= kSpeedSlack &&
                                   std::fabs(jump.gravity - gravity) <= kGravitySlack * gravity;
                const int64 start = Kept(st, 0, "yards");
                const int64 end = Kept(st, 1, "yards");
                const bool ok = Kept(st, 0, "friendly") == 1 && Triggered(seen, kLeapOfFaith) &&
                                Triggered(seen, kJumpAura) && flies && start >= kStartYards && end >= 0 &&
                                end <= kPulledYards;
                const std::string value =
                    "casts=" + casts + ",jump=" + U(moves) +
                    ",speed=" + (jump.read ? std::to_string(std::lround(jump.speed)) : std::string("-")) +
                    ",gravity=" + (jump.read ? std::to_string(std::lround(jump.gravity)) : std::string("-")) +
                    ",points=" + (jump.read ? U(jump.points) : std::string("-")) + ",start=" + Number(start) +
                    ",end=" + Number(end);
                const std::string spline =
                    jump.read ? "its spline " + U(jump.durationMs) + " ms over " + TwoDecimals(jump.leg) +
                                    " yards, " + TwoDecimals(jump.speed) + " yards a second, vertical acceleration " +
                                    TwoDecimals(jump.gravity)
                              : std::string("no spline with a trajectory");
                const std::string detail =
                    "wanted his " + U(kLeapOfFaith) + " at the friendly Camel, then " + U(kJump) + " (no go: " +
                    "triggered, no visual) and " + U(kJumpAura) + " cast by it, an SMSG_MONSTER_MOVE for its " +
                    "jump with one point at " + OneDecimal(kRetailSpeed) + " yards a second (within " +
                    OneDecimal(kSpeedSlack) + ") and the client's gravity " + TwoDecimals(gravity) + " (within " +
                    std::to_string(std::lround(kGravitySlack * 100.0f)) + "%), " + spline + ", and the Camel, at " +
                    "least " + std::to_string(kStartYards) + " yards from him at the cast, at most " +
                    std::to_string(kPulledYards) + " yards from him " + U(kStepMs) +
                    " ms later; it lands " + OneDecimal(LandingYards()) + " yards ahead of him (" + U(kFront) +
                    "'s effect 0 radius)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kLeapOfFaith = 73325;
            static constexpr uint32 kJump = 92832;
            static constexpr uint32 kJumpAura = 92572;
            static constexpr uint32 kFront = 92833;
            static constexpr float kCamelYards = 20.0f;
            static constexpr int64 kStartYards = 15;
            static constexpr int64 kPulledYards = 5;
            static constexpr uint32 kStepMs = 2000;
            static constexpr size_t kSteps = 2;
            static constexpr float kRetailSpeed = 50.0f;
            static constexpr float kSpeedSlack = 0.5f;
            static constexpr float kGravitySlack = 0.02f;

            /// A jump as an SMSG_MONSTER_MOVE tells it to the clients.
            struct JumpRead
            {
                bool read = false;          ///< a monster move whose flags hold the trajectory was read whole
                uint32 durationMs = 0;      ///< its duration
                uint32 points = 0;          ///< its path's point count
                float leg = 0.0f;           ///< the 3D distance from its start to its destination
                float speed = 0.0f;         ///< `leg` over the duration, in yards a second
                float gravity = 0.0f;       ///< its vertical acceleration
            };

            /// The distance between the centres of `a` and `b` on the ground plane, in whole yards, rounded.
            static int64 Yards(Unit const* a, Unit const* b)
            {
                const float dx = a->Where().X() - b->Where().X();
                const float dy = a->Where().Y() - b->Where().Y();
                return int64(std::lround(std::sqrt(dx * dx + dy * dy)));
            }

            /// The SMSG_MONSTER_MOVE packets in step k's windows.
            uint32 MovesIn(uint32 k) const
            {
                uint32 moves = 0;
                const std::vector<std::string> windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    moves += uint32(m_rec.SeenIn(windows[w], SMSG_MONSTER_MOVE).size());
                }
                return moves;
            }

            /// The first SMSG_MONSTER_MOVE in step k's windows that ReadJump reads; `read` false when none.
            JumpRead JumpIn(uint32 k) const
            {
                const std::vector<std::string> windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> moves = m_rec.SeenIn(windows[w], SMSG_MONSTER_MOVE);
                    for (size_t i = 0; i < moves.size(); ++i)
                    {
                        JumpRead jump;
                        if (ReadJump(moves[i]->payload, jump))
                        {
                            return jump;
                        }
                    }
                }
                return JumpRead();
            }

            /// Reads an SMSG_MONSTER_MOVE body with the wire codec (Wire::DecodeMonsterMove): its point count (a linear
            /// path's destination and middle points, an uncompressed path's points), its duration, its leg from its
            /// start to its last point and its vertical acceleration. False when the body does not decode, when its
            /// flags lack the trajectory, and for a duration of 0.
            static bool ReadJump(std::vector<uint8> const& payload, JumpRead& jump)
            {
                if (payload.empty())
                {
                    return false;
                }
                ByteBuffer body;
                body.append(&payload[0], payload.size());
                Wire::MonsterMove move;
                if (!Wire::DecodeMonsterMove(body, SMSG_MONSTER_MOVE, move).ok() ||
                    !(move.flags & Wire::kSplineFlagTrajectory) || !move.duration)
                {
                    return false;
                }
                const bool linear = move.path == Wire::SplinePath::Linear;
                Wire::Vec3 const& to =
                    linear ? move.destination : (move.points.empty() ? move.start : move.points.back());
                const float dx = to.x - move.start.x;
                const float dy = to.y - move.start.y;
                const float dz = to.z - move.start.z;
                jump.read = true;
                jump.durationMs = move.duration;
                jump.points = linear ? uint32(move.packedOffsets.size() + 1) : uint32(move.points.size());
                jump.leg = std::sqrt(dx * dx + dy * dy + dz * dz);
                jump.speed = jump.leg * 1000.0f / float(move.duration);
                jump.gravity = move.verticalAcceleration;
                return true;
            }

            /// The radius of kFront's effect 0 in the client's data; 0 when the store lacks the spell or the effect.
            static float LandingYards()
            {
                SpellEntry const* front = sSpellStore.LookupEntry(kFront);
                SpellEffectEntry const* effect = front ? front->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                return effect ? GetSpellRadius(sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex())) : 0.0f;
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            static std::string Number(int64 value)
            {
                return value == -2 ? std::string("unread") : std::to_string(value);
            }

            /// `value` with one decimal.
            static std::string OneDecimal(float value)
            {
                char text[32];
                snprintf(text, sizeof(text), "%.1f", value);
                return text;
            }

            /// `value` with two decimals.
            static std::string TwoDecimals(float value)
            {
                char text[32];
                snprintf(text, sizeof(text), "%.2f", value);
                return text;
            }
        };

        /**
         * S1441 `priest-leap-of-faith-states`: Leap of Faith on a rooted friend, a mounted friend and a friend under
         * Carrying Winds. A rooted friend is pulled and stays rooted; a mounted friend is pulled as any other; a
         * friend under Carrying Winds is refused (patch 4.3.2). The Camel stands for the player (a creature, so no
         * taxi: a friend in a taxi flight is the dev client's). Staged as PriestLeapOfFaith (1211): a level 85 human
         * priest, no talents, Leap of Faith learned, four Camels at kCamelYards in front of him, each given his faction
         * by call so it is friendly to him. Steps, kStepMs apart, each a wait whose own read comes right after it acts:
         *  1. Camel 1 as it is: his Leap of Faith at it (his cooldown taken off by call first, his mana full);
         *  2. Camel 2 rooted by Entangling Roots (339) put on it as the GM aura command puts it; the cast; Camel 1's
         *     distance from him read;
         *  3. Camel 3 mounted (Unit::Mount, a mount display of kMountDisplay, the state a mount aura leaves); the cast;
         *     Camel 2's distance read;
         *  4. Camel 4 given Carrying Winds (106664) as the GM aura command puts it; the cast; Camel 3's distance read;
         *  5. Camel 4's distance read.
         *
         * `leapStates`: `plain=<start>/<end>/<92572 held at the cast 1 or 0>,rooted=<start>/<end>/<aura>/<rooted
         * 1 or 0 after the pull>,mounted=<start>/<end>/<aura>/<mounted 1 or 0>,winds=<start>/<end>/<aura>`, each
         * distance in whole yards from him. OK when each Camel starts at least kStartYards yards away and was friendly,
         * the plain, the rooted and the mounted Camel end within kPulledYards (the jump lands 1 yard ahead of him,
         * `LeapOfFaith.cpp` LandingDistance) and hold 92572, the rooted one still rooted when read after its pull, the
         * mounted one still mounted, and the Camel under Carrying Winds ends where it started with no 92572. Before the
         * change the rooted Camel stayed where it was and the Camel under Carrying Winds was pulled. `Unit::Mount` on a
         * creature only sets the display and UNIT_FLAG_MOUNT and nothing in the jump clears it, so the mounted Camel
         * stands for a mounted unit's pull as the plain case's; no mount aura is staged.
         */
        class PriestLeapOfFaithStates : public StagedCasterScenario
        {
        public:
            PriestLeapOfFaithStates() : StagedCasterScenario("priest-leap-of-faith-states", 1441, "leapStates", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kLeapOfFaith }; }
            float TargetDistance() const override { return kCamelYards; }
            uint32 TargetCount() const override { return 4; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 camel : { 0u, 1u, 2u, 3u, 3u })
                {
                    Step wait = Wait(kStepMs);
                    wait.target = camel;
                    steps.push_back(wait);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
// 73325: 49 fields, fnv c18f422e
{ 73325, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 140 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 92572 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 92572: 26 fields, fnv 94682854
{ 92572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 36 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92832: 26 fields, fnv e4528559
{ 92832, { { "eff0.present", 1 }, { "eff0.Effect", 42 }, { "eff0.EffectAmplitude", 1077936128 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 150 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92833: 26 fields, fnv 644f4b9b
{ 92833, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 92832 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 6 }, { "eff0.EffectRadiusIndex_1", 16 }, { "eff0.ImplicitTarget_0", 57 }, { "eff0.ImplicitTarget_1", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 339: 26 fields, fnv 73d36d68
{ 339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k > 0)
                {
                    Creature* before = Get(st.targets[k - 1]);
                    st.seen[k - 1].reads["end"] = before ? Yards(p, before) : -1;
                    st.seen[k - 1].reads["rootedAfter"] = before && before->IsRooted() ? 1 : 0;
                    m_rec.Note("the Camel before: " + std::to_string(st.seen[k - 1].reads["end"]) + " yards from him");
                }
                if (k == 4)
                {
                    return;
                }
                target->setFaction(p->getFaction());
                reads["friendly"] = p->IsFriendlyTo(target) ? 1 : 0;
                if (k == 1)
                {
                    PutReadyAura(target, kRoot, kRootMs, p);
                }
                else if (k == 2)
                {
                    target->Mount(kMountDisplay);
                }
                else if (k == 3)
                {
                    PutAura(target, kCarryingWinds);
                }
                reads["rooted"] = target->IsRooted() ? 1 : 0;
                reads["mounted"] = target->IsMounted() ? 1 : 0;
                reads["start"] = Yards(p, target);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(kLeapOfFaith, true);
                m_rec.Note("the Camel " + std::string(reads["friendly"] ? "friendly" : "not friendly") + ", " +
                           (reads["rooted"] ? "rooted" : "not rooted") + ", " + (reads["mounted"] ? "mounted" : "not mounted") +
                           ", " + std::to_string(reads["start"]) + " yards from him; his " + U(kLeapOfFaith) + " at it");
                CastAsHandler(p, kLeapOfFaith, target, uint8(k + 1));
                reads["aura"] = target->Auras().HasAura(kJumpAura) ? 1 : 0;
                m_rec.Note(std::string("after the cast: ") + U(kJumpAura) + (reads["aura"] ? " held" : " not held"));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ok = true;
                std::string value;
                const char* names[] = { "plain", "rooted", "mounted", "winds" };
                for (uint32 k = 0; k < 4; ++k)
                {
                    const int64 start = Kept(st, k, "start");
                    const int64 end = Kept(st, k, "end");
                    const int64 aura = Kept(st, k, "aura");
                    const bool pulled = end >= 0 && end <= kPulledYards;
                    ok = ok && Kept(st, k, "friendly") == 1 && start >= kStartYards &&
                         (k == 3 ? end == start && aura == 0 : pulled && aura == 1) &&
                         (k == 1 ? Kept(st, k, "rootedAfter") == 1 : true) &&
                         (k == 2 ? Kept(st, k, "mounted") == 1 : true);
                    value += std::string(k ? "," : "") + names[k] + "=" + std::to_string(start) + "/" +
                             std::to_string(end) + "/" + std::to_string(aura) +
                             (k == 1 ? "/" + std::to_string(Kept(st, k, "rootedAfter"))
                                     : k == 2 ? "/" + std::to_string(Kept(st, k, "mounted")) : std::string());
                }
                return value + (ok ? "(OK: " : "(BUG: ") + "each Camel starts at least " + std::to_string(kStartYards) +
                       " yards away; the plain, the rooted and the mounted Camel end within " +
                       std::to_string(kPulledYards) + " yards holding " + U(kJumpAura) +
                       ", the rooted one still rooted; the Camel under Carrying Winds stays where it was)";
            }

        private:
            static constexpr uint32 kLeapOfFaith = 73325;
            static constexpr uint32 kJumpAura = 92572;
            static constexpr uint32 kRoot = 339;
            static constexpr uint32 kCarryingWinds = 106664;
            static constexpr int32 kRootMs = 30000;
            static constexpr uint32 kMountDisplay = 14337;
            static constexpr float kCamelYards = 20.0f;
            static constexpr int64 kStartYards = 15;
            static constexpr int64 kPulledYards = 5;
            static constexpr uint32 kStepMs = 2000;
            static constexpr size_t kSteps = 5;

            static int64 Yards(Unit const* a, Unit const* b)
            {
                const float dx = a->Where().X() - b->Where().X();
                const float dy = a->Where().Y() - b->Where().Y();
                return int64(std::lround(std::sqrt(dx * dx + dy * dy)));
            }

            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }
        };

        /**
         * S3578 `priest-leap-of-faith-vehicle`: Leap of Faith at a friendly Camel that rides a demolisher (28094) the
         * priest owns. One step.
         *
         * `leapVehicle=boarded=<1 or 0>,aura=<92572 held after the cast>`. OK at `boarded=1,aura=0`; BUG at `aura=1`. He
         * sits in a passenger seat: in the control seat the Camel itself would be the demolisher's charmer.
         */
        class PriestLeapOfFaithVehicle : public StagedCasterScenario
        {
        public:
            PriestLeapOfFaithVehicle()
                : StagedCasterScenario("priest-leap-of-faith-vehicle", 3578, "leapVehicle", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { 73325 }; }
            float TargetDistance() const override { return 20.0f; }

            std::vector<Step> Steps() const override { return { Wait(2000) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
// 73325: 49 fields, fnv c18f422e
{ 73325, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 140 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 92572 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 92572: 26 fields, fnv 94682854
{ 92572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 36 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92832: 26 fields, fnv e4528559
{ 92832, { { "eff0.present", 1 }, { "eff0.Effect", 42 }, { "eff0.EffectAmplitude", 1077936128 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 150 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92833: 26 fields, fnv 644f4b9b
{ 92833, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 92832 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 6 }, { "eff0.EffectRadiusIndex_1", 16 }, { "eff0.ImplicitTarget_0", 57 }, { "eff0.ImplicitTarget_1", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 339: 26 fields, fnv 73d36d68
{ 339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k != 0)
                {
                    return;
                }
                float const x = target->Where().X();
                float const y = target->Where().Y() + 3.0f;
                Creature* const vehicle = Spawn(28094, x, y, Ground(x, y, target->Where().Z()), 0.0f);
                if (!vehicle || !vehicle->IsVehicle())
                {
                    m_rec.Note("the demolisher did not spawn as a vehicle");
                    return;
                }
                Silence(vehicle);
                vehicle->SetOwnerGuid(p->GetObjectGuid());
                vehicle->setFaction(p->getFaction());
                target->setFaction(p->getFaction());
                VehicleInfo* const seats = vehicle->GetVehicleInfo();
                for (uint8 seat = 0; seat < MAX_VEHICLE_SEAT && !target->IsBoarded(); ++seat)
                {
                    if (seats->IsSeatAvailableFor(target, seat) && !(seats->GetSeatEntry(seat)->Flags & SEAT_FLAG_CAN_CONTROL))
                    {
                        seats->Board(target, seat);
                    }
                }
                m_boarded = target->IsBoarded() ? 1 : 0;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(73325, true);
                CastAsHandler(p, 73325, target, uint8(k + 1));
                m_aura = target->Auras().HasAura(92572) ? 1 : 0;
                vehicle->GetVehicleInfo()->UnBoard(target, false);
            }

            std::string Own(St const& st) const override
            {
                std::string const value = "boarded=" + std::to_string(m_boarded) + ",aura=" + std::to_string(m_aura);
                bool const ok = st.steps.size() == 1 && m_boarded == 1 && m_aura == 0;
                return value + (ok ? "(OK: " : "(BUG: ") + "Leap of Faith refuses a friend riding a player's vehicle)";
            }

        private:
            int m_boarded = 0;
            int m_aura = 0;
        };
    }

    void RegisterPriestLeapOfFaithScenarios(Runner& r)
    {
        r.Register(new PriestLeapOfFaith());
        r.Register(new PriestLeapOfFaithStates());
        r.Register(new PriestLeapOfFaithVehicle());
    }
}
