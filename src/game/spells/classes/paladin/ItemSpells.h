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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_ITEMSPELLS_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_ITEMSPELLS_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file ItemSpells.h
 * @brief The paladin's item spells, those that no spell line or talent teaches: the leaf of ItemSpells.cpp.
 *
 * Fourteen proc auras of items and sets, and one item's dummy effect. Their spell family is the paladin's, and a unit
 * of any class that may wear the item holds them, so no row asks for a paladin. Seven are dummy auras: Holy Power
 * (28789, Tier 3), the Ashtongue Talisman of Zeal (40470), the Tier 8 Holy 2P Bonus (64890), the Tiny Abomination in a
 * Jar (71406, 71545) and Heartpierce (71880, 71892). Seven are proc-trigger auras whose trigger spell in the client
 * data does not exist, but for the last: Healing Discount (37705), Soul Preserver (60510), the four trinkets that
 * gather charges and release them (37657, 54841, 67712, 67758) and Bonus Healing (40971). The dummy effect is Blessing
 * of Faith (37877, Lower City Prayerbook).
 */

namespace Paladin
{
    /// Registers the item spells' rows on `registry`: the on-proc rows of the fourteen auras and Blessing of Faith's
    /// dummy-effect row; answers 15, the rows registered.
    uint32 RegisterItemSpells(SpellHandlerRegistry& registry);

    /// The buff Holy Power (28789) casts at a unit of class `classId`: 28795 for a paladin, priest, shaman or druid,
    /// 28793 for a mage or warlock, 28791 for a hunter or rogue, 28790 for a warrior; 0 for any other class.
    uint32 HolyPowerBuff(uint8 classId);

    /// The buff Blessing of Faith (37877) casts for a target of class `classId`: 37878 for a druid, 37879 for a
    /// paladin, 37880 for a priest, 37881 for a shaman; 0 for any other class.
    uint32 BlessingOfFaithBuff(uint8 classId);

    /// The spell the Ashtongue Talisman of Zeal (40470) casts, and its chance in percent.
    struct TalismanCast
    {
        uint32 spellId;
        float chance;
    };

    /// What 40470 casts after the proc spell `procSpellId`: 40471 at 15 percent after Holy Light (635) or Flash of
    /// Light (19750), 40472 at 50 percent after a Judgement (20187, 31804, 54158); spell 0 for any other spell and for
    /// none (`procSpellId` 0): the proc fails.
    TalismanCast TalismanOfZealCast(uint32 procSpellId);

    /// The buff Heartpierce `auraId` (71880, or the heroic 71892) casts for a wearer whose power is `powerType`
    /// (energy, rage or mana; the heroic casts its own buffs); 0 for any other power.
    uint32 HeartpierceBuff(uint32 auraId, uint8 powerType);

    /// A trinket that gathers a charge per proc and releases them all at once: the aura, the charge it casts at the
    /// wearer and the spell the full stack casts at the victim.
    struct ChargedTrinket
    {
        uint32 aura;
        uint32 charge;
        uint32 release;
    };

    /// The charged trinket of the aura `auraId` (37657, 54841, 67712 or 67758); NULL for any other.
    ChargedTrinket const* FindChargedTrinket(uint32 auraId);

    /// The stacks of Mote of Anger (71432, of `stackLimit`) at which the trinket `auraId` releases them: the limit for
    /// 71406, one fewer for the heroic 71545.
    uint32 MoteReleaseStack(uint32 auraId, uint32 stackLimit);

    /// Whether `spellId` is a strike the motes release (71433, main hand, or 71434, off hand). Such a strike grants no
    /// mote.
    bool IsManifestAnger(uint32 spellId);
}

#endif
