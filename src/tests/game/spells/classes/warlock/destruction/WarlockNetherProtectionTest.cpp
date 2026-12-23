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

/// Tests of the leaves of the warlock's nether protection (destruction/NetherProtection.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

namespace
{
    uint32 const FROSTBOLT = 116;
}

TEST(WarlockHavocWards_NetherProtectionIsRefusedForAHitThatNoAbsorbTookAnythingOf)
{
    BareCreature warlock;
    BareCreature camel;
    for (uint32 spellId : { NETHER_PROTECTION_RANK_1, NETHER_PROTECTION_RANK_2 })
    {
        // Return(false): the whole holder is left out of the event.
        CHECK_EQ(CheckProcWithVictim(spellId, warlock, &camel, 1400, 0), 0);
        CHECK_EQ(CheckProcWithVictim(spellId, warlock, &camel, 0, 0), 0);
        CHECK_EQ(CheckProcWithVictim(spellId, warlock, NULL, 1400, 0), 0);

        // Continue: the engine's own rules decide, for a hit an absorb took part of and for one it took whole.
        CHECK_EQ(CheckProcWithVictim(spellId, warlock, &camel, 900, 500), 1);
        CHECK_EQ(CheckProcWithVictim(spellId, warlock, &camel, 0, 1400), 1);
    }
}

TEST(WarlockHavocWards_NetherProtectionCastsNothingForAnEffectButTheFirstAnEventWithNoSpellOrAPhysicalOne)
{
    BareCreature warlock;
    BareCreature camel;
    for (uint32 spellId : { NETHER_PROTECTION_RANK_1, NETHER_PROTECTION_RANK_2 })
    {
        // The second effect (the +100 on Nether Ward's chance) reaches the row for the same hit.
        for (SpellEffectIndex index : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
        {
            CHECK(OnProcWithSchoolMask(spellId, warlock, &camel, index, FROSTBOLT, SPELL_SCHOOL_MASK_FROST, 15, 0) == SPELL_AURA_PROC_CANT_TRIGGER);
        }

        // No spell (a swing), a physical spell, and a spell of no school give no buff.
        CHECK(OnProcWithSchoolMask(spellId, warlock, &camel, EFFECT_INDEX_0, 0, 0, 15, 0) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProcWithSchoolMask(spellId, warlock, &camel, EFFECT_INDEX_0, 172, SPELL_SCHOOL_MASK_NORMAL, 15, 0) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProcWithSchoolMask(spellId, warlock, &camel, EFFECT_INDEX_0, 172, SPELL_SCHOOL_MASK_NONE, 15, 0) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
}

TEST(WarlockHavocWards_TheTalentsRowsLeaveAWarlockInNoArmorAsTheyFindHim)
{
    // A warlock in no armor: learning or losing the talent changes nothing and the engine goes on.
    BareCreature warlock;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    AuraApplyContext before(warlock, &warlock, SpellRowOfSchool(row, NETHER_WARD_TALENT), AuraHandle(holder), false);
    CHECK(game.Dispatch<AuraApplyHook>(NETHER_WARD_TALENT, before).IsContinue());
    AuraApplyContext after(warlock, &warlock, SpellRowOfSchool(row, NETHER_WARD_TALENT), AuraHandle(holder), true);
    CHECK(game.Dispatch<AuraApplyHook>(NETHER_WARD_TALENT, after).IsContinue());
    AuraRemoveContext removed(warlock, &warlock, SpellRowOfSchool(row, NETHER_WARD_TALENT), AuraHandle(holder),
                              AURA_REMOVE_BY_DEFAULT);
    CHECK(game.Dispatch<AuraRemoveHook>(NETHER_WARD_TALENT, removed).IsContinue());
    CHECK(warlock.Auras().GetSpellAuraHolderMap().empty());
}
