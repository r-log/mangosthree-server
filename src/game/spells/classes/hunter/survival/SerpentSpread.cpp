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

#include "spells/classes/hunter/survival/SerpentSpread.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

namespace
{
    uint32 const MULTI_SHOT = 2643;
    uint32 const SERPENT_STING = 1978;
    uint32 const SPREAD_TALENT_RANK_1 = 87934;
    uint32 const SPREAD_TALENT_RANK_2 = 87935;
    uint32 const SPREAD_STING_6S = 88453;
    uint32 const SPREAD_STING_9S = 88466;

    SpellHandlerOutcome<void> SpreadFromMultiShot(AfterHitContext& ctx)
    {
        // the talent's effect is a dummy, not an aura: he holds the talent as a spell he knows
        uint32 const spread = ctx.caster.HasSpell(SPREAD_TALENT_RANK_2)   ? SPREAD_STING_9S
                              : ctx.caster.HasSpell(SPREAD_TALENT_RANK_1) ? SPREAD_STING_6S
                                                                          : 0;
        if (!spread || !ctx.target.IsAlive())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellAuraHolder* const own =
            ctx.target.Auras().GetSpellAuraHolder(SERPENT_STING, ctx.caster.GetObjectGuid());
        if (!own)
        {
            ctx.CastTriggered(ctx.target, spread);
        }
        else if (SpellEntry const* shortSting = sSpellStore.LookupEntry(spread))
        {
            AuraHandle sting(*own);
            int32 const raise = Hunter::SpreadRaise(sting.Duration(), GetSpellDuration(shortSting));
            if (raise > 0)
            {
                sting.Prolong(raise);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Every unit beside the aimed one is a Multi-Shot target with a cast of his own.
    SpellHandlerOutcome<void> SpreadStingTarget(SelectTargetsContext& ctx)
    {
        if (ctx.castTarget)
        {
            ctx.targets.clear();
            ctx.targets.push_back(ctx.castTarget);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Hunter::SpreadRaise(int32 left, int32 spreadMs)
{
    return left >= 0 && left < spreadMs ? spreadMs - left : 0;
}

uint32 Hunter::RegisterSerpentSpread(SpellHandlerRegistry& registry)
{
    return (RegisterScript<AfterHitHook>(registry, MULTI_SHOT, &SpreadFromMultiShot) ? 1 : 0) +
           (RegisterScript<SelectTargetsHook>(registry, SPREAD_STING_6S, &SpreadStingTarget) ? 1 : 0);
}
