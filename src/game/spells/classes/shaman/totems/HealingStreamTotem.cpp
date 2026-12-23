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

#include "spells/classes/shaman/totems/HealingStreamTotem.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <cstdint>

namespace
{
    /// Healing Stream Totem's tick (52041): a dummy effect that hits each party member within 30 yards of the totem.
    uint32 const HEALING_STREAM_TICK[] = { 52041 };
    /// Healing Stream (5672): the aura the totem casts at itself; it triggers the tick every 2 seconds.
    uint32 const HEALING_STREAM_AURA = 5672;
    /// The heal the tick casts at each party member.
    uint32 const HEALING_STREAM_HEAL = 52042;
    /// Soothing Rains, the better rank first: the percent its effect 0 adds to the totem's heal (25 and 50).
    uint32 const SOOTHING_RAINS[] = { 16205, 16187 };

    /// The percent Soothing Rains adds to the totem's heal: the amount of effect 0 of the best rank `shaman` holds.
    int32 SoothingRainsPercent(Unit const& shaman)
    {
        for (uint32 rank : SOOTHING_RAINS)
        {
            if (SpellAuraHolder* holder = shaman.Auras().GetSpellAuraHolder(rank))
            {
                return AuraHandle(*holder).Amount(EFFECT_INDEX_0);
            }
        }
        return 0;
    }

    /// 52041 effect 0: the totem casts the heal 52042 at the party member it hit, for the tick's amount
    /// (Shaman::HealingStreamAmount): the base is the amount of the totem's own 5672 aura (52041's own value, 6, when it
    /// holds none), plus 0.0827 of the shaman's healing power (Shaman::HealingStreamShare), with his healing-done
    /// percents on the sum (UnitCombat::SpellHealingBonusDone for 5672), and Soothing Rains raises the whole. The
    /// heal's own spell is of no damage class and takes no bonus of its own. A totem with no owner heals for the base
    /// alone. Return(): the effect is the script's.
    SpellHandlerOutcome<void> HealingStreamTick(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 base = ctx.value;
        if (SpellAuraHolder* holder = ctx.caster.Auras().GetSpellAuraHolder(HEALING_STREAM_AURA))
        {
            base = AuraHandle(*holder).Amount(EFFECT_INDEX_0);
        }
        int32 withBonus = base;
        int32 soothing = 0;
        if (Unit* owner = ctx.caster.GetOwner())
        {
            if (SpellEntry const* stream = sSpellStore.LookupEntry(HEALING_STREAM_AURA))
            {
                // The spell power share (5672 effect 0's coefficient, 0.0827: the text's $SP*0.0827) sits on a
                // periodic-trigger effect, which UnitCombat::SpellHealingBonusDone does not read
                // (EffectBonusCoefficient counts heal effects only; 5672 has no spell_bonus_data row since 22.16.004):
                // it is added to the base here, scaled as the engine scales a coefficient, and the done call puts the
                // shaman's healing-done percents on the sum.
                withBonus = int32(owner->Combat().SpellHealingBonusDone(ctx.target, stream, base + Shaman::HealingStreamShare(*owner, *stream), HEAL));
            }
            soothing = SoothingRainsPercent(*owner);
        }
        int32 const points[MAX_EFFECT_INDEX] = { Shaman::HealingStreamAmount(withBonus, soothing), 0, 0 };
        ctx.CastTriggered(*ctx.target, HEALING_STREAM_HEAL, points);
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Shaman::RegisterHealingStreamTotem(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DummyEffectHook>(registry, HEALING_STREAM_TICK, &HealingStreamTick);
}

int32 Shaman::HealingStreamShare(Unit& owner, SpellEntry const& stream)
{
    SpellEffectEntry const* effect = stream.GetSpellEffect(EFFECT_INDEX_0);
    if (!effect)
    {
        return 0;
    }
    float coefficient = effect->EffectBonusCoefficient;
    SpellScalingEntry const* scaling = stream.GetSpellScaling();
    if (scaling && scaling->IsScalableEffect(EFFECT_INDEX_0))
    {
        coefficient *= SpellScalingMultiplier(scaling, owner.getLevel());
    }
    return int32(owner.Combat().SpellBaseHealingBonusDone(SpellSchoolMask(stream.SchoolMask)) * coefficient);
}

int32 Shaman::HealingStreamAmount(int32 withBonus, int32 soothingRainsPercent)
{
    if (withBonus <= 0)
    {
        return 0;
    }
    int64_t const raised = int64_t(withBonus) * (100 + soothingRainsPercent) / 100;
    return raised > INT32_MAX ? INT32_MAX : int32(raised);
}
