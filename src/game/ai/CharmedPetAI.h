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

#ifndef MANGOS_CHARMEDPETAI_H
#define MANGOS_CHARMEDPETAI_H

#include "CreatureAI.h"

class Creature;

/**
 * @file CharmedPetAI.h
 * @brief The AI of a creature a player controls by a charm spell and works through the pet bar (Enslave Demon): the
 * stance and command buttons act on it as they act on a pet (PetHandlers::HandlePetAction sets the charm info's react
 * and command states; this AI reads them).
 *
 * A creature is no Pet, and PetAI drives pets only, so the charmed creature of a spell in Spells::CharmRunsPetAI has
 * its own AI, selected in FactorySelector::selectAI. It never fights on a Passive stance, fights back at what attacks
 * it on any other, takes the first unit attacking its controller on Defensive, the controller's own target on
 * Aggressive, and attacks the hostile units it sees only on Aggressive; with no victim it follows its controller
 * unless the Stay command holds it. On Assist it takes the controller's target as PetAI does: at once with no victim
 * of its own, else after the controller has attacked it for Pets::PET_ASSIST_SWITCH_MS (Pets::NotifyOwnerAttacked).
 * It casts the spells its bar has on autocast, at its victim in combat and helpful ones at itself or its controller.
 * Its idle logic repeats PetAI's (the follow, the attack for the controller) without the stay position PetAI keeps;
 * the two are to be merged when PetAI no longer needs a Pet.
 *
 * The selector chooses a scripted AI of the creature before this one (a charmed creature with a script keeps it, as
 * FactorySelector::selectAI has always done): an enslaved demon that has a script keeps its scripted AI, which does
 * not read the charm state the pet bar's buttons set.
 */
class CharmedPetAI : public CreatureAI
{
    public:
        explicit CharmedPetAI(Creature* creature);

        void MoveInLineOfSight(Unit* who) override;
        void AttackStart(Unit* who) override;
        void AttackedBy(Unit* attacker) override;
        void OwnerAttacked(Unit* victim) override;
        void EnterEvadeMode() override;
        void UpdateAI(uint32 const diff) override;

    private:
        /// Counts the time the controller has attacked the Assist candidate and switches to it when that time is due, or
        /// at once when its own target has died.
        void UpdateAssist(uint32 diff);
        /// One autocast spell of the bar, picked at random among those that can be cast now.
        void Autocast(Unit* victim);

        /// Whether its charm info holds the react state `state`; false for a creature with no charm info.
        bool Reacts(uint32 state) const;

        /// What a creature with no victim does: attack for its controller as its stance says, else follow or stay.
        void IdleBehaviour(Unit* controller);

        bool m_inCombat;                                    ///< it has started an attack its update has not ended
        ObjectGuid m_assistCandidate;                       ///< the controller's new target an Assist creature may switch to
        ObjectGuid m_assistFormer;                          ///< the victim it had when the candidate came
        uint32 m_assistHeldMs = 0;                          ///< how long the controller has attacked the candidate
};

#endif
