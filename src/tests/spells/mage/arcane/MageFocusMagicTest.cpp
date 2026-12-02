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

/// Tests of the mage's Focus Magic, the script of spells/classes/mage/arcane/FocusMagic.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/mage/MageTestHelpers.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/data/SpellTables.h"

using namespace MageTests;

TEST(MageScripts_FocusMagicsBuffIsCastByItsMageAtHimself)
{
    // Focus Magic's buff (54648) has one effect, at its caster: the mage who cast Focus Magic casts it, so it lands on
    // him and never on the unit Focus Magic is on, whose crit procs it.
    BareCreature mage;
    BareCreature holder;
    CHECK(FocusMagicBuffCaster(holder, &mage) == &mage);

    // No mage to cast it, or a Focus Magic its holder cast himself: nobody casts the buff and the proc fails.
    CHECK(FocusMagicBuffCaster(holder, NULL) == NULL);
    CHECK(FocusMagicBuffCaster(holder, &holder) == NULL);
}

TEST(MageScripts_FocusMagicsProcTriggerEffectCastsNothing)
{
    // The row: Focus Magic at the proc hook, the same body in the game's table; its crit-chance effect's legacy row,
    // which casts the buff for the mage, stays in the game's table.
    AddProcEffectRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<OnProcHook>(registry, FOCUS_MAGIC_IDS);
    CHECK(SpellHandlerRegistry::Game().Find<SpellCritChanceAuraProcMageSite>(54646) != NULL);

    // A crit of the unit's Fireball: effect 1, the client's trigger of the buff, ends its proc casting nothing; effect
    // 0, the unit's +3% spell crit, goes on to the crit-chance proc.
    BareCreature holderUnit;
    BareCreature camel;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage fireballRow;
    SpellEntry const& fireball = SpellRow(fireballRow, 133);
    SpellHandlerOutcome<SpellAuraProcResult> trigger = Proc(registry, holderUnit, 54646, EFFECT_INDEX_1, holder, &fireball,
                                                            PROC_EX_CRITICAL_HIT, 0, &camel, 900);
    CHECK(trigger.IsReturn());
    CHECK_EQ(int(trigger.GetValue()), int(SPELL_AURA_PROC_CANT_TRIGGER));
    SpellHandlerOutcome<SpellAuraProcResult> crit = Proc(registry, holderUnit, 54646, EFFECT_INDEX_0, holder, &fireball,
                                                         PROC_EX_CRITICAL_HIT, 3, &camel, 900);
    CHECK(crit.IsContinue());
}
