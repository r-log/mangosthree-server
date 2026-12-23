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

#include "spells/classes/paladin/retribution/TheArtOfWar.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The Art of War's buff (59578): his next Exorcism is instant, free and deals 100 percent more damage; 15 s, one
    /// charge. The three talent ranks (53486, 53488, 87138) cast it from the client's own proc data.
    uint32 const THE_ART_OF_WAR_BUFF = 59578;

    /// The buff's hidden companion (96287): +100 percent on the damage over time of Exorcism, 15 s, sent by the client
    /// with every buff.
    uint32 const THE_ART_OF_WAR_COMPANION = 96287;

    /// 59578: once the holder is added to the paladin and its auras applied (not at the call before the stacking
    /// checks), the paladin casts the companion at himself, triggered, for the caster of the holder, as the holder's
    /// boosts cast: with no triggering spell, so the buff's own holder is not its trigger. The two stand together (both
    /// are percent modifiers of the same family), and a buff that lands again refreshes the companion.
    SpellHandlerOutcome<void> TheArtOfWarApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            for (uint32 spell : Paladin::TheArtOfWarCasts())
            {
                ctx.CastTriggered(ctx.target, spell);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 59578: an event of a spell with no class options (a racial such as Arcane Torrent or Stoneform, a mount, an
    /// item's spell) is dropped and spends no charge: the engine's class-mask test lets such a spell through the
    /// buff's cast-end modifiers, whose class mask names Exorcism alone. Every other event, a melee one among them,
    /// goes on to the engine's proc handling, which spends the charge at the end of a cast of a spell the mask names.
    SpellHandlerOutcome<bool> TheArtOfWarCheckProc(CheckProcContext& ctx)
    {
        if (!Paladin::TheArtOfWarSpendsOn(ctx.procSpell))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Paladin::RegisterTheArtOfWar(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, THE_ART_OF_WAR_BUFF, &TheArtOfWarApplied) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, THE_ART_OF_WAR_BUFF, &TheArtOfWarCheckProc) ? 1 : 0;
    return rows;
}

bool Paladin::TheArtOfWarSpendsOn(SpellEntry const* procSpell)
{
    return !procSpell || procSpell->GetSpellClassOptions() != NULL;
}

std::vector<uint32> Paladin::TheArtOfWarCasts()
{
    return { THE_ART_OF_WAR_COMPANION };
}
