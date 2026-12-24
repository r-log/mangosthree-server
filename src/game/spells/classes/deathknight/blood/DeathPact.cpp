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

#include "spells/classes/deathknight/blood/DeathPact.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

namespace
{
    /// The yards of the sacrifice: the radius of the kill effect.
    float PactRange(SpellEntry const& spell)
    {
        SpellEffectEntry const* kill = spell.GetSpellEffect(EFFECT_INDEX_1);
        return kill ? GetSpellRadius(sSpellRadiusStore.LookupEntry(kill->GetRadiusIndex())) : 0.0f;
    }

    /// 48743 with no minion to take is refused.
    SpellHandlerOutcome<SpellCastResult> DeathPactCheckCast(CheckCastContext& ctx)
    {
        if (!DeathKnight::PactMinion(ctx.caster, PactRange(ctx.spell)))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_NO_PET);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// The kill effect takes the one minion, whatever the area found.
    SpellHandlerOutcome<void> DeathPactTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.targets.clear();
        if (Unit* minion = DeathKnight::PactMinion(ctx.caster, PactRange(ctx.spell)))
        {
            ctx.targets.push_back(minion);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

Unit* DeathKnight::PactMinion(Unit const& knight, float range)
{
    auto const fits = [&knight, range](Unit const& minion) { return minion.IsAlive() && InReach(minion, knight, range); };

    Pet* pet = knight.GetPet();
    if (pet && pet->GetEntry() == GHOUL_ENTRY && fits(*pet))
    {
        return pet;
    }

    Unit* ghoul = NULL;
    Unit* soldier = NULL;
    // the walk over the guardians is not const; it changes nothing
    const_cast<Unit&>(knight).CallForAllControlledUnits([&fits, &ghoul, &soldier](Unit* minion)
    {
        if (!fits(*minion))
        {
            return;
        }
        if (minion->GetEntry() == GHOUL_ENTRY && !ghoul)
        {
            ghoul = minion;
        }
        else if (minion->GetEntry() == ARMY_GHOUL_ENTRY && !soldier)
        {
            soldier = minion;
        }
    }, CONTROLLED_GUARDIANS);
    return ghoul ? ghoul : soldier;
}

uint32 DeathKnight::RegisterDeathPact(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<CheckCastHook>(registry, DEATH_PACT, &DeathPactCheckCast) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, DEATH_PACT, &DeathPactTargets) ? 1 : 0;
    return rows;
}
