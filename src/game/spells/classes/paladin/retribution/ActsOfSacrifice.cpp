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

#include "spells/classes/paladin/retribution/ActsOfSacrifice.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <vector>

namespace
{
    /// Cleanse, and Acts of Sacrifice's two ranks.
    uint32 const CLEANSE = 4987;
    uint32 const ACTS_OF_SACRIFICE_RANK_ONE = 85446;
    uint32 const ACTS_OF_SACRIFICE_RANK_TWO = 85795;

    /// The two mechanics the talent's text names ("one movement impairing effect"): root 7 and snare 11. The rank's
    /// own mask is the engine's; nothing else of the text, a stun or a daze, is taken.
    uint32 const ROOT_MECHANICS = 1u << (MECHANIC_ROOT - 1);
    uint32 const SNARE_MECHANICS = 1u << (MECHANIC_SNARE - 1);

    /// 4987, once the cast is over: with Acts of Sacrifice, when the paladin cast Cleanse at himself (his explicit
    /// target, or none, which the cast takes for himself), the pick of the spells he holds, one root else one snare,
    /// is taken off him with every holder of its spell. A Cleanse at a friend does nothing more.
    SpellHandlerOutcome<void> ActsOfSacrificeAfterCast(AfterCastContext& ctx)
    {
        if (ctx.target && ctx.target != &ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (!ctx.caster.Auras().HasAura(ACTS_OF_SACRIFICE_RANK_ONE) && !ctx.caster.Auras().HasAura(ACTS_OF_SACRIFICE_RANK_TWO))
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        // the holder map is keyed by spell id (a multimap, ascending): each key is read once with its spell's data
        std::vector<Paladin::HeldSpell> held;
        for (UnitAuras::SpellAuraHolderMap::const_iterator i = ctx.caster.Auras().GetSpellAuraHolderMap().begin();
             i != ctx.caster.Auras().GetSpellAuraHolderMap().end(); ++i)
        {
            SpellEntry const* spell = sSpellStore.LookupEntry(i->first);
            if (spell && (held.empty() || held.back().spellId != i->first))
            {
                Paladin::HeldSpell const entry = { i->first, GetAllSpellMechanicMask(spell), !IsPositiveSpell(spell) };
                held.push_back(entry);
            }
        }
        if (uint32 const pick = Paladin::ActsOfSacrificePick(held.data(), held.size()))
        {
            ctx.caster.Auras().RemoveAurasDueToSpell(pick);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterActsOfSacrifice(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterCastHook>(registry, CLEANSE, &ActsOfSacrificeAfterCast) ? 1 : 0;
}

uint32 Paladin::ActsOfSacrificePick(HeldSpell const* held, std::size_t count)
{
    for (uint32 const wanted : { ROOT_MECHANICS, SNARE_MECHANICS })
    {
        for (std::size_t i = 0; i < count; ++i)
        {
            if (held[i].harmful && (held[i].mechanicMask & wanted))
            {
                return held[i].spellId;
            }
        }
    }
    return 0;
}
