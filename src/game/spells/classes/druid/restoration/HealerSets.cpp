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

#include "spells/classes/druid/restoration/HealerSets.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/SpellModMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <iterator>
#include <list>

namespace
{
    uint32 const DREAMWALKER_TICK = 28716;
    uint32 const DREAMWALKER_REFUND = 28719;
    uint32 const DREAMWALKER_HEALTH = 28744;
    uint32 const TOUCH_REFUND = 28847;
    uint32 const MALORNE_HELPFUL = 37288;
    uint32 const MALORNE_HARMFUL = 37295;
    uint32 const TIER6_TRINKET = 40442;
    uint32 const TIER10_FOUR_PIECES = 70664;
    uint32 const REJUVENATION = 774;
    /// The Rejuvenation of the jump: 15 s, a value of 1 and no coefficient of its own. Its implicit targets are the
    /// friends around the unit that casts it.
    uint32 const JUMPED_REJUVENATION = 70691;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The proc casts `spellId` at `to`, when there is one and it may take the cast.
    ProcOutcome Cast(OnProcContext& ctx, Unit* to, uint32 spellId, int32 const* points = NULL)
    {
        if (!to || !ctx.CastTriggered(*to, spellId, points))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// Half of the Rejuvenation ticks restore the healed unit's own power.
    ProcOutcome DreamwalkerTick(OnProcContext& ctx)
    {
        if (!ctx.victim || !ctx.victim->IsAlive() ||
            !Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), DREAMWALKER_TICK, 50.0f))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        switch (ctx.victim->GetPowerType())
        {
            case POWER_MANA:   return Cast(ctx, ctx.victim, 28722);
            case POWER_RAGE:   return Cast(ctx, ctx.victim, 28723);
            case POWER_ENERGY: return Cast(ctx, ctx.victim, 28724);
            default:           return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
    }

    /// The aura's value is the percent of the cost that comes back.
    ProcOutcome DreamwalkerRefund(OnProcContext& ctx)
    {
        if (!ctx.procSpell)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 points[MAX_EFFECT_INDEX] = { Druid::CostRefund(ctx.caster.GetCreateMana(),
                                                             ctx.procSpell->GetManaCostPercentage(),
                                                             ctx.triggerAmount), 0, 0 };
        return Cast(ctx, &ctx.caster, 28742, points);
    }

    ProcOutcome DreamwalkerHealth(OnProcContext& ctx)
    {
        return Cast(ctx, ctx.victim && ctx.victim->IsAlive() ? ctx.victim : NULL, 28750);
    }

    ProcOutcome TouchRefunded(OnProcContext& ctx)
    {
        return Cast(ctx, &ctx.caster, 28848);
    }

    ProcOutcome MalorneMana(OnProcContext& ctx)
    {
        return Cast(ctx, &ctx.caster, 37238);
    }

    /// "Your helpful (harmful) spells have a chance": every spell of the druid's that reaches the client's proc flags,
    /// where the effect's class mask names his form spells only.
    SpellHandlerOutcome<bool> MalorneCheck(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell &&
                                                 ctx.procSpell->GetSpellFamilyName() == SPELLFAMILY_DRUID);
    }

    /// The buff and the chance go by the spell of the event: Starfire, a Rejuvenation or a Mangle.
    ProcOutcome Tier6Trinket(OnProcContext& ctx)
    {
        uint32 buff = 0;
        float chance = 25.0f;
        switch (ctx.procSpell ? ctx.procSpell->ID : 0)
        {
            case 2912:                                      // Starfire
                buff = 40445;
                break;
            case 774: case 64801: case 70691: case 90801:   // Rejuvenation
                buff = 40446;
                break;
            case 33876: case 33878:                         // Mangle
                buff = 40452;
                chance = 40.0f;
                break;
            default:
                return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (!Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), TIER6_TRINKET, chance))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return Cast(ctx, &ctx.caster, buff);
    }

    /// A random friend of `from` within `radius` that it sees and that holds neither Rejuvenation nor the jumped one of
    /// `druid`: the set's text says a new target. NULL when none is left.
    Unit* NewTargetNear(Unit& from, ObjectGuid const& druid, float radius)
    {
        std::list<Unit*> friends;
        MaNGOS::AnyFriendlyUnitInObjectRangeCheck check(&from, radius);
        MaNGOS::UnitListSearcher<MaNGOS::AnyFriendlyUnitInObjectRangeCheck> searcher(friends, check);
        Cell::VisitAllObjects(&from, searcher, radius);
        friends.remove_if([&from, &druid](Unit* unit)
        {
            return unit == &from || !HasLineOfSight(from, *unit) ||
                   unit->Auras().GetSpellAuraHolder(REJUVENATION, druid) ||
                   unit->Auras().GetSpellAuraHolder(JUMPED_REJUVENATION, druid);
        });
        if (friends.empty())
        {
            return NULL;
        }
        std::list<Unit*>::iterator picked = friends.begin();
        std::advance(picked, urand(0, uint32(friends.size()) - 1));
        return *picked;
    }

    /// The healed unit casts the jumped Rejuvenation (70691) on a friend near it that has none of the druid's, as the
    /// druid's cast; it ticks for what the Rejuvenation that healed ticks for.
    ProcOutcome Tier10Jump(OnProcContext& ctx)
    {
        if (!ctx.procSpell || !ctx.victim || ctx.caster.GetTypeId() != TYPEID_PLAYER)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }

        float radius;
        SpellEffectEntry const* effect = ctx.procSpell->GetSpellEffect(EFFECT_INDEX_0);
        if (effect && effect->GetRadiusIndex())
        {
            radius = GetSpellRadius(sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex()));
        }
        else
        {
            radius = GetSpellMaxRange(sSpellRangeStore.LookupEntry(ctx.procSpell->RangeIndex));
        }
        ctx.caster.GetSpellMods()->ApplySpellMod(ctx.procSpell->ID, SPELLMOD_RADIUS, radius);

        Unit* second = NewTargetNear(*ctx.victim, ctx.caster.GetObjectGuid(), radius);
        if (!second)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        SpellAuraHolder* source = ctx.victim->Auras().GetSpellAuraHolder(ctx.procSpell->ID, ctx.caster.GetObjectGuid());
        if (!source)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const tick = AuraHandle(*source).Amount(EFFECT_INDEX_0);
        ctx.CastTriggeredFor(*ctx.victim, *second, ctx.caster, JUMPED_REJUVENATION, NULL);
        SpellAuraHolder* jumped = second->Auras().GetSpellAuraHolder(JUMPED_REJUVENATION, ctx.caster.GetObjectGuid());
        if (jumped)
        {
            AuraHandle(*jumped).SetAmount(EFFECT_INDEX_0, tick);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// 70691 reaches the one unit it was cast at.
    SpellHandlerOutcome<void> JumpReachesOne(SelectTargetsContext& ctx)
    {
        Unit const* chosen = ctx.castTarget;
        ctx.targets.remove_if([chosen](Unit const* unit)
        {
            return unit != chosen;
        });
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::CostRefund(uint32 baseMana, uint32 costPercent, int32 percent)
{
    return percent > 0 ? int32(uint64(baseMana) * costPercent / 100 * percent / 100) : 0;
}

uint32 Druid::RegisterHealerSets(SpellHandlerRegistry& registry)
{
    uint32 const malorne[] = { MALORNE_HELPFUL, MALORNE_HARMFUL };
    uint32 rows = RegisterScript<OnProcHook>(registry, DREAMWALKER_TICK, &DreamwalkerTick) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, DREAMWALKER_REFUND, &DreamwalkerRefund) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, DREAMWALKER_HEALTH, &DreamwalkerHealth) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TOUCH_REFUND, &TouchRefunded) ? 1 : 0;
    rows += RegisterRanks<OnProcHook>(registry, malorne, &MalorneMana);
    rows += RegisterRanks<CheckProcHook>(registry, malorne, &MalorneCheck);
    rows += RegisterScript<SelectTargetsHook>(registry, JUMPED_REJUVENATION, &JumpReachesOne) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TIER6_TRINKET, &Tier6Trinket) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TIER10_FOUR_PIECES, &Tier10Jump) ? 1 : 0;
    return rows;
}
