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

/// Tests of spells/classes/shaman/elemental/LavaFlows.cpp: the remove row it registers on Flame Shock (8050), in the game's
/// table too; the haste each rank set gives; and what the row leaves alone (a removal that is no dispel, a caster that is
/// lost, a shaman with no rank). Scenario 1687 records the haste holders in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/LavaFlows.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const FLAME_SHOCK = 8050;
    uint32 const LAVA_FLOWS_HASTE = 65264;
}

TEST(ShamanLavaFlows_TheFileHoldsItsRemoveRowOnFlameShockInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterLavaFlows(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraRemoveHook>(FLAME_SHOCK) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AuraRemoveHook>(FLAME_SHOCK) == registry.Find<AuraRemoveHook>(FLAME_SHOCK));
}

TEST(ShamanLavaFlows_TheHasteIsTheHighestRankHeldsAmountAndNothingWithNoRank)
{
    // The ranks' own amounts as the client holds them: 30, 60 and 90.
    CHECK_EQ(Shaman::LavaFlowsHaste(true, false, false, 30, 60, 90), 30);
    CHECK_EQ(Shaman::LavaFlowsHaste(false, true, false, 30, 60, 90), 60);
    CHECK_EQ(Shaman::LavaFlowsHaste(false, false, true, 30, 60, 90), 90);
    // Several ranks held: the highest gives it.
    CHECK_EQ(Shaman::LavaFlowsHaste(true, true, false, 30, 60, 90), 60);
    CHECK_EQ(Shaman::LavaFlowsHaste(true, true, true, 30, 60, 90), 90);
    CHECK_EQ(Shaman::LavaFlowsHaste(false, false, false, 30, 60, 90), 0);
}

TEST(ShamanLavaFlows_ARemovalThatIsNoDispelAndACasterThatIsLostOrWithNoRankCastNothing)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterLavaFlows(registry);
    BareCreature target;
    target.Be(50249, 2);
    BareCreature shaman;
    shaman.Be(50249, 3);
    SpellRowStorage spellStorage;
    SpellEntry const& spell = SpellRow(spellStorage, FLAME_SHOCK);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);

    // Every removal but a dispel, with a caster, and a dispel with no caster found: the row goes on, nothing is held.
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE })
    {
        AuraRemoveContext plain(target, &shaman, spell, AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(FLAME_SHOCK, plain).IsContinue());
    }
    AuraRemoveContext lost(target, NULL, spell, AuraHandle(holder), AURA_REMOVE_BY_DISPEL);
    CHECK(registry.Dispatch<AuraRemoveHook>(FLAME_SHOCK, lost).IsContinue());

    // A dispel of a Flame Shock whose caster holds no Lava Flows rank: no haste on him.
    AuraRemoveContext dispelled(target, &shaman, spell, AuraHandle(holder), AURA_REMOVE_BY_DISPEL);
    CHECK(registry.Dispatch<AuraRemoveHook>(FLAME_SHOCK, dispelled).IsContinue());
    CHECK(shaman.Auras().GetSpellAuraHolder(LAVA_FLOWS_HASTE) == NULL);
    CHECK(target.Auras().GetSpellAuraHolder(LAVA_FLOWS_HASTE) == NULL);
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}
