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

/// Tests of the mage's Mage Ward, the script of spells/classes/mage/arcane/MageWard.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/MageWard.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"

using namespace MageTests;

TEST(MageScripts_AMageWardThatDamageUsesUpBringsBlazingSpeedOnlyWithMoltenShields)
{
    // The decision: the ward's last point used up by damage (the shield-break mode) with a caster who knows Molten
    // Shields; a break for a caster without the talent gives nothing, and so do its running out, a cancel, a dispel, a
    // plain removal, a re-application, a death, a delete, a tracked aura's replacement, a target limit and a break of a
    // crowd control by damage.
    CHECK(Mage::MageWardTriggersBlazingSpeed(AURA_REMOVE_BY_SHIELD_BREAK, true));
    CHECK(!Mage::MageWardTriggersBlazingSpeed(AURA_REMOVE_BY_SHIELD_BREAK, false));
    AuraRemoveMode const silent[] =
    {
        AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEFAULT,
        AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_DELETE, AURA_REMOVE_BY_TRACKING,
        AURA_REMOVE_BY_TARGET_LIMIT, AURA_REMOVE_BY_DAMAGE,
    };
    for (AuraRemoveMode mode : silent)
    {
        CHECK(!Mage::MageWardTriggersBlazingSpeed(mode, true));
        CHECK(!Mage::MageWardTriggersBlazingSpeed(mode, false));
    }

    // The script stands for 543 at the aura-remove hook, in the game's table too, and lets the removal's boosts run
    // every time. A ward that ran out, a break with no caster (one the server cannot find) and a break whose caster
    // lacks Molten Shields (11094) cast nothing; a break whose caster holds 11094 goes on to the cast of Blazing Speed
    // (31643), which the test's spell store lacks, so nothing is cast.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<AuraRemoveHook>(registry, MAGE_WARD_IDS);
    BareCreature mage;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    AuraRemoveContext ranOut(mage, &mage, SpellRow(row, 543), AuraHandle(holder), AURA_REMOVE_BY_EXPIRE);
    CHECK(registry.Dispatch<AuraRemoveHook>(543, ranOut).IsContinue());
    AuraRemoveContext noCaster(mage, NULL, SpellRow(row, 543), AuraHandle(holder), AURA_REMOVE_BY_SHIELD_BREAK);
    CHECK(registry.Dispatch<AuraRemoveHook>(543, noCaster).IsContinue());
    AuraRemoveContext noTalent(mage, &mage, SpellRow(row, 543), AuraHandle(holder), AURA_REMOVE_BY_SHIELD_BREAK);
    CHECK(registry.Dispatch<AuraRemoveHook>(543, noTalent).IsContinue());
    HolderStorage talentStorage;
    mage.HoldAura(11094, EmptyHolder(talentStorage));
    CHECK(mage.Auras().HasAura(11094));
    AuraRemoveContext broken(mage, &mage, SpellRow(row, 543), AuraHandle(holder), AURA_REMOVE_BY_SHIELD_BREAK);
    CHECK(registry.Dispatch<AuraRemoveHook>(543, broken).IsContinue());
    CHECK(sSpellStore.LookupEntry(31643) == NULL);
    CHECK(!mage.Auras().HasAura(31643));
}
