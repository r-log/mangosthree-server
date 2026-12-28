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

#include "spells/classes/druid/pets/FungalGrowth.h"
#include "ai/CreatureAI.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "maps/Map.h"
#include "spells/SpellScriptQueries.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/PetDeathHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <list>

namespace
{
    /// Fungal Growth, the talent's two ranks.
    uint32 const TALENT_RANK_1 = 78788;
    uint32 const TALENT_RANK_2 = 78789;

    /// The summons of the two ranks' growths.
    uint32 const SUMMON_RANK_1 = 81291;
    uint32 const SUMMON_RANK_2 = 81283;

    /// The growths' creatures, and the auras they wear, which pulse the slows.
    uint32 const CREATURE_RANK_1 = 43497;
    uint32 const CREATURE_RANK_2 = 43484;
    uint32 const AURA_RANK_1 = 81289;
    uint32 const AURA_RANK_2 = 81282;

    /// The slows, -25% and -50%.
    uint32 const SLOW_RANK_1 = 81288;
    uint32 const SLOW_RANK_2 = 81281;

    /// Force of Nature, whose treants leave a growth where they die.
    uint32 const FORCE_OF_NATURE = 33831;

    /// The name the growth's creature AI is registered under.
    char const* const GROWTH_AI = "FungalGrowthAI";

    /// A growth. On its first update it takes its druid (its summoner) as its owner, his level and faction, and wears
    /// the aura that slows. It goes when its life, the duration of its summon, has run out (the engine's own timer
    /// stands still in combat), or when its druid is no longer on its map. It attacks nothing and moves nowhere.
    class FungalGrowthAI : public CreatureAI
    {
        public:
            explicit FungalGrowthAI(Creature* growth) : CreatureAI(growth), m_lifeMs(0), m_started(false),
                m_standing(false) {}

            void Reset() override {}

            void UpdateAI(uint32 const diff) override
            {
                if (!m_started)
                {
                    Start();
                }
                if (!m_standing)
                {
                    return;
                }
                m_lifeMs -= int32(diff);
                if (!Owner() || m_lifeMs <= 0)
                {
                    m_standing = false;
                    m_creature->ForcedDespawn();
                }
            }

            void AttackStart(Unit* /*who*/) override {}
            void AttackedBy(Unit* /*attacker*/) override {}
            void MoveInLineOfSight(Unit* /*who*/) override {}
            void EnterCombat(Unit* /*enemy*/) override {}
            void EnterEvadeMode() override {}

            /// PERMIT_BASE_SPECIAL for the growths' creatures, PERMIT_BASE_NO for any other.
            static int Permissible(Creature const* creature)
            {
                return Druid::GrowthAura(creature->GetEntry()) ? PERMIT_BASE_SPECIAL : PERMIT_BASE_NO;
            }

        private:
            /// The druid who summoned it, when he is in the world on its map; NULL otherwise.
            Unit* Owner() const
            {
                Map* map = m_creature->FindMap();
                Unit* owner = map ? map->GetUnit(m_creature->GetSummonerGuid()) : NULL;
                return owner && owner->IsInWorld() ? owner : NULL;
            }

            /// The start, once the summon has set the spell that created it: a creature no summon of a growth made, or
            /// whose druid is gone, does nothing.
            void Start()
            {
                m_started = true;
                Unit* owner = Owner();
                uint32 const summon = m_creature->GetUInt32Value(UNIT_CREATED_BY_SPELL);
                SpellEntry const* spell = sSpellStore.LookupEntry(summon);
                if (!owner || !spell || (summon != SUMMON_RANK_1 && summon != SUMMON_RANK_2))
                {
                    return;
                }
                m_standing = true;
                m_creature->SetOwnerGuid(owner->GetObjectGuid());
                m_creature->SetLevel(owner->getLevel());
                m_creature->setFaction(owner->getFaction());
                m_lifeMs = GetSpellDuration(spell);
                m_creature->CastSpell(m_creature, Druid::GrowthAura(m_creature->GetEntry()), true);
            }

            int32 m_lifeMs;     ///< the milliseconds the growth has left
            bool m_started;     ///< the first update has run
            bool m_standing;    ///< a summon of a growth made it and it has not gone
    };

    /// 81281 and 81288: the enemies beyond the yards of the text go from the area of the data. The ground is the
    /// druid's doing, though a creature casts the slow: a slow on a unit flagged for PvP flags him.
    SpellHandlerOutcome<void> GrowthReach(SelectTargetsContext& ctx)
    {
        Unit const& growth = ctx.caster;
        ctx.targets.remove_if([&growth](Unit const* enemy)
        {
            return !growth.Where().WithinDist(enemy->Where(), Druid::GROWTH_YARDS);
        });
        for (Unit const* enemy : ctx.targets)
        {
            Spells::FlagForPvPAttack(growth, *enemy);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 33831: a treant that dies leaves a growth at its place, which its druid casts. A treant whose time runs out or
    /// that is dismissed has not died.
    SpellHandlerOutcome<void> TreantDied(PetDeathContext& ctx)
    {
        uint32 const growth = ctx.owner ? Druid::FungalGrowthOf(*ctx.owner) : 0;
        if (growth)
        {
            ctx.CastTriggeredAt(ctx.pet.Where().X(), ctx.pet.Where().Y(), ctx.pet.Where().Z(), growth);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::FungalGrowthOf(Unit const& druid)
{
    if (druid.Auras().HasAura(TALENT_RANK_2))
    {
        return SUMMON_RANK_2;
    }
    return druid.Auras().HasAura(TALENT_RANK_1) ? SUMMON_RANK_1 : 0;
}

uint32 Druid::GrowthAura(uint32 creatureEntry)
{
    switch (creatureEntry)
    {
        case CREATURE_RANK_1:
            return AURA_RANK_1;
        case CREATURE_RANK_2:
            return AURA_RANK_2;
        default:
            return 0;
    }
}

uint32 Druid::RegisterFungalGrowth(SpellHandlerRegistry& registry)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(GROWTH_AI))
    {
        (new CreatureAIFactory<FungalGrowthAI>(GROWTH_AI))->RegisterSelf();
    }

    uint32 rows = RegisterScript<SelectTargetsHook>(registry, SLOW_RANK_1, &GrowthReach) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, SLOW_RANK_2, &GrowthReach) ? 1 : 0;
    rows += RegisterScript<PetDeathHook>(registry, FORCE_OF_NATURE, &TreantDied) ? 1 : 0;
    return rows;
}
