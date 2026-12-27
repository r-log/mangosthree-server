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

#include "spells/classes/hunter/pets/OwnerPowerShare.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/classes/hunter/Hunter.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// A spell's effect and the share of the hunter's ranged attack power its text adds to it.
    struct PowerShare
    {
        uint32 spellId;
        SpellEffectIndex effIndex;
        float share;
    };

    /// The direct effects. The area spells 95714 and 95725 take the share on each hit of theirs.
    constexpr PowerShare DIRECT_SHARES[] =
    {
        { 53508, EFFECT_INDEX_0, 0.04f },       // Wolverine Bite: 0.40 x 0.10
        { 63900, EFFECT_INDEX_0, 0.0098f },     // Thunderstomp: 0.40 x 0.0245
        { 90361, EFFECT_INDEX_0, 0.175f },      // Spirit Mend, the heal: 0.35 x 0.5
        { 95714, EFFECT_INDEX_0, 0.1152f },     // Burrow Attack: 0.40 x 0.288
        { 95725, EFFECT_INDEX_0, 0.1152f },     // Froststorm Breath: 0.40 x 0.288
    };

    /// Spirit Mend's heal over time, each tick: 0.35 x 0.335. The text can also be read as the total of the ticks.
    constexpr PowerShare PERIODIC_SHARE = { 90361, EFFECT_INDEX_1, 0.11725f };

    SpellHandlerOutcome<void> DirectShare(EffectValueContext& ctx)
    {
        Unit* hunter = Hunter::HunterOfPet(ctx.caster);
        if (!hunter)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (PowerShare const& row : DIRECT_SHARES)
        {
            if (row.spellId == ctx.spell.ID && row.effIndex == ctx.effIndex)
            {
                ctx.value += Hunter::PetPowerPart(row.share, ctx.caster, *hunter);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> TickShare(AuraAmountContext& ctx)
    {
        if (!ctx.caster || ctx.effIndex != PERIODIC_SHARE.effIndex)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (Unit* hunter = Hunter::HunterOfPet(*ctx.caster))
        {
            ctx.amount += Hunter::PetPowerPart(PERIODIC_SHARE.share, *ctx.caster, *hunter);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterOwnerPowerShare(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (PowerShare const& row : DIRECT_SHARES)
    {
        rows += RegisterScript<EffectValueHook>(registry, row.spellId, &DirectShare) ? 1 : 0;
    }
    rows += RegisterScript<AuraAmountHook>(registry, PERIODIC_SHARE.spellId, &TickShare) ? 1 : 0;
    return rows;
}

int32 Hunter::OwnerPowerPart(float share, float rangedPower, float petMultiplier)
{
    return int32(share * rangedPower * petMultiplier);
}

Unit* Hunter::HunterOfPet(Unit const& unit)
{
    Unit* owner = unit.IsPet() ? unit.GetOwner() : NULL;
    return owner && owner->GetTypeId() == TYPEID_PLAYER && owner->getClass() == CLASS_HUNTER ? owner : NULL;
}

int32 Hunter::PetPowerPart(float share, Unit const& pet, Unit const& hunter)
{
    return OwnerPowerPart(share, hunter.GetTotalAttackPowerValue(RANGED_ATTACK),
                          1.0f + pet.GetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER));
}
