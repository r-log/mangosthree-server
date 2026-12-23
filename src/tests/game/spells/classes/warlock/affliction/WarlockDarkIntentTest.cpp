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

/// Tests of the leaves of the warlock's dark intent (affliction/DarkIntent.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/classes/warlock/affliction/DarkIntent.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>

using namespace WarlockTests;

TEST(WarlockFelArmorDarkIntent_TheTenVariantsAreTheClassesAndADemonReceivesItsClassVariant)
{
    // One variant of the client's data for each of the ten classes, each a spell of its own.
    struct Pair
    {
        uint32 classId;
        uint32 variant;
    };
    Pair const pairs[] =
    {
        { CLASS_WARRIOR, 94313 }, { CLASS_PALADIN, 94323 }, { CLASS_HUNTER, 94320 }, { CLASS_ROGUE, 94324 },
        { CLASS_PRIEST, 94311 }, { CLASS_DEATH_KNIGHT, 94312 }, { CLASS_SHAMAN, 94319 }, { CLASS_MAGE, 85759 },
        { CLASS_WARLOCK, 94310 }, { CLASS_DRUID, 94318 },
    };
    for (Pair const& pair : pairs)
    {
        CHECK_EQ(Warlock::DarkIntentVariant(pair.classId), pair.variant);
    }
    for (std::size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); ++i)
    {
        for (std::size_t j = i + 1; j < sizeof(pairs) / sizeof(pairs[0]); ++j)
        {
            CHECK(pairs[i].variant != pairs[j].variant);
        }
    }
    // Class 0, the class number no class has (10) and one past the last: none.
    CHECK_EQ(Warlock::DarkIntentVariant(0), uint32(0));
    CHECK_EQ(Warlock::DarkIntentVariant(10), uint32(0));
    CHECK_EQ(Warlock::DarkIntentVariant(12), uint32(0));
    CHECK_EQ(Warlock::DarkIntentVariant(255), uint32(0));

    // A demon (a creature) takes the variant of its template's class: a Felhunter or Succubus (class 2, paladin) 94323,
    // an Imp (class 8, mage) 85759, the same as DarkIntentVariant of that class; a class with no variant none.
    BareCreatureLeavingAuras demon;
    for (uint32 classId : { uint32(CLASS_WARRIOR), uint32(CLASS_MAGE), uint32(CLASS_WARLOCK), uint32(CLASS_ROGUE) })
    {
        demon.BeClass(uint8(classId));
        CHECK_EQ(Warlock::DarkIntentVariantOf(demon), Warlock::DarkIntentVariant(classId));
    }
    demon.BeClass(uint8(CLASS_PALADIN));
    CHECK_EQ(Warlock::DarkIntentVariantOf(demon), uint32(94323));
    demon.BeClass(uint8(CLASS_MAGE));
    CHECK_EQ(Warlock::DarkIntentVariantOf(demon), uint32(85759));
    demon.BeClass(uint8(0));
    CHECK_EQ(Warlock::DarkIntentVariantOf(demon), uint32(0));
}

TEST(WarlockFelArmorDarkIntent_OnlyACriticalPeriodicTickGivesAStack)
{
    // A critical tick of damage or of healing: a stack.
    CHECK(Warlock::DarkIntentTakes(TICK, CRIT));
    CHECK(Warlock::DarkIntentTakes(TICK, CRIT | HEAL_TICK));
    CHECK(Warlock::DarkIntentTakes(TICK | HELP, CRIT));

    // A tick that did not crit, a direct critical hit or heal (the 2011-04-27 hotfix), a critical tick he takes, a
    // critical swing, a miss and nothing: none.
    CHECK(!Warlock::DarkIntentTakes(TICK, NORMAL));
    CHECK(!Warlock::DarkIntentTakes(TICK, NORMAL | HEAL_TICK));
    CHECK(!Warlock::DarkIntentTakes(HIT, CRIT));
    CHECK(!Warlock::DarkIntentTakes(HELP, CRIT));
    CHECK(!Warlock::DarkIntentTakes(HELP, CRIT | HEAL_TICK));
    CHECK(!Warlock::DarkIntentTakes(TAKEN_TICK, CRIT));
    CHECK(!Warlock::DarkIntentTakes(SWING, CRIT));
    CHECK(!Warlock::DarkIntentTakes(TICK, PROC_EX_RESIST));
    CHECK(!Warlock::DarkIntentTakes(0, 0));

    // The target gains a third of the variant's own 3.
    CHECK_EQ(Warlock::DarkIntentTargetPercent(), 1);
}

TEST(WarlockFelArmorDarkIntent_TheLinksRowsGateOnTheTickAndCastNothingElse)
{
    BareCreatureLeavingAuras holder;
    SpellRowStorage boltRow, corruptionRow;
    SpellEntry const& bolt = SpellRow(boltRow, SHADOW_BOLT_FEL_ARMOR_DARK_INTENT);
    SpellEntry const& corruption = SpellRow(corruptionRow, CORRUPTION_FEL_ARMOR_DARK_INTENT);

    // The check-proc row of both links: a critical periodic tick passes; a direct critical hit and heal, an ordinary
    // tick and a swing do not.
    for (uint32 link : { TARGET_LINK, WARLOCK_LINK })
    {
        CHECK(CheckProc(link, holder, &corruption, TICK, CRIT, 400));
        CHECK(CheckProc(link, holder, &corruption, TICK, CRIT | HEAL_TICK, 400));
        CHECK(!CheckProc(link, holder, &bolt, HIT, CRIT, 4000));
        CHECK(!CheckProc(link, holder, &bolt, HELP, CRIT, 4000));
        CHECK(!CheckProc(link, holder, &corruption, TICK, NORMAL, 400));
        CHECK(!CheckProc(link, holder, NULL, SWING, CRIT, 400));
    }

    // The on-proc row of both links casts nothing for an event the check refuses and for an effect but the first:
    // CANT_TRIGGER.
    for (uint32 link : { TARGET_LINK, WARLOCK_LINK })
    {
        CHECK(OnProcWithProcFlags(link, holder, EFFECT_INDEX_0, &bolt, HIT, CRIT, 4000, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProcWithProcFlags(link, holder, EFFECT_INDEX_0, &corruption, TICK, NORMAL, 400, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProcWithProcFlags(link, holder, EFFECT_INDEX_1, &corruption, TICK, CRIT, 400, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProcWithProcFlags(link, holder, EFFECT_INDEX_2, &corruption, TICK, CRIT, 400, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
}

TEST(WarlockFelArmorDarkIntent_TheLinksRowsCastAndRemoveNothingWithoutACasterOrALink)
{
    // The aura-apply row of 85767 casts nothing before the add (`real` false), for a target that is its own caster and
    // for no caster; the aura-remove rows take nothing off for a holder with no caster found. A bare creature has no
    // world to cast in, so a cast here would not return.
    BareCreatureLeavingAuras warlock;
    BareCreatureLeavingAuras friendUnit;
    SpellRowStorage linkRow;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellEntry const& link = SpellRow(linkRow, TARGET_LINK);

    AuraApplyContext before(friendUnit, &warlock, link, AuraHandle(holder), false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(TARGET_LINK, before).IsContinue());
    AuraApplyContext self(warlock, &warlock, link, AuraHandle(holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(TARGET_LINK, self).IsContinue());
    AuraApplyContext orphan(friendUnit, NULL, link, AuraHandle(holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(TARGET_LINK, orphan).IsContinue());

    for (uint32 spellId : { TARGET_LINK, WARLOCK_LINK })
    {
        SpellRowStorage row;
        for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL,
                                     AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_EXPIRE })
        {
            AuraRemoveContext ctx(friendUnit, NULL, SpellRow(row, spellId), AuraHandle(holder), mode);
            CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(spellId, ctx).IsContinue());
        }
    }
}
