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

#include "spells/classes/paladin/protection/SealOfRighteousness.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const SEAL_OF_RIGHTEOUSNESS = 20154;
    /// The strike the seal casts: one Holy damage effect. With Seals of Command it casts the copy that hits every
    /// enemy within 8 yards of the paladin (the same base points and school), in its place.
    uint32 const SEAL_OF_RIGHTEOUSNESS_STRIKE = 25742;
    uint32 const SEAL_OF_RIGHTEOUSNESS_AREA_STRIKE = 101423;

    /// The shares of attack power and spell power in the strike's damage, from 20154's text:
    /// $MWS*(0.011*$AP+0.022*$SPH).
    float const ATTACK_POWER_SHARE = 0.011f;
    float const SPELL_POWER_SHARE = 0.022f;

    /// 20154 effect 0: casts the strike at the victim with the damage of the text (the strike that hits every enemy
    /// in melee range when the caster holds Seals of Command), then the strike of Seals of Command itself. The other
    /// two effects (the expertise, the judgement's dummy) fail the proc.
    ProcOutcome SealOfRighteousnessProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] =
        {
            Paladin::SealOfRighteousnessDamage(ctx.caster.GetAttackTime(BASE_ATTACK),
                                               ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK),
                                               ctx.caster.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY)),
            0, 0
        };
        uint32 const strike = Paladin::SealOfRighteousnessStrike(ctx.caster.Auras().HasAura(Paladin::SEALS_OF_COMMAND));
        if (!ctx.CastTriggered(*ctx.victim, strike, basePoints))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Paladin::StrikeSealsOfCommand(ctx);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Paladin::RegisterSealOfRighteousness(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, SEAL_OF_RIGHTEOUSNESS, &SealOfRighteousnessProc) ? 1 : 0;
}

uint32 Paladin::SealOfRighteousnessStrike(bool sealsOfCommand)
{
    return sealsOfCommand ? SEAL_OF_RIGHTEOUSNESS_AREA_STRIKE : SEAL_OF_RIGHTEOUSNESS_STRIKE;
}

int32 Paladin::SealOfRighteousnessDamage(uint32 weaponSpeedMs, float attackPower, int32 spellPower)
{
    float const speed = float(weaponSpeedMs) / 1000.0f;
    float const holy = float(std::max(spellPower, 0));
    return int32(speed * (ATTACK_POWER_SHARE * attackPower + SPELL_POWER_SHARE * holy));
}
