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

#include "spells/classes/warlock/demonology/Cremation.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Cremation's script spell: a script effect at the enemy that the talent's proc triggers.
    uint32 const CREMATION_REFRESH[] = { 89603 };

    /// Immolate, the spell the refresh is for.
    uint32 const IMMOLATE = 348;

    /// 89603: the script effect. The warlock's Immolate on the effect's target takes AuraHandle::Refresh (the whole
    /// duration again after the tick that is due, with the warlock's stats of now). Return(): the effect ends here.
    /// Nothing for another effect.
    SpellHandlerOutcome<void> CremationRefresh(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target)
        {
            SpellAuraHolder* holder = ctx.target->Auras().GetSpellAuraHolder(IMMOLATE, ctx.caster.GetObjectGuid());
            if (Warlock::CremationRefreshes(holder != NULL))
            {
                AuraHandle(*holder).Refresh();
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

bool Warlock::CremationRefreshes(bool holdsCastersImmolate)
{
    return holdsCastersImmolate;
}

uint32 Warlock::RegisterCremation(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DummyEffectHook>(registry, CREMATION_REFRESH, &CremationRefresh);
}
