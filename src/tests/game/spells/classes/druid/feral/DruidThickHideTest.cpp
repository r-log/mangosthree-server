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

#include "support/TestHarness.h"
#include "spells/classes/druid/feral/ThickHide.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/auras/SpellAuras.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "support/SpellHandlerGolden.h"

#include <cstddef>
#include <utility>

/**
 * @file DruidThickHideTest.cpp
 * @brief Thick Hide (spells/classes/druid/feral/ThickHide.cpp): the percent each rank gives in Bear Form and the
 * ranks' rows.
 */

namespace
{
    // The three ranks' second effect as the client's data holds it: a dummy aura on the caster of 26, 52 and 78. Put
    // into the spell and effect stores once for the rest of the run; no other test reads them.
    void AddThickHideRanks()
    {
        static ServerSpell ranks[3];
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        uint32 const ids[3] = { 16929, 16930, 16931 };
        int32 const percents[3] = { 26, 52, 78 };
        for (std::size_t i = 0; i < 3; ++i)
        {
            ranks[i].Entry().ID = ids[i];
            ranks[i].effect.SpellID = ids[i];
            ranks[i].effect.EffectIndex = EFFECT_INDEX_1;
            ranks[i].effect.Effect = SPELL_EFFECT_APPLY_AURA;
            ranks[i].effect.EffectAura = SPELL_AURA_DUMMY;
            ranks[i].effect.EffectBasePoints = percents[i];
            ranks[i].effect.ImplicitTarget_0 = TARGET_SELF;
            sSpellStore.SetEntry(ids[i], &ranks[i].Entry());
            AddSpellEffectEntry(&ranks[i].effect);
        }
    }
}

TEST(DruidThickHide_EachRankGivesItsSecondEffectsPercent)
{
    AddThickHideRanks();
    CHECK_EQ(Druid::ThickHideArmor(16929), int32(26));
    CHECK_EQ(Druid::ThickHideArmor(16930), int32(52));
    CHECK_EQ(Druid::ThickHideArmor(16931), int32(78));
    CHECK_EQ(Druid::ThickHideArmor(0), int32(0));
}

TEST(DruidThickHide_EveryRankHasBothRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterThickHide(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : Druid::THICK_HIDE)
    {
        CHECK(game.Find<AuraApplyHook>(rank) != NULL);
        CHECK(game.Find<AuraRemoveHook>(rank) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), rank)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), rank)));
    }
}
