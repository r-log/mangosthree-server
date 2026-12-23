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

#include "spells/classes/mage/Mage.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Conjure Mana Gem (759, 3552, 10053, 10054, 27101, 42985, 42986, 74624): the dummy second effect of a spell whose
    /// first effect creates the gem. For a player caster who holds no Mana Gem with its charges full (the create-item
    /// check lets the cast through only then, so this is a guard), the unit target casts the recharge spell the effect's
    /// base points name (54408 for Conjure Mana Gem) on itself, from the cast's item; the effect ends. Any other effect
    /// of the spell runs on.
    SpellHandlerOutcome<void> ConjureManaGemDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        // checked in create item check, avoid unexpected
        if (!ctx.CasterMayRecharge(ITEM_LIMIT_CATEGORY_MANA_GEM))
        {
            return SpellHandlerOutcome<void>::Return();
        }

        SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(EFFECT_INDEX_1);
        if (!ctx.target || !effect)
        {
            return SpellHandlerOutcome<void>::Return();
        }

        ctx.target->CastSpell(ctx.target, effect->CalculateSimpleValue(), true, ctx.castItem);
        return SpellHandlerOutcome<void>::Return();
    }

    uint32 const CONJURE_MANA_GEM[] = { 759, 3552, 10053, 10054, 27101, 42985, 42986, 74624 };
}

namespace Mage
{
    uint32 RegisterConjureManaGem(SpellHandlerRegistry& registry)
    {
        return RegisterRanks<DummyEffectHook>(registry, CONJURE_MANA_GEM, &ConjureManaGemDummy);
    }
}
