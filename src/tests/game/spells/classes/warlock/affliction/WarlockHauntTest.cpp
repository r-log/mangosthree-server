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

/// Tests of the leaves of the warlock's haunt (affliction/Haunt.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "support/SpellHandlerGolden.h"
#include "spells/SpellCooldownMgr.h"
#include "ai/CreatureAI.h"
#include "spells/classes/warlock/affliction/Haunt.h"
#include "spells/classes/warlock/affliction/UnstableAffliction.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <string>
#include <utility>

using namespace WarlockTests;

namespace
{
    uint32 const HAUNT_HEAL = 48210;

    uint32 const BACKLASH = 31117;
}

TEST(WarlockHauntUa_TheFilesHoldTheirSixRowsInTheGame)
{
    // Haunt: the after-hit row and the aura-remove row of 48181; Unstable Affliction: the aura-apply row and the
    // aura-remove row of 30108 and the aura-remove rows of the creatures' 34439 and 35183. No default. The backlash
    // holds no crit-chance row: the client data keeps it from critting (SPELL_ATTR_EX2_CANT_CRIT, scenario 1326 reads
    // it from the spell store).
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterHaunt(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterUnstableAffliction(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(4));
    CHECK_EQ(registry.CountAt(CritChanceHook::Key), std::size_t(0));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterHitHook>(HAUNT) != NULL);
    CHECK(game.Find<AfterHitHook>(HAUNT) == registry.Find<AfterHitHook>(HAUNT));
    CHECK(registry.Find<AuraRemoveHook>(HAUNT) != NULL);
    CHECK(game.Find<AuraRemoveHook>(HAUNT) == registry.Find<AuraRemoveHook>(HAUNT));
    CHECK(registry.Find<AuraApplyHook>(UNSTABLE_AFFLICTION) != NULL);
    CHECK(game.Find<AuraApplyHook>(UNSTABLE_AFFLICTION) == registry.Find<AuraApplyHook>(UNSTABLE_AFFLICTION));
    CHECK(registry.Find<AuraRemoveHook>(UNSTABLE_AFFLICTION) != NULL);
    CHECK(game.Find<AuraRemoveHook>(UNSTABLE_AFFLICTION) == registry.Find<AuraRemoveHook>(UNSTABLE_AFFLICTION));
    for (uint32 spellId : CREATURE_UNSTABLE_AFFLICTIONS)
    {
        CHECK(registry.Find<AuraRemoveHook>(spellId) != NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(spellId));
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
    }
    CHECK(game.Find<CritChanceHook>(BACKLASH) == NULL);

    // The six keys are lines of the golden, and the backlash's crit chance is not.
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), HAUNT)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), HAUNT)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), UNSTABLE_AFFLICTION)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), UNSTABLE_AFFLICTION)));
    for (uint32 spellId : CREATURE_UNSTABLE_AFFLICTIONS)
    {
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), spellId)));
    }
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(CritChanceHook::Key), BACKLASH)));

    // The heal and the other hooks of these spells hold no row: the heal is cast, not scripted, and the backlash's aura
    // and Haunt's apply keep the engine's own steps.
    CHECK(game.Find<AfterHitHook>(HAUNT_HEAL) == NULL);
    CHECK(game.Find<AuraRemoveHook>(HAUNT_HEAL) == NULL);
    CHECK(game.Find<AuraApplyHook>(HAUNT) == NULL);
    CHECK(game.Find<AfterHitHook>(UNSTABLE_AFFLICTION) == NULL);
    CHECK(game.Find<CritChanceHook>(UNSTABLE_AFFLICTION) == NULL);
    CHECK(game.Find<AuraApplyHook>(BACKLASH) == NULL);
    CHECK(game.Find<AuraRemoveHook>(BACKLASH) == NULL);
}

TEST(WarlockHauntUa_HauntHealsTheDamageDealtAndTheDamageAbsorbed)
{
    // The retail 4.3.4 sniff (build 15595, 2012-05-28): a hit of 0 dealt and 2,765 absorbed heals 2,765 (packets 72214
    // and 76386), a crit of 15,528 heals 15,528 (packets 114286 and 115748), 3,409 heals 3,409 (packets 56046 and 57230).
    CHECK_EQ(Warlock::HauntHealAmount(0, 2765), 2765);
    CHECK_EQ(Warlock::HauntHealAmount(15528, 0), 15528);
    CHECK_EQ(Warlock::HauntHealAmount(3409, 0), 3409);

    // What was dealt and what was absorbed add; what was resisted is neither, so it never reaches the sum.
    CHECK_EQ(Warlock::HauntHealAmount(1500, 600), 2100);
    CHECK_EQ(Warlock::HauntHealAmount(1, 1), 2);

    // A hit that dealt and absorbed nothing heals nothing.
    CHECK_EQ(Warlock::HauntHealAmount(0, 0), 0);

    // The sum is held to the largest int32.
    CHECK_EQ(Warlock::HauntHealAmount(0x7FFFFFFFu, 1), 0x7FFFFFFF);
    CHECK_EQ(Warlock::HauntHealAmount(0xFFFFFFFFu, 0xFFFFFFFFu), 0x7FFFFFFF);
    CHECK_EQ(Warlock::HauntHealAmount(0x7FFFFFFFu, 0), 0x7FFFFFFF);
}

TEST(WarlockHauntUa_AHauntHitLeavesItsHealInTheWordOfTheCastersOwnHolder)
{
    // The after-hit row, on a target that holds his Haunt and another warlock's: the sum of what the hit dealt and what
    // was absorbed is in the word of his holder alone.
    StoreHeldForHauntUa();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, HAUNT);
    BareCreature warlock;
    warlock.Be(2961, 600001);
    BareCreature other;
    other.Be(2961, 600002);
    BareCreature target;
    target.Be(50249, 600003);
    SpellAuraHolder* mine = HoldFromCaster(HAUNT, target, warlock);
    SpellAuraHolder* theirs = HoldFromCaster(HAUNT, target, other);
    CHECK_EQ(AuraHandle(*mine).ScriptWord(SCRIPT_WORD), 0);

    // A hit that dealt 1,500 with 600 absorbed and 40 resisted.
    AfterHitContext hit(warlock, target, row, 1500, false, 600, 40, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(HAUNT, hit).IsContinue());
    CHECK_EQ(AuraHandle(*mine).ScriptWord(SCRIPT_WORD), 2100);
    CHECK_EQ(AuraHandle(*theirs).ScriptWord(SCRIPT_WORD), 0);
    CHECK_EQ(AuraHandle(*mine).ScriptWord(EFFECT_INDEX_0), 0);
    CHECK_EQ(AuraHandle(*mine).ScriptWord(EFFECT_INDEX_2), 0);

    // A hit fully absorbed: 0 dealt, 2,765 absorbed.
    AfterHitContext absorbed(warlock, target, row, 0, false, 2765, 0, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(HAUNT, absorbed).IsContinue());
    CHECK_EQ(AuraHandle(*mine).ScriptWord(SCRIPT_WORD), 2765);

    // A crit is the hit's own amount.
    AfterHitContext crit(warlock, target, row, 15528, true, 0, 0, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(HAUNT, crit).IsContinue());
    CHECK_EQ(AuraHandle(*mine).ScriptWord(SCRIPT_WORD), 15528);

    // A heal of that spell leaves the word as it is.
    AfterHitContext heal(warlock, target, row, 999, false, 0, 0, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(HAUNT, heal).IsContinue());
    CHECK_EQ(AuraHandle(*mine).ScriptWord(SCRIPT_WORD), 15528);

    // A target that holds neither a holder of his nor a hit that dealt or absorbed anything is left as it is: the heal
    // that a hit which killed casts needs a world, which scenario 1325 records.
    BareCreature bare;
    bare.Be(50249, 600004);
    AfterHitContext nothing(warlock, bare, row, 0, false, 0, 0, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(HAUNT, nothing).IsContinue());
    AfterHitContext healed(warlock, bare, row, 500, false, 500, 0, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(HAUNT, healed).IsContinue());

    delete mine;
    delete theirs;
    ForgetHeldForHauntUa();
}

TEST(WarlockHauntUa_HauntsHolderCastsNothingForAnEmptyWordADeletionOrALostCaster)
{
    // The aura-remove row of 48181 casts the heal for a word above 0 and a caster it finds, which needs a world. Every
    // other removal reaches no cast: a word of 0 in each of the removal modes; a deletion with a word; a caster that is
    // not found, whatever the mode. A removal leaves the holder's word as it found it when nothing is cast.
    StoreHeldForHauntUa();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, HAUNT);
    BareCreature warlock;
    warlock.Be(2961, 600011);
    BareCreature target;
    target.Be(50249, 600012);
    SpellAuraHolder* holder = HoldFromCaster(HAUNT, target, warlock);

    for (AuraRemoveMode mode : MODES)
    {
        AuraHandle(*holder).ScriptWord(SCRIPT_WORD) = 0;
        AuraRemoveContext empty(target, &warlock, row, AuraHandle(*holder), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(HAUNT, empty).IsContinue());
        CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 0);
    }

    AuraHandle(*holder).ScriptWord(SCRIPT_WORD) = 2100;
    AuraRemoveContext deleted(target, &warlock, row, AuraHandle(*holder), AURA_REMOVE_BY_DELETE);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(HAUNT, deleted).IsContinue());
    CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 2100);

    for (AuraRemoveMode mode : MODES)
    {
        AuraRemoveContext lost(target, NULL, row, AuraHandle(*holder), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(HAUNT, lost).IsContinue());
        CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 2100);
    }

    // The same on holders no constructor made, whose words are 0.
    HolderStorage emptyStorage;
    for (AuraRemoveMode mode : MODES)
    {
        AuraRemoveContext ctx(target, &warlock, row, AuraHandle(EmptyHolder(emptyStorage)), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(HAUNT, ctx).IsContinue());
    }

    delete holder;
    ForgetHeldForHauntUa();
}

TEST(WarlockHauntUa_TheEngineNoLongerNamesHauntsIconOrTheBacklashsSpell)
{
    // The three legacy cases the two files replace are gone: Haunt's store before the hit (SpellHit.cpp), its dummy case
    // (SpellAuraDummy.cpp, which named its icon, 3172, and the heal) and the Unstable Affliction dispel case
    // (UnitAuras.cpp, which cast the backlash, 31117, at the dispeller with 9 times the wrong effect's value).
    std::string const hit = GameFile("spells/pipeline", "SpellHit.cpp");
    std::string const dummy = GameFile("spells/auras", "SpellAuraDummy.cpp");
    std::string const aura = GameFile("entities/unit", "UnitAuras.cpp");
    REQUIRE(!hit.empty());
    REQUIRE(!dummy.empty());
    REQUIRE(!aura.empty());
    CHECK(hit.find("3172") == std::string::npos);
    CHECK(hit.find("Haunt") == std::string::npos);
    CHECK(hit.find("DealSpellDamage") != std::string::npos);
    CHECK(dummy.find("3172") == std::string::npos);
    CHECK(dummy.find("Haunt") == std::string::npos);
    CHECK(dummy.find("48210") == std::string::npos);
    CHECK(aura.find("31117") == std::string::npos);
    CHECK(aura.find("Unstable Affliction") == std::string::npos);
    CHECK(aura.find("RemoveAuraHolderDueToSpellByDispel") != std::string::npos);
}
