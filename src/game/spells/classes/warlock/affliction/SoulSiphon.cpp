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

#include "spells/classes/warlock/affliction/SoulSiphon.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// The channels whose damage Soul Siphon raises: Drain Life, Drain Life under Soulburn and Drain Soul.
    uint32 const DRAINS[] = { 689, 89420, 1120 };

    /// The two ranks of the talent, lowest first, and the effects of a rank's spell: the first (a dummy effect over Drain
    /// Life) holds the percent each effect adds, the second (the class-script aura over the drains) the most they add.
    uint32 const SOUL_SIPHON_RANKS[] = { 17804, 17805 };
    SpellEffectIndex const STEP_EFFECT = EFFECT_INDEX_0;
    SpellEffectIndex const CAP_EFFECT = EFFECT_INDEX_1;

    /// One Affliction effect Soul Siphon counts: the spells that stand for it, the unused ones 0.
    struct Effect
    {
        uint32 spells[3];
    };

    /// The tested 4.2 list, in its order. Each effect once, by the first of its spells the victim holds from the warlock.
    Effect const EFFECTS[] =
    {
        { { 172, 0, 0 } },                  // Corruption
        { { 980, 0, 0 } },                  // Bane of Agony
        { { 603, 0, 0 } },                  // Bane of Doom
        { { 27243, 0, 0 } },                // Seed of Corruption
        { { 30108, 0, 0 } },                // Unstable Affliction
        { { 48181, 0, 0 } },                // Haunt
        { { 32386, 32388, 32389 } },        // Shadow Embrace, rank 1 to 3's debuff
        { { 1490, 0, 0 } },                 // Curse of the Elements
        { { 702, 0, 0 } },                  // Curse of Weakness
        { { 1714, 0, 0 } },                 // Curse of Tongues
        { { 18223, 0, 0 } },                // Curse of Exhaustion
        { { 5782, 0, 0 } },                 // Fear
        { { 5484, 0, 0 } },                 // Howl of Terror
        { { 6789, 0, 0 } },                 // Death Coil
        { { 60946, 60947, 0 } },            // Nightmare, rank 1 and 2
    };

    /// The spell of a rank in the client's data; NULL for rank 0, a rank above the second and a rank the data lacks.
    SpellEntry const* RankSpell(uint32 rank)
    {
        if (rank < 1 || rank > 2)
        {
            return NULL;
        }
        return sSpellStore.LookupEntry(SOUL_SIPHON_RANKS[rank - 1]);
    }

    /// 689, 89420, 1120: a drain's damage is raised by the warlock's own Affliction effects on its victim as its aura is
    /// applied (Warlock::SoulSiphonRaise).
    SpellHandlerOutcome<void> SoulSiphonDone(DamageDoneContext& ctx)
    {
        Warlock::SoulSiphonRaise(ctx.caster, ctx.victim, ctx.doneTotalMod);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterSoulSiphon(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DamageDoneHook>(registry, DRAINS, &SoulSiphonDone);
}

std::size_t Warlock::SoulSiphonEffectCount()
{
    return sizeof(EFFECTS) / sizeof(EFFECTS[0]);
}

uint32 Warlock::SoulSiphonEffectSpell(std::size_t effect, std::size_t alternative)
{
    if (effect >= SoulSiphonEffectCount() || alternative >= 3)
    {
        return 0;
    }
    return EFFECTS[effect].spells[alternative];
}

uint32 Warlock::SoulSiphonCount(Unit const& victim, ObjectGuid const& caster)
{
    uint32 count = 0;
    for (Effect const& effect : EFFECTS)
    {
        for (uint32 const spellId : effect.spells)
        {
            if (spellId && victim.Auras().GetSpellAuraHolder(spellId, caster))
            {
                ++count;
                break;
            }
        }
    }
    return count;
}

uint32 Warlock::SoulSiphonRank(Unit const& warlock)
{
    for (uint32 rank = 2; rank >= 1; --rank)
    {
        if (warlock.Auras().HasAura(SOUL_SIPHON_RANKS[rank - 1]))
        {
            return rank;
        }
    }
    return 0;
}

int32 Warlock::SoulSiphonStep(uint32 rank)
{
    SpellEntry const* spell = RankSpell(rank);
    return spell ? spell->CalculateSimpleValue(STEP_EFFECT) : 0;
}

int32 Warlock::SoulSiphonCap(uint32 rank)
{
    SpellEntry const* spell = RankSpell(rank);
    return spell ? spell->CalculateSimpleValue(CAP_EFFECT) : 0;
}

int32 Warlock::SoulSiphonPercent(uint32 count, int32 step, int32 cap)
{
    if (step <= 0 || cap <= 0)
    {
        return 0;
    }
    int64 const added = int64(count) * int64(step);
    return added > int64(cap) ? cap : int32(added);
}

void Warlock::SoulSiphonRaise(Unit const& warlock, Unit const& victim, float& doneTotalMod)
{
    uint32 const rank = SoulSiphonRank(warlock);
    if (!rank)
    {
        return;
    }
    int32 const percent = SoulSiphonPercent(SoulSiphonCount(victim, warlock.GetObjectGuid()), SoulSiphonStep(rank), SoulSiphonCap(rank));
    doneTotalMod *= (100.0f + float(percent)) / 100.0f;
}
