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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SEEDOFCORRUPTION_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SEEDOFCORRUPTION_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file SeedOfCorruption.h
 * @brief Soulburn: Seed of Corruption (86664): the leaves of SeedOfCorruption.cpp.
 *
 * The client's text of Soulburn: Seed of Corruption (86664, a known spell whose first effect is a dummy effect that holds
 * nothing) reads "Your Seed of Corruption detonation effect will afflict Corruption on all enemy targets. The Soul Shard
 * will be refunded if the detonation is successful." SeedOfCorruption.cpp registers two rows of Seed of Corruption
 * (27243). Its cast-start row: a warlock who knows 86664 and holds Soulburn (74434) uses Soulburn up as the Seed begins
 * (the Seed's 2 s cast, which Soulburn's cast-time mask does not cover, stays) and casts the client's hidden self aura
 * 93313, "Soulburn Dummy" (Seed's icon, no duration), at himself: the mark. Its aura-remove row: when a Seed of his
 * leaves its target by the detonation (Unit::HandleDummyAuraProc removes that caster's Seed by AURA_REMOVE_BY_DAMAGE:
 * the damage the unit took broke it; no other removal of a Seed has that mode) and he holds the mark, the mark comes off him, he casts the refund (87388, an energize of 1
 * Soul Shard) at himself and his Corruption (172) at each enemy within the detonation's radius of the seeded unit, all
 * before the detonation's damage (27285) is cast. A Seed that leaves any other way (expiry, dispel, the target's death,
 * a replacement by his next Seed or by a Corruption, an evade, Soul Swap's inhale) leaves the mark on him, so his next
 * detonation pays.
 */

namespace Warlock
{
    /// Registers Seed of Corruption's rows on `registry`: the cast-start row and the aura-remove row of 27243; answers 2,
    /// the rows registered.
    uint32 RegisterSeedOfCorruption(SpellHandlerRegistry& registry);

    /// Whether a Seed of Corruption that begins spends Soulburn and marks its caster: he knows Soulburn: Seed of
    /// Corruption (`knowsSoulburnSeed`, 86664, the spell book's) and holds Soulburn (`holdsSoulburn`, 74434).
    bool SoulburnSeedArmed(bool knowsSoulburnSeed, bool holdsSoulburn);

    /// Whether the removal of a Seed of Corruption pays its caster, who spent Soulburn on a Seed: the removal is the
    /// detonation's own (`mode` is AURA_REMOVE_BY_DAMAGE; an expiry, a dispel, a death, a replacement, an evade and a
    /// cancel are other modes), the Seed's caster is found (`casterFound`) and holds the mark (`casterHoldsMark`, 93313).
    bool SeedDetonationPays(AuraRemoveMode mode, bool casterHoldsMark, bool casterFound);
}

#endif
