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

#include "spells/classes/paladin/protection/GrandCrusader.h"
#include "spells/classes/paladin/protection/GuardianOfAncientKings.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitCasting.h"

namespace
{
    /// 85416, at the holder's real apply: the paladin's cooldown of Avenger's Shield's category ends (and his client is
    /// told). A second 85416 from the same caster replaces the running holder, and the new holder takes the real apply,
    /// so every proc resets.
    SpellHandlerOutcome<void> GrandCrusaderApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || ctx.target.GetTypeId() != TYPEID_PLAYER)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellEntry const* shield = sSpellStore.LookupEntry(Paladin::AVENGERS_SHIELD);
        if (shield)
        {
            ctx.target.Casting().RemoveSpellCategoryCooldown(shield->GetCategory(), true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterGrandCrusader(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraApplyHook>(registry, GRAND_CRUSADER_BUFF, &GrandCrusaderApplied) ? 1 : 0;
}
