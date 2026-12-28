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

#include "spells/classes/druid/restoration/Nourish.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const NOURISH = 50464;
    uint32 const IDOL_BONUS = 60137;
    /// The percent for holding any of the heals, from Nourish's text; no effect holds it.
    float const HOT_PERCENT = 20.0f;

    uint32 const REJUVENATION = 774;
    uint32 const JUMPED_REJUVENATION = 70691;       ///< the tier 10 set's jump
    uint32 const REGROWTH = 8936;
    uint32 const LIFEBLOOM = 33763;
    uint32 const TREE_LIFEBLOOM = 94447;
    uint32 const WILD_GROWTH = 48438;

    SpellHandlerOutcome<void> NourishDone(DamageDoneContext& ctx)
    {
        ctx.doneTotalMod *= Druid::NourishMultiplier(Druid::OwnHots(ctx.victim, ctx.caster.GetObjectGuid()),
                                                     Druid::HeldRankAmount(ctx.caster, { IDOL_BONUS }, EFFECT_INDEX_0));
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::OwnHots(Unit const& target, ObjectGuid druid)
{
    auto const holds = [&target, druid](uint32 spellId)
    {
        return target.Auras().GetSpellAuraHolder(spellId, druid) != NULL;
    };
    return uint32(holds(REJUVENATION) || holds(JUMPED_REJUVENATION)) + uint32(holds(REGROWTH)) +
           uint32(holds(LIFEBLOOM) || holds(TREE_LIFEBLOOM)) + uint32(holds(WILD_GROWTH));
}

float Druid::NourishMultiplier(uint32 hots, int32 idolPercent)
{
    if (!hots)
    {
        return 1.0f;
    }
    return (100.0f + HOT_PERCENT) / 100.0f * (100.0f + float(idolPercent) * float(hots)) / 100.0f;
}

uint32 Druid::RegisterNourish(SpellHandlerRegistry& registry)
{
    return RegisterScript<DamageDoneHook>(registry, NOURISH, &NourishDone) ? 1 : 0;
}
