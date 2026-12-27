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
 * @file SicEm.cpp
 * @brief Sic 'Em!: a critical Arcane, Aimed or Explosive Shot makes the pet's next Basic Attack cheaper.
 *
 * The buff is a cost modifier the hunter holds and his pet reads. A pet's cast drops no charge of its owner's
 * modifier, so the Basic Attacks take the buff off themselves once one has gone off.
 */

#include "spells/classes/hunter/marksmanship/SicEm.h"
#include "spells/classes/hunter/Hunter.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    constexpr uint32 SIC_EM_RANK_1 = 83340;
    constexpr uint32 SIC_EM_RANK_2 = 83356;

    /// The buffs of the two ranks.
    constexpr uint32 BUFF_RANK_1 = 83359;
    constexpr uint32 BUFF_RANK_2 = 89388;

    constexpr uint32 TALENTS[] = { SIC_EM_RANK_1, SIC_EM_RANK_2 };

    SpellHandlerOutcome<bool> Critical(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && Hunter::SicEmStarts(ctx.procSpell->ID, ctx.procEx));
    }

    SpellHandlerOutcome<SpellAuraProcResult> Grant(OnProcContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, ctx.spell.ID == SIC_EM_RANK_1 ? BUFF_RANK_1 : BUFF_RANK_2);
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

bool Hunter::SicEmStarts(uint32 spellId, uint32 procEx)
{
    if (!(procEx & PROC_EX_CRITICAL_HIT))
    {
        return false;
    }
    // Arcane Shot, the two Aimed Shots and Explosive Shot.
    return spellId == 3044 || spellId == 19434 || spellId == 82928 || spellId == 53301;
}

void Hunter::SpendSicEm(Unit& hunter)
{
    hunter.Auras().RemoveAurasDueToSpell(BUFF_RANK_1);
    hunter.Auras().RemoveAurasDueToSpell(BUFF_RANK_2);
}

uint32 Hunter::RegisterSicEm(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterRanks<CheckProcHook>(registry, TALENTS, &Critical);
    rows += RegisterRanks<OnProcHook>(registry, TALENTS, &Grant);
    return rows;
}
