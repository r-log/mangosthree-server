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
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/PetDeathHook.h"
#include "spells/hooks/Register.h"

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
    uint32 const REBIRTH_BUFFS[] = { REBIRTH_BUFF };

    /// The marker: it holds for 120 s, and the buff is not given while it does.
    uint32 const REBIRTH_MARKER = 89140;

    /// The talent's rank the unit holds: 2 for 88447, 1 for 88446, 0 for none.
    uint32 RankOf(Unit const& unit)
    {
        return unit.Auras().HasAura(REBIRTH_RANK_2) ? 2 : (unit.Auras().HasAura(REBIRTH_RANK_1) ? 1 : 0);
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
        if (Warlock::DemonicRebirthFires(rank, owner->Auras().HasAura(REBIRTH_MARKER)))
        {
            int32 const points[MAX_EFFECT_INDEX] = { Warlock::DemonicRebirthCut(rank), 0, 0 };
            ctx.CastTriggered(*owner, REBIRTH_BUFF, points);
            // 88448 carries a 180 s recovery in the client data, which the triggered cast starts and which would
            // refuse the next buff: the talent's 2 min is the marker's.
            owner->Casting().RemoveSpellCooldown(REBIRTH_BUFF, true);
            ctx.CastTriggered(*owner, REBIRTH_MARKER);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 88448: the buff's check-proc row. Its one charge falls at a cast end the proc path accepts, and the cast end of
    /// a spell with no class options passes the engine's class-mask check (Aura::CanProcFrom): for the five summons
    /// the engine's check decides (Continue), every other spell and an event with none are refused
    /// (Warlock::DemonicRebirthTakes). Never Return(true), which would bar the cast end.
    SpellHandlerOutcome<bool> BuffCheckProc(CheckProcContext& ctx)
    {
        if (ctx.procSpell && Warlock::DemonicRebirthTakes(ctx.procSpell->ID))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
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

bool Warlock::DemonicRebirthTakes(uint32 spellId)
{
    for (uint32 summon : SUMMON_DEMONS)
    {
        if (summon == spellId)
        {
            return true;
        }
    }
    return false;
}

uint32 Warlock::RegisterDemonicRebirth(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PetDeathHook>(registry, SUMMON_DEMONS, &DemonDied) +
           RegisterRanks<CheckProcHook>(registry, REBIRTH_BUFFS, &BuffCheckProc);
}
