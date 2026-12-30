/*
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

/*
 * @file Vehicle.cpp
 * This file contains the code needed for CMaNGOS to support vehicles
 * Currently implemented
 * - Board to board a passenger onto a vehicle (includes checks)
 * - Unboard to unboard a passenger from the vehicle
 * - SwitchSeat to switch to another seat of the same vehicle
 * - CanBoard to check if a passenger can board a vehicle
 * - Internal helper to set the controlling and spells for a vehicle's seat
 * - Internal helper to control the available seats of a vehicle
 */

#include "Vehicle.h"
#include "VehicleSeatMath.h"
#include "Utilities/Errors.h"
#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"
#include "Utilities/ObjectGuid.h"
#include "Log/Log.h"
#include "entities/unit/Unit.h"
#include "Creature.h"
#include "ai/CreatureAI.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/Player.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/Util.h"
#include "entities/motion/MoveSplineInit.h"
#include "movement/MoveSpline.h"
#include "TemporarySummon.h"
#include "entities/motion/MotionMaster.h"
#include "maps/Map.h"
#include "social/groups/Group.h"
#include "entities/object/WorldObjectNotices.h"
#include "entities/unit/CharmInfo.h"
#include "spells/data/SpellAuraDefines.h"
#include "entities/unit/UnitAuras.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"

#include <list>
#include <optional>
#include <vector>

uint32 VehicleMoveFlags2(VehicleEntry const& entry)
{
    uint32 flags2 = MOVEFLAG2_NONE;
    if (entry.Flags & VEHICLE_FLAG_NO_STRAFE)          { flags2 |= MOVEFLAG2_NO_STRAFE; }
    if (entry.Flags & VEHICLE_FLAG_NO_JUMPING)         { flags2 |= MOVEFLAG2_NO_JUMPING; }
    if (entry.Flags & VEHICLE_FLAG_FULLSPEEDTURNING)   { flags2 |= MOVEFLAG2_FULLSPEEDTURNING; }
    if (entry.Flags & VEHICLE_FLAG_ALLOW_PITCHING)     { flags2 |= MOVEFLAG2_ALLOW_PITCHING; }
    if (entry.Flags & VEHICLE_FLAG_FULLSPEEDPITCHING)  { flags2 |= MOVEFLAG2_FULLSPEEDPITCHING; }
    return flags2;
}

/*
 * Constructor of VehicleInfo
 *
 * @param owner         MUST be provided owner of the vehicle (type Unit)
 * @param vehicleEntry  MUST be provided dbc-entry of the vehicle
 * @param overwriteNpcEntry Use to overwrite the GetEntry() result for selecting associated passengers
 *
 * This function will initialise the VehicleInfo of the vehicle owner
 * Also the seat-map is created here
 */
VehicleInfo::VehicleInfo(Unit* owner, VehicleEntry const* vehicleEntry, uint32 overwriteNpcEntry) :
    m_vehicleEntry(vehicleEntry),
    m_creatureSeats(0),
    m_playerSeats(0),
    m_overwriteNpcEntry(overwriteNpcEntry),
    m_isInitialized(false),
    m_owner(owner),
    m_lastPose(owner->Where()),
    m_positionsStale(false)
{
    MANGOS_ASSERT(vehicleEntry);
    MANGOS_ASSERT(m_owner);

    // Initial fill of available seats for the vehicle
    for (uint8 i = 0; i < MAX_VEHICLE_SEAT; ++i)
    {
        if (uint32 seatId = vehicleEntry->SeatID[i])
        {
            if (VehicleSeatEntry const* seatEntry = sVehicleSeatStore.LookupEntry(seatId))
            {
                m_vehicleSeats.insert(VehicleSeatMap::value_type(i, seatEntry));

                if (IsUsableSeatForCreature(seatEntry->Flags))
                {
                    m_creatureSeats |= 1 << i;
                }

                if (IsUsableSeatForPlayer(seatEntry->Flags, seatEntry->FlagsB))
                {
                    m_playerSeats |= 1 << i;
                }
            }
        }
    }
}

VehicleInfo::~VehicleInfo()
{
    UnBoardAll();                                           // nobody may keep a TransportInfo pointing here

    RemoveAccessoriesFromMap();                             // Remove accessories (for example required with player vehicles)
}

void VehicleInfo::UnBoardAll()
{
    // The riders seated by a ride aura first, through it: an aura left behind would meet a
    // missing or new VehicleInfo when it ends, and unboarding its rider twice asserts.
    ((Unit*)m_owner)->Auras().RemoveSpellsCausingAura(SPELL_AURA_CONTROL_VEHICLE);

    // Then those boarded without one. Board takes units only.
    while (!m_passengers.empty())
    {
        UnBoard(static_cast<Unit*>(m_passengers.begin()->first), false);
    }
}

void Unit::LeaveVehicle()
{
    if (!IsBoarded() || !GetTransportInfo()->IsOnVehicle())
    {
        return;
    }

    // Through the ride aura where there is one, so none is left to end later; else straight off the seat.
    Unit* vehicle = static_cast<Unit*>(GetTransportInfo()->GetTransport());
    vehicle->Auras().RemoveSpellsCausingAura(SPELL_AURA_CONTROL_VEHICLE, GetObjectGuid());
    if (IsBoarded())
    {
        vehicle->GetVehicleInfo()->UnBoard(this, false);
    }
}

void VehicleInfo::RestateSeat(Unit& rider) const
{
    PassengerMap::const_iterator const itr = m_passengers.find(&rider);
    if (itr != m_passengers.end())
    {
        Geometry::Placement const& seat = itr->second->Seat();
        rider.SetTransportStatus(m_owner->GetObjectGuid(), seat.X(), seat.Y(), seat.Z(), seat.Facing(), 0,
                                 itr->second->GetTransportSeat());
    }
}

void VehicleInfo::Initialize()
{
    if (!m_overwriteNpcEntry)
    {
        m_overwriteNpcEntry = m_owner->GetEntry();
    }

    // Loading passengers (rough version only!)
    VehicleAccessoryStore::Bounds bounds = sObjectMgr.GetVehicleAccessories(m_overwriteNpcEntry);
    for (VehicleAccessoryStore::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
    {
        if (Creature* summoned = m_owner->SummonCreature(itr->passengerEntry, m_owner->Where().X(), m_owner->Where().Y(), m_owner->Where().Z(), 2 * m_owner->Where().Facing(), TEMPSPAWN_DEAD_DESPAWN, 0))
        {
            DEBUG_LOG("VehicleInfo(of %s)::Initialize: Load vehicle accessory %s onto seat %u", m_owner->GetGuidStr().c_str(), summoned->GetGuidStr().c_str(), itr->seatId);
            m_accessoryGuids.insert(summoned->GetObjectGuid());
            int32 basepoint0 = itr->seatId + 1;
            summoned->CastCustomSpell((Unit*)m_owner, SPELL_RIDE_VEHICLE_HARDCODED, &basepoint0, NULL, NULL, true);
        }
    }

    uint32 vehicleFlags = GetVehicleEntry()->Flags;
    Unit* pVehicle = (Unit*)m_owner;

    if (vehicleFlags & VEHICLE_FLAG_FIXED_POSITION)
    {
        // Never released: the vehicle is fixed for its life.
        pVehicle->GetMotionMaster()->Inhibit(Motion::Inhibition::Rooted, Motion::InhibitSource(Motion::SourceDomain::FixedVehicle, pVehicle->GetObjectGuid().GetCounter()));
    }

    // Initialize power type based on DBC values (creatures only)
    if (pVehicle->GetTypeId() == TYPEID_UNIT)
    {
        if (PowerDisplayEntry const* powerEntry = sPowerDisplayStore.LookupEntry(GetVehicleEntry()->PowerDisplayID_0))
        {
            pVehicle->SetPowerType(Powers(powerEntry->power));
        }
    }

    m_isInitialized = true;
}

/*
 * This function will board a passenger onto a vehicle
 *
 * @param passenger MUST be provided. This Unit will be boarded onto the vehicles (if it checks out)
 * @param seat      Seat to which the passenger will be boarded (if can, elsewise an alternative will be selected if possible)
 */
/* ******************************* Passengers, and their seats ************************* */

Geometry::Frame VehicleInfo::SeatFrame() const
{
    return Geometry::Frame::Deck(m_owner->GetObjectGuid().GetRawValue());
}

Geometry::Placement VehicleInfo::SeatPoseOf(Geometry::Vector3 const& worldPoint,
                                            float worldFacing) const
{
    Geometry::Placement const vehicle = WorldPose();

    Geometry::Placement seat;
    seat.EnterFrame(SeatFrame(), VehicleSeats::ToSeat(vehicle, worldPoint), worldFacing - vehicle.Facing());
    return seat;
}

bool VehicleInfo::HasOnBoard(WorldObject const* passenger) const
{
    MANGOS_ASSERT(passenger);

    // Down from the (possible) passenger until we reach our owner, or no passenger at all.
    while (passenger->IsBoarded())
    {
        if (passenger->GetTransportInfo()->GetTransport() == m_owner)
        {
            return true;
        }

        passenger = passenger->GetTransportInfo()->GetTransport();
    }

    return false;
}

void VehicleInfo::BoardPassenger(WorldObject* passenger, Geometry::Placement const& seatPose,
                                 uint8 seat)
{
    TransportInfo* transportInfo = new TransportInfo(passenger, this, seatPose, seat);

    m_passengers.insert(PassengerMap::value_type(passenger, transportInfo));

    // The passenger needs fast access to transportInfo
    passenger->SetTransportInfo(transportInfo);

    if (m_owner->IsInWorld())
    {
        m_owner->GetMap()->AddCarrier(m_owner->GetObjectGuid());
    }
}

void VehicleInfo::UnBoardPassenger(WorldObject* passenger)
{
    PassengerMap::iterator itr = m_passengers.find(passenger);

    if (itr == m_passengers.end())
    {
        return;
    }

    // A value copy: the TransportInfo holding it is deleted below.
    Geometry::Placement const seatPose = itr->second->Seat();

    // Leave the passenger map, and delete the TransportInfo, before anything below can run arbitrary
    // code: the relocation calls OnRelocated (visibility, notifiers) synchronously, and a passenger
    // boarding this vehicle from inside it can rehash PassengerMap and invalidate the iterator. It
    // also leaves no window where the seat reads taken while the passenger reads unboarded.
    delete itr->second;
    m_passengers.erase(itr);
    passenger->SetTransportInfo(NULL);

    if (m_passengers.empty() && m_owner->IsInWorld())
    {
        m_owner->GetMap()->RemoveCarrier(m_owner->GetObjectGuid());
    }

    if (!passenger->IsInWorld())
    {
        // No live map to relocate through (a teardown).
        float gx, gy, gz, go;
        CalculateGlobalPositionOf(seatPose.X(), seatPose.Y(), seatPose.Z(), seatPose.Facing(), gx, gy, gz, go);
        passenger->Place().MoveTo(gx, gy, gz, go);
        return;
    }

    // The placement may not yet follow a seat pose or a vehicle move of this tick.
    UpdateGlobalPositionOf(passenger, seatPose.X(), seatPose.Y(), seatPose.Z(), seatPose.Facing());
}

TransportInfo::TransportInfo(WorldObject* owner, VehicleInfo* transport,
                             Geometry::Placement const& seatPose, uint8 seat) :
    m_owner(owner),
    m_transport(transport),
    m_seatPose(seatPose),
    m_seat(seat)
{
    MANGOS_ASSERT(owner && m_transport);
    SetSeatPose(seatPose);
}

WorldObject* TransportInfo::GetTransport() const
{
    return m_transport->GetOwner();
}

ObjectGuid TransportInfo::GetTransportGuid() const
{
    return m_transport->GetOwner()->GetObjectGuid();
}

bool TransportInfo::IsOnVehicle() const
{
    return m_transport->GetOwner()->GetTypeId() == TYPEID_PLAYER ||
           m_transport->GetOwner()->GetTypeId() == TYPEID_UNIT;
}

bool TransportInfo::HasOnBoard(WorldObject const* passenger) const
{
    return m_transport->HasOnBoard(passenger);
}

void TransportInfo::SetSeatPose(Geometry::Placement const& seatPose)
{
    m_seatPose = seatPose;

    // The extent is the passenger's, not the pose's: a placement that carries none makes
    // every reach test act as though the riders were points.
    m_seatPose.Resize(m_owner->Where().Extent());

    // The passenger's placement is its world position and is not written here: this can run
    // inside a grid visit, where a cell change is unsafe. The map writes it after its walk.
    m_transport->MarkPositionsStale();

    // The create block a LATER observer receives carries this offset, so a rider that moved
    // and then had someone arrive would otherwise be drawn at the spot it boarded at.
    if (m_owner->GetTypeId() == TYPEID_UNIT || m_owner->GetTypeId() == TYPEID_PLAYER)
    {
        Unit* unit = static_cast<Unit*>(m_owner);
        if (!unit->ClientStatus().GetTransportGuid().IsEmpty())
        {
            unit->SetTransportStatus(GetTransportGuid(), m_seatPose.X(),
                                     m_seatPose.Y(), m_seatPose.Z(),
                                     m_seatPose.Facing(), 0, m_seat);
        }
    }
}

bool VehicleInfo::Board(Unit* passenger, uint8 seat)
{
    MANGOS_ASSERT(passenger);

    DEBUG_LOG("VehicleInfo(of %s)::Board: Try to board passenger %s to seat %u", m_owner->GetGuidStr().c_str(), passenger->GetGuidStr().c_str(), seat);

    // This check is also called in Spell::CheckCast()
    if (!CanBoard(passenger))
    {
        return false;
    }

    // Use the planned seat only if the seat is valid, possible to choose and empty
    if (!IsSeatAvailableFor(passenger, seat))
        if (!GetUsableSeatFor(passenger, seat))
        {
            return false;
        }

    VehicleSeatEntry const* seatEntry = GetSeatEntry(seat);
    MANGOS_ASSERT(seatEntry);

    // ToDo: Unboard passenger from a MOTransport when they are properly implemented
    /*if (TransportInfo* transportInfo = passenger->GetTransportInfo())
    {
        WorldObject* transporter = transportInfo->GetTransport();

        // Must be a MO transporter
        MANGOS_ASSERT(transporter->GetObjectGuid().IsMOTransport());

        ((Transport*)transporter)->UnBoardPassenger(passenger);
    }*/

    DEBUG_LOG("VehicleInfo::Board: Board passenger: %s to seat %u", passenger->GetGuidStr().c_str(), seat);

    // Stop the passenger's own spline HERE, while it is still a world object: from BoardPassenger
    // on, CommitSplinePosition takes a running spline's position as seat-local, and a stop issued
    // by the seat's root would write a world point into the seat pose.
    passenger->InterruptMoving();

    // A stop only PENDS the placement write for a world unit (Unit::Update applies it): the
    // boarding position is the pending commit when a spline ran, the placement otherwise.
    Position const* pending = passenger->PendingSplineCommit();
    const float wx = pending ? pending->x : passenger->Where().X();
    const float wy = pending ? pending->y : passenger->Where().Y();
    const float wz = pending ? pending->z : passenger->Where().Z();
    const float wo = pending ? pending->o : passenger->Where().Facing();

    // Calculate passengers local position
    float lx, ly, lz, lo;
    CalculateBoardingPositionOf(wx, wy, wz, wo, lx, ly, lz, lo);

    Geometry::Placement seatPose;
    seatPose.EnterFrame(SeatFrame(), Geometry::Vector3(lx, ly, lz), lo);
    BoardPassenger(passenger, seatPose, seat);

    // Set data for createobject packets
    // No ONTRANSPORT bit in 4.3.4: the transport guid in the movement block IS the flag.
    passenger->SetTransportStatus(m_owner->GetObjectGuid(), lx, ly, lz, lo, 0, seat);

    // Write the rider's world position and grid cell now, for the callbacks below and whoever reads them
    // before the map's next refresh.
    if (passenger->IsInWorld() && m_owner->IsInWorld())
    {
        UpdateGlobalPositionOf(passenger, lx, ly, lz, lo);
    }

    if (Player* pPlayer = passenger->ToPlayer())
    {
        pPlayer->RemovePet(PET_SAVE_AS_CURRENT);

        sWorldObjectNotices.ExpectedRideVehicleAuraCancelled(*pPlayer);

        // SMSG_BREAK_TARGET (?)
    }

    passenger->GetMotionMaster()->Inhibit(Motion::Inhibition::Rooted, Motion::InhibitSource(Motion::SourceDomain::Seat, m_owner->GetObjectGuid().GetCounter(), seat));

    // A rider's path is seat-local: MoveSplineInit::Launch starts it from
    // GetTransportInfo()->Seat() -- the boarding offset BoardPassenger just set, wherever the
    // passenger happened to be standing -- and sends it as SMSG_MONSTER_MOVE_TRANSPORT with the
    // transport guid and seat index. The destination is
    // the seat's own attachment point (VehicleSeatEntry::AttachmentOffset_0..2, in the vehicle's
    // frame; many seats carry (0,0,0), the frame's own origin) facing the vehicle's own heading
    // (0.0 in the seat frame): this IS the boarding animation, the walk from the boarding spot to
    // the seat's modelled point, the same walk the client plays. As the spline ticks, the seat
    // pose walks with it (CommitSplinePosition and UpdateSplineMovement write it through
    // SetSeatPose), and the rider's world position follows.
    Movement::MoveSplineInit init(*passenger);
    init.MoveTo(seatEntry->AttachmentOffset_0, seatEntry->AttachmentOffset_1, seatEntry->AttachmentOffset_2);
    init.SetFacing(0.0f);
    init.SetBoardVehicle();
    init.Launch();

    // Apply passenger modifications
    ApplySeatMods(passenger, seatEntry->Flags);
    return true;
}

/*
 * This function will switch the seat of a passenger on the same vehicle
 *
 * @param passenger MUST be provided. This Unit will change its seat on the vehicle
 * @param seat      Seat to which the passenger will be switched
 */
void VehicleInfo::SwitchSeat(Unit* passenger, uint8 seat)
{
    MANGOS_ASSERT(passenger);

    DEBUG_LOG("VehicleInfo::SwitchSeat: passenger: %s try to switch to seat %u", passenger->GetGuidStr().c_str(), seat);

    // Switching seats is not possible
    if (m_vehicleEntry->Flags & VEHICLE_FLAG_DISABLE_SWITCH)
    {
        return;
    }

    PassengerMap::const_iterator itr = m_passengers.find(passenger);
    MANGOS_ASSERT(itr != m_passengers.end());

    // We are already boarded to this seat
    if (itr->second->GetTransportSeat() == seat)
    {
        return;
    }

    // Check if it's a valid seat
    if (!IsSeatAvailableFor(passenger, seat))
    {
        return;
    }

    const uint8 oldSeat = itr->second->GetTransportSeat();
    VehicleSeatEntry const* seatEntry = GetSeatEntry(oldSeat);
    MANGOS_ASSERT(seatEntry);

    // Switching seats is only allowed if this flag is set
    if (~seatEntry->Flags & SEAT_FLAG_CAN_SWITCH)
    {
        return;
    }

    // Remove passenger modifications of the old seat
    RemoveSeatMods(passenger, seatEntry->Flags);

    // Claim the new seat's source before releasing the old one: the two identities differ (the
    // seat index is part of each), so the aggregate never falls to zero between them and the
    // client never sees an unroot immediately followed by a root. UnBoard(changeVehicle = true)
    // followed by the next vehicle's Board has the same shape across two different vehicles and
    // is left as it is.
    passenger->GetMotionMaster()->Inhibit(Motion::Inhibition::Rooted, Motion::InhibitSource(Motion::SourceDomain::Seat, m_owner->GetObjectGuid().GetCounter(), seat));
    passenger->GetMotionMaster()->Uninhibit(Motion::Inhibition::Rooted, Motion::InhibitSource(Motion::SourceDomain::Seat, m_owner->GetObjectGuid().GetCounter(), oldSeat));

    // Set to new seat
    itr->second->SetTransportSeat(seat);

    // Get seatEntry of new seat
    seatEntry = GetSeatEntry(seat);
    MANGOS_ASSERT(seatEntry);

    // Same reasoning as Board's own spline: the destination is the NEW seat's own attachment
    // point (VehicleSeatEntry::AttachmentOffset_0..2, the vehicle's frame; many seats carry
    // (0,0,0)), not (0,0,0) unconditionally. SetTransportSeat above only changed the seat
    // INDEX, so the walk is from wherever the pose settled on the old seat to the new seat's
    // modelled point -- the same boarding-style animation Board's own spline plays; the pose
    // itself follows as the spline ticks (see Board).
    Movement::MoveSplineInit init(*passenger);
    init.MoveTo(seatEntry->AttachmentOffset_0, seatEntry->AttachmentOffset_1, seatEntry->AttachmentOffset_2);
    //if (oldorientation != neworientation) (?)
    //init.SetFacing(0.0f);                                 // local orientation ? ToDo: Set proper orientation!
    // It seems that Seat switching is sent without SplineFlag BoardVehicle
    init.Launch();

    // Apply passenger modifications of the new seat
    ApplySeatMods(passenger, seatEntry->Flags);
}

/*
 * This function will Unboard a passenger
 *
 * @param passenger         MUST be provided. This Unit will be unboarded from the vehicle
 * @param changeVehicle     If set, the passenger is expected to be directly boarded to another vehicle,
 *                          and hence he will not be unboarded but only removed from this vehicle.
 */
void VehicleInfo::UnBoard(Unit* passenger, bool changeVehicle)
{
    MANGOS_ASSERT(passenger);

    DEBUG_LOG("VehicleInfo::Unboard: passenger: %s", passenger->GetGuidStr().c_str());

    PassengerMap::const_iterator itr = m_passengers.find(passenger);
    MANGOS_ASSERT(itr != m_passengers.end());

    const uint8 seat = itr->second->GetTransportSeat();
    VehicleSeatEntry const* seatEntry = GetSeatEntry(seat);
    MANGOS_ASSERT(seatEntry);

    // The symmetric of Board's own stop (see there): a rider spline still in flight here (the
    // board spline itself, or a seat switch's) walks the seat pose, so stop it before the pose is
    // read below. Left running, the exit spline would take its seat-local point for a world one.
    passenger->InterruptMoving();

    // The movement block stops naming this vehicle before the unboard relocates: the
    // relocation's OnRelocated can run a visibility update that builds a create block from
    // m_movementInfo for an observer entering view, which would otherwise still carry the old
    // transport guid, offset and seat for a unit no longer aboard. On a change of vehicle the
    // next Board writes the new vehicle's data.
    passenger->ClearTransportStatus();

    // Where the seat is, read while its record stands.
    Geometry::Placement const seatPose = itr->second->Seat();

    UnBoardPassenger(passenger);

    // Remove passenger modifications
    RemoveSeatMods(passenger, seatEntry->Flags);

    // Every unboard releases its own seat's root, changing vehicle or not: a passenger
    // moving straight to another vehicle would otherwise leave this seat's source held forever
    // (nothing ever unboards it a second time to release it); the new vehicle's Board claims
    // its own seat regardless.
    passenger->GetMotionMaster()->Uninhibit(Motion::Inhibition::Rooted, Motion::InhibitSource(Motion::SourceDomain::Seat, m_owner->GetObjectGuid().GetCounter(), seat));

    if (!changeVehicle)                                     // Send expected unboarding packages
    {
        if (Player* pPlayer = passenger->ToPlayer())
        {
            pPlayer->ResummonPetTemporaryUnSummonedIfAny();
            pPlayer->SetFallInformation(0, pPlayer->Where().Z());

            // SMSG_PET_DISMISS_SOUND (?)
        }

        // Set down beside the seat, facing as the vehicle does.
        Geometry::Placement const vehicle = WorldPose();
        const Geometry::Vector3 spot = ExitSpotFor(passenger, seatPose, vehicle);

        Movement::MoveSplineInit init(*passenger);
        init.MoveTo(spot.x, spot.y, spot.z);
        init.SetFacing(vehicle.Facing());
        init.SetExitVehicle();
        init.Launch();

        // Despawn if passenger was accessory
        Creature* cPassenger = passenger->ToCreature();
        if (cPassenger && m_accessoryGuids.find(passenger->GetObjectGuid()) != m_accessoryGuids.end())
        {
            // TODO Same TODO as in VehicleInfo::RemoveAccessoriesFromMap
            cPassenger->ForcedDespawn(5000);
            m_accessoryGuids.erase(passenger->GetObjectGuid());
        }
    }

    // Some creature vehicles get despawned after passenger unboarding
    if (Creature* ownerCreature = m_owner->ToCreature())
    {
        // TODO: Guesswork, but seems to be fairly near correct
        // Only if the passenger was on control seat? Also depending on some flags
        if ((seatEntry->Flags & SEAT_FLAG_CAN_CONTROL) &&
                !(m_vehicleEntry->Flags & (VEHICLE_FLAG_UNK4 | VEHICLE_FLAG_UNK20)))
        {
            if (ownerCreature->IsTemporarySummon())
            {
                ownerCreature->ForcedDespawn(1000);
            }
        }
    }
}

Geometry::Vector3 VehicleInfo::ExitSpotFor(Unit const* passenger, Geometry::Placement const& seatPose,
                                           Geometry::Placement const& vehicle) const
{
    float x, y, z, o;
    CalculateGlobalPositionOf(seatPose.X(), seatPose.Y(), seatPose.Z(), seatPose.Facing(), x, y, z, o);

    // A wall is judged from the outermost vehicle, which is the one standing on the ground.
    WorldObject const* ground = m_owner;
    while (ground->IsBoarded())
    {
        ground = ground->GetTransportInfo()->GetTransport();
    }

    Geometry::Vector3 spot = VehicleSeats::ExitSpot(Geometry::Vector3(x, y, z), vehicle.Pos(), vehicle.Facing(), vehicle.Z(),
        [this, passenger](Geometry::Vector3 const& at) { return IsSpotTaken(passenger, at); },
        [ground](Geometry::Vector3 const& at) { return HasLineOfSight(*ground, at); });

    // Down to the floor at that spot; over no floor (a flyer) the vehicle's height stays.
    if (std::optional<float> const floor = ground->GetMap()->FloorNear(passenger->GetPhaseMask(), spot.x, spot.y,
                                                                      vehicle.Z(), VehicleSeats::EXIT_FLOOR_REACH))
    {
        spot.z = *floor;
    }
    return spot;
}

bool VehicleInfo::IsSpotTaken(Unit const* passenger, Geometry::Vector3 const& spot) const
{
    const float range = m_owner->Where().CentreDistanceTo(spot) + VehicleSeats::EXIT_SPOT_RADIUS;

    std::list<Unit*> nearby;
    MaNGOS::AnyUnitInObjectRangeCheck check(m_owner, range);
    MaNGOS::UnitListSearcher<MaNGOS::AnyUnitInObjectRangeCheck> searcher(nearby, check);
    Cell::VisitAllObjects(m_owner, searcher, range);

    for (Unit* unit : nearby)
    {
        // Riders are not standing there, and neither is what carries this vehicle.
        if (unit == passenger || unit == m_owner || unit->IsBoarded() ||
            (unit->IsVehicle() && unit->GetVehicleInfo()->HasOnBoard(m_owner)))
        {
            continue;
        }

        const float dx = unit->Where().X() - spot.x, dy = unit->Where().Y() - spot.y;
        if (dx * dx + dy * dy < VehicleSeats::EXIT_SPOT_RADIUS * VehicleSeats::EXIT_SPOT_RADIUS)
        {
            return true;
        }
    }
    return false;
}

/*
 * This function will check if a passenger can be boarded
 *
 * @param passenger         Unit that attempts to board onto a vehicle
 */
bool VehicleInfo::CanBoard(Unit* passenger) const
{
    if (!passenger)
    {
        return false;
    }

    // Passenger is this vehicle
    if (passenger == m_owner)
    {
        return false;
    }

    // Passenger is already on this vehicle (in this case switching seats is required)
    if (passenger->IsBoarded() && passenger->GetTransportInfo()->GetTransport() == m_owner)
    {
        return false;
    }

    // Prevent circular boarding: passenger (could only be vehicle) must not have m_owner on board
    if (passenger->IsVehicle() && passenger->GetVehicleInfo()->HasOnBoard(m_owner))
    {
        return false;
    }

    // Check if we have at least one empty seat
    if (!GetEmptySeats())
    {
        return false;
    }

    // Passenger is already boarded
    if (m_passengers.find(passenger) != m_passengers.end())
    {
        return false;
    }

    // Check for empty player seats
    if (passenger->GetTypeId() == TYPEID_PLAYER)
    {
        return GetEmptySeatsMask() & m_playerSeats;
    }

    // Check for empty creature seats
    return GetEmptySeatsMask() & m_creatureSeats;
}

Unit* VehicleInfo::GetPassenger(uint8 seat) const
{
    for (PassengerMap::const_iterator itr = m_passengers.begin(); itr != m_passengers.end(); ++itr)
        if (itr->second->GetTransportSeat() == seat)
        {
            return (Unit*)itr->first;
        }

    return NULL;
}

// Helper function to undo the turning of the vehicle to calculate a relative position of the passenger when boarding
void VehicleInfo::CalculateBoardingPositionOf(float gx, float gy, float gz, float go, float& lx, float& ly, float& lz, float& lo) const
{
    const Geometry::Placement seat = SeatPoseOf(Geometry::Vector3(gx, gy, gz), go);
    lx = seat.X();
    ly = seat.Y();
    lz = seat.Z();
    lo = seat.Facing();
}

void VehicleInfo::MarkPositionsStale()
{
    // A boarded vehicle's own Update does not run: the outermost carrier's refreshes the chain.
    TransportInfo const* carried = m_owner->GetTransportInfo();
    if (carried && carried->IsOnVehicle())
    {
        static_cast<Unit*>(carried->GetTransport())->GetVehicleInfo()->MarkPositionsStale();
        return;
    }
    m_positionsStale = true;
}

void Map::RefreshRiders()
{
    // A copy: a rider's relocation runs callbacks, which may board or unboard.
    std::vector<ObjectGuid> const carriers(m_carriers.begin(), m_carriers.end());
    for (ObjectGuid const& guid : carriers)
    {
        Unit* vehicle = GetUnit(guid);
        if (vehicle && vehicle->IsVehicle())
        {
            vehicle->GetVehicleInfo()->RefreshRiders();
        }
    }
}

void VehicleInfo::RefreshRiders()
{
    // A boarded vehicle's riders are written with its own seat, by the outermost carrier.
    if (m_owner->IsBoarded())
    {
        return;
    }

    Geometry::Placement const& at = m_owner->Where();
    if (m_positionsStale || at.X() != m_lastPose.X() || at.Y() != m_lastPose.Y() || at.Z() != m_lastPose.Z() ||
            at.Facing() != m_lastPose.Facing())
    {
        UpdateGlobalPositions();
    }
}

void VehicleInfo::UpdateGlobalPositions()
{
    m_positionsStale = false;

    for (PassengerMap::const_iterator itr = m_passengers.begin(); itr != m_passengers.end(); ++itr)
    {
        Geometry::Placement const& seat = itr->second->Seat();
        UpdateGlobalPositionOf(itr->first, seat.X(), seat.Y(), seat.Z(), seat.Facing());
    }

    m_lastPose = m_owner->Where();
}

void VehicleInfo::UpdateGlobalPositionOf(WorldObject* passenger, float lx, float ly, float lz, float lo) const
{
    float gx, gy, gz, go;
    CalculateGlobalPositionOf(lx, ly, lz, lo, gx, gy, gz, go);

    if (Player* passengerPlayer = passenger->ToPlayer())
    {
        m_owner->GetMap()->PlayerRelocation(passengerPlayer, gx, gy, gz, go);
    }
    else if (Creature* passengerCreature = passenger->ToCreature())
    {
        m_owner->GetMap()->CreatureRelocation(passengerCreature, gx, gy, gz, go);
    }
    else
    {
        return;
    }

    if (((Unit*)passenger)->IsVehicle())
    {
        ((Unit*)passenger)->GetVehicleInfo()->UpdateGlobalPositions();
    }
}

Geometry::Placement VehicleInfo::WorldPose() const
{
    // A vehicle riding another one is composed from its seat there, which is fresher than its
    // placement.
    TransportInfo const* carried = m_owner->GetTransportInfo();
    if (carried && carried->IsOnVehicle())
    {
        Geometry::Placement const& seat = carried->Seat();
        float x, y, z, o;
        static_cast<Unit*>(carried->GetTransport())->GetVehicleInfo()->CalculateGlobalPositionOf(
            seat.X(), seat.Y(), seat.Z(), seat.Facing(), x, y, z, o);
        Geometry::Placement pose = m_owner->Where();
        pose.MoveTo(x, y, z, o);
        return pose;
    }
    return m_owner->Where();
}

void VehicleInfo::CalculateGlobalPositionOf(float lx, float ly, float lz, float lo, float& gx, float& gy, float& gz, float& go) const
{
    // A seat offset carried into the world by the vehicle's own basis -- the one place a
    // local-to-world composition IS legitimate, because a vehicle is a grid unit whose
    // pose the server actually owns (unlike a global transport's hull).
    Geometry::Placement const vehicle = WorldPose();
    const Geometry::Vector3 world = VehicleSeats::FromSeat(vehicle, Geometry::Vector3(lx, ly, lz));
    gx = world.x;
    gy = world.y;
    gz = world.z;
    go = Geometry::Placement::NormalizeOrientation(lo + vehicle.Facing());
}

void VehicleInfo::RemoveAccessoriesFromMap()
{
    // Remove all accessories
    for (GuidSet::const_iterator itr = m_accessoryGuids.begin(); itr != m_accessoryGuids.end(); ++itr)
    {
        if (Creature* pAccessory = m_owner->GetMap()->GetCreature(*itr))
        {
            // TODO - unclear how long to despawn, also maybe some flag etc depending
            pAccessory->ForcedDespawn(5000);
        }
    }
    m_accessoryGuids.clear();
    m_isInitialized = false;
}

/* ************************************************************************************************
 *          Helper function for seat control
 * ***********************************************************************************************/

/// Get the Vehicle SeatEntry of a seat by position
VehicleSeatEntry const* VehicleInfo::GetSeatEntry(uint8 seat) const
{
    VehicleSeatMap::const_iterator itr = m_vehicleSeats.find(seat);
    return itr != m_vehicleSeats.end() ? itr->second : NULL;
}

/*
 * This function will get a usable seat for a passenger
 *
 * @param passenger         MUST be provided. Unit for which to try to get a free seat
 * @param seat              will contain an available seat if returned true
 * @return                  return TRUE if and only if an available seat was found. In this case @seat will contain the id
 */
bool VehicleInfo::GetUsableSeatFor(Unit* passenger, uint8& seat) const
{
    MANGOS_ASSERT(passenger);

    uint8 possibleSeats = (passenger->GetTypeId() == TYPEID_PLAYER) ? (GetEmptySeatsMask() & m_playerSeats) : (GetEmptySeatsMask() & m_creatureSeats);

    // No usable seats available
    if (!possibleSeats)
    {
        return false;
    }

    // Start with 0
    seat = 0;

    for (uint8 i = 1; seat < MAX_VEHICLE_SEAT; i <<= 1, ++seat)
        if (possibleSeats & i)
        {
            return true;
        }

    return false;
}

/// Returns if a @passenger could board onto @seat - @passenger MUST be provided
bool VehicleInfo::IsSeatAvailableFor(Unit* passenger, uint8 seat) const
{
    MANGOS_ASSERT(passenger);

    return seat < MAX_VEHICLE_SEAT &&
           (GetEmptySeatsMask() & (passenger->GetTypeId() == TYPEID_PLAYER ? m_playerSeats : m_creatureSeats) & (1 << seat));
}

/// Wrapper to collect all taken seats
uint8 VehicleInfo::GetTakenSeatsMask() const
{
    uint8 takenSeatsMask = 0;

    for (PassengerMap::const_iterator itr = m_passengers.begin(); itr != m_passengers.end(); ++itr)
    {
        takenSeatsMask |= 1 << itr->second->GetTransportSeat();
    }

    return takenSeatsMask;
}

bool VehicleInfo:: IsUsableSeatForPlayer(uint32 seatFlags, uint32 seatFlagsB) const
{
    return seatFlags & SEAT_FLAG_CAN_EXIT ||
           seatFlags & SEAT_FLAG_UNCONTROLLED ||
           seatFlagsB &
           (SEAT_FLAG_B_USABLE_FORCED   | SEAT_FLAG_B_USABLE_FORCED_2 |
            SEAT_FLAG_B_USABLE_FORCED_3 | SEAT_FLAG_B_USABLE_FORCED_4);
}

/// Add control and such modifiers to a passenger if required
void VehicleInfo::ApplySeatMods(Unit* passenger, uint32 seatFlags)
{
    Unit* pVehicle = (Unit*)m_owner;                        // Vehicles are alawys Unit

    if (seatFlags & SEAT_FLAG_NOT_SELECTABLE)
    {
        passenger->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    }

    if (Player* pPlayer = passenger->ToPlayer())
    {

        // group update
        if (pPlayer->GetGroup())
        {
            pPlayer->SetGroupUpdateFlag(GROUP_UPDATE_FLAG_VEHICLE_SEAT);
        }

        if (seatFlags & SEAT_FLAG_CAN_CONTROL)
        {
            pPlayer->GetCamera().SetView(pVehicle);

            pPlayer->SetCharm(pVehicle);
            pVehicle->SetCharmerGuid(pPlayer->GetObjectGuid());

            pVehicle->GetMotionMaster()->Inhibit(Motion::Inhibition::Possessed, Motion::InhibitSource(Motion::SourceDomain::Possession, pPlayer->GetObjectGuid().GetCounter()));
            pVehicle->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED);

            // Unconfirmed - default speed handling. Before the grant: a gait change is
            // server-only and the kernel refuses it on a client-driven unit.
            if (Creature* vehicleCreature = pVehicle->ToCreature())
            {
                if (!pPlayer->IsWalking() && pVehicle->IsWalking())
                {
                    vehicleCreature->SetWalk(false, true);
                }
                else if (pPlayer->IsWalking() && !pVehicle->IsWalking())
                {
                    vehicleCreature->SetWalk(true, true);
                }
            }

            pPlayer->SetClientControl(pVehicle, 1);

            if (Creature* vehicleCreature = pVehicle->ToCreature())
            {
                // set vehicle faction as per the controller faction
                vehicleCreature->SetFactionTemporary(pPlayer->getFaction(), TEMPFACTION_NONE);
            }
        }

        if (seatFlags & SEAT_FLAG_CAN_CAST)
        {
            CharmInfo* charmInfo = pVehicle->InitCharmInfo(pVehicle);
            charmInfo->InitVehicleCreateSpells();

            pPlayer->PossessSpellInitialize();
        }
    }
    else if (passenger->GetTypeId() == TYPEID_UNIT)
    {
        if (seatFlags & SEAT_FLAG_CAN_CONTROL)
        {
            passenger->SetCharm(pVehicle);
            pVehicle->SetCharmerGuid(passenger->GetObjectGuid());
        }

        passenger->AI()->SetCombatMovement(false);
        // Not entirely sure how this must be handled in relation to CONTROL
        // But in any way this at least would require some changes in the movement system most likely
        passenger->GetMotionMaster()->Clear(false, true);
        passenger->GetMotionMaster()->MoveIdle();
    }
}

/// Remove control and such modifiers to a passenger if they were added
void VehicleInfo::RemoveSeatMods(Unit* passenger, uint32 seatFlags)
{
    Unit* pVehicle = (Unit*)m_owner;

    if (seatFlags & SEAT_FLAG_NOT_SELECTABLE)
    {
        passenger->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    }

    if (Player* pPlayer = passenger->ToPlayer())
    {

        // group update
        if (pPlayer->GetGroup())
        {
            pPlayer->SetGroupUpdateFlag(GROUP_UPDATE_FLAG_VEHICLE_SEAT);
        }

        if (seatFlags & SEAT_FLAG_CAN_CONTROL)
        {
            pPlayer->SetCharm(NULL);
            pVehicle->SetCharmerGuid(ObjectGuid());

            pPlayer->SetClientControl(pVehicle, 0);

            pVehicle->GetMotionMaster()->Uninhibit(Motion::Inhibition::Possessed, Motion::InhibitSource(Motion::SourceDomain::Possession, pPlayer->GetObjectGuid().GetCounter()));
            pVehicle->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED);

            // must be called after movement control unapplying
            pPlayer->GetCamera().ResetView();

            // The player's own grant after the vehicle's revoke (spec §5).
            pPlayer->SetClientControl(pPlayer, 1);

            // reset vehicle faction
            if (Creature* vehicleCreature = pVehicle->ToCreature())
            {
                vehicleCreature->ClearTemporaryFaction();
            }
        }

        if (seatFlags & SEAT_FLAG_CAN_CAST)
        {
            pPlayer->RemovePetActionBar();
        }
    }
    else if (passenger->GetTypeId() == TYPEID_UNIT)
    {
        if (seatFlags & SEAT_FLAG_CAN_CONTROL)
        {
            passenger->SetCharm(NULL);
            pVehicle->SetCharmerGuid(ObjectGuid());
        }

        // Reinitialize movement
        passenger->AI()->SetCombatMovement(true, true);
        if (!passenger->getVictim())
        {
            passenger->GetMotionMaster()->Initialize();
        }
    }
}
