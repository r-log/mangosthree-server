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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_INFERNAL_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_INFERNAL_H

#include "spells/classes/warlock/Warlock.h"
#include "ai/PetAI.h"

#include <vector>

/**
 * @file Infernal.h
 * @brief The Infernal (creature 89, the guardian Summon Infernal 1122 makes) and the guardians' target pick: the leaves
 * of Infernal.cpp, which Doomguard.cpp shares.
 *
 * The 4.3.4 client's text of Summon Infernal and Summon Doomguard reads "drawn to attack targets afflicted by your Bane
 * of Agony or Bane of Doom". BaneGuardianAI is a pet's AI (PetAI: it follows its owner, assists him and melees) that
 * chooses its attacks so: the nearest unit within 40 yards that holds the owner's Bane of Agony or Bane of Doom, else
 * the owner's victim, else what PetAI does. A guardian starts on the Aggressive stance, so with no Bane holder and no
 * victim of its owner PetAI has it attack the first hostile unit it sees (as a pet on Aggressive does), and follow its
 * owner only when it sees none; it does not "follow him" before it looks. The Infernal's AIName is InfernalAI
 * (DB-W2's world update).
 * Infernal.cpp registers that AI, and one row of Summon Infernal 1122: its summon effect's value is 85 at level 85 (the
 * effect's 50 base points and one for each level above its level 50), which Spell::EffectSummonType reads as a count, so
 * that the cast would make 85 Infernals; the row makes it one.
 */

namespace Warlock
{
    /// Registers the Infernal's rows on `registry`: the effect value of 1122, and the name InfernalAI in the creature AI
    /// registry; answers 1, the rows registered.
    uint32 RegisterInfernal(SpellHandlerRegistry& registry);

    /// The range, in yards, within which a guardian looks for a unit that holds its owner's Bane.
    float const GUARDIAN_BANE_RANGE = 40.0f;

    /// The milliseconds between two looks of a guardian at the units around it.
    uint32 const GUARDIAN_PICK_MS = 500;

    /// Whether `spellId` is a Bane a guardian is drawn to: Bane of Agony (980) or Bane of Doom (603). Bane of Havoc
    /// (80240) is not named by the client's text.
    bool IsGuardianBane(uint32 spellId);

    /// A unit around a guardian: its distance from the guardian in yards, and whether it holds a Bane of the guardian's
    /// owner (IsGuardianBane).
    struct BaneCandidate
    {
        float distance;
        bool holdsBane;
    };

    /// The index in `candidates` of the nearest one that holds the Bane and is at most `range` yards away (the first
    /// of two at the same distance); -1 when none is.
    int NearestBaneHolder(std::vector<BaneCandidate> const& candidates, float range);

    /// What a guardian does with its attack.
    enum GuardianChoice
    {
        GUARDIAN_KEEPS_VICTIM,                              ///< it goes on attacking the unit it attacks
        GUARDIAN_TAKES_BANE_TARGET,                         ///< it attacks the nearest unit that holds its owner's Bane
        GUARDIAN_TAKES_OWNERS_VICTIM,                       ///< it attacks the unit its owner attacks
        GUARDIAN_FOLLOWS                                    ///< nothing of its own to attack: PetAI chooses (on Aggressive the first hostile unit it sees, else it follows its owner)
    };

    /// The guardian's choice at an update: it keeps a victim that holds its owner's Bane; else takes the nearest unit
    /// that holds it (`baneHolderFound`); else keeps any victim it has (`hasVictim`); else takes its owner's victim
    /// (`ownerHasVictim`); else leaves the choice to PetAI (GUARDIAN_FOLLOWS).
    GuardianChoice ChooseGuardianTarget(bool hasVictim, bool victimHoldsBane, bool baneHolderFound, bool ownerHasVictim);

    /// The Infernal's summon effect (`effect` is SPELL_EFFECT_SUMMON) makes one creature, whatever its `value`; any
    /// other effect of 1122 keeps its value.
    int32 InfernalSummonValue(uint32 effect, int32 value);

    /// What a guardian AI answers to the selector for a creature: PERMIT_BASE_SPECIAL when the creature is a Pet
    /// (`isPet`) of the guardian's entry (`entry` is `guardianEntry`), else PERMIT_BASE_NO. PetAI's constructor needs a
    /// Pet; a wild summon of the entry (Inferno 33679 makes creature 89 a TemporarySummon, not a Pet) gets the
    /// selector's "does not fit" line and its factory AI, as on master.
    int GuardianAIPermit(bool isPet, uint32 entry, uint32 guardianEntry);

    /// A pet's AI that attacks as the client's text of the Infernal and the Doomguard says (see the file comment).
    /// The creature is a guardian pet whose owner is the warlock; a guardian with no owner in the world is plain PetAI.
    class BaneGuardianAI : public PetAI
    {
        public:
            explicit BaneGuardianAI(Creature* guardian) : PetAI(guardian), m_pickMs(0) {}

            void UpdateAI(uint32 const diff) override;

            /// A guardian with no victim chooses its attack (ChooseTargetIfDue) before PetAI takes the first unit it
            /// sees, so that the Bane target is its first attack, not the unit it landed beside.
            void MoveInLineOfSight(Unit* who) override;

        protected:
            /// What the guardian does with the unit it attacks before PetAI's update, so that a guardian that casts
            /// holds still between casts and PetAI's chase of a unit out of melee reach does not start in them: nothing;
            /// the Doomguard casts here.
            virtual void Act(Unit& /*victim*/) {}

        private:
            /// Takes the attack ChooseGuardianTarget says for the owner, when the guardian's pick is due: it looks at
            /// the 40 yards around it (a grid visit) once every GUARDIAN_PICK_MS, from its updates and from the units it
            /// sees while it has no victim, not on each of them.
            void ChooseTargetIfDue();

            /// Takes the attack ChooseGuardianTarget says for `owner`.
            void ChooseTarget(Unit& owner);

            uint32 m_pickMs;                                ///< the milliseconds to the guardian's next pick; 0 when it is due
    };
}

#endif
