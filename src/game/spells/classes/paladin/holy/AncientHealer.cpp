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

#include "spells/classes/paladin/holy/AncientHealer.h"
#include "spells/classes/paladin/protection/GuardianOfAncientKings.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PetDeathHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <list>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The creature the Holy form summons (86669's first effect).
    uint32 const HOLY_GUARDIAN = 46499;

    /// The aura the form gives the paladin (86674: a dummy aura, 30 s, the proc flag of a positive spell, 100
    /// percent) and the heal the guardian casts (86678, Light of the Ancient Kings: its first effect heals the unit
    /// it is cast at, its second the allies within 10 yards of that unit).
    uint32 const ANCIENT_HEALER_AURA = 86674;
    uint32 const LIGHT_OF_THE_ANCIENT_KINGS = 86678;

    /// The heals the aura repeats: "your next 5 heals" of the paladin that heal one unit.
    uint32 const REPEATED_HEALS[] =
    {
        633,    // Lay on Hands
        635,    // Holy Light
        19750,  // Flash of Light
        25914,  // Holy Shock's heal
        82326,  // Divine Light
        85673,  // Word of Glory
    };

    /// How many heals the aura repeats.
    int32 const REPEATS = 5;

    /// 86669, once the holder is on the paladin (not at the call before the stacking checks): he casts the aura at
    /// himself, triggered, for the caster of the holder, as the holder's boosts cast.
    SpellHandlerOutcome<void> FormApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            ctx.CastTriggered(ctx.target, ANCIENT_HEALER_AURA);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86669, as the holder leaves the paladin (an expiry, the guardian's death, a map change, his death): the aura
    /// ends with the form, whatever removed it.
    SpellHandlerOutcome<void> FormEnded(AuraRemoveContext& ctx)
    {
        ctx.RemoveAuraOfCaster(ctx.target, ANCIENT_HEALER_AURA);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86669, as its guardian dies (the engine runs the summon spell's row for a guardian as for any pet): the form
    /// ends with it. The owner's own holder is taken off as a cancel, which the end row above answers. A guardian
    /// whose owner is not found, or who holds no form, changes nothing.
    SpellHandlerOutcome<void> GuardianDied(PetDeathContext& ctx)
    {
        if (ctx.owner)
        {
            if (SpellAuraHolder* form =
                    ctx.owner->Auras().GetSpellAuraHolder(Paladin::GUARDIAN_HOLY, ctx.owner->GetObjectGuid()))
            {
                AuraHandle(*form).Remove(AURA_REMOVE_BY_CANCEL);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86674: an event that is not the hit of one of the six heals is dropped (a cast end, a miss, a heal over time,
    /// a heal of another spell, a heal of no amount); the hit of one goes on, accepted, to the proc row. A heal that
    /// healed nothing because the unit was whole counts: the amount is the heal before its overheal.
    SpellHandlerOutcome<bool> HealerCheckProc(CheckProcContext& ctx)
    {
        bool const hit = (ctx.procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
        bool const periodic = (ctx.procFlag & PROC_FLAG_ON_DO_PERIODIC) != 0;
        if (!ctx.procSpell || ctx.damage == 0 || !Paladin::AncientHealerCounts(ctx.procSpell->ID, periodic, hit))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Return(true);
    }

    /// 86674, effect 0: the guardian casts 86678 at the healed unit, triggered by the aura and as its own original
    /// caster (the heal and its threat are the guardian's, not those of the aura's caster), with the whole heal
    /// (after its crit and the healed unit's taken percent, before its absorbs and overheal) as the amount of the
    /// first effect, and the holder counts it; the fifth takes the aura off after its cast. A guardian that is not
    /// found or is dead repeats nothing and counts nothing, and neither does any other effect.
    ProcOutcome HealerProc(OnProcContext& ctx)
    {
        Pet* const guardian = ctx.caster.FindGuardianWithEntry(HOLY_GUARDIAN);
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim || !guardian || !guardian->IsAlive() || ctx.damage == 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        int32 const amount = int32(std::min<uint32>(ctx.damage, uint32(INT32_MAX)));
        int32 const basePoints[MAX_EFFECT_INDEX] = { amount, 0, 0 };
        ctx.CastTriggeredFor(*guardian, *ctx.victim, *guardian, LIGHT_OF_THE_ANCIENT_KINGS, basePoints);

        int32& used = ctx.aura.ScriptWord(EFFECT_INDEX_0);
        ++used;
        if (Paladin::AncientHealerSpent(used))
        {
            // last: the cast above was handed this aura, and nothing of it is touched after it goes
            ctx.aura.Remove(AURA_REMOVE_BY_CANCEL);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// 86678, each hit: the first effect keeps the amount it heals the unit for in the cast's word, and the second
    /// heals each ally around the unit for a tenth of it. The unit is first in the target list, so its first effect
    /// is reckoned before any ally's second.
    SpellHandlerOutcome<void> LightValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.SetCastWord(ctx.value);
        }
        else if (ctx.effIndex == EFFECT_INDEX_1)
        {
            ctx.value = Paladin::AncientHealerShare(ctx.CastWord());
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86678, the second effect's area: the unit the heal is cast at is taken off the list, so that it takes the whole
    /// heal of the first effect and not a tenth more.
    SpellHandlerOutcome<void> LightTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_1 && ctx.castTarget)
        {
            ctx.targets.remove(ctx.castTarget);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterAncientHealer(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, GUARDIAN_HOLY, &FormApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, GUARDIAN_HOLY, &FormEnded) ? 1 : 0;
    rows += RegisterScript<PetDeathHook>(registry, GUARDIAN_HOLY, &GuardianDied) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, ANCIENT_HEALER_AURA, &HealerCheckProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, ANCIENT_HEALER_AURA, &HealerProc) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, LIGHT_OF_THE_ANCIENT_KINGS, &LightValue) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, LIGHT_OF_THE_ANCIENT_KINGS, &LightTargets) ? 1 : 0;
    return rows;
}

bool Paladin::AncientHealerRepeats(uint32 spellId)
{
    return std::find(std::begin(REPEATED_HEALS), std::end(REPEATED_HEALS), spellId) != std::end(REPEATED_HEALS);
}

bool Paladin::AncientHealerCounts(uint32 spellId, bool periodic, bool hit)
{
    return hit && !periodic && AncientHealerRepeats(spellId);
}

int32 Paladin::AncientHealerShare(int32 amount)
{
    return amount > 0 ? amount / 10 : 0;
}

bool Paladin::AncientHealerSpent(int32 used)
{
    return used >= REPEATS;
}
