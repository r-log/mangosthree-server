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

/// Tests of priest/shadow/Dispersion.cpp: the two rows it registers on Dispersion (47585), at the aura-apply and the
/// aura-remove hook, in the game's table too, and what each does where it casts and removes nothing: the apply before
/// the stacking checks, and the apply and the removal on a bare Creature whose spell store holds neither of the two
/// spells Dispersion carries (60069 and 63230), so that the casts end at the store and no aura of them is held to
/// remove. The scripts run on bare Creatures (update fields allocated; no world, map, template or AI). Scenario 1448
/// records both spells held while Dispersion stands and gone after, in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/shadow/Dispersion.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const DISPERSION = 47585;
    uint32 const DISPERSION_REGENERATION = 60069;
    uint32 const DISPERSION_SNARE_IMMUNITY = 63230;
}

TEST(PriestDispersion_TheFileHoldsItsApplyAndRemoveRowsInTheGame)
{
    // Two rows on 47585, one at each hook, no default; neither of its two spells holds a row.
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterDispersion(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(DISPERSION) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(DISPERSION) != NULL);
    CHECK(game.Find<AuraApplyHook>(DISPERSION) == registry.Find<AuraApplyHook>(DISPERSION));
    CHECK(game.Find<AuraRemoveHook>(DISPERSION) == registry.Find<AuraRemoveHook>(DISPERSION));
    for (uint32 spellId : { DISPERSION_REGENERATION, DISPERSION_SNARE_IMMUNITY })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
    }
}

TEST(PriestDispersion_TheApplyCastsNothingBeforeTheStackingChecksAndTheRemovalTakesNothingThatIsNotThere)
{
    SpellHandlerRegistry registry;
    Priest::RegisterDispersion(registry);
    BareCreature priest;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage row;
    SpellEntry const& dispersion = SpellRow(row, DISPERSION);

    // The call before the stacking checks does nothing, with or without a caster.
    AuraApplyContext early(priest, &priest, dispersion, AuraHandle(holder), false);
    CHECK(registry.Dispatch<AuraApplyHook>(DISPERSION, early).IsContinue());
    AuraApplyContext earlyNoCaster(priest, NULL, dispersion, AuraHandle(holder), false);
    CHECK(registry.Dispatch<AuraApplyHook>(DISPERSION, earlyNoCaster).IsContinue());

    // After them, with no 60069 and no 63230 in the spell store, each cast ends at the store; the removal finds no aura
    // of either. Both answer Continue, so that the engine's own boosts run (they hold no case for a priest spell now).
    AuraApplyContext real(priest, &priest, dispersion, AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(DISPERSION, real).IsContinue());
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DEFAULT,
                                 AURA_REMOVE_BY_DISPEL })
    {
        AuraRemoveContext removal(priest, &priest, dispersion, AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(DISPERSION, removal).IsContinue());
    }
    CHECK(priest.Auras().GetSpellAuraHolderMap().empty());
}
