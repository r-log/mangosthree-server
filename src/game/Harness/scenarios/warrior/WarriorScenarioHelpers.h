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

#ifndef MANGOS_HARNESS_SCENARIOS_WARRIOR_WARRIORSCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_WARRIOR_WARRIORSCENARIOHELPERS_H

#include "Harness/StagedWarriorScenario.h"
#include "wire/MonsterMoveCodec.h"
#include "social/Group.h"
#include "spells/SpellScriptQueries.h"
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/pipeline/Spell.h"
#include "maps/GridMap.h"
#include "spells/SpellCooldownMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <vector>

/**
 * @file WarriorScenarioHelpers.h
 * @brief What the warrior scenario files share, kept once here (in namespace WarriorScenarios): the base of the proof
 * scenarios, whose steps are waits and casts and whose acts are in ReadOwn, the reads of what an act kept, and the
 * names of a cast's refusal.
 *
 * It names no spells/classes/warrior/ header and calls no Warrior:: leaf (the fixture builds on master as on the head); a
 * value a leaf reckons is typed in the scenario as a local helper quoting its source. Later PRs append below.
 */

namespace Harness
{
    namespace WarriorScenarios
    {
        /**
         * The prints every warrior scenario reaches: the three stances (2457, 71, 2458) and their passives (21156, 7376,
         * 7381), Defensive State (5301; its trigger 5302 is absent), Victorious State (32215) and Victorious (32216), as
         * prints.py writes them from the client data. `extras` are the scenario's own spells, put after them; the absent
         * 5302 closes the list.
         */
        inline std::vector<SpellPrint> WarriorPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
        {
            std::vector<SpellPrint> prints =
            {
// 2457: 26 fields, fnv 3a66c6fa
{ 2457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71: 26 fields, fnv 2f549369
{ 71, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2458: 26 fields, fnv aeb2da00
{ 2458, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 21156: 49 fields, fnv 545afa07
{ 21156, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7376: 49 fields, fnv c382d6bf
{ 7376, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 10 }, { "eff2.EffectBasePoints", 400 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 7381: 26 fields, fnv 806468e6
{ 7381, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5301: 49 fields, fnv de636d32
{ 5301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5302 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 32215: 26 fields, fnv 661fa801
{ 32215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 32216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32216: 26 fields, fnv ba87eed9
{ 32216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
{ 5302, { { "absent", 1 } } },
            };
            prints.insert(prints.end() - 1, extras.begin(), extras.end());
            return prints;
        }

        /// What BleedView reads of one periodic damage holder: whether `caster` has one on the target, and its first
        /// damage effect as the aura holds it.
        struct BleedRead
        {
            bool found = false;             ///< a holder of the spell by the caster with a periodic damage effect
            int32 amount = 0;               ///< the damage of one tick, as the aura holds it
            int32 amountBeforeDone = 0;     ///< the same before its caster's bonus
            uint32 periodMs = 0;            ///< the time between ticks
            uint32 remainingTicks = 0;      ///< the ticks left
            int32 remainingMs = 0;          ///< the holder's time left; -1 when it does not run out
            uint32 stacks = 0;              ///< the holder's stack
        };

        /// The periodic damage `caster` has put on `target` with `spellId` (Rend's 94009, Deep Wounds' 12721), read with
        /// FindPeriodicDamage (spells/SpellScriptQueries.h): its first damage effect, `found` false when there is none.
        inline BleedRead BleedView(Unit const& target, ObjectGuid caster, uint32 spellId)
        {
            BleedRead read;
            std::vector<PeriodicDamageView> views;
            if (FindPeriodicDamage(target, caster, &spellId, 1, views) == 0)
            {
                return read;
            }
            read.found = true;
            read.amount = views[0].amount;
            read.amountBeforeDone = views[0].amountBeforeDone;
            read.periodMs = views[0].periodMs;
            read.remainingTicks = views[0].remainingTicks;
            read.remainingMs = views[0].remainingMs;
            read.stacks = views[0].stacks;
            return read;
        }

        /// The ExtraTargets() offsets of `count` Camels (at most five) within five yards of the first Camel, each at least
        /// two yards from the others (the first Camel is three yards ahead of him; an offset is the yards
        /// ahead of the first Camel and to its side): Cleave, Sweeping Strikes, Bladestorm and Blitz reach them.
        inline std::vector<std::pair<float, float> > NearCamels(size_t count)
        {
            static std::pair<float, float> const offsets[] = { { 0.0f, 3.0f }, { 0.0f, -3.0f }, { 3.0f, 0.0f }, { 2.1f, 2.1f }, { 2.1f, -2.1f } };
            std::vector<std::pair<float, float> > around;
            for (size_t i = 0; i < count && i < sizeof(offsets) / sizeof(offsets[0]); ++i)
            {
                around.push_back(offsets[i]);
            }
            return around;
        }

        /**
         * What the warrior proof scenarios share: a level 85 human warrior with no talents (StagedWarriorScenario) and
         * the reads of what each step's act kept. Every ReadOwn marks its step `ran` (at the act) and `read` (at the read);
         * Kept reads a mark or a value, AllStepsRan checks the marks of every step.
         */
        class WarriorProofScenario : public StagedWarriorScenario
        {
        public:
            WarriorProofScenario(char const* name, int order, char const* ownCategory)
                : StagedWarriorScenario(name, order, ownCategory) {}

        protected:
            /// Marks step k `ran` at its act and `read` at its read; false for a step the scenario does not have.
            static bool Mark(St& st, uint32 k, bool atRead)
            {
                if (k >= st.seen.size())
                {
                    return false;
                }
                st.seen[k].reads[atRead ? "read" : "ran"] = 1;
                return true;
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

            /// Whether there are `steps` steps and every one of them ran and was read.
            static bool AllStepsRan(St const& st, size_t steps)
            {
                if (st.steps.size() != steps)
                {
                    return false;
                }
                bool ran = true;
                for (uint32 k = 0; k < steps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                return ran;
            }

            /// The area under (x, y, z), read off the map's terrain, added to the areas his own movement explores
            /// (QuestPlan::exploredAreas): his charge, intercept, intervene or leap moves him there, the move explores it
            /// (Player::CheckAreaExploreAndOutdoor: box run w1m-all-run1, EXPLORE_AREA criteria 903 fired), and noPersistence
            /// judges each such criteria the run fires against those areas. Called before each move, with its landing point.
            void PlanExploration(St& st, float x, float y, float z)
            {
                Load(x, y);
                Map* map = GetMap();
                uint32 const area = map ? map->GetTerrain()->GetAreaId(x, y, z) : 0;
                if (area)
                {
                    st.plan.exploredAreas.insert(area);
                }
                m_rec.Note("the area under his landing point: " + U(area) + ", explored by his movement");
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// A cast refusal's name, as the scenarios of the warrior read it; its number for any other.
            static std::string RefusalName(int32 result)
            {
                switch (result)
                {
                    case -1:                                return "none";
                    case SPELL_FAILED_ONLY_SHAPESHIFT:      return "only-shapeshift";
                    case SPELL_FAILED_NOT_SHAPESHIFT:       return "not-shapeshift";
                    case SPELL_FAILED_CASTER_AURASTATE:     return "caster-aurastate";
                    case SPELL_FAILED_TARGET_AURASTATE:     return "target-aurastate";
                    case SPELL_FAILED_NOT_READY:            return "not-ready";
                    case SPELL_FAILED_NO_POWER:             return "no-power";
                    case SPELL_FAILED_OUT_OF_RANGE:         return "out-of-range";
                    default:                                return "result" + std::to_string(result);
                }
            }

            /// Whether `result` is one of the two errors a cast in a wrong stance answers.
            static bool IsShapeshiftError(int32 result)
            {
                return result == SPELL_FAILED_ONLY_SHAPESHIFT || result == SPELL_FAILED_NOT_SHAPESHIFT;
            }

            /// How step k's cast of `spell` ended, as a trace prints it: `refused:<name>` when the client was told it
            /// failed, `hit` when its damage log came, `none` when neither did.
            std::string CastWord(St const& st, uint32 k, uint32 spell) const
            {
                int32 const refused = CastFailedResult(k, spell);
                if (refused >= 0)
                {
                    return "refused:" + RefusalName(refused);
                }
                return k < st.seen.size() && st.seen[k].logRead ? "hit" : "none";
            }

            /// One periodic damage tick of his, as the log reader gives it.
            struct PeriodicTickRead
            {
                int64 amount = 0;
                bool crit = false;
            };

            /// The periodic damage logs of `spell` he dealt in step k's windows, in order, each with its crit flag.
            std::vector<PeriodicTickRead> PeriodicTicksOf(uint32 k, uint32 spell) const
            {
                std::vector<PeriodicTickRead> ticks;
                std::string const head = "tick self.tick." + U(spell) + "=";
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> const fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &logs[i]->payload[0],
                                                                                       logs[i]->payload.size(), m_rec.Roles());
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            unsigned amount = 0, crit = 0;
                            if (fields[f].compare(0, head.size(), head) == 0 &&
                                sscanf(fields[f].c_str() + head.size(), "%u/%u", &amount, &crit) == 2)
                            {
                                PeriodicTickRead tick;
                                tick.amount = amount;
                                tick.crit = crit != 0;
                                ticks.push_back(tick);
                            }
                        }
                    }
                }
                return ticks;
            }
        };

        /// A spline as an SMSG_MONSTER_MOVE tells it to the clients, read with the wire codec.
        struct MoveRead
        {
            bool read = false;          ///< a move of the unit that the codec decodes with a duration was read whole
            uint32 durationMs = 0;      ///< its MoveTime
            float leg = 0.0f;           ///< the 3D length of its path: start, the unpacked middle points of a linear path, last point
            float ground = 0.0f;        ///< the same on the ground plane
            float speed = 0.0f;         ///< `leg` over the duration, in yards a second (the path over MoveTime)
            float groundSpeed = 0.0f;   ///< `ground` over the duration, in yards a second
            bool trajectory = false;    ///< the move carries a parabola
            float rise = 0.0f;          ///< a parabola's bow over its chord: its vertical acceleration times the
                                        ///< squared duration over 8, in yards; 0 with no parabola
            float dz = 0.0f;            ///< the last point's height over the start's, in yards
        };

        /**
         * What the warrior movement scenarios share (Charge, Intercept, Intervene, Heroic Leap): the first
         * SMSG_MONSTER_MOVE of a unit in a step's windows read with the wire codec (MoveIn), and the rounding of what a
         * line prints. The speed of a charge or a leap is read from the spline's packet, never from where he stands: a
         * staged player sends no movement of his own, but the server does move him along his own spline (Unit::Update
         * relocates him every 400 ms and on arrival), so where he stands after a leg is where that leg ended and a
         * scenario that casts a second time from him must account for it.
         */
        class WarriorMoveScenario : public WarriorProofScenario
        {
        public:
            WarriorMoveScenario(char const* name, int order, char const* ownCategory)
                : WarriorProofScenario(name, order, ownCategory) {}

        protected:
            /// The first SMSG_MONSTER_MOVE of `mover` in step k's windows that the codec decodes with a duration; `read`
            /// false when none.
            MoveRead MoveIn(uint32 k, ObjectGuid mover) const
            {
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> moves = m_rec.SeenIn(windows[w], SMSG_MONSTER_MOVE);
                    for (size_t i = 0; i < moves.size(); ++i)
                    {
                        MoveRead move;
                        if (ReadMoveBody(moves[i]->payload, mover, move))
                        {
                            return move;
                        }
                    }
                }
                return MoveRead();
            }

            /// Reads an SMSG_MONSTER_MOVE body with the wire codec: its mover, duration, the leg from its start to its
            /// last point (a linear path's destination, an uncompressed path's last point) and, when it carries one, its
            /// parabola. A linear path's packed middle points are unpacked (offsets from the midpoint of the start and the
            /// destination, a quarter yard a step, 11/11/10 bits), so `leg` is the routed polyline and `speed` its length
            /// over MoveTime. False when the body does not decode, names another unit, or holds a duration of 0 (a stop).
            static bool ReadMoveBody(std::vector<uint8> const& payload, ObjectGuid mover, MoveRead& out)
            {
                if (payload.empty())
                {
                    return false;
                }
                ByteBuffer body;
                body.append(&payload[0], payload.size());
                Wire::MonsterMove move;
                if (!Wire::DecodeMonsterMove(body, SMSG_MONSTER_MOVE, move).ok() || !move.duration ||
                    move.mover != mover.GetRawValue())
                {
                    return false;
                }
                bool const linear = move.path == Wire::SplinePath::Linear;
                std::vector<Wire::Vec3> route;
                route.push_back(move.start);
                if (linear)
                {
                    float const mx = (move.start.x + move.destination.x) / 2.0f;
                    float const my = (move.start.y + move.destination.y) / 2.0f;
                    float const mz = (move.start.z + move.destination.z) / 2.0f;
                    for (size_t i = 0; i < move.packedOffsets.size(); ++i)
                    {
                        uint32 const packed = move.packedOffsets[i];
                        // Sign-extend each field (ByteBuffer::appendPackXYZ keeps the low 11, 11 and 10 bits).
                        int32 const ox = int32(packed & 0x7FF) - ((packed & 0x400) ? 0x800 : 0);
                        int32 const oy = int32((packed >> 11) & 0x7FF) - (((packed >> 11) & 0x400) ? 0x800 : 0);
                        int32 const oz = int32((packed >> 22) & 0x3FF) - (((packed >> 22) & 0x200) ? 0x400 : 0);
                        Wire::Vec3 point;
                        point.x = mx - float(ox) * 0.25f;
                        point.y = my - float(oy) * 0.25f;
                        point.z = mz - float(oz) * 0.25f;
                        route.push_back(point);
                    }
                    route.push_back(move.destination);
                }
                else
                {
                    route.insert(route.end(), move.points.begin(), move.points.end());
                }
                float length = 0.0f;
                float onGround = 0.0f;
                for (size_t i = 1; i < route.size(); ++i)
                {
                    float const dx = route[i].x - route[i - 1].x;
                    float const dy = route[i].y - route[i - 1].y;
                    float const dz = route[i].z - route[i - 1].z;
                    length += std::sqrt(dx * dx + dy * dy + dz * dz);
                    onGround += std::sqrt(dx * dx + dy * dy);
                }
                float const seconds = float(move.duration) / 1000.0f;
                out.read = true;
                out.durationMs = move.duration;
                out.leg = length;
                out.dz = route.back().z - move.start.z;
                out.ground = onGround;
                out.speed = out.leg / seconds;
                out.groundSpeed = out.ground / seconds;
                out.trajectory = (move.flags & Wire::kSplineFlagTrajectory) != 0;
                out.rise = out.trajectory ? move.verticalAcceleration * seconds * seconds / 8.0f : 0.0f;
                return true;
            }

            /// `value` rounded to a whole number as a trace prints it; `-` for a spline that was not read.
            static std::string WholeText(bool read, float value)
            {
                return read ? std::to_string(std::lround(value)) : std::string("-");
            }

            /// `value` with one decimal; `-` for a spline that was not read.
            static std::string TenthsText(bool read, float value)
            {
                if (!read)
                {
                    return "-";
                }
                char text[32];
                snprintf(text, sizeof(text), "%.1f", value);
                return text;
            }

            /// Whether `value` is within `slack` of `want`.
            static bool Within(float value, float want, float slack)
            {
                return std::fabs(value - want) <= slack;
            }
        };

        /**
         * What the warrior strike scenarios share (Heroic Strike, Cleave, Execute, Slam, Victory Rush): the attack power
         * a scenario stages, the amounts of a spell's damage logs in a step's windows, a clean hit armed for each target
         * a cast reaches, and the closeness test its judges use. An attack power share is judged by what two casts at
         * two attack powers do to the logged amount: the armor and the done bonuses are the same in both, so the ratio of
         * the amounts is the ratio of the spell's own values, whatever they are.
         */
        class WarriorStrikeScenario : public WarriorProofScenario
        {
        public:
            WarriorStrikeScenario(char const* name, int order, char const* ownCategory)
                : WarriorProofScenario(name, order, ownCategory) {}

        protected:
            /// `delta` added to his melee and ranged attack power as an item's attack power stat adds it (Scenario.cpp
            /// StagePlayer does the same for a plan's attack power); his total melee attack power afterwards.
            static float AddAttackPower(Player& p, int32 delta)
            {
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(delta), true);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_VALUE, float(delta), true);
                return p.GetTotalAttackPowerValue(BASE_ATTACK);
            }

            /// His total melee attack power as a trace prints it, to the whole number.
            static int64 AttackPowerOf(Player const& p)
            {
                return int64(std::lround(p.GetTotalAttackPowerValue(BASE_ATTACK)));
            }

            /// A damage log's amount as HitAmounts writes it ("1234", or "1234c" for a crit) as a number; 0 for none.
            static int64 AmountOf(std::string const& hit)
            {
                return hit.empty() ? 0 : int64(std::strtoll(hit.c_str(), NULL, 10));
            }

            /// The amounts of the damage logs of `spell` he dealt in step k's windows, in order.
            std::vector<int64> AmountsIn(uint32 k, uint32 spell) const
            {
                std::vector<int64> amounts;
                std::vector<std::string> const hits = HitAmounts(k, spell);
                for (size_t i = 0; i < hits.size(); ++i)
                {
                    amounts.push_back(AmountOf(hits[i]));
                }
                return amounts;
            }

            /// Nothing armed but `targets` sets of a plain hit (a hit, no block, no crit), one for each target the next
            /// special attack of `attacker` rolls for: a forced outcome is taken by the first roll that asks for it, so
            /// the second and third target of a cast would roll freely with one set.
            static void ForceCleanHits(Unit const& attacker, uint32 targets)
            {
                DropForced();
                for (uint32 target = 0; target < targets; ++target)
                {
                    Force(attacker, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(attacker, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(attacker, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            /// Whether `value` is within `percent` of `want`, or within `slack` of it: the engine truncates the amount at
            /// several steps, so a small amount is off by a point or two whatever the percent says.
            static bool NearTo(double value, double want, double percent, double slack)
            {
                double const allowed = std::max(slack, std::fabs(want) * percent / 100.0);
                return std::fabs(value - want) <= allowed;
            }

            /// `value` in thousandths as a whole number, as a trace prints a ratio.
            static std::string Thousandths(double value)
            {
                return std::to_string(std::lround(value * 1000.0));
            }
        };

        /**
         * What the warrior scenarios with friends in his party share (the shouts, Rallying Cry): friends are level `level`
         * priests spawned `side` yards to his side with that level's stats, linked to one in-memory Group with him by
         * Player::SetGroup (no group row and no member row: the harness never writes to the character database), and
         * taken out of it again by GroupBreak before the run ends.
         */
        class WarriorPartyScenario : public WarriorProofScenario
        {
        public:
            WarriorPartyScenario(char const* name, int order, char const* ownCategory)
                : WarriorProofScenario(name, order, ownCategory) {}

        protected:
            /// A friend of `level` spawned `side` yards to his side and put in his group (made on the first call); NULL when
            /// the spawn failed.
            Player* JoinParty(Player& p, float side, uint32 level)
            {
                if (!m_party || p.GetGroup() != m_party.get())
                {
                    m_party.reset(new Group());
                    p.SetGroup(m_party.get(), 0);
                }
                float const y = P0.y + side;
                Player* mate = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST);
                if (!mate)
                {
                    return NULL;
                }
                mate->SetLevel(level);
                mate->InitStatsForLevel(true);
                mate->SetGroup(m_party.get(), 0);
                return mate;
            }

            /// How many members are linked to his group; 0 for none.
            static uint32 PartyMembers(Player& p)
            {
                uint32 members = 0;
                if (Group* group = p.GetGroup())
                {
                    for (GroupReference* itr = group->GetFirstMember(); itr != NULL; itr = itr->next())
                    {
                        members += itr->getSource() ? 1 : 0;
                    }
                }
                return members;
            }

            /// He and each of `mates` leave the group, which is deleted.
            void GroupBreak(Player* p, std::vector<Player*> const& mates)
            {
                if (!m_party)
                {
                    return;
                }
                if (p && p->GetGroup() == m_party.get())
                {
                    p->SetGroup(NULL);
                }
                for (size_t i = 0; i < mates.size(); ++i)
                {
                    if (mates[i] && mates[i]->GetGroup() == m_party.get())
                    {
                        mates[i]->SetGroup(NULL);
                    }
                }
                m_party.reset();
                m_rec.Note("he and his friends left the group");
            }

            std::unique_ptr<Group> m_party;     ///< the group he and his friends are linked to; never stored
        };

        /**
         * The prints every Fury scenario reaches, after the warrior base (WarriorPrints): the primary tree's own
         * spells, which the Fury staging teaches with its first talent (FuryTalents; Player::LearnTalent,
         * ApplyPrimaryTalentTree): Bloodthirst (23881), Dual Wield Specialization (23588), Precision (29592) and the
         * mastery Unshackled Fury (76856), and the warrior's Mastery passive (86479), as prints.py writes them from the
         * client data. `extras` are the scenario's own spells, put after them; one the list already holds (a scenario
         * that names the tree's spells in its own fingerprint) is printed once.
         */
        inline std::vector<SpellPrint> FuryPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
        {
            static std::vector<SpellPrint> const tree =
            {
// 23881: 49 fields, fnv 73827e35
{ 23881, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1057451147 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23588: 72 fields, fnv cf6a4a94
{ 23588, { { "eff0.present", 1 }, { "eff0.Effect", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 122 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 29592: 72 fields, fnv cabd1619
{ 29592, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 318 }, { "eff1.EffectBasePoints", -6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 344 }, { "eff2.EffectBasePoints", 40 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 76856: 72 fields, fnv 6f848422
{ 76856, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1085485875 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBonusCoefficient", 1085485875 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 560 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86479: 26 fields, fnv d7de8265
{ 86479, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            std::vector<SpellPrint> prints = tree;
            for (SpellPrint const& extra : extras)
            {
                bool held = false;
                for (SpellPrint const& own : tree)
                {
                    held = held || own.spell == extra.spell;
                }
                if (!held)
                {
                    prints.push_back(extra);
                }
            }
            return WarriorPrints(prints);
        }

        /**
         * The prints every Fury scenario that stages the 30-point path (FuryPath()) reaches, after the primary tree's
         * (FuryPrints): the path's talents and what they trigger, as prints.py writes them from the client data. Each
         * holder that can proc must be printed or the harness refuses the step (RunStep): Cruelty rank 2 (12852), Blood
         * Craze rank 3 (16492) and its buff (16491), Booming Voice rank 2 (12835), Piercing Howl (12323), Executioner
         * rank 2 (20503) and its buff (90806), Rude Interruption rank 1 (61216) and its 86662, Death Wish (12292),
         * Flurry rank 3 (12972) and its buff (12968), Raging Blow (85288) and its two hits (96103, 85384), Rampage
         * (29801), Heroic Fury (60970), Die by the Sword rank 2 (81914) and its heal (86624), Intensify Rage rank 2
         * (46909), Meat Cleaver rank 2 (12950) and its buff (85739), Furious Attacks (46910) and its 56112, Skirmisher
         * rank 2 (29889), Bloodsurge rank 3 (46915) and its buff (46916). `extras` are the scenario's own spells, put
         * after them; one the list already holds is printed once.
         */
        inline std::vector<SpellPrint> FuryPathPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
        {
            static std::vector<SpellPrint> const path =
            {
// 12852: 26 fields, fnv aa1478c8
{ 12852, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 6597103321088 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16492: 26 fields, fnv 2ee88f10
{ 16492, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16491 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16491: 26 fields, fnv d9ba2c6c
{ 16491, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12835: 49 fields, fnv bad6af90
{ 12835, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -30000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 549755879424 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12323: 26 fields, fnv 77354e88
{ 12323, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20503: 26 fields, fnv 914c0ee7
{ 20503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.EffectTriggerSpell", 90806 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90806: 26 fields, fnv 0dc65185
{ 90806, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61216: 26 fields, fnv f02ba36e
{ 61216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 549756010496 }, { "eff0.EffectTriggerSpell", 86662 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86662: 26 fields, fnv 3f11f5e8
{ 86662, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 144115188646281220 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12292: 49 fields, fnv f59de45c
{ 12292, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 12972: 26 fields, fnv 2d8afb22
{ 12972, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12968: 26 fields, fnv 7d635b7e
{ 12968, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85288: 49 fields, fnv f8ce3fc8
{ 85288, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 96103 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 85384 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96103: 49 fields, fnv d355828e
{ 96103, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 72 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1060034839 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85384: 49 fields, fnv d355828e
{ 85384, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 72 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1060034839 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 29801: 49 fields, fnv f46d8c69
{ 29801, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 52 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60970: 26 fields, fnv 99e621e0
{ 60970, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 7 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81914: 26 fields, fnv 5e1edd85
{ 81914, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.EffectTriggerSpell", 86624 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86624: 26 fields, fnv 949bf29e
{ 86624, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 47 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46909: 26 fields, fnv 698885c5
{ 46909, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectSpellClassMask.Flags", 269484048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12950: 26 fields, fnv 0f46d49b
{ 12950, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 85739 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85739: 26 fields, fnv 0df9ebc7
{ 85739, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46910: 26 fields, fnv c3bf527a
{ 46910, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectTriggerSpell", 56112 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56112: 26 fields, fnv b6b56580
{ 56112, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29889: 49 fields, fnv 70218526
{ 29889, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -10000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -20000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 46915: 26 fields, fnv df306c3b
{ 46915, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectTriggerSpell", 46916 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46916: 49 fields, fnv c3015ca9
{ 46916, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 2097152 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            std::vector<SpellPrint> prints = path;
            for (SpellPrint const& extra : extras)
            {
                bool held = false;
                for (SpellPrint const& own : path)
                {
                    held = held || own.spell == extra.spell;
                }
                if (!held)
                {
                    prints.push_back(extra);
                }
            }
            return FuryPrints(prints);
        }

        /**
         * What the Bloodthirst scenarios share (1911 to 1914): the Fury staging with the 30-point path (the primary
         * tree is Fury: Bloodthirst 23881 is taught with it), the buff Bloodthirst puts on him (23885: three charges,
         * 8000 ms) and the heal each charge casts (23880), the reads of the buff's charges and amount, of the heal logs
         * of 23880 he received in a step's windows, and of a cast's stored cooldown. He heals in every one of them
         * (Heals).
         *
         * The client's text of Bloodthirst reads "Instantly attack the target causing ${$AP*$m1/100} damage. In
         * addition, the next $23885n successful melee attacks will restore ${$m2/1000}.1% of the maximum health": the
         * first effect holds 80 at level 85 (43 and 0.529 a level from 10 to 80), the second 500, the percent in
         * thousandths of the maximum health.
         */
        class WarriorBloodthirstScenario : public WarriorStrikeScenario
        {
        public:
            WarriorBloodthirstScenario(char const* name, int order, char const* ownCategory)
                : WarriorStrikeScenario(name, order, ownCategory) {}

        protected:
            /// Bloodthirst, the buff it puts on him and the heal that buff casts.
            static constexpr uint32 kBloodthirst = 23881;
            static constexpr uint32 kBloodthirstBuff = 23885;
            static constexpr uint32 kBloodthirstHeal = 23880;
            /// Heroic Strike (78), 30 rage, an instant strike with a damage effect.
            static constexpr uint32 kHeroicStrike = 78;

            std::vector<std::pair<uint32, uint32> > Talents() const override { return FuryTalents(FuryPath()); }

            bool Heals() const override { return true; }

            /// The prints of a Bloodthirst scenario: the path's (FuryPathPrints), Bloodthirst's buff (23885) and its
            /// heal (23880), then `extras`. The buff is a holder that procs, so every step after a cast needs its
            /// print.
            static std::vector<SpellPrint> BloodthirstPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
            {
                std::vector<SpellPrint> prints =
                {
// 23885: 26 fields, fnv 748fb46a
{ 23885, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 23880 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23880: 26 fields, fnv c28756b1
{ 23880, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), extras.begin(), extras.end());
                return FuryPathPrints(prints);
            }

            /// The charges of the holder of `spell` on `unit`; -1 when it has none.
            static int64 ChargesOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : -1;
            }

            /// The amount of the first effect of the aura of `spell` on `unit`; -1 when it has none.
            static int64 FirstAmountOf(Unit* unit, uint32 spell)
            {
                Aura const* aura = unit ? unit->Auras().GetAura(spell, EFFECT_INDEX_0) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// What his modifiers of the operation `op` add to 0 for `spell`: a flat modifier's points, 0 for none.
            static int64 FlatModOf(Player& p, uint32 spell, SpellModOp op)
            {
                float value = 0.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(std::lround(value));
            }

            /// The cooldown of `spell` in milliseconds, from the stored entry's end and the clock read before and after
            /// the cast (the cast takes no second): `wantSeconds` seconds when the whole cooldown fits both, else the
            /// longer of the two; -1 for none. No wall-clock value is kept or printed.
            static int64 StoredCooldownMsOf(Player& p, uint32 spell, time_t before, time_t after, int64 wantSeconds)
            {
                auto const& stored = p.GetSpellCooldownMgr().GetSpellCooldownMap();
                auto const entry = stored.find(spell);
                if (entry == stored.end())
                {
                    return -1;
                }
                int64 const upTo = int64(entry->second.end) - int64(before);
                int64 const from = int64(entry->second.end) - int64(after);
                return (from <= wantSeconds && wantSeconds <= upTo) ? wantSeconds * 1000 : upTo * 1000;
            }

            /// The heal logs of `spell` on him in step k's windows, in order: the amount each log tells (the whole heal
            /// the engine reckoned, what it healed and what overflowed: SendHealSpellLog's first amount).
            std::vector<int64> HealLogsOf(uint32 k, St const& st, uint32 spell) const
            {
                std::vector<int64> amounts;
                Player* p = sPlayerRegistry.Find(st.player);
                if (!p)
                {
                    return amounts;
                }
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellHealLog log;
                    if (packet.opcode != SMSG_SPELLHEALLOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellHealLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != spell || log.target != p->GetObjectGuid().GetRawValue())
                    {
                        continue;
                    }
                    amounts.push_back(int64(log.heal));
                }
                return amounts;
            }

            /// Heal logs as a line prints them: `none` for no log, the amounts joined by `+` otherwise.
            static std::string HealLogsText(std::vector<int64> const& amounts)
            {
                std::string text;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    text += (i ? "+" : "") + std::to_string(amounts[i]);
                }
                return text.empty() ? std::string("none") : text;
            }

            /// `value` to the hundredth, as a line prints a share.
            static std::string HundredthsText(double value)
            {
                char text[32];
                snprintf(text, sizeof(text), "%.2f", value);
                return text;
            }
        };

        /**
         * What the scenarios of Unshackled Fury, dual wield and the tier 1 and 2 talents share (1915 to 1919): the Fury
         * staging with the 30-point path and Bloodthirst's services (WarriorBloodthirstScenario), the reads of a
         * holder's duration, of the value a cast reckons for one of its effects, and of the done step of a fixed 10000
         * damage.
         */
        class WarriorFuryScenario : public WarriorBloodthirstScenario
        {
        public:
            WarriorFuryScenario(char const* name, int order, char const* ownCategory)
                : WarriorBloodthirstScenario(name, order, ownCategory) {}

        protected:
            /// The damage the done step is read on: UnitCombat::MeleeDamageBonusDone takes it through the caster's
            /// modifiers.
            static constexpr uint32 kDoneDamage = 10000;

            /// The longest duration, in ms, of `unit`'s holder of `spell`; -1 for none.
            static int64 HolderMsOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            /// The value `caster` reckons for the effect `effect` of `spell` at `target` as a cast of it does: Unit::
            /// CalculateSpellDamage with the effect's own base points, which Spell::CalculateDamage passes (the level
            /// step is added to them, a scaled effect reads none, and the caster's spell modifiers of the effect
            /// apply); -1 for a spell the store lacks.
            static int64 CastValueOf(Unit& caster, Unit* target, uint32 spell, SpellEffectIndex effect)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return -1;
                }
                int32 const points = info->CalculateSimpleValue(effect);
                return int64(caster.Combat().CalculateSpellDamage(target, info, effect, &points));
            }

            /// What the done step makes of kDoneDamage for his main hand against `victim`: a white swing's when `spell`
            /// is 0 (no spell, as the swing calls it), else that spell's own melee damage
            /// (UnitCombat::MeleeDamageBonusDone, as the damage of a melee-class spell takes it,
            /// entities/unit/UnitCombatDamage.cpp).
            static int64 DoneStepOf(Player& p, Unit* victim, uint32 spell)
            {
                SpellEntry const* info = spell ? sSpellStore.LookupEntry(spell) : NULL;
                if (spell && !info)
                {
                    return -1;
                }
                return int64(p.Combat().MeleeDamageBonusDone(victim, kDoneDamage, BASE_ATTACK, info, info ? SPELL_DIRECT_DAMAGE : DIRECT_DAMAGE));
            }
        };

        /**
         * What the scenarios of the Enrage state, the Enrage talent, Death Wish and Enraged Regeneration share (1920 to
         * 1923): the Fury staging with the 30-point path (WarriorFuryScenario), the Enrage talent's third rank added to
         * the path's tier 2 when the scenario says so (StagesEnrage: tier 2 then holds 7 points, and the path's later
         * tiers still have their 5 points a tier before them), the spells every one of them casts or puts on him, and
         * the reads of an Enrage state, of a holder's time left and of a cast's end as a line prints it.
         *
         * An Enrage is an aura of a spell with dispel type 9 (Death Wish 12292, Berserker Rage 18499, the Enrage
         * talent's buffs 12880, 14201, 14202, Wrecking Crew's 57518 and 57519, Unholy Frenzy 49016): while one stands
         * his Enrage aura state (AURA_STATE_ENRAGE, which Enraged Regeneration's cast needs) is set. A holder that
         * reaches him is read at once: the state is set at the holder's apply and needs no step.
         */
        class WarriorEnrageScenario : public WarriorFuryScenario
        {
        public:
            WarriorEnrageScenario(char const* name, int order, char const* ownCategory)
                : WarriorFuryScenario(name, order, ownCategory) {}

        protected:
            /// Death Wish (12292), Berserker Rage (18499), Enraged Regeneration (55694) and Unholy Frenzy (49016).
            static constexpr uint32 kDeathWish = 12292;
            static constexpr uint32 kBerserkerRage = 18499;
            static constexpr uint32 kEnragedRegeneration = 55694;
            static constexpr uint32 kUnholyFrenzy = 49016;
            /// The Enrage talent's third rank (aura 42, 9 percent, triggers 14202) and its buff (physical damage +10,
            /// 9000 ms, dispel type 9); the ranks below hold 12317 -> 12880 and 13045 -> 14201.
            static constexpr uint32 kEnrageTalent = 13046;
            static constexpr uint32 kEnrageBuff = 14202;
            /// Enraged Regeneration's cost (150 tenths of rage: 15) taken with a margin, his maximum health, and the
            /// time it heals (10000 ms, a tick every 1000 ms of 3 percent of the maximum health).
            static constexpr uint32 kRegenRage = 500;
            static constexpr uint32 kEnrageHealth = 150000;
            static constexpr uint32 kRegenMs = 10000;
            /// The waits of a step: a short one that only marks a moment, and one that holds a cast and its read.
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            /// Whether the staging holds the Enrage talent's third rank (13046): the scenarios of 1921 and 1923.
            virtual bool StagesEnrage() const { return false; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return FuryTalents(StagesEnrage() ? FuryPathWithEnrage() : FuryPath());
            }

            /// The Fury path (FuryPath()) with the Enrage talent's third rank (13046: tier 2, column 2) after the tier
            /// 2 talents the path holds (Death Wish, Flurry), before tier 3's: 33 points, 18 of them before tier 3.
            static std::vector<uint32> FuryPathWithEnrage()
            {
                std::vector<uint32> path = FuryPath();
                std::vector<uint32>::iterator flurry = std::find(path.begin(), path.end(), 12972u);
                if (flurry != path.end())
                {
                    path.insert(flurry + 1, kEnrageTalent);
                }
                return path;
            }

            /// Whether `unit` has its Enrage aura state set.
            static bool Enraged(Unit const& unit)
            {
                return unit.Auras().HasAuraState(AURA_STATE_ENRAGE);
            }

            /// The time left, in ms, of `unit`'s holder of `spell`; -1 for none.
            static int64 LeftMsOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraDuration()) : -1;
            }

            /// How a cast ended, as a line prints it: the number of its refusal when the client was told one (`refusal`
            /// is the result of CastFailedResult, -1 for none), `lands` when it was not refused and its aura stands,
            /// `none` when it was not refused and no aura stands (an aura that never was put on him).
            static std::string EndWord(int32 refusal, bool held)
            {
                if (refusal >= 0)
                {
                    return std::to_string(refusal);
                }
                return held ? "lands" : "none";
            }

            /// One white swing of his `hand` at `camel` by call, `outcome` armed for its roll and `lands` armed for the
            /// roll of the Enrage talent's chance (kEnrageTalent), whatever was armed before dropped, both dropped
            /// again after it. `asked` is the number of times the proc seam was asked for the talent's chance during
            /// the swing: 1 for a swing that hits (the chance is rolled once and the armed answer taken), 0 for one
            /// that misses (the talent has no proc row, so only an event that deals damage rolls its chance).
            static SwingRead EnrageSwing(Player& p, Creature& camel, WeaponAttackType hand, Combat::ForcedOutcome outcome,
                                         bool lands, uint32& asked)
            {
                DropForced();
                DropForcedProcs();
                Force(p, Combat::ForcedRoll::WhiteSwing, outcome);
                ForceProc(p, kEnrageTalent, lands);
                size_t const before = ForcedProcs::LogSize();
                SwingRead const swing = StrikeRead(p, &camel, hand);
                asked = uint32(ForcedProcs::LogSize() - before);
                DropForced();
                DropForcedProcs();
                return swing;
            }
        };

        /**
         * What the Slam scenarios share (1936 to 1939): the Fury staging with the 30-point path (WarriorFuryScenario),
         * Single-Minded Fury (81099, tier 6, 30 points before it) after it when the scenario says so
         * (StagesSingleMindedFury), Slam (1464) and the four hits it can cast, and a Slam made by call (CastSlam).
         *
         * Slam (1464: 15 rage, a 1.5 s cast, no cooldown but the global one) is a dummy effect that starts the hit that
         * holds the damage: 50782 with the main hand (effect 0 a normalized weapon blow at 250, effect 1 a weapon
         * percent of 110 and 0.973 a level, which is 145 at level 85), or 50783 under Bloodsurge (132 and 1.168 a
         * level, 174); with Single-Minded Fury and a fitting one-hander in each hand the off hand's hit follows, 81101
         * (the data's off-hand twin of 50782) or 97992 (the twin of 50783). The hits are cast by the dummy, triggered,
         * so the cast's own roll of miss, dodge and parry comes first and each hit rolls its own after it: the outcomes
         * a Slam arms are, in order, the dummy's, the main hit's and the off hit's (ArmSlam).
         *
         * A hit's amount is judged against the band the engine's own pieces give for its spell at the act
         * (ReadHitBands): the hand's normalized weapon range (CalculateMinMaxDamage, which holds the hand's total
         * percent: the off hand's 0.625 with Dual Wield Specialization) times the hit's weapon percent, the fixed bonus
         * of effect 0 times the percent and the hand's total percent, then the done step of the hit's own spell,
         * widened by kBandPercent and kBandPoints for the engine's truncations. The Camel's armor is taken to 0 and no
         * hit crits or is blocked, and his attack power is raised so that the weapon's spread is a minor part of a hit.
         */
        class WarriorSlamScenario : public WarriorFuryScenario
        {
        public:
            WarriorSlamScenario(char const* name, int order, char const* ownCategory)
                : WarriorFuryScenario(name, order, ownCategory) {}

        protected:
            /// Slam, its main-hand hit and the same under Bloodsurge, its off-hand hit and the same under Bloodsurge.
            static constexpr uint32 kSlam = 1464;
            static constexpr uint32 kMainHit = 50782;
            static constexpr uint32 kMainHitSurge = 50783;
            static constexpr uint32 kOffHit = 81101;
            static constexpr uint32 kOffHitSurge = 97992;
            /// Bloodsurge rank 3 (the proc, 30 percent), its buff (instant, free, one charge, 10000 ms), Single-Minded
            /// Fury, and Whirlwind (Berserker Stance).
            static constexpr uint32 kBloodsurgeRank3 = 46915;
            static constexpr uint32 kBloodsurgeBuff = 46916;
            static constexpr uint32 kSingleMindedFury = 81099;
            static constexpr uint32 kWhirlwind = 1680;
            /// His rage at the act of a cast (the most), and the answers armed for each ask of Bloodsurge's chance.
            static constexpr uint32 kFullRage = 1000;
            static constexpr uint32 kAnswers = 4;
            /// The attack power added to his own as an item's stat adds it, and what a band is widened by: two percent
            /// and three points.
            static constexpr int32 kMoreAttackPower = 15000;
            static constexpr double kBandPercent = 0.02;
            static constexpr int64 kBandPoints = 3;
            /// The waits of a step: a short one that only marks a moment, and one that holds a cast and its read.
            static constexpr uint32 kShortMs = 600;
            static constexpr uint32 kStepMs = 2500;

            /// Whether the staging holds Single-Minded Fury after the path (31 points): 1937 to 1939.
            virtual bool StagesSingleMindedFury() const { return false; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                std::vector<uint32> path = FuryPath();
                if (StagesSingleMindedFury())
                {
                    path.push_back(kSingleMindedFury);
                }
                return FuryTalents(path);
            }

            /// The prints of a Slam scenario: Slam, its four hits and Single-Minded Fury, then `extras`, all after the
            /// Bloodthirst scenarios' (BloodthirstPrints: the path's, Bloodthirst's buff and its heal).
            static std::vector<SpellPrint> SlamPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
            {
                std::vector<SpellPrint> prints =
                {
// 1464: 26 fields, fnv 2c6ccd5e
{ 1464, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50782: 49 fields, fnv 0b46d066
{ 50782, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1064900231 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50783: 49 fields, fnv 4de5fbcd
{ 50783, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1066762502 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81101: 49 fields, fnv 0b46d066
{ 81101, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1064900231 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 97992: 49 fields, fnv 4de5fbcd
{ 97992, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1066762502 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81099: 26 fields, fnv aed242d0
{ 81099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 549755879424 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), extras.begin(), extras.end());
                return BloodthirstPrints(prints);
            }

            /// The four hits a Slam can cast, in the order a line prints them.
            static std::vector<uint32> SlamHits() { return { kMainHit, kMainHitSurge, kOffHit, kOffHitSurge }; }

            /// The hand that strikes a hit.
            static WeaponAttackType HandOf(uint32 hit) { return hit == kOffHit || hit == kOffHitSurge ? OFF_ATTACK : BASE_ATTACK; }

            /// Whether the weapon in `hand` fits Single-Minded Fury's weapon requirement (class 2, the one-handed axes,
            /// maces, swords, fist weapons and daggers): the test the talent's own modifier takes.
            static bool HandFits(Player& p, WeaponAttackType hand)
            {
                SpellEntry const* requirement = sSpellStore.LookupEntry(kSingleMindedFury);
                Item const* weapon = p.GetWeaponForAttack(hand, true, true);
                return requirement && weapon && weapon->IsFitToSpellRequirements(requirement);
            }

            /// The main and the off hand's total percent group of his damage (the off hand's 0.5, with Dual Wield
            /// Specialization 0.625, and Single-Minded Fury's 20 percent on each hand whose weapon fits), the off
            /// hand's over the main hand's in thousandths; -1 when the main hand's is 0.
            static int64 OffOverMainShare(Player& p)
            {
                double const main = double(p.GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT));
                double const off = double(p.GetModifierValue(UNIT_MOD_DAMAGE_OFFHAND, TOTAL_PCT));
                return main > 0.0 ? int64(std::lround(off / main * 1000.0)) : -1;
            }

            /// Kept in `reads` for each of the four hits `<hit>`: `pct<hit>` (the weapon percent of its effect 1 as a
            /// cast reckons it), `low<hit>` and `high<hit>` (the band a logged amount of it lies in, as the class
            /// comment says; -1 when the spell is not in the store).
            static void ReadHitBands(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                for (uint32 hit : SlamHits())
                {
                    std::string const name = std::to_string(hit);
                    WeaponAttackType const hand = HandOf(hit);
                    SpellEntry const* info = sSpellStore.LookupEntry(hit);
                    reads["pct" + name] = CastValueOf(p, &camel, hit, EFFECT_INDEX_1);
                    reads["low" + name] = -1;
                    reads["high" + name] = -1;
                    if (!info)
                    {
                        continue;
                    }
                    float low = 0.0f;
                    float high = 0.0f;
                    static_cast<Unit&>(p).CalculateMinMaxDamage(hand, true, low, high);
                    double const fixed = double(CastValueOf(p, &camel, hit, EFFECT_INDEX_0));
                    double const percent = double(reads["pct" + name]) / 100.0;
                    double const total = double(p.GetModifierValue(hand == OFF_ATTACK ? UNIT_MOD_DAMAGE_OFFHAND : UNIT_MOD_DAMAGE_MAINHAND,
                                                                   TOTAL_PCT));
                    double const done = double(p.Combat().MeleeDamageBonusDone(&camel, kDoneDamage, hand, info, SPELL_DIRECT_DAMAGE)) /
                                        double(kDoneDamage);
                    double const flat = std::floor(std::floor(fixed * percent) * total);
                    reads["low" + name] = int64(std::floor((flat + std::floor(double(low)) * percent) * done * (1.0 - kBandPercent))) -
                                          kBandPoints;
                    reads["high" + name] = int64(std::ceil((flat + std::ceil(double(high)) * percent) * done * (1.0 + kBandPercent))) +
                                           kBandPoints;
                }
            }

            /// Armed for the next Slam, in the order the rolls ask: `dummy` (a plain hit unless a step names another)
            /// for the dummy cast's own roll, `main` for the main hand's hit and `off` for the off hand's, then no
            /// block and no crit for each hit's. What no roll took stays armed until the next act drops it: a cast with
            /// a cast time rolls at its end, and a cast whose own roll is avoided never reaches its hits.
            static void ArmSlam(Player& p, Combat::ForcedOutcome main, Combat::ForcedOutcome off,
                                Combat::ForcedOutcome dummy = Combat::ForcedOutcome::Hit)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, dummy);
                ForceHands(p, main, off);
                for (uint32 hit = 0; hit < 2; ++hit)
                {
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            /// The answers armed for each ask of Bloodsurge's chance (kBloodsurgeRank3): `lands` for every one.
            static void ArmBloodsurge(Player& p, bool lands)
            {
                DropForcedProcs();
                for (uint32 answer = 0; answer < kAnswers; ++answer)
                {
                    ForceProc(p, kBloodsurgeRank3, lands);
                }
            }

            /// The Camel made ready for a hit of his: its armor taken to 0 (the hits' bands read none), its health
            /// full, him and it held in combat (rage does not decay, a cast with a power cost regenerates first), and
            /// his rage set to `rage`.
            static void ReadyFoe(Player& p, Creature& camel, uint32 rage)
            {
                camel.SetArmor(0);
                camel.SetHealth(camel.GetMaxHealth());
                HoldInCombat(p, camel);
                SetRage(p, rage);
            }

            /// His Slam at `camel` in the act of step k, `dummy` (a plain hit unless a step names another) armed for
            /// the cast's own roll, `main` and `off` for the hits' rolls, every answer of Bloodsurge's chance armed to
            /// fail (nothing here may start the buff). Kept in `reads`: the bands of the hits (ReadHitBands), `askMark`
            /// (the size of the forced-outcome log, for SettleSlam), `rageBefore`, `cast` (the spell the cast handler
            /// took), `cost` (the rage the live cast fixed at its start: -1 for a cast that had already ended, an
            /// instant one), `rageAfter` (his rage right after the call: an instant Slam has taken its cost, one with a
            /// cast time has not yet) and `bloodsurgeBefore` / `bloodsurgeAfter` (the buff held at the call's start and
            /// end). A cast with a cast time ends 1.5 s later, so what it leaves is read by the next act (SettleSlam),
            /// and what it armed is dropped there too.
            void CastSlam(Player& p, Creature& camel, uint32 k, Combat::ForcedOutcome main, Combat::ForcedOutcome off,
                          std::map<std::string, int64>& reads, Combat::ForcedOutcome dummy = Combat::ForcedOutcome::Hit)
            {
                DropForced();
                DropForcedProcs();
                ReadyFoe(p, camel, kFullRage);
                ReadyAgain(p, kSlam);
                ReadHitBands(p, camel, reads);
                std::string bands;
                for (uint32 hit : SlamHits())
                {
                    std::string const name = std::to_string(hit);
                    bands += (bands.empty() ? "" : "; ") + name + " at " + std::to_string(reads["pct" + name]) + " percent in " +
                             std::to_string(reads["low" + name]) + " to " + std::to_string(reads["high" + name]);
                }
                m_rec.Note("the bands a hit's amount lies in: " + bands);
                ArmSlam(p, main, off, dummy);
                ArmBloodsurge(p, false);
                reads["askMark"] = int64(ForcedOutcomes::LogSize());
                reads["rageBefore"] = int64(p.GetPower(POWER_RAGE));
                reads["bloodsurgeBefore"] = Holds(&p, kBloodsurgeBuff);
                reads["cast"] = int64(CastAsHandler(&p, kSlam, &camel, uint8(k + 1)));
                Spell const* live = p.GetCurrentSpell(CURRENT_GENERIC_SPELL);
                reads["cost"] = live ? int64(live->GetPowerCost()) : -1;
                reads["rageAfter"] = int64(p.GetPower(POWER_RAGE));
                reads["bloodsurgeAfter"] = Holds(&p, kBloodsurgeBuff);
                m_rec.Note("his Slam at the Camel: cast " + std::to_string(reads["cast"]) + ", rage " + std::to_string(reads["rageBefore"]) +
                           " before and " + std::to_string(reads["rageAfter"]) + " right after, the cost its live cast fixed " +
                           std::to_string(reads["cost"]) + ", Bloodsurge's buff " + std::to_string(reads["bloodsurgeBefore"]) + " before and " +
                           std::to_string(reads["bloodsurgeAfter"]) + " after");
            }

            /// Step k's act first closes step k - 1's Slam: the rolls of special hits that cast asked of the seam since
            /// `askMark`, kept in that step's reads as `asked`, `answered` (of them armed) and `lastOutcome` (the last
            /// armed one's outcome as a number, -1 for none), and the outcomes left armed (`pending`). A step with no
            /// Slam kept no `askMark` and is left alone. Called before the next Slam drops what is armed.
            static void SettleSlam(St& st, uint32 k, Player const& p)
            {
                if (k == 0 || k > st.seen.size())
                {
                    return;
                }
                std::map<std::string, int64>& before = st.seen[k - 1].reads;
                std::map<std::string, int64>::const_iterator mark = before.find("askMark");
                if (mark == before.end())
                {
                    return;
                }
                uint32 asked = 0;
                uint32 answered = 0;
                int64 last = -1;
                uint64 const mine = p.GetObjectGuid().GetRawValue();
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(size_t(mark->second)))
                {
                    if (ask.attacker == mine && ask.roll == Combat::ForcedRoll::SpecialHit)
                    {
                        ++asked;
                        if (ask.answered)
                        {
                            ++answered;
                            last = int64(ask.outcome);
                        }
                    }
                }
                before["asked"] = int64(asked);
                before["answered"] = int64(answered);
                before["lastOutcome"] = last;
                before["pending"] = int64(ForcedOutcomes::Pending());
            }

            /// The outcome the seam log kept as armed (SettleSlam's `lastOutcome`), as a line prints it; `none` for -1.
            static std::string OutcomeOf(int64 outcome)
            {
                return outcome < 0 ? std::string("none") : std::string(ForcedName(Combat::ForcedOutcome(outcome)));
            }

            /// What step k's Slam logged: the spells of the hits whose damage logs came in the step's windows, in
            /// SlamHits() order and joined by `+` (`none` for no log), and whether each amount lies in its band (the
            /// band read at the act).
            struct SlamLogs
            {
                std::string spells = "none";
                bool inBand = true;
                std::vector<uint32> hits;
            };

            SlamLogs LogsOf(St const& st, uint32 k) const
            {
                SlamLogs logs;
                std::string text;
                for (uint32 hit : SlamHits())
                {
                    std::vector<int64> const amounts = AmountsIn(k, hit);
                    std::string const name = std::to_string(hit);
                    int64 const low = Kept(st, k, ("low" + name).c_str());
                    int64 const high = Kept(st, k, ("high" + name).c_str());
                    for (int64 amount : amounts)
                    {
                        logs.inBand = logs.inBand && low >= 0 && amount >= low && amount <= high;
                    }
                    if (!amounts.empty())
                    {
                        text += (text.empty() ? "" : "+") + name + (amounts.size() > 1 ? "x" + std::to_string(amounts.size()) : std::string());
                        logs.hits.push_back(hit);
                    }
                }
                if (!text.empty())
                {
                    logs.spells = text;
                }
                return logs;
            }

            /// The weapon percent of the hit `spell` as step k read it at its act, over that of `base` read at step
            /// `baseK`, in thousandths; -1 when either was not read.
            static int64 PercentRatio(St const& st, uint32 k, uint32 spell, uint32 baseK, uint32 base)
            {
                int64 const top = Kept(st, k, ("pct" + std::to_string(spell)).c_str());
                int64 const bottom = Kept(st, baseK, ("pct" + std::to_string(base)).c_str());
                return top > 0 && bottom > 0 ? int64(std::lround(double(top) / double(bottom) * 1000.0)) : -1;
            }

            /// The cast time, in ms, that step k's SMSG_SPELL_START told for Slam (cast count k + 1); -1 for none.
            int64 CastMsOf(uint32 k) const
            {
                CastPath const path = CastPathOf(k);
                return path.start == kSlam ? int64(path.castTime) : -1;
            }

            /// `yes` or `no`, as a line prints a judged fact.
            static char const* Word(bool value) { return value ? "yes" : "no"; }
        };

        /**
         * The prints every Protection scenario reaches, after the warrior base (WarriorPrints): the primary tree's own
         * spells, which the Protection staging teaches with its first talent (ProtectionTalents; Player::LearnTalent,
         * ApplyPrimaryTalentTree): Shield Slam (23922), Sentinel (29144), Vengeance (93098) and the mastery Critical
         * Block (76857), and the warrior's Mastery passive (86479), as prints.py writes them from the client data.
         * `extras` are the scenario's own spells, put after them; one the list already holds (a scenario that names the
         * tree's spells in its own fingerprint) is printed once.
         */
        inline std::vector<SpellPrint> ProtectionPrints(
            std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
        {
            static std::vector<SpellPrint> const tree =
            {
// 23922: 49 fields, fnv e61c2d66
{ 23922, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 293 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 29144: 72 fields, fnv 37ace947
{ 29144, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 51 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 93098: 26 fields, fnv 2a1aaa36
{ 93098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76857: 72 fields, fnv 0e1d4dd3
{ 76857, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 253 }, { "eff0.EffectBonusCoefficient", 1069547520 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 51 }, { "eff1.EffectBonusCoefficient", 1069547520 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 150 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86479: 26 fields, fnv d7de8265
{ 86479, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            std::vector<SpellPrint> prints = tree;
            for (SpellPrint const& extra : extras)
            {
                bool held = false;
                for (SpellPrint const& own : tree)
                {
                    held = held || own.spell == extra.spell;
                }
                if (!held)
                {
                    prints.push_back(extra);
                }
            }
            return WarriorPrints(prints);
        }
    }
}

#endif
