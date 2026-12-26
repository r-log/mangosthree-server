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

#include "spells/classes/deathknight/unholy/AntiMagicZone.h"
#include "entities/creature/Creature.h"
#include "entities/unit/Unit.h"
#include "maps/Map.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <cstdint>

namespace
{
    /// Effect 0 summons the zone, and its value is the zone's health: the client's value and twice the caster's attack
    /// power.
    SpellHandlerOutcome<void> AntiMagicZoneHealth(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value += int32(2.0f * ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The zone is the aura's caster. It pays its share out of its health without being damaged, so no fight starts.
    /// Emptied, it is left at 1 health and despawns at its next update: every blow of this moment is still cut in full.
    SpellHandlerOutcome<void> AntiMagicZoneAbsorbs(AbsorbContext& ctx)
    {
        // a dead zone stays in the map, its auras on the group, until its next update
        Unit* zone = ctx.aura.Caster();
        if (!zone || !zone->IsAlive())
        {
            return SpellHandlerOutcome<void>::Return();
        }

        int32 const share = DeathKnight::AntiMagicZoneShare(ctx.remaining, ctx.absorb);
        ctx.remaining -= share;

        uint32 const health = zone->GetHealth();
        uint32 const left = DeathKnight::AntiMagicZoneHealthLeft(health, share);
        zone->SetHealth(left);

        // 1 health marks a zone that is ending: it is told to despawn once, when it gets there
        if (left == 1 && health > 1)
        {
            if (Creature* creature = zone->GetMap()->GetAnyTypeCreature(zone->GetObjectGuid()))
            {
                creature->ForcedDespawn(1);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 DeathKnight::RegisterAntiMagicZone(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<EffectValueHook>(registry, ANTI_MAGIC_ZONE, &AntiMagicZoneHealth) ? 1 : 0;
    rows += RegisterScript<AbsorbHook>(registry, ANTI_MAGIC_ZONE_ABSORB, &AntiMagicZoneAbsorbs) ? 1 : 0;
    return rows;
}

int32 DeathKnight::AntiMagicZoneShare(int32 remaining, int32 percent)
{
    if (remaining <= 0 || percent <= 0)
    {
        return 0;
    }
    return int32(int64_t(remaining) * std::min(percent, 100) / 100);
}

uint32 DeathKnight::AntiMagicZoneHealthLeft(uint32 health, int32 share)
{
    int64_t const left = int64_t(health) - std::max(share, 0);
    return left > 1 ? uint32(left) : 1;
}
