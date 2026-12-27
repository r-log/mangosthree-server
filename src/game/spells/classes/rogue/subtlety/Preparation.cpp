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

/**
 * @file Preparation.cpp
 * @brief Preparation: the cooldowns the rogue's text names end.
 */

#include "spells/classes/rogue/subtlety/Preparation.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const PREPARATION = 14185;
    uint32 const GLYPH_OF_PREPARATION = 56819;
    uint32 const SPRINT = 2983;
    uint32 const VANISH = 1856;
    uint32 const SHADOWSTEP = 36554;
    uint32 const KICK = 1766;
    uint32 const DISMANTLE = 51722;
    uint32 const SMOKE_BOMB = 76577;

    bool PlainPicks(SpellEntry const& spell)
    {
        return Rogue::PreparationResets(spell.ID, false);
    }

    bool GlyphedPicks(SpellEntry const& spell)
    {
        return Rogue::PreparationResets(spell.ID, true);
    }

    SpellHandlerOutcome<void> EndCooldowns(DummyEffectContext& ctx)
    {
        ctx.EndCooldownsWhere(ctx.caster.Auras().HasAura(GLYPH_OF_PREPARATION) ? &GlyphedPicks : &PlainPicks);
        return SpellHandlerOutcome<void>::Return();
    }
}

bool Rogue::PreparationResets(uint32 spellId, bool glyphed)
{
    switch (spellId)
    {
        case SPRINT:
        case VANISH:
        case SHADOWSTEP:
            return true;
        case KICK:
        case DISMANTLE:
        case SMOKE_BOMB:
            return glyphed;
        default:
            return false;
    }
}

uint32 Rogue::RegisterPreparation(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, PREPARATION, &EndCooldowns) ? 1 : 0;
}
