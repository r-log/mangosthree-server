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

#include "spells/classes/shaman/totems/TotemicWrath.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Totemic Wrath: the talent, a dummy aura of the shaman.
    uint32 const TOTEMIC_WRATH = 77746;
    /// Totemic Wrath's aura: the second spell of the fire totems (an area aura of the raid, 100 yards).
    uint32 const TOTEMIC_WRATH_AURA = 77747;
    /// Flametongue Totem's own aura (6% spell power, 40 yards), its first spell.
    uint32 const FLAMETONGUE_TOTEM_AURA = 52109;

    /// 77747: the totem's cast passes when its owner holds Totemic Wrath; it is refused without a report (no client is
    /// told of it) for a totem with no owner or an owner without the talent.
    SpellHandlerOutcome<SpellCastResult> TotemicWrathCheck(CheckCastContext& ctx)
    {
        Unit* owner = ctx.caster.GetOwner();
        if (!Shaman::TotemicWrathCarried(owner && owner->Auras().HasAura(TOTEMIC_WRATH)))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_DONT_REPORT);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// 52109: the totem's own aura is refused without a report while its owner holds Totemic Wrath.
    SpellHandlerOutcome<SpellCastResult> FlametongueAuraCheck(CheckCastContext& ctx)
    {
        Unit* owner = ctx.caster.GetOwner();
        if (!Shaman::FlametongueAuraCast(owner && owner->Auras().HasAura(TOTEMIC_WRATH)))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_DONT_REPORT);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }
}

uint32 Shaman::RegisterTotemicWrath(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckCastHook>(registry, TOTEMIC_WRATH_AURA, &TotemicWrathCheck) ? 1 : 0;
    rows += RegisterScript<CheckCastHook>(registry, FLAMETONGUE_TOTEM_AURA, &FlametongueAuraCheck) ? 1 : 0;
    return rows;
}

bool Shaman::TotemicWrathCarried(bool ownerHasTalent)
{
    return ownerHasTalent;
}

bool Shaman::FlametongueAuraCast(bool ownerHasTalent)
{
    return !ownerHasTalent;
}
