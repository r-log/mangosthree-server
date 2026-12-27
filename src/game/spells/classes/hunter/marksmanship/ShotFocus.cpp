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
 * @file ShotFocus.cpp
 * @brief Glyph of Dazzled Prey and tier 13's two piece bonus on the focus of Steady Shot and Cobra Shot.
 */

#include "spells/classes/hunter/marksmanship/ShotFocus.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/tables/AuraRuleTables.h"

namespace
{
    uint32 const GLYPH_OF_DAZZLED_PREY = 56856;
    uint32 const TIER_13_TWO_PIECES = 105732;

    /// Whether a daze slows `unit`, whoever cast it: it carries the slowing aura of a spell Spells::IsDaze names.
    bool IsDazed(Unit const& unit)
    {
        for (auto const& held : unit.Auras().GetSpellAuraHolderMap())
        {
            SpellEntry const* spell = Spells::IsDaze(held.first) ? sSpellStore.LookupEntry(held.first) : NULL;
            for (int32 i = 0; spell && i < MAX_EFFECT_INDEX; ++i)
            {
                SpellEffectEntry const* effect = spell->GetSpellEffect(SpellEffectIndex(i));
                if (effect && effect->EffectAura == SPELL_AURA_MOD_DECREASE_SPEED &&
                    unit.Auras().HasAura(held.first, SpellEffectIndex(i)))
                {
                    return true;
                }
            }
        }
        return false;
    }
}

int32 Hunter::ShotFocus(int32 focus, int32 dazedMore, bool doubled)
{
    // Tier 13's text doubles "the amount of focus" the shots generate, so the glyph's focus is doubled with it.
    return (focus + dazedMore) * (doubled ? 2 : 1);
}

int32 Hunter::ShotFocusFor(Unit const& hunter, Unit const* target, int32 focus)
{
    int32 const dazedMore = target && IsDazed(*target)
                                ? HeldRankAmount(hunter, { GLYPH_OF_DAZZLED_PREY }, EFFECT_INDEX_0)
                                : 0;
    return ShotFocus(focus, dazedMore, hunter.Auras().HasAura(TIER_13_TWO_PIECES));
}

uint32 Hunter::RegisterShotFocus(SpellHandlerRegistry& /*registry*/)
{
    return 0;
}
