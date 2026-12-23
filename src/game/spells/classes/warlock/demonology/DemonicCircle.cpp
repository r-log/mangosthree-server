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

#include "spells/classes/warlock/demonology/DemonicCircle.h"
#include "spells/classes/warlock/demonology/Soulburn.h"
#include "spells/data/SpellMgr.h"
#include "entities/gameobject/GameObject.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"

#include <cmath>

namespace
{
    /// Demonic Circle: Summon: the 6 minute aura on the warlock (effect 0 a dummy tick of a second, effect 1 the circle
    /// object), which the circle is filed under in his object slots.
    uint32 const CIRCLE_SUMMON = 48018;
    uint32 const CIRCLE_SUMMON_IDS[] = { CIRCLE_SUMMON };

    /// Demonic Circle: Teleport: the spell whose range row is the circle's reach.
    uint32 const CIRCLE_TELEPORT = 48020;
    uint32 const CIRCLE_TELEPORT_IDS[] = { CIRCLE_TELEPORT };

    /// The aura Teleport needs the caster to hold, a server-side spell (`spell_template`): the warlock holds it
    /// while he is within the circle's reach.
    uint32 const CIRCLE_REACH = 62388;

    /// Soulburn: Demonic Circle: 50% more speed for 8 s.
    uint32 const SOULBURN_SPEED = 79438;

    /// The yards between two placements' centres in three dimensions.
    float CentreDistance(WorldObject const& from, WorldObject const& to)
    {
        float const dx = from.Where().X() - to.Where().X();
        float const dy = from.Where().Y() - to.Where().Y();
        float const dz = from.Where().Z() - to.Where().Z();
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    /// 48018, effect 0: the circle's tick, every second. The warlock holds 62388 (cast at himself, triggered, when he
    /// does not) while his circle is within the circle's reach, and does not when it is farther or the circle is
    /// gone. The tick is the script's (Return).
    SpellHandlerOutcome<void> CircleTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit& warlock = *ctx.caster;
        GameObject const* circle = warlock.Casting().GetGameObject(CIRCLE_SUMMON);
        bool const within = circle && Warlock::DemonicCircleHolds(CentreDistance(warlock, *circle), Warlock::DemonicCircleRange());
        if (!within)
        {
            warlock.Auras().RemoveAurasDueToSpell(CIRCLE_REACH);
        }
        else if (!warlock.Auras().HasAura(CIRCLE_REACH))
        {
            warlock.CastSpell(&warlock, CIRCLE_REACH, true, NULL, NULL, ObjectGuid(), &ctx.spell);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 48018: the summon aura leaves the warlock. The aura of the circle's reach goes with it.
    SpellHandlerOutcome<void> CircleRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, CIRCLE_REACH);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 48020: the teleport is cast (the engine's check has already needed 62388). The warlock goes to the circle's
    /// place, facing as he did. When he held Soulburn it is used up and he casts 79438 at himself, triggered. A
    /// circle that is gone teleports no one and uses no Soulburn.
    SpellHandlerOutcome<void> CircleTeleported(AfterCastContext& ctx)
    {
        GameObject const* circle = ctx.caster.Casting().GetGameObject(CIRCLE_SUMMON);
        if (!circle)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.caster.NearTeleportTo(circle->Where().X(), circle->Where().Y(), circle->Where().Z(), ctx.caster.Where().Facing());
        if (Warlock::ConsumeSoulburn(ctx.caster))
        {
            ctx.CastTriggered(ctx.caster, SOULBURN_SPEED);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterDemonicCircle(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PeriodicTickHook>(registry, CIRCLE_SUMMON_IDS, &CircleTick) +
           RegisterRanks<AuraRemoveHook>(registry, CIRCLE_SUMMON_IDS, &CircleRemoved) +
           RegisterRanks<AfterCastHook>(registry, CIRCLE_TELEPORT_IDS, &CircleTeleported);
}

bool Warlock::DemonicCircleHolds(float distance, float range)
{
    return distance <= range;
}

float Warlock::DemonicCircleRange()
{
    SpellEntry const* teleport = sSpellStore.LookupEntry(CIRCLE_TELEPORT);
    return teleport ? GetSpellMaxRange(sSpellRangeStore.LookupEntry(teleport->RangeIndex)) : 0.0f;
}
