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

#include "spells/classes/druid/restoration/NaturesSwiftness.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const NATURES_SWIFTNESS = 17116;
    uint32 const ENTANGLING_ROOTS = 339;
    /// The Entangling Roots that Nature's Grasp casts: it has no cast time, and the end of a triggered cast of it
    /// starts procs too.
    uint32 const NATURES_GRASP_ROOTS = 19975;
    /// The Tree of Life passive under which Entangling Roots are instant.
    uint32 const TREE_OF_LIFE_PASSIVE = 81097;

    /// Predator's Swiftness, the feral buff that makes the next Nature spell instant.
    uint32 const PREDATORS_SWIFTNESS = 69369;

    /// Whether an effect of `swiftness` other than the cast-time one reaches `spell`: the healing bonus.
    bool GivesMoreThanTheCastTime(SpellEntry const& swiftness, SpellEntry const& spell)
    {
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectEntry const* effect = swiftness.GetSpellEffect(SpellEffectIndex(i));
            if (effect && effect->EffectMiscValue_0 != SPELLMOD_CASTING_TIME &&
                spell.IsFitToFamilyMask(swiftness.GetEffectSpellClassMask(SpellEffectIndex(i))))
            {
                return true;
            }
        }
        return false;
    }

    /// Continue, never Return(true): the engine's class mask and cast-end rule still run.
    SpellHandlerOutcome<bool> NaturesSwiftnessCheck(CheckProcContext& ctx)
    {
        // a spell Predator's Swiftness makes instant spends this charge only when it takes the healing bonus too
        SpellEntry const* predator = sSpellStore.LookupEntry(PREDATORS_SWIFTNESS);
        if (predator && ctx.procSpell && ctx.owner.Auras().HasAura(PREDATORS_SWIFTNESS) &&
            sSpellMgr.IsSpellCanAffectSpell(predator, ctx.procSpell) &&
            !GivesMoreThanTheCastTime(ctx.spell, *ctx.procSpell))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        if (Druid::NaturesSwiftnessSpends(ctx.procSpell, ctx.owner.Auras().HasAura(TREE_OF_LIFE_PASSIVE)))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

bool Druid::NaturesSwiftnessSpends(SpellEntry const* spell, bool rootsAreInstant)
{
    return spell && spell->GetSpellFamilyName() == SPELLFAMILY_DRUID && spell->ID != NATURES_GRASP_ROOTS &&
           !(spell->ID == ENTANGLING_ROOTS && rootsAreInstant);
}

uint32 Druid::RegisterNaturesSwiftness(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, NATURES_SWIFTNESS, &NaturesSwiftnessCheck) ? 1 : 0;
}
