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

#include "spells/classes/warlock/pets/Infernal.h"
#include "entities/creature/Creature.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "maps/grid/CellImpl.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <cmath>
#include <list>

namespace
{
    /// Summon Infernal.
    uint32 const INFERNAL_SPELL[] = { 1122 };

    /// The Infernal's creature.
    uint32 const INFERNAL_CREATURE = 89;

    /// The Doomguard's creature (Summon Doomguard 18540 makes it through 60478).
    uint32 const DOOMGUARD_CREATURE = 11859;

    /// The Tamed Pet Passive of creature family 19, the family of both guardians (the skill line 207 of the client's
    /// CreatureFamily lists it): one effect of MOD_DAMAGE_PERCENT_DONE for every school at 0 base points, on the class
    /// mask of the warlock's Mastery.
    uint32 const GUARDIAN_MASTERY_PASSIVE = 96101;

    /// The Infernal's 4.3.4 Immolation, the aura of creature_template_addon 89.
    uint32 const INFERNAL_IMMOLATION = 19483;

    /// Bane of Doom and Bane of Agony.
    uint32 const BANE_OF_DOOM = 603;
    uint32 const BANE_OF_AGONY = 980;

    /// The Infernals one cast of 1122 makes.
    int32 const INFERNAL_SUMMONS = 1;

    /// The name the Infernal's creature AI is registered under: creature_template 89's AIName.
    char const* const INFERNAL_AI = "InfernalAI";

    /// Whether `unit` holds a Bane of `owner`'s that guardians are drawn to.
    bool HoldsBaneOf(Unit const& unit, Unit const& owner)
    {
        return unit.Auras().GetSpellAuraHolder(BANE_OF_AGONY, owner.GetObjectGuid()) || unit.Auras().GetSpellAuraHolder(BANE_OF_DOOM, owner.GetObjectGuid());
    }

    /// The Infernal's AI: BaneGuardianAI. PERMIT_BASE_SPECIAL for a Pet of creature 89 (Warlock::GuardianAIPermit),
    /// PERMIT_BASE_NO for any other creature.
    class InfernalAI : public Warlock::BaneGuardianAI
    {
        public:
            explicit InfernalAI(Creature* infernal) : BaneGuardianAI(infernal), m_started(false) {}

            static int Permissible(Creature const* creature)
            {
                return Warlock::GuardianAIPermit(creature->IsPet(), creature->GetEntry(), INFERNAL_CREATURE);
            }

            /// On its first update the Infernal casts its Immolation at itself, triggered, unless its
            /// creature_template_addon row has given it the aura: a second one would burn beside the first.
            void UpdateAI(uint32 const diff) override
            {
                if (!m_started && m_creature->IsAlive())
                {
                    m_started = true;
                    if (!m_creature->Auras().HasAura(INFERNAL_IMMOLATION))
                    {
                        m_creature->CastSpell(m_creature, INFERNAL_IMMOLATION, true);
                    }
                }
                BaneGuardianAI::UpdateAI(diff);
            }

        private:
            bool m_started;     ///< the first update has run
    };

    /// 1122: Summon Infernal, at the value of each effect: the summon effect's value is the number of guardians it makes
    /// (Spell::EffectSummonType), so it becomes one; its other effect (the trigger of Infernal Awakening) keeps its value.
    SpellHandlerOutcome<void> InfernalSummonCount(EffectValueContext& ctx)
    {
        SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
        ctx.value = Warlock::InfernalSummonValue(effect ? effect->Effect : 0, ctx.value);
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Warlock::IsGuardianBane(uint32 spellId)
{
    return spellId == BANE_OF_DOOM || spellId == BANE_OF_AGONY;
}

int Warlock::NearestBaneHolder(std::vector<BaneCandidate> const& candidates, float range)
{
    int nearest = -1;
    for (size_t i = 0; i < candidates.size(); ++i)
    {
        BaneCandidate const& candidate = candidates[i];
        if (candidate.holdsBane && candidate.distance <= range && (nearest < 0 || candidate.distance < candidates[size_t(nearest)].distance))
        {
            nearest = int(i);
        }
    }
    return nearest;
}

Warlock::GuardianChoice Warlock::ChooseGuardianTarget(bool hasVictim, bool victimHoldsBane, bool baneHolderFound, bool ownerHasVictim)
{
    if (hasVictim && victimHoldsBane)
    {
        return GUARDIAN_KEEPS_VICTIM;
    }
    if (baneHolderFound)
    {
        return GUARDIAN_TAKES_BANE_TARGET;
    }
    if (hasVictim)
    {
        return GUARDIAN_KEEPS_VICTIM;
    }
    return ownerHasVictim ? GUARDIAN_TAKES_OWNERS_VICTIM : GUARDIAN_FOLLOWS;
}

int32 Warlock::InfernalSummonValue(uint32 effect, int32 value)
{
    return effect == SPELL_EFFECT_SUMMON ? INFERNAL_SUMMONS : value;
}

int Warlock::GuardianAIPermit(bool isPet, uint32 entry, uint32 guardianEntry)
{
    return isPet && entry == guardianEntry ? PERMIT_BASE_SPECIAL : PERMIT_BASE_NO;
}

uint32 Warlock::GuardianMasteryPassive(uint32 entry)
{
    return entry == INFERNAL_CREATURE || entry == DOOMGUARD_CREATURE ? GUARDIAN_MASTERY_PASSIVE : 0;
}

bool Warlock::GuardianCastsPassive(bool started, bool alive, bool ownerIsWarlockPlayer)
{
    return !started && alive && ownerIsWarlockPlayer;
}

void Warlock::BaneGuardianAI::CastMasteryPassive()
{
    Unit* owner = m_creature->GetOwner();
    bool const ownerIsWarlockPlayer = owner && owner->GetTypeId() == TYPEID_PLAYER && owner->getClass() == CLASS_WARLOCK;
    bool const alive = m_creature->IsAlive();
    bool const casts = GuardianCastsPassive(m_passiveDone, alive, ownerIsWarlockPlayer);
    m_passiveDone = alive;
    if (!casts)
    {
        return;
    }
    // the amount is reckoned as the passive is made, with the owner's spell modifiers (a Pet's are its owner's); the
    // guardian keeps it
    if (uint32 const passive = GuardianMasteryPassive(m_creature->GetEntry()))
    {
        m_creature->CastSpell(m_creature, passive, true);
    }
}

void Warlock::BaneGuardianAI::UpdateAI(uint32 const diff)
{
    if (!m_passiveDone)
    {
        CastMasteryPassive();
    }
    m_pickMs = m_pickMs > diff ? m_pickMs - diff : 0;
    ChooseTargetIfDue();

    // Act comes before PetAI's update: a guardian that casts starts its cast here, and PetAI, which returns at once while
    // a spell is cast, does not chase the victim between two casts (a Doomguard holds in the spell's range)
    Unit* victim = m_creature->getVictim();
    if (victim && m_creature->IsAlive() && victim->IsTargetableForAttack())
    {
        Act(*victim);
    }
    PetAI::UpdateAI(diff);
}

void Warlock::BaneGuardianAI::MoveInLineOfSight(Unit* who)
{
    if (!m_creature->getVictim())
    {
        ChooseTargetIfDue();
    }
    PetAI::MoveInLineOfSight(who);
}

void Warlock::BaneGuardianAI::ChooseTargetIfDue()
{
    if (m_pickMs || !m_creature->IsAlive())
    {
        return;
    }
    Unit* owner = m_creature->GetOwner();
    if (owner && owner->IsInWorld())
    {
        m_pickMs = GUARDIAN_PICK_MS;
        ChooseTarget(*owner);
    }
}

void Warlock::BaneGuardianAI::ChooseTarget(Unit& owner)
{
    Unit* victim = m_creature->getVictim();
    bool const victimHoldsBane = victim && HoldsBaneOf(*victim, owner);

    // the units within range, alive, and which of them hold the owner's Bane and can be attacked
    std::list<Unit*> around;
    MaNGOS::AnyUnitInObjectRangeCheck check(m_creature, GUARDIAN_BANE_RANGE);
    MaNGOS::UnitListSearcher<MaNGOS::AnyUnitInObjectRangeCheck> searcher(around, check);
    Cell::VisitAllObjects(m_creature, searcher, GUARDIAN_BANE_RANGE);

    std::vector<BaneCandidate> candidates;
    std::vector<Unit*> units;
    for (Unit* unit : around)
    {
        if (unit == m_creature || !unit->IsTargetableForAttack() || !HoldsBaneOf(*unit, owner))
        {
            continue;
        }
        float const dx = unit->Where().X() - m_creature->Where().X();
        float const dy = unit->Where().Y() - m_creature->Where().Y();
        float const dz = unit->Where().Z() - m_creature->Where().Z();
        BaneCandidate candidate;
        candidate.distance = std::sqrt(dx * dx + dy * dy + dz * dz);
        candidate.holdsBane = true;
        candidates.push_back(candidate);
        units.push_back(unit);
    }

    int const nearest = NearestBaneHolder(candidates, GUARDIAN_BANE_RANGE);
    Unit* ownerVictim = owner.getVictim();
    bool const ownerHasVictim = ownerVictim && ownerVictim->IsTargetableForAttack();
    switch (ChooseGuardianTarget(victim != NULL, victimHoldsBane, nearest >= 0, ownerHasVictim))
    {
        case GUARDIAN_TAKES_BANE_TARGET:
            AttackStart(units[size_t(nearest)]);
            break;
        case GUARDIAN_TAKES_OWNERS_VICTIM:
            AttackStart(ownerVictim);
            break;
        case GUARDIAN_KEEPS_VICTIM:
        case GUARDIAN_FOLLOWS:                              // PetAI chooses: Defensive, it follows
            break;
    }
}

uint32 Warlock::RegisterInfernal(SpellHandlerRegistry& registry)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(INFERNAL_AI))
    {
        (new CreatureAIFactory<InfernalAI>(INFERNAL_AI))->RegisterSelf();
    }

    return RegisterRanks<EffectValueHook>(registry, INFERNAL_SPELL, &InfernalSummonCount);
}
