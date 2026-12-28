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

#ifndef MANGOS_TOTEMAI_H
#define MANGOS_TOTEMAI_H

#include "CreatureAI.h"
#include "Utilities/ObjectGuid.h"
#include "Utilities/Timer.h"

class Creature;
class SpellModMgr;
class Totem;
class Unit;

class TotemAI : public CreatureAI
{
    public:
        /// What chooses the victim of the totems of one creature entry, in place of the nearest attackable unit: the
        /// totem, its owner, the range its spell reaches (the owner's range modifiers applied), and the victim it has
        /// now (NULL when it has none or the one it had is no longer valid). A NULL answer is no victim.
        typedef Unit* (*VictimPick)(Creature& totem, Unit& owner, float range, Unit* current);

        /// Makes `pick` the choice of every totem of creature entry `entry` that has an owner; a NULL pick takes it
        /// back. Meant for boot, from a class script's registration: the table is read by every map thread after.
        static void SetVictimPick(uint32 entry, VictimPick pick);

        /// The pick of creature entry `entry`; NULL when the entry has none.
        static VictimPick GetVictimPick(uint32 entry);

        /// The yards a totem's spell `spellId` reaches from `baseRange` yards: the range modifiers of `mods` (the
        /// owner's, Unit::GetSpellMods) applied to the spell; `baseRange` for no modifiers.
        static float SearchRange(float baseRange, SpellModMgr* mods, uint32 spellId);

        explicit TotemAI(Creature* c);

        void MoveInLineOfSight(Unit*) override;

        /// Whether the totem shoots at a unit: its last update chose one to cast at.
        bool ShootsAUnit() const override { return !i_victimGuid.IsEmpty(); }
        void AttackStart(Unit*) override;
        void EnterEvadeMode() override;
        bool IsVisible(Unit*) const override;

        void UpdateAI(const uint32) override;
        static int Permissible(const Creature*);
    protected:
        Totem& getTotem();

    private:
        ObjectGuid i_victimGuid;
};
#endif
