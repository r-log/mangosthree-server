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
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PetDeathHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>
#include <list>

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

    /// Ancient Fury (86704): the spell the form casts, at its end, for the stacks of Ancient Power the paladin holds:
    /// Holy damage, 10 yards around him, divided evenly among the enemies there. Its hits start the paladin's procs
    /// (a cast with no triggering aura does), which no stack counts: the stacks are read while the spell is cast.
    uint32 const ANCIENT_FURY = 86704;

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

    /// 86701: an event of Consecration's tick or of Ancient Fury's hit is dropped; every other event goes on to the
    /// engine's proc handling, which accepts the aura's own proc flags.
    SpellHandlerOutcome<bool> AncientCrusaderCheckProc(CheckProcContext& ctx)
    {
        if (ctx.procSpell && !Paladin::AncientPowerCountsSpell(ctx.procSpell->ID))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// 86701, effect 0: an attack of the paladin that dealt damage gives him a stack of Ancient Power, cast at himself,
    /// triggered by the aura. Any other event (a hit an absorb took whole among them), and any other effect, fails the
    /// proc.
    ProcOutcome PaladinAttacked(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !Paladin::AncientPowerFollows(ctx.damage))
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
            !Paladin::AncientPowerFollows(ctx.damage))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        ctx.CastTriggeredFrom(*owner, *owner, ANCIENT_POWER);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// The paladin's own holder of Ancient Power: he is the caster of every stack. NULL when he holds none.
    SpellAuraHolder* PowerOf(Unit& paladin)
    {
        return paladin.Auras().GetSpellAuraHolder(ANCIENT_POWER, paladin.GetObjectGuid());
    }

    /// 86698, as the holder leaves the paladin (an expiry, the guardian's death, a map change, his death): when the
    /// removal is an expiry or the cancel the guardian's death makes, and he is alive and in the world with stacks of
    /// Ancient Power, he casts Ancient Fury at once (immediate: it has no speed and no trigger spell, so it is dealt
    /// before this row goes on), while his Ancient Power still stands for its done row to read. His Ancient Power and
    /// his Ancient Crusader end with the form whatever removed it, and so does the guardian's own, which a guardian
    /// that outlives the form by an update would otherwise still turn into a stack.
    SpellHandlerOutcome<void> FormEnded(AuraRemoveContext& ctx)
    {
        Unit& paladin = ctx.target;
        SpellAuraHolder* power = PowerOf(paladin);
        uint32 const stacks = power ? AuraHandle(*power).Stacks() : 0;
        if (Paladin::AncientFuryUnleashed(ctx.mode, paladin.IsAlive(), paladin.IsInWorld(), stacks))
        {
            ctx.CastTriggeredFrom(paladin, paladin, ANCIENT_FURY);
        }
        ctx.RemoveAuraOfCaster(paladin, ANCIENT_POWER);
        ctx.RemoveAuraOfCaster(paladin, ANCIENT_CRUSADER_PALADIN);
        if (Pet* guardian = paladin.FindGuardianWithEntry(RETRIBUTION_GUARDIAN))
        {
            ctx.RemoveAuraOfCaster(*guardian, ANCIENT_CRUSADER_GUARDIAN);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86698, as its guardian dies (the engine runs the summon spell's row for a guardian as for any pet): the form
    /// ends with it. The owner's own holder is taken off as a cancel, which the end row above answers as it answers an
    /// expiry. A guardian whose owner is not found, or who holds no form, changes nothing.
    SpellHandlerOutcome<void> GuardianDied(PetDeathContext& ctx)
    {
        if (ctx.owner)
        {
            if (SpellAuraHolder* form =
                    ctx.owner->Auras().GetSpellAuraHolder(Paladin::GUARDIAN_RETRIBUTION, ctx.owner->GetObjectGuid()))
            {
                AuraHandle(*form).Remove(AURA_REMOVE_BY_CANCEL);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86704 effect 0, at the area fill (the enemies within 10 yards of the paladin): the units that count in the split
    /// (Paladin::CountsInSplit: alive, in sight, no critter) are kept, every other one is taken off the list, and their
    /// number is written to the paladin's own Ancient Power, the word of its first effect, for the done row of each
    /// hit. A paladin with no Ancient Power writes nothing. The word is read while the holder stands.
    SpellHandlerOutcome<void> FuryTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || ctx.targetMode != TARGET_ALL_ENEMY_IN_AREA)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 kept = 0;
        for (std::list<Unit*>::iterator i = ctx.targets.begin(); i != ctx.targets.end();)
        {
            if (*i && Paladin::CountsInSplit(ctx.caster, **i, ctx.spell))
            {
                ++kept;
                ++i;
            }
            else
            {
                i = ctx.targets.erase(i);
            }
        }
        if (SpellAuraHolder* power = PowerOf(ctx.caster))
        {
            AuraHandle(*power).ScriptWord(EFFECT_INDEX_0) = kept;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86704, each hit: the done multiplier takes the stacks of the paladin's Ancient Power over the number of units
    /// the split kept (Paladin::AncientFuryShare), so that the base and the spell power share of the hit, which the
    /// done step multiplies together, are dealt once for each stack and divided among the units. A paladin with no
    /// Ancient Power (the spell cast any other way) is left as he is.
    SpellHandlerOutcome<void> FuryDone(DamageDoneContext& ctx)
    {
        if (SpellAuraHolder* power = PowerOf(ctx.caster))
        {
            AuraHandle handle(*power);
            ctx.doneTotalMod *= Paladin::AncientFuryShare(handle.Stacks(), handle.ScriptWord(EFFECT_INDEX_0));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterAncientKings(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, GUARDIAN_RETRIBUTION, &FormApplied) ? 1 : 0;
    rows += RegisterScript<PreHitHook>(registry, GUARDIAN_RETRIBUTION, &FormHits) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, ANCIENT_CRUSADER_PALADIN, &AncientCrusaderCheckProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, ANCIENT_CRUSADER_PALADIN, &PaladinAttacked) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, ANCIENT_CRUSADER_GUARDIAN, &GuardianAttacked) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, GUARDIAN_RETRIBUTION, &FormEnded) ? 1 : 0;
    rows += RegisterScript<PetDeathHook>(registry, GUARDIAN_RETRIBUTION, &GuardianDied) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, ANCIENT_FURY, &FuryTargets) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, ANCIENT_FURY, &FuryDone) ? 1 : 0;
    return rows;
}

bool Paladin::AncientPowerFollows(uint32 damage)
{
    return damage > 0;
}

bool Paladin::AncientPowerCountsSpell(uint32 procSpellId)
{
    return procSpellId != CONSECRATION_TICK && procSpellId != ANCIENT_FURY;
}

bool Paladin::AncientFuryUnleashed(AuraRemoveMode mode, bool alive, bool inWorld, uint32 stacks)
{
    return (mode == AURA_REMOVE_BY_EXPIRE || mode == AURA_REMOVE_BY_CANCEL) && alive && inWorld && stacks > 0;
}

float Paladin::AncientFuryShare(uint32 stacks, int32 targets)
{
    return float(stacks) / float(std::max(targets, 1));
}
