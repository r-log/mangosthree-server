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

#include "spells/classes/rogue/combat/RevealingStrike.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const EVISCERATE = 2098;
    uint32 const DEADLY_THROW = 26679;
    uint32 const ENVENOM = 32645;

    /// A direct hit asks at the hit (a thrown one as it leaves the hand); a bleed asks once, as it is put on, so its
    /// ticks keep the bonus.
    SpellHandlerOutcome<void> RevealedDamage(DamageDoneContext& ctx)
    {
        ctx.doneTotalMod *= (100 + Rogue::RevealedPercent(ctx.caster, ctx.victim)) / 100.0f;
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The longest a stun holds a player who is stunned by a player (GetDiminishingReturnsLimitDuration).
    int32 const STUN_LIMIT_MS = 8000;

    /// Kidney Shot and Expose Armor do no damage: their time is what grows. Diminishing returns are already in it, and
    /// the limit of a stun between players holds for the longer one too.
    SpellHandlerOutcome<void> RevealedDuration(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.caster && !ctx.target.IsLoading())
        {
            int32 const percent = Rogue::RevealedPercent(*ctx.caster, ctx.target);
            bool const limited = ctx.spell.ID == Rogue::KIDNEY_SHOT && ctx.target.GetTypeId() == TYPEID_PLAYER;
            ctx.aura.Lengthen(Rogue::RevealedExtraMs(ctx.aura.MaxDuration(), percent, limited ? STUN_LIMIT_MS : 0));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The one charge goes to the caster's finisher alone. The mark is on the target, so the event's other unit is the
    /// attacker. The engine takes the charge after the finisher's damage and duration are made.
    SpellHandlerOutcome<bool> RevealedCharge(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && Rogue::IsRevealedFinisher(ctx.procSpell->ID) &&
                                                 ctx.victim && ctx.victim->GetObjectGuid() == ctx.aura.CasterGuid());
    }
}

bool Rogue::IsRevealedFinisher(uint32 spellId)
{
    switch (spellId)
    {
        case KIDNEY_SHOT:
        case RUPTURE:
        case EVISCERATE:
        case EXPOSE_ARMOR:
        case DEADLY_THROW:
        case ENVENOM:
            return true;
        default:
            return false;
    }
}

int32 Rogue::RevealedPercent(Unit const& rogue, Unit const& target)
{
    SpellAuraHolder* mark = target.Auras().GetSpellAuraHolder(REVEALING_STRIKE, rogue.GetObjectGuid());
    return mark ? AuraHandle(*mark).Amount(EFFECT_INDEX_2) : 0;
}

int32 Rogue::RevealedExtraMs(int32 whole, int32 percent, int32 limit)
{
    int32 const extra = whole * percent / 100;
    return limit > 0 ? std::max(0, std::min(extra, limit - whole)) : extra;
}

uint32 Rogue::RegisterRevealingStrike(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 spell : { RUPTURE, EVISCERATE, DEADLY_THROW, ENVENOM })
    {
        rows += RegisterScript<DamageDoneHook>(registry, spell, &RevealedDamage) ? 1 : 0;
    }
    rows += RegisterScript<AuraApplyHook>(registry, KIDNEY_SHOT, &RevealedDuration) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, EXPOSE_ARMOR, &RevealedDuration) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, REVEALING_STRIKE, &RevealedCharge) ? 1 : 0;
    return rows;
}
