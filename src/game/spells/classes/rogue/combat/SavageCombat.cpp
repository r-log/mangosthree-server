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

#include "spells/classes/rogue/combat/SavageCombat.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

#include <vector>

namespace
{
    uint32 const RANK_1 = 51682;
    uint32 const RANK_2 = 58413;
    uint32 const CRIPPLING_POISON = 3409;
    uint32 const MIND_NUMBING_POISON = 5760;
    uint32 const LASTING_POISONS[] =
    {
        Rogue::DEADLY_POISON, CRIPPLING_POISON, MIND_NUMBING_POISON, Rogue::WOUND_POISON
    };

    /// Whether `target` holds a lasting poison of `caster`.
    bool HoldsLastingPoison(Unit& target, ObjectGuid caster)
    {
        for (uint32 poison : LASTING_POISONS)
        {
            if (target.Auras().GetSpellAuraHolder(poison, caster))
            {
                return true;
            }
        }
        return false;
    }

    /// The talent's effect holds a class mask that no poison has, so the check names the poisons. The weaker rank does
    /// not put its debuff on a target that holds the stronger one.
    SpellHandlerOutcome<bool> PoisonStartsSavageCombat(CheckProcContext& ctx)
    {
        bool const starts = ctx.procSpell && Rogue::IsLastingPoison(ctx.procSpell->ID) &&
            !(ctx.spell.ID == RANK_1 && ctx.victim && ctx.victim->Auras().HasAura(Rogue::SAVAGE_COMBAT_STRONG));
        return SpellHandlerOutcome<bool>::Return(starts);
    }

    /// The stronger debuff takes the weaker one's place.
    SpellHandlerOutcome<void> StrongDebuffApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            ctx.RemoveAura(ctx.target, Rogue::SAVAGE_COMBAT_WEAK);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Only Deadly Poison stands per rogue: another rogue's Crippling, Mind-numbing or Wound Poison takes this one's
    /// place, and the debuff of a rogue left with no poison there goes with it. A login adds the auras one by one, and
    /// drops such a debuff itself once all are there.
    SpellHandlerOutcome<void> PoisonApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || ctx.target.IsLoading())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (uint32 debuff : { Rogue::SAVAGE_COMBAT_WEAK, Rogue::SAVAGE_COMBAT_STRONG })
        {
            // the casters first: a removal changes the holders
            std::vector<ObjectGuid> left;
            UnitAuras::SpellAuraHolderBounds const bounds = ctx.target.Auras().GetSpellAuraHolderBounds(debuff);
            for (auto i = bounds.first; i != bounds.second; ++i)
            {
                ObjectGuid const rogue = AuraHandle(*i->second).CasterGuid();
                if (!HoldsLastingPoison(ctx.target, rogue))
                {
                    left.push_back(rogue);
                }
            }
            for (ObjectGuid const& rogue : left)
            {
                ctx.target.Auras().RemoveAurasByCasterSpell(debuff, rogue);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The rogue's last lasting poison gone, his debuff goes too. A poison put on again is removed before the new one
    /// is added, and takes nothing with it.
    SpellHandlerOutcome<void> PoisonRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.mode != AURA_REMOVE_BY_STACK && !HoldsLastingPoison(ctx.target, ctx.aura.CasterGuid()))
        {
            ctx.RemoveAuraOfCaster(ctx.target, Rogue::SAVAGE_COMBAT_WEAK);
            ctx.RemoveAuraOfCaster(ctx.target, Rogue::SAVAGE_COMBAT_STRONG);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Rogue::IsLastingPoison(uint32 spellId)
{
    for (uint32 poison : LASTING_POISONS)
    {
        if (poison == spellId)
        {
            return true;
        }
    }
    return false;
}

uint32 Rogue::RegisterSavageCombat(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 rank : { RANK_1, RANK_2 })
    {
        rows += RegisterScript<CheckProcHook>(registry, rank, &PoisonStartsSavageCombat) ? 1 : 0;
    }
    rows += RegisterScript<AuraApplyHook>(registry, SAVAGE_COMBAT_STRONG, &StrongDebuffApplied) ? 1 : 0;
    for (uint32 poison : LASTING_POISONS)
    {
        rows += RegisterScript<AuraRemoveHook>(registry, poison, &PoisonRemoved) ? 1 : 0;
        if (poison != DEADLY_POISON)
        {
            rows += RegisterScript<AuraApplyHook>(registry, poison, &PoisonApplied) ? 1 : 0;
        }
    }
    return rows;
}
