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

#include "spells/classes/druid/pets/WildMushroom.h"
#include "spells/classes/druid/pets/FungalGrowth.h"
#include "ai/CreatureAI.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "maps/Map.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <list>
#include <vector>

namespace
{
    /// The summon: effect 0 makes creature 47649 and its value, 3, is the most that stand; effect 1 holds the
    /// mushroom's health and effect 2 the seconds after which it goes invisible.
    uint32 const WILD_MUSHROOM = 88747;
    uint32 const MUSHROOM_CREATURE = 47649;

    /// Wild Mushroom: Detonate, a dummy on the druid.
    uint32 const DETONATE = 88751;

    /// The blast of one mushroom: Nature damage to the enemies around the point it is cast at.
    uint32 const DETONATION_DAMAGE = 78777;

    /// What a detonated mushroom casts on itself: its explosion, and the suicide (51744) 1.5 s later.
    uint32 const DETONATE_SUICIDE = 92853;

    /// The milliseconds a detonated mushroom stays for its explosion: the duration of 92853.
    uint32 const EXPLOSION_MS = 1500;

    /// The yards from the druid his mushrooms are searched in for the limit; one farther off is not counted. Detonate
    /// reaches only those within its own spell's range.
    float const SEARCH_RANGE = 100.0f;

    /// The name the mushroom's creature AI is registered under.
    char const* const MUSHROOM_AI = "WildMushroomAI";

    /// The mushrooms of `druid` that stand: alive, summoned by him and not detonated, the oldest first.
    std::vector<Creature*> StandingMushrooms(Unit& druid)
    {
        std::vector<Creature*> standing;
        if (!druid.IsInWorld())
        {
            return standing;
        }
        std::list<Creature*> found;
        MaNGOS::AllCreaturesOfEntryInRangeCheck check(&druid, MUSHROOM_CREATURE, SEARCH_RANGE);
        MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
        Cell::VisitAllObjects(&druid, searcher, SEARCH_RANGE);
        for (Creature* mushroom : found)
        {
            if (mushroom->IsAlive() && mushroom->GetSummonerGuid() == druid.GetObjectGuid() &&
                !mushroom->Auras().HasAura(DETONATE_SUICIDE))
            {
                standing.push_back(mushroom);
            }
        }
        std::sort(standing.begin(), standing.end(), [](Creature const* left, Creature const* right)
        {
            return left->GetGUIDLow() < right->GetGUIDLow();
        });
        return standing;
    }

    /// A mushroom. On its first update it takes its druid (its summoner) as its owner, his level and faction, and the
    /// health of 88747. It goes invisible after the seconds of 88747, to all but its owner and his party or raid (and
    /// game masters): an enemy next to it does not find it. Creatures leave it alone (UNIT_FLAG_PASSIVE on a player's unit: the
    /// relocation worker). It goes when its life, the duration of 88747, has run out, which combat does not hold up,
    /// or when its druid died or is no longer on its map (he logged out or left it). It attacks nothing, moves nowhere
    /// and evades nothing.
    class WildMushroomAI : public CreatureAI
    {
        public:
            explicit WildMushroomAI(Creature* mushroom) : CreatureAI(mushroom), m_lifeMs(0), m_hideMs(0),
                m_started(false), m_standing(false), m_hidden(false) {}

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
                m_hideMs -= int32(diff);
                Unit const* owner = Owner();
                if (!owner || !owner->IsAlive() || m_lifeMs <= 0)
                {
                    m_standing = false;
                    m_creature->ForcedDespawn();
                    return;
                }
                if (!m_hidden && m_hideMs <= 0 && !m_creature->Auras().HasAura(DETONATE_SUICIDE))
                {
                    m_hidden = true;
                    m_creature->SetVisibility(VISIBILITY_OWNER_GROUP);
                }
            }

            void AttackStart(Unit* /*who*/) override {}
            void AttackedBy(Unit* /*attacker*/) override {}
            void MoveInLineOfSight(Unit* /*who*/) override {}
            void EnterCombat(Unit* /*enemy*/) override {}
            void EnterEvadeMode() override {}

            /// PERMIT_BASE_SPECIAL for the mushroom's creature, PERMIT_BASE_NO for any other.
            static int Permissible(Creature const* creature)
            {
                return creature->GetEntry() == MUSHROOM_CREATURE ? PERMIT_BASE_SPECIAL : PERMIT_BASE_NO;
            }

        private:
            /// The druid who summoned it, when he is in the world on its map; NULL otherwise.
            Unit* Owner() const
            {
                Map* map = m_creature->FindMap();
                Unit* owner = map ? map->GetUnit(m_creature->GetSummonerGuid()) : NULL;
                return owner && owner->IsInWorld() ? owner : NULL;
            }

            /// The start, once the summon has set the spell that created it: a mushroom no cast of 88747 made, or
            /// whose druid is gone, does nothing.
            void Start()
            {
                m_started = true;
                Unit* owner = Owner();
                SpellEntry const* spell = sSpellStore.LookupEntry(WILD_MUSHROOM);
                if (!owner || !spell || m_creature->GetUInt32Value(UNIT_CREATED_BY_SPELL) != WILD_MUSHROOM)
                {
                    return;
                }
                m_standing = true;
                m_creature->SetOwnerGuid(owner->GetObjectGuid());
                m_creature->SetLevel(owner->getLevel());
                m_creature->setFaction(owner->getFaction());
                int32 const health = owner->Combat().CalculateSpellDamage(m_creature, spell, EFFECT_INDEX_1);
                m_creature->SetCreateHealth(health);
                m_creature->SetMaxHealth(health);
                m_creature->SetHealth(health);
                m_hideMs = owner->Combat().CalculateSpellDamage(m_creature, spell, EFFECT_INDEX_2) * IN_MILLISECONDS;
                m_lifeMs = GetSpellDuration(spell);
            }

            int32 m_lifeMs;     ///< the milliseconds the mushroom has left
            int32 m_hideMs;     ///< the milliseconds until it goes invisible
            bool m_started;     ///< the first update has run
            bool m_standing;    ///< a cast of 88747 made it and it has not gone
            bool m_hidden;      ///< it went invisible
    };

    /// 88747 effect 0: its value is the most mushrooms that stand, which the engine would read as the number to
    /// summon: one cast makes one.
    SpellHandlerOutcome<void> WildMushroomCount(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value = 1;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The oldest of the druid's mushrooms go until no more stand than the value of 88747's effect 0; answers those
    /// that still stand, the oldest first.
    std::vector<Creature*> LimitMushrooms(Unit& druid)
    {
        std::vector<Creature*> const standing = StandingMushrooms(druid);
        SpellEntry const* summon = sSpellStore.LookupEntry(WILD_MUSHROOM);
        if (!summon)
        {
            return standing;
        }
        std::vector<Druid::Mushroom> mushrooms;
        for (Creature* mushroom : standing)
        {
            mushrooms.push_back(Druid::Mushroom{ mushroom->GetObjectGuid(), false });
        }
        int32 const most = druid.Combat().CalculateSpellDamage(&druid, summon, EFFECT_INDEX_0);
        std::vector<ObjectGuid> const over = Druid::MushroomsOver(mushrooms, uint32(std::max(most, 0)));
        std::vector<Creature*> kept;
        for (Creature* mushroom : standing)
        {
            if (std::find(over.begin(), over.end(), mushroom->GetObjectGuid()) != over.end())
            {
                mushroom->ForcedDespawn();
            }
            else
            {
                kept.push_back(mushroom);
            }
        }
        return kept;
    }

    /// 88747, once its mushroom stands: the limit.
    SpellHandlerOutcome<void> WildMushroomLimit(AfterCastContext& ctx)
    {
        LimitMushrooms(ctx.caster);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 88751: the limit first (mushrooms planted out of one another's search may be more), then the druid casts the
    /// blast (78777) at each standing mushroom within the range of 88751, so that his spell power, hit and critical
    /// chance count; with Fungal Growth a growth is left at its place; the mushroom is seen again for its explosion
    /// (92853) and goes. One out of range stays. A growth's summon has a cooldown of 60 s, which holds back no other
    /// mushroom's.
    SpellHandlerOutcome<void> WildMushroomDetonate(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        float const reach = GetSpellMaxRange(sSpellRangeStore.LookupEntry(ctx.spell.RangeIndex));
        uint32 const growth = Druid::FungalGrowthOf(ctx.caster);
        for (Creature* mushroom : LimitMushrooms(ctx.caster))
        {
            if (!ctx.caster.Where().WithinDist(mushroom->Where(), reach))
            {
                continue;
            }
            ctx.CastTriggeredFromAt(ctx.caster, mushroom->Where().X(), mushroom->Where().Y(), mushroom->Where().Z(),
                                    DETONATION_DAMAGE);
            if (growth)
            {
                ctx.CastTriggeredAtKeepingCooldowns(mushroom->Where().X(), mushroom->Where().Y(),
                                                    mushroom->Where().Z(), growth);
            }
            mushroom->SetVisibility(VISIBILITY_ON);
            mushroom->CastSpell(mushroom, DETONATE_SUICIDE, true);
            mushroom->ForcedDespawn(EXPLOSION_MS);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

std::vector<ObjectGuid> Druid::MushroomsOver(std::vector<Mushroom> const& standing, uint32 most)
{
    std::vector<ObjectGuid> over;
    for (Mushroom const& mushroom : standing)
    {
        if (!mushroom.spent)
        {
            over.push_back(mushroom.guid);
        }
    }
    std::sort(over.begin(), over.end(), [](ObjectGuid const& left, ObjectGuid const& right)
    {
        return left.GetCounter() < right.GetCounter();
    });
    over.resize(over.size() > most ? over.size() - most : 0);
    return over;
}

uint32 Druid::RegisterWildMushroom(SpellHandlerRegistry& registry)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(MUSHROOM_AI))
    {
        (new CreatureAIFactory<WildMushroomAI>(MUSHROOM_AI))->RegisterSelf();
    }

    uint32 rows = RegisterScript<EffectValueHook>(registry, WILD_MUSHROOM, &WildMushroomCount) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, WILD_MUSHROOM, &WildMushroomLimit) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, DETONATE, &WildMushroomDetonate) ? 1 : 0;
    return rows;
}
