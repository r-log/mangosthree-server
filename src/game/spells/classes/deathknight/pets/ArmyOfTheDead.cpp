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

#include "spells/classes/deathknight/pets/ArmyOfTheDead.h"
#include "spells/classes/deathknight/pets/GhoulScaling.h"
#include "spells/classes/shared/GuardianAI.h"
#include "data/records/CreatureRecords.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "maps/Map.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    /// Dark Command's range (Spell.dbc).
    constexpr float TAUNT_RANGE = 30.0f;

    /// An Army ghoul's AI: the shared guardian AI, Aggressive. It is chosen for a Pet of creature 24207 made by 42651.
    class ArmyGhoulAI : public Shared::AssistGuardianAI
    {
        public:
            explicit ArmyGhoulAI(Creature* ghoul) : Shared::AssistGuardianAI(ghoul)
            {
                if (CharmInfo* charmInfo = ghoul->GetCharmInfo())
                {
                    charmInfo->SetReactState(REACT_AGGRESSIVE);
                }
            }

            static int Permissible(Creature const* creature)
            {
                bool const army = creature->IsPet() && creature->GetEntry() == DeathKnight::ARMY_GHOUL_ENTRY &&
                                  creature->GetUInt32Value(UNIT_CREATED_BY_SPELL) == DeathKnight::ARMY_SUMMON;
                return army ? PERMIT_BASE_SPECIAL + 1 : PERMIT_BASE_NO;
            }

        protected:
            bool OwnerFits(Unit const& owner) const override { return owner.getClass() == CLASS_DEATH_KNIGHT; }

            void TakeSnapshot(Unit& owner, Pet& guardian) override
            {
                Apply(guardian, DeathKnight::GhoulSnapshotNumbers(owner, guardian, 0));
                DeathKnight::GhoulSnapshotCrit(owner, guardian);
                guardian.CastSpell(&guardian, Shared::CREATURE_AREA_AVOIDANCE, true);
                // the knight's victim comes before whatever the ghoul saw first
                Unit* victim = owner.getVictim();
                if (victim && victim->IsTargetableForAttack() && !guardian.IsFriendlyTo(victim))
                {
                    AttackStart(victim);
                }
            }

            /// Taunts a new victim once: a creature that is no boss and does not already attack a ghoul of the owner's.
            /// A victim out of the taunt's range is taunted when the ghoul reaches it.
            void Act(Unit* victim, uint32 /*diff*/) override
            {
                if (!victim || !victim->IsAlive() || victim->GetObjectGuid() == m_taunted)
                {
                    return;
                }
                Creature* creature = m_creature->GetMap()->GetAnyTypeCreature(victim->GetObjectGuid());
                if (!creature || IsBoss(*creature) || AttacksOwnGhoul(*creature))
                {
                    m_taunted = victim->GetObjectGuid();
                    return;
                }
                if (m_creature->Casting().IsNonMeleeSpellCasted(false) || m_creature->CannotReact() ||
                    !InReach(*m_creature, *creature, TAUNT_RANGE))
                {
                    return;
                }
                m_taunted = victim->GetObjectGuid();
                m_creature->CastSpell(creature, DeathKnight::ARMY_TAUNT, true);
            }

        private:
            static bool IsBoss(Creature const& creature)
            {
                CreatureInfo const* info = creature.GetCreatureInfo();
                return !DeathKnight::ArmyMayTaunt(info->Rank, info->CreatureTypeFlags);
            }

            /// Whether `creature` attacks a ghoul with this one's owner.
            bool AttacksOwnGhoul(Creature const& creature) const
            {
                Unit const* held = creature.getVictim();
                return held && held->GetOwnerGuid() == m_creature->GetOwnerGuid() &&
                       (held->GetEntry() == DeathKnight::ARMY_GHOUL_ENTRY ||
                        held->GetEntry() == DeathKnight::GHOUL_ENTRY);
            }

            ObjectGuid m_taunted;                           ///< the last victim it decided on
    };

    /// 42650, effect 1: the damage the channelling knight takes falls by his dodge plus parry chance (the data's -50
    /// stands for it).
    SpellHandlerOutcome<void> ArmyAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_1 && ctx.target.GetTypeId() == TYPEID_PLAYER)
        {
            ctx.amount = DeathKnight::ArmyDamageTaken(ctx.target.GetFloatValue(PLAYER_DODGE_PERCENTAGE),
                                                      ctx.target.GetFloatValue(PLAYER_PARRY_PERCENTAGE));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterArmyOfTheDead(SpellHandlerRegistry& registry)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(ARMY_GHOUL_AI))
    {
        (new CreatureAIFactory<ArmyGhoulAI>(ARMY_GHOUL_AI))->RegisterSelf();
    }
    return RegisterScript<AuraAmountHook>(registry, ARMY_OF_THE_DEAD, &ArmyAmount) ? 1 : 0;
}

bool DeathKnight::ArmyMayTaunt(uint32 rank, uint32 typeFlags)
{
    return rank != CREATURE_ELITE_WORLDBOSS && !(typeFlags & CREATURE_TYPEFLAGS_UNK3);
}

int32 DeathKnight::ArmyDamageTaken(float dodge, float parry)
{
    return -std::min(int32(dodge + parry), 100);
}
