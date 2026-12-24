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

#include "spells/classes/deathknight/blood/GlyphOfDeathStrike.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const GLYPH_OF_DEATH_STRIKE = 59336;
    /// Death Strike and its off-hand strike.
    uint32 const DEATH_STRIKES[] = { 49998, 66188 };

    SpellHandlerOutcome<void> DeathStrikeDone(DamageDoneContext& ctx)
    {
        if (ctx.damageType != SPELL_DIRECT_DAMAGE)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (SpellAuraHolder* glyph = ctx.caster.Auras().GetSpellAuraHolder(GLYPH_OF_DEATH_STRIKE))
        {
            AuraHandle const handle(*glyph);
            // the runic power held at the hit, the strike's own gain included
            ctx.doneTotalMod *= DeathKnight::GlyphOfDeathStrikeMultiplier(ctx.caster.GetPower(POWER_RUNIC_POWER),
                                                                          handle.Amount(EFFECT_INDEX_0),
                                                                          handle.Amount(EFFECT_INDEX_1));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

float DeathKnight::GlyphOfDeathStrikeMultiplier(uint32 tenths, int32 step, int32 cap)
{
    int32 const percent = std::min(int32(tenths / 50) * step, cap);
    return 1.0f + float(percent) / 100.0f;
}

uint32 DeathKnight::RegisterGlyphOfDeathStrike(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DamageDoneHook>(registry, DEATH_STRIKES, &DeathStrikeDone);
}
