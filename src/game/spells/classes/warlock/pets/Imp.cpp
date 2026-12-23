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

#include "spells/classes/warlock/pets/Imp.h"
#include "spells/classes/warlock/destruction/BurningEmbers.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Firebolt, the Imp's Basic Attack.
    uint32 const FIREBOLT[] = { 3110 };

    /// 3110: a hit of the Imp's Firebolt landed. Nothing for a heal, for a hit that dealt nothing (absorbed in full), for a
    /// dead target, and for an Imp with no owner, an owner that is gone or an owner without Burning Embers (the Imp of a
    /// creature, a warlock who lacks the talent). Otherwise the Imp's owner casts the ember at the target himself,
    /// triggered, with the tick Warlock::EmberTickAfterHit reckons from the hit and the talent's own values (its first
    /// effect's percent, its second effect's flat cap): the ember's caster is the warlock, as a hit of his Soul Fire's
    /// makes it. A tick that is nothing casts nothing. The cast takes no range or line of sight: it is triggered, and
    /// the ember's range is the whole map.
    SpellHandlerOutcome<void> FireboltLanded(AfterHitContext& ctx)
    {
        if (ctx.heal || ctx.amount == 0 || !ctx.target.IsAlive())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit* owner = ctx.caster.GetOwner();
        if (!owner || !owner->IsAlive())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 rank = 0;
        SpellAuraHolder* talent = Warlock::BurningEmbersTalentOf(*owner, rank);
        if (!talent)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        AuraHandle const aura(*talent);
        int32 const percent = aura.Amount(EFFECT_INDEX_0);
        if (percent <= 0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const tick = Warlock::EmberTickAfterHit(*owner, ctx.target, ctx.amount, rank, percent, aura.Amount(EFFECT_INDEX_1));
        if (tick > 0)
        {
            owner->CastCustomSpell(&ctx.target, Warlock::BurningEmberSpell(), &tick, NULL, NULL, true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterImp(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AfterHitHook>(registry, FIREBOLT, &FireboltLanded);
}
