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

#include "spells/classes/druid/restoration/Swiftmend.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/classes/ClassScripts.h"
#include "spells/classes/druid/restoration/Efflorescence.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <list>

namespace
{
    uint32 const SWIFTMEND = 18562;
    uint32 const GLYPH_OF_SWIFTMEND = 54824;
    uint32 const REJUVENATION = 774;
    /// Two more spells named Rejuvenation, of its class mask, so they give the target Swiftmend's aura state too.
    uint32 const REJUVENATION_70691 = 70691;
    uint32 const REJUVENATION_90801 = 90801;
    uint32 const REGROWTH = 8936;
    uint32 const EFFLORESCENCE_RANK_1 = 34151;
    uint32 const EFFLORESCENCE_RANK_2 = 81274;
    uint32 const EFFLORESCENCE_RANK_3 = 81275;
    /// Efflorescence's circle: effect 0 is the ground area, effect 1 the dummy aura that ticks each second.
    uint32 const EFFLORESCENCE_CIRCLE = 81262;
    /// The tier 12 four piece bonus of the restoration set, and the second heal it gives.
    uint32 const RESTORATION_T12_4P = 99015;
    uint32 const FIREBLOOM = 99017;

    /// Takes off `target` the Rejuvenation or Regrowth with the least time left, of any caster; of two with the same
    /// time left, `caster`'s own. Only that caster's aura goes.
    void UseUpHealOverTime(Unit& caster, Unit& target)
    {
        uint32 spell = 0;
        ObjectGuid owner;
        int32 left = 0;
        for (uint32 id : { REJUVENATION, REJUVENATION_70691, REJUVENATION_90801, REGROWTH })
        {
            UnitAuras::SpellAuraHolderBounds const bounds = target.Auras().GetSpellAuraHolderBounds(id);
            for (UnitAuras::SpellAuraHolderMap::iterator i = bounds.first; i != bounds.second; ++i)
            {
                AuraHandle const holder(*i->second);
                int32 const duration = holder.Duration();
                ObjectGuid const by = holder.CasterGuid();
                if (!spell || duration < left || (duration == left && by == caster.GetObjectGuid()))
                {
                    spell = id;
                    owner = by;
                    left = duration;
                }
            }
        }
        if (spell)
        {
            target.Auras().RemoveAurasByCasterSpell(spell, owner);
        }
    }

    /// Swiftmend, once it has healed: the heal over time it uses up, then what works from the whole heal.
    SpellHandlerOutcome<void> SwiftmendHealed(AfterHitContext& ctx)
    {
        if (!ctx.heal)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (!ctx.caster.Auras().HasAura(GLYPH_OF_SWIFTMEND))
        {
            UseUpHealOverTime(ctx.caster, ctx.target);
        }
        uint32 const whole = ctx.amount + ctx.absorbed;
        int32 const percent = Druid::HeldRankAmount(ctx.caster,
            { EFFLORESCENCE_RANK_3, EFFLORESCENCE_RANK_2, EFFLORESCENCE_RANK_1 }, EFFECT_INDEX_0);
        if (percent > 0)
        {
            int32 const points[MAX_EFFECT_INDEX] = { 0, Druid::EfflorescencePulse(whole, percent), 0 };
            // one circle of his: with a second lying, the ticks would read the older one's point
            ctx.caster.Casting().RemoveDynObject(EFFLORESCENCE_CIRCLE);
            ctx.CastTriggered(ctx.target, EFFLORESCENCE_CIRCLE, points);
        }
        if (ctx.caster.Auras().HasAura(RESTORATION_T12_4P))
        {
            int32 const points[MAX_EFFECT_INDEX] = { int32(whole), 0, 0 };
            ctx.CastTriggered(ctx.target, FIREBLOOM, points);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The second heal's one target: the most hurt other group member near the Swiftmend's target. Nobody at full
    /// health is healed.
    SpellHandlerOutcome<void> FirebloomTarget(SelectTargetsContext& ctx)
    {
        if (ctx.targetMode != TARGET_ALL_FRIENDLY_UNITS_IN_AREA || !ctx.castTarget)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit* const first = ctx.castTarget;
        ctx.GroupByHealthNear(*first, 2);
        ctx.targets.remove_if([first](Unit const* unit)
        {
            return unit == first || unit->GetHealth() >= unit->GetMaxHealth();
        });
        if (ctx.targets.size() > 1)
        {
            ctx.targets.resize(1);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Druid::RegisterSwiftmend(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AfterHitHook>(registry, SWIFTMEND, &SwiftmendHealed) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, FIREBLOOM, &FirebloomTarget) ? 1 : 0;
    return rows;
}
