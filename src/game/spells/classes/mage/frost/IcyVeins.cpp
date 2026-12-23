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
#include "entities/unit/Unit.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    uint32 const GLYPH_OF_ICY_VEINS = 56374;

    /// 12472: Icy Veins: as the cast goes off, a caster who holds Glyph of Icy Veins (56374) loses his movement slows, his
    /// spell haste auras and the slows of his casting speed. Nothing for a caster without the glyph.
    SpellHandlerOutcome<void> IcyVeinsLaunch(LaunchContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(GLYPH_OF_ICY_VEINS))
        {
            // not exist spell do it so apply directly
            ctx.caster.Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_DECREASE_SPEED);
            ctx.caster.Auras().RemoveSpellsCausingAura(SPELL_AURA_HASTE_SPELLS);
            ctx.RemoveSlowsOf(SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    uint32 const ICY_VEINS[] = { 12472 };
}

namespace Mage
{
    uint32 RegisterIcyVeins(SpellHandlerRegistry& registry)
    {
        return RegisterRanks<LaunchHook>(registry, ICY_VEINS, &IcyVeinsLaunch);
    }
}
