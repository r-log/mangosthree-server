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

#include "spells/classes/deathknight/pets/RaiseDead.h"
#include "spells/classes/deathknight/pets/GhoulScaling.h"
#include "spells/classes/shared/GuardianAI.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/SummonedPets.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "spells/pipeline/Spell.h"

namespace
{
    /// The guardian ghoul's AI: the shared guardian AI for a death knight's ghoul, in the Defensive stance, clawing its
    /// victim whenever it has the energy. It is chosen for a Pet of creature 26125 made by the guardian summon; the pet
    /// that Master of Ghouls gives is controlled and keeps PetAI.
    class GhoulGuardianAI : public Shared::AssistGuardianAI
    {
        public:
            explicit GhoulGuardianAI(Creature* ghoul) : Shared::AssistGuardianAI(ghoul)
            {
                // it takes its owner's victim and pulls nothing that comes in sight
                if (CharmInfo* charmInfo = ghoul->GetCharmInfo())
                {
                    charmInfo->SetReactState(REACT_DEFENSIVE);
                }
            }

            /// One above PetAI's answer for any Pet, so this AI wins the guardian.
            static int Permissible(Creature const* creature)
            {
                bool const guardian = creature->IsPet() && creature->GetEntry() == DeathKnight::GHOUL_ENTRY &&
                                      creature->GetUInt32Value(UNIT_CREATED_BY_SPELL) == DeathKnight::RAISE_DEAD_GUARDIAN;
                return guardian ? PERMIT_BASE_SPECIAL + 1 : PERMIT_BASE_NO;
            }

        protected:
            bool OwnerFits(Unit const& owner) const override { return owner.getClass() == CLASS_DEATH_KNIGHT; }

            /// The guardian keeps what its owner had at its summon.
            void TakeSnapshot(Unit& owner, Pet& guardian) override
            {
                Apply(guardian, DeathKnight::GhoulSnapshotNumbers(owner, guardian,
                                                                  DeathKnight::GhoulGlyphPercent(owner)));
                DeathKnight::GhoulSnapshotCrit(owner, guardian);
            }

            /// Claw at the victim in melee reach when it has the energy, its global cooldown is over and it casts nothing.
            void Act(Unit* victim, uint32 /*diff*/) override
            {
                if (!victim || !victim->IsAlive() || m_creature->Casting().IsNonMeleeSpellCasted(false) ||
                    m_creature->CannotReact() || !InMeleeReach(*m_creature, *victim))
                {
                    return;
                }
                SpellEntry const* claw = sSpellStore.LookupEntry(DeathKnight::GHOUL_CLAW);
                if (!claw)
                {
                    return;
                }
                // a spell to ask with: a cost takes the owner's modifiers only with one
                Spell const asked(m_creature, claw, false);
                if (m_creature->GetPower(POWER_ENERGY) < Spell::CalculatePowerCost(claw, m_creature, &asked))
                {
                    return;
                }
                CharmInfo* charmInfo = m_creature->GetCharmInfo();
                if (charmInfo && charmInfo->GetGlobalCooldownMgr().HasGlobalCooldown(claw))
                {
                    return;
                }
                m_creature->CastSpell(victim, DeathKnight::GHOUL_CLAW, false);
            }
    };

    /// 46584's dummies: the first summons the guardian without Master of Ghouls, the second the pet with it; the value of
    /// the effect is the summon spell. The guardian that already stands goes first, for a triggered summon does not
    /// replace it. The summons share Raise Dead's category, so they are cast keeping the cooldown it has just stored.
    SpellHandlerOutcome<void> RaiseDeadDummy(DummyEffectContext& ctx)
    {
        bool const master = ctx.caster.Auras().HasAura(DeathKnight::MASTER_OF_GHOULS);
        if (ctx.effIndex == (master ? EFFECT_INDEX_1 : EFFECT_INDEX_0))
        {
            while (Pet* standing = ctx.caster.FindGuardianWithEntry(DeathKnight::GHOUL_ENTRY))
            {
                standing->Unsummon(PET_SAVE_AS_DELETED, &ctx.caster);
            }
            ctx.CastTriggeredKeepingCooldowns(ctx.caster, uint32(ctx.value));
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 46584 for the pet is refused while the ghoul pet stands or he charms a unit: the summon would fail and the
    /// cooldown be lost.
    SpellHandlerOutcome<SpellCastResult> RaiseDeadCheckCast(CheckCastContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(DeathKnight::MASTER_OF_GHOULS))
        {
            if (ctx.caster.GetPet())
            {
                return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_ALREADY_HAVE_SUMMON);
            }
            if (ctx.caster.GetCharmGuid())
            {
                return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_ALREADY_HAVE_CHARM);
            }
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// Master of Ghouls lost ends the ghoul pet, out or put away. A logout does not reach it: it takes the auras down
    /// as the player is deleted.
    SpellHandlerOutcome<void> MasterOfGhoulsRemove(AuraRemoveContext& ctx)
    {
        if (DeathKnight::MasterOfGhoulsLost(ctx.mode))
        {
            SummonedPets::Forget(ctx.target, DeathKnight::GHOUL_ENTRY);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool DeathKnight::MasterOfGhoulsLost(AuraRemoveMode mode)
{
    return mode != AURA_REMOVE_BY_STACK && mode != AURA_REMOVE_BY_DELETE;
}

uint32 DeathKnight::RegisterRaiseDead(SpellHandlerRegistry& registry)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(GHOUL_GUARDIAN_AI))
    {
        (new CreatureAIFactory<GhoulGuardianAI>(GHOUL_GUARDIAN_AI))->RegisterSelf();
    }
    uint32 rows = 0;
    rows += RegisterScript<DummyEffectHook>(registry, RAISE_DEAD, &RaiseDeadDummy) ? 1 : 0;
    rows += RegisterScript<CheckCastHook>(registry, RAISE_DEAD, &RaiseDeadCheckCast) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, MASTER_OF_GHOULS, &MasterOfGhoulsRemove) ? 1 : 0;
    return rows;
}
