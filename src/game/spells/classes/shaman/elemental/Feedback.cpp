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

#include "spells/classes/shaman/elemental/Feedback.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Feedback, ranks 1 to 3: the talent's dummy auras; the first effect of each holds the cut.
    uint32 const FEEDBACK_RANK_ONE = 86183;
    uint32 const FEEDBACK_RANK_TWO = 86184;
    uint32 const FEEDBACK_RANK_THREE = 86185;

    /// Lightning Bolt and Chain Lightning: the casts that cut the cooldown.
    uint32 const CUTTING_CASTS[] = { 403, 421 };

    /// Elemental Mastery: the ability whose cooldown is cut.
    uint32 const ELEMENTAL_MASTERY = 16166;

    /// The first effect's points of the rank `rank`; 0 when the spell is not in the client's data.
    int32 RankPoints(uint32 rank)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(rank);
        return spell ? spell->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
    }

    /// 403, 421: the cast takes the held rank's cut off Elemental Mastery's cooldown; nothing for a shaman with no rank
    /// or with no cooldown running.
    SpellHandlerOutcome<void> BoltCast(AfterCastContext& ctx)
    {
        Unit& shaman = ctx.caster;
        uint32 const cut = Shaman::FeedbackCut(shaman.Auras().GetSpellAuraHolder(FEEDBACK_RANK_ONE) != NULL,
                                               shaman.Auras().GetSpellAuraHolder(FEEDBACK_RANK_TWO) != NULL,
                                               shaman.Auras().GetSpellAuraHolder(FEEDBACK_RANK_THREE) != NULL,
                                               RankPoints(FEEDBACK_RANK_ONE), RankPoints(FEEDBACK_RANK_TWO),
                                               RankPoints(FEEDBACK_RANK_THREE));
        if (cut)
        {
            ctx.ShortenCooldown(ELEMENTAL_MASTERY, cut);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterFeedback(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AfterCastHook>(registry, CUTTING_CASTS, &BoltCast);
}

uint32 Shaman::FeedbackCut(bool r1, bool r2, bool r3, int32 points1, int32 points2, int32 points3)
{
    int32 const points = r3 ? points3 : r2 ? points2 : r1 ? points1 : 0;
    return points < 0 ? uint32(-int64(points)) : 0;
}
