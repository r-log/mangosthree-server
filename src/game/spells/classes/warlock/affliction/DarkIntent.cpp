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

#include "spells/classes/warlock/affliction/DarkIntent.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <cstdint>

namespace
{
    /// Dark Intent on the linked target (cast by the warlock) and on the warlock (cast by the linked target).
    uint32 const TARGET_LINK = 85767;
    uint32 const WARLOCK_LINK = 85768;
    uint32 const LINKS[] = { TARGET_LINK, WARLOCK_LINK };
    uint32 const TARGET_LINKS[] = { TARGET_LINK };
    uint32 const WARLOCK_LINKS[] = { WARLOCK_LINK };

    /// A variant of Dark Intent by the class of the unit that receives it.
    struct Variant
    {
        uint32 classId;
        uint32 spellId;
    };

    /// The ten variants, one for each class family of the client's data.
    Variant const VARIANTS[] =
    {
        { CLASS_WARRIOR,      94313 },
        { CLASS_PALADIN,      94323 },
        { CLASS_HUNTER,       94320 },
        { CLASS_ROGUE,        94324 },
        { CLASS_PRIEST,       94311 },
        { CLASS_DEATH_KNIGHT, 94312 },
        { CLASS_SHAMAN,       94319 },
        { CLASS_MAGE,         85759 },
        { CLASS_WARLOCK,      94310 },
        { CLASS_DRUID,        94318 },
    };

    /// What the target gains for each stack: a third of the variant's own 3 (the client's text, "${$85759m1/3}%").
    int32 const TARGET_PERCENT = 1;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 85767 lands on the target: the warlock casts 85768 on himself, triggered, with the target as the original
    /// caster, so that it stands on the warlock as the target's aura (the spell's own target is its caster). Nothing
    /// for the call before the add (`real` false), for a target that is its own caster and for a caster not found.
    SpellHandlerOutcome<void> TargetLinkApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.caster && ctx.caster != &ctx.target)
        {
            ctx.caster->CastSpell(ctx.caster, WARLOCK_LINK, true, NULL, NULL, ctx.target.GetObjectGuid());
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85767 leaves the target, however it leaves: the warlock's 85768 from this target goes with it.
    SpellHandlerOutcome<void> TargetLinkRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.caster)
        {
            ctx.caster->Auras().RemoveAurasByCasterSpell(WARLOCK_LINK, ctx.target.GetObjectGuid());
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85768 leaves the warlock, however it leaves: the target's 85767 from him goes with it. The holder's caster is
    /// the target.
    SpellHandlerOutcome<void> WarlockLinkRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.caster)
        {
            ctx.caster->Auras().RemoveAurasByCasterSpell(TARGET_LINK, ctx.target.GetObjectGuid());
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85767, 85768: the check-proc row. The proc flags of both take more than critical ticks (85767's include the
    /// holder's successful helpful spells), and a spell_proc_event row (DB-W2) only widens them to heal ticks, so the
    /// answer is the whole check: true for a critical periodic tick of the holder's (Warlock::DarkIntentTakes), false
    /// for everything else.
    SpellHandlerOutcome<bool> LinkCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(Warlock::DarkIntentTakes(ctx.procFlag, ctx.procEx));
    }

    /// 85767, on the target: a critical periodic tick of his gives the aura's caster, the warlock, the variant of his
    /// class (94310) at its own value, triggered by the aura. CANT_TRIGGER for an event the check-proc row refuses and
    /// for an effect but the first; FAILED, with nothing cast, when the warlock is not found or has no variant; OK
    /// once the variant is cast.
    ProcOutcome TargetTick(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !Warlock::DarkIntentTakes(ctx.procFlag, ctx.procEx))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        Unit* warlock = ctx.aura.Caster();
        uint32 const variant = warlock ? Warlock::DarkIntentVariantOf(*warlock) : 0;
        if (!variant)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(ctx.CastTriggered(*warlock, variant) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 85768, on the warlock: a critical periodic tick of his gives the aura's caster, the linked target, the variant
    /// of the target's class with the target's percent (Warlock::DarkIntentTargetPercent) on both its effects,
    /// triggered by the aura. CANT_TRIGGER and FAILED as for TargetTick; a target of a class with no variant gets
    /// nothing. A demon takes the variant of its template's class (the Felhunter's and the Succubus' class 2 gives the
    /// paladin's 94323, the Imp's class 8 the mage's 85759): the retail 4.3.4 sniff (build 15595) shows 94323 on a
    /// warlock's Felhunters, 1% a stack, 7 s, up to 3.
    ProcOutcome WarlockTick(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !Warlock::DarkIntentTakes(ctx.procFlag, ctx.procEx))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        Unit* target = ctx.aura.Caster();
        uint32 const variant = target ? Warlock::DarkIntentVariantOf(*target) : 0;
        if (!variant)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const percent = Warlock::DarkIntentTargetPercent();
        int32 const basePoints[MAX_EFFECT_INDEX] = { percent, percent, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(*target, variant, basePoints) ? SPELL_AURA_PROC_OK
                                                                                    : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterDarkIntent(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraApplyHook>(registry, TARGET_LINKS, &TargetLinkApplied) +
           RegisterRanks<AuraRemoveHook>(registry, TARGET_LINKS, &TargetLinkRemoved) +
           RegisterRanks<AuraRemoveHook>(registry, WARLOCK_LINKS, &WarlockLinkRemoved) +
           RegisterRanks<CheckProcHook>(registry, LINKS, &LinkCheckProc) +
           RegisterRanks<OnProcHook>(registry, TARGET_LINKS, &TargetTick) +
           RegisterRanks<OnProcHook>(registry, WARLOCK_LINKS, &WarlockTick);
}

uint32 Warlock::DarkIntentVariant(uint32 classId)
{
    for (Variant const& variant : VARIANTS)
    {
        if (variant.classId == classId)
        {
            return variant.spellId;
        }
    }
    return 0;
}

uint32 Warlock::DarkIntentVariantOf(Unit const& receiver)
{
    return DarkIntentVariant(receiver.getClass());
}

bool Warlock::DarkIntentTakes(uint32 procFlag, uint32 procEx)
{
    return (procFlag & PROC_FLAG_ON_DO_PERIODIC) && (procEx & PROC_EX_CRITICAL_HIT);
}

int32 Warlock::DarkIntentTargetPercent()
{
    return TARGET_PERCENT;
}
