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

#include "spells/classes/warlock/destruction/NetherWard.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Demon Armor and Fel Armor: the third effect of each is the action-bar override of Shadow Ward (aura 332), whose
    /// amount names the spell the button becomes.
    uint32 const ARMORS[] = { 687, 28176 };
    SpellEffectIndex const OVERRIDE_EFFECT = EFFECT_INDEX_2;

    /// Nether Ward, the talent: a passive aura on the warlock.
    uint32 const NETHER_WARD_TALENT = 91713;
    uint32 const NETHER_WARD_TALENT_RANKS[] = { NETHER_WARD_TALENT };

    /// Shadow Ward (6229) and Nether Ward's absorb (91711).
    int32 const SHADOW_WARD = 6229;
    int32 const NETHER_WARD = 91711;

    /// 687, 28176: the amount of an armor's action-bar override, made with the aura: Nether Ward's absorb for a warlock
    /// that holds the talent, Shadow Ward, as the retail sniff shows it, for one that does not (the data's own 6112 names
    /// no spell). Nothing for the armors' other effects.
    SpellHandlerOutcome<void> ArmorOverrideAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == OVERRIDE_EFFECT)
        {
            ctx.amount = Warlock::WardOverride(ctx.target.Auras().HasAura(NETHER_WARD_TALENT));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The armor `warlock` wears (Fel Armor, else Demon Armor: each its own cast) gets `spell` as the amount of its
    /// override, which tells his client; nothing when he wears neither.
    void OverrideTheArmor(Unit& warlock, int32 spell)
    {
        for (uint32 i = sizeof(ARMORS) / sizeof(ARMORS[0]); i-- > 0;)
        {
            if (SpellAuraHolder* armor = warlock.Auras().GetSpellAuraHolder(ARMORS[i], warlock.GetObjectGuid()))
            {
                AuraHandle(*armor).SetAmount(OVERRIDE_EFFECT, spell);
                return;
            }
        }
    }

    /// 91713: the talent's aura on its holder (`real`: after the holder is added and its auras applied): the armor he
    /// already wears turns his Shadow Ward into Nether Ward, so that learning the talent with the armor up needs no new
    /// cast of the armor.
    SpellHandlerOutcome<void> NetherWardApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            OverrideTheArmor(ctx.target, Warlock::WardOverride(true));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 91713: the talent's aura taken off its holder (a talent reset or an unlearned spell): the armor he wears gives
    /// him Shadow Ward back.
    SpellHandlerOutcome<void> NetherWardRemoved(AuraRemoveContext& ctx)
    {
        OverrideTheArmor(ctx.target, Warlock::WardOverride(false));
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterNetherWard(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraAmountHook>(registry, ARMORS, &ArmorOverrideAmount) +
           RegisterRanks<AuraApplyHook>(registry, NETHER_WARD_TALENT_RANKS, &NetherWardApplied) +
           RegisterRanks<AuraRemoveHook>(registry, NETHER_WARD_TALENT_RANKS, &NetherWardRemoved);
}

int32 Warlock::WardOverride(bool holdsNetherWard)
{
    return holdsNetherWard ? NETHER_WARD : SHADOW_WARD;
}
