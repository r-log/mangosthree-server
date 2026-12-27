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

#include "spells/data/tables/HealTables.h"
#include "spells/data/tables/TableSupport.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"

#include <algorithm>
#include <cstddef>
#include <iterator>

namespace
{
    /// A spell and the damage and heal spells it casts in its place.
    struct SpellHurtHealRow
    {
        uint32 spellId;
        SpellHurtHeal spells;
    };

    constexpr SpellHurtHealRow PENANCE[] =
    {
        { 47540, { 47758, 47757 } },
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(SpellHurtHealRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells of the row holding `spellId`, or NULL when no row holds it.
    template <std::size_t N>
    SpellHurtHeal const* SpellsOf(SpellHurtHealRow const (&rows)[N], uint32 spellId)
    {
        SpellHurtHealRow const* end = std::end(rows);
        SpellHurtHealRow const* row = std::lower_bound(std::begin(rows), end, spellId,
                                                       [](SpellHurtHealRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? &row->spells : NULL;
    }

    static_assert(SortedBySpellId(PENANCE), "Penance rows are sorted, each once");

    /// The heals that take none of their caster's healing-done bonus.
    constexpr uint32 HEALS_WITHOUT_DONE_BONUS[] =
    {
        33778,  // Lifebloom's bloom (its amount holds the druid's bonuses)
        48503,  // Living Seed's bloom (the seed holds the share of a heal that had its bonuses)
        56160,  // Glyph of Power Word: Shield
        63544,  // Divine Touch
        64801,  // Rejuvenation's instant heal (its amount is a share of the ticks, which hold the done bonus)
        86678,  // Light of the Ancient Kings, the Holy guardian's copy of a heal (its amount holds the done bonus)
    };

    /// The heals of a percent of health that roll a critical.
    constexpr uint32 PERCENT_HEALS_WITH_CRIT[] =
    {
        53353,  // Chimera Shot's heal
    };

    /// The heals of damage class none that act as spell heals: done bonus, taken bonuses and crit roll.
    constexpr uint32 CLASS_NONE_SPELL_HEALS[] =
    {
        7001,   // Lightwell's Renew
        33778,  // Lifebloom's bloom (it carries no "cannot crit" flag)
        64844,  // Divine Hymn's heal
        73685,  // Unleash Life's heal
        85222,  // Light of Dawn (coefficient 0.132 in the client's data)
        86958,  // Cleansing Waters' heal, rank 2 (coefficient 0.282 in the client's data)
        86961,  // Cleansing Waters' heal, rank 1 (coefficient 0.141 in the client's data)
        87188,  // Enlightened Judgements' heal, rank 1 (coefficient 0.101 in the client's data)
        87189,  // Enlightened Judgements' heal, rank 2 (coefficient 0.202 in the client's data)
        94286,  // Protector of the Innocent's heal, rank 1 (coefficient 0.0182 in the client's data)
        94288,  // Protector of the Innocent's heal, rank 2 (coefficient 0.0357 in the client's data)
        94289,  // Protector of the Innocent's heal, rank 3 (coefficient 0.0539 in the client's data)
    };

    /// The heals that ignore the healed unit's healing-taken percent.
    constexpr uint32 HEALS_IGNORING_TAKEN_PERCENT[] =
    {
        48503,  // Living Seed's bloom (the seed holds the taken percent of the heal that planted it)
        66235,  // Ardent Defender's heal: it brings the paladin to exactly 15% of his maximum health
        77489,  // Echo of Light's heal over time
        86678,  // Light of the Ancient Kings, the Holy guardian's copy of a heal (its amount holds the taken percent)
    };

    /// The heals Beacon of Light copies and the shares of the heal they copy: 2 halves, that is the whole heal, 1 half
    /// of it (the client's text of 53563).
    constexpr SpellAnswer BEACON_SHARES[] =
    {
        { 635, 2 },     // Holy Light
        { 19750, 1 },   // Flash of Light
        { 25914, 1 },   // Holy Shock's heal
        { 82326, 1 },   // Divine Light
        { 85222, 1 },   // Light of Dawn
        { 85673, 1 },   // Word of Glory
    };

    static_assert(SortedBySpellId(BEACON_SHARES), "Beacon of Light rows are sorted, each once");

    static_assert(SortedBySpellId(CLASS_NONE_SPELL_HEALS), "class-none spell heal ids are sorted, each once");

    static_assert(SortedBySpellId(HEALS_IGNORING_TAKEN_PERCENT),
                  "taken-percent-ignoring heal ids are sorted, each once");
}

bool Spells::HealTakesNoDoneBonus(uint32 spellId)
{
    return std::find(std::begin(HEALS_WITHOUT_DONE_BONUS), std::end(HEALS_WITHOUT_DONE_BONUS), spellId) !=
           std::end(HEALS_WITHOUT_DONE_BONUS);
}

bool Spells::PercentHealCrits(uint32 spellId)
{
    return Holds(PERCENT_HEALS_WITH_CRIT, spellId);
}

bool Spells::HealActsAsSpellHeal(uint32 spellId)
{
    return Holds(CLASS_NONE_SPELL_HEALS, spellId);
}

uint32 Spells::HealRuleDamageClass(uint32 spellId, uint32 damageClass)
{
    return damageClass == SPELL_DAMAGE_CLASS_NONE && HealActsAsSpellHeal(spellId) ? uint32(SPELL_DAMAGE_CLASS_MAGIC)
                                                                                 : damageClass;
}

bool Spells::HealIgnoresTakenPercent(uint32 spellId)
{
    return Holds(HEALS_IGNORING_TAKEN_PERCENT, spellId);
}

uint32 Spells::BeaconShares(uint32 spellId)
{
    return AnswerOf(BEACON_SHARES, spellId);
}

uint32 Spells::BeaconAura()
{
    return 53563;
}

SpellHurtHeal const* FindPenanceSpells(uint32 spellId)
{
    return SpellsOf(PENANCE, spellId);
}
