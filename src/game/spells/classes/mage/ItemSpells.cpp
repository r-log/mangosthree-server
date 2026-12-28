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

#include "spells/classes/mage/ItemSpells.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const PERSISTENT_SHIELD[] = { 26467 };
    uint32 const ANCIENT_KINGS[] = { 64411 };

    /// The shields the two auras cast: the Scarab Brooch's (26470) and Val'anyr's (64413).
    uint32 const PERSISTENT_SHIELD_BUFF = 26470;
    uint32 const ANCIENT_KINGS_SHIELD = 64413;

    /// The four-piece bonus Quad Core (70748) and the haste buff it gives (70747).
    uint32 const QUAD_CORE_BONUS = 70748;
    uint32 const QUAD_CORE_BUFF = 70747;

    /// 26467: Persistent Shield, the Scarab Brooch's aura: its proc on a heal casts 26470 instead of its own trigger
    /// spell, at the unit healed, with 15% of the heal as the shield's amount.
    ProcOutcome PersistentShieldProc(OnProcContext& ctx)
    {
        if (!Mage::ProcEffectIs(ctx, SPELL_AURA_PROC_TRIGGER_SPELL))
        {
            return ProcOutcome::Continue();
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { int32(ctx.damage * 15 / 100), 0, 0 };
        return ProcOutcome::Return(Mage::CastProcTriggerSpell(ctx, PERSISTENT_SHIELD_BUFF, ctx.victim, basePoints));
    }

    /// 64411: Blessing of Ancient Kings, Val'anyr's aura: its proc on a heal or a positive periodic effect casts 64413
    /// at the unit of the event, a shield for 15% of the amount. A spell that is no positive one (a damage over time
    /// that procs it too), and an event with no other unit, fail the proc; so does a cast the proc cooldown or a dead
    /// target refuses (Mage::CastProcSpell).
    ProcOutcome AncientKingsProc(OnProcContext& ctx)
    {
        if (!Mage::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.procSpell || !IsPositiveSpell(ctx.procSpell->ID) || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { int32(ctx.damage * 15 / 100), 0, 0 };
        return ProcOutcome::Return(Mage::CastProcSpell(ctx, *ctx.victim, ANCIENT_KINGS_SHIELD, basePoints));
    }

    /// 70748 taken off, a piece of the set with it: the haste buff goes too.
    SpellHandlerOutcome<void> QuadCoreBonusLost(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, QUAD_CORE_BUFF);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Mage::RegisterItemSpells(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, PERSISTENT_SHIELD, &PersistentShieldProc) +
           RegisterRanks<OnProcHook>(registry, ANCIENT_KINGS, &AncientKingsProc) +
           (RegisterScript<AuraRemoveHook>(registry, QUAD_CORE_BONUS, &QuadCoreBonusLost), 1u);
}
