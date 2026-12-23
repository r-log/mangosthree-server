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

#include "spells/classes/shaman/pets/FireElemental.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/creature/Totem.h"
#include "entities/unit/Unit.h"
#include "maps/Map.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "maps/grid/CellImpl.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"

#include <list>

namespace
{
    /// A unit the Fire Elemental may burn with Fire Nova within `range` yards: targetable, in reach, hostile to it or to
    /// its owner, as PetAI's own look for a unit to attack asks.
    class EnemyInReach
    {
        public:
            EnemyInReach(Creature const& elemental, float range) : m_elemental(elemental), m_range(range) {}

            WorldObject const& GetFocusObject() const { return m_elemental; }

            bool operator()(Unit* unit)
            {
                if (!unit->IsTargetableForAttack() || !InReach(m_elemental, *unit, m_range))
                {
                    return false;
                }
                Unit* owner = m_elemental.GetOwner();
                return m_elemental.IsHostileTo(unit) || (owner && unit->IsHostileTo(owner));
            }

        private:
            Creature const& m_elemental;
            float m_range;
    };

    /// The Fire Elemental's AI: AssistGuardianAI with the Fire Elemental's numbers, its totem's slot and entry, and its
    /// three spells. PERMIT_BASE_SPECIAL for a Pet of creature 15438 (Shaman::AssistGuardianPermit), PERMIT_BASE_NO for
    /// any other creature.
    class FireElementalAI : public Shaman::AssistGuardianAI
    {
        public:
            explicit FireElementalAI(Creature* elemental)
                : AssistGuardianAI(elemental), m_blast(Shaman::FIRE_ELEMENTAL_BLAST_MS), m_nova(Shaman::FIRE_ELEMENTAL_NOVA_MS),
                  m_shield(Shaman::FIRE_ELEMENTAL_SHIELD_MS), m_lookMs(0) {}

            static int Permissible(Creature const* creature)
            {
                return Shaman::AssistGuardianPermit(creature->IsPet(), creature->GetEntry(), Shaman::FIRE_ELEMENTAL_ENTRY);
            }

        protected:
            /// The numbers of its owner's snapshot: his stamina, his intellect and his fire spell power now.
            void TakeSnapshot(Unit& owner, Pet& guardian) override
            {
                Apply(guardian, Shaman::FireElementalNumbers(int32(owner.GetStat(STAT_STAMINA)), int32(owner.GetStat(STAT_INTELLECT)),
                                                             owner.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)));
            }

            /// It lives with the Fire Elemental Totem of its owner's fire slot.
            bool LivesWithTotem(uint32& slot, uint32& entry) const override
            {
                slot = TOTEM_SLOT_FIRE;
                entry = Shaman::FIRE_ELEMENTAL_TOTEM_ENTRY;
                return true;
            }

            /// Fire Nova, Fire Blast, then Fire Shield, one cast at an update, each of its own cadence, none while it casts.
            /// Fire Nova's 2 s cast needs the elemental to stand still; Fire Blast and Fire Shield are instant and are cast
            /// as it moves.
            void Act(Unit* victim, uint32 diff) override
            {
                m_blast.Tick(diff);
                m_nova.Tick(diff);
                m_shield.Tick(diff);
                m_lookMs = m_lookMs > diff ? m_lookMs - diff : 0;

                bool const casting = m_creature->Casting().IsNonMeleeSpellCasted(false);
                // a stunned, feared or confused elemental keeps its cadences: none restarts on a cast it cannot make
                if (casting || m_creature->CannotReact())
                {
                    return;
                }

                // the grid is visited once every ELEMENTAL_LOOK_MS, and only while Fire Nova is due
                bool enemyInRange = false;
                if (m_nova.Ready() && !m_lookMs)
                {
                    m_lookMs = Shaman::ELEMENTAL_LOOK_MS;
                    enemyInRange = EnemyWithin(Shaman::FIRE_ELEMENTAL_NOVA_RADIUS);
                }
                if (Shaman::CastsFireNova(casting, enemyInRange, m_nova.Ready()))
                {
                    m_nova.Restart();
                    m_creature->StopMoving();
                    m_creature->CastSpell(m_creature, Shaman::FIRE_ELEMENTAL_NOVA, false);
                    return;
                }

                bool const victimInRange = victim && victim->IsAlive() && InReach(*m_creature, *victim, Shaman::FIRE_ELEMENTAL_BLAST_RANGE) &&
                                           HasLineOfSight(*m_creature, *victim);
                if (Shaman::CastsFireBlast(casting, victimInRange, m_blast.Ready()))
                {
                    m_blast.Restart();
                    m_creature->SetInFront(victim);
                    m_creature->CastSpell(victim, Shaman::FIRE_ELEMENTAL_BLAST, false);
                    return;
                }

                if (Shaman::CastsFireShield(casting, m_creature->IsInCombat(), m_shield.Ready()))
                {
                    m_shield.Restart();
                    m_creature->CastSpell(m_creature, Shaman::FIRE_ELEMENTAL_SHIELD, false);
                }
            }

        private:
            /// Whether a unit it may burn stands within `range` yards of the elemental.
            bool EnemyWithin(float range) const
            {
                std::list<Unit*> found;
                EnemyInReach check(*m_creature, range);
                MaNGOS::UnitListSearcher<EnemyInReach> searcher(found, check);
                Cell::VisitAllObjects(m_creature, searcher, range);
                return !found.empty();
            }

            Shaman::Cadence m_blast;                        ///< Fire Blast's
            Shaman::Cadence m_nova;                         ///< Fire Nova's
            Shaman::Cadence m_shield;                       ///< Fire Shield's
            uint32 m_lookMs;                                ///< the milliseconds to its next look at the units around it; 0 when it is due
    };
}

uint32 Shaman::RegisterFireElemental(SpellHandlerRegistry& /*registry*/)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(FIRE_ELEMENTAL_AI))
    {
        (new CreatureAIFactory<FireElementalAI>(FIRE_ELEMENTAL_AI))->RegisterSelf();
    }
    return 0;
}

int Shaman::AssistGuardianPermit(bool isPet, uint32 entry, uint32 guardianEntry)
{
    return isPet && entry == guardianEntry ? PERMIT_BASE_SPECIAL : PERMIT_BASE_NO;
}

Shaman::GuardianNumbers Shaman::FireElementalNumbers(int32 ownerStamina, int32 ownerIntellect, int32 ownerFireSpellPower)
{
    int32 const stamina = ownerStamina > 0 ? ownerStamina : 0;
    int32 const intellect = ownerIntellect > 0 ? ownerIntellect : 0;
    int64 const power = ownerFireSpellPower > 0 ? ownerFireSpellPower : 0;

    GuardianNumbers numbers;
    numbers.health = uint32(float(FIRE_HEALTH_BASE) + FIRE_HEALTH_PER_STAMINA * float(stamina));
    numbers.mana = uint32(float(FIRE_MANA_BASE) + FIRE_MANA_PER_INTELLECT * float(intellect));
    numbers.weaponMin = FIRE_WEAPON_MIN;
    numbers.weaponMax = FIRE_WEAPON_MAX;
    numbers.swingMs = ELEMENTAL_SWING_MS;
    numbers.bonusDamage = int32(power * FIRE_SPELL_POWER_PERCENT / 100);
    numbers.attackPower = 0;
    return numbers;
}

float Shaman::SwingDamage(float weapon, int32 attackPower, uint32 swingMs)
{
    float const power = attackPower > 0 ? float(attackPower) : 0.0f;
    return weapon + power / 14.0f * (float(swingMs) / 1000.0f);
}

bool Shaman::ElementalStays(uint32 slotTotemEntry, uint32 ownTotemEntry)
{
    return slotTotemEntry != 0 && slotTotemEntry == ownTotemEntry;
}

bool Shaman::AssistTakesOwnersVictim(bool hasVictim, bool ownerHasTarget, bool heldByBar)
{
    return !hasVictim && ownerHasTarget && !heldByBar;
}

bool Shaman::CastsFireBlast(bool casting, bool victimInRange, bool ready)
{
    return !casting && victimInRange && ready;
}

bool Shaman::CastsFireNova(bool casting, bool enemyInRange, bool ready)
{
    return !casting && enemyInRange && ready;
}

bool Shaman::CastsFireShield(bool casting, bool inCombat, bool ready)
{
    return !casting && inCombat && ready;
}

void Shaman::AssistGuardianAI::Apply(Pet& guardian, GuardianNumbers const& numbers)
{
    guardian.SetCreateHealth(numbers.health);
    guardian.SetMaxHealth(numbers.health);
    guardian.SetHealth(numbers.health);

    if (numbers.mana)
    {
        guardian.SetCreateMana(numbers.mana);
        guardian.SetMaxPower(POWER_MANA, int32(numbers.mana));
        guardian.SetPower(POWER_MANA, int32(numbers.mana));
    }

    // the swing: the weapon, the attack power and the damage fields a creature's melee reads, as Pet::UpdateDamagePhysical
    // would write them for a Pet that modifies its stats
    guardian.SetAttackTime(BASE_ATTACK, numbers.swingMs);
    guardian.SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, numbers.weaponMin);
    guardian.SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, numbers.weaponMax);
    guardian.SetInt32Value(UNIT_FIELD_ATTACK_POWER, numbers.attackPower);
    guardian.SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
    guardian.SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
    guardian.SetStatFloatValue(UNIT_FIELD_MINDAMAGE, SwingDamage(numbers.weaponMin, numbers.attackPower, numbers.swingMs));
    guardian.SetStatFloatValue(UNIT_FIELD_MAXDAMAGE, SwingDamage(numbers.weaponMax, numbers.attackPower, numbers.swingMs));

    guardian.SetBonusDamage(numbers.bonusDamage);
}

Pet* Shaman::AssistGuardianAI::Guardian() const
{
    return m_creature->GetMap()->GetPet(m_creature->GetObjectGuid());
}

void Shaman::AssistGuardianAI::TakeOwnersVictim(Unit& owner)
{
    // his victim; failing that, a unit that attacks him
    Unit* target = owner.getAttackerForHelper();
    bool const ownerHasTarget = target && target->IsTargetableForAttack() && !m_creature->IsFriendlyTo(target);
    // a guardian he commands from a bar (Feral Spirit's wolves) keeps to it, as a pet does
    Pet* guardian = Guardian();
    CharmInfo* bar = guardian && guardian->IsCommanded() ? guardian->GetCharmInfo() : NULL;
    bool const heldByBar = bar && (bar->HasReactState(REACT_PASSIVE) || bar->HasCommandState(COMMAND_STAY) ||
                                   guardian->GetIsRetreating());
    if (AssistTakesOwnersVictim(m_creature->getVictim() != NULL, ownerHasTarget, heldByBar))
    {
        AttackStart(target);
    }
}

void Shaman::AssistGuardianAI::UpdateAI(uint32 const diff)
{
    Unit* owner = m_creature->IsAlive() ? m_creature->GetOwner() : NULL;
    if (owner && owner->IsInWorld() && owner->GetTypeId() == TYPEID_PLAYER && owner->getClass() == CLASS_SHAMAN)
    {
        Pet* guardian = Guardian();
        uint32 slot = 0;
        uint32 entry = 0;
        if (guardian && LivesWithTotem(slot, entry))
        {
            Totem* totem = owner->GetTotem(TotemSlot(slot));
            bool const ownTotem = totem && (m_totem.IsEmpty() || totem->GetObjectGuid() == m_totem);
            if (!ElementalStays(totem ? totem->GetEntry() : 0, entry) || !ownTotem)
            {
                guardian->Unsummon(PET_SAVE_AS_DELETED, owner);
                return;
            }
            m_totem = totem->GetObjectGuid();
        }
        if (guardian && !m_started)
        {
            m_started = true;
            TakeSnapshot(*owner, *guardian);
        }
        TakeOwnersVictim(*owner);
        Act(m_creature->getVictim(), diff);
    }
    PetAI::UpdateAI(diff);
}
