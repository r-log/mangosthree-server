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

#include "spells/classes/paladin/retribution/AncientKings.h"
#include "spells/classes/paladin/protection/GuardianOfAncientKings.h"
#include "entities/Pet.h"
#include "entities/Unit.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The creature the Retribution form summons (86698's first effect).
    uint32 const RETRIBUTION_GUARDIAN = 46506;

    /// Ancient Crusader of the paladin (86701, 40 s) and of the guardian (86703, permanent): dummy auras with the
    /// proc flags of an attack, each at 100 percent. Ancient Power (86700): 1 percent Strength a stack, 20 stacks,
    /// 30 s, cast at its caster.
    uint32 const ANCIENT_CRUSADER_PALADIN = 86701;
    uint32 const ANCIENT_CRUSADER_GUARDIAN = 86703;
    uint32 const ANCIENT_POWER = 86700;

    /// Consecration's tick: a hit of the paladin's own cast whose procs the engine starts, which no stack counts (the
    /// stacks come from the attacks of the paladin and of his guardian).
    uint32 const CONSECRATION_TICK = 81297;

    /// 86698, once the holder is on the paladin (not at the call before the stacking checks): he casts Ancient
    /// Crusader at himself, triggered, for the caster of the holder, as the holder's boosts cast; and his guardian,
    /// which the form's summon made before its aura reached him, casts its own at itself, triggered by the form's
    /// dummy aura (its third effect), so that the paladin is the caster of the guardian's holder: the stacks that
    /// holder's procs cast are then the paladin's own, one holder of Ancient Power with the stacks of his own attacks
    /// (a cast with no triggering aura would make the guardian the caster of the holder, and of every stack). A form
    /// whose summon made none (no point to stand at) leaves the guardian's aura out.
    SpellHandlerOutcome<void> FormApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            ctx.CastTriggered(ctx.target, ANCIENT_CRUSADER_PALADIN);
            if (Pet* guardian = ctx.target.FindGuardianWithEntry(RETRIBUTION_GUARDIAN))
            {
                ctx.CastTriggeredByAura(*guardian, *guardian, ANCIENT_CRUSADER_GUARDIAN, EFFECT_INDEX_2);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86698, for the paladin's hit: the form's second effect triggers 86760, which the client's data does not hold, so
    /// the effect is taken off the hit and no error line is logged for it. The other two effects (the summon and the
    /// aura) go on as they are.
    SpellHandlerOutcome<void> FormHits(PreHitContext& ctx)
    {
        ctx.SkipEffect(EFFECT_INDEX_1);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86701: an event of Consecration's tick is dropped; every other event goes on to the engine's proc handling,
    /// which accepts the aura's own proc flags.
    SpellHandlerOutcome<bool> AncientCrusaderCheckProc(CheckProcContext& ctx)
    {
        if (ctx.procSpell && !Paladin::AncientPowerCountsSpell(ctx.procSpell->ID))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// 86701, effect 0: an attack of the paladin that dealt damage gives him a stack of Ancient Power, cast at himself,
    /// triggered by the aura. Any other event, and any other effect, fails the proc.
    ProcOutcome PaladinAttacked(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !Paladin::AncientPowerFollows(ctx.damage, ctx.absorbed))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        ctx.CastTriggered(ctx.caster, ANCIENT_POWER);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// 86703, effect 0: a swing of the guardian that dealt damage gives its owner, the paladin, a stack of Ancient
    /// Power: he casts it at himself, triggered by the guardian's aura, whose caster is the paladin (the original
    /// caster of a cast an aura triggers is the aura's caster), so the stack joins the holder of his own attacks. A
    /// guardian with no owner, or an owner who is dead, gives none; neither does any other event or effect.
    ProcOutcome GuardianAttacked(OnProcContext& ctx)
    {
        Unit* const owner = ctx.caster.GetOwner();
        if (ctx.effIndex != EFFECT_INDEX_0 || !owner || !owner->IsAlive() ||
            !Paladin::AncientPowerFollows(ctx.damage, ctx.absorbed))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        ctx.CastTriggeredFrom(*owner, *owner, ANCIENT_POWER);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Paladin::RegisterAncientKings(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, GUARDIAN_RETRIBUTION, &FormApplied) ? 1 : 0;
    rows += RegisterScript<PreHitHook>(registry, GUARDIAN_RETRIBUTION, &FormHits) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, ANCIENT_CRUSADER_PALADIN, &AncientCrusaderCheckProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, ANCIENT_CRUSADER_PALADIN, &PaladinAttacked) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, ANCIENT_CRUSADER_GUARDIAN, &GuardianAttacked) ? 1 : 0;
    return rows;
}

bool Paladin::AncientPowerFollows(uint32 damage, uint32 absorbed)
{
    return damage > 0 || absorbed > 0;
}

bool Paladin::AncientPowerCountsSpell(uint32 procSpellId)
{
    return procSpellId != CONSECRATION_TICK;
}
