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
#include "data/dbc/DBCStores.h"
#include "data/hooks/ScriptHooks.h"
#include "data/hooks/TerrainFacts.h"
#include "data/records/CreatureRecords.h"
#include "data/records/GameObjectRecords.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/gameobject/GameObject.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "maps/Map.h"
#include "maps/MapPersistentStateMgr.h"
#include "maps/PoolSpawner.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridDefines.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/auras/SpellAuras.h"

#include <list>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// Faults of the world around the players: graveyards, mounts, spawned objects, fishing, pets, active objects and
// summoned objects. Each verdict names what it read.
namespace Harness
{
    namespace
    {
        /// Dying in an area of a nested zone: Booty Bay (The Cape of Stranglethorn, in Stranglethorn Vale) and Kelp'thar
        /// Forest (in Vashj'ir), at the places of the `.tele` of the same name on map 0. Each read is the graveyard found
        /// for an Alliance ghost there, 0 for none: `booty=OK|BUG,kelpthar=OK|BUG`. INVALID when the terrain does not
        /// name a zone that lies inside another one.
        class GraveyardInNestedZone : public Scenario
        {
        public:
            GraveyardInNestedZone() : Scenario("graveyard-in-nested-zone", 4140) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                At(100, [this]()
                {
                    Verdict("booty=" + Read(-14297.2f, 530.99f, 8.78f) + ",kelpthar=" + Read(-4985.18f, 3550.5f, -128.72f));
                });
            }

        private:
            std::string Read(float x, float y, float z)
            {
                uint32 const zone = sTerrainFacts.ZoneId(0, x, y, z);
                AreaTableEntry const* entry = GetAreaEntryByAreaID(zone);
                if (!entry || !entry->ParentAreaID)
                {
                    return "INVALID(zone " + std::to_string(zone) + ")";
                }
                WorldSafeLocsEntry const* grave = sObjectMgr.GetClosestGraveYard(x, y, z, 0, ALLIANCE);
                return (grave ? "OK(" : "BUG(") + std::string("zone ") + std::to_string(zone) + ", graveyard " +
                       std::to_string(grave ? grave->ID : 0) + ")";
            }
        };
    }

    namespace
    {
        /// The place of the player scenarios of this file: Mulgore, open ground on the harness map.
        float const HOME_X = -3122.6f, HOME_Y = -261.3f, HOME_Z = 46.0f;

        /// Puts `spellId` on `p` as a saved aura is loaded, with no check of the place.
        void LoadAura(Player& p, uint32 spellId)
        {
            SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
            if (!spell) { return; }
            SpellAuraHolder* holder = CreateSpellAuraHolder(spell, &p, NULL);
            for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
            {
                SpellEffectEntry const* effect = spell->GetSpellEffect(SpellEffectIndex(i));
                if (effect && effect->EffectAura)
                {
                    holder->AddAura(CreateAura(spell, SpellEffectIndex(i), NULL, holder, &p), SpellEffectIndex(i));
                }
            }
            p.Auras().AddSpellAuraHolder(holder);
        }

        /// A warrior with riding 75 casts Brown Horse (458, mount type 230: capability 226, speed spell 86457 at 75, and
        /// 227, 86458 at 150), has his riding raised to 150 while mounted and dismounts: `raised=OK` when 86457 left with
        /// the mount. Then the load-time cleanup: `orphan=OK` when it removes a mount speed aura held without a mount,
        /// `mounted=OK` when a rider keeps his mount's and loses another type's, `form=OK` when a druid in Flight Form
        /// (33943, whose form names a mount type but has no mounted aura) keeps the form and his flight speed.
        class MountSpeedAuraLeavesWithItsMount : public Scenario
        {
        public:
            MountSpeedAuraLeavesWithItsMount() : Scenario("mount-speed-aura-leaves-with-its-mount", 4141) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                uint32 const BROWN_HORSE = 458, SPEED_75 = 86457, SPEED_150 = 86458, SPEED_ORPHAN = 86461;
                uint32 const FLIGHT_FORM = 33943;
                Player* p = SpawnPlayer(HOME_X, HOME_Y, Ground(HOME_X, HOME_Y, HOME_Z), 0.0f);
                Player* d = SpawnPlayer(HOME_X + 5.0f, HOME_Y, Ground(HOME_X + 5.0f, HOME_Y, HOME_Z), 0.0f, CLASS_DRUID);
                if (!p || !d) { Verdict("raised=INVALID(spawn failed)"); return; }
                ObjectGuid const rider = p->GetObjectGuid(), druid = d->GetObjectGuid();
                auto read = std::make_shared<std::string>();

                // a mount's cast time holds for a triggered cast too, so each mount is read 2 s after its cast
                At(500, [this, rider, BROWN_HORSE]()
                {
                    Player* p = GetMap()->GetPlayer(rider); if (!p) { return; }
                    p->SetSkill(SKILL_RIDING, 75, 75);
                    p->CastSpell(p, BROWN_HORSE, true);
                });
                At(2500, [this, rider, read, BROWN_HORSE, SPEED_75, SPEED_ORPHAN]()
                {
                    Player* p = GetMap()->GetPlayer(rider); if (!p) { return; }
                    bool const had = p->Auras().HasAura(SPEED_75);
                    p->SetSkill(SKILL_RIDING, 150, 150);
                    p->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOUNTED);
                    *read = !had ? "raised=INVALID(no speed aura)"
                                 : (p->Auras().HasAura(SPEED_75) ? "raised=BUG" : "raised=OK");

                    LoadAura(*p, SPEED_ORPHAN);
                    bool const held = p->Auras().HasAura(SPEED_ORPHAN);
                    RemoveOrphanMountSpeedAuras(*p);
                    *read += !held ? ",orphan=INVALID" : (p->Auras().HasAura(SPEED_ORPHAN) ? ",orphan=BUG" : ",orphan=OK");
                    p->CastSpell(p, BROWN_HORSE, true);
                });
                At(4500, [this, rider, read, SPEED_150, SPEED_ORPHAN]()
                {
                    Player* p = GetMap()->GetPlayer(rider); if (!p) { return; }
                    LoadAura(*p, SPEED_ORPHAN);
                    bool const both = p->Auras().HasAura(SPEED_150) && p->Auras().HasAura(SPEED_ORPHAN);
                    RemoveOrphanMountSpeedAuras(*p);
                    bool const kept = p->Auras().HasAura(SPEED_150) && !p->Auras().HasAura(SPEED_ORPHAN);
                    *read += !both ? ",mounted=INVALID" : (kept ? ",mounted=OK" : ",mounted=BUG");
                    p->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOUNTED);
                });
                At(5000, [this, druid, read, FLIGHT_FORM, SPEED_ORPHAN]()
                {
                    uint32 const FLIGHT_LICENCE = 90267;     // without it no flight form on this map
                    Player* d = GetMap()->GetPlayer(druid); if (!d) { return; }
                    d->SetSkill(SKILL_RIDING, 300, 300);
                    d->learnSpell(FLIGHT_LICENCE, false);
                    d->CastSpell(d, FLIGHT_FORM, true);
                    bool const worn = d->Auras().HasAura(FLIGHT_FORM);
                    float const flight = d->GetSpeedRate(MOVE_FLIGHT);
                    LoadAura(*d, SPEED_ORPHAN);
                    bool const orphaned = d->Auras().HasAura(SPEED_ORPHAN);
                    RemoveOrphanMountSpeedAuras(*d);
                    bool const kept = d->Auras().HasAura(FLIGHT_FORM) && !d->Auras().HasAura(SPEED_ORPHAN) &&
                                      d->GetSpeedRate(MOVE_FLIGHT) == flight;
                    *read += !worn || !orphaned ? ",form=INVALID" : (kept ? ",form=OK" : ",form=BUG");
                });
                At(5500, [this, read]() { Verdict(*read); });
            }
        };
    }

    namespace
    {
        /// The state a login leaves a rider in. A Sea Turtle (type 231) on land has cast its ground speed (86496) and
        /// the saved character also held the Vashj'ir one (95664, capability 265, in the mount's amount): `one=OK` when
        /// only the speed cast is left after the load cleanup, `amount=OK` when the mount's amount names it (231). An
        /// Abyssal Seahorse (type 232) out of water casts none: `saved=OK` when its saved speed (86510) stays.
        class MountKeepsOneSpeedAuraAtLogin : public Scenario
        {
        public:
            MountKeepsOneSpeedAuraAtLogin() : Scenario("mount-keeps-one-speed-aura-at-login", 4147) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Player* p = SpawnPlayer(HOME_X, HOME_Y, Ground(HOME_X, HOME_Y, HOME_Z), 0.0f);
                if (!p) { Verdict("one=INVALID(spawn failed)"); return; }
                ObjectGuid const rider = p->GetObjectGuid();

                At(500, [this, rider]()
                {
                    uint32 const SEA_TURTLE = 64731;
                    if (Player* p = GetMap()->GetPlayer(rider)) { p->CastSpell(p, SEA_TURTLE, true); }
                });
                At(2500, [this, rider]()     // past the mount's cast time
                {
                    uint32 const ABYSSAL_SEAHORSE = 75207;
                    uint32 const LAND_SPEED = 86496, VASHJIR_SPEED = 95664, SEAHORSE_SPEED = 86510;
                    uint32 const LAND_CAPABILITY = 231, VASHJIR_CAPABILITY = 265;
                    Player* p = GetMap()->GetPlayer(rider); if (!p) { return; }

                    LoadAura(*p, VASHJIR_SPEED);
                    UnitAuras::AuraList const& mounts = p->Auras().GetAurasByType(SPELL_AURA_MOUNTED);
                    if (mounts.empty() || !p->Auras().HasAura(LAND_SPEED) || !p->Auras().HasAura(VASHJIR_SPEED))
                    {
                        Verdict("one=INVALID(no two speed auras)");
                        return;
                    }
                    mounts.front()->ChangeAmount(VASHJIR_CAPABILITY, false);
                    RemoveOrphanMountSpeedAuras(*p);
                    std::string read = p->Auras().HasAura(LAND_SPEED) && !p->Auras().HasAura(VASHJIR_SPEED)
                                           ? "one=OK" : "one=BUG";
                    read += !mounts.empty() && mounts.front()->GetModifier()->m_amount == int32(LAND_CAPABILITY)
                                ? ",amount=OK" : ",amount=BUG";
                    p->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOUNTED);

                    // saved in the water, loaded out of it
                    LoadAura(*p, ABYSSAL_SEAHORSE);
                    LoadAura(*p, SEAHORSE_SPEED);
                    bool const held = p->Auras().HasAura(SEAHORSE_SPEED);
                    RemoveOrphanMountSpeedAuras(*p);
                    read += !held || mounts.empty() ? ",saved=INVALID" : (p->Auras().HasAura(SEAHORSE_SPEED) ? ",saved=OK" : ",saved=BUG");
                    Verdict(read);
                });
            }
        };
    }

    namespace
    {
        /// An event starting while the cell is loaded: a game object spawn with a negative respawn time (not spawned by
        /// default), made up in memory, put on the map by GameObject::SpawnInMaps: `added=OK|BUG`, BUG when the map does
        /// not have it afterwards. `hidden=OK|BUG`: it is not spawned.
        class EventObjectNotSpawnedByDefaultIsAdded : public Scenario
        {
        public:
            EventObjectNotSpawnedByDefaultIsAdded() : Scenario("event-object-not-spawned-by-default-is-added", 4142) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                uint32 const GUID = 0x00FE0001, MAILBOX = 32349;
                At(500, [this, GUID, MAILBOX]()
                {
                    Load(HOME_X, HOME_Y);
                    if (sObjectMgr.GetGOData(GUID) || !ObjectMgr::GetGameObjectInfo(MAILBOX))
                    {
                        Verdict("added=INVALID(guid taken or no template)");
                        return;
                    }
                    GameObjectData& data = sObjectMgr.NewGOData(GUID);
                    data = GameObjectData();
                    data.id = MAILBOX;
                    data.mapid = GetMap()->GetId();
                    data.phaseMask = 1;
                    data.spawnMask = 1;
                    data.posX = HOME_X;
                    data.posY = HOME_Y;
                    data.posZ = Ground(HOME_X, HOME_Y, HOME_Z);
                    data.spawntimesecs = -300;
                    data.animprogress = 100;
                    data.go_state = GO_STATE_READY;

                    GameObject::SpawnInMaps(GUID, &data);

                    ObjectGuid const spawned(HIGHGUID_GAMEOBJECT, MAILBOX, GUID);
                    GameObject* object = GetMap()->GetGameObject(spawned);
                    std::string const read = !object ? "added=BUG,hidden=INVALID"
                                             : (object->isSpawned() ? "added=OK,hidden=BUG" : "added=OK,hidden=OK");
                    if (object)
                    {
                        object->AddObjectToRemoveList();
                    }
                    sObjectMgr.DeleteGOData(GUID);
                    Verdict(read);
                });
            }
        };
    }

    namespace
    {
        /// Fishing (7620) from above the water of a Mulgore lake (level -13.92). `bank=OK|BUG`: from the shore at
        /// (-2552, -326, -11.89), 2 yd over the surface, the ground falling away under the water from 3 yd on; `dock=`:
        /// from 3 yd over the water 15 yd out, as from a dock or a boat; both OK when a bobber is in the water.
        /// `dry=OK|BUG`: on open ground without water the cast makes none. INVALID without a fishing pole in hand.
        class FishingFromAboveTheWater : public Scenario
        {
        public:
            FishingFromAboveTheWater() : Scenario("fishing-from-above-the-water", 4143) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                float const BANK_X = -2552.0f, BANK_Y = -326.0f, BANK_Z = -11.89f, FACING = 0.785f;
                float const OUT_X = BANK_X + 15.0f * 0.7071f, OUT_Y = BANK_Y + 15.0f * 0.7071f, DOCK_Z = -10.9f;
                Player* bank = SpawnPlayer(BANK_X, BANK_Y, BANK_Z, FACING);
                Player* dock = SpawnPlayer(OUT_X, OUT_Y, DOCK_Z, FACING);
                Player* dry = SpawnPlayer(HOME_X, HOME_Y, Ground(HOME_X, HOME_Y, HOME_Z), FACING);
                if (!bank || !dock || !dry) { Verdict("bank=INVALID(spawn failed)"); return; }
                ObjectGuid const onBank = bank->GetObjectGuid(), onDock = dock->GetObjectGuid(),
                                 onLand = dry->GetObjectGuid();
                At(500, [this, onBank, onDock, onLand]()
                {
                    Verdict("bank=" + Cast(onBank, true) + ",dock=" + Cast(onDock, true) + ",dry=" + Cast(onLand, false));
                });
            }

        private:
            std::string Cast(ObjectGuid guid, bool water)
            {
                uint32 const FISHING = 7620, FISHING_POLE = 6256;
                Player* p = GetMap()->GetPlayer(guid);
                if (!p)
                {
                    return "INVALID";
                }
                p->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, true);   // the weapon he starts with
                p->EquipNewItem((INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_MAINHAND, FISHING_POLE, true);
                if (!p->HasItemFitToSpellReqirements(sSpellStore.LookupEntry(FISHING)))
                {
                    return "INVALID";
                }
                p->CastSpell(p, FISHING, true);
                bool const bobber = p->Casting().GetGameObject(FISHING) != NULL;
                p->Casting().InterruptSpell(CURRENT_CHANNELED_SPELL);
                return bobber == water ? "OK" : "BUG";
            }
        };
    }

    namespace
    {
        /// A wolf gets its companion rabbit (Creature::SummonCompanionRabbit): `rabbit=OK|BUG`, OK when the map holds it
        /// as the wolf's mini pet. The rabbit is moved two grids away and that grid is unloaded: `freed=OK|BUG`, BUG while
        /// the map still holds the rabbit, `forgot=OK|BUG`, BUG while the wolf still names it.
        class CreaturePetFreedWithItsGrid : public Scenario
        {
        public:
            CreaturePetFreedWithItsGrid() : Scenario("creature-pet-freed-with-its-grid", 4144) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                uint32 const WOLF = 69;
                Creature* wolf = Spawn(WOLF, HOME_X, HOME_Y, Ground(HOME_X, HOME_Y, HOME_Z), 0.0f);
                if (!wolf) { Verdict("rabbit=INVALID(spawn failed)"); return; }
                Silence(wolf);
                ObjectGuid const owner = wolf->GetObjectGuid();
                At(500, [this, owner]()
                {
                    Creature* c = Get(owner); if (!c) { return; }
                    c->SummonCompanionRabbit();
                    Pet* rabbit = c->GetMiniPet();
                    if (!rabbit) { Verdict("rabbit=BUG"); return; }
                    ObjectGuid const pet = rabbit->GetObjectGuid();

                    float const x = HOME_X + 2.0f * SIZE_OF_GRIDS, y = HOME_Y;
                    Load(x, y);
                    GetMap()->CreatureRelocation(rabbit, x, y, Ground(x, y, HOME_Z), 0.0f);
                    GridPair const there = MaNGOS::ComputeGridPair(x, y);
                    bool const unloaded = GetMap()->UnloadGrid(there.x_coord, there.y_coord, true);
                    bool const freed = !GetMap()->GetPet(pet);
                    Verdict(std::string("rabbit=OK,freed=") + (!unloaded ? "INVALID" : (freed ? "OK" : "BUG")) +
                            ",forgot=" + (c->GetCritterGuid().IsEmpty() ? "OK" : "BUG"));
                });
            }
        };
    }

    namespace
    {
        /// As 4144, but the rabbit's cell is unloaded alone, the way a grid that no player is near any more drops its
        /// cells (Map::UnloadCell): `rabbit=OK|BUG`, then `freed=OK|BUG` and `forgot=OK|BUG` as there.
        class CreaturePetFreedWithItsCell : public Scenario
        {
        public:
            CreaturePetFreedWithItsCell() : Scenario("creature-pet-freed-with-its-cell", 4149) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                uint32 const WOLF = 69;
                Creature* wolf = Spawn(WOLF, HOME_X, HOME_Y, Ground(HOME_X, HOME_Y, HOME_Z), 0.0f);
                if (!wolf) { Verdict("rabbit=INVALID(spawn failed)"); return; }
                Silence(wolf);
                ObjectGuid const owner = wolf->GetObjectGuid();
                auto pet = std::make_shared<ObjectGuid>();
                float const x = HOME_X + 2.0f * SIZE_OF_GRIDS, y = HOME_Y;
                At(500, [this, owner, pet, x, y]()
                {
                    Creature* c = Get(owner); if (!c) { return; }
                    c->SummonCompanionRabbit();
                    Pet* rabbit = c->GetMiniPet();
                    if (!rabbit) { Verdict("rabbit=BUG"); return; }
                    *pet = rabbit->GetObjectGuid();
                    Load(x, y);
                    GetMap()->CreatureRelocation(rabbit, x, y, Ground(x, y, HOME_Z), 0.0f);
                    if (!GetMap()->IsCellLoaded(x, y)) { Verdict("rabbit=OK,freed=INVALID(cell not loaded)"); return; }
                    // the map drains the queued cells at its next update
                    GetMap()->DowngradeGridToEnvelope(MaNGOS::ComputeGridPair(x, y));
                });
                At(1500, [this, owner, pet, x, y]()
                {
                    Creature* c = Get(owner); if (!c || !*pet) { return; }
                    bool const unloaded = !GetMap()->IsCellLoaded(x, y);
                    bool const freed = !GetMap()->GetPet(*pet);
                    Verdict(std::string("rabbit=OK,freed=") + (!unloaded ? "INVALID" : (freed ? "OK" : "BUG")) +
                            ",forgot=" + (c->GetCritterGuid().IsEmpty() ? "OK" : "BUG"));
                });
            }
        };
    }

    namespace
    {
        /// A pool starting while the cell is loaded. The three spawns of pool 5689 (gem veins of Mount Hyjal, not
        /// spawned by default) are moved in memory to the harness map, and the pool is spawned there by
        /// PoolSpawner: `added=OK|BUG`, BUG when the map holds none of them. `hidden=OK|BUG`: it is not spawned.
        class PoolObjectNotSpawnedByDefaultIsAdded : public Scenario
        {
        public:
            PoolObjectNotSpawnedByDefaultIsAdded() : Scenario("pool-object-not-spawned-by-default-is-added", 4148) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                At(500, [this]()
                {
                    uint16 const POOL = 5689;
                    uint32 const GEM_VEIN = 185557;
                    uint32 const guids[] = { 532, 4693, 9887 };
                    Load(HOME_X, HOME_Y);
                    MapPersistentState* state = GetMap()->GetPersistentState();
                    std::vector<GameObjectData> saved;
                    for (uint32 guid : guids)
                    {
                        GameObjectData const* data = sObjectMgr.GetGOData(guid);
                        if (!data || data->id != GEM_VEIN || data->spawntimesecs >= 0)
                        {
                            Verdict("added=INVALID(pool data changed)");
                            return;
                        }
                        saved.push_back(*data);
                    }
                    for (uint32 guid : guids)
                    {
                        GameObjectData& data = sObjectMgr.NewGOData(guid);
                        data.mapid = GetMap()->GetId();
                        data.posX = HOME_X;
                        data.posY = HOME_Y;
                        data.posZ = Ground(HOME_X, HOME_Y, HOME_Z);
                    }

                    sPoolSpawner.SpawnPool(*state, POOL, true);

                    std::string read = "added=BUG,hidden=INVALID";
                    for (uint32 guid : guids)
                    {
                        ObjectGuid const spawned(HIGHGUID_GAMEOBJECT, GEM_VEIN, guid);
                        if (GameObject* object = GetMap()->GetGameObject(spawned))
                        {
                            read = object->isSpawned() ? "added=OK,hidden=BUG" : "added=OK,hidden=OK";
                        }
                    }

                    sPoolSpawner.DespawnPool(*state, POOL);
                    size_t i = 0;
                    for (uint32 guid : guids)
                    {
                        sObjectMgr.NewGOData(guid) = saved[i++];
                    }
                    Verdict(read);
                });
            }
        };
    }

    namespace
    {
        /// Two wolves, made inactive, are given a database spawn in memory at one place, and the harness's own unload
        /// lock is lifted from its grid. The first is made active again and the second, which is not on the active list,
        /// is taken off it: `lock=OK|BUG`, BUG when that gave back the first one's grid lock.
        /// The first is moved two grids away and made inactive: `count=OK|BUG`, BUG while that grid still counts it.
        class ActiveObjectLeavesNoLockOrCount : public Scenario
        {
        public:
            ActiveObjectLeavesNoLockOrCount() : Scenario("active-object-leaves-no-lock-or-count", 4145) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                uint32 const WOLF = 69;
                float const z = Ground(HOME_X, HOME_Y, HOME_Z);
                Creature* first = Spawn(WOLF, HOME_X, HOME_Y, z, 0.0f);
                Creature* second = Spawn(WOLF, HOME_X + 3.0f, HOME_Y, z, 0.0f);
                if (!first || !second || sObjectMgr.GetCreatureData(first->GetGUIDLow()) ||
                    sObjectMgr.GetCreatureData(second->GetGUIDLow()))
                {
                    Verdict("lock=INVALID(spawn failed or guid taken)");
                    return;
                }
                Silence(first);
                Silence(second);
                // before they have spawn data, so that no grid lock is counted for them yet
                first->SetActiveObjectState(false);
                second->SetActiveObjectState(false);
                ObjectGuid const a = first->GetObjectGuid(), b = second->GetObjectGuid();
                At(500, [this, a, b]()
                {
                    Creature* one = Get(a); Creature* other = Get(b);
                    if (!one || !other) { return; }
                    for (Creature* c : { one, other })
                    {
                        CreatureData& data = sObjectMgr.NewOrExistCreatureData(c->GetGUIDLow());
                        data = CreatureData();
                        data.id = c->GetEntry();
                        data.mapid = GetMap()->GetId();
                    }
                    GridPair const home = MaNGOS::ComputeGridPair(one->Spawn().X(), one->Spawn().Y());

                    // only the active creatures' own count may hold the grid while it is read
                    GetMap()->SetUnloadLock(home, false);
                    bool const bare = !GetMap()->GetUnloadLock(home);
                    one->SetActiveObjectState(true);
                    bool const locked = GetMap()->GetUnloadLock(home);
                    GetMap()->RemoveFromActive(other);
                    std::string read = !bare || !locked ? "lock=INVALID"
                                                        : (GetMap()->GetUnloadLock(home) ? "lock=OK" : "lock=BUG");
                    GetMap()->SetUnloadLock(home, true);

                    float const x = HOME_X + 2.0f * SIZE_OF_GRIDS, y = HOME_Y;
                    Load(x, y);
                    GetMap()->CreatureRelocation(one, x, y, Ground(x, y, HOME_Z), 0.0f);
                    GridPair const there = MaNGOS::ComputeGridPair(x, y);
                    bool const counted = GetMap()->ActiveObjectsInGrid(there) > 0;
                    one->SetActiveObjectState(false);
                    read += !counted ? ",count=INVALID"
                                     : (GetMap()->ActiveObjectsInGrid(there) ? ",count=BUG" : ",count=OK");

                    for (Creature* c : { one, other })
                    {
                        sObjectMgr.DeleteCreatureData(c->GetGUIDLow());
                    }
                    Verdict(read);
                });
            }
        };
    }

    namespace
    {
        /// A player summons a mailbox for 5000 ms and one for 500 ms: `seen=OK|BUG`, OK when the first is spawned at
        /// once; `gone=OK|BUG` and `short=OK|BUG`, OK when the map no longer holds them 7 s later.
        class SummonedObjectLastsItsDespawnTime : public Scenario
        {
        public:
            SummonedObjectLastsItsDespawnTime() : Scenario("summoned-object-lasts-its-despawn-time", 4146) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                uint32 const MAILBOX = 32349;
                Player* p = SpawnPlayer(HOME_X, HOME_Y, Ground(HOME_X, HOME_Y, HOME_Z), 0.0f);
                if (!p) { Verdict("seen=INVALID(spawn failed)"); return; }
                ObjectGuid const summoner = p->GetObjectGuid();
                auto made = std::make_shared<std::pair<ObjectGuid, ObjectGuid> >();
                auto read = std::make_shared<std::string>();

                At(500, [this, summoner, made, read, MAILBOX]()
                {
                    Player* p = GetMap()->GetPlayer(summoner); if (!p) { return; }
                    float const x = p->Where().X(), y = p->Where().Y(), z = p->Where().Z();
                    GameObject* timed = p->SummonGameObject(MAILBOX, x, y, z, 0.0f, 5000);
                    GameObject* brief = p->SummonGameObject(MAILBOX, x, y, z, 0.0f, 500);
                    if (!timed || !brief) { Verdict("seen=INVALID(not summoned)"); return; }
                    *made = { timed->GetObjectGuid(), brief->GetObjectGuid() };
                    *read = timed->isSpawned() ? "seen=OK" : "seen=BUG";
                });
                At(7500, [this, made, read]()
                {
                    *read += GetMap()->GetGameObject(made->first) ? ",gone=BUG" : ",gone=OK";
                    *read += GetMap()->GetGameObject(made->second) ? ",short=BUG" : ",short=OK";
                    Verdict(*read);
                });
            }
        };
    }

    namespace
    {
        /// A player uses the Inconspicuous Landmark, whose script summons the pirate's chest: `chest=OK|BUG(seconds)`,
        /// OK when the chest is summoned for the client spell's 300 s.
        class PirateTreasureHasItsTime : public Scenario
        {
        public:
            PirateTreasureHasItsTime() : Scenario("pirate-treasure-has-its-time", 4163) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                uint32 const LANDMARK = 142189, CHEST = 142194;
                float const X = -10117.7f, Y = -4051.6f, Z = 5.4f;    // where the script puts the chest
                Player* p = SpawnPlayer(X + 3.0f, Y, Ground(X + 3.0f, Y, Z), 0.0f);
                if (!p) { Verdict("chest=INVALID(spawn failed)"); return; }
                ObjectGuid const user = p->GetObjectGuid();

                At(500, [this, user, LANDMARK, CHEST]()
                {
                    Player* p = GetMap()->GetPlayer(user); if (!p) { return; }
                    GameObject* landmark = p->SummonGameObject(LANDMARK, p->Where().X(), p->Where().Y(),
                                                               p->Where().Z(), 0.0f, 5000);
                    if (!landmark || !sScriptHooks.OnGameObjectUse(p, landmark))
                    {
                        Verdict("chest=INVALID(the landmark's script did not run)");
                        return;
                    }
                    std::list<GameObject*> found;
                    MaNGOS::GameObjectEntryInPosRangeCheck check(*p, CHEST, p->Where().X(), p->Where().Y(),
                                                                 p->Where().Z(), 30.0f);
                    MaNGOS::GameObjectListSearcher<MaNGOS::GameObjectEntryInPosRangeCheck> searcher(found, check);
                    Cell::VisitGridObjects(p, searcher, 30.0f);
                    if (found.empty()) { Verdict("chest=INVALID(not summoned)"); return; }
                    uint32 const seconds = found.front()->GetRespawnDelay();
                    Verdict(std::string("chest=") + (seconds == 300 ? "OK" : "BUG") + "(" + std::to_string(seconds) + ")");
                });
            }
        };
    }

    void RegisterWorldFaultsScenarios(Runner& r)
    {
        r.Register(new GraveyardInNestedZone());
        r.Register(new MountSpeedAuraLeavesWithItsMount());
        r.Register(new MountKeepsOneSpeedAuraAtLogin());
        r.Register(new EventObjectNotSpawnedByDefaultIsAdded());
        r.Register(new FishingFromAboveTheWater());
        r.Register(new CreaturePetFreedWithItsGrid());
        r.Register(new CreaturePetFreedWithItsCell());
        r.Register(new PoolObjectNotSpawnedByDefaultIsAdded());
        r.Register(new ActiveObjectLeavesNoLockOrCount());
        r.Register(new SummonedObjectLastsItsDespawnTime());
        r.Register(new PirateTreasureHasItsTime());
    }
}
