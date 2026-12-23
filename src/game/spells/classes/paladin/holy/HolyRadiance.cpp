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

#include "spells/classes/paladin/holy/HolyRadiance.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <list>

namespace
{
    /// Holy Radiance: effect 0 is the periodic dummy aura on the friend (a tick a second for 3 s), effect 1 the heal of
    /// the friend and every ally around him.
    uint32 const HOLY_RADIANCE = 82327;
    /// Holy Radiance's pulse: the heal the aura's ticks cast at the friend, one effect healing every ally within 10
    /// yards of him.
    uint32 const HOLY_RADIANCE_PULSE = 86452;

    /// The allies the engine will heal among the units of the target list: the living, other than totems, and, unless
    /// the spell ignores line of sight, those the caster sees (Spell::CheckTarget refuses the rest after this hook, so
    /// the count applies the same test; a totem is no ally of the rule, as for Healing Rain). Pets and the paladin
    /// himself are counted.
    uint32 AlliesHealed(SelectTargetsContext const& ctx)
    {
        bool const ignoresSight = ctx.spell.HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS);
        uint32 allies = 0;
        for (std::list<Unit*>::const_iterator i = ctx.targets.begin(); i != ctx.targets.end(); ++i)
        {
            Unit* unit = *i;
            if (!unit || !unit->IsAlive() || unit->IsTotem())
            {
                continue;
            }
            if (unit != &ctx.caster && !ignoresSight && !HasLineOfSight(*unit, ctx.caster))
            {
                continue;
            }
            ++allies;
        }
        return allies;
    }

    /// The count of one heal's targets goes into the cast's word. The hook runs once for each of an effect's two target
    /// modes, the first filling no unit (the destination), so a list with no ally writes nothing and the later fill's
    /// count stands.
    void WriteAlliesHealed(SelectTargetsContext& ctx)
    {
        uint32 const allies = AlliesHealed(ctx);
        if (allies > 0)
        {
            ctx.SetCastWord(int32(allies));
        }
    }

    /// 82327 effect 1's targets: the allies of the first heal are counted into the cast's word, for the done row of
    /// each heal this cast makes.
    SpellHandlerOutcome<void> HolyRadianceTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_1)
        {
            WriteAlliesHealed(ctx);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86452 effect 0's targets: the allies of one pulse are counted into the pulse's own word.
    SpellHandlerOutcome<void> HolyRadiancePulseTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            WriteAlliesHealed(ctx);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 82327 effect 0, each tick of the dummy aura on the friend: the paladin casts the pulse at him, with the aura as
    /// its trigger. An aura whose paladin is gone casts nothing.
    SpellHandlerOutcome<void> HolyRadianceTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.CastTriggeredByAura(ctx.target, HOLY_RADIANCE_PULSE);
        return SpellHandlerOutcome<void>::Return();
    }

    /// 82327 and 86452, each heal: the done multiplier takes the share the count in the cast's word leaves each ally
    /// (HolyRadianceShare); with no count written the share is 1. The multiplier is part of the done amount, so the
    /// target's taken effects and the crit follow the split.
    SpellHandlerOutcome<void> HolyRadianceDone(DamageDoneContext& ctx)
    {
        int32 const allies = ctx.CastWord();
        ctx.doneTotalMod *= Paladin::HolyRadianceShare(allies > 0 ? uint32(allies) : 0);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterHolyRadiance(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<PeriodicTickHook>(registry, HOLY_RADIANCE, &HolyRadianceTick) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, HOLY_RADIANCE, &HolyRadianceTargets) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, HOLY_RADIANCE_PULSE, &HolyRadiancePulseTargets) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, HOLY_RADIANCE, &HolyRadianceDone) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, HOLY_RADIANCE_PULSE, &HolyRadianceDone) ? 1 : 0;
    return rows;
}

float Paladin::HolyRadianceShare(uint32 allies)
{
    if (allies <= HOLY_RADIANCE_FULL_TARGETS)
    {
        return 1.0f;
    }
    return float(HOLY_RADIANCE_FULL_TARGETS) / float(allies);
}
