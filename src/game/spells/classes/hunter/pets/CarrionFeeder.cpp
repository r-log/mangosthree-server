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

#include "spells/classes/hunter/pets/CarrionFeeder.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

#include <list>

namespace
{
    constexpr uint32 CARRION_FEEDER = 54044;
    constexpr uint32 CARRION_FEEDER_CHANNEL = 54045;

    /// A dead unit within `range` of the eater whose creature type is in `typeMask`.
    class EdibleCorpseCheck
    {
        public:
            EdibleCorpseCheck(Unit const& eater, float range, uint32 typeMask)
                : m_eater(eater), m_range(range), m_typeMask(typeMask) {}
            WorldObject const& GetFocusObject() const { return m_eater; }
            bool operator()(Unit* unit)
            {
                return !unit->IsAlive() && (unit->GetCreatureTypeMask() & m_typeMask) != 0 &&
                       InReach(m_eater, *unit, m_range);
            }

        private:
            Unit const& m_eater;
            float m_range;
            uint32 m_typeMask;
    };

    /// 54044: refused with no edible corpse in reach.
    SpellHandlerOutcome<SpellCastResult> NeedsACorpse(CheckCastContext& ctx)
    {
        SpellRangeEntry const* range = sSpellRangeStore.LookupEntry(ctx.spell.RangeIndex);
        float const reach = range ? range->RangeMax_0 : 0.0f;
        std::list<Unit*> corpses;
        EdibleCorpseCheck check(ctx.caster, reach, ctx.spell.GetTargetCreatureType());
        MaNGOS::UnitListSearcher<EdibleCorpseCheck> searcher(corpses, check);
        Cell::VisitAllObjects(&ctx.caster, searcher, reach);
        if (corpses.empty())
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_NO_EDIBLE_CORPSES);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// 54044's dummy: the pet starts the channel on itself, not triggered, as Cannibalize does.
    SpellHandlerOutcome<void> Eat(DummyEffectContext& ctx)
    {
        ctx.caster.CastSpell(&ctx.caster, CARRION_FEEDER_CHANNEL, false);
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Hunter::RegisterCarrionFeeder(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckCastHook>(registry, CARRION_FEEDER, &NeedsACorpse) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, CARRION_FEEDER, &Eat) ? 1 : 0;
    return rows;
}
