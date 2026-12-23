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

#include "spells/classes/shaman/enhancement/StaticShock.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/Util.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Static Shock's three ranks, highest first (effect 0 is a dummy; the chance is the rank's proc chance).
    uint32 const STATIC_SHOCK_RANKS[] = { 51527, 51526, 51525 };

    uint32 const LIGHTNING_SHIELD = 324;
    uint32 const LIGHTNING_SHIELD_ORB = 26364;
    uint32 const STORMSTRIKE_MAIN_HAND = 32175;
    uint32 const PRIMAL_STRIKE = 73899;

    /// The talent's chance in percent: the proc chance of the highest rank the caster holds; 0 with none.
    int32 HeldChance(Unit const& caster)
    {
        for (uint32 rank : STATIC_SHOCK_RANKS)
        {
            if (caster.Auras().HasAura(rank))
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(rank);
                return spell ? int32(spell->GetProcChance()) : 0;
            }
        }
        return 0;
    }

    /// 32175 and 73899: the use's roll, with the off hand's second roll for a Stormstrike with an off-hand weapon.
    SpellHandlerOutcome<void> StaticShockHit(AfterHitContext& ctx)
    {
        bool const offHandWeapon = ctx.caster.GetWeaponForAttack(OFF_ATTACK, true, true) != NULL;
        Shaman::StaticShockOnHit(ctx, Shaman::StaticShockRolls(ctx.spell.ID, offHandWeapon));
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterStaticShock(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AfterHitHook>(registry, STORMSTRIKE_MAIN_HAND, &StaticShockHit) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, PRIMAL_STRIKE, &StaticShockHit) ? 1 : 0;
    return rows;
}

uint32 Shaman::StaticShockRolls(uint32 procSpell, bool offHandWeapon)
{
    return procSpell == STORMSTRIKE_MAIN_HAND && offHandWeapon ? 2 : 1;
}

bool Shaman::StaticShockFires(bool shield, int32 chance, int32 roll1, int32 roll2, uint32 rolls)
{
    if (!shield || chance <= 0)
    {
        return false;
    }
    return roll1 < chance || (rolls >= 2 && roll2 < chance);
}

void Shaman::StaticShockOnHit(AfterHitContext& ctx, uint32 rolls)
{
    if (ctx.heal || !ctx.target.IsAlive())
    {
        return;
    }
    int32 const chance = HeldChance(ctx.caster);
    if (chance <= 0 || !ctx.caster.Auras().HasAura(LIGHTNING_SHIELD))
    {
        return;
    }
    // The second roll is made only when the first fails: a value of 100 never wins.
    int32 const roll1 = irand(0, 99);
    int32 const roll2 = rolls >= 2 && roll1 >= chance ? irand(0, 99) : 100;
    if (StaticShockFires(true, chance, roll1, roll2, rolls))
    {
        ctx.CastTriggeredByAura(ctx.target, LIGHTNING_SHIELD_ORB, LIGHTNING_SHIELD, EFFECT_INDEX_0);
    }
}
