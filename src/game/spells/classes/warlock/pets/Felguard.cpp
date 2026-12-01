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

#include "spells/classes/warlock/pets/Felguard.h"
#include "spells/handlers/SpellEffectSkillEnchantPetHandlers.h"

namespace
{
    /// 30213: Legion Strike. The enemies within 6 yards of the Felguard hold its second effect (the weapon damage) and
    /// share the added part of the hit: the divisor is how many of the cast's targets carry that effect, which is how
    /// the six NPC rows of the site count theirs. The targets are all listed before the first of them is hit, so the
    /// divisor is the same on each. A target that missed is counted, as it is by the NPC rows.
    SpellHandlerOutcome<void> LegionStrikeDivides(SpellEffectWeaponDmgContext& ctx)
    {
        uint32 count = 0;
        for (Spell::TargetList::const_iterator ihit = ctx.m_UniqueTargetInfo.begin(); ihit != ctx.m_UniqueTargetInfo.end(); ++ihit)
        {
            if (ihit->effectMask & (1 << ctx.effect->EffectIndex))
            {
                ++count;
            }
        }

        ctx.addedPartDivisor = Warlock::LegionStrikeDivisor(count);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterFelguard(SpellHandlerRegistry& registry)
{
    static Row<SpellEffectWeaponDmgSite> const weaponDamage[] =
    {
        { 30213, &LegionStrikeDivides },
    };

    return RegisterRows(registry, weaponDamage);
}

float Warlock::LegionStrikeDivisor(uint32 targets)
{
    return targets > 1 ? float(targets) : 1.0f;
}

int32 Warlock::LegionStrikeAddedPart(int32 bonus, uint32 targets)
{
    float const divisor = LegionStrikeDivisor(targets);
    return divisor > 1.0f ? int32(bonus / divisor) : bonus;
}
