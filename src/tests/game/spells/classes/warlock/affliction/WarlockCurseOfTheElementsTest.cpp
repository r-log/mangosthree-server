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

/// Tests of the leaves of the warlock's curse of the elements (affliction/CurseOfTheElements.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/ObjectGuid.h"
#include "ai/CreatureAI.h"
#include "spells/classes/warlock/affliction/CurseOfExhaustion.h"
#include "spells/classes/warlock/affliction/CurseOfTheElements.h"
#include "spells/classes/warlock/affliction/CurseOfTongues.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>

using namespace WarlockTests;

namespace
{
    uint32 const CURSE_OF_AGONY_OLD = 18671;

    uint32 const CURSE_OF_AGONY_NPC_A = 69404;

    uint32 const CURSE_OF_AGONY_NPC_B = 71112;

    // The guid parts of the units the tests stand a player and a creature up as.
    uint32 const PLAYER_COUNTER = 600010;

    uint32 const WARLOCK_COUNTER_LIFE_TAP_CURSES = 600017;

    uint32 const CAMEL_COUNTER = 600013;

    // A holder `whole` ms whole with `left` ms left, whose durations are sent.
    SpellAuraHolder& TimedHolder(HolderStorage& storage, int32 whole, int32 left)
    {
        SpellAuraHolder& holder = EmptyHolder(storage);
        holder.SetAuraMaxDuration(whole);
        holder.SetAuraDuration(left);
        return holder;
    }

    // The ten curse and bane ids as the client's data holds them: every one a warlock spell of the curse dispel type.
    SpecificRow const TEN[] =
    {
        { BANE_OF_DOOM,          OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_BANE },
        { BANE_OF_AGONY,         OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_BANE },
        { BANE_OF_HAVOC,         OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_BANE },
        { CURSE_OF_WEAKNESS,     OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_THE_ELEMENTS, OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_TONGUES,      OPTIONS_TONGUES, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_EXHAUSTION,   OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_AGONY_OLD,    OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_AGONY_NPC_A,  OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
        { CURSE_OF_AGONY_NPC_B,  OPTIONS_WARLOCK, CATEGORIES_CURSE, SPELL_CURSE },
    };

    std::size_t const TEN_COUNT = sizeof(TEN) / sizeof(TEN[0]);

    // The new holder of `spellId` landing on `target`, its aura cast by `caster` (NULL: nobody the test finds), `real` as
    // given.
    void ApplyCurse(uint32 spellId, BareCreature& target, BareCreature* caster, SpellAuraHolder& holder, bool real)
    {
        SpellRowStorage storage;
        SpellEntry const& row = SpellRow(storage, spellId);
        AuraApplyContext ctx(target, caster, row, AuraHandle(holder), real);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(spellId, ctx).IsContinue());
    }
}

TEST(WarlockLifeTapCurses_TheTenCurseAndBaneIdsHaveTheirSpecifics)
{
    StoreRows(TEN, TEN_COUNT);
    CHECK_EQ(TEN_COUNT, std::size_t(10));

    // The three banes are SPELL_BANE, the seven others of the curse type SPELL_CURSE.
    for (std::size_t i = 0; i < TEN_COUNT; ++i)
    {
        CHECK_EQ(int(GetSpellSpecific(TEN[i].spellId)), int(TEN[i].specific));
    }

    // A priest spell of the curse type, a warlock spell of no dispel type and a spell the store lacks are neither.
    SpecificRow const others[] =
    {
        { 94540, OPTIONS_PRIEST,  CATEGORIES_CURSE, SPELL_NORMAL },
        { 94541, OPTIONS_WARLOCK, CATEGORIES_NONE,  SPELL_NORMAL },
    };
    StoreRows(others, 2);
    for (SpecificRow const& row : others)
    {
        CHECK_EQ(int(GetSpellSpecific(row.spellId)), int(row.specific));
    }
    CHECK_EQ(int(GetSpellSpecific(94542)), int(SPELL_NORMAL));
    ForgetRowsForLifeTapCurses();
}

TEST(WarlockLifeTapCurses_AWarlockHoldsOneBaneAndOneCurseAndEachReplacesItsOwnKind)
{
    // One of each kind from the same caster: a curse replaces a curse and a bane replaces a bane, and neither replaces
    // the other, as the bane's and the curse's own text asks ("Only one Bane per Warlock", "Only one Curse per
    // Warlock"). The rule that reads the specifics holds a unit's other holders against the new one with these answers.
    CHECK(IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_CURSE, SPELL_CURSE));
    CHECK(IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_BANE, SPELL_BANE));
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_BANE, SPELL_CURSE));
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_CURSE, SPELL_BANE));
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_BANE, SPELL_NORMAL));
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_NORMAL, SPELL_BANE));

    // Another caster's curse and bane are left alone: neither is a one-per-target specific.
    CHECK(!IsSingleFromSpellSpecificPerTarget(SPELL_BANE, SPELL_BANE));
    CHECK(!IsSingleFromSpellSpecificPerTarget(SPELL_CURSE, SPELL_CURSE));
    CHECK(!IsSingleFromSpellSpecificPerTarget(SPELL_BANE, SPELL_CURSE));

    // The ranks rule, for the ranks of another caster's spell, takes the bane as it takes the curse and keeps the two
    // apart.
    CHECK(IsSingleFromSpellSpecificSpellRanksPerTarget(SPELL_CURSE, SPELL_CURSE));
    CHECK(IsSingleFromSpellSpecificSpellRanksPerTarget(SPELL_BANE, SPELL_BANE));
    CHECK(!IsSingleFromSpellSpecificSpellRanksPerTarget(SPELL_BANE, SPELL_CURSE));
    CHECK(!IsSingleFromSpellSpecificSpellRanksPerTarget(SPELL_CURSE, SPELL_BANE));
}

TEST(WarlockLifeTapCurses_EachCurseLastsItsSniffedTimeWhenAPlayerCastsItOnAPlayerOrAPlayersPet)
{
    // The sniff's whole durations on players: the Elements 120 s, Tongues 12 s, Exhaustion 10 s.
    for (CurseCut const& curse : CUTS)
    {
        CHECK_EQ(curse.time(), curse.playerMs);

        // The cut that leaves that time: nothing for a holder with that time or less, and for one that does not run out;
        // the difference for one with more.
        CHECK_EQ(curse.cut(30000000), 30000000 - curse.playerMs);
        CHECK_EQ(curse.cut(curse.playerMs + 1), int32(1));
        CHECK_EQ(curse.cut(curse.playerMs), int32(0));
        CHECK_EQ(curse.cut(curse.playerMs - 1), int32(0));
        CHECK_EQ(curse.cut(0), int32(0));
        CHECK_EQ(curse.cut(-1), int32(0));
    }
    CHECK_EQ(Warlock::CurseOfTheElementsCut(300000), int32(180000));
    CHECK_EQ(Warlock::CurseOfTonguesCut(30000), int32(18000));
    CHECK_EQ(Warlock::CurseOfExhaustionCut(30000), int32(20000));

    for (CurseCut const& curse : CUTS)
    {
        int32 const whole = curse.spellId == CURSE_OF_THE_ELEMENTS ? 300000 : 30000;

        // The caster: a player, the warlock.
        BareCreature warlock;
        warlock.BeAPlayer(WARLOCK_COUNTER_LIFE_TAP_CURSES);

        // A player: the holder's time left and its whole duration are the player's time.
        BareCreature player;
        player.BeAPlayer(PLAYER_COUNTER);
        HolderStorage onPlayer;
        SpellAuraHolder& playerHolder = TimedHolder(onPlayer, whole, whole);
        ApplyCurse(curse.spellId, player, &warlock, playerHolder, true);
        CHECK_EQ(playerHolder.GetAuraDuration(), curse.playerMs);
        CHECK_EQ(playerHolder.GetAuraMaxDuration(), curse.playerMs);

        // A player's pet, and a unit a player charms.
        BareCreature pet;
        pet.Be(416, 600011);
        pet.SetOwnerGuid(ObjectGuid(HIGHGUID_PLAYER, PLAYER_COUNTER));
        HolderStorage onPet;
        SpellAuraHolder& petHolder = TimedHolder(onPet, whole, whole);
        ApplyCurse(curse.spellId, pet, &warlock, petHolder, true);
        CHECK_EQ(petHolder.GetAuraDuration(), curse.playerMs);
        CHECK_EQ(petHolder.GetAuraMaxDuration(), curse.playerMs);

        BareCreature charmed;
        charmed.Be(2961, 600012);
        charmed.BeCharmedBy(ObjectGuid(HIGHGUID_PLAYER, PLAYER_COUNTER));
        HolderStorage onCharmed;
        SpellAuraHolder& charmedHolder = TimedHolder(onCharmed, whole, whole);
        ApplyCurse(curse.spellId, charmed, &warlock, charmedHolder, true);
        CHECK_EQ(charmedHolder.GetAuraDuration(), curse.playerMs);

        // A caster a player owns (his pet) counts as the player: the cut stands.
        BareCreature casterPet;
        casterPet.Be(416, 600015);
        casterPet.SetOwnerGuid(ObjectGuid(HIGHGUID_PLAYER, WARLOCK_COUNTER_LIFE_TAP_CURSES));
        HolderStorage byPet;
        SpellAuraHolder& byPetHolder = TimedHolder(byPet, whole, whole);
        ApplyCurse(curse.spellId, player, &casterPet, byPetHolder, true);
        CHECK_EQ(byPetHolder.GetAuraDuration(), curse.playerMs);

        // A creature, and the pet of a creature, keep the spell's time from a player's curse.
        BareCreature creature;
        creature.Be(CAMEL_ENTRY, CAMEL_COUNTER);
        HolderStorage onCreature;
        SpellAuraHolder& creatureHolder = TimedHolder(onCreature, whole, whole);
        ApplyCurse(curse.spellId, creature, &warlock, creatureHolder, true);
        CHECK_EQ(creatureHolder.GetAuraDuration(), whole);
        CHECK_EQ(creatureHolder.GetAuraMaxDuration(), whole);

        BareCreature creaturesPet;
        creaturesPet.Be(416, 600014);
        creaturesPet.SetOwnerGuid(ObjectGuid(HIGHGUID_UNIT, CAMEL_ENTRY, CAMEL_COUNTER));
        HolderStorage onCreaturesPet;
        SpellAuraHolder& creaturesPetHolder = TimedHolder(onCreaturesPet, whole, whole);
        ApplyCurse(curse.spellId, creaturesPet, &warlock, creaturesPetHolder, true);
        CHECK_EQ(creaturesPetHolder.GetAuraDuration(), whole);

        // A creature's curse on a player, or on a player's pet, is not cut: the cut is a player against a player. The
        // same for a caster a creature owns and for a caster that is not found.
        BareCreature caster;
        caster.Be(CAMEL_ENTRY, CAMEL_COUNTER + 1);
        HolderStorage byCreature;
        SpellAuraHolder& byCreatureHolder = TimedHolder(byCreature, whole, whole);
        ApplyCurse(curse.spellId, player, &caster, byCreatureHolder, true);
        CHECK_EQ(byCreatureHolder.GetAuraDuration(), whole);
        CHECK_EQ(byCreatureHolder.GetAuraMaxDuration(), whole);

        HolderStorage byCreatureOnPet;
        SpellAuraHolder& byCreatureOnPetHolder = TimedHolder(byCreatureOnPet, whole, whole);
        ApplyCurse(curse.spellId, pet, &caster, byCreatureOnPetHolder, true);
        CHECK_EQ(byCreatureOnPetHolder.GetAuraDuration(), whole);

        BareCreature creaturesCharge;
        creaturesCharge.Be(416, 600016);
        creaturesCharge.SetOwnerGuid(ObjectGuid(HIGHGUID_UNIT, CAMEL_ENTRY, CAMEL_COUNTER + 1));
        HolderStorage byCreaturesPet;
        SpellAuraHolder& byCreaturesPetHolder = TimedHolder(byCreaturesPet, whole, whole);
        ApplyCurse(curse.spellId, player, &creaturesCharge, byCreaturesPetHolder, true);
        CHECK_EQ(byCreaturesPetHolder.GetAuraDuration(), whole);

        HolderStorage byNobody;
        SpellAuraHolder& byNobodyHolder = TimedHolder(byNobody, whole, whole);
        ApplyCurse(curse.spellId, player, NULL, byNobodyHolder, true);
        CHECK_EQ(byNobodyHolder.GetAuraDuration(), whole);
        CHECK_EQ(byNobodyHolder.GetAuraMaxDuration(), whole);

        // The call before the add (`real` false) cuts nothing, on a player too.
        HolderStorage before;
        SpellAuraHolder& beforeHolder = TimedHolder(before, whole, whole);
        ApplyCurse(curse.spellId, player, &warlock, beforeHolder, false);
        CHECK_EQ(beforeHolder.GetAuraDuration(), whole);
        CHECK_EQ(beforeHolder.GetAuraMaxDuration(), whole);

        // A holder with less time left than the player's keeps it (a refresh by a dispel's remnant, a saved aura), and its
        // whole duration; one that does not run out is left as it is.
        HolderStorage shorter;
        SpellAuraHolder& shorterHolder = TimedHolder(shorter, whole, curse.playerMs - 1000);
        ApplyCurse(curse.spellId, player, &warlock, shorterHolder, true);
        CHECK_EQ(shorterHolder.GetAuraDuration(), curse.playerMs - 1000);
        CHECK_EQ(shorterHolder.GetAuraMaxDuration(), whole);

        HolderStorage lasting;
        SpellAuraHolder& lastingHolder = TimedHolder(lasting, -1, -1);
        ApplyCurse(curse.spellId, player, &warlock, lastingHolder, true);
        CHECK_EQ(lastingHolder.GetAuraDuration(), int32(-1));
    }

    // The curses with no cut and the banes hold no apply row, so they keep their time on a player.
    CHECK(SpellHandlerRegistry::Game().Find<AuraApplyHook>(CURSE_OF_WEAKNESS) == NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AuraApplyHook>(BANE_OF_DOOM) == NULL);
}
