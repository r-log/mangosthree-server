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

#include "spells/classes/shaman/enhancement/LavaLash.h"
#include "spells/classes/shaman/enhancement/StaticShock.h"
#include "spells/data/SpellMgr.h"
#include "entities/Unit.h"
#include "entities/Item.h"
#include "DBCStores.h"

#include <algorithm>
#include <cstddef>
#include <list>
#include <utility>
#include <vector>

namespace
{
    uint32 const LAVA_LASH = 60103;

    /// The Flametongue enchantment (8024's effect 0), as FlametongueWeapon.cpp tests it.
    uint32 const FLAMETONGUE_ENCHANTMENT = 5;

    /// Flame Shock: the aura Improved Lava Lash spreads.
    uint32 const FLAME_SHOCK = 8050;
    /// Searing Flames' DoT: the stacks Lava Lash raises its damage by and ends.
    uint32 const SEARING_FLAMES_DOT = 77661;
    /// Improved Lava Lash, ranks 2 and 1: effect 1 holds the percent a stack adds.
    uint32 const IMPROVED_LAVA_LASH_RANKS[] = { 77701, 77700 };

    /// The spread's reach, from Improved Lava Lash's text, "spreads your Flame Shock from the target to up to 4 enemies
    /// within 12 yards": the client data holds no effect for either number.
    float const SPREAD_RADIUS = 12.0f;
    uint32 const SPREAD_TARGETS = 4;

    /// The percent a Searing Flames stack adds: effect 1 of the highest rank of Improved Lava Lash `caster` holds; 0
    /// with none.
    int32 PercentPerStack(Unit const& caster)
    {
        for (uint32 rank : IMPROVED_LAVA_LASH_RANKS)
        {
            if (caster.HasAura(rank))
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(rank);
                return spell ? spell->CalculateSimpleValue(EFFECT_INDEX_1) : 0;
            }
        }
        return 0;
    }

    /// Whether `caster` holds a rank of Improved Lava Lash.
    bool HoldsImprovedLavaLash(Unit const& caster)
    {
        for (uint32 rank : IMPROVED_LAVA_LASH_RANKS)
        {
            if (caster.HasAura(rank))
            {
                return true;
            }
        }
        return false;
    }

    /// The stacks of Searing Flames the shaman `caster` holds on `victim`; 0 with none.
    uint32 SearingFlamesStacks(Unit const& victim, Unit const& caster)
    {
        SpellAuraHolder* holder = victim.GetSpellAuraHolder(SEARING_FLAMES_DOT, caster.GetObjectGuid());
        return holder ? AuraHandle(*holder).Stacks() : 0;
    }

    /// Whether `unit` is under a control effect: a stun (sleep and banish are stuns too), a fear, a charm, a
    /// confusion (polymorph), a possession or a root. The engine has no predicate for it.
    bool UnderControl(Unit const& unit)
    {
        return unit.HasAuraType(SPELL_AURA_MOD_STUN) || unit.HasAuraType(SPELL_AURA_MOD_FEAR) ||
               unit.HasAuraType(SPELL_AURA_MOD_CHARM) || unit.HasAuraType(SPELL_AURA_MOD_CONFUSE) ||
               unit.HasAuraType(SPELL_AURA_MOD_POSSESS) || unit.HasAuraType(SPELL_AURA_MOD_ROOT);
    }

    /// 60103: the cast is refused without an off-hand weapon.
    SpellHandlerOutcome<SpellCastResult> LavaLashCheck(CheckCastContext& ctx)
    {
        bool const offHandWeapon = ctx.caster.GetWeaponForAttack(OFF_ATTACK, true, true) != NULL;
        if (!Shaman::LavaLashCastable(offHandWeapon))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// 60103: the hit deals effect 1's percent more (40) when the off-hand weapon holds Flametongue, and Improved Lava
    /// Lash's percent for each stack of the caster's Searing Flames on the victim, in one sum.
    SpellHandlerOutcome<void> LavaLashDamage(DamageDoneContext& ctx)
    {
        Item* weapon = ctx.caster.GetWeaponForAttack(OFF_ATTACK, true, true);
        bool const flametongue = weapon && weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT) == FLAMETONGUE_ENCHANTMENT;
        SpellEffectEntry const* bonusEffect = ctx.spell.GetSpellEffect(EFFECT_INDEX_1);
        int32 const percent = bonusEffect ? bonusEffect->CalculateSimpleValue() : 0;
        ctx.doneTotalMod *= Shaman::LavaLashBonus(flametongue, percent, SearingFlamesStacks(ctx.victim, ctx.caster),
                                                  PercentPerStack(ctx.caster));
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 60103: the hit ends the caster's Searing Flames on the target; with Improved Lava Lash it spreads his Flame Shock
    /// from the target to the four nearest enemies around it that hold none of his and are under no control: each copy
    /// a Flame Shock cast that neither waits on nor starts his shock cooldowns. Static Shock's roll follows.
    SpellHandlerOutcome<void> LavaLashHit(AfterHitContext& ctx)
    {
        if (!ctx.heal)
        {
            if (SpellAuraHolder* flames = ctx.target.GetSpellAuraHolder(SEARING_FLAMES_DOT, ctx.caster.GetObjectGuid()))
            {
                AuraHandle(*flames).Remove(AURA_REMOVE_BY_DEFAULT);
            }

            if (ctx.target.IsAlive() && HoldsImprovedLavaLash(ctx.caster) &&
                ctx.target.GetSpellAuraHolder(FLAME_SHOCK, ctx.caster.GetObjectGuid()))
            {
                std::list<Unit*> around;
                ctx.EnemiesAround(ctx.target, SPREAD_RADIUS, around);
                std::vector<std::pair<float, Unit*> > ranked;
                for (Unit* unit : around)
                {
                    bool const holdsHisShock = unit && unit->GetSpellAuraHolder(FLAME_SHOCK, ctx.caster.GetObjectGuid());
                    if (unit && Shaman::SpreadTakes(holdsHisShock, UnderControl(*unit), unit == &ctx.target))
                    {
                        ranked.push_back(std::make_pair(ctx.target.Where().DistanceTo(unit->Where()), unit));
                    }
                }
                std::stable_sort(ranked.begin(), ranked.end(),
                                 [](std::pair<float, Unit*> const& a, std::pair<float, Unit*> const& b)
                                 { return a.first < b.first; });
                for (std::size_t i = 0; i < ranked.size() && i < Shaman::SpreadCount(); ++i)
                {
                    ctx.CastTriggeredKeepingCooldowns(*ranked[i].second, FLAME_SHOCK);
                }
            }
        }
        Shaman::StaticShockOnHit(ctx, 1);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 8050: a copy Lava Lash's spread casts applies the DoT alone; its direct damage is skipped.
    SpellHandlerOutcome<void> FlameShockCopy(PreHitContext& ctx)
    {
        if (ctx.triggeredBySpell == LAVA_LASH)
        {
            ctx.SkipEffect(EFFECT_INDEX_0);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterLavaLash(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckCastHook>(registry, LAVA_LASH, &LavaLashCheck) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, LAVA_LASH, &LavaLashDamage) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, LAVA_LASH, &LavaLashHit) ? 1 : 0;
    rows += RegisterScript<PreHitHook>(registry, FLAME_SHOCK, &FlameShockCopy) ? 1 : 0;
    return rows;
}

float Shaman::LavaLashBonus(bool flametongueOffHand, int32 percent, uint32 stacks, int32 perStack)
{
    return float(100 + (flametongueOffHand ? percent : 0) + perStack * int32(stacks)) / 100.0f;
}

bool Shaman::LavaLashCastable(bool offHandWeapon)
{
    return offHandWeapon;
}

bool Shaman::SpreadTakes(bool holdsHisShock, bool controlled, bool isTarget)
{
    return !holdsHisShock && !controlled && !isTarget;
}

uint32 Shaman::SpreadCount()
{
    return SPREAD_TARGETS;
}
