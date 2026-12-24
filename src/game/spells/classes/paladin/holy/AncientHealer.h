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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_ANCIENTHEALER_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_ANCIENTHEALER_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file AncientHealer.h
 * @brief The Holy form of Guardian of Ancient Kings (86669) and its heals (86674, 86678): the leaves of
 * AncientHealer.cpp.
 *
 * The client's text of the aura the form gives the paladin (86674) speaks of "your next 5 heals", and the heal the
 * guardian casts (86678, Light of the Ancient Kings) reads "Heals the target of your last single-target heal and
 * allies within 10 yards of the target". The form (cast by the dispatch in
 * protection/GuardianOfAncientKings.cpp) summons the guardian, 46499, for 30 s and holds a dummy aura of his; the
 * guardian does not fight. AncientHealer.cpp registers seven rows:
 *  - an apply row on the form: once the holder is on the paladin, he casts 86674 at himself, a dummy aura with the
 *    proc flag of a successful positive spell (0x4000), a chance of 100 and no charges, 30 s;
 *  - an aura-remove row on the form: whatever ends the form (the 30 s, the guardian's death, a map change, his death)
 *    takes 86674 off him;
 *  - a pet-death row on the form: the engine runs the summon spell's row for a guardian that dies as for any pet, and
 *    the row takes the owner's own holder of the form off as a cancel, which the row above answers;
 *  - a check-proc row on 86674: only the hit of a direct single-target heal of the paladin counts (the list below),
 *    a heal that healed for something;
 *  - an on-proc row on 86674: the guardian casts 86678 at the healed unit with the amount of the whole heal, and the
 *    holder counts it; the fifth takes 86674 off after its cast, because the cast is handed the proc's own aura, which
 *    is what keeps the copy from starting procs (no Beacon copy, no mastery shield, no second guardian copy);
 *  - an effect-value row and a target row on 86678: its first effect heals the unit it is cast at for the amount it
 *    is cast with, and writes that amount to the cast's word; its second effect heals the allies within 10 yards of
 *    the unit for a tenth of the word, and the unit itself is taken off that list (the text separates the target from
 *    the allies, so it takes the whole heal and not a tenth more).
 * The guardian adds no healing bonus of its own (the spell's coefficient is 0 and the guardian holds no healing aura)
 * and the copy cannot crit (the spell's own attribute). The cast keeps the paladin as the original caster (the aura's
 * caster), so his healing-done percents would apply to it again: the amount it takes holds them and the healed unit's
 * healing-taken percent already, so the spell is in Spells::HealTakesNoDoneBonus and Spells::HealIgnoresTakenPercent.
 */

namespace Paladin
{
    /// Registers the form's apply, aura-remove and pet-death rows (86669), the check-proc and on-proc rows of 86674,
    /// and the target and effect-value rows of 86678 on `registry`; answers 7, the rows registered.
    uint32 RegisterAncientHealer(SpellHandlerRegistry& registry);

    /// The heals of the paladin that 86674 repeats: Holy Shock's heal (25914), Holy Light (635), Flash of Light
    /// (19750), Divine Light (82326), Word of Glory (85673) and Lay on Hands (633). The area heals (Light of Dawn,
    /// Holy Radiance), the heals a talent or a glyph casts (Beacon of Light's copy, Protector of the Innocent,
    /// Enlightened Judgements) and the heals over time are none of them.
    bool AncientHealerRepeats(uint32 spellId);

    /// Whether an event of `spellId` (0 for none: a melee event) is one of the five heals: a heal in the list above,
    /// not periodic (`periodic`), whose event is a hit (`hit`: a normal or a critical hit, which a cast end and a miss
    /// are not).
    bool AncientHealerCounts(uint32 spellId, bool periodic, bool hit);

    /// What the guardian's second effect heals each ally within 10 yards of the healed unit for: a tenth of `amount`,
    /// the whole heal the first effect healed, rounded down; 0 for an amount below 10 and for one below 0.
    int32 AncientHealerShare(int32 amount);

    /// Whether the aura is spent after `used` heals have been repeated: the fifth takes it off (the text's "next 5").
    bool AncientHealerSpent(int32 used);
}

#endif
