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

#include "spells/classes/rogue/assassination/Envenom.h"
#include "spells/classes/rogue/assassination/Eviscerate.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/Util.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const ENVENOM = 32645;
    uint32 const DEADLY_POISON = 2818;
    /// Its effect 2 is the percent chance that Envenom leaves the doses on the target.
    uint32 const MASTER_POISONER = 58410;

    /// The share of attack power each consumed dose adds: only the spell's text holds it.
    float const ENVENOM_ATTACK_POWER_PER_DOSE = 0.09f;

    bool KeepsDoses(Unit& caster, Unit* target)
    {
        SpellEntry const* talent = sSpellStore.LookupEntry(MASTER_POISONER);
        if (!talent || !caster.Auras().GetSpellAuraHolder(MASTER_POISONER))
        {
            return false;
        }
        int32 const chance = caster.Combat().CalculateSpellDamage(target, talent, EFFECT_INDEX_2);
        return chance > 0 && roll_chance_i(chance);
    }

    /// Only the rogue's own doses count, one for each combo point at most; the damage is made from them before they are
    /// taken.
    SpellHandlerOutcome<void> EnvenomValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target || !ctx.target->IsAlive() ||
            ctx.caster.GetTypeId() != TYPEID_PLAYER)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const points = Spells::ComboPointsOf(ctx.caster);
        if (!points)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ObjectGuid const rogue = ctx.caster.GetObjectGuid();
        uint32 const doses = std::min(Spells::AuraStacksOf(*ctx.target, DEADLY_POISON, rogue), points);
        ctx.value = Rogue::EnvenomDamage(ctx.value, ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK), doses) +
                    Rogue::FinisherItemBonus(ctx.caster, points);
        if (doses && !KeepsDoses(ctx.caster, ctx.target))
        {
            ctx.target->Auras().RemoveAuraHolderFromStack(DEADLY_POISON, doses, rogue);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Rogue::EnvenomDamage(int32 perDose, float attackPower, uint32 doses)
{
    if (!doses)
    {
        return perDose;
    }
    return perDose * int32(doses) + int32(attackPower * ENVENOM_ATTACK_POWER_PER_DOSE * float(doses));
}

uint32 Rogue::RegisterEnvenom(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, ENVENOM, &EnvenomValue) ? 1 : 0;
}
