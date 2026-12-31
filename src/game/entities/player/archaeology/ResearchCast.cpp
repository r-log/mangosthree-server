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

/// @file ResearchCast.cpp
/// @brief Archaeology's casts: the checks and the survey effect.

#include "spells/pipeline/ResearchCast.h"
#include "PlayerArchaeology.h"
#include "data/world/ArchaeologyStore.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"

namespace
{
    /// The casting character; a lookup, so only Archaeology's own casts ask for it.
    Player* CharacterOf(Unit const& caster)
    {
        return sPlayerRegistry.Find(caster.GetObjectGuid());
    }
}

namespace ResearchCast
{
    SpellCastResult Check(Unit& caster, SpellEntry const& spell, ResearchPayment const& payment)
    {
        if (IsSpellHaveEffect(&spell, SPELL_EFFECT_SURVEY))
        {
            Player* player = CharacterOf(caster);
            return !player || PlayerArchaeology::IsAtDigSite(*player) ? SPELL_CAST_OK : SPELL_FAILED_NOT_HERE;
        }

        ArchaeologyProject const* project = sArchaeologyStore.Catalog().ProjectOfSpell(spell.ID);
        if (!project)
        {
            return SPELL_CAST_OK;
        }
        Player* player = CharacterOf(caster);
        return player ? PlayerArchaeology::CheckSolve(*player, *project, payment) : SPELL_CAST_OK;
    }

    void Pay(Unit& caster, SpellEntry const& spell, ResearchPayment const& payment)
    {
        ArchaeologyProject const* project = sArchaeologyStore.Catalog().ProjectOfSpell(spell.ID);
        if (!project)
        {
            return;
        }
        if (Player* player = CharacterOf(caster))
        {
            PlayerArchaeology::Solve(*player, *project, payment);
        }
    }
}

void Spell::EffectSurvey(SpellEffectEntry const* /*effect*/)
{
    if (Player* player = CharacterOf(*m_caster))
    {
        PlayerArchaeology::Survey(*player);
    }
}
