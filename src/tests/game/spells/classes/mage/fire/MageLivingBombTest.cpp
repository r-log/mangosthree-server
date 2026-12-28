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

/// Tests of the mage's Living Bomb, the script of spells/classes/mage/fire/LivingBomb.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/fire/LivingBomb.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/DummyAuraHook.h"

using namespace MageTests;

namespace
{
    // The id the dummy aura script holds: the one mage spell with Living Bomb's class mask and a dummy aura.
    uint32 const LIVING_BOMB_IDS[] = { 44457 };
}

TEST(MageScripts_LivingBombRunsOnTheDummyAuraHook)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    // Its explosion is the dummy aura script's; its holder's apply and removal are Pyromaniac's, as for every DoT
    // Pyromaniac counts.
    for (uint32 spellId : LIVING_BOMB_IDS)
    {
        CHECK(registry.Find<DummyAuraHook>(spellId) != NULL);
        CHECK(game.Find<DummyAuraHook>(spellId) == registry.Find<DummyAuraHook>(spellId));
        CHECK(registry.Find<AuraApplyHook>(spellId) == registry.Find<AuraApplyHook>(PYROMANIAC_DOT_IDS[0]));
        CHECK(registry.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(PYROMANIAC_DOT_IDS[0]));
        CHECK(game.Find<AuraApplyHook>(spellId) == registry.Find<AuraApplyHook>(spellId));
        CHECK(game.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(spellId));
    }
    CHECK_EQ(registry.CountAt(DummyAuraHook::Key), sizeof(LIVING_BOMB_IDS) / sizeof(uint32));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), sizeof(HOT_STREAK_BUFF_IDS) / sizeof(uint32) +
                                                    sizeof(MAGE_WARD_IDS) / sizeof(uint32) +
                                                    sizeof(PYROMANIAC_DOT_IDS) / sizeof(uint32) +
                                                    sizeof(PYROMANIAC_IDS) / sizeof(uint32) +
                                                    sizeof(ARCANE_MISSILES_BUFF_IDS) / sizeof(uint32) +
                                                    sizeof(POLYMORPH_IDS) / sizeof(uint32) +
                                                    sizeof(INVISIBILITY_IDS) / sizeof(uint32) +
                                                    sizeof(ICE_BARRIER_IDS) / sizeof(uint32) +
                                                    sizeof(MANA_SHIELD_BREAK_IDS) / sizeof(uint32) +
                                                    sizeof(RING_FREEZE_IDS) / sizeof(uint32) +
                                                    2);         // Brain Freeze's buff (57761), Quad Core's bonus (70748)
    CHECK_EQ(game.CountAt(DummyAuraHook::Key), SpellHandlerGolden::RowsWithClassScripts(registry, DummyAuraHook::Key));
    CHECK_EQ(game.CountAt(AuraRemoveHook::Key),
             SpellHandlerGolden::RowsWithClassScripts(registry, AuraRemoveHook::Key));

    // At the apply the script goes on to the handler's other steps. At an un-apply for any reason but the aura running
    // out it casts nothing and ends the handler. The amount, the explosion's spell, stays as it is.
    BareCreature target;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    int32 amount = 44461;
    DummyAuraContext applied(target, NULL, SpellRow(row, 44457), EFFECT_INDEX_1, AuraHandle(holder), true,
                             AURA_REMOVE_BY_DEFAULT, amount, NULL);
    CHECK(registry.Dispatch<DummyAuraHook>(44457, applied).IsContinue());
    AuraRemoveMode const silent[] =
    {
        AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEATH,
        AURA_REMOVE_BY_DELETE, AURA_REMOVE_BY_SHIELD_BREAK, AURA_REMOVE_BY_TRACKING, AURA_REMOVE_BY_TARGET_LIMIT,
        AURA_REMOVE_BY_DAMAGE,
    };
    for (AuraRemoveMode mode : silent)
    {
        DummyAuraContext removed(target, NULL, SpellRow(row, 44457), EFFECT_INDEX_1, AuraHandle(holder), false, mode,
                                 amount, NULL);
        CHECK(registry.Dispatch<DummyAuraHook>(44457, removed).IsReturn());
    }
    CHECK_EQ(amount, int32(44461));
}

TEST(MageScripts_LivingBombExplodesOnlyWhenItsAuraRunsOut)
{
    // The aura running out explodes the bomb; a dispel, its target's death, a plain removal, a re-application, a
    // cancel, a broken shield, a tracked aura's replacement, the caster's fourth bomb, a delete and a break by damage
    // do not.
    CHECK(Mage::LivingBombExplodes(AURA_REMOVE_BY_EXPIRE));
    AuraRemoveMode const silent[] =
    {
        AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL,
        AURA_REMOVE_BY_SHIELD_BREAK, AURA_REMOVE_BY_TRACKING, AURA_REMOVE_BY_TARGET_LIMIT, AURA_REMOVE_BY_DELETE,
        AURA_REMOVE_BY_DAMAGE,
    };
    for (AuraRemoveMode mode : silent)
    {
        CHECK(!Mage::LivingBombExplodes(mode));
    }
}
