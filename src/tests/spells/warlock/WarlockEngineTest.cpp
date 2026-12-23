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

/// Tests of the engine change the warlock round makes outside any class script: the lock an interrupt puts on a
/// creature's spell school (Creature::ProhibitSpellSchool, IsSpellSchoolLocked, RunDownSpellSchoolLocks) and the creature
/// AI's cast check that reads it (CreatureAI::CanCastSpell). The creature is a bare one (update fields allocated; no
/// world, map, template or AI of its own), so the cast check is asked only where it answers before it reads the map: a
/// locked school. Scenario 1304 records a locked and an unlocked cast through the creature's AI in play, and
/// SpellMgrTablesTest holds the positivity of target type 25's spells.

#include "support/TestHarness.h"
#include "ai/CreatureAI.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"

#include <cstdint>

namespace
{
    /// The time of Spell Lock's lock, 19647's duration in the client's data.
    uint32 const SPELL_LOCK_MS = 6000;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    /// A creature AI of no behavior of its own.
    class PlainAI : public CreatureAI
    {
        public:
            explicit PlainAI(Creature* creature) : CreatureAI(creature) {}
    };
}

TEST(WarlockEngine_ACreatureHoldsNoLockUntilAnInterruptPutsOne)
{
    BareCreature creature;
    for (SpellSchoolMask mask : { SPELL_SCHOOL_MASK_NORMAL, SPELL_SCHOOL_MASK_HOLY, SPELL_SCHOOL_MASK_FIRE,
                                  SPELL_SCHOOL_MASK_NATURE, SPELL_SCHOOL_MASK_FROST, SPELL_SCHOOL_MASK_SHADOW,
                                  SPELL_SCHOOL_MASK_ARCANE, SPELL_SCHOOL_MASK_ALL })
    {
        CHECK(!creature.IsSpellSchoolLocked(mask));
    }
}

TEST(WarlockEngine_ALockHoldsTheSchoolsOfItsMaskAndNoOther)
{
    BareCreature creature;
    creature.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FIRE, SPELL_LOCK_MS);
    CHECK(creature.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
    // A spell of two schools is locked when either is: Frostfire (fire and frost) with a fire lock.
    CHECK(creature.IsSpellSchoolLocked(SpellSchoolMask(SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_FROST)));
    for (SpellSchoolMask mask : { SPELL_SCHOOL_MASK_NORMAL, SPELL_SCHOOL_MASK_HOLY, SPELL_SCHOOL_MASK_NATURE,
                                  SPELL_SCHOOL_MASK_FROST, SPELL_SCHOOL_MASK_SHADOW, SPELL_SCHOOL_MASK_ARCANE })
    {
        CHECK(!creature.IsSpellSchoolLocked(mask));
    }

    // A mask of two schools locks both; a lock of no time locks nothing.
    BareCreature both;
    both.ProhibitSpellSchool(SpellSchoolMask(SPELL_SCHOOL_MASK_NATURE | SPELL_SCHOOL_MASK_SHADOW), SPELL_LOCK_MS);
    CHECK(both.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE));
    CHECK(both.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_SHADOW));
    CHECK(!both.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
    BareCreature none;
    none.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FIRE, 0);
    CHECK(!none.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
}

TEST(WarlockEngine_ALockRunsDownByTheUpdatesTimeAndThenFreesItsSchool)
{
    BareCreature creature;
    creature.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FIRE, SPELL_LOCK_MS);
    creature.RunDownSpellSchoolLocks(3000);
    CHECK(creature.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
    creature.RunDownSpellSchoolLocks(2999);
    CHECK(creature.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
    creature.RunDownSpellSchoolLocks(1);
    CHECK(!creature.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
    // Running a free school down again keeps it free.
    creature.RunDownSpellSchoolLocks(100000);
    CHECK(!creature.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));

    // One update longer than the lock frees it at once.
    BareCreature over;
    over.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FROST, SPELL_LOCK_MS);
    over.RunDownSpellSchoolLocks(SPELL_LOCK_MS + 1);
    CHECK(!over.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FROST));
}

TEST(WarlockEngine_EachSchoolRunsDownOnItsOwnAndALongerLockIsKept)
{
    BareCreature creature;
    creature.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FIRE, SPELL_LOCK_MS);
    creature.RunDownSpellSchoolLocks(4000);
    // Frost is locked 4 s after fire; fire has 2 s left, frost 6 s.
    creature.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FROST, SPELL_LOCK_MS);
    creature.RunDownSpellSchoolLocks(2000);
    CHECK(!creature.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
    CHECK(creature.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FROST));
    creature.RunDownSpellSchoolLocks(3999);
    CHECK(creature.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FROST));
    creature.RunDownSpellSchoolLocks(1);
    CHECK(!creature.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FROST));

    // A shorter lock put on a school leaves the longer one; a longer one replaces the shorter.
    BareCreature kept;
    kept.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FIRE, SPELL_LOCK_MS);
    kept.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FIRE, 3000);
    kept.RunDownSpellSchoolLocks(3000);
    CHECK(kept.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
    kept.RunDownSpellSchoolLocks(3000);
    CHECK(!kept.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
    BareCreature replaced;
    replaced.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FIRE, 3000);
    replaced.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FIRE, SPELL_LOCK_MS);
    replaced.RunDownSpellSchoolLocks(5999);
    CHECK(replaced.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
}

TEST(WarlockEngine_TheCreatureAIsCastCheckRefusesALockedSchoolAsAStateFailure)
{
    BareCreature creature;
    PlainAI ai(&creature);
    ServerSpell fire;
    fire.Entry().ID = 990821;
    fire.Entry().SchoolMask = SPELL_SCHOOL_MASK_FIRE;

    // A fire spell with the fire school locked: refused before the checks that read the map, which a bare creature
    // cannot answer (a free school's answer is scenario 1304's).
    creature.ProhibitSpellSchool(SPELL_SCHOOL_MASK_FIRE, SPELL_LOCK_MS);
    CHECK_EQ(int(ai.CanCastSpell(&creature, &fire.Entry(), false)), int(CAST_FAIL_STATE));
    // A cast a script makes as triggered is not checked for its state, so the lock does not refuse it.
    CHECK(ai.CanCastSpell(&creature, &fire.Entry(), true) != CAST_FAIL_STATE);
}
