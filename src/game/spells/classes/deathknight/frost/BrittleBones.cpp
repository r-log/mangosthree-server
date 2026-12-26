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
#include "spells/classes/deathknight/unholy/ResilientInfection.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The talent `knight` holds, as its own cast of the debuff needs it: the rank's debuff and aura. NULL without it.
    Aura* TalentOf(Unit& knight, uint32& debuff)
    {
        debuff = DeathKnight::BRITTLE_BONES_DEBUFF_2;
        if (Aura* talent = knight.Auras().GetAura(DeathKnight::BRITTLE_BONES_RANK_2, EFFECT_INDEX_0))
        {
            return talent;
        }
        debuff = DeathKnight::BRITTLE_BONES_DEBUFF_1;
        return knight.Auras().GetAura(DeathKnight::BRITTLE_BONES_RANK_1, EFFECT_INDEX_0);
    }

    /// 55095 removed: its knight's debuff goes with it. When no debuff is left, another knight's Frost Fever still on
    /// the unit, when he has the talent, brings his. A renewed fever brings none: its own cast puts the debuff back.
    /// A dying unit takes no new debuff. A hostile dispel is also answered by Resilient Infection.
    SpellHandlerOutcome<void> FrostFeverRemoved(AuraRemoveContext& ctx)
    {
        DeathKnight::AnswerDispel(ctx, RUNE_FROST);
        ctx.RemoveAuraOfCaster(ctx.target, DeathKnight::BRITTLE_BONES_DEBUFF_1);
        ctx.RemoveAuraOfCaster(ctx.target, DeathKnight::BRITTLE_BONES_DEBUFF_2);
        if (ctx.mode == AURA_REMOVE_BY_STACK || ctx.mode == AURA_REMOVE_BY_DEATH || !ctx.target.IsAlive() ||
            !ctx.target.IsInWorld() || ctx.target.Auras().HasAura(DeathKnight::BRITTLE_BONES_DEBUFF_1) ||
            ctx.target.Auras().HasAura(DeathKnight::BRITTLE_BONES_DEBUFF_2))
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        // the knight is found first and the cast comes after the walk: the cast changes the holder map
        Unit* other = NULL;
        Aura* talent = NULL;
        uint32 debuff = 0;
        UnitAuras::SpellAuraHolderBounds const fevers =
            ctx.target.Auras().GetSpellAuraHolderBounds(DeathKnight::FROST_FEVER);
        for (UnitAuras::SpellAuraHolderMap::const_iterator itr = fevers.first; itr != fevers.second && !other; ++itr)
        {
            Unit* knight = AuraHandle(*itr->second).Caster();
            if (knight && knight->GetObjectGuid() != ctx.aura.CasterGuid() && knight->IsInWorld() &&
                knight->GetMap() == ctx.target.GetMap())
            {
                talent = TalentOf(*knight, debuff);
                other = talent ? knight : NULL;
            }
        }
        if (other)
        {
            // cast by the knight as his talent casts it (no hit procs are asked): the context's casts would give the
            // debuff to the knight whose fever ended
            other->CastSpell(&ctx.target, debuff, true, NULL, talent);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterBrittleBones(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraRemoveHook>(registry, FROST_FEVER, &FrostFeverRemoved) ? 1 : 0;
}
