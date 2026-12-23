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

#include "spells/classes/priest/holy/Smite.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SMITE[] = { 585 };

    /// The ranks of Holy Fire that carry the damage over time (18167 has none).
    uint32 const HOLY_FIRE[] = { 14914, 17141, 17142, 18165, 23860, 29563, 36947, 38585 };

    uint32 const GLYPH_OF_SMITE = 55692;

    /// 585: Smite: at a victim that holds Holy Fire's damage over time, by a caster who holds Glyph of Smite, the done
    /// multiplier is raised by the glyph's effect 0 percent.
    SpellHandlerOutcome<void> SmiteDamageDone(DamageDoneContext& ctx)
    {
        bool holyFire = false;
        for (uint32 rank : HOLY_FIRE)
        {
            if (ctx.victim.Auras().GetSpellAuraHolder(rank))
            {
                holyFire = true;
                break;
            }
        }
        if (holyFire)
        {
            if (SpellAuraHolder* glyph = ctx.caster.Auras().GetSpellAuraHolder(GLYPH_OF_SMITE))
            {
                ctx.doneTotalMod *= (AuraHandle(*glyph).Amount(EFFECT_INDEX_0) + 100.0f) / 100.0f;
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Priest::RegisterSmite(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DamageDoneHook>(registry, SMITE, &SmiteDamageDone);
}
