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

#include "spells/classes/deathknight/frost/BrittleBones.h"
#include "spells/classes/deathknight/frost/ChainsOfIce.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The debuff of the talent rank `knight` holds; 0 without the talent.
    uint32 DebuffOf(Unit const& knight)
    {
        if (knight.Auras().HasAura(DeathKnight::BRITTLE_BONES_RANK_2))
        {
            return DeathKnight::BRITTLE_BONES_DEBUFF_2;
        }
        return knight.Auras().HasAura(DeathKnight::BRITTLE_BONES_RANK_1) ? DeathKnight::BRITTLE_BONES_DEBUFF_1 : 0;
    }

    /// 55095 removed: its knight's debuff goes with it. Then another knight's Frost Fever still on the unit, when he has
    /// the talent, brings his debuff. A renewed fever is removed first and its cast puts the debuff back afterwards. A
    /// dying unit takes no new debuff.
    SpellHandlerOutcome<void> FrostFeverRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAuraOfCaster(ctx.target, DeathKnight::BRITTLE_BONES_DEBUFF_1);
        ctx.RemoveAuraOfCaster(ctx.target, DeathKnight::BRITTLE_BONES_DEBUFF_2);
        if (ctx.mode == AURA_REMOVE_BY_DEATH || !ctx.target.IsAlive() || !ctx.target.IsInWorld())
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        // the knight is found first and the cast comes after the walk: the cast changes the holder map
        Unit* other = NULL;
        uint32 debuff = 0;
        UnitAuras::SpellAuraHolderBounds const fevers =
            ctx.target.Auras().GetSpellAuraHolderBounds(DeathKnight::FROST_FEVER);
        for (UnitAuras::SpellAuraHolderMap::const_iterator itr = fevers.first; itr != fevers.second && !other; ++itr)
        {
            Unit* knight = AuraHandle(*itr->second).Caster();
            if (knight && knight->GetObjectGuid() != ctx.aura.CasterGuid() && knight->IsInWorld() &&
                knight->GetMap() == ctx.target.GetMap())
            {
                debuff = DebuffOf(*knight);
                other = debuff ? knight : NULL;
            }
        }
        if (other)
        {
            // cast by the knight as his own: the context's casts would give the debuff to the fever that ended
            other->CastSpell(&ctx.target, debuff, true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterBrittleBones(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraRemoveHook>(registry, FROST_FEVER, &FrostFeverRemoved) ? 1 : 0;
}
