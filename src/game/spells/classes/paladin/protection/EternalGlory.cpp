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

#include "spells/classes/paladin/protection/EternalGlory.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/LaunchHook.h"

#include <ctime>

namespace
{
    /// The rank of Eternal Glory the paladin holds, the higher first; NULL when he holds neither. `rankId` is its id.
    SpellAuraHolder* TalentRank(Unit const& paladin, uint32& rankId)
    {
        for (uint32 rank : Paladin::ETERNAL_GLORY_RANKS)
        {
            if (SpellAuraHolder* holder = paladin.Auras().GetSpellAuraHolder(rank))
            {
                rankId = rank;
                return holder;
            }
        }
        return NULL;
    }

    /// Whether the refund spell is on its cooldown in the paladin's store now.
    bool RefundOnCooldown(Unit& paladin)
    {
        return paladin.Casting().GetSpellCooldownMgr().HasSpellCooldown(Paladin::ETERNAL_GLORY_REFUND,
            WorldClock::NowUnixMs());
    }

    /// The roll of one cast, asked only when the refund is off cooldown.
    bool RollLands(Unit& paladin, uint32 rankId, SpellAuraHolder& holder, bool onCooldown)
    {
        return !onCooldown && Combat::ProcChanceLands(paladin.GetObjectGuid(), rankId,
                                                      float(AuraHandle(holder).Amount(EFFECT_INDEX_0)));
    }
}

uint32 Paladin::RegisterEternalGlory(SpellHandlerRegistry& /*registry*/)
{
    return 0;
}

Paladin::EternalGloryEffect Paladin::EternalGloryOutcome(bool free, bool onCooldown, bool rollLands)
{
    if (onCooldown || !rollLands)
    {
        return EternalGloryEffect::NOTHING;
    }
    return free ? EternalGloryEffect::KEEPS_PURPOSE : EternalGloryEffect::REFUNDS_POWER;
}

bool Paladin::EternalGloryLaunch(LaunchContext& ctx)
{
    uint32 rankId = 0;
    SpellAuraHolder* talent = TalentRank(ctx.caster, rankId);
    if (!talent)
    {
        return false;
    }
    bool const free = ctx.caster.Auras().HasAura(DIVINE_PURPOSE_AURA);
    AuraHandle(*talent).ScriptWord(EFFECT_INDEX_0) = free ? 1 : 0;
    if (!free)
    {
        return false;
    }
    bool const onCooldown = RefundOnCooldown(ctx.caster);
    if (EternalGloryOutcome(true, onCooldown, RollLands(ctx.caster, rankId, *talent, onCooldown)) !=
        EternalGloryEffect::KEEPS_PURPOSE)
    {
        return false;
    }
    ctx.caster.Casting().GetSpellCooldownMgr().AddSpellCooldown(ETERNAL_GLORY_REFUND, 0,
                                                                WorldClock::NowUnixMs() +
                                                                int64(ETERNAL_GLORY_COOLDOWN_SECONDS) * IN_MILLISECONDS);
    return true;
}

void Paladin::EternalGloryAfterCast(AfterCastContext& ctx)
{
    uint32 rankId = 0;
    SpellAuraHolder* talent = TalentRank(ctx.caster, rankId);
    if (!talent)
    {
        return;
    }
    int32& word = AuraHandle(*talent).ScriptWord(EFFECT_INDEX_0);
    bool const free = word != 0;
    word = 0;
    uint32 const spent = ctx.UsedHolyPower();
    if (free || spent == 0)
    {
        return;
    }
    bool const onCooldown = RefundOnCooldown(ctx.caster);
    if (EternalGloryOutcome(false, onCooldown, RollLands(ctx.caster, rankId, *talent, onCooldown)) ==
        EternalGloryEffect::REFUNDS_POWER)
    {
        int32 const basePoints[MAX_EFFECT_INDEX] = { int32(spent), 0, 0 };
        ctx.CastTriggered(ctx.caster, ETERNAL_GLORY_REFUND, basePoints);
    }
}
