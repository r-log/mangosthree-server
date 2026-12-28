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

#include "SpellHandlers.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "Log/Log.h"
#include "entities/object/ObjectLookup.h"
#include "session/packets/spells/ProjectilePackets.h"
#include "session/WorldSession.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellEvent.h"
#include "WorldPacket.h"

/**
 * @brief Handles a missile of the client's own that hit something on its way.
 *
 * The 4.3.4 client sends CMSG_UPDATE_PROJECTILE_POSITION for a missile of its mover's that collides in flight, and ends
 * the missile there. The cast still in flight takes the point as its destination and lands on the caster's next update;
 * the other players near are told, so that their clients end the missile there too.
 */
void SpellHandlers::HandleUpdateProjectilePosition(WorldSession& session, WorldPacket& recvPacket)
{
    Spells::ProjectileReport report;
    ReadProjectileReport(recvPacket, report);

    Player* player = session.GetPlayer();
    Unit* mover = session.SelectedMover();
    Spells::ProjectileShooter const shooter{ player->GetObjectGuid(), mover ? mover->GetObjectGuid() : ObjectGuid(),
                                             player->GetPetGuid() };
    Unit* caster = nullptr;
    if (Spells::IsShootersUnit(shooter, report.caster) && player->IsInWorld())
    {
        caster = report.caster == player->GetObjectGuid() ? player : ObjectLookup::GetUnit(*player, report.caster);
    }
    if (caster)
    {
        for (EventList::value_type const& queued : caster->m_Events.Events())
        {
            if (!queued.second->CarriesSpell() || queued.second->to_Abort)
            {
                continue;
            }
            SpellEvent* event = static_cast<SpellEvent*>(queued.second);
            Spell* spell = event->GetSpell();
            if (spell->getState() != SPELL_STATE_DELAYED || IsChanneledSpell(spell->m_spellInfo) ||
                !Spells::AcceptsProjectileImpact(shooter, report, spell->Flight()))
            {
                continue;
            }
            spell->LandAt(report.x, report.y, report.z);
            caster->m_Events.BringForward(event);          // invalidates the iteration: nothing reads it after

            WorldPacket data;
            BuildSetProjectilePositionPacket(data, report);
            caster->SendMessageToSetExcept(&data, player); // his client ended the missile before it sent the report
            return;
        }
    }
    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "WORLD: CMSG_UPDATE_PROJECTILE_POSITION of spell %u cast %u dropped",
                     report.spellId, uint32(report.castCount));
}
