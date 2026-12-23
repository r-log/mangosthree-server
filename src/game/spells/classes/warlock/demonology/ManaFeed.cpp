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

#include "spells/classes/warlock/demonology/ManaFeed.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// The demons' Mana Feed passive: a proc trigger of the gift, with one effect.
    uint32 const MANA_FEED_PASSIVE[] = { 91702 };

    /// The gift: an energize of a percent of its master's maximum mana, aimed at the master of its caster.
    uint32 const MANA_FEED_GIFT = 91706;

    /// The talent's ranks, the higher first: the third effect (a dummy) holds the percent (2 for 30326, 4 for 85175).
    uint32 const MANA_FEED_RANKS[] = { 85175, 30326 };

    /// The effect of the talent that holds the percent.
    SpellEffectIndex const PERCENT_EFFECT = EFFECT_INDEX_2;

    /// The creature entries of the demons that give more: the Felguard and the Felhunter.
    uint32 const FELGUARD_ENTRY = 17252;
    uint32 const FELHUNTER_ENTRY = 417;

    /// The patch notes of 4.1.0: "Mana Feed now restores more mana (four times as much) when the warlock is using a
    /// Felguard or Felhunter". The client's text of the talent never changed, so the factor is not in its data.
    int32 const FELGUARD_FELHUNTER_MULTIPLIER = 4;

    /// The most a gift gives: all of his mana.
    int32 const MOST_PERCENT = 100;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The percent the warlock's Mana Feed gives, the third effect of the highest rank he holds; 0 when he holds none.
    int32 HeldPercent(Unit const& warlock)
    {
        for (uint32 const rank : MANA_FEED_RANKS)
        {
            if (SpellAuraHolder* holder = warlock.Auras().GetSpellAuraHolder(rank))
            {
                return AuraHandle(*holder).Amount(PERCENT_EFFECT);
            }
        }
        return 0;
    }

    /// 91702: a demon's Basic Attack crit, which the engine rolled at the passive's chance of 0 and the warlock's talent
    /// (+100): the gift is cast at the warlock, as the demon, with ManaFeedPoints of his talent's percent and the demon's
    /// multiplier as its points; the row's Return keeps the engine from casting the gift again with the data's 1.
    /// CANT_TRIGGER for another effect or event, for a demon with no owner or whose owner is no player, and for an owner
    /// with no talent (nothing is cast); OK once the gift is cast, FAILED when it was refused (the owner is dead).
    ProcOutcome ManaFeedProc(OnProcContext& ctx)
    {
        Unit* const owner = ctx.caster.GetOwner();
        if (!Warlock::ManaFeedTakes(ctx.effIndex, ctx.procEx) || !owner || owner->GetTypeId() != TYPEID_PLAYER)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        int32 const points = Warlock::ManaFeedPoints(HeldPercent(*owner), Warlock::ManaFeedMultiplier(ctx.caster.GetEntry()));
        if (points <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { points, 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(*owner, MANA_FEED_GIFT, basePoints) ? SPELL_AURA_PROC_OK
                                                                                          : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterManaFeed(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, MANA_FEED_PASSIVE, &ManaFeedProc);
}

int32 Warlock::ManaFeedMultiplier(uint32 demonEntry)
{
    return demonEntry == FELGUARD_ENTRY || demonEntry == FELHUNTER_ENTRY ? FELGUARD_FELHUNTER_MULTIPLIER : 1;
}

int32 Warlock::ManaFeedPoints(int32 percent, int32 multiplier)
{
    if (percent <= 0 || multiplier <= 0)
    {
        return 0;
    }
    int64 const points = int64(percent) * multiplier;
    return points < MOST_PERCENT ? int32(points) : MOST_PERCENT;
}

bool Warlock::ManaFeedTakes(SpellEffectIndex effIndex, uint32 procEx)
{
    return effIndex == EFFECT_INDEX_0 && (procEx & PROC_EX_CRITICAL_HIT) != 0;
}
