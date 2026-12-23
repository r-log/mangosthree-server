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

/// Tests of the leaves of the warlock's bane of havoc (destruction/BaneOfHavoc.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "support/SpellHandlerGolden.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "spells/data/SpellMgr.h"
#include "Utilities/ObjectGuid.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/warlock/ItemSpells.h"
#include "spells/classes/warlock/demonology/Decimation.h"
#include "spells/classes/warlock/destruction/BaneOfHavoc.h"
#include "spells/classes/warlock/destruction/NetherProtection.h"
#include "spells/classes/warlock/destruction/NetherWard.h"
#include "spells/classes/warlock/pets/Voidwalker.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

using namespace WarlockTests;

namespace
{
    uint32 const HAVOC_TRACKER = 85466;

    uint32 const HAVOC_COPY = 85455;

    uint32 const HELLFIRE_BURN = 1949;

    uint32 const SEED_EXPLOSION = 27285;
}

TEST(WarlockHavocWards_TheSixFilesHoldTheirEighteenRowsInTheGameAndTheGolden)
{
    // Bane of Havoc: the apply and the removal of the bane, the tracker's on-proc row; Nether Ward: the amount rows of the
    // two armors, the apply and the removal of the talent; Nether Protection: the check-proc and on-proc rows of both
    // ranks; the Voidwalker, Decimation's two ranks and Cheat Death: a check-proc row each; the item spells (WL28) add
    // the on-proc rows of the three set bonuses. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterBaneOfHavoc(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterNetherWard(registry), uint32(4));
    CHECK_EQ(Warlock::RegisterNetherProtection(registry), uint32(4));
    CHECK_EQ(Warlock::RegisterVoidwalker(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterDecimation(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterItemSpells(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(18));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(6));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(6));

    struct Key
    {
        uint32 site;
        uint32 spellId;
    };
    Key const keys[] =
    {
        { AuraAmountHook::Key, DEMON_ARMOR },
        { AuraAmountHook::Key, FEL_ARMOR },
        { AuraApplyHook::Key, BANE_OF_HAVOC },
        { AuraApplyHook::Key, NETHER_WARD_TALENT },
        { AuraRemoveHook::Key, BANE_OF_HAVOC },
        { AuraRemoveHook::Key, NETHER_WARD_TALENT },
        { CheckProcHook::Key, NETHER_PROTECTION_RANK_1 },
        { CheckProcHook::Key, NETHER_PROTECTION_RANK_2 },
        { CheckProcHook::Key, CONSUME_SHADOWS },
        { CheckProcHook::Key, DECIMATION_RANK_1 },
        { CheckProcHook::Key, DECIMATION_RANK_2 },
        { CheckProcHook::Key, CHEAT_DEATH },
        { OnProcHook::Key, HAVOC_TRACKER },
        { OnProcHook::Key, NETHER_PROTECTION_RANK_1 },
        { OnProcHook::Key, NETHER_PROTECTION_RANK_2 },
        { OnProcHook::Key, 37377 },
        { OnProcHook::Key, 37381 },
        { OnProcHook::Key, 39437 },
    };
    std::vector<std::pair<uint32, uint32> > const own = registry.Keys();
    CHECK_EQ(own.size(), sizeof(keys) / sizeof(keys[0]));
    for (Key const& key : keys)
    {
        CHECK(SpellHandlerGolden::Holds(std::make_pair(key.site, key.spellId)));
        CHECK(std::binary_search(own.begin(), own.end(), std::make_pair(key.site, key.spellId)));
    }

    // The game's table runs the same bodies.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraAmountHook>(DEMON_ARMOR) == registry.Find<AuraAmountHook>(DEMON_ARMOR));
    CHECK(game.Find<AuraAmountHook>(FEL_ARMOR) == registry.Find<AuraAmountHook>(FEL_ARMOR));
    CHECK(game.Find<AuraApplyHook>(BANE_OF_HAVOC) == registry.Find<AuraApplyHook>(BANE_OF_HAVOC));
    CHECK(game.Find<AuraRemoveHook>(NETHER_WARD_TALENT) == registry.Find<AuraRemoveHook>(NETHER_WARD_TALENT));
    CHECK(game.Find<OnProcHook>(HAVOC_TRACKER) == registry.Find<OnProcHook>(HAVOC_TRACKER));
    CHECK(game.Find<CheckProcHook>(CHEAT_DEATH) == registry.Find<CheckProcHook>(CHEAT_DEATH));

    // The talent's two ranks and the two armors share their bodies, as do Decimation's two ranks.
    CHECK(registry.Find<CheckProcHook>(NETHER_PROTECTION_RANK_1) == registry.Find<CheckProcHook>(NETHER_PROTECTION_RANK_2));
    CHECK(registry.Find<OnProcHook>(NETHER_PROTECTION_RANK_1) == registry.Find<OnProcHook>(NETHER_PROTECTION_RANK_2));
    CHECK(registry.Find<AuraAmountHook>(DEMON_ARMOR) == registry.Find<AuraAmountHook>(FEL_ARMOR));
    CHECK(registry.Find<CheckProcHook>(DECIMATION_RANK_1) == registry.Find<CheckProcHook>(DECIMATION_RANK_2));

    // The copy has no row: the engine's own cast handles it, and its attributes (no crit, no done bonus, the table) decide
    // its number. Nor have the armors a proc row here (Fel Armor's are WarlockFelArmorDarkIntentTest's), the buffs, the
    // Voidwalker's trigger spell, Decimation's buff and the item's trigger spell.
    CHECK(registry.Find<CritChanceHook>(HAVOC_COPY) == NULL);
    CHECK(registry.Find<OnProcHook>(HAVOC_COPY) == NULL);
    CHECK(registry.Find<OnProcHook>(BANE_OF_HAVOC) == NULL);
    CHECK(registry.Find<OnProcHook>(DEMON_ARMOR) == NULL);
    for (uint32 spellId : { uint32(54370), uint32(54372), uint32(54501), uint32(63165), uint32(63167), uint32(28846), uint32(91711) })
    {
        CHECK(registry.Find<CheckProcHook>(spellId) == NULL);
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(WarlockHavocWards_TheCopyIsAShareOfTheDamageCutAsTheEngineCutsIt)
{
    CHECK_EQ(Warlock::HavocShare(1000, 15), int32(150));
    CHECK_EQ(Warlock::HavocShare(7, 15), int32(1));         // 105 over 100
    CHECK_EQ(Warlock::HavocShare(6, 15), int32(0));         // 90 over 100
    CHECK_EQ(Warlock::HavocShare(1, 15), int32(0));
    CHECK_EQ(Warlock::HavocShare(1409, 15), int32(211));    // 21135 over 100

    // Nothing for no damage or a percent that gives none.
    CHECK_EQ(Warlock::HavocShare(0, 15), int32(0));
    CHECK_EQ(Warlock::HavocShare(-1000, 15), int32(0));
    CHECK_EQ(Warlock::HavocShare(1000, 0), int32(0));
    CHECK_EQ(Warlock::HavocShare(1000, -15), int32(0));

    // The product is reckoned wide: the largest damage cannot overflow, and a hundred percent is the whole of it.
    CHECK_EQ(Warlock::HavocShare(INT32_MAX, 15), int32(322122547));
    CHECK_EQ(Warlock::HavocShare(INT32_MAX, 100), INT32_MAX);
    CHECK_EQ(Warlock::HavocShare(INT32_MAX, 1000), INT32_MAX);
}

TEST(WarlockHavocWards_ADamageEventIsCopiedUnlessItHasNoSpellNoVictimNoDamageOrIsOneOfTheFourExceptions)
{
    // His direct hits and ticks and each unit an area spell strikes are copied, and so is his burn of himself.
    CHECK(Warlock::HavocCopies(INCINERATE, true, 1000, false));
    CHECK(Warlock::HavocCopies(IMMOLATE, true, 1, false));
    CHECK(Warlock::HavocCopies(RAIN_OF_FIRE_TICK, true, 1000, false));
    CHECK(Warlock::HavocCopies(HELLFIRE_BURN, true, 700, false));

    // The copy itself, Seed of Corruption's explosion and Hellfire's tick at the units around him are not.
    CHECK(!Warlock::HavocCopies(HAVOC_COPY, true, 1000, false));
    CHECK(!Warlock::HavocCopies(SEED_EXPLOSION, true, 1000, false));
    CHECK(!Warlock::HavocCopies(HELLFIRE_TICK, true, 1000, false));

    // No spell (a melee swing: physical damage is not copied), no victim, no damage and the baned unit itself.
    CHECK(!Warlock::HavocCopies(0, true, 1000, false));
    CHECK(!Warlock::HavocCopies(INCINERATE, false, 1000, false));
    CHECK(!Warlock::HavocCopies(INCINERATE, true, 0, false));
    CHECK(!Warlock::HavocCopies(INCINERATE, true, -5, false));
    CHECK(!Warlock::HavocCopies(INCINERATE, true, 1000, true));
    CHECK(!Warlock::HavocCopies(IMMOLATE, true, 1000, true));
}

TEST(WarlockHavocWards_TheTrackerAndTheBaneRowsCastAndRemoveNothingForAnAuraWhoseCasterIsNotFound)
{
    BareCreature target;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // The apply, before and after the holder is added, with no caster: the row casts nothing and lets the engine go on.
    AuraApplyContext before(target, NULL, SpellRowOfSchool(row, BANE_OF_HAVOC), AuraHandle(holder), false);
    CHECK(game.Dispatch<AuraApplyHook>(BANE_OF_HAVOC, before).IsContinue());
    AuraApplyContext after(target, NULL, SpellRowOfSchool(row, BANE_OF_HAVOC), AuraHandle(holder), true);
    CHECK(game.Dispatch<AuraApplyHook>(BANE_OF_HAVOC, after).IsContinue());

    // The removal, in each mode that matters, with no caster: nothing is removed.
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DISPEL })
    {
        AuraRemoveContext removed(target, NULL, SpellRowOfSchool(row, BANE_OF_HAVOC), AuraHandle(holder), mode);
        CHECK(game.Dispatch<AuraRemoveHook>(BANE_OF_HAVOC, removed).IsContinue());
    }
}

TEST(WarlockHavocWards_TheTrackerCopiesNothingForAnEffectButTheFirstAndForAWarlockWhoseBaneStandsOnNoUnit)
{
    // A bare warlock has no tracked single-target aura, so no unit is baned: every event answers CANT_TRIGGER, a spell's
    // hit, a tick and a swing alike, as does the tracker's effect but the first.
    BareCreature warlock;
    BareCreature victim;
    for (uint32 procSpellId : { INCINERATE, IMMOLATE, HELLFIRE_BURN, uint32(0) })
    {
        CHECK(OnProcWithSchoolMask(HAVOC_TRACKER, warlock, &victim, EFFECT_INDEX_0, procSpellId, 4, 0, 1400) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProcWithSchoolMask(HAVOC_TRACKER, warlock, NULL, EFFECT_INDEX_0, procSpellId, 4, 0, 1400) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
    for (SpellEffectIndex index : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        CHECK(OnProcWithSchoolMask(HAVOC_TRACKER, warlock, &victim, index, INCINERATE, 4, 0, 1400) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
}

TEST(WarlockHavocWards_TheTrackerAnswersCantTriggerForABaneWhoseUnitIsNotFoundOnHisMap)
{
    // His list names a unit of his bane, but he is in no world and so has no map to find it on: nothing is copied.
    BareCreature warlock;
    BareCreature victim;
    SpellRowStorage baneRow;
    UnitAuras::TrackedAuraTargetMap& tracked = warlock.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
    tracked.insert(UnitAuras::TrackedAuraTargetMap::value_type(&SpellRowOfSchool(baneRow, BANE_OF_HAVOC),
                                                          ObjectGuid(HIGHGUID_UNIT, uint32(600061), uint32(600061))));
    CHECK(OnProcWithSchoolMask(HAVOC_TRACKER, warlock, &victim, EFFECT_INDEX_0, INCINERATE, 4, 0, 1400) == SPELL_AURA_PROC_CANT_TRIGGER);
    tracked.clear();
}
