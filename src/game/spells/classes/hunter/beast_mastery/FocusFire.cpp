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

/**
 * @file FocusFire.cpp
 * @brief Focus Fire: the pet's Frenzy spent on the hunter's ranged haste and the pet's focus, and the light on its
 * button.
 */

#include "spells/classes/hunter/beast_mastery/FocusFire.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/classes/hunter/pets/OwnerPowerShare.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const FOCUS_FIRE = 82692;                    ///< effect 0 the haste of one stack, effect 1 its focus
    uint32 const FOCUS_FIRE_FOCUS = 83468;              ///< the pet's focus
    uint32 const FOCUS_FIRE_READY = 88843;              ///< lights the button
    uint32 const FRENZY_EFFECT = 19615;

    uint32 FrenzyStacks(Unit const& pet)
    {
        SpellAuraHolder* holder = pet.Auras().GetSpellAuraHolder(FRENZY_EFFECT);
        return holder ? AuraHandle(*holder).Stacks() : 0;
    }

    SpellHandlerOutcome<SpellCastResult> NeedsFrenzy(CheckCastContext& ctx)
    {
        Pet* pet = ctx.caster.GetPet();
        bool const living = pet && pet->IsAlive();
        SpellCastResult const result = Hunter::FocusFireRefusal(living, living ? FrenzyStacks(*pet) : 0);
        return result == SPELL_CAST_OK ? SpellHandlerOutcome<SpellCastResult>::Continue()
                                       : SpellHandlerOutcome<SpellCastResult>::Return(result);
    }

    /// The haste is the client's amount for each stack. An aura with no stacks to count (one that is loading) keeps
    /// its amount.
    SpellHandlerOutcome<void> HasteByStacks(AuraAmountContext& ctx)
    {
        Pet* pet = ctx.effIndex == EFFECT_INDEX_0 && ctx.caster ? ctx.caster->GetPet() : NULL;
        if (uint32 const stacks = pet ? FrenzyStacks(*pet) : 0)
        {
            ctx.amount *= int32(stacks);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The stacks go only here, after the haste has counted them.
    SpellHandlerOutcome<void> SpendFrenzy(AfterCastContext& ctx)
    {
        Pet* pet = ctx.caster.GetPet();
        if (uint32 const stacks = pet ? FrenzyStacks(*pet) : 0)
        {
            int32 const points[MAX_EFFECT_INDEX] =
                { int32(stacks) * ctx.spell.CalculateSimpleValue(EFFECT_INDEX_1), 0, 0 };
            ctx.CastTriggered(*pet, FOCUS_FIRE_FOCUS, points);
            pet->Auras().RemoveAurasDueToSpell(FRENZY_EFFECT);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// However the stacks go (spent, run out, or with the pet), the light goes with them.
    SpellHandlerOutcome<void> DarkenButton(AuraRemoveContext& ctx)
    {
        if (Unit* hunter = Hunter::HunterOfPet(ctx.target))
        {
            ctx.RemoveAura(*hunter, FOCUS_FIRE_READY);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

SpellCastResult Hunter::FocusFireRefusal(bool livingPet, uint32 frenzyStacks)
{
    if (!livingPet)
    {
        return SPELL_FAILED_NO_PET;
    }
    return frenzyStacks ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
}

void Hunter::LightFocusFire(Unit& pet)
{
    Unit* hunter = HunterOfPet(pet);
    SpellEntry const* frenzy = sSpellStore.LookupEntry(FRENZY_EFFECT);
    if (hunter && frenzy && hunter->HasSpell(FOCUS_FIRE) && !hunter->Auras().HasAura(FOCUS_FIRE_READY) &&
        FrenzyStacks(pet) == frenzy->GetStackAmount())
    {
        hunter->CastSpell(hunter, FOCUS_FIRE_READY, true);
    }
}

uint32 Hunter::RegisterFocusFire(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckCastHook>(registry, FOCUS_FIRE, &NeedsFrenzy) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, FOCUS_FIRE, &HasteByStacks) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, FOCUS_FIRE, &SpendFrenzy) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, FRENZY_EFFECT, &DarkenButton) ? 1 : 0;
    return rows;
}
