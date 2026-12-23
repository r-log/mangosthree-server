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

#include "spells/classes/warrior/fury/IntimidatingShout.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/pipeline/Spell.h"

namespace
{
    /// The guid of the unit target of the caster's cast of Intimidating Shout under way; his own target when it is not
    /// under way (a context the cast does not hold).
    ObjectGuid CastTargetGuid(Unit const& caster)
    {
        Spell const* cast = caster.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (cast && cast->m_spellInfo && cast->m_spellInfo->ID == Warrior::INTIMIDATING_SHOUT)
        {
            return cast->m_targets.getUnitTargetGuid();
        }
        return caster.GetTargetGuid();
    }

    /// 5246, the second effect's target list (the third shares it): the cast's unit target leaves it, and the engine's
    /// cut to the spell's five targets then keeps five others.
    SpellHandlerOutcome<void> IntimidatingShoutTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_1)
        {
            Warrior::IntimidatingShoutDropCastTarget(ctx.targets, ctx.castTarget);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 5246, before each unit's hit: with the glyph, a unit other than the cast's target has the fear and the speed
    /// effects (the second and third, which share one list) taken off its hit and takes the cower, triggered.
    SpellHandlerOutcome<void> IntimidatingShoutHit(PreHitContext& ctx)
    {
        bool const isCastTarget = ctx.target.GetObjectGuid() == CastTargetGuid(ctx.caster);
        if (Warrior::IntimidatingShoutCowersInstead(ctx.caster.Auras().HasAura(Warrior::GLYPH_OF_INTIMIDATING_SHOUT), isCastTarget))
        {
            ctx.SkipEffect(EFFECT_INDEX_1);
            ctx.SkipEffect(EFFECT_INDEX_2);
            ctx.CastTriggered(ctx.target, Warrior::INTIMIDATING_SHOUT_COWER);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterIntimidatingShout(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<SelectTargetsHook>(registry, INTIMIDATING_SHOUT, &IntimidatingShoutTargets) ? 1 : 0;
    rows += RegisterScript<PreHitHook>(registry, INTIMIDATING_SHOUT, &IntimidatingShoutHit) ? 1 : 0;
    return rows;
}

void Warrior::IntimidatingShoutDropCastTarget(std::list<Unit*>& targets, Unit const* castTarget)
{
    if (castTarget)
    {
        targets.remove(const_cast<Unit*>(castTarget));
    }
}

bool Warrior::IntimidatingShoutCowersInstead(bool glyph, bool isCastTarget)
{
    return glyph && !isCastTarget;
}
