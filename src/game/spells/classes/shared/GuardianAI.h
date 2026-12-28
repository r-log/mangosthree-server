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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHARED_GUARDIANAI_H
#define MANGOSSERVER_SPELLS_CLASSES_SHARED_GUARDIANAI_H

#include "spells/classes/shared/Shared.h"
#include "ai/PetAI.h"

class Pet;
class Unit;

/**
 * @file GuardianAI.h
 * @brief The AI base of the guardians that fight beside their owner: the leaves of GuardianAI.cpp, which the shaman's
 * guardians (FireElemental.h) and the death knight's ghoul share.
 *
 * A guardian (DoSummonGuardian) is made by the summon spell with nothing the creature's template holds that PetAI
 * casts (InitPetCreateSpells is never called for it), and its fields come from the creature's class level stats. The
 * AssistGuardianAI below is a PetAI that gives its guardian the numbers of its owner's snapshot once, at its first
 * update while alive (a stat aura on it reckons its health, mana and damage from what the AI wrote; its attack power
 * stays the written field), takes its owner's victim (else a unit that attacks him) when it has none, lets a derived AI end it
 * (Leaves) and lets a derived AI act before PetAI's update (Act), so that a guardian that casts holds still while it
 * casts.
 */

namespace Shared
{
    /// Avoidance (65220), the client's passive: 90 percent less damage from creatures' area attacks (aura 310).
    uint32 const CREATURE_AREA_AVOIDANCE = 65220;

    /// The fields a guardian takes of its owner's snapshot (written into the guardian directly).
    struct GuardianNumbers
    {
        uint32 health;                                      ///< its maximum health, and its health
        uint32 mana;                                        ///< its maximum mana, and its mana; 0 keeps the mana it was made with
        float weaponMin;                                    ///< the weapon's damage, before the attack power's share of the swing
        float weaponMax;
        uint32 swingMs;                                     ///< the main-hand swing time
        int32 bonusDamage;                                  ///< Pet::SetBonusDamage: the spell power its spells take
        int32 attackPower;                                  ///< UNIT_FIELD_ATTACK_POWER; 0 for a guardian that has none
        uint32 shareSwingMs = 0;                            ///< the swing the attack power's share goes by; 0 = swingMs

        /// The swing time the attack power's share of a swing is reckoned with.
        uint32 PowerSwingMs() const { return shareSwingMs ? shareSwingMs : swingMs; }
    };

    /// GuardianAI.cpp registers no handler row; answers 0.
    uint32 RegisterGuardianAI(SpellHandlerRegistry& registry);

    /// What a guardian AI answers to the selector for a creature: PERMIT_BASE_SPECIAL when the creature is a Pet
    /// (`isPet`) of the guardian's entry (`entry` is `guardianEntry`), else PERMIT_BASE_NO. PetAI's constructor needs a
    /// Pet; a wild summon of the entry gets the selector's "does not fit" line and its factory AI.
    int AssistGuardianPermit(bool isPet, uint32 entry, uint32 guardianEntry);

    /// The damage of a main-hand swing at the weapon's `weapon` with `attackPower` and the swing time `swingMs`: the
    /// weapon and a fourteenth of the attack power for each second of the swing (Pet::UpdateDamagePhysical's rule, with
    /// no damage modifier of the guardian's own).
    float SwingDamage(float weapon, int32 attackPower, uint32 swingMs);

    /// Whether a guardian takes the unit its owner fights: it has no victim of its own (`hasVictim` false) and its owner
    /// attacks a unit that can be attacked, or failing that is attacked by one (`ownerHasTarget`; Unit::getAttackerForHelper),
    /// and the bar of a guardian he commands does not hold it off (`heldByBar`: Passive, Stay, or a Follow not yet ended at
    /// his side).
    bool AssistTakesOwnersVictim(bool hasVictim, bool ownerHasTarget, bool heldByBar = false);

    /// A guardian that takes its numbers from its owner at its first update and fights what he fights. The AI acts for a
    /// guardian whose owner is a player that OwnerFits; a guardian of anything else is plain PetAI.
    class AssistGuardianAI : public PetAI
    {
        public:
            explicit AssistGuardianAI(Creature* guardian) : PetAI(guardian), m_started(false), m_crit(-1) {}

            void UpdateAI(uint32 const diff) override;

        protected:
            /// Whether `owner` is of the class this guardian belongs to.
            virtual bool OwnerFits(Unit const& owner) const = 0;

            /// Whether the guardian ends at this update (a totem's guardian whose totem is gone); it has then unsummoned
            /// itself and no more of the update runs. false by default.
            virtual bool Leaves(Unit& /*owner*/, Pet& /*guardian*/) { return false; }

            /// At the guardian's first update while alive: takes the numbers of `owner`'s snapshot (a player in the
            /// world), writing the guardian's fields. Nothing by default.
            virtual void TakeSnapshot(Unit& /*owner*/, Pet& /*guardian*/) {}

            /// What the guardian does with its attack before PetAI's update, so that a guardian that casts holds still
            /// between casts and PetAI's chase of a unit out of melee reach does not start in them. `victim` is the unit it
            /// attacks, NULL for none; `diff` the milliseconds since the last update. Nothing by default.
            virtual void Act(Unit* /*victim*/, uint32 /*diff*/) {}

            /// Writes `numbers` into `guardian`: health and mana full, the weapon, the swing time, the bonus damage and the
            /// attack power.
            static void Apply(Pet& guardian, GuardianNumbers const& numbers);

            /// The swing part of Apply: the swing time, the weapon, the attack power and the two damage fields; health
            /// and mana stay.
            static void ApplySwing(Pet& guardian, GuardianNumbers const& numbers);

            /// A guardian that takes its owner's haste and crit, live (call at each update): its swing time is
            /// `plainSwingMs` by Combat::SummonHasteFactor, its own auras on top, and it holds `crit` percent on its
            /// chance to crit through a client passive that carries a crit amount (110474), cast again when the
            /// amount changes. Its damage fields keep the plain swing.
            void FollowOwnersHasteAndCrit(Pet& guardian, Unit const& owner, uint32 plainSwingMs, float crit);

        private:
            /// The guardian as a Pet: the map's own, found by its guid; NULL when the map does not hold it.
            Pet* Guardian() const;

            /// Takes the unit `owner` attacks, else one that attacks him, when AssistTakesOwnersVictim says so.
            void TakeOwnersVictim(Unit& owner);

            bool m_started;                                 ///< the first update while alive has run
            int32 m_crit;                                   ///< the crit amount its carrier was cast with, -1 before
    };
}

#endif
