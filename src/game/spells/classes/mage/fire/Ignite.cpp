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

#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/fire/FireShared.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellModMgr.h"
#include "spells/SpellScriptQueries.h"
#include "combat/SpellBonus.h"
#include "combat/ThreatManager.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "Log/Log.h"
#include "Utilities/Util.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <iterator>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The Fire hits that do not ignite: Molten Armor's hit, Living Bomb's explosion, Flame Orb's hits, Fire Power's
    /// explosion and the Frostfire Orb's hits of both ranks.
    uint32 const NOT_IGNITING[] = { 34913, 44461, 82739, 83619, 84721, 95969 };

    /// The ticks Ignite (12654) deals: its duration over its periodic effect's period; 0 when the spell store has no
    /// 12654 or its effect no period.
    uint32 IgniteTicks()
    {
        SpellEntry const* ignite = sSpellStore.LookupEntry(IGNITE_DOT);
        SpellEffectEntry const* effect = ignite ? ignite->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        int32 const duration = GetSpellDuration(ignite);
        if (!effect || !effect->EffectAuraPeriod || duration <= 0)
        {
            return 0;
        }
        return uint32(duration) / effect->EffectAuraPeriod;
    }

    /// 11119, 11120, 12846: Ignite: a critical strike of one of the mage's direct Fire spells puts the aura's percent of
    /// its damage on the victim as Ignite (12654), two ticks over its duration; the caster's Ignite it replaces rolls
    /// what it had left into it. The hit of Molten Armor (34913), the explosion of Living Bomb (44461), Flame Orb's
    /// hits (82739), Fire Power's explosion (83619) and the Frostfire Orb's hits (95969, 84721) do not ignite. A share
    /// below one point per tick banks nothing, so a running Ignite is left as it is.
    /// Two crits that land in the same server update both feed the Ignite: each is rolled into the running one by the
    /// engine's rollover, which reads the Ignite live, so the second share is added to what the first left. Retail
    /// 4.3.4 lost the earlier share of such a pair because of its delayed roll processing (Ghostcrawler,
    /// Blizzard, "Beta Class Balance Analysis", 2012-06-26: the Wowhead blue tracker's copy of the thread, reply #787);
    /// that is an artifact and is not copied: the numbers and the roll rule of 4.3.4 are kept, and both shares count.
    ProcOutcome IgniteProc(OnProcContext& ctx)
    {
        if (!Mage::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        if (!(ctx.procEx & PROC_EX_CRITICAL_HIT))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (ctx.procSpell &&
            std::find(std::begin(NOT_IGNITING), std::end(NOT_IGNITING), ctx.procSpell->ID) != std::end(NOT_IGNITING))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (!ctx.victim || !ctx.victim->IsAlive() || ctx.triggerAmount <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }

        // the hit before the victim's damage-taken effects, which each tick takes again: divided by the multiplier
        // the hit took, or for an event that carries none by the one of the DoT that ticks (the Ignite row's own); the
        // flat taken bonus stays in
        SpellEntry const* igniteDot = sSpellStore.LookupEntry(IGNITE_DOT);
        float const now = igniteDot ? Spells::DamageTakenMultiplier(*ctx.victim, ctx.caster, *igniteDot) : 1.0f;
        float const taken = Mage::IgniteHitMultiplier(ctx.takenInHit, now);
        int32 const tick = Combat::DotShareTick(float(Mage::ShareBase(ctx.damage, taken)), uint32(ctx.triggerAmount), IgniteTicks());
        if (tick <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { tick, 0, 0 };
        return ProcOutcome::Return(Mage::CastProcSpell(ctx, *ctx.victim, IGNITE_DOT, basePoints));
    }

    uint32 const IGNITE[] = { 11119, 11120, 12846 };
}

float Mage::IgniteHitMultiplier(float takenInHit, float now)
{
    return takenInHit > 0.0f ? takenInHit : now;
}

uint32 Mage::ShareBase(uint32 dealt, float multiplier)
{
    if (multiplier <= 0.0f)
    {
        return dealt;
    }
    return uint32(float(dealt) / multiplier + 0.5f);
}

namespace Mage
{
    uint32 RegisterIgnite(SpellHandlerRegistry& registry)
    {
        return RegisterRanks<OnProcHook>(registry, IGNITE, &IgniteProc);
    }
}
