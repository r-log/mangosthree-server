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

#include "spells/classes/druid/pets/Treant.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "maps/Map.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"

#include <list>

namespace
{
    /// Force of Nature: effect 0 summons the treants, effect 1 puts a dummy aura on the enemies at the spot.
    uint32 const FORCE_OF_NATURE = 33831;

    /// The yards the summon's target is searched in.
    float const TARGET_SEARCH_RANGE = 40.0f;

    // The treant's numbers at level 85. Health and swing are the retail 4.3.4 sniff's (build 15595, 2012-05-28): the
    // create block holds 23416 health and a swing of 1567 ms under Improved Icy Talons' 10% melee haste (1567 x 1.1 =
    // 1724). The weapon and the attack power are those of the theorycraft of the time. Below level 85 health, weapon
    // and the flat attack power are taken by level / 85, which is a choice of ours.
    uint32 const TREANT_LEVEL = 85;
    uint32 const TREANT_HEALTH = 23416;
    uint32 const TREANT_SWING_MS = 1724;
    float const TREANT_WEAPON = 580.0f;
    double const TREANT_BASE_ATTACK_POWER = 932.0;
    double const TREANT_SPELL_POWER_SHARE = 0.57;

    /// The treant's AI: the shared guardian AI. It is chosen for a Pet of creature 1964 made by 33831. Armour and the
    /// critical chance are the engine's and the creature's own, the latter with its druid's nature spell crit on top
    /// and the swing by his melee haste (AssistGuardianAI::FollowOwnersHasteAndCrit).
    class TreantAI : public Shared::AssistGuardianAI
    {
        public:
            explicit TreantAI(Creature* treant) : Shared::AssistGuardianAI(treant), m_spellPower(0)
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
                bool const treant = creature->IsPet() && creature->GetEntry() == Druid::TREANT_ENTRY &&
                                    creature->GetUInt32Value(UNIT_CREATED_BY_SPELL) == FORCE_OF_NATURE;
                return treant ? PERMIT_BASE_SPECIAL + 1 : PERMIT_BASE_NO;
            }

        protected:
            bool OwnerFits(Unit const& owner) const override { return owner.getClass() == CLASS_DRUID; }

            void TakeSnapshot(Unit& owner, Pet& treant) override
            {
                m_spellPower = SpellPowerOf(owner);
                Apply(treant, Druid::TreantNumbers(m_spellPower, treant.getLevel()));
                treant.CastSpell(&treant, Shared::CREATURE_AREA_AVOIDANCE, true);
                if (Unit* target = SummonTarget(owner))
                {
                    AttackStart(target);
                }
            }

            /// The attack power follows the druid's spell power, the swing his melee haste and the crit his spell crit.
            void Act(Unit* /*victim*/, uint32 /*diff*/) override
            {
                Unit* owner = m_creature->GetOwner();
                Pet* treant = m_creature->GetMap()->GetPet(m_creature->GetObjectGuid());
                if (!owner || !treant)
                {
                    return;
                }
                int32 const spellPower = SpellPowerOf(*owner);
                if (spellPower != m_spellPower)
                {
                    m_spellPower = spellPower;
                    ApplySwing(*treant, Druid::TreantNumbers(spellPower, treant->getLevel()));
                }
                FollowOwnersHasteAndCrit(*treant, *owner, TREANT_SWING_MS,
                                         owner->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_NATURE));
            }

        private:
            /// The flat nature spell power: no percent of damage, no haste and no critical strike of the druid's.
            static int32 SpellPowerOf(Unit& owner)
            {
                return owner.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE);
            }

            /// `unit` holds the summon's aura of `owner` and can be attacked.
            bool IsSummonTarget(Unit const& unit, Unit const& owner) const
            {
                return unit.Auras().GetSpellAuraHolder(FORCE_OF_NATURE, owner.GetObjectGuid()) &&
                       unit.IsTargetableForAttack() && !m_creature->IsFriendlyTo(&unit);
            }

            /// The unit near it that the summon's aura of `owner` marks, the one it already fights before any other;
            /// NULL for none.
            Unit* SummonTarget(Unit const& owner) const
            {
                Unit* victim = m_creature->getVictim();
                if (victim && IsSummonTarget(*victim, owner))
                {
                    return victim;
                }
                std::list<Unit*> units;
                MaNGOS::AnyUnitInObjectRangeCheck check(m_creature, TARGET_SEARCH_RANGE);
                MaNGOS::UnitListSearcher<MaNGOS::AnyUnitInObjectRangeCheck> searcher(units, check);
                Cell::VisitAllObjects(m_creature, searcher, TARGET_SEARCH_RANGE);
                for (Unit* unit : units)
                {
                    if (IsSummonTarget(*unit, owner))
                    {
                        return unit;
                    }
                }
                return NULL;
            }

            int32 m_spellPower;                             ///< the spell power its attack power was last taken from
    };
}

uint32 Druid::RegisterTreant(SpellHandlerRegistry& /*registry*/)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(TREANT_AI))
    {
        (new CreatureAIFactory<TreantAI>(TREANT_AI))->RegisterSelf();
    }
    return 0;
}

int32 Druid::TreantAttackPower(int32 spellPower, uint32 level)
{
    return int32(TREANT_BASE_ATTACK_POWER * level / TREANT_LEVEL + TREANT_SPELL_POWER_SHARE * spellPower + 0.5);
}

uint32 Druid::TreantHealth(uint32 level)
{
    return uint32(double(TREANT_HEALTH) * level / TREANT_LEVEL + 0.5);
}

Shared::GuardianNumbers Druid::TreantNumbers(int32 spellPower, uint32 level)
{
    Shared::GuardianNumbers numbers = {};
    numbers.health = TreantHealth(level);
    numbers.weaponMin = TREANT_WEAPON * float(level) / float(TREANT_LEVEL);
    numbers.weaponMax = numbers.weaponMin;
    numbers.swingMs = TREANT_SWING_MS;
    numbers.attackPower = TreantAttackPower(spellPower, level);
    return numbers;
}
