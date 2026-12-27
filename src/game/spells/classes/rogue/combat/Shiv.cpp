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

#include "spells/classes/rogue/combat/Shiv.h"

#include "combat/WeaponPoison.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "spells/pipeline/Spell.h"

namespace
{
    /// 5938's dummy effect. 5938 is Shiv's one roll: it can be dodged or parried and then comes not here, and what it
    /// casts, the poison and the strike, rolls no avoidance again (Spells::FollowsItsTrigger names the strike).
    SpellHandlerOutcome<void> StrikeWithTheOffHand(DummyEffectContext& ctx)
    {
        if (ctx.target)
        {
            Combat::CastWeaponPoison(ctx.caster, *ctx.target, OFF_ATTACK);
            ctx.CastTriggered(*ctx.target, Rogue::SHIV_STRIKE);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// Instant and Wound Poison: what Shiv brings cannot be a critical strike.
    SpellHandlerOutcome<void> NoCritFromShiv(CritChanceContext& ctx)
    {
        if (Rogue::ShivCasts(ctx.caster))
        {
            ctx.critChance = 0.0f;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Rogue::ShivCasts(Unit const& caster)
{
    // an untriggered cast stands in the generic slot while its hits land
    Spell const* cast = caster.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
    return cast && cast->m_spellInfo->ID == Rogue::SHIV && cast->getState() != SPELL_STATE_FINISHED;
}

uint32 Rogue::RegisterShiv(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DummyEffectHook>(registry, Rogue::SHIV, &StrikeWithTheOffHand) ? 1 : 0;
    rows += RegisterScript<CritChanceHook>(registry, Rogue::INSTANT_POISON, &NoCritFromShiv) ? 1 : 0;
    rows += RegisterScript<CritChanceHook>(registry, Rogue::WOUND_POISON, &NoCritFromShiv) ? 1 : 0;
    return rows;
}
