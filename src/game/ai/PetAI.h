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

#ifndef MANGOS_PETAI_H
#define MANGOS_PETAI_H

#include "CreatureAI.h"
#include "Utilities/ObjectGuid.h"
#include "Utilities/Timer.h"

class Creature;
class Pet;
class Spell;

class PetAI : public CreatureAI
{
    public:

        explicit PetAI(Creature* c);

        void MoveInLineOfSight(Unit*) override;
        void AttackStart(Unit*) override;
        void EnterEvadeMode() override;
        void AttackedBy(Unit*) override;
        void OwnerAttacked(Unit*) override;
        bool IsVisible(Unit*) const override;

        void UpdateAI(const uint32) override;

        /// The end of the leg to its stay point: the pet holds where the path took it, which may be the floor under the
        /// point or the nearest spot it could reach.
        void MovementInform(Motion::Kind kind, uint32 id) override;
        static int Permissible(const Creature*);

    private:
        bool _isVisible(Unit*) const;
        bool _needToStop(void) const;
        void _stopAttack(void);

        void UpdateAllies();
        void UpdateAssist(uint32 diff);
        void ClearAssistCandidate();

        Pet* const m_pet;                                   ///< the pet this AI drives; the selector gives PetAI to pets only
        TimeTracker i_tracker;
        bool inCombat;

        GuidSet m_AllySet;
        uint32 m_updateAlliesTimer;

        /// A guardian's target selection: a taunt turns it, and once the taunt ends it goes back to the unit it was on,
        /// or else to what its owner fights.
        void UpdateTaunt();

        bool m_taunted = false;                             ///< a taunt was on the guardian at its last update
        ObjectGuid m_beforeTaunt;                           ///< its victim when that taunt came

        ObjectGuid m_assistCandidate;                       ///< the owner's new target an Assist pet may switch to
        ObjectGuid m_assistFormer;                          ///< the victim the pet had when the candidate came
        uint32 m_assistHeldMs;                              ///< how long the owner has attacked the candidate
};
#endif
