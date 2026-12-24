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

#include "spells/classes/paladin/protection/RighteousDefense.h"
#include "entities/unit/Unit.h"
#include "data/dbc/SharedDefines.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "Utilities/Util.h"

#include <algorithm>
#include <iterator>

namespace
{
    uint32 const RIGHTEOUS_DEFENSE = 31789;
    /// The taunt cast at each attacker taken.
    uint32 const RIGHTEOUS_DEFENSE_TAUNT = 31790;

    /// The friend `caster` comes to the defense of with a cast at `target`: the target, or the victim of a target that
    /// is neither friendly nor hostile (the cast check refuses a hostile one first); NULL when there is no such unit.
    Unit const* FriendOf(Unit const& caster, Unit const* target)
    {
        if (!target)
        {
            return NULL;
        }
        return target->IsFriendlyTo(&caster) ? target : target->getVictim();
    }

    /// 31789: the cast is refused, before anything of it happens, when the friend is the caster himself (the spell
    /// excludes him from its targets), and when the caster is no player or the friend is missing, outside his raid or
    /// attacked by nothing.
    SpellHandlerOutcome<SpellCastResult> RighteousDefenseCheck(CheckCastContext& ctx)
    {
        Unit const* friendUnit = FriendOf(ctx.caster, ctx.target);
        if (friendUnit == &ctx.caster)
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_BAD_TARGETS);
        }
        if (!friendUnit || !ctx.InCasterRaid(*friendUnit) || friendUnit->getAttackers().empty())
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_TARGET_AFFECTING_COMBAT);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// 31789 effect 1: no targets, so its trigger of a spell the client does not hold never runs. The taunts are effect
    /// 0's: a target list filled here would lose the attackers out of the paladin's sight.
    SpellHandlerOutcome<void> RighteousDefenseTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.targets.clear();
        return SpellHandlerOutcome<void>::Return();
    }

    /// 31789 effect 0: the paladin casts the taunt, triggered, at every attacker of the friend when there are three or
    /// fewer, and at three of them drawn at random when there are more; the effect ends.
    SpellHandlerOutcome<void> RighteousDefenseTaunts(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit const* friendUnit = FriendOf(ctx.caster, ctx.target);
        if (!friendUnit)
        {
            return SpellHandlerOutcome<void>::Return();
        }

        // a copy: a taunt takes the attacker off the friend
        Unit::AttackerSet attackers = friendUnit->getAttackers();
        // the count is taken once, before the attackers are taken out of the copy
        uint32 const picks = Paladin::RighteousDefensePicks(attackers.size());
        bool const draw = attackers.size() > picks;
        for (uint32 i = 0; i < picks; ++i)
        {
            Unit::AttackerSet::iterator attacker = attackers.begin();
            if (draw)
            {
                std::advance(attacker, urand(0, attackers.size() - 1));
            }
            ctx.CastTriggered(**attacker, RIGHTEOUS_DEFENSE_TAUNT);
            attackers.erase(attacker);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Paladin::RegisterRighteousDefense(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckCastHook>(registry, RIGHTEOUS_DEFENSE, &RighteousDefenseCheck) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, RIGHTEOUS_DEFENSE, &RighteousDefenseTargets) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, RIGHTEOUS_DEFENSE, &RighteousDefenseTaunts) ? 1 : 0;
    return rows;
}

uint32 Paladin::RighteousDefensePicks(size_t attackers)
{
    return uint32(std::min(attackers, size_t(3)));
}
