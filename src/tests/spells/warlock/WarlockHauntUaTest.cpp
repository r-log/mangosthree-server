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

/// Tests of the warlock's Haunt and Unstable Affliction files: affliction/Haunt.cpp and affliction/UnstableAffliction.cpp:
/// the rows they register, in the game's table and the golden too; the soul's heal (what the hit dealt plus what was
/// absorbed of it) and the backlash (twice nine ticks plus 1.8 times the spell power) as numbers; the word a Haunt hit
/// leaves in its holder; the creatures' backlash; the removals that cast nothing; and the engine's legacy
/// cases, which the two files replace, gone from their files. Rows run on bare Creatures (update fields allocated; no
/// world, map, template or AI) wherever they cast nothing. A row that casts the heal or the backlash needs a world:
/// scenarios 1325 and 1326 record them in play.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/warlock/affliction/Haunt.h"
#include "spells/classes/warlock/affliction/UnstableAffliction.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
    uint32 const HAUNT = 48181;
    uint32 const HAUNT_HEAL = 48210;
    uint32 const UNSTABLE_AFFLICTION = 30108;
    uint32 const BACKLASH = 31117;
    uint32 const CREATURE_UNSTABLE_AFFLICTIONS[] = { 34439, 35183 };

    /// The periodic effect of Unstable Affliction and the dummy effect of Haunt: the effects whose script words hold the
    /// backlash and the heal.
    SpellEffectIndex const SCRIPT_WORD = EFFECT_INDEX_1;

    /// Every way a holder leaves its unit.
    AuraRemoveMode const MODES[] =
    {
        AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL,
        AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_DELETE, AURA_REMOVE_BY_SHIELD_BREAK, AURA_REMOVE_BY_EXPIRE,
        AURA_REMOVE_BY_TRACKING, AURA_REMOVE_BY_TARGET_LIMIT, AURA_REMOVE_BY_DAMAGE,
    };

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // The holders HoldAura put in the map and the engine did not remove are the test's own, and leave the
            // map first.
            ~BareCreature()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
            }

            // Puts `holder` in the holder map under `spellId`, as Unit::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the contexts, and
    // each of its script words is 0.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    uint32 const HELD[] = { HAUNT, UNSTABLE_AFFLICTION };
    ServerSpell s_held[2];

    // Puts the two spells into the spell store, with only their ids.
    void StoreHeld()
    {
        for (uint32 i = 0; i < 2; ++i)
        {
            s_held[i].Entry().ID = HELD[i];
            sSpellStore.SetEntry(HELD[i], &s_held[i].Entry());
        }
    }

    // Takes them out of the spell store again.
    void ForgetHeld()
    {
        for (uint32 spellId : HELD)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // A holder of `spellId` on `target`, cast by `caster`, put in the map.
    SpellAuraHolder* Hold(uint32 spellId, BareCreature& target, BareCreature& caster)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &caster, NULL, NULL);
        target.HoldAura(spellId, *holder);
        return holder;
    }

    // The text of a file of src/game, read whole; empty when it cannot be read.
    std::string GameFile(char const* folder, char const* name)
    {
        std::filesystem::path const path = std::filesystem::path(MANGOS_TEST_DATA_DIR) / ".." / ".." / "game" / folder / name;
        std::ifstream file(path.string().c_str(), std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }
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
    StoreHeld();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, HAUNT);
    BareCreature warlock;
    warlock.Be(2961, 600001);
    BareCreature other;
    other.Be(2961, 600002);
    BareCreature target;
    target.Be(50249, 600003);
    SpellAuraHolder* mine = Hold(HAUNT, target, warlock);
    SpellAuraHolder* theirs = Hold(HAUNT, target, other);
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
    ForgetHeld();
}

TEST(WarlockHauntUa_HauntsHolderCastsNothingForAnEmptyWordADeletionOrALostCaster)
{
    // The aura-remove row of 48181 casts the heal for a word above 0 and a caster it finds, which needs a world. Every
    // other removal reaches no cast: a word of 0 in each of the removal modes; a deletion with a word; a caster that is
    // not found, whatever the mode. A removal leaves the holder's word as it found it when nothing is cast.
    StoreHeld();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, HAUNT);
    BareCreature warlock;
    warlock.Be(2961, 600011);
    BareCreature target;
    target.Be(50249, 600012);
    SpellAuraHolder* holder = Hold(HAUNT, target, warlock);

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
    ForgetHeld();
}

TEST(WarlockHauntUa_TheBacklashIsTwiceNineTicksPlusOneAndEightTenthsOfTheSpellPower)
{
    // The client's text "$*9;s2": nine times the periodic effect's value, 223 at level 85; the 4.1.0 notes double it;
    // the spell power part is nine times 0.2 of it, the coefficient of the periodic effect's second row.
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 0, 0.2f), 4014);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 1000, 0.2f), 5814);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 4000, 0.2f), 11214);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(1, 0, 0.2f), 18);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0, 1000, 0.2f), 1800);

    // The fraction is cut off: 1.8 x 3 is 5.4 and 1.8 x 4 is 7.2.
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 3, 0.2f), 4014 + 5);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 4, 0.2f), 4014 + 7);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 1, 0.2f), 4014 + 1);

    // Nothing makes nothing; a value or a spell power below 0 counts as 0.
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0, 0, 0.2f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(-5, 0, 0.2f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0, -500, 0.2f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, -500, 0.2f), 4014);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(-223, 1000, 0.2f), 1800);

    // The coefficient is the spell's: without one the spell power adds nothing, and one below 0 counts as 0.
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 1000, 0.0f), 4014);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 1000, -0.2f), 4014);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 1000, 0.4f), 4014 + 3600);

    // The sum is held to the largest int32.
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0x7FFFFFFF, 0x7FFFFFFF, 0.2f), 0x7FFFFFFF);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0x7FFFFFFF, 0, 0.2f), 0x7FFFFFFF);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0, 0x7FFFFFFF, 0.2f), 0x7FFFFFFF);
}

TEST(WarlockHauntUa_TheBacklashTakesTheWarlocksShadowDoneMultiplierOnce)
{
    // 31117 takes no damage modifier of its own, so the word takes his Shadow Mastery (30%) at the dispel: the box's
    // 6121 becomes 7957, the fraction cut off.
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(6121, 1.30f), 7957);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(4321, 1.0f), 4321);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(10, 1.25f), 12);

    // Nothing makes nothing; a word or a multiplier of 0 or less gives 0; the product is held to the largest int32.
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(0, 1.30f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(-5, 1.30f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(6121, 0.0f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(6121, -1.0f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(0x7FFFFFFF, 2.0f), 0x7FFFFFFF);
}

TEST(WarlockHauntUa_UnstableAfflictionsRowsLeaveTheWordAloneWhenNothingIsDispelled)
{
    // The aura-apply row reckons the backlash at the real call, for a caster it finds, which needs a world: scenario
    // 1326 records it. At the call before the stacking checks, and for a holder whose caster is not found, the word
    // stays 0. The aura-remove row casts the backlash for a dispel alone (the mode and the dispeller both); every
    // other removal, and a dispel that names no dispeller, casts nothing and leaves the word.
    StoreHeld();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, UNSTABLE_AFFLICTION);
    BareCreature warlock;
    warlock.Be(2961, 600021);
    BareCreature target;
    target.Be(50249, 600022);
    BareCreature dispeller;
    dispeller.Be(50249, 600023);
    SpellAuraHolder* holder = Hold(UNSTABLE_AFFLICTION, target, warlock);

    AuraApplyContext before(target, &warlock, row, AuraHandle(*holder), false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(UNSTABLE_AFFLICTION, before).IsContinue());
    CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 0);
    AuraApplyContext orphan(target, NULL, row, AuraHandle(*holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(UNSTABLE_AFFLICTION, orphan).IsContinue());
    CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 0);

    AuraHandle(*holder).ScriptWord(SCRIPT_WORD) = 5814;
    for (AuraRemoveMode mode : MODES)
    {
        // No dispeller named: whatever the mode, nothing is cast.
        AuraRemoveContext none(target, &warlock, row, AuraHandle(*holder), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(UNSTABLE_AFFLICTION, none).IsContinue());
        CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 5814);

        // A dispeller named for a removal that is no dispel: nothing is cast either.
        if (mode != AURA_REMOVE_BY_DISPEL)
        {
            AuraRemoveContext notDispelled(target, &warlock, row, AuraHandle(*holder), mode, &dispeller);
            CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(UNSTABLE_AFFLICTION, notDispelled).IsContinue());
            CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 5814);
        }
    }

    delete holder;
    ForgetHeld();
}

TEST(WarlockHauntUa_ACreaturesUnstableAfflictionBacklashIsNineTimesItsPeriodicDamage)
{
    // 34439 and 35183 read "$*9;s1": nine times their periodic effect's value (300 and 508 in the client data, which
    // master's dispel case dealt as 2,700 and 4,572); nothing for 0 or less, held to the largest int32.
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(300), 2700);
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(508), 4572);
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(1), 9);
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(0), 0);
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(-300), 0);
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(0x7FFFFFFF), 0x7FFFFFFF);

    // Their aura-remove rows cast nothing for a removal that names no dispeller, whatever the mode, nor for a
    // dispeller named at a removal that is no dispel.
    BareCreature caster;
    caster.Be(18829, 600031);
    BareCreature target;
    target.Be(50249, 600032);
    BareCreature dispeller;
    dispeller.Be(50249, 600033);
    for (uint32 spellId : CREATURE_UNSTABLE_AFFLICTIONS)
    {
        SpellRowStorage storage;
        SpellEntry const& row = SpellRow(storage, spellId);
        HolderStorage holderStorage;
        SpellAuraHolder& holder = EmptyHolder(holderStorage);
        for (AuraRemoveMode mode : MODES)
        {
            AuraRemoveContext none(target, &caster, row, AuraHandle(holder), mode);
            CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(spellId, none).IsContinue());
            if (mode != AURA_REMOVE_BY_DISPEL)
            {
                AuraRemoveContext notDispelled(target, &caster, row, AuraHandle(holder), mode, &dispeller);
                CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(spellId, notDispelled).IsContinue());
            }
        }
    }
}

TEST(WarlockHauntUa_TheEngineNoLongerNamesHauntsIconOrTheBacklashsSpell)
{
    // The three legacy cases the two files replace are gone: Haunt's store before the hit (SpellHit.cpp), its dummy case
    // (SpellAuraDummy.cpp, which named its icon, 3172, and the heal) and the Unstable Affliction dispel case
    // (UnitAura.cpp, which cast the backlash, 31117, at the dispeller with 9 times the wrong effect's value).
    std::string const hit = GameFile("spells/pipeline", "SpellHit.cpp");
    std::string const dummy = GameFile("spells/auras", "SpellAuraDummy.cpp");
    std::string const aura = GameFile("spells/auras", "UnitAura.cpp");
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
