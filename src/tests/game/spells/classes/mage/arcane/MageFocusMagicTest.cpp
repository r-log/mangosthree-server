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

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/FocusMagic.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/OnProcHook.h"

using namespace MageTests;

TEST(MageScripts_FocusMagicsBuffIsCastByItsMageAtHimself)
{
    // Focus Magic's buff (54648) has one effect, at its caster: the mage who cast Focus Magic casts it, so it lands on
    // him and never on the unit Focus Magic is on, whose crit procs it.
    BareCreature mage;
    BareCreature holder;
    CHECK(Mage::FocusMagicBuffCaster(holder, &mage) == &mage);

    // No mage to cast it, or a Focus Magic its holder cast himself: nobody casts the buff and the proc fails.
    CHECK(Mage::FocusMagicBuffCaster(holder, NULL) == NULL);
    CHECK(Mage::FocusMagicBuffCaster(holder, &holder) == NULL);
}

TEST(MageScripts_FocusMagicsRowEndsBothOfItsEffectsAndTheBuffNeedsItsMage)
{
    // The row: Focus Magic at the proc hook, the same body in the game's table. It is the spell's only row: no legacy
    // site of the crit-chance procs is left.
    AddProcEffectRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<OnProcHook>(registry, FOCUS_MAGIC_IDS);

    // A crit of the unit's Fireball: effect 1, the client's trigger of the buff, ends its proc casting nothing; effect
    // 0, the unit's +3% spell crit, ends it too, in the mage's name: with no spell in the event it fails, and so it
    // does when the mage who cast Focus Magic is the unit himself (a holder his own caster is), who gets no buff.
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
    SpellHandlerOutcome<SpellAuraProcResult> noSpell = Proc(registry, holderUnit, 54646, EFFECT_INDEX_0, holder, NULL,
                                                            PROC_EX_CRITICAL_HIT, 3, &camel, 900);
    CHECK(noSpell.IsReturn());
    CHECK_EQ(int(noSpell.GetValue()), int(SPELL_AURA_PROC_FAILED));

    static StoredAuras rows;
    SpellEntry const* focusMagic = StoreAuras(rows, 9421646, MAX_EFFECT_INDEX, 3);
    SpellAuraHolder* own = HolderWithOneAura(focusMagic, holderUnit, EFFECT_INDEX_0, 3);
    SpellHandlerOutcome<SpellAuraProcResult> noMage = Proc(registry, holderUnit, 54646, EFFECT_INDEX_0, *own, &fireball,
                                                           PROC_EX_CRITICAL_HIT, 3, &camel, 900);
    CHECK(noMage.IsReturn());
    CHECK_EQ(int(noMage.GetValue()), int(SPELL_AURA_PROC_FAILED));
    delete own;
}
