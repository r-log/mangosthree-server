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

#include "spells/classes/paladin/protection/GuardianOfAncientKings.h"
#include "entities/unit/Unit.h"
#include "data/dbc/SharedDefines.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Guardian of Ancient Kings: the 5 minute cooldown that summons the guardian of the paladin's tree.
    uint32 const GUARDIAN_OF_ANCIENT_KINGS = 86150;

    /// The form `paladin` casts: the one of the tree whose first primary spell he knows; 0 for none.
    uint32 FormOf(Unit const& paladin)
    {
        return Paladin::GuardianOfAncientKingsForm(paladin.HasSpell(Paladin::HOLY_SHOCK),
                                                   paladin.HasSpell(Paladin::AVENGERS_SHIELD),
                                                   paladin.HasSpell(Paladin::TEMPLARS_VERDICT));
    }

    /// 86150: the cast is refused for a paladin with no tree: he knows none of the three spells the forms are keyed on,
    /// as a spell he has not learned.
    SpellHandlerOutcome<SpellCastResult> GuardianCheck(CheckCastContext& ctx)
    {
        if (!FormOf(ctx.caster))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_NOT_KNOWN);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// 86150, effect 0: the paladin casts the form of his tree at himself, triggered, and the dummy effect is done.
    SpellHandlerOutcome<void> GuardianSummons(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (uint32 const form = FormOf(ctx.caster))
        {
            ctx.CastTriggered(ctx.caster, form);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Paladin::RegisterGuardianOfAncientKings(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckCastHook>(registry, GUARDIAN_OF_ANCIENT_KINGS, &GuardianCheck) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, GUARDIAN_OF_ANCIENT_KINGS, &GuardianSummons) ? 1 : 0;
    return rows;
}

uint32 Paladin::GuardianOfAncientKingsForm(bool knowsHolyShock, bool knowsAvengersShield, bool knowsTemplarsVerdict)
{
    if (knowsHolyShock)
    {
        return GUARDIAN_HOLY;
    }
    if (knowsAvengersShield)
    {
        return GUARDIAN_PROTECTION;
    }
    return knowsTemplarsVerdict ? GUARDIAN_RETRIBUTION : 0;
}
