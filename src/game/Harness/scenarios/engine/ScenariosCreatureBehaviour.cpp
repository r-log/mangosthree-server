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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "ai/CreatureAI.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Vehicle.h"
#include "entities/motion/MotionMaster.h"
#include "entities/object/UpdateData.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/MovementUpdate.h"
#include "maps/Map.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/pipeline/Spell.h"

#include <cmath>
#include <list>
#include <memory>
#include <string>

/**
 * @file ScenariosCreatureBehaviour.cpp
 * @brief Creature mana, EventAI world rows, threat-list bottom and vehicle riders, orders 3230 to 3233;
 * a creature's mana regeneration in combat and at rest, orders 3740 and 3741; Flameseer's Staff and the world rows of
 * experience and money, orders 3742 and 74 (it has no player, so it runs before those that do); bosses that stand
 * still for a phase, orders 3743 and 3744.
 */

namespace Harness
{
    namespace
    {
        const uint32 KOBOLD_GEOMANCER = 476;
        const uint32 WOLF = 69;
        const uint32 VELINDE = 3946;
        const uint32 NULLIFIER = 15312;
        const uint32 SIEGE_ENGINE = 33060;
        const uint32 INCINDERELLA = 54284;
        const uint32 FIREBALL = 20793;
        const float X = -3045.2f;
        const float Y = -437.2f;
        const float Z = 46.1f;

        std::string Num(uint32 value)
        {
            return std::to_string(value);
        }

        /**
         * S3230 `creature-mana-cast`: a creature of a mana class spawns full, takes its class's player base mana, casts
         * its EventAI Fireball (flat cost) and pays for it, and is full again when its evade brings it home.
         */
        class CreatureManaCast : public Scenario
        {
        public:
            CreatureManaCast() : Scenario("creature-mana-cast", 3230) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* a = Spawn(KOBOLD_GEOMANCER, X, Y, Ground(X, Y, Z), 0.0f);
                Player* p = SpawnPlayer(X + 8.0f, Y, Ground(X + 8.0f, Y, Z), 3.14159f);
                if (!a || !p)
                {
                    Verdict("mana=INVALID(spawn failed)");
                    return;
                }
                p->SetMaxHealth(100000);
                p->SetHealth(100000);
                // Friendly at first: its script tells it to stand and cast (row 47601) only while it is out of combat.
                uint32 const native = a->getFaction();
                a->setFaction(35);
                struct St
                {
                    uint32 spawnMana = 0;
                    uint32 max = 0;
                    uint32 base = 0;
                    uint32 table = 0;
                    uint32 casting = 0;
                    uint32 afterCast = 0;
                    uint32 home = 0;
                };
                auto st = std::make_shared<St>();
                st->spawnMana = a->GetPower(POWER_MANA);
                st->max = a->GetMaxPower(POWER_MANA);
                st->base = a->GetCreateMana();
                st->table = a->GetCreatureInfo()->BaseManaAt(a->getLevel());
                const ObjectGuid g = a->GetObjectGuid();
                const ObjectGuid pg = p->GetObjectGuid();
                At(2000, [this, g, pg, native]()
                {
                    Creature* a = Get(g);
                    Player* p = GetMap()->GetPlayer(pg);
                    if (a && p)
                    {
                        a->setFaction(native);
                        a->SetPower(POWER_MANA, a->GetMaxPower(POWER_MANA));    // its Frost Armor has cost it some
                        a->AI()->AttackStart(p);
                    }
                });
                At(3200, [this, g, st]()
                {
                    Creature* a = Get(g);
                    Spell const* cast = a ? a->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) : NULL;
                    st->casting = cast ? cast->m_spellInfo->ID : 0;
                    if (!cast && a)
                    {
                        Unit* victim = a->getVictim();
                        Log("creature-mana-cast: no cast; victim %u, in sight %u, distance %.1f, can cast %u",
                            victim ? 1 : 0, victim && HasLineOfSight(*a, *victim) ? 1 : 0,
                            victim ? CombatDistanceBetween(*a, *victim, false) : -1.0f,
                            victim ? uint32(a->AI()->CanCastSpell(victim, sSpellStore.LookupEntry(FIREBALL), false)) : 99);
                    }
                });
                At(6200, [this, g, st]()
                {
                    Creature* a = Get(g);
                    if (!a)
                    {
                        return;
                    }
                    st->afterCast = a->GetPower(POWER_MANA);
                    // friendly, so that it does not take the player up again on the way home
                    a->setFaction(35);
                    a->SetPower(POWER_MANA, 10);
                    a->AI()->EnterEvadeMode();
                });
                // before it casts Frost Armor again, a second after its return
                At(6800, [this, g, st]()
                {
                    Creature* a = Get(g);
                    st->home = a ? a->GetPower(POWER_MANA) : 0;
                    bool const ok = st->max > 0 && st->spawnMana == st->max && st->base == st->table && st->casting == FIREBALL &&
                                    st->afterCast < st->max && st->home == st->max;
                    Verdict("mana=" + Num(st->spawnMana) + "/" + Num(st->max) + ",base=" + Num(st->base) + " of " + Num(st->table) +
                            ",casting=" + Num(st->casting) + ",afterCast=" + Num(st->afterCast) + ",home=" + Num(st->home) +
                            (ok ? " OK" : " BUG"));
                });
            }
        };

        /**
         * S3743 `creature-boss-tree-form`: High Botanist Freywinn (17975) takes his tree form after 30 seconds and channels
         * in it for 45. S3744 `creature-boss-ground-slam`: Gruul (19044) slams the ground after 35 seconds and stands for
         * ten until his Shatter. Each fights Wolf A; while he stands, Wolf B, out of his reach, goes to the top of his threat
         * list. He must turn to B, stay where he is until the phase ends, and then run to B.
         */
        class CreatureBossHoldsGround : public Scenario
        {
        public:
            /// The boss, B's yards from him, the moment B passes A on his list, the last one of his standing, and the end.
            CreatureBossHoldsGround(char const* name, int order, uint32 entry, float yards, uint32 turnMs, uint32 standMs,
                                    uint32 endMs)
                : Scenario(name, order), m_entry(entry), m_yards(yards), m_turnMs(turnMs), m_standMs(standMs), m_endMs(endMs) {}

            void Prepare() override
            {
                Creature* boss = Spawn(m_entry, X, Y, Ground(X, Y, Z), 0.0f);
                m_boss = boss ? boss->GetObjectGuid() : ObjectGuid();
                m_a = Wolf(X + 4.0f);
                m_b = Wolf(X - m_yards);
                if (!boss || m_a.IsEmpty() || m_b.IsEmpty())
                {
                    Verdict("ground=INVALID(spawn failed)");
                    return;
                }
                At(500, [this]()
                {
                    if (Get(m_boss) && Get(m_a))
                    {
                        Get(m_boss)->AI()->AttackStart(Get(m_a));
                    }
                });
                At(m_turnMs, [this]()
                {
                    Creature* boss = Get(m_boss);
                    Creature* b = Get(m_b);
                    if (boss && b)
                    {
                        m_stands = boss->GetMotionMaster()->ActiveKind() == Motion::Kind::Idle;
                        m_from = boss->Where().DistanceTo(b->Where());
                        m_ground = Geometry::Vector3(boss->Where().X(), boss->Where().Y(), boss->Where().Z());
                        boss->Combat().AddThreat(b, 1000000.0f);
                    }
                });
                At(m_standMs, [this]()
                {
                    Read(m_onB);
                    m_strayed = Get(m_boss) ? Get(m_boss)->Where().CentreDistanceTo(m_ground) : -1.0f;
                });
                At(m_endMs, [this]()
                {
                    bool still = false;
                    float const after = Read(still);
                    bool const ok = m_stands && m_onB && still && m_from > 10.0f && std::fabs(m_strayed) < 0.5f && after < m_from - 10.0f;
                    Verdict("ground=stands " + Num(m_stands) + ",turned " + Num(m_onB) + ",yards to B " + Num(uint32(m_from)) +
                            ",strayed " + std::to_string(m_strayed) + ",yards after " + Num(uint32(after)) + (ok ? " OK" : " BUG"));
                });
            }

        private:
            ObjectGuid Wolf(float x)
            {
                Creature* wolf = Spawn(WOLF, x, Y, Ground(x, Y, Z), 0.0f);
                if (!wolf)
                {
                    return ObjectGuid();
                }
                Silence(wolf);
                wolf->GetMotionMaster()->Clear(false, true);     // no wandering
                wolf->GetMotionMaster()->MoveIdle();
                wolf->SetMaxHealth(100000000);
                wolf->SetHealth(100000000);
                return wolf->GetObjectGuid();
            }

            /// The boss's yards from B; `onB` when B is his victim.
            float Read(bool& onB)
            {
                Creature* boss = Get(m_boss);
                Creature* b = Get(m_b);
                onB = boss && b && boss->getVictim() == b;
                return boss && b ? boss->Where().DistanceTo(b->Where()) : -1.0f;
            }

            uint32 const m_entry;
            float const m_yards;
            uint32 const m_turnMs;
            uint32 const m_standMs;
            uint32 const m_endMs;
            ObjectGuid m_boss;
            ObjectGuid m_a;
            ObjectGuid m_b;
            bool m_stands = false;                  ///< told to stand still when B passes A
            bool m_onB = false;
            float m_from = 0.0f;
            float m_strayed = -1.0f;                ///< his yards from where he took the form
            Geometry::Vector3 m_ground;
        };

        /**
         * S3231 `eventai-unit-rows`: Velinde Starsong kneels at her spawn, and the Obsidian Nullifier is held at no
         * mana out of combat. Both rows come from the world database.
         */
        class EventAiUnitRows : public Scenario
        {
        public:
            EventAiUnitRows() : Scenario("eventai-unit-rows", 3231) {}
            /// No player, but its place is among the player scenarios: the queue refuses one after them that holds none.
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(VELINDE, X, Y, Ground(X, Y, Z), 0.0f);
                Creature* n = Spawn(NULLIFIER, X + 60.0f, Y, Ground(X + 60.0f, Y, Z), 0.0f);
                if (!v || !n)
                {
                    Verdict("rows=INVALID(spawn failed)");
                    return;
                }
                const ObjectGuid vg = v->GetObjectGuid();
                const ObjectGuid ng = n->GetObjectGuid();
                // before the second regeneration tick, after the zeroing row has run
                At(1800, [this, vg, ng]()
                {
                    Creature* v = Get(vg);
                    Creature* n = Get(ng);
                    uint32 const stand = v ? v->getStandState() : 0;
                    uint32 const mana = n ? n->GetPower(POWER_MANA) : 0;
                    uint32 const max = n ? n->GetMaxPower(POWER_MANA) : 0;
                    bool const ok = stand == UNIT_STAND_STATE_KNEEL && max > 0 && mana == 0;
                    Verdict("stand=" + Num(stand) + ",nullifier=" + Num(mana) + "/" + Num(max) + (ok ? " OK" : " BUG"));
                });
            }
        };

        /**
         * S3232 `bottom-aggro`: with two players on its threat list a creature asked for the bottom of the list takes
         * the one with the least threat.
         */
        class BottomAggro : public Scenario
        {
        public:
            BottomAggro() : Scenario("bottom-aggro", 3232) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* a = Spawn(WOLF, X, Y, Ground(X, Y, Z), 0.0f);
                Player* top = SpawnPlayer(X + 5.0f, Y, Ground(X + 5.0f, Y, Z), 3.14159f);
                Player* bottom = SpawnPlayer(X + 5.0f, Y + 3.0f, Ground(X + 5.0f, Y + 3.0f, Z), 3.14159f);
                if (!a || !top || !bottom)
                {
                    Verdict("bottom=INVALID(spawn failed)");
                    return;
                }
                Silence(a);
                const ObjectGuid g = a->GetObjectGuid();
                const ObjectGuid tg = top->GetObjectGuid();
                const ObjectGuid bg = bottom->GetObjectGuid();
                At(500, [this, g, tg, bg]()
                {
                    Creature* a = Get(g);
                    Player* top = GetMap()->GetPlayer(tg);
                    Player* bottom = GetMap()->GetPlayer(bg);
                    if (!a || !top || !bottom)
                    {
                        Verdict("bottom=INVALID(actor gone)");
                        return;
                    }
                    a->Combat().AddThreat(top, 1000.0f);
                    a->Combat().AddThreat(bottom, 10.0f);
                    Unit* picked = a->SelectAttackingTarget(ATTACKING_TARGET_BOTTOMAGGRO, 0);
                    std::string const who = !picked ? "none" : picked == bottom ? "least" : picked == top ? "most" : "other";
                    Verdict("bottom=" + who + (who == "least" ? " OK" : " BUG"));
                });
            }
        };

        /**
         * S3233 `vehicle-rider-seen`: the turret riding a Salvaged Siege Engine is within a player's sight, as the
         * engine is, and its create block places it in the world by the engine, not at its seat numbers.
         */
        class VehicleRiderSeen : public Scenario
        {
        public:
            VehicleRiderSeen() : Scenario("vehicle-rider-seen", 3233) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* engine = Spawn(SIEGE_ENGINE, X, Y, Ground(X, Y, Z), 0.0f);
                Player* p = SpawnPlayer(X + 15.0f, Y, Ground(X + 15.0f, Y, Z), 3.14159f);
                if (!engine || !p)
                {
                    Verdict("rider=INVALID(spawn failed)");
                    return;
                }
                const ObjectGuid g = engine->GetObjectGuid();
                const ObjectGuid pg = p->GetObjectGuid();
                At(3000, [this, g, pg]()
                {
                    Creature* engine = Get(g);
                    Player* p = GetMap()->GetPlayer(pg);
                    Unit* rider = engine && engine->GetVehicleInfo() ? engine->GetVehicleInfo()->GetPassenger(7) : NULL;
                    if (!engine || !p || !rider)
                    {
                        Verdict("rider=INVALID(no rider on seat 7)");
                        return;
                    }
                    uint32 const engineSeen = SeenWithin(*engine, *p, 100.0f) ? 1 : 0;
                    uint32 const riderSeen = SeenWithin(*rider, *p, 100.0f) ? 1 : 0;
                    UpdateData data(engine->GetClientMapId());
                    rider->BuildCreateUpdateBlockForPlayer(&data, p);
                    uint32 placed = 0;
                    for (UpdateBlock const& block : data.GetBlocks())
                    {
                        if (block.guid == rider->GetObjectGuid() && block.movement)
                        {
                            float const dx = block.movement->x - engine->Where().X();
                            float const dy = block.movement->y - engine->Where().Y();
                            float const dz = block.movement->z - engine->Where().Z();
                            placed = dx * dx + dy * dy + dz * dz < 30.0f * 30.0f ? 1 : 0;
                        }
                    }
                    bool const ok = engineSeen && riderSeen && placed;
                    Verdict("engine=" + Num(engineSeen) + ",rider=" + Num(riderSeen) + ",placed=" + Num(placed) + (ok ? " OK" : " BUG"));
                });
            }
        };

        /**
         * S3740 `creature-mana-regen`: a level 85 mage creature fighting with no mana regains the retail 26.127 mana a
         * second, 52 a tick of 2 s with the fraction carried into the fourth, and shows that rate in
         * UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER (read in thousandths). OK at `gain=52,52,52,53,field=26127`.
         */
        class CreatureManaRegen : public Scenario
        {
        public:
            CreatureManaRegen() : Scenario("creature-mana-regen", 3740) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* a = Spawn(INCINDERELLA, X, Y, Ground(X, Y, Z), 0.0f);
                Player* p = SpawnPlayer(X + 3.0f, Y, Ground(X + 3.0f, Y, Z), 3.14159f);
                if (!a || !p)
                {
                    Verdict("gain=INVALID(spawn failed)");
                    return;
                }
                p->SetMaxHealth(1000000);
                p->SetHealth(1000000);
                struct St
                {
                    uint32 last = 0;
                    uint32 ticks = 0;
                    std::string gains;
                };
                auto st = std::make_shared<St>();
                const ObjectGuid g = a->GetObjectGuid();
                const ObjectGuid pg = p->GetObjectGuid();
                At(1000, [this, g, pg]()
                {
                    Creature* a = Get(g);
                    Player* p = GetMap()->GetPlayer(pg);
                    if (a && p)
                    {
                        a->AI()->AttackStart(p);
                    }
                });
                At(2500, [this, g]()
                {
                    if (Creature* a = Get(g))
                    {
                        a->SetPower(POWER_MANA, 0);
                    }
                });
                // four ticks of 2 s, each read on its own
                for (uint32 ms = 2600; ms <= 11000; ms += 200)
                {
                    At(ms, [this, g, st]()
                    {
                        Creature* a = Get(g);
                        uint32 const mana = a ? a->GetPower(POWER_MANA) : 0;
                        if (mana > st->last && st->ticks < 4)
                        {
                            st->gains += (st->ticks++ ? "," : "") + Num(mana - st->last);
                        }
                        st->last = mana;
                    });
                }
                At(11200, [this, g, st]()
                {
                    Creature* a = Get(g);
                    uint32 const field = a ? uint32(a->GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER) * 1000.0f + 0.5f) : 0;
                    bool const ok = st->gains == "52,52,52,53" && field == 26127 && a && a->IsInCombat();
                    Verdict("gain=" + st->gains + ",field=" + Num(field) + ",combat=" + Num(a && a->IsInCombat() ? 1 : 0) +
                            (ok ? " OK" : " BUG"));
                });
            }
        };

        /**
         * S3741 `creature-rest-refill`: a level 85 mage creature out of combat is set to 1 health and no mana. `health`
         * and `mana` are the ticks that fill it, `ms` the time from the first to the last of them. OK at
         * `health=3,mana=3` with `ms` 1800 to 2200: a third of each a second. A third every 2 s reads `ms` near 4000.
         */
        class CreatureRestRefill : public Scenario
        {
        public:
            CreatureRestRefill() : Scenario("creature-rest-refill", 3741) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* a = Spawn(INCINDERELLA, X, Y, Ground(X, Y, Z), 0.0f);
                Player* p = SpawnPlayer(X + 45.0f, Y, Ground(X + 45.0f, Y, Z), 0.0f);
                if (!a || !p)
                {
                    Verdict("health=INVALID(spawn failed)");
                    return;
                }
                struct St
                {
                    uint32 health = 1;
                    uint32 mana = 0;
                    uint32 healthTicks = 0;
                    uint32 manaTicks = 0;
                    uint32 firstMs = 0;
                    uint32 lastMs = 0;
                };
                auto st = std::make_shared<St>();
                const ObjectGuid g = a->GetObjectGuid();
                At(1000, [this, g]()
                {
                    if (Creature* a = Get(g))
                    {
                        a->SetHealth(1);
                        a->SetPower(POWER_MANA, 0);
                    }
                });
                for (uint32 ms = 1100; ms <= 9000; ms += 100)
                {
                    At(ms, [this, g, st, ms]()
                    {
                        Creature* a = Get(g);
                        if (!a)
                        {
                            return;
                        }
                        bool const healed = a->GetHealth() > st->health;
                        bool const filled = a->GetPower(POWER_MANA) > st->mana;
                        st->healthTicks += healed ? 1 : 0;
                        st->manaTicks += filled ? 1 : 0;
                        if (healed || filled)
                        {
                            st->firstMs = st->firstMs ? st->firstMs : ms;
                            st->lastMs = ms;
                        }
                        st->health = a->GetHealth();
                        st->mana = a->GetPower(POWER_MANA);
                    });
                }
                At(9200, [this, g, st]()
                {
                    Creature* a = Get(g);
                    bool const full = a && !a->IsInCombat() && a->GetHealth() == a->GetMaxHealth() &&
                                      a->GetPower(POWER_MANA) == a->GetMaxPower(POWER_MANA);
                    uint32 const ms = st->lastMs - st->firstMs;
                    bool const ok = full && st->healthTicks == 3 && st->manaTicks == 3 && ms >= 1800 && ms <= 2200;
                    Verdict("health=" + Num(st->healthTicks) + ",mana=" + Num(st->manaTicks) + ",ms=" + Num(ms) +
                            ",full=" + Num(full ? 1 : 0) + (ok ? " OK" : " BUG"));
                });
            }
        };

        /**
         * S3742 `creature-flameseers-staff`: a player channels Flameseer's Staff (75206) at a Blazebound Elemental
         * (38896). `gone` is whether the elemental is off the map, `spirits` the Unbound Flame Spirits (40080) near him,
         * `xp` the experience he got. OK at `gone=1`, six to ten spirits and `xp=0`; with no row the elemental stays.
         */
        class FlameseersStaff : public Scenario
        {
        public:
            FlameseersStaff() : Scenario("creature-flameseers-staff", 3742) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* a = Spawn(38896, X, Y, Ground(X, Y, Z), 0.0f);
                Player* p = SpawnPlayer(X + 10.0f, Y, Ground(X + 10.0f, Y, Z), 3.14159f);
                if (!a || !p)
                {
                    Verdict("gone=INVALID(spawn failed)");
                    return;
                }
                p->SetMaxHealth(1000000);
                p->SetHealth(1000000);
                uint32 const xp = p->GetUInt32Value(PLAYER_XP);
                const ObjectGuid g = a->GetObjectGuid();
                const ObjectGuid pg = p->GetObjectGuid();
                At(1000, [this, g, pg]()
                {
                    Creature* a = Get(g);
                    Player* p = GetMap()->GetPlayer(pg);
                    if (a && p)
                    {
                        p->CastSpell(a, 75206, false);
                    }
                });
                At(5000, [this, g, pg, xp]()
                {
                    Player* p = GetMap()->GetPlayer(pg);
                    if (!p)
                    {
                        Verdict("gone=INVALID(no player)");
                        return;
                    }
                    std::list<Creature*> found;
                    MaNGOS::AllCreaturesOfEntryInRangeCheck check(p, 40080, 60.0f);
                    MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
                    Cell::VisitAllObjects(p, searcher, 60.0f);
                    Creature* a = Get(g);
                    bool const gone = !a || !a->IsAlive();
                    uint32 const spirits = uint32(found.size());
                    uint32 const gained = p->GetUInt32Value(PLAYER_XP) - xp;
                    bool const ok = gone && spirits >= 6 && spirits <= 10 && gained == 0;
                    Verdict("gone=" + Num(gone ? 1 : 0) + ",spirits=" + Num(spirits) + ",xp=" + Num(gained) + (ok ? " OK" : " BUG"));
                });
            }
        };

        /**
         * S74 `creature-kill-reward-rows`: the experience multipliers, in hundredths, of Irestone Rumbler, Blackscale
         * Raider, Blackscale Mistress and Gnash, and the most copper of the four Firelands creatures, each in both raid
         * sizes. OK at `xp=25/50/50/150,copper=823/823/783/783/525/525/693/693`.
         */
        class KillRewardRows : public Scenario
        {
        public:
            KillRewardRows() : Scenario("creature-kill-reward-rows", 74) {}

            void Prepare() override
            {
                std::string value = "xp=";
                for (uint32 entry : { 42780, 45984, 45985, 40987 })
                {
                    CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(entry);
                    value += (entry == 42780 ? "" : "/") + Num(info ? uint32(info->ExperienceMultiplier * 100.0f + 0.5f) : 0);
                }
                value += ",copper=";
                for (uint32 entry : { 53094, 54150, 53116, 54562, 53167, 54966, 53732, 54967 })
                {
                    CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(entry);
                    value += (entry == 53094 ? "" : "/") + Num(info ? info->MaxLootGold : 0);
                }
                Verdict(value + (value == "xp=25/50/50/150,copper=823/823/783/783/525/525/693/693" ? " OK" : " BUG"));
            }
        };
    }

    void RegisterCreatureBehaviourScenarios(Runner& r)
    {
        r.Register(new CreatureManaCast());
        r.Register(new EventAiUnitRows());
        r.Register(new CreatureBossHoldsGround("creature-boss-tree-form", 3743, 17975, 20.0f, 34000, 60000, 82000));
        r.Register(new CreatureBossHoldsGround("creature-boss-ground-slam", 3744, 19044, 45.0f, 38000, 44500, 60000));
        r.Register(new BottomAggro());
        r.Register(new VehicleRiderSeen());
        r.Register(new CreatureManaRegen());
        r.Register(new CreatureRestRefill());
        r.Register(new FlameseersStaff());
        r.Register(new KillRewardRows());
    }
}
