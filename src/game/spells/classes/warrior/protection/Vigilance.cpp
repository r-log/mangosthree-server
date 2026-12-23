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

#include "spells/classes/warrior/protection/Vigilance.h"
#include "spells/classes/shared/Vengeance.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "maps/Map.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// 50720, a hit on the friend that holds it: the warrior who cast it takes the share of the hit as Vengeance, when
    /// he holds the passive. A hit that left no damage gives none, and a hit by a player (or by a unit a player owns or
    /// charms) gives none unless it is the friend's own (the passives' exclusions: Shared's Vengeance row).
    Outcome VigilanceTaken(DamageTakenContext& ctx)
    {
        if (!ctx.damage)
        {
            return Outcome::Continue();
        }
        if (&ctx.attacker != &ctx.victim && ctx.attacker.GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            return Outcome::Continue();
        }
        Unit* warrior = ctx.aura.Caster();
        if (!Warrior::VigilanceFeedsVengeance(warrior, ctx.victim))
        {
            return Outcome::Continue();
        }
        int32 const percent = ctx.spell.CalculateSimpleValue(Warrior::VIGILANCE_SHARE_EFFECT);
        Shared::VengeanceGain(ctx, *warrior, Warrior::VigilanceShare(ctx.damage + ctx.absorbed, percent));
        return Outcome::Continue();
    }

    /// 50725, its script effect: the warrior who cast Vigilance (the cast's original caster; the unit that cast it when
    /// it has none), when a player, has Taunt's category cooldown ended.
    Outcome VigilanceReset(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != Warrior::VIGILANCE_RESET_EFFECT)
        {
            return Outcome::Continue();
        }
        Unit* warrior = &ctx.caster;
        if (!ctx.originalCaster.IsEmpty())
        {
            Map* map = ctx.caster.FindMap();
            warrior = map ? map->GetUnit(ctx.originalCaster) : NULL;
        }
        SpellEntry const* taunt = sSpellStore.LookupEntry(Warrior::TAUNT);
        if (warrior && taunt && warrior->GetTypeId() == TYPEID_PLAYER)
        {
            warrior->Casting().RemoveSpellCategoryCooldown(taunt->GetCategory(), true);
        }
        return Outcome::Return();
    }
}

uint32 Warrior::RegisterVigilance(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DamageTakenHook>(registry, VIGILANCE, &VigilanceTaken) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, VIGILANCE_RESET, &VigilanceReset) ? 1 : 0;
    return rows;
}

bool Warrior::VigilanceFeedsVengeance(Unit const* warrior, Unit const& victim)
{
    return warrior && warrior != &victim && warrior->Auras().HasAura(Shared::VENGEANCE_WARRIOR);
}

uint32 Warrior::VigilanceShare(uint32 hit, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    return uint32(uint64(hit) * uint64(percent) / 100);
}
