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

/// Tests of spells/classes/paladin/retribution/ActsOfSacrifice.cpp: the one row it registers (the after-cast row of
/// Cleanse, 4987), in the game's table and the golden too; which spell of the ones the paladin holds the pick takes
/// (the first harmful one whose mechanics hold a root, else the first that holds a snare, a positive slow skipped, a
/// stun or a daze none); and the row's refusals that touch nothing: a Cleanse at a friend, and one by a paladin
/// without the talent. The removal of a root and a snare in play is scenario 2092's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/ActsOfSacrifice.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Cleanse and the two ranks of Acts of Sacrifice (Spell.dbc).
    uint32 const kCleanse = 4987;
    uint32 const kRankOne = 85446;
    uint32 const kRankTwo = 85795;

    // The masks of the mechanics the pick reads and two it leaves: root 7, snare 11, stun 12, daze 27.
    uint32 const kRoot = 1u << (MECHANIC_ROOT - 1);
    uint32 const kSnare = 1u << (MECHANIC_SNARE - 1);
    uint32 const kStun = 1u << (MECHANIC_STUN - 1);
    uint32 const kDaze = 1u << (MECHANIC_DAZE - 1);

    // A held spell for the pick: its id, its mechanics and whether it is harmful.
    Paladin::HeldSpell Held(uint32 spellId, uint32 mask, bool harmful)
    {
        Paladin::HeldSpell const spell = { spellId, mask, harmful };
        return spell;
    }

    // A paladin with the update fields allocated, who can hold the talent's holder (a bare one: the row reads only
    // whether it is there, the unit tests' spell store holds none of the spells).
    class Sacrificing : public BareCreature
    {
        public:
            Sacrificing()
            {
                Be(50249, 7);
            }

            // Puts `holder` in his holder map under `spellId`; the test keeps the holder.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    // The after-cast row of Cleanse for a cast by `paladin` at `target` (NULL: no explicit target): it answers
    // Continue.
    void AfterCast(SpellHandlerRegistry& registry, Sacrificing& paladin, Unit* target)
    {
        SpellRowStorage storage;
        AfterCastContext ctx(paladin, SpellRow(storage, kCleanse), 0, target, false, 0.0f, 0.0f, 0.0f, 0);
        CHECK(registry.Dispatch<AfterCastHook>(kCleanse, ctx).IsContinue());
    }
}

TEST(PaladinActsOfSacrifice_TheFileHoldsItsOneRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterActsOfSacrifice(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterCastHook>(kCleanse) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(kCleanse) == registry.Find<AfterCastHook>(kCleanse));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), kCleanse)));

    // The talent's ranks hold no row: their cost and cooldown cuts are the engine's spell modifiers, and the row is
    // Cleanse's.
    for (uint32 rank : { kRankOne, kRankTwo })
    {
        CHECK(registry.Find<AfterCastHook>(rank) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), rank)));
    }
}

TEST(PaladinActsOfSacrifice_ARootIsTakenBeforeASnareWhateverTheirOrder)
{
    // A snare held at a lower id than a root: the root goes (the first harmful one whose mask holds root).
    Paladin::HeldSpell const snareFirst[] = { Held(116, kSnare, true), Held(122, kRoot, true) };
    CHECK_EQ(Paladin::ActsOfSacrificePick(snareFirst, 2), uint32(122));

    // Two roots: the first of them in the order given (the holder map's, the lowest id).
    Paladin::HeldSpell const twoRoots[] = { Held(122, kRoot, true), Held(339, kRoot, true), Held(116, kSnare, true) };
    CHECK_EQ(Paladin::ActsOfSacrificePick(twoRoots, 3), uint32(122));

    // A spell whose mask holds both a root and a snare is a root.
    Paladin::HeldSpell const both[] = { Held(116, kSnare, true), Held(60000, kRoot | kSnare, true) };
    CHECK_EQ(Paladin::ActsOfSacrificePick(both, 2), uint32(60000));

    // With no root the first snare goes, and only that one.
    Paladin::HeldSpell const snares[] = { Held(116, kSnare, true), Held(1715, kSnare, true) };
    CHECK_EQ(Paladin::ActsOfSacrificePick(snares, 2), uint32(116));
}

TEST(PaladinActsOfSacrifice_APositiveSpellAStunAndADazeAreNeverTaken)
{
    // A positive slow (a self snare, a root a friend put on him for good) is skipped, for a harmful one after it.
    Paladin::HeldSpell const positiveFirst[] = { Held(100, kSnare, false), Held(116, kSnare, true) };
    CHECK_EQ(Paladin::ActsOfSacrificePick(positiveFirst, 2), uint32(116));
    Paladin::HeldSpell const positiveRoot[] = { Held(100, kRoot, false), Held(116, kSnare, true) };
    CHECK_EQ(Paladin::ActsOfSacrificePick(positiveRoot, 2), uint32(116));

    // Nothing harmful with a root or a snare takes none: a positive one alone, a stun, a daze, a spell of no mechanic.
    Paladin::HeldSpell const positive[] = { Held(100, kSnare, false), Held(101, kRoot, false) };
    CHECK_EQ(Paladin::ActsOfSacrificePick(positive, 2), uint32(0));
    Paladin::HeldSpell const others[] = { Held(853, kStun, true), Held(5116, kDaze, true), Held(1126, 0, true) };
    CHECK_EQ(Paladin::ActsOfSacrificePick(others, 3), uint32(0));

    // A stun beside a snare takes the snare, and an empty list takes none.
    Paladin::HeldSpell const mixed[] = { Held(853, kStun, true), Held(116, kSnare, true) };
    CHECK_EQ(Paladin::ActsOfSacrificePick(mixed, 2), uint32(116));
    CHECK_EQ(Paladin::ActsOfSacrificePick(mixed, 0), uint32(0));
}

TEST(PaladinActsOfSacrifice_ACleanseAtAFriendOrWithoutTheTalentTakesNothing)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterActsOfSacrifice(registry);
    HolderStorage holderStorage;
    SpellAuraHolder& talent = EmptyHolder(holderStorage);
    BareCreature friendUnit;
    friendUnit.Be(50249, 8);

    // Without the talent: a Cleanse at himself (no explicit target and himself named) leaves everything as it is.
    {
        Sacrificing paladin;
        AfterCast(registry, paladin, NULL);
        AfterCast(registry, paladin, &paladin);
        CHECK(!paladin.Auras().HasAura(kRankOne));
        CHECK(!paladin.Auras().HasAura(kRankTwo));
    }

    // With the talent: a Cleanse at a friend takes nothing from him (the row stops before it reads his holders), and
    // at himself the unit tests' spell store holds no spell of his holder map, so the pick finds nothing to take.
    {
        Sacrificing paladin;
        paladin.HoldAura(kRankTwo, talent);
        AfterCast(registry, paladin, &friendUnit);
        AfterCast(registry, paladin, NULL);
        AfterCast(registry, paladin, &paladin);
        CHECK(paladin.Auras().HasAura(kRankTwo));
    }
}
