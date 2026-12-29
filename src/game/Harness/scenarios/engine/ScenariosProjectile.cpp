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
 * @file ScenariosProjectile.cpp
 * @brief The scenarios of a missile the client reports to have hit something on its way (3780 and 3781).
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "Harness/RecordedScenario.h"
#include "Harness/SpellRecorder.h"
#include "Harness/SpellScenario.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "spells/pipeline/Spell.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <cmath>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace Harness
{
    using namespace SpellScenarioTools;

    namespace
    {
        /**
         * S3780 `engine-projectile-on-the-way` and S3781 `engine-projectile-beyond`: a human warrior at the server's start level, taught
         * Hurl Boulder (62306, 40 yards a second), a Mountain Cougar (2961) 30 yards ahead of him and another 60 yards
         * ahead, both held in place with a million health, and a priest five yards to his side. He casts the boulder at
         * the far cougar's place as the 4.3.4 client sends a cast at a point with a trajectory, and half a second later,
         * the boulder in flight, his client reports a hit (opcode 0x0E24, handed to the row of the opcode table): in 3780
         * at the near cougar, in 3781 15 yards past the aimed point. The boulder's damage (62307, 20 yards about the
         * point) and that of the flames it starts there (65045, 15 yards about the same point) are read from his damage
         * logs.
         *
         * `projectile`: `near=<damage logs of 62307 on the near cougar>,aimed=<on the far one>,told=<opcode 0x2616 the
         * priest got>,own=<0x2616 he got>,flames=<damage logs of 65045 on the near cougar>/<on the far one>/<on the
         * warrior and the priest>`. 3780 is OK at `near=1,aimed=0,told=1,own=0,flames=1/0/0` (a server that takes no
         * report reads `near=0,aimed=1,told=0,own=0`); 3781 is OK at `near=0,aimed=1,told=0,own=0,flames=0/1/0`.
         */
        class ProjectileScenario : public SpellScenario
        {
        public:
            ProjectileScenario(char const* name, int order, float reportYards, bool moves)
                : SpellScenario(name, order, { "template", "projectile", "noPersistence", "digest" }),
                  m_reportYards(reportYards), m_moves(moves) {}

            void Prepare() override
            {
                struct St
                {
                    ObjectGuid player, mate, nearby, aimed;
                    std::string templateOk;
                    uint32 levelAtSpawn = 0;
                    std::set<uint32> achievementsAtSpawn;
                    QuestPlan plan;
                    bool cast = false, reported = false;
                };

                std::vector<SpellPrint> const prints = {
// 62306: 26 fields, fnv 822226ca
{ 62306, { { "eff0.present", 1 }, { "eff0.Effect", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectTriggerSpell", 62307 }, { "eff0.ImplicitTarget_0", 89 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 62307: 72 fields, fnv 255aab32
{ 62307, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 26999 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6001 }, { "eff0.EffectRadiusIndex_0", 9 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 87 }, { "eff1.EffectBasePoints", 1799 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 401 }, { "eff1.EffectRadiusIndex_0", 15 }, { "eff1.ImplicitTarget_0", 52 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 13500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 65045 }, { "eff2.ImplicitTarget_0", 87 }, { "eff2.EffectIndex", 2 } } },
// 65045: 49 fields, fnv 52d04b4d
{ 65045, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 62297 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 18 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 8 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 18 }, { "eff1.ImplicitTarget_0", 8 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                QuestPlan plan;
                plan.quest = 0;
                plan.classId = CLASS_WARRIOR;
                plan.spells.insert(kBoulder);
                plan.casts.insert(kBoulder);
                plan.dealsDamage = true;
                std::string templateOk;
                if (!Qualify(prints, { kCougar }, plan, templateOk))
                {
                    return;
                }

                Player* p = SpawnPlayer(P0.x, P0.y, Ground(P0.x, P0.y, P0.z), 0.0f, CLASS_WARRIOR);
                Player* mate = SpawnPlayer(P0.x, P0.y + 5.0f, Ground(P0.x, P0.y + 5.0f, P0.z), 0.0f, CLASS_PRIEST);
                if (!p || !mate)
                {
                    Verdict(Invalid("spawn failed"));
                    return;
                }
                for (Player* player : { p, mate })
                {
                    player->SetMaxHealth(500000);
                    player->SetHealth(500000);
                }
                StartTimeSync(p);
                StartTimeSync(mate);
                Creature* nearby = Held(P0.x + kNearYards);
                Creature* aimed = Held(P0.x + kAimYards);
                if (!nearby || !aimed)
                {
                    Verdict(Invalid("a cougar (2961) did not spawn"));
                    return;
                }

                auto st = std::make_shared<St>();
                st->player = p->GetObjectGuid();
                st->mate = mate->GetObjectGuid();
                st->nearby = nearby->GetObjectGuid();
                st->aimed = aimed->GetObjectGuid();
                st->templateOk = templateOk;
                st->levelAtSpawn = p->getLevel();
                st->achievementsAtSpawn = Achievements(p);
                st->plan = plan;

                SpellWatch watch;
                watch.target = st->nearby;
                watch.caster = st->aimed;
                m_rec.Begin(Name(), p, watch);
                m_rec.Open("learn", false);
                p->learnSpell(kBoulder, false);
                SessionOf(*mate)->SetSocketlessSink(&ProjectileScenario::Heard, this);

                At(300, [this, st]()
                {
                    Player* p = sPlayerRegistry.Find(st->player);
                    Creature* aimed = Get(st->aimed);
                    if (!p || !aimed) { return; }
                    m_rec.Open("cast");
                    SpellCastTargets targets;
                    targets.setDestination(aimed->Where().X(), aimed->Where().Y(), aimed->Where().Z());
                    WorldPacket packet(CMSG_CAST_SPELL, 64);
                    packet << uint8(1) << uint32(kBoulder) << uint32(0) << uint8(0x02);
                    WriteCastTargets(packet, targets);
                    packet << float(0.2f) << float(40.0f) << uint8(0);      // elevation, speed, no movement
                    SpellHandlers::HandleCastSpell(*SessionOf(*p), packet);
                    st->cast = true;
                    m_rec.Open("cast+tick");
                });
                At(800, [this, st]()
                {
                    Player* p = sPlayerRegistry.Find(st->player);
                    Creature* nearby = Get(st->nearby);
                    if (!p || !nearby || !st->cast) { return; }
                    m_rec.Open("report");
                    WorldPacket packet(OpcodesList(kReport), 8 + 4 + 1 + 3 * 4);
                    packet << uint64(p->GetObjectGuid().GetRawValue()) << uint32(kBoulder) << uint8(1);
                    packet << float(p->Where().X() + m_reportYards) << float(p->Where().Y()) << float(nearby->Where().Z());
                    opcodeTable[kReport].handler(*SessionOf(*p), packet);
                    st->reported = true;
                    m_rec.Open("report+tick");
                });
                At(6500, [this, st]()
                {
                    m_rec.End();
                    if (Player* mate = sPlayerRegistry.Find(st->mate))
                    {
                        SessionOf(*mate)->SetSocketlessSink(NULL, NULL);
                    }
                    Player* p = sPlayerRegistry.Find(st->player);
                    if (!p)
                    {
                        Verdict(Invalid("the harness player was gone at the verdict"));
                        return;
                    }
                    uint32 nearHits = 0, aimedHits = 0, own = 0, nearFlames = 0, aimedFlames = 0, ownFlames = 0;
                    for (Recorder::Seen const& seen : m_rec.Packets())
                    {
                        own += seen.opcode == kAnswer ? 1 : 0;
                        uint64 target = 0, attacker = 0;
                        uint32 spell = 0, damage = 0, overkill = 0;
                        if (seen.opcode != SMSG_SPELLNONMELEEDAMAGELOG || seen.payload.empty() ||
                            !Trace::ReadSpellDamage(&seen.payload[0], seen.payload.size(), target, attacker, spell, damage,
                                                    overkill) || (spell != kBlast && spell != kFlames))
                        {
                            continue;
                        }
                        if (spell == kFlames)
                        {
                            nearFlames += target == st->nearby.GetRawValue() ? 1 : 0;
                            aimedFlames += target == st->aimed.GetRawValue() ? 1 : 0;
                            ownFlames += target == st->player.GetRawValue() || target == st->mate.GetRawValue() ? 1 : 0;
                            continue;
                        }
                        nearHits += target == st->nearby.GetRawValue() ? 1 : 0;
                        aimedHits += target == st->aimed.GetRawValue() ? 1 : 0;
                    }
                    std::string const value = "near=" + U(nearHits) + ",aimed=" + U(aimedHits) + ",told=" + U(m_told) +
                                              ",own=" + U(own) + ",flames=" + U(nearFlames) + "/" + U(aimedFlames) +
                                              "/" + U(ownFlames);
                    bool const ok = st->cast && st->reported && own == 0 && nearHits == (m_moves ? 1u : 0u) &&
                                    aimedHits == (m_moves ? 0u : 1u) && m_told == (m_moves ? 1u : 0u) &&
                                    nearFlames == nearHits && aimedFlames == aimedHits && ownFlames == 0;
                    std::string const detail = std::string(ok ? "OK" : "BUG") + "(" + value + "; cast " +
                                               (st->cast ? "sent" : "not sent") + ", report " +
                                               (st->reported ? "sent " : "not sent ") + U(uint32(m_reportYards)) +
                                               " yd out; the answer's x was " + U(uint32(std::fabs(m_toldX - P0.x))) +
                                               " yd from the start)";
                    Verdict(Compose({ st->templateOk, detail,
                                      NoPersistence(p, st->achievementsAtSpawn, st->levelAtSpawn, false, true, &st->plan),
                                      DigestValue("the cast") }));
                });
            }

        private:
            static constexpr uint32 kBoulder = 62306;
            static constexpr uint32 kBlast = 62307;
            static constexpr uint32 kFlames = 65045;
            static constexpr uint32 kCougar = 2961;
            static constexpr uint16 kReport = 0x0E24;
            static constexpr uint16 kAnswer = 0x2616;
            static constexpr float kNearYards = 30.0f;
            static constexpr float kAimYards = 60.0f;

            /// A cougar at `x` on his line, held still, with health no blast of the run takes.
            Creature* Held(float x)
            {
                Creature* c = Spawn(kCougar, x, P0.y, Ground(x, P0.y, P0.z), 3.14159f);
                if (c)
                {
                    Silence(c);
                    Park(c);
                    c->SetMaxHealth(1000000);
                    c->SetHealth(1000000);
                }
                return c;
            }

            /// The priest's packet sink: counts the answers and keeps the last one's x.
            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() != kAnswer)
                {
                    return;
                }
                ProjectileScenario* self = static_cast<ProjectileScenario*>(context);
                WorldPacket copy(packet);
                uint64 caster = 0;
                uint8 castCount = 0;
                copy >> caster >> castCount >> self->m_toldX;
                ++self->m_told;
            }

            float const m_reportYards;
            bool const m_moves;
            uint32 m_told = 0;
            float m_toldX = 0.0f;
        };
    }

    void RegisterProjectileScenarios(Runner& r)
    {
        r.Register(new ProjectileScenario("engine-projectile-on-the-way", 3780, 30.0f, true));
        r.Register(new ProjectileScenario("engine-projectile-beyond", 3781, 75.0f, false));
    }
}
