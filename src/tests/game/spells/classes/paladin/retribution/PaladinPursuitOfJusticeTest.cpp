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

/// Tests of spells/classes/paladin/retribution/PursuitOfJustice.cpp: the two on-proc rows it registers (the ranks 26022
/// and 26023, one body), in the game's table and the golden too; the mechanics that strike him (a stun, a fear or a
/// root, the spell's own or an effect's, and no freeze); and the row's answer, for spells whose category rows hold a
/// stun, a fear, a root, a freeze or no mechanic: it casts the gain for the first three at its first effect and fails
/// the proc at the aura's other effects, for a melee event, a freeze and a spell with no mechanic. The gain, the 8
/// seconds shared with Blessed Life and the speed are scenario 2073's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStores.h"
#include "spells/classes/paladin/retribution/PursuitOfJustice.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The two ranks of Pursuit of Justice (Spell.dbc) and the gain they cast.
    uint32 const kRankOne = 26022;
    uint32 const kRankTwo = 26023;
    uint32 const kGain = 89024;

    // The bit of a mechanic in a mechanic mask (GetAllSpellMechanicMask: mechanic n is bit n - 1).
    uint32 Bit(uint32 mechanic)
    {
        return 1u << (mechanic - 1);
    }

    // The Camel's four controls of scenario 2073 and a spell with no mechanic (Fire Blast), and the category rows the
    // tests give the controls: each holds the spell's mechanic, as SpellCategories.dbc does (a stun 12, a fear 5, a
    // root 7, a freeze 13). The unit tests' spell store holds no effect row for them, so the category's mechanic is
    // the whole mask.
    uint32 const kStun = 7922;
    uint32 const kFear = 29168;
    uint32 const kRoot = 4167;
    uint32 const kFreeze = 3355;
    uint32 const kNoMechanic = 20623;
    uint32 const kFirstCategory = 94976;
    uint32 const kMechanics[4] = { 12, 5, 7, 13 };
    SpellCategoriesEntry s_categories[4];

    // Puts the four category rows (kFirstCategory on, in the order of kMechanics) into the store once.
    void StoreCategories()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        for (uint32 i = 0; i < 4; ++i)
        {
            s_categories[i].Mechanic = kMechanics[i];
            sSpellCategoriesStore.SetEntry(kFirstCategory + i, &s_categories[i]);
        }
    }

    // The category row of `spellId` among the four controls, 0 for any other spell.
    uint32 CategoryOf(uint32 spellId)
    {
        switch (spellId)
        {
            case kStun:     return kFirstCategory;
            case kFear:     return kFirstCategory + 1;
            case kRoot:     return kFirstCategory + 2;
            case kFreeze:   return kFirstCategory + 3;
            default:        return 0;
        }
    }

    // The on-proc row's answer, for `rank`, to an event of the spell `procSpellId` (0: a melee event) at the aura's
    // effect `eff`: 0 when it fails the proc (Return with SPELL_AURA_PROC_FAILED), 1 when it casts the gain (Return
    // with SPELL_AURA_PROC_OK; the unit tests' spell store lacks 89024, so the cast lands nothing), -1 for any other
    // outcome.
    int ProcAnswer(SpellHandlerRegistry& registry, uint32 rank, BareCreature& owner, BareCreature& attacker,
                   SpellEffectIndex eff, uint32 procSpellId)
    {
        StoreCategories();
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, rank);
        SpellEntry const* procSpell = NULL;
        if (procSpellId)
        {
            SpellRow(procStorage, procSpellId);
            SpellEntry* row = reinterpret_cast<SpellEntry*>(procStorage.bytes);
            row->CategoriesID = CategoryOf(procSpellId);
            procSpell = row;
        }
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, &attacker, aura, eff, AuraHandle(EmptyHolder(holderStorage)), procSpell,
                          PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, 0, 0, ObjectGuid(), 0, NULL,
                          cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(rank, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() == SPELL_AURA_PROC_FAILED ? 0 : outcome.GetValue() == SPELL_AURA_PROC_OK ? 1 : -1;
    }
}

TEST(PaladinPursuitOfJustice_TheFileHoldsItsTwoRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterPursuitOfJustice(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    CHECK(registry.Find<OnProcHook>(kRankOne) != NULL);
    CHECK(registry.Find<OnProcHook>(kRankTwo) == registry.Find<OnProcHook>(kRankOne));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<OnProcHook>(kRankOne) == registry.Find<OnProcHook>(kRankOne));
    CHECK(game.Find<OnProcHook>(kRankTwo) == registry.Find<OnProcHook>(kRankTwo));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kRankOne)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kRankTwo)));

    // The gain holds none of the file's rows: it is cast, not procced.
    CHECK(registry.Find<OnProcHook>(kGain) == NULL);
}

TEST(PaladinPursuitOfJustice_AStunAFearAndARootStrikeHimAndNoOtherMechanicDoes)
{
    // The spell's mechanic, or an effect's, as the mask of GetAllSpellMechanicMask holds it: 12 (stun), 5 (fear) and 7
    // (root, the talent's "Immobilize") are the three; the other 28 of the 31 are none, a freeze (13) among them.
    for (uint32 mechanic = 1; mechanic <= 31; ++mechanic)
    {
        bool const struck = mechanic == 12 || mechanic == 5 || mechanic == 7;
        CHECK_EQ(Paladin::PursuitOfJusticeStruck(Bit(mechanic)), struck);
    }
    CHECK(!Paladin::PursuitOfJusticeStruck(0));

    // A spell that holds one of the three beside another mechanic (one effect a snare, another a root; a stun with a
    // freeze) is a stun, a fear or a root; a freeze with a snare or an interrupt is not.
    CHECK(Paladin::PursuitOfJusticeStruck(Bit(11) | Bit(7)));
    CHECK(Paladin::PursuitOfJusticeStruck(Bit(13) | Bit(12)));
    CHECK(Paladin::PursuitOfJusticeStruck(Bit(5) | Bit(26) | Bit(13)));
    CHECK(!Paladin::PursuitOfJusticeStruck(Bit(13) | Bit(11)));
    CHECK(!Paladin::PursuitOfJusticeStruck(Bit(13) | Bit(26)));
    CHECK(!Paladin::PursuitOfJusticeStruck(Bit(11) | Bit(9) | Bit(2)));
}

TEST(PaladinPursuitOfJustice_TheRowsCastForAStunFearOrRootAndFailTheSpeedsAMeleeEventAFreezeAndNoMechanic)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterPursuitOfJustice(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature attacker;
    attacker.Be(50249, 3);

    for (uint32 rank : { kRankOne, kRankTwo })
    {
        // A stun, a fear and a root struck at the first effect cast the gain.
        CHECK_EQ(ProcAnswer(registry, rank, owner, attacker, EFFECT_INDEX_0, kStun), 1);
        CHECK_EQ(ProcAnswer(registry, rank, owner, attacker, EFFECT_INDEX_0, kFear), 1);
        CHECK_EQ(ProcAnswer(registry, rank, owner, attacker, EFFECT_INDEX_0, kRoot), 1);

        // The second and third effects (the mounted and flight speeds) never cast, the stun's event or not.
        CHECK_EQ(ProcAnswer(registry, rank, owner, attacker, EFFECT_INDEX_1, kStun), 0);
        CHECK_EQ(ProcAnswer(registry, rank, owner, attacker, EFFECT_INDEX_2, kStun), 0);

        // A melee event holds no spell; a freeze and a spell with no category row hold none of the three.
        CHECK_EQ(ProcAnswer(registry, rank, owner, attacker, EFFECT_INDEX_0, 0), 0);
        CHECK_EQ(ProcAnswer(registry, rank, owner, attacker, EFFECT_INDEX_0, kFreeze), 0);
        CHECK_EQ(ProcAnswer(registry, rank, owner, attacker, EFFECT_INDEX_0, kNoMechanic), 0);
    }
}
