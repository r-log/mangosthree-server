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

/// Tests of the leaves of the warlock's burning embers (destruction/BurningEmbers.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "support/SpellHandlerGolden.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/ObjectGuid.h"
#include "ai/CreatureAI.h"
#include "spells/classes/warlock/destruction/BurningEmbers.h"
#include "spells/classes/warlock/pets/Imp.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <cstdint>
#include <utility>

using namespace WarlockTests;

namespace
{
    uint32 const BURNING_EMBERS_RANK_1 = 91986;

    uint32 const BURNING_EMBERS_RANK_2 = 85112;

    uint32 const BURNING_EMBER = 85421;

    uint32 const SOUL_FIRE = 6353;

    // The on-proc row of `spellId` for an event of `procSpellId` (0 for no spell) that dealt `damage`, at effect `index` of
    // the aura held by `owner`, whose amount is `amount`, with `victim` the other unit of the event (NULL for none).
    SpellAuraProcResult OnProcWithDamage(uint32 spellId, BareCreatureLeavingAuras& owner, BareCreatureLeavingAuras* victim, SpellEffectIndex index,
                               uint32 procSpellId, int32 amount, uint32 damage)
    {
        SpellRowStorage auraRow;
        SpellRowStorage procRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        SpellCooldownMgr cooldowns;
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procRow, procSpellId) : NULL;
        OnProcContext ctx(owner, victim, SpellRow(auraRow, spellId), index, AuraHandle(holder), procSpell,
                          PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, amount, ObjectGuid(), 0,
                          NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<OnProcHook>(spellId, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }
}

TEST(WarlockImpTalents_TheTwoFilesHoldTheirThreeRowsInTheGame)
{
    // Burning Embers: an on-proc row for each of its two ranks; the Imp: one after-hit row. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterBurningEmbers(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterImp(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { BURNING_EMBERS_RANK_1, BURNING_EMBERS_RANK_2 })
    {
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
    }
    CHECK(registry.Find<AfterHitHook>(FIREBOLT) != NULL);
    CHECK(game.Find<AfterHitHook>(FIREBOLT) == registry.Find<AfterHitHook>(FIREBOLT));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), FIREBOLT)));

    // The talent's two ranks share their body.
    CHECK(registry.Find<OnProcHook>(BURNING_EMBERS_RANK_1) == registry.Find<OnProcHook>(BURNING_EMBERS_RANK_2));

    // The ember itself, Empowered Imp's two ranks and the Imp's passive and buff, Soul Fire and the Imp's other spells
    // have no row of these files: the ember is cast, and the engine's tables carry the rest.
    for (uint32 spellId : { BURNING_EMBER, uint32(47220), uint32(47221), uint32(54278), uint32(47283), SOUL_FIRE, FIREBOLT })
    {
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
    for (uint32 spellId : { BURNING_EMBER, SOUL_FIRE, uint32(54278), uint32(47283), uint32(6307) })
    {
        CHECK(registry.Find<AfterHitHook>(spellId) == NULL);
    }
}

TEST(WarlockImpTalents_TheTalentsRankIsReadFromItsSpellAndTheEmberIsOneSpell)
{
    CHECK_EQ(Warlock::BurningEmbersRank(BURNING_EMBERS_RANK_1), uint32(1));
    CHECK_EQ(Warlock::BurningEmbersRank(BURNING_EMBERS_RANK_2), uint32(2));
    for (uint32 spellId : { uint32(0), BURNING_EMBER, uint32(47220), uint32(47221), uint32(54278), SOUL_FIRE, FIREBOLT })
    {
        CHECK_EQ(Warlock::BurningEmbersRank(spellId), uint32(0));
    }
    CHECK_EQ(Warlock::BurningEmberSpell(), BURNING_EMBER);
}

TEST(WarlockImpTalents_TheEmbersCapIsSevenTenthsOfTheSpellPowerForEachRankAndTheFlatPartOverSevenTicks)
{
    // The client's text: "(($SP*0.7+$m2)/7)" for rank 1, "(($SP*1.4+$m2)/7)" for rank 2.
    CHECK_EQ(Warlock::EmberCap(2000, 1, 141), int32(220));
    CHECK_EQ(Warlock::EmberCap(2000, 2, 141), int32(420));
    CHECK_EQ(Warlock::EmberCap(1000, 1, 70), int32(110));
    CHECK_EQ(Warlock::EmberCap(1000, 2, 141), int32(220));

    // No spell power: the flat part alone, over the seven ticks (141 over 7 is 20, 70 over 7 is 10).
    CHECK_EQ(Warlock::EmberCap(0, 2, 141), int32(20));
    CHECK_EQ(Warlock::EmberCap(0, 1, 70), int32(10));

    // A spell power or a flat part below 0 counts as 0, so the cap is never negative.
    CHECK_EQ(Warlock::EmberCap(-500, 2, 141), int32(20));
    CHECK_EQ(Warlock::EmberCap(2000, 2, -5), int32(400));
    CHECK_EQ(Warlock::EmberCap(-500, 2, -5), int32(0));

    // A rank of 0 has no spell power share.
    CHECK_EQ(Warlock::EmberCap(2000, 0, 141), int32(20));

    // The share of the spell power is cut as the engine cuts: 1001 x 7 / 10 is 700, not 700.7.
    CHECK_EQ(Warlock::EmberCap(1001, 1, 0), int32(100));
}

TEST(WarlockImpTalents_AHitAddsItsShareToTheTickUpToTheCap)
{
    // A hit adds its percent over the seven ticks, cut: 1409 x 30 / 100 is 422, over 7 is 60 (a cap of 0 leaves the tick
    // uncapped: there is no spell power and no flat part to cap by).
    CHECK_EQ(Warlock::BurningEmberTick(1409, 30, 2, 0, 0, 0), int32(60));

    // A second hit adds to the tick the ember held: 2813 x 30 / 100 is 843, over 7 is 120, and 60 and 120 are 180.
    CHECK_EQ(Warlock::BurningEmberTick(2813, 30, 2, 100000, 100000, 60), int32(180));

    // The talent's own percents: 25 for rank 1, 50 for rank 2. 1409 x 25 / 100 is 352, over 7 is 50; 1409 x 50 / 100 is
    // 704, over 7 is 100.
    CHECK_EQ(Warlock::BurningEmberTick(1409, 25, 1, 100000, 100000, 0), int32(50));
    CHECK_EQ(Warlock::BurningEmberTick(1409, 50, 2, 100000, 100000, 0), int32(100));

    // The cap: a big hit at 2000 spell power and a flat part of 141 is cut to the rank 2 cap, 420.
    CHECK_EQ(Warlock::BurningEmberTick(10000, 50, 2, 2000, 141, 0), int32(420));
    CHECK_EQ(Warlock::BurningEmberTick(10000, 25, 1, 2000, 141, 0), int32(220));

    // A tick that grows past the cap is held at it, whatever it held.
    CHECK_EQ(Warlock::BurningEmberTick(7000, 50, 2, 2000, 141, 400), int32(420));

    // A hit that deals nothing adds nothing: the answer is the tick the ember holds, or 0 for none.
    CHECK_EQ(Warlock::BurningEmberTick(0, 50, 2, 2000, 141, 100), int32(100));
    CHECK_EQ(Warlock::BurningEmberTick(0, 50, 2, 2000, 141, 0), int32(0));
    CHECK_EQ(Warlock::BurningEmberTick(-300, 50, 2, 2000, 141, 100), int32(100));

    // A percent of 0 or less adds nothing either.
    CHECK_EQ(Warlock::BurningEmberTick(1000, 0, 2, 2000, 141, 30), int32(30));
    CHECK_EQ(Warlock::BurningEmberTick(1000, -5, 2, 2000, 141, 30), int32(30));

    // A tick the ember holds above the cap (a warlock whose spell power fell) is brought down to it; a tick of less than 0
    // counts as none.
    CHECK_EQ(Warlock::BurningEmberTick(0, 50, 2, 2000, 141, 500), int32(420));
    CHECK_EQ(Warlock::BurningEmberTick(0, 50, 2, 2000, 141, -3), int32(0));
    CHECK_EQ(Warlock::BurningEmberTick(1409, 50, 2, 2000, 141, -3), int32(100));

    // A huge hit and a huge tick cannot overflow: the sum is cut to what an int32 holds.
    CHECK_EQ(Warlock::BurningEmberTick(INT32_MAX, 50, 2, 0, 0, INT32_MAX), int32(INT32_MAX));
}

TEST(WarlockImpTalents_AnEffectButTheFirstReachesNoBurningEmbersRow)
{
    // The talent's second effect (the cap's flat part) reaches the row for the same hit of Soul Fire, and a dummy aura
    // reaches a row once for each of its effects: only the first answers.
    BareCreatureLeavingAuras owner;
    BareCreatureLeavingAuras victim;
    for (SpellEffectIndex index : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        for (uint32 spellId : { BURNING_EMBERS_RANK_1, BURNING_EMBERS_RANK_2 })
        {
            CHECK(OnProcWithDamage(spellId, owner, &victim, index, SOUL_FIRE, 50, 1200) == SPELL_AURA_PROC_CANT_TRIGGER);
            CHECK(OnProcWithDamage(spellId, owner, &victim, index, SOUL_FIRE, 0, 0) == SPELL_AURA_PROC_CANT_TRIGGER);
        }
    }
}

TEST(WarlockImpTalents_BurningEmbersCastsNothingForAnEventThatIsNotASoulFireHitOnAUnit)
{
    BareCreatureLeavingAuras owner;
    BareCreatureLeavingAuras victim;
    for (uint32 spellId : { BURNING_EMBERS_RANK_1, BURNING_EMBERS_RANK_2 })
    {
        // Another spell of his (Immolate, Shadow Bolt), the Imp's Firebolt (a hit of the Imp's starts no proc of his), a
        // swing: no event.
        for (uint32 procSpellId : { IMMOLATE, SHADOW_BOLT, FIREBOLT, uint32(0) })
        {
            CHECK(OnProcWithDamage(spellId, owner, &victim, EFFECT_INDEX_0, procSpellId, 50, 1200) == SPELL_AURA_PROC_CANT_TRIGGER);
        }

        // Soul Fire's hit with no unit it hit: nothing to burn.
        CHECK(OnProcWithDamage(spellId, owner, NULL, EFFECT_INDEX_0, SOUL_FIRE, 50, 1200) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
}

TEST(WarlockImpTalents_BurningEmbersFailsForATalentWithNoPercentAndAHitThatDealtNothing)
{
    // The row answers before it asks the world for anything: an amount of 0 or less casts nothing and fails, and so does
    // a hit absorbed in full.
    BareCreatureLeavingAuras owner;
    BareCreatureLeavingAuras victim;
    for (uint32 spellId : { BURNING_EMBERS_RANK_1, BURNING_EMBERS_RANK_2 })
    {
        CHECK(OnProcWithDamage(spellId, owner, &victim, EFFECT_INDEX_0, SOUL_FIRE, 0, 1200) == SPELL_AURA_PROC_FAILED);
        CHECK(OnProcWithDamage(spellId, owner, &victim, EFFECT_INDEX_0, SOUL_FIRE, -25, 1200) == SPELL_AURA_PROC_FAILED);
        CHECK(OnProcWithDamage(spellId, owner, &victim, EFFECT_INDEX_0, SOUL_FIRE, 50, 0) == SPELL_AURA_PROC_FAILED);
    }
}
