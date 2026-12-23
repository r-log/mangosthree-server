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

#include "spells/classes/warlock/affliction/Jinx.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Curse of the Elements: its third effect is a periodic dummy that ticks every 2 s from its application.
    uint32 const ELEMENTS = 1490;
    uint32 const ELEMENTS_IDS[] = { ELEMENTS };
    SpellEffectIndex const ELEMENTS_TICK = EFFECT_INDEX_2;

    /// Curse of Weakness.
    uint32 const WEAKNESS = 702;
    uint32 const WEAKNESS_IDS[] = { WEAKNESS };

    /// Jinx, rank 1 and rank 2: two dummy auras, the first holding the yards and the proc's effect, the second the
    /// percent of the costs; the first rank's third effect holds the number of targets.
    uint32 const JINX_RANK_1 = 18179;
    uint32 const JINX_RANK_2 = 85479;
    uint32 const JINX_IDS[] = { JINX_RANK_1, JINX_RANK_2 };
    SpellEffectIndex const JINX_PROC_EFFECT = EFFECT_INDEX_0;
    SpellEffectIndex const JINX_PERCENT_EFFECT = EFFECT_INDEX_1;
    SpellEffectIndex const JINX_TARGETS_EFFECT = EFFECT_INDEX_2;

    /// Jinx: Curse of the Elements, rank 1 (20 yards) and rank 2 (40 yards): a 3.5 s copy of the Elements' resistance and
    /// damage-taken effects aimed at a point and the enemies around it.
    uint32 const SECONDARY_RANK_1 = 85547;
    uint32 const SECONDARY_RANK_2 = 86105;
    uint32 const SECONDARY_IDS[] = { SECONDARY_RANK_1, SECONDARY_RANK_2 };

    /// Jinx's power auras: a percent more cost on the abilities of one power type, with no duration. In the order rage,
    /// energy, runic power, focus.
    uint32 const POWER_AURAS[] = { 85539, 85540, 85541, 85542 };

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 1490: Curse of the Elements's tick (its third effect, a dummy). A warlock who holds Jinx casts the secondary curse
    /// of his rank (Warlock::JinxSecondary) at the position of the cursed unit, triggered by the curse; the secondary
    /// takes the enemies around that point. Return(): the tick is the script's. Nothing for any other effect, and for a
    /// curse whose caster is not found.
    SpellHandlerOutcome<void> ElementsTicked(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != ELEMENTS_TICK || !ctx.dummy || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const secondary = Warlock::JinxSecondary(ctx.caster->Auras().HasAura(JINX_RANK_2), ctx.caster->Auras().HasAura(JINX_RANK_1));
        if (secondary)
        {
            ctx.CastTriggeredAt(ctx.target.Where().X(), ctx.target.Where().Y(), ctx.target.Where().Z(), secondary);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 85547, 86105: the secondary curse's targets, the enemies around the point it is aimed at (the area mode, whichever
    /// of its two effects asks). Each unit that holds the warlock's own Elements leaves the list (Warlock::JinxLeaveOut),
    /// and the list is cut to the talent's number of targets (Warlock::JinxTargetCount) after that, so that the cursed
    /// unit never takes one of the slots. Continue(): the engine makes the cut. Nothing for any other target mode.
    SpellHandlerOutcome<void> SecondaryTargets(SelectTargetsContext& ctx)
    {
        if (ctx.targetMode != TARGET_ALL_ENEMY_IN_AREA_INSTANT)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Warlock::JinxLeaveOut(ctx.targets, ctx.caster.GetObjectGuid());
        if (uint32 const count = Warlock::JinxTargetCount())
        {
            ctx.maxTargets = count;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 18179, 85479: the talent's proc. When his Curse of Weakness hits a living unit (Warlock::JinxWeaknessProcs), the
    /// warlock casts the power aura of the unit's power type (Warlock::JinxPowerAura) at it, triggered by the talent, with
    /// the percent of the talent's second effect as its points. FAILED, with nothing cast, for any other event, for the
    /// second effect (which has no class mask, so only a damaging hit reaches it, never the Weakness's), for a unit whose power is none of the four (mana among them) and for
    /// a talent with no percent; OK once the aura is cast. The Weakness that misses procs nothing: the engine's proc
    /// events for a miss do not reach an aura with no event data.
    ProcOutcome JinxProcs(OnProcContext& ctx)
    {
        uint32 const procSpell = ctx.procSpell ? ctx.procSpell->ID : 0;
        if (!ctx.victim || !Warlock::JinxWeaknessProcs(ctx.effIndex, procSpell, ctx.victim->IsAlive()))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        uint32 const powerAura = Warlock::JinxPowerAura(ctx.victim->GetPowerType());
        int32 const percent = ctx.aura.Amount(JINX_PERCENT_EFFECT);
        if (!powerAura || percent <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { percent, 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(*ctx.victim, powerAura, basePoints)
                                   ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 702: Curse of Weakness leaves its target, by any removal: the four power auras the warlock put on it go. They are
    /// found by the guid of the curse's caster, so a warlock who is not found leaves none behind.
    SpellHandlerOutcome<void> WeaknessRemoved(AuraRemoveContext& ctx)
    {
        for (uint32 powerAura : POWER_AURAS)
        {
            ctx.target.Auras().RemoveAurasByCasterSpell(powerAura, ctx.aura.CasterGuid());
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterJinx(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PeriodicTickHook>(registry, ELEMENTS_IDS, &ElementsTicked) +
           RegisterRanks<SelectTargetsHook>(registry, SECONDARY_IDS, &SecondaryTargets) +
           RegisterRanks<OnProcHook>(registry, JINX_IDS, &JinxProcs) +
           RegisterRanks<AuraRemoveHook>(registry, WEAKNESS_IDS, &WeaknessRemoved);
}

uint32 Warlock::JinxSecondary(bool rank2, bool rank1)
{
    if (rank2)
    {
        return SECONDARY_RANK_2;
    }
    return rank1 ? SECONDARY_RANK_1 : 0;
}

uint32 Warlock::JinxPowerAura(Powers power)
{
    switch (power)
    {
        case POWER_RAGE:
            return POWER_AURAS[0];
        case POWER_ENERGY:
            return POWER_AURAS[1];
        case POWER_RUNIC_POWER:
            return POWER_AURAS[2];
        case POWER_FOCUS:
            return POWER_AURAS[3];
        default:
            return 0;
    }
}

std::size_t Warlock::JinxPowerAuraCount()
{
    return sizeof(POWER_AURAS) / sizeof(POWER_AURAS[0]);
}

uint32 Warlock::JinxPowerAuraAt(std::size_t index)
{
    return index < JinxPowerAuraCount() ? POWER_AURAS[index] : 0;
}

uint32 Warlock::JinxTargetCount()
{
    SpellEntry const* talent = sSpellStore.LookupEntry(JINX_RANK_1);
    int32 const count = talent ? talent->CalculateSimpleValue(JINX_TARGETS_EFFECT) : 0;
    return count > 0 ? uint32(count) : 0;
}

uint32 Warlock::JinxLeaveOut(std::list<Unit*>& targets, ObjectGuid const& warlock)
{
    uint32 left = 0;
    for (std::list<Unit*>::iterator itr = targets.begin(); itr != targets.end();)
    {
        if (*itr && (*itr)->Auras().GetSpellAuraHolder(ELEMENTS, warlock))
        {
            itr = targets.erase(itr);
            ++left;
        }
        else
        {
            ++itr;
        }
    }
    return left;
}

bool Warlock::JinxWeaknessProcs(SpellEffectIndex effect, uint32 procSpellId, bool victimAlive)
{
    return effect == JINX_PROC_EFFECT && procSpellId == WEAKNESS && victimAlive;
}
