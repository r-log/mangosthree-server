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

#include "spells/classes/warlock/demonology/Banish.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

namespace
{
    /// Banish.
    uint32 const BANISH_SPELL = 710;
    uint32 const BANISH[] = { BANISH_SPELL };

    /// 710: Banish's targets. Each unit in the list that holds a Banish of the caster's own loses it
    /// (Warlock::EndBanish); when one did, the list is cleared, so the cast lands on nothing. Return(): the list is
    /// final. Nothing for a cast whose targets hold none of his.
    SpellHandlerOutcome<void> BanishTargets(SelectTargetsContext& ctx)
    {
        bool ended = false;
        for (Unit* target : ctx.targets)
        {
            ended = Warlock::EndBanish(target, ctx.caster) || ended;
        }
        if (!ended)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.targets.clear();
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warlock::RegisterBanish(SpellHandlerRegistry& registry)
{
    return RegisterRanks<SelectTargetsHook>(registry, BANISH, &BanishTargets);
}

bool Warlock::HoldsBanishOf(Unit const* target, Unit const& warlock)
{
    return target && target->Auras().GetSpellAuraHolder(BANISH_SPELL, warlock.GetObjectGuid()) != NULL;
}

bool Warlock::EndBanish(Unit* target, Unit const& warlock)
{
    if (!HoldsBanishOf(target, warlock))
    {
        return false;
    }
    target->Auras().RemoveAurasByCasterSpell(BANISH_SPELL, warlock.GetObjectGuid());
    return true;
}
