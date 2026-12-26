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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_POSITIVITYTABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_POSITIVITYTABLES_H

#include "Platform/Define.h"

/**
 * @file PositivityTables.h
 * @brief Which effects and auras count as positive or negative whatever their data says.
 */

/// Whether a spell's dummy effect, script effect or aura of the named kind is positive, or negative, whatever its
/// targets and attributes say; false for a spell the table does not hold.
bool HasPositiveDummyEffect(uint32 spellId);
bool HasNegativeDummyEffect(uint32 spellId);
bool HasPositiveScriptEffect(uint32 spellId);
bool HasPositiveDummyAura(uint32 spellId);
bool HasNegativeDummyAura(uint32 spellId);
bool HasPositivePacifySilenceAura(uint32 spellId);
bool HasNegativeTransformAura(uint32 spellId);
bool HasPositiveScaleAura(uint32 spellId);
bool HasNegativeScaleAura(uint32 spellId);
bool HasPositiveMeleeHasteAura(uint32 spellId);
bool HasPositivePercentDamageAura(uint32 spellId);
bool HasNegativeForceReactionAura(uint32 spellId);
bool HasNegativePhaseAura(uint32 spellId);

#endif
