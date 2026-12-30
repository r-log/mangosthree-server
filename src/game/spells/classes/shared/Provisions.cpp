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

#include "spells/classes/shared/Provisions.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const DRAGON_FEAST = 87763;
    uint32 const SEAFOOD_FEAST = 87806;
    uint32 const BARBECUE_FEAST = 87916;
    uint32 const FLASK_OF_BATTLE = 92679;
    uint32 const ANTI_VENOM = 7932;
    uint32 const STRONG_ANTI_VENOM = 7933;
    uint32 const POWERFUL_ANTI_VENOM = 23786;

    /// The primary talent trees (TalentTab.dbc) that the roles depend on.
    uint32 const BLOOD = 398;
    uint32 const PROTECTION_PALADIN = 839;
    uint32 const PROTECTION_WARRIOR = 845;
    uint32 const HOLY_PALADIN = 831;
    uint32 const ENHANCEMENT = 263;
    uint32 const FERAL = 750;

    /// Eating from a feast: the food of the eater's role, by the script effect.
    SpellHandlerOutcome<void> EatFeast(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target || ctx.target->GetTypeId() != TYPEID_PLAYER)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Shared::ProvisionRole const role = Shared::ProvisionRoleOf(
            ctx.target->getClass(), Spells::ActiveSpecialization(*ctx.target).primaryTree);
        ctx.CastTriggered(*ctx.target, Shared::FeastFood(ctx.spell.ID, role));
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Anti-Venom: the target is cured of the poisons of the level its text names and below.
    SpellHandlerOutcome<void> CurePoisons(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const level = Shared::AntiVenomLevel(ctx.spell.ID);
        for (uint32 poison : HarmfulAurasUpToLevel(*ctx.target, DISPEL_POISON, level))
        {
            ctx.RemoveAura(*ctx.target, poison);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Flask of Battle: the flask of the drinker's role.
    SpellHandlerOutcome<void> DrinkBattleFlask(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || ctx.caster.GetTypeId() != TYPEID_PLAYER)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Shared::ProvisionRole const role = Shared::ProvisionRoleOf(
            ctx.caster.getClass(), Spells::ActiveSpecialization(ctx.caster).primaryTree);
        ctx.CastTriggered(ctx.caster, Shared::BattleFlask(role, ctx.caster.GetShapeshiftForm() == FORM_BEAR));
        return SpellHandlerOutcome<void>::Continue();
    }
}

Shared::ProvisionRole Shared::ProvisionRoleOf(uint8 classId, uint32 primaryTree)
{
    if (primaryTree == BLOOD || primaryTree == PROTECTION_PALADIN || primaryTree == PROTECTION_WARRIOR)
    {
        return ProvisionRole::PlateTank;
    }
    switch (classId)
    {
        case CLASS_WARRIOR:
        case CLASS_DEATH_KNIGHT:
            return ProvisionRole::Strength;
        case CLASS_PALADIN:
            return primaryTree == HOLY_PALADIN ? ProvisionRole::Intellect : ProvisionRole::Strength;
        case CLASS_HUNTER:
        case CLASS_ROGUE:
            return ProvisionRole::Agility;
        case CLASS_SHAMAN:
            return primaryTree == ENHANCEMENT ? ProvisionRole::Agility : ProvisionRole::Intellect;
        case CLASS_DRUID:
            return primaryTree == FERAL ? ProvisionRole::Agility : ProvisionRole::Intellect;
        default:
            return ProvisionRole::Intellect;
    }
}

uint32 Shared::FeastFood(uint32 feastSpell, ProvisionRole role)
{
    bool const seafood = feastSpell == SEAFOOD_FEAST;
    switch (role)
    {
        case ProvisionRole::Strength:
            return seafood ? 87584 : 87544;
        case ProvisionRole::Agility:
            return seafood ? 87586 : 87566;
        case ProvisionRole::PlateTank:
            return seafood ? 87601 : 87577;
        default:
            return seafood ? 87587 : 87567;
    }
}

uint32 Shared::AntiVenomLevel(uint32 spell)
{
    switch (spell)
    {
        case ANTI_VENOM:
            return 25;
        case STRONG_ANTI_VENOM:
            return 35;
        case POWERFUL_ANTI_VENOM:
            return 60;
        default:
            return 0;
    }
}

uint32 Shared::BattleFlask(ProvisionRole role, bool bearForm)
{
    if (bearForm || role == ProvisionRole::PlateTank)
    {
        return 92729;                                       // Flask of Steelskin
    }
    switch (role)
    {
        case ProvisionRole::Strength:
            return 92731;                                   // Flask of Titanic Strength
        case ProvisionRole::Agility:
            return 92725;                                   // Flask of the Winds
        default:
            return 92730;                                   // Flask of the Draconic Mind
    }
}

uint32 Shared::RegisterProvisions(SpellHandlerRegistry& registry)
{
    RegisterScript<DummyEffectHook>(registry, DRAGON_FEAST, &EatFeast);
    RegisterScript<DummyEffectHook>(registry, SEAFOOD_FEAST, &EatFeast);
    RegisterScript<DummyEffectHook>(registry, BARBECUE_FEAST, &EatFeast);
    RegisterScript<DummyEffectHook>(registry, FLASK_OF_BATTLE, &DrinkBattleFlask);
    RegisterScript<DummyEffectHook>(registry, ANTI_VENOM, &CurePoisons);
    RegisterScript<DummyEffectHook>(registry, STRONG_ANTI_VENOM, &CurePoisons);
    RegisterScript<DummyEffectHook>(registry, POWERFUL_ANTI_VENOM, &CurePoisons);
    return 7;
}
