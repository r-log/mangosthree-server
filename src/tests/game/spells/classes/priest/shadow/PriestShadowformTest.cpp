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

/// Tests of priest/shadow/Shadowform.cpp: the look Shadowform shows by glyph and the two Shadowform rows' calls that
/// cast and remove nothing. The scripts run on bare Creatures (update fields allocated; no map, template or AI). The
/// casts of the look and its removal need a map: scenario 1247 records them in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/shadow/Shadowform.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/DBCStructure.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

TEST(PriestShadowSpells_ShadowformShowsTheGlyphedLookOnlyToAPriestWhoHoldsTheGlyph)
{
    CHECK_EQ(Priest::ShadowformLook(false), SHADOWFORM_LOOK);
    CHECK_EQ(Priest::ShadowformLook(true), SHADOWFORM_GLYPHED_LOOK);
    CHECK(Priest::ShadowformLook(false) != Priest::ShadowformLook(true));

    // The two looks are the client's: 107903 for the form, 107904 for the glyphed one.
    CHECK_EQ(SHADOWFORM_LOOK, uint32(107903));
    CHECK_EQ(SHADOWFORM_GLYPHED_LOOK, uint32(107904));
}

TEST(PriestShadowSpells_TheFormsRowsCastAndRemoveNothingAtTheCallsThatAreNotTheirs)
{
    SpellHandlerRegistry registry;
    Priest::RegisterShadowform(registry);
    BareCreature priest;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellEntry const& form = SpellRow(row, SHADOWFORM);

    // The aura-apply row at the call before the holder is added casts no look: the holder is not on the priest yet.
    AuraApplyContext before(priest, &priest, form, AuraHandle(holder), false);
    CHECK(registry.Dispatch<AuraApplyHook>(SHADOWFORM, before).IsContinue());
    CHECK_EQ(priest.Auras().GetSpellAuraHolderMap().size(), std::size_t(0));

    // The aura-remove row on a priest who holds neither look takes nothing off him and leaves his other holders: it
    // removes by the looks' ids only.
    HolderStorage otherStorage;
    SpellAuraHolder& other = EmptyHolder(otherStorage);
    priest.HoldAura(GLYPH_OF_SHADOW, other);
    AuraRemoveContext removal(priest, &priest, form, AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(registry.Dispatch<AuraRemoveHook>(SHADOWFORM, removal).IsContinue());
    CHECK_EQ(priest.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
    CHECK(priest.Auras().HasAura(GLYPH_OF_SHADOW));
}
