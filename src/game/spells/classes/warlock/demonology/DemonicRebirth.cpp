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

#include "spells/classes/warlock/demonology/DemonicRebirth.h"
#include "entities/Unit.h"

namespace
{
    /// Summon Imp, Voidwalker, Succubus, Felhunter and Felguard: the spells whose demon's death the talent reads.
    uint32 const SUMMON_DEMONS[] = { 688, 691, 697, 712, 30146 };

    /// Demonic Rebirth, rank 1 and rank 2: dummy auras of the warlock whose first effect is the share of the cast time
    /// (50 and 100).
    uint32 const REBIRTH_RANK_1 = 88446;
    uint32 const REBIRTH_RANK_2 = 88447;

    /// The buff: a casting-time modifier of the summons, one charge, 10 s.
    uint32 const REBIRTH_BUFF = 88448;

    /// The marker: it holds for 120 s, and the buff is not given while it does.
    uint32 const REBIRTH_MARKER = 89140;

    /// The talent's rank the unit holds: 2 for 88447, 1 for 88446, 0 for none.
    uint32 RankOf(Unit const& unit)
    {
        return unit.HasAura(REBIRTH_RANK_2) ? 2 : (unit.HasAura(REBIRTH_RANK_1) ? 1 : 0);
    }

    /// A summoned demon of a warlock died. Nothing without an owner, for an owner who is no player or is dead (a dead
    /// unit casts nothing), for one who holds no rank of the talent or holds the marker. Otherwise the owner casts the
    /// buff at himself, triggered, with the rank's cut in its first effect, then the marker.
    SpellHandlerOutcome<void> DemonDied(PetDeathContext& ctx)
    {
        Unit* owner = ctx.owner;
        if (!owner || owner->GetTypeId() != TYPEID_PLAYER || !owner->IsAlive())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const rank = RankOf(*owner);
        if (Warlock::DemonicRebirthFires(rank, owner->HasAura(REBIRTH_MARKER)))
        {
            int32 const points[MAX_EFFECT_INDEX] = { Warlock::DemonicRebirthCut(rank), 0, 0 };
            ctx.CastTriggered(*owner, REBIRTH_BUFF, points);
            ctx.CastTriggered(*owner, REBIRTH_MARKER);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Warlock::DemonicRebirthCut(uint32 rank)
{
    switch (rank)
    {
        case 1:
            return -50;
        case 2:
            return -100;
        default:
            return 0;
    }
}

bool Warlock::DemonicRebirthFires(uint32 rank, bool holdsMarker)
{
    return (rank == 1 || rank == 2) && !holdsMarker;
}

bool Warlock::ConsumeDemonicRebirth(Unit& caster)
{
    if (!caster.HasAura(REBIRTH_BUFF))
    {
        return false;
    }
    caster.RemoveAurasDueToSpell(REBIRTH_BUFF);
    return true;
}

uint32 Warlock::RegisterDemonicRebirth(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PetDeathHook>(registry, SUMMON_DEMONS, &DemonDied);
}
