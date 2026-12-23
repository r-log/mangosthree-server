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

#include "spells/classes/warrior/protection/ShieldSpecialization.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The one effect of Spell Reflection (23920), the aura that reflects.
    SpellEffectIndex const REFLECT_EFFECT = EFFECT_INDEX_0;

    /// The effect of each rank that casts the energize of a block (aura 42, its trigger spell).
    SpellEffectIndex const BLOCK_EFFECT = EFFECT_INDEX_1;

    /// The energize's effect that holds the rage.
    SpellEffectIndex const RAGE_EFFECT = EFFECT_INDEX_0;

    /// The energize the rank of Shield Specialization he holds casts on a block, read from the rank's effect 1; NULL
    /// when he holds no rank or the data names none.
    SpellEntry const* HeldEnergize(Unit const& owner)
    {
        uint32 const rank = Warrior::ShieldSpecializationRank(owner.Auras().HasAura(Warrior::SHIELD_SPECIALIZATION_RANK_1),
                                                              owner.Auras().HasAura(Warrior::SHIELD_SPECIALIZATION_RANK_2),
                                                              owner.Auras().HasAura(Warrior::SHIELD_SPECIALIZATION_RANK_3));
        SpellEntry const* talent = rank ? sSpellStore.LookupEntry(rank) : NULL;
        SpellEffectEntry const* effect = talent ? talent->GetSpellEffect(BLOCK_EFFECT) : NULL;
        return effect && effect->EffectTriggerSpell ? sSpellStore.LookupEntry(effect->EffectTriggerSpell) : NULL;
    }

    /// 23920 (Spell Reflection), its aura effect, at the event of a reflected spell (PROC_EX_REFLECT): the energize of
    /// the rank of Shield Specialization he holds is cast at him, triggered, with four times the rage a block pays.
    /// Continue(): the engine's handler is the one that spends the charge, so the rows' masks and the charge stay its.
    ProcOutcome ReflectPays(OnProcContext& ctx)
    {
        if (ctx.effIndex != REFLECT_EFFECT || !(ctx.procEx & PROC_EX_REFLECT))
        {
            return ProcOutcome::Continue();
        }
        SpellEntry const* energize = HeldEnergize(ctx.caster);
        if (!energize)
        {
            return ProcOutcome::Continue();
        }
        int32 const basePoints[MAX_EFFECT_INDEX] =
        {
            Warrior::ShieldSpecializationReflect(energize->CalculateSimpleValue(RAGE_EFFECT)), 0, 0
        };
        ctx.CastTriggered(ctx.caster, energize->ID, basePoints);
        return ProcOutcome::Continue();
    }
}

uint32 Warrior::RegisterShieldSpecialization(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, Warrior::SPELL_REFLECTION, &ReflectPays) ? 1 : 0;
}

int32 Warrior::ShieldSpecializationReflect(int32 blockRage)
{
    return blockRage * SHIELD_SPECIALIZATION_REFLECT_FACTOR;
}

uint32 Warrior::ShieldSpecializationRank(bool holdsRank1, bool holdsRank2, bool holdsRank3)
{
    if (holdsRank3)
    {
        return SHIELD_SPECIALIZATION_RANK_3;
    }
    if (holdsRank2)
    {
        return SHIELD_SPECIALIZATION_RANK_2;
    }
    return holdsRank1 ? SHIELD_SPECIALIZATION_RANK_1 : 0;
}
