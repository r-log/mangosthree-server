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

/// The aura storage of a unit is its UnitAuras part.
///
/// An `Aura` cannot be constructed in this binary -- its constructor reaches `sSpellStore`,
/// whose identity assert is fatal without a loaded DBC set -- and neither can a
/// `SpellAuraHolder`. That is exactly why the storage is testable: it holds the two
/// pointer types and never dereferences, copies through, or deletes what it stores, so
/// pointers to sentinel bytes drive every operation it has. Nothing here ever reads a byte
/// of `slots`; the addresses are the whole point. The part is reached as a bare creature's
/// `Auras()`, a creature with its update fields allocated and no world, map, template or AI.
///
/// What is pinned is the behaviour `Unit` relies on and could not otherwise prove without a
/// live world: insertion order inside one spell id, the erasure-safe update walk and its
/// rule, and the deferred-deletion lists' order and emptiness.

#include "support/TestHarness.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <vector>

alignas(16) static unsigned char slots[8][16];

static SpellAuraHolder* Holder(int i)
{
    return reinterpret_cast<SpellAuraHolder*>(slots[i]);
}

static Aura* AuraAt(int i)
{
    return reinterpret_cast<Aura*>(slots[i]);
}

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI. The sentinel pointers the
    // tests store are their own: the holders and the per-type lists leave the part before the creature goes.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                for (int type = 0; type < TOTAL_AURAS; ++type)
                {
                    Auras().ByType(AuraType(type)).clear();
                }
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };
}

TEST(UnitAurasStore_BoundsKeepInsertionOrder)
{
    BareCreature unitC;
    UnitAuras& c = unitC.Auras();
    c.AddHolder(100, Holder(0));
    c.AddHolder(200, Holder(1));
    c.AddHolder(100, Holder(2));

    UnitAuras::SpellAuraHolderBounds bounds = c.GetSpellAuraHolderBounds(100);
    std::vector<SpellAuraHolder*> found;
    for (UnitAuras::SpellAuraHolderMap::iterator it = bounds.first; it != bounds.second; ++it)
    {
        found.push_back(it->second);
    }

    CHECK_EQ(found.size(), size_t(2));
    CHECK(found[0] == Holder(0));
    CHECK(found[1] == Holder(2));

    // the other id is untouched, and a missing id is an empty range
    CHECK(c.GetSpellAuraHolderBounds(200).first->second == Holder(1));
    CHECK(c.GetSpellAuraHolderBounds(300).first == c.GetSpellAuraHolderBounds(300).second);
    CHECK_EQ(c.GetSpellAuraHolderMap().size(), size_t(3));
}

TEST(UnitAurasStore_UpdateWalkVisitsEveryHolderOnce)
{
    BareCreature unitC;
    UnitAuras& c = unitC.Auras();
    c.AddHolder(10, Holder(0));
    c.AddHolder(20, Holder(1));
    c.AddHolder(20, Holder(2));
    c.AddHolder(30, Holder(3));

    std::vector<SpellAuraHolder*> seen;
    for (SpellAuraHolder* h = c.BeginUpdate(); h; h = c.NextUpdate())
    {
        seen.push_back(h);
    }

    CHECK_EQ(seen.size(), size_t(4));
    CHECK(seen[0] == Holder(0));
    CHECK(seen[1] == Holder(1));
    CHECK(seen[2] == Holder(2));
    CHECK(seen[3] == Holder(3));

    // the walk leaves the iterator at end(), which is what UnitAuras::RemoveSpellAuraHolder's
    // rule relies on outside an update
    CHECK(c.NextUpdate() == NULL);

    // an empty container walks zero times
    BareCreature unitEmpty;
    UnitAuras& empty = unitEmpty.Auras();
    CHECK(empty.BeginUpdate() == NULL);
}

TEST(UnitAurasStore_EraseUnderUpdateIteratorResumesAtTheNext)
{
    // Unit::Update's hazard: a holder's UpdateHolder() removes the holder the walk is
    // standing on. NextUpdate() has already returned Holder(0) and moved on to Holder(1),
    // so the entry at risk is Holder(1) -- erasing it must leave the walk on Holder(2),
    // neither skipping it nor repeating Holder(1).
    BareCreature unitC;
    UnitAuras& c = unitC.Auras();
    c.AddHolder(10, Holder(0));
    c.AddHolder(20, Holder(1));
    c.AddHolder(30, Holder(2));
    c.AddHolder(40, Holder(3));

    SpellAuraHolder* first = c.BeginUpdate();
    CHECK(first == Holder(0));

    UnitAuras::SpellAuraHolderBounds bounds = c.GetSpellAuraHolderBounds(20);
    CHECK(bounds.first != bounds.second);
    c.EraseHolder(bounds.first);
    CHECK_EQ(c.GetSpellAuraHolderMap().size(), size_t(3));

    std::vector<SpellAuraHolder*> rest;
    for (SpellAuraHolder* h = c.NextUpdate(); h; h = c.NextUpdate())
    {
        rest.push_back(h);
    }

    CHECK_EQ(rest.size(), size_t(2));
    CHECK(rest[0] == Holder(2));
    CHECK(rest[1] == Holder(3));
}

TEST(UnitAurasStore_EraseElsewhereLeavesTheWalkAlone)
{
    BareCreature unitC;
    UnitAuras& c = unitC.Auras();
    c.AddHolder(10, Holder(0));
    c.AddHolder(20, Holder(1));
    c.AddHolder(30, Holder(2));
    c.AddHolder(40, Holder(3));

    CHECK(c.BeginUpdate() == Holder(0));

    // a LATER element: the iterator is on Holder(1), so erasing Holder(3) must not move it
    UnitAuras::SpellAuraHolderBounds later = c.GetSpellAuraHolderBounds(40);
    c.EraseHolder(later.first);

    std::vector<SpellAuraHolder*> rest;
    for (SpellAuraHolder* h = c.NextUpdate(); h; h = c.NextUpdate())
    {
        rest.push_back(h);
    }

    CHECK_EQ(rest.size(), size_t(2));
    CHECK(rest[0] == Holder(1));
    CHECK(rest[1] == Holder(2));

    // and an EARLIER element, one the walk has already handed out, is equally harmless
    BareCreature unitD;
    UnitAuras& d = unitD.Auras();
    d.AddHolder(10, Holder(0));
    d.AddHolder(20, Holder(1));
    d.AddHolder(30, Holder(2));

    CHECK(d.BeginUpdate() == Holder(0));
    UnitAuras::SpellAuraHolderBounds earlier = d.GetSpellAuraHolderBounds(10);
    d.EraseHolder(earlier.first);

    CHECK(d.NextUpdate() == Holder(1));
    CHECK(d.NextUpdate() == Holder(2));
    CHECK(d.NextUpdate() == NULL);
}

TEST(UnitAurasStore_TakeDeferredReturnsBothListsInOrderAndEmpties)
{
    BareCreature unitC;
    UnitAuras& c = unitC.Auras();
    CHECK(c.DeferredEmpty());

    c.DeferDelete(AuraAt(0));
    CHECK(!c.DeferredEmpty());
    c.DeferDelete(Holder(1));
    c.DeferDelete(AuraAt(2));
    c.DeferDelete(Holder(3));
    c.DeferDelete(Holder(4));

    UnitAuras::AuraList auras;
    UnitAuras::SpellAuraHolderList holders;
    c.TakeDeferred(auras, holders);

    CHECK_EQ(auras.size(), size_t(2));
    UnitAuras::AuraList::const_iterator a = auras.begin();
    CHECK(*a++ == AuraAt(0));
    CHECK(*a++ == AuraAt(2));

    CHECK_EQ(holders.size(), size_t(3));
    UnitAuras::SpellAuraHolderList::const_iterator h = holders.begin();
    CHECK(*h++ == Holder(1));
    CHECK(*h++ == Holder(3));
    CHECK(*h++ == Holder(4));

    // Unit::~Unit asserts on this, and UnitAuras::CleanupDeletedAuras deletes what it took: the
    // container must be empty the moment it hands the lists over, or something is deleted
    // twice.
    CHECK(c.DeferredEmpty());

    UnitAuras::AuraList again;
    UnitAuras::SpellAuraHolderList againHolders;
    c.TakeDeferred(again, againHolders);
    CHECK(again.empty());
    CHECK(againHolders.empty());
}

TEST(UnitAurasStore_ByTypeHoldsWhatWasAddedAndDropsWhatWasRemoved)
{
    BareCreature unitC;
    UnitAuras& c = unitC.Auras();
    CHECK(c.ByType(SPELL_AURA_MOD_STUN).empty());

    c.ByType(SPELL_AURA_MOD_STUN).push_back(AuraAt(0));
    c.ByType(SPELL_AURA_MOD_STUN).push_back(AuraAt(1));
    c.ByType(SPELL_AURA_MOD_ROOT).push_back(AuraAt(2));

    UnitAuras const& ro = c;
    CHECK_EQ(ro.GetAurasByType(SPELL_AURA_MOD_STUN).size(), size_t(2));
    CHECK(ro.GetAurasByType(SPELL_AURA_MOD_STUN).front() == AuraAt(0));
    CHECK(ro.GetAurasByType(SPELL_AURA_MOD_STUN).back() == AuraAt(1));
    CHECK_EQ(ro.GetAurasByType(SPELL_AURA_MOD_ROOT).size(), size_t(1));

    // UnitAuras::RemoveAura's spelling
    c.ByType(SPELL_AURA_MOD_STUN).remove(AuraAt(0));
    CHECK_EQ(ro.GetAurasByType(SPELL_AURA_MOD_STUN).size(), size_t(1));
    CHECK(ro.GetAurasByType(SPELL_AURA_MOD_STUN).front() == AuraAt(1));

    // the other types are untouched, including the last slot of the array
    CHECK_EQ(ro.GetAurasByType(SPELL_AURA_MOD_ROOT).size(), size_t(1));
    CHECK(ro.GetAurasByType(AuraType(TOTAL_AURAS - 1)).empty());
    c.ByType(AuraType(TOTAL_AURAS - 1)).push_back(AuraAt(3));
    CHECK_EQ(ro.GetAurasByType(AuraType(TOTAL_AURAS - 1)).size(), size_t(1));

    // per-type lists and the holder map are separate stores
    CHECK(c.GetSpellAuraHolderMap().empty());
    CHECK(c.DeferredEmpty());
}

TEST(UnitAurasStore_AHolderGivingAnAuraStateIsFoundByItsSpell)
{
    BareCreature unit;
    UnitAuras& auras = unit.Auras();
    CHECK(!HasHolderGivingAuraState(auras, AURA_STATE_DEFENSE));
    auras.AddHolder(48266, Holder(0));    // Frost Presence gives none
    auras.AddHolder(348, Holder(1));      // Immolate gives another state
    CHECK(!HasHolderGivingAuraState(auras, AURA_STATE_DEFENSE));
    CHECK(HasHolderGivingAuraState(auras, AURA_STATE_CONFLAGRATE));
    auras.AddHolder(48263, Holder(2));    // Blood Presence
    CHECK(HasHolderGivingAuraState(auras, AURA_STATE_DEFENSE));
}

TEST(UnitAurasStore_ADeathKnightsDefenseWindowLastsTenSeconds)
{
    CHECK_EQ(ReactiveWindowMs(REACTIVE_DEFENSE, CLASS_DEATH_KNIGHT), uint32(10000));
    for (uint8 unitClass : { CLASS_WARRIOR, CLASS_PALADIN, CLASS_ROGUE, CLASS_MAGE })
    {
        CHECK_EQ(ReactiveWindowMs(REACTIVE_DEFENSE, unitClass), uint32(REACTIVE_TIMER_START));
    }
    CHECK_EQ(ReactiveWindowMs(REACTIVE_HUNTER_PARRY, CLASS_HUNTER), uint32(REACTIVE_TIMER_START));
    CHECK_EQ(ReactiveWindowMs(REACTIVE_OVERPOWER, CLASS_WARRIOR), uint32(REACTIVE_TIMER_START));
    CHECK_EQ(ReactiveWindowMs(REACTIVE_OVERPOWER, CLASS_DEATH_KNIGHT), uint32(REACTIVE_TIMER_START));
}
