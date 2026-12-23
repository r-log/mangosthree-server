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

#include "spells/classes/paladin/protection/SealOfJustice.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const SEAL_OF_JUSTICE = 20164;
    /// The strike the seal casts: the snare and the Holy damage.
    uint32 const SEAL_OF_JUSTICE_STRIKE = 20170;

    /// The shares of attack power and spell power in the strike's damage, from 20164's text:
    /// $MWS*(0.005*$AP+0.01*$SPH).
    float const ATTACK_POWER_SHARE = 0.005f;
    float const SPELL_POWER_SHARE = 0.01f;

    /// 20164: an attack the seal strikes with casts the strike at the victim, then the strike of Seals of Command when
    /// the caster holds the talent; any other event fails the proc. The strike is cast here, so the aura's own trigger
    /// spell (the dummy path's default cast) is never reached.
    ProcOutcome SealOfJusticeProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim || !Paladin::IsSealTriggerAttack(ctx.procSpell, ctx.procFlag))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (!ctx.CastTriggered(*ctx.victim, SEAL_OF_JUSTICE_STRIKE))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Paladin::StrikeSealsOfCommand(ctx);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// 20170 effect 1, the damage: the weapon's speed times the shares of his attack power and Holy spell power.
    SpellHandlerOutcome<void> SealOfJusticeValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.value = Paladin::SealOfJusticeDamage(ctx.caster.GetAttackTime(BASE_ATTACK),
                                                 ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK),
                                                 ctx.caster.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY));
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterSealOfJustice(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<OnProcHook>(registry, SEAL_OF_JUSTICE, &SealOfJusticeProc) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, SEAL_OF_JUSTICE_STRIKE, &SealOfJusticeValue) ? 1 : 0;
    return rows;
}

int32 Paladin::SealOfJusticeDamage(uint32 weaponSpeedMs, float attackPower, int32 spellPower)
{
    float const speed = float(weaponSpeedMs) / 1000.0f;
    float const holy = float(std::max(spellPower, 0));
    return int32(speed * (ATTACK_POWER_SHARE * attackPower + SPELL_POWER_SHARE * holy));
}
