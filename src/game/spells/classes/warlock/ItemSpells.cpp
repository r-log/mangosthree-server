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

#include "spells/classes/warlock/ItemSpells.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Cheat Death: the proc effect of an item.
    uint32 const CHEAT_DEATH[] = { 28845 };

    /// The three bonuses of the warlock's family that item sets give in the client's data (Shadowflame 37377, Shadowflame
    /// Hellfire and Rain of Fire 39437 and Pet Healing 37381): dummy auras on the wearer, which cast the spell each names.
    uint32 const SHADOWFLAME[] = { 37377 };
    uint32 const SHADOWFLAME_HELLFIRE[] = { 39437 };
    uint32 const PET_HEALING[] = { 37381 };

    /// What each bonus casts: Flameshadow (37379) and Shadowflame (37378) at the unit the event was for, and Health Link
    /// (37382), a heal whose target is the wearer's pet.
    uint32 const FLAMESHADOW = 37379;
    uint32 const SHADOWFLAME_BUFF = 37378;
    uint32 const HEALTH_LINK = 37382;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 28845: the check-proc row: only the hit that takes its holder from at or above a fifth of his maximum health to
    /// below it (Warlock::CheatDeathTakes, read with his health when the event is made) goes on to the engine's own rules,
    /// which cast the healing aura; every other event is refused for the holder.
    SpellHandlerOutcome<bool> CheatDeathCheck(CheckProcContext& ctx)
    {
        bool const takes = Warlock::CheatDeathTakes(ctx.owner.GetHealth(), ctx.owner.GetMaxHealth(), ctx.damage);
        return takes ? SpellHandlerOutcome<bool>::Continue() : SpellHandlerOutcome<bool>::Return(false);
    }

    /// `buff` cast at the other unit of the event, as the engine's dummy-proc handler cast a spell the aura named: FAILED
    /// when the event has no other unit, or it is dead; OK once the cast is made.
    ProcOutcome CastAtVictim(OnProcContext& ctx, uint32 buff)
    {
        if (!ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(ctx.CastTriggered(*ctx.victim, buff) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 37377: the set bonus casts Flameshadow at the other unit of the event.
    ProcOutcome ShadowflameProc(OnProcContext& ctx)
    {
        return CastAtVictim(ctx, FLAMESHADOW);
    }

    /// 39437: the set bonus casts Shadowflame at the other unit of the event.
    ProcOutcome ShadowflameHellfireProc(OnProcContext& ctx)
    {
        return CastAtVictim(ctx, SHADOWFLAME_BUFF);
    }

    /// 37381: the bonus heals the wearer's pet for the aura's percent of the damage (Warlock::PetHealingAmount): the heal
    /// (37382) is cast at the wearer, triggered by the aura, and its target mode finds the pet. FAILED when he has no pet.
    ProcOutcome PetHealingProc(OnProcContext& ctx)
    {
        if (ctx.caster.GetPetGuid().IsEmpty())
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { Warlock::PetHealingAmount(int32(ctx.damage), ctx.triggerAmount), 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(ctx.caster, HEALTH_LINK, basePoints) ? SPELL_AURA_PROC_OK
                                                                                           : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterItemSpells(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, CHEAT_DEATH, &CheatDeathCheck) +
           RegisterRanks<OnProcHook>(registry, SHADOWFLAME, &ShadowflameProc) +
           RegisterRanks<OnProcHook>(registry, SHADOWFLAME_HELLFIRE, &ShadowflameHellfireProc) +
           RegisterRanks<OnProcHook>(registry, PET_HEALING, &PetHealingProc);
}

int32 Warlock::PetHealingAmount(int32 damage, int32 percent)
{
    return int32(int64(damage) * int64(percent) / 100);
}

bool Warlock::CheatDeathTakes(uint32 health, uint32 maxHealth, uint32 damage)
{
    int64 const fifth = int64(maxHealth) / 5;
    return int64(health) >= fifth && int64(health) - int64(damage) < fifth;
}
