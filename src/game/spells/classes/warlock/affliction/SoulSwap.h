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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULSWAP_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULSWAP_H

#include "spells/classes/warlock/Warlock.h"

#include <vector>

/**
 * @file SoulSwap.h
 * @brief Soul Swap (86121), its buff (86211), Soul Swap: Exhale (86213) and Glyph of Soul Swap (56226): the leaves of
 * SoulSwap.cpp.
 *
 * The client's text of Soul Swap reads "You instantly deal $86121s1 damage[, and remove your Shadow damage-over-time
 * effects from the target]. For $86211d afterwards, the next target you cast Soul Swap: Exhale on will be afflicted by
 * the Shadow damage-over-time effects and suffer $86121s1 damage. You cannot Soul Swap to the same target." The client
 * data makes the button's second spell the buff 86211 (20 s, an action-bar override of the Soul Swap button to 86213,
 * which 86213's own aura restriction asks for), the soul that flies back to the warlock the dummy 92795 (speed 20, cast
 * by the target) and the two seconds in which his five swappable damage-over-time spells cost no mana the aura 92794
 * (a cost modifier of -100 percent over Corruption, Bane of Agony, Bane of Doom, Seed of Corruption and Unstable
 * Affliction). Glyph of Soul Swap (56226) "leaves your damage-over-time spells behind on the target you Soul Swapped
 * from, but gives Soul Swap a $s1 sec cooldown", its first effect holding the 30. The retail 4.3.4 sniff (build 15595,
 * 2012-05-28) shows two Soul Swaps by one warlock: the warlock gets 86211 as he casts (packets 55707 / 55711 and 86701 /
 * 86705), the target casts 92795 (55777), two of the warlock's auras leave the target (55774 and 55775, 86717 and
 * 86718); no Exhale is in it.
 *
 * SoulSwap.cpp registers five rows. At the start of Soul Swap (86121) the caster casts 86211 at himself. Its after-hit
 * row notes, in the script words of that holder, which of the five swappable spells the target holds from the caster
 * (effect 0's word: one bit each, SoulSwapNote) and who the target is (effects 1 and 2: the two halves of its guid,
 * SoulSwapSource), has the target cast 92795 at the caster, and, unless the caster holds the glyph, takes each noted
 * spell off the target (a cancel, the warlock taking his own effect back: a removal row that reads only a dispel
 * (Unstable Affliction's) or only the detonation's damage (Seed of Corruption's) stays quiet). A hit that misses or is
 * immune notes nothing, so the Exhale that follows copies nothing. Its after-cast row gives Soul Swap the glyph's
 * cooldown when the caster holds the glyph (AfterCastContext::StartCooldown). Exhale (86213) has a check row and a
 * cast-start row. The check refuses the cast as SPELL_FAILED_BAD_TARGETS when the target is the unit the buff noted
 * (the client's own error for it is not in the data; the cast without the buff the engine already refuses through
 * 86213's aura restriction). The cast-start row, which runs before the cast uses the buff up, reads the noted set, casts
 * 92794 at the caster and each noted spell at the target, triggered (no mana, the spell's whole duration, the
 * warlock's stats of the moment, each hit rolled on its own), and clears the words. A triggered cast has no cast-start
 * row run, so a Seed of Corruption Exhaled spends no Soulburn.
 */

namespace Warlock
{
    /// Registers Soul Swap's and Exhale's rows on `registry`: the cast-start, after-hit and after-cast rows of 86121 and
    /// the check and cast-start rows of 86213; answers 5, the rows registered.
    uint32 RegisterSoulSwap(SpellHandlerRegistry& registry);

    /// The swappable spells in the order of their bits in the note (bit 0 first) and of the Exhale's casts: Corruption
    /// (172), Bane of Agony (980), Bane of Doom (603), Seed of Corruption (27243), Unstable Affliction (30108).
    std::vector<uint32> const& SoulSwapSpells();

    /// `note` with the bit of `spellId` set: the bit named by its place in SoulSwapSpells; `note` itself for a spell that
    /// is none of the five.
    int32 SoulSwapNote(int32 note, uint32 spellId);

    /// Whether `note` holds the bit of `spellId`; false for a spell that is none of the five.
    bool SoulSwapNoted(int32 note, uint32 spellId);

    /// The two script words that keep `source`, the unit Soul Swap was cast on: its guid's low 32 bits in `low` and its
    /// high 32 bits in `high`.
    void SoulSwapSource(ObjectGuid source, int32& low, int32& high);

    /// The guid the words `low` and `high` keep (SoulSwapSource); an empty guid for words of 0.
    ObjectGuid SoulSwapSourceOf(int32 low, int32 high);

    /// Whether Soul Swap: Exhale aimed at `target` is the same-target cast the client's text refuses: the words `low`
    /// and `high` keep a guid and it is `target`'s. A buff that noted nothing (a hit that missed) keeps none.
    bool SoulSwapSameTarget(int32 low, int32 high, ObjectGuid target);

    /// The cooldown in milliseconds Glyph of Soul Swap gives Soul Swap: `seconds`, the value of the glyph's first effect
    /// (30), as milliseconds; 0 for 0 or less.
    uint32 SoulSwapGlyphCooldownMs(int32 seconds);
}

#endif
