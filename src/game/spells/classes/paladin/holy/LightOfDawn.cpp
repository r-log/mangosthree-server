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

#include "spells/classes/paladin/holy/LightOfDawn.h"
#include "spells/classes/paladin/holy/WordOfGlory.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "data/world/DisableMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <algorithm>
#include <list>

namespace
{
    /// Light of Dawn: effect 0 the heal at the friends of a frontal cone, effect 1 the same heal at the caster.
    uint32 const LIGHT_OF_DAWN = 85222;

    /// Glyph of Light of Dawn: its first effect (a dummy aura) holds the places it takes away from the heal's targets
    /// (2); its second is the +25 percent of the heal, an engine spell modifier.
    uint32 const GLYPH_OF_LIGHT_OF_DAWN = 54940;

    /// The members other than the paladin the heal reaches: "the 5 most injured group targets (including self)" (the
    /// 4.0.3a text; 6 since 4.3.0, where the client's text reads "up to 6 (4 with the glyph)": the paladin's own second
    /// effect makes the sixth). The client's data holds the number in the text alone.
    int32 const MEMBERS_HEALED = 5;

    /// Every member of a raid and every pet: twice the largest raid (40 members), the count that keeps them all.
    uint32 const ALL_MEMBERS_AND_PETS = 80;

    /// 85222 effect 0, once the cone's friends are found (the places are filled with the units the cast can take,
    /// Paladin::LightOfDawnCanTake, so that a member behind a wall takes none): the members of the caster's raid or party and their pets
    /// within the cone, the most injured first, without the caster (his own effect heals him), cut to the places the
    /// heal has. The engine's pick of the raid or party (SelectTargetsContext::RaidOrPartyByHealthWithPets) is made
    /// around the caster, not around a unit the cast names, so that a client that names a friend cannot shift it; the
    /// cone's own list is kept to keep, of that pick in its order, the units the cone holds.
    SpellHandlerOutcome<void> LightOfDawnTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        std::list<Unit*> const inCone(ctx.targets);
        ctx.castTarget = NULL;
        ctx.RaidOrPartyByHealthWithPets(ALL_MEMBERS_AND_PETS);

        int32 glyphCut = 0;
        if (SpellAuraHolder* glyph = ctx.caster.Auras().GetSpellAuraHolder(GLYPH_OF_LIGHT_OF_DAWN))
        {
            glyphCut = AuraHandle(*glyph).Amount(EFFECT_INDEX_0);
        }
        uint32 const places = Paladin::LightOfDawnOthers(glyphCut);

        std::list<Unit*> kept;
        for (std::list<Unit*>::const_iterator itr = ctx.targets.begin();
             itr != ctx.targets.end() && kept.size() < places; ++itr)
        {
            if (*itr != &ctx.caster && std::find(inCone.begin(), inCone.end(), *itr) != inCone.end() &&
                Paladin::LightOfDawnCanTake(ctx.caster, **itr, ctx.spell))
            {
                kept.push_back(*itr);
            }
        }
        ctx.targets.swap(kept);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85222 either effect: the charges the cast spent go into the cast's word, as Word of Glory's do.
    SpellHandlerOutcome<void> LightOfDawnValue(EffectValueContext& ctx)
    {
        ctx.SetCastWord(int32(Paladin::WordOfGloryCharges(ctx.UsedHolyPower())));
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85222, each heal's done step: the done total takes the charges of the cast's word, over the base and the spell
    /// power share together.
    SpellHandlerOutcome<void> LightOfDawnDone(DamageDoneContext& ctx)
    {
        ctx.doneTotalMod = Paladin::WordOfGloryDone(ctx.doneTotalMod, ctx.CastWord());
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85222 as it goes off, after the cost is taken: the cast uses up the caster's Divine Purpose.
    SpellHandlerOutcome<void> LightOfDawnLaunch(LaunchContext& ctx)
    {
        Paladin::SpendDivinePurpose(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterLightOfDawn(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<SelectTargetsHook>(registry, LIGHT_OF_DAWN, &LightOfDawnTargets) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, LIGHT_OF_DAWN, &LightOfDawnValue) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, LIGHT_OF_DAWN, &LightOfDawnDone) ? 1 : 0;
    rows += RegisterScript<LaunchHook>(registry, LIGHT_OF_DAWN, &LightOfDawnLaunch) ? 1 : 0;
    return rows;
}

bool Paladin::LightOfDawnCanTake(Unit const& caster, Unit const& unit, SpellEntry const& spell)
{
    if (&unit == &caster)
    {
        return true;
    }
    // Spell::CheckTarget's refusals before the heal: a unit that cannot be attacked or selected is refused, except the
    // caster's own pet or charm; the transport exception of a vehicle's passenger is not mirrored
    if (unit.GetCharmerOrOwnerGuid() != caster.GetObjectGuid() &&
        (unit.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) ||
         unit.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE)))
    {
        return false;
    }
    // then its line of sight test, unless the spell ignores sight
    bool const ignoresSight = spell.HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS) ||
                              DisableMgr::IsLineOfSightIgnoredFor(spell.ID);
    return ignoresSight || HasLineOfSight(unit, caster);
}

uint32 Paladin::LightOfDawnOthers(int32 glyphCut)
{
    int32 const cut = glyphCut > 0 ? glyphCut : 0;
    return cut >= MEMBERS_HEALED ? 0 : uint32(MEMBERS_HEALED - cut);
}
