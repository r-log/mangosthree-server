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

#include "spells/classes/deathknight/pets/Gargoyle.h"
#include "combat/PetOwnerShare.h"
#include "data/records/CreatureRecords.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"

#include <algorithm>
#include <list>

namespace
{
    /// Summon Gargoyle, whose aura marks the unit it is cast at, and the gargoyle's strike.
    uint32 const SUMMON_GARGOYLE = 49206;
    uint32 const GARGOYLE_STRIKE = 51963;

    /// The time the gargoyle stays.
    uint32 const GARGOYLE_STAYS_MS = 30000;

    /// The time from the summon to the first cast.
    uint32 const GARGOYLE_FIRST_CAST_MS = 4000;

    /// The reach of Gargoyle Strike, and of the search for the summon's target, in yards.
    float const GARGOYLE_STRIKE_RANGE = 40.0f;

    /// The gargoyle's AI: the shared guardian AI. It is chosen for a Pet of creature 27829 made by 49206.
    class GargoyleAI : public Shared::AssistGuardianAI
    {
        public:
            explicit GargoyleAI(Creature* gargoyle)
                : Shared::AssistGuardianAI(gargoyle), m_wait(GARGOYLE_FIRST_CAST_MS) {}

            static int Permissible(Creature const* creature)
            {
                bool const gargoyle = creature->IsPet() && creature->GetEntry() == DeathKnight::GARGOYLE_ENTRY &&
                                      creature->GetUInt32Value(UNIT_CREATED_BY_SPELL) == SUMMON_GARGOYLE;
                return gargoyle ? PERMIT_BASE_SPECIAL + 1 : PERMIT_BASE_NO;
            }

        protected:
            bool OwnerFits(Unit const& owner) const override { return owner.getClass() == CLASS_DEATH_KNIGHT; }

            void TakeSnapshot(Unit& owner, Pet& gargoyle) override
            {
                Shared::GuardianNumbers numbers = {};
                numbers.health = gargoyle.GetMaxHealth();           // the engine's (assumed)
                numbers.weaponMin = gargoyle.GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE);
                numbers.weaponMax = gargoyle.GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE);
                numbers.swingMs = gargoyle.GetCreatureInfo()->MeleeBaseAttackTime;
                numbers.attackPower = gargoyle.GetInt32Value(UNIT_FIELD_ATTACK_POWER);
                // the strike's own coefficient takes its share of this
                numbers.bonusDamage = int32(owner.GetTotalAttackPowerValue(BASE_ATTACK));
                Apply(gargoyle, numbers);

                // haste and critical chance are copied at the summon; the master's melee ones (assumed)
                gargoyle.SetFloatValue(UNIT_MOD_CAST_SPEED,
                                       DeathKnight::GargoyleCastSpeed(Combat::MeleeHasteFactor(owner)));
                gargoyle.Combat().m_baseSpellCritChance =
                    int32(owner.GetFloatValue(PLAYER_CRIT_PERCENTAGE) + 0.5f);
                gargoyle.SetDuration(GARGOYLE_STAYS_MS);

                if (Unit* target = SummonTarget(owner))
                {
                    AttackStart(target);
                }
            }

            /// Casts the strike at its victim once the first wait is over, whenever it is not casting.
            void Act(Unit* victim, uint32 diff) override
            {
                if (m_wait > diff)
                {
                    m_wait -= diff;
                    return;
                }
                m_wait = 0;
                if (victim && !m_creature->Casting().IsNonMeleeSpellCasted(false) &&
                    InReach(*m_creature, *victim, GARGOYLE_STRIKE_RANGE) && HasLineOfSight(*m_creature, *victim))
                {
                    m_creature->StopMoving();
                    m_creature->SetInFront(victim);
                    m_creature->CastSpell(victim, GARGOYLE_STRIKE, false);
                }
            }

        private:
            /// The unit near it that holds the summon's aura of `owner`; NULL for none.
            Unit* SummonTarget(Unit const& owner) const
            {
                std::list<Unit*> units;
                MaNGOS::AnyUnitInObjectRangeCheck check(m_creature, GARGOYLE_STRIKE_RANGE);
                MaNGOS::UnitListSearcher<MaNGOS::AnyUnitInObjectRangeCheck> searcher(units, check);
                Cell::VisitAllObjects(m_creature, searcher, GARGOYLE_STRIKE_RANGE);
                for (Unit* unit : units)
                {
                    if (unit->Auras().GetSpellAuraHolder(SUMMON_GARGOYLE, owner.GetObjectGuid()))
                    {
                        return unit;
                    }
                }
                return NULL;
            }

            uint32 m_wait;                                  ///< the time left before the first cast
    };
}

uint32 DeathKnight::RegisterGargoyle(SpellHandlerRegistry& /*registry*/)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(GARGOYLE_AI))
    {
        (new CreatureAIFactory<GargoyleAI>(GARGOYLE_AI))->RegisterSelf();
    }
    return 0;
}

float DeathKnight::GargoyleCastSpeed(float factor)
{
    return std::min(1.0f, std::max(0.75f, factor));
}
