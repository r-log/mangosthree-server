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

#include "spells/classes/druid/pets/BurningTreant.h"
#include "entities/creature/Creature.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "maps/grid/GridNotifiers.h"
#include "spells/classes/shared/GuardianAI.h"

namespace
{
    /// The summon of the Burning Treant, and what it casts: a 2 s cast, so it is not cast as triggered.
    uint32 const SUMMON_BURNING_TREANT = 99035;
    uint32 const FIRESEED = 99026;

    /// The range of Fireseed, in yards.
    float const FIRESEED_RANGE = 40.0f;

    /// The swing timer it is held at, longer than it stays: its template can swing, and it never does.
    uint32 const NEVER_SWINGS_MS = 60000;

    /// The Burning Treant's AI: the shared guardian AI. Its health is the engine's.
    class BurningTreantAI : public Shared::AssistGuardianAI
    {
        public:
            explicit BurningTreantAI(Creature* treant) : Shared::AssistGuardianAI(treant)
            {
                // the Assist stance: it takes what its druid attacks, by swing or by spell, and never a unit
                // that only comes near
                if (CharmInfo* charmInfo = treant->GetCharmInfo())
                {
                    charmInfo->SetReactState(REACT_ASSIST);
                }
            }

            static int Permissible(Creature const* creature)
            {
                bool const treant = creature->IsPet() && creature->GetEntry() == Druid::BURNING_TREANT_ENTRY &&
                                    creature->GetUInt32Value(UNIT_CREATED_BY_SPELL) == SUMMON_BURNING_TREANT;
                return treant ? PERMIT_BASE_SPECIAL + 1 : PERMIT_BASE_NO;
            }

        protected:
            bool OwnerFits(Unit const& owner) const override { return owner.getClass() == CLASS_DRUID; }

            /// Casts Fireseed at its victim whenever it casts nothing; its swing is held off.
            void Act(Unit* victim, uint32 /*diff*/) override
            {
                m_creature->Combat().setAttackTimer(BASE_ATTACK, NEVER_SWINGS_MS);
                if (victim && !m_creature->Casting().IsNonMeleeSpellCasted(false) &&
                    InReach(*m_creature, *victim, FIRESEED_RANGE) && HasLineOfSight(*m_creature, *victim))
                {
                    m_creature->StopMoving();
                    m_creature->SetInFront(victim);
                    m_creature->CastSpell(victim, FIRESEED, false);
                }
            }
    };
}

uint32 Druid::RegisterBurningTreant(SpellHandlerRegistry& /*registry*/)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(BURNING_TREANT_AI))
    {
        (new CreatureAIFactory<BurningTreantAI>(BURNING_TREANT_AI))->RegisterSelf();
    }
    return 0;
}
