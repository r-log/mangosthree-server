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

#include "spells/classes/warrior/protection/SunderArmor.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <algorithm>

namespace
{
    /// The effect of Sunder Armor (7386) that casts the debuff.
    SpellEffectIndex const TRIGGER_EFFECT = EFFECT_INDEX_0;

    /// 7386, the debuff effect's target list: with Glyph of Sunder Armor the nearest other enemy within the glyph's
    /// reach of the cast's unit target joins it, and the effect casts the debuff at both.
    SpellHandlerOutcome<void> SunderArmorTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != TRIGGER_EFFECT || ctx.targets.empty() || !ctx.caster.Auras().HasAura(Warrior::GLYPH_OF_SUNDER_ARMOR))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (Unit* const primary = ctx.targets.front())
        {
            std::list<Unit*> around;
            ctx.EnemiesAround(*primary, Warrior::SUNDER_ARMOR_REACH, around);
            if (Unit* const second = Warrior::NearestOtherEnemy(*primary, around, ctx.targets))
            {
                ctx.targets.push_back(second);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterSunderArmor(SpellHandlerRegistry& registry)
{
    return RegisterScript<SelectTargetsHook>(registry, SUNDER_ARMOR, &SunderArmorTargets) ? 1 : 0;
}

Unit* Warrior::NearestOtherEnemy(Unit const& center, std::list<Unit*> const& around, std::list<Unit*> const& taken)
{
    Unit* nearest = NULL;
    float best = 0.0f;
    for (Unit* unit : around)
    {
        if (!unit || unit == &center || std::find(taken.begin(), taken.end(), unit) != taken.end())
        {
            continue;
        }
        float const distance = center.Where().DistanceTo(unit->Where());
        if (!nearest || distance < best)
        {
            nearest = unit;
            best = distance;
        }
    }
    return nearest;
}
