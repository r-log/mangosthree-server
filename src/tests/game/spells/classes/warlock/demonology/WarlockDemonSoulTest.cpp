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

/// Tests of the leaves of the warlock's demon soul (demonology/DemonSoul.cpp).

#include "support/TestHarness.h"
#include "spells/classes/warlock/demonology/DemonSoul.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "spells/SpellCooldownMgr.h"
#include "ai/CreatureAI.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"
#include "combat/HostileRefManager.h"
#include "entities/unit/UnitCombat.h"

#include <cstddef>

using namespace WarlockTests;

namespace
{
    uint32 const DEMON_SOUL_IMP = 79459;

    uint32 const DEMON_SOUL_VOIDWALKER = 79464;

    uint32 const DEMON_SOUL_SUCCUBUS = 79463;

    uint32 const DEMON_SOUL_FELGUARD = 79462;
}

TEST(WarlockControl_DemonSoulGivesEachDemonItsOwnPower)
{
    // The client's text of Demon Soul names the five powers: the Imp's, the Felhunter's, the Voidwalker's, the
    // Succubus' and the Felguard's.
    CHECK_EQ(Warlock::DemonSoulSpellOf(IMP), DEMON_SOUL_IMP);
    CHECK_EQ(Warlock::DemonSoulSpellOf(FELHUNTER), DEMON_SOUL_FELHUNTER);
    CHECK_EQ(Warlock::DemonSoulSpellOf(VOIDWALKER), DEMON_SOUL_VOIDWALKER);
    CHECK_EQ(Warlock::DemonSoulSpellOf(SUCCUBUS), DEMON_SOUL_SUCCUBUS);
    CHECK_EQ(Warlock::DemonSoulSpellOf(FELGUARD), DEMON_SOUL_FELGUARD);

    // The five powers are five spells; no other creature gives one.
    uint32 const powers[] = { DEMON_SOUL_IMP, DEMON_SOUL_FELHUNTER, DEMON_SOUL_VOIDWALKER, DEMON_SOUL_SUCCUBUS, DEMON_SOUL_FELGUARD };
    for (std::size_t i = 0; i < 5; ++i)
    {
        for (std::size_t j = i + 1; j < 5; ++j)
        {
            CHECK(powers[i] != powers[j]);
        }
    }
    CHECK_EQ(Warlock::DemonSoulSpellOf(0), uint32(0));
    CHECK_EQ(Warlock::DemonSoulSpellOf(50249), uint32(0));
    CHECK_EQ(Warlock::DemonSoulSpellOf(DEMON_SOUL), uint32(0));
}

TEST(WarlockControl_DemonSoulCastsNothingForAWarlockWithNoDemon)
{
    // A warlock whose pet guid is empty has no demon: the row finds none and casts nothing.
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    CHECK(warlock.GetPetGuid().IsEmpty());
    SpellRowStorage castRow;
    SpellEntry const& cast = SpellRow(castRow, DEMON_SOUL);
    AfterCastContext ctx(warlock, cast, 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterCastHook>(DEMON_SOUL, ctx).IsContinue());
    CHECK(warlock.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarlockDemonKeepers_TheVoidwalkersPowerLeavingTheWarlockEndsTheThreatRedirection)
{
    SpellRowStorage powerRow;
    SpellEntry const& power = SpellRow(powerRow, VOIDWALKER_POWER);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY_DEMON_KEEPERS, WARLOCK_COUNTER_DEMON_KEEPERS);
    BareCreature demon;
    demon.Be(VOIDWALKER_ENTRY, DEMON_COUNTER_DEMON_KEEPERS);

    // The redirection of all his threat to the demon, as the power's first effect sets it, is gone after the holder
    // leaves, by whatever mode.
    AuraRemoveMode const modes[] = { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL,
                                     AURA_REMOVE_BY_DEATH };
    for (AuraRemoveMode mode : modes)
    {
        warlock.Combat().GetHostileRefManager().SetThreatRedirection(demon.GetObjectGuid(), 100);
        CHECK_EQ(warlock.Combat().GetHostileRefManager().GetThreatRedirectionMod(), 1.0f);
        AuraRemoveContext ends(warlock, &warlock, power, AuraHandle(holder), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(VOIDWALKER_POWER, ends).IsContinue());
        CHECK_EQ(warlock.Combat().GetHostileRefManager().GetThreatRedirectionMod(), 0.0f);
        CHECK(warlock.Combat().GetHostileRefManager().GetThreatRedirectionTarget() == NULL);
    }

    // With none set, the row changes nothing.
    AuraRemoveContext none(warlock, &warlock, power, AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(VOIDWALKER_POWER, none).IsContinue());
    CHECK_EQ(warlock.Combat().GetHostileRefManager().GetThreatRedirectionMod(), 0.0f);
}
