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

/// Tests of the warlock's fire-talent files: destruction/FireAndBrimstone.cpp, destruction/SearingPain.cpp and the
/// Glyph of Shadowburn row of destruction/Shadowburn.cpp: the rows they register, in the game's table and the golden;
/// Fire and Brimstone's percent (5, 10 and 15 from the client's data) and the spells and kind of damage it raises;
/// Improved Searing Pain's threshold (25) and the crit chance Searing Pain gains from its rank and from Soulburn; the
/// glyph's reset and its six seconds; and the rows run on bare Creatures (update fields allocated; no world, map,
/// template or AI) wherever they cast nothing: a damage-done row raises Incinerate's and Chaos Bolt's direct hit at a
/// target that holds the caster's own Immolate and nothing else, and a crit-chance row adds the rank's amount at or
/// below the threshold and Soulburn's 100 beside it. A hit that uses Soulburn up or resets Shadowburn's cooldown
/// needs a world and a player: scenarios 1358, 1359 and 1360 record them in play. The two services of the after-hit
/// context are tested in SpellScriptHooksTest.cpp.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/warlock/destruction/FireAndBrimstone.h"
#include "spells/classes/warlock/destruction/SearingPain.h"
#include "spells/classes/warlock/destruction/Shadowburn.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
    uint32 const FIRE_AND_BRIMSTONE_1 = 47266;
    uint32 const FIRE_AND_BRIMSTONE_2 = 47267;
    uint32 const FIRE_AND_BRIMSTONE_3 = 47268;
    uint32 const IMPROVED_SEARING_PAIN_1 = 17927;
    uint32 const IMPROVED_SEARING_PAIN_2 = 17929;
    uint32 const SEARING_PAIN = 5676;
    uint32 const SOULBURN = 74434;
    uint32 const SOULBURN_SEARING_PAIN = 79440;
    uint32 const SHADOWBURN = 17877;
    uint32 const SHADOWBURN_MARKER = 29341;
    uint32 const GLYPH_OF_SHADOWBURN = 56229;
    uint32 const INCINERATE = 29722;
    uint32 const CHAOS_BOLT = 50796;
    uint32 const IMMOLATE = 348;
    uint32 const SHADOW_BOLT = 686;
    uint32 const FIREBALL = 133;

    // The guid parts of the units the tests stand two warlocks and a target up as.
    uint32 const WARLOCK_ENTRY = 600041;
    uint32 const FIRST_COUNTER = 600041;
    uint32 const SECOND_COUNTER = 600042;
    uint32 const TARGET_ENTRY = 50249;
    uint32 const TARGET_COUNTER = 600043;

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

            // His health as `health` of `maxHealth`.
            void SetHealthOf(uint32 health, uint32 maxHealth)
            {
                SetMaxHealth(maxHealth);
                SetHealth(health);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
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

    // A talent's rows in the spell and effect stores, kept alive for the rest of the run.
    struct StoredTalent
    {
        ServerSpell spell;
        SpellEffectEntry more[2];
    };

    StoredTalent s_fireAndBrimstone[3];
    StoredTalent s_improvedSearingPain[2];

    // Puts the talent `spellId` into the stores with the base points of its three effects (0 for an effect the rank lacks)
    // and the aura kind of its first.
    void StoreTalent(StoredTalent& rows, uint32 spellId, int32 first, int32 second, int32 third, uint32 firstAura)
    {
        int32 const points[3] = { first, second, third };
        rows.spell.Entry().ID = spellId;
        for (uint32 eff = 0; eff < 3; ++eff)
        {
            SpellEffectEntry& row = eff == 0 ? rows.spell.effect : rows.more[eff - 1];
            row = SpellEffectEntry();
            row.SpellID = spellId;
            row.EffectIndex = eff;
            row.Effect = points[eff] ? SPELL_EFFECT_APPLY_AURA : 0;
            row.EffectAura = eff == 0 ? firstAura : 0;
            row.EffectBasePoints = points[eff];
            row.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            AddSpellEffectEntry(&row);
        }
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
    }

    // The client's numbers: Fire and Brimstone 5 / 10 / 15 on the first effect; Improved Searing Pain 20 and 40 on the first,
    // the percent of health, 25, on the first rank's second.
    void StoreTalents()
    {
        StoreTalent(s_fireAndBrimstone[0], FIRE_AND_BRIMSTONE_1, 5, 5, 0, SPELL_AURA_DUMMY);
        StoreTalent(s_fireAndBrimstone[1], FIRE_AND_BRIMSTONE_2, 10, 10, 0, SPELL_AURA_DUMMY);
        StoreTalent(s_fireAndBrimstone[2], FIRE_AND_BRIMSTONE_3, 15, 15, 0, SPELL_AURA_DUMMY);
        StoreTalent(s_improvedSearingPain[0], IMPROVED_SEARING_PAIN_1, 20, 25, 0, SPELL_AURA_DUMMY);
        StoreTalent(s_improvedSearingPain[1], IMPROVED_SEARING_PAIN_2, 40, 0, 0, SPELL_AURA_DUMMY);
    }

    // The spells the tests hold, with only their ids in the spell store.
    uint32 const HELD[] = { IMMOLATE, SOULBURN, GLYPH_OF_SHADOWBURN };
    ServerSpell s_held[sizeof(HELD) / sizeof(HELD[0])];

    // Puts the held spells into the spell store.
    void StoreHeld()
    {
        for (std::size_t i = 0; i < sizeof(HELD) / sizeof(HELD[0]); ++i)
        {
            s_held[i].Entry().ID = HELD[i];
            sSpellStore.SetEntry(HELD[i], &s_held[i].Entry());
        }
    }

    // Takes the held spells and the talents out of the spell store again (the talents' effect rows stay in the effect
    // map, unreachable without their spell rows).
    void ForgetStored()
    {
        for (uint32 spellId : HELD)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
        for (uint32 spellId : { FIRE_AND_BRIMSTONE_1, FIRE_AND_BRIMSTONE_2, FIRE_AND_BRIMSTONE_3, IMPROVED_SEARING_PAIN_1,
                                IMPROVED_SEARING_PAIN_2 })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // An Immolate on `target`, put by the unit of guid `caster`, filed under Immolate's id.
    void ImmolateOn(BareCreature& target, ObjectGuid const& caster)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(IMMOLATE), &target, NULL, NULL, NULL);
        holder->SetCasterGuid(caster);
        target.HoldAura(IMMOLATE, *holder);
    }

    // A holder of the talent `spellId` on `target`, its first effect a dummy aura of `points`, put there by itself.
    void HoldTalent(BareCreature& target, uint32 spellId, int32 points)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, &target, NULL, NULL);
        int32 basePoints = points;
        holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &basePoints, holder, &target), EFFECT_INDEX_0);
        target.HoldAura(spellId, *holder);
    }

    // A holder of `spellId` on `target`, from the spell store, put there by itself, with no aura.
    void Hold(BareCreature& target, uint32 spellId)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &target, NULL, NULL);
        target.HoldAura(spellId, *holder);
    }

    bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 1e-5f;
    }

    // The multiplier the row keyed `rank` of the game's table makes of 1 for the damage of `spellId` of kind `type` that
    // `caster` deals `victim`, dispatched as the engine dispatches it for each dummy aura of the caster.
    float DoneFor(uint32 rank, uint32 spellId, DamageEffectType type, BareCreature& caster, BareCreature& victim)
    {
        SpellRowStorage storage;
        float mod = 1.0f;
        DamageDoneContext ctx(caster, victim, SpellRow(storage, spellId), type, mod);
        CHECK(SpellHandlerRegistry::Game().Dispatch<DamageDoneHook>(rank, ctx).IsContinue());
        return mod;
    }

    // Searing Pain's crit chance for `caster` at `victim`, from `chance`: the row of the game's table.
    float CritFor(BareCreature& caster, BareCreature& victim, float chance)
    {
        SpellRowStorage storage;
        CritChanceContext ctx(caster, victim, SpellRow(storage, SEARING_PAIN), SPELL_DIRECT_DAMAGE, chance);
        CHECK(SpellHandlerRegistry::Game().Dispatch<CritChanceHook>(SEARING_PAIN, ctx).IsContinue());
        return chance;
    }

    // The text of a file of src/game, read whole; empty when it cannot be read.
    std::string GameFile(char const* folder, char const* name)
    {
        std::filesystem::path const path = std::filesystem::path(MANGOS_TEST_DATA_DIR) / ".." / ".." / "game" / folder / name;
        std::ifstream file(path.string().c_str(), std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }
}

TEST(WarlockFireTalents_TheFilesHoldTheirRowsInTheGameAndTheGoldenHoldsTheirKeys)
{
    // Fire and Brimstone: a damage-done row on each of its three ranks; Searing Pain: a crit-chance row and an after-hit
    // row; Shadowburn: the aura-remove row of its marker and, new, an after-hit row. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterFireAndBrimstone(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterSearingPain(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterShadowburn(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(7));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(CritChanceHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));

    // The six keys the golden adds are the game's, with the files' bodies, and each is a line of the golden.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { FIRE_AND_BRIMSTONE_1, FIRE_AND_BRIMSTONE_2, FIRE_AND_BRIMSTONE_3 })
    {
        CHECK(registry.Find<DamageDoneHook>(rank) != NULL);
        CHECK(game.Find<DamageDoneHook>(rank) == registry.Find<DamageDoneHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), rank)));
    }
    CHECK(registry.Find<CritChanceHook>(SEARING_PAIN) != NULL);
    CHECK(game.Find<CritChanceHook>(SEARING_PAIN) == registry.Find<CritChanceHook>(SEARING_PAIN));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CritChanceHook::Key), SEARING_PAIN)));
    CHECK(registry.Find<AfterHitHook>(SEARING_PAIN) != NULL);
    CHECK(game.Find<AfterHitHook>(SEARING_PAIN) == registry.Find<AfterHitHook>(SEARING_PAIN));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), SEARING_PAIN)));
    CHECK(registry.Find<AfterHitHook>(SHADOWBURN) != NULL);
    CHECK(game.Find<AfterHitHook>(SHADOWBURN) == registry.Find<AfterHitHook>(SHADOWBURN));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), SHADOWBURN)));

    // Nothing else of these spells holds a row of these hooks: Searing Pain's, Incinerate's and Chaos Bolt's damage-done
    // (the talent's rows are keyed on the talent), the talents', the aura's and the glyph's crit-chance and after-hit, the
    // marker's after-hit, Shadowburn's crit-chance.
    for (uint32 spellId : { SEARING_PAIN, INCINERATE, CHAOS_BOLT, IMPROVED_SEARING_PAIN_1, IMPROVED_SEARING_PAIN_2,
                            SOULBURN_SEARING_PAIN, SHADOWBURN_MARKER, GLYPH_OF_SHADOWBURN })
    {
        CHECK(game.Find<DamageDoneHook>(spellId) == NULL);
    }
    for (uint32 spellId : { IMPROVED_SEARING_PAIN_1, IMPROVED_SEARING_PAIN_2, SOULBURN_SEARING_PAIN, SOULBURN,
                            GLYPH_OF_SHADOWBURN, FIRE_AND_BRIMSTONE_1, FIRE_AND_BRIMSTONE_2, FIRE_AND_BRIMSTONE_3 })
    {
        CHECK(game.Find<CritChanceHook>(spellId) == NULL);
        CHECK(game.Find<AfterHitHook>(spellId) == NULL);
    }
    CHECK(game.Find<AfterHitHook>(SHADOWBURN_MARKER) == NULL);
    CHECK(game.Find<CritChanceHook>(SHADOWBURN) == NULL);
}

TEST(WarlockFireTalents_FireAndBrimstonesPercentIsTheFirstEffectOfItsRankInTheClientsData)
{
    // With no data: none for any spell.
    for (uint32 spellId : { FIRE_AND_BRIMSTONE_1, FIRE_AND_BRIMSTONE_2, FIRE_AND_BRIMSTONE_3, 0u })
    {
        CHECK_EQ(Warlock::FireAndBrimstonePercent(spellId), int32(0));
    }

    // 47266 to 47268: 5, 10, 15 on the first effect (the second, a spell modifier, holds the same numbers).
    StoreTalents();
    CHECK_EQ(Warlock::FireAndBrimstonePercent(FIRE_AND_BRIMSTONE_1), int32(5));
    CHECK_EQ(Warlock::FireAndBrimstonePercent(FIRE_AND_BRIMSTONE_2), int32(10));
    CHECK_EQ(Warlock::FireAndBrimstonePercent(FIRE_AND_BRIMSTONE_3), int32(15));

    // Any other spell, a neighbouring id, an Improved Searing Pain rank that does have a first effect: none.
    for (uint32 spellId : { 0u, 47265u, 47269u, IMMOLATE, INCINERATE, IMPROVED_SEARING_PAIN_1, IMPROVED_SEARING_PAIN_2,
                            0xFFFFFFFFu })
    {
        CHECK_EQ(Warlock::FireAndBrimstonePercent(spellId), int32(0));
    }
    ForgetStored();
}

TEST(WarlockFireTalents_FireAndBrimstoneRaisesTheDirectHitOfIncinerateAndChaosBoltAtAnImmolatedTargetAlone)
{
    CHECK(Warlock::FireAndBrimstoneTakes(INCINERATE, SPELL_DIRECT_DAMAGE, true));
    CHECK(Warlock::FireAndBrimstoneTakes(CHAOS_BOLT, SPELL_DIRECT_DAMAGE, true));

    // Not Immolate's own damage, nor another spell of the caster's, fire or not.
    for (uint32 spellId : { IMMOLATE, SHADOW_BOLT, FIREBALL, SEARING_PAIN, 17962u, 0u })
    {
        CHECK(!Warlock::FireAndBrimstoneTakes(spellId, SPELL_DIRECT_DAMAGE, true));
    }

    // Not a damage over time of the spells, nor any other kind of damage, and not a target with no Immolate of the
    // caster's own.
    CHECK(!Warlock::FireAndBrimstoneTakes(INCINERATE, DOT, true));
    CHECK(!Warlock::FireAndBrimstoneTakes(CHAOS_BOLT, DOT, true));
    CHECK(!Warlock::FireAndBrimstoneTakes(INCINERATE, DIRECT_DAMAGE, true));
    CHECK(!Warlock::FireAndBrimstoneTakes(INCINERATE, HEAL, true));
    CHECK(!Warlock::FireAndBrimstoneTakes(INCINERATE, SPELL_DIRECT_DAMAGE, false));
    CHECK(!Warlock::FireAndBrimstoneTakes(CHAOS_BOLT, SPELL_DIRECT_DAMAGE, false));
}

TEST(WarlockFireTalents_ARankRowRaisesTheHitByItsPercentForTheCastersOwnImmolateAndNoOthers)
{
    StoreTalents();
    StoreHeld();
    {
        BareCreature warlock;
        warlock.Be(WARLOCK_ENTRY, FIRST_COUNTER);
        BareCreature other;
        other.Be(WARLOCK_ENTRY, SECOND_COUNTER);
        BareCreature clean;
        clean.Be(TARGET_ENTRY, TARGET_COUNTER);
        BareCreature theirs;
        theirs.Be(TARGET_ENTRY, TARGET_COUNTER + 1);
        BareCreature mine;
        mine.Be(TARGET_ENTRY, TARGET_COUNTER + 2);
        ImmolateOn(theirs, other.GetObjectGuid());
        ImmolateOn(mine, warlock.GetObjectGuid());

        // No Immolate, or another warlock's alone: the hit is as it was, whatever the rank.
        for (uint32 rank : { FIRE_AND_BRIMSTONE_1, FIRE_AND_BRIMSTONE_2, FIRE_AND_BRIMSTONE_3 })
        {
            for (uint32 spellId : { INCINERATE, CHAOS_BOLT })
            {
                CHECK(Near(DoneFor(rank, spellId, SPELL_DIRECT_DAMAGE, warlock, clean), 1.0f));
                CHECK(Near(DoneFor(rank, spellId, SPELL_DIRECT_DAMAGE, warlock, theirs), 1.0f));
            }
        }

        // His own Immolate on the target: x 1.05, 1.10 and 1.15 for the two spells' direct hit.
        for (uint32 spellId : { INCINERATE, CHAOS_BOLT })
        {
            CHECK(Near(DoneFor(FIRE_AND_BRIMSTONE_1, spellId, SPELL_DIRECT_DAMAGE, warlock, mine), 1.05f));
            CHECK(Near(DoneFor(FIRE_AND_BRIMSTONE_2, spellId, SPELL_DIRECT_DAMAGE, warlock, mine), 1.10f));
            CHECK(Near(DoneFor(FIRE_AND_BRIMSTONE_3, spellId, SPELL_DIRECT_DAMAGE, warlock, mine), 1.15f));

            // Not a damage over time of the spell: the engine reads the row for a periodic amount too.
            CHECK(Near(DoneFor(FIRE_AND_BRIMSTONE_3, spellId, DOT, warlock, mine), 1.0f));
        }

        // The other spells of the warlock, whose damage the engine runs the row for as well: Immolate, Shadow Bolt,
        // Fireball and Searing Pain.
        for (uint32 spellId : { IMMOLATE, SHADOW_BOLT, FIREBALL, SEARING_PAIN })
        {
            CHECK(Near(DoneFor(FIRE_AND_BRIMSTONE_3, spellId, SPELL_DIRECT_DAMAGE, warlock, mine), 1.0f));
        }

        // Another warlock's hit at the target that holds the first's Immolate: his own Immolate is not on it.
        CHECK(Near(DoneFor(FIRE_AND_BRIMSTONE_3, INCINERATE, SPELL_DIRECT_DAMAGE, other, mine), 1.0f));
    }
    ForgetStored();
}

TEST(WarlockFireTalents_SearingPainsCritBonusAddsTheRankAtTheThresholdAndSoulburnsHundred)
{
    // The rank's amount alone at or below the threshold, Soulburn's 100 alone, and the two added.
    CHECK_EQ(Warlock::SearingPainCritBonus(40, true, false), int32(40));
    CHECK_EQ(Warlock::SearingPainCritBonus(20, true, false), int32(20));
    CHECK_EQ(Warlock::SearingPainCritBonus(40, false, true), int32(100));
    CHECK_EQ(Warlock::SearingPainCritBonus(40, true, true), int32(140));
    CHECK_EQ(Warlock::SearingPainCritBonus(20, true, true), int32(120));
    CHECK_EQ(Warlock::SearingPainCritBonus(40, false, false), int32(0));

    // No talent: nothing from the threshold, Soulburn's 100 stays; a rank below 0 is none.
    CHECK_EQ(Warlock::SearingPainCritBonus(0, true, false), int32(0));
    CHECK_EQ(Warlock::SearingPainCritBonus(0, true, true), int32(100));
    CHECK_EQ(Warlock::SearingPainCritBonus(-5, true, false), int32(0));
    CHECK_EQ(Warlock::SearingPainCritBonus(-5, true, true), int32(100));

    // The threshold is the second effect of the first rank in the client's data (25); none without it.
    CHECK_EQ(Warlock::ImprovedSearingPainThreshold(), int32(0));
    StoreTalents();
    CHECK_EQ(Warlock::ImprovedSearingPainThreshold(), int32(25));
    ForgetStored();
}

TEST(WarlockFireTalents_TheCritRowAddsTheRankAtOrBelow25PercentAndSoulburnsHundredBesideIt)
{
    StoreTalents();
    StoreHeld();
    {
        BareCreature plain;
        BareCreature first;
        BareCreature second;
        BareCreature both;
        BareCreature burned;
        BareCreature burnedWithTalent;
        BareCreature victim;
        HoldTalent(first, IMPROVED_SEARING_PAIN_1, 20);
        HoldTalent(second, IMPROVED_SEARING_PAIN_2, 40);
        HoldTalent(both, IMPROVED_SEARING_PAIN_1, 20);
        HoldTalent(both, IMPROVED_SEARING_PAIN_2, 40);
        Hold(burned, SOULBURN);
        HoldTalent(burnedWithTalent, IMPROVED_SEARING_PAIN_2, 40);
        Hold(burnedWithTalent, SOULBURN);

        // A victim at 25.0% is at the threshold, at 25.01% it is not: the rank's amount at the first alone, 20 for the
        // first rank and 40 for the second, the second when he holds both.
        victim.SetHealthOf(2500, 10000);
        CHECK(Near(CritFor(plain, victim, 0.0f), 0.0f));
        CHECK(Near(CritFor(first, victim, 0.0f), 20.0f));
        CHECK(Near(CritFor(second, victim, 0.0f), 40.0f));
        CHECK(Near(CritFor(both, victim, 0.0f), 40.0f));
        CHECK(Near(CritFor(second, victim, 12.5f), 52.5f));
        victim.SetHealthOf(2501, 10000);
        CHECK(Near(CritFor(second, victim, 0.0f), 0.0f));
        victim.SetHealthOf(1, 10000);
        CHECK(Near(CritFor(second, victim, 0.0f), 40.0f));
        victim.SetHealthOf(10000, 10000);
        CHECK(Near(CritFor(second, victim, 0.0f), 0.0f));

        // Soulburn: 100 whatever the victim's health, beside the talent's at or below the threshold, none for a warlock
        // without it.
        CHECK(Near(CritFor(burned, victim, 0.0f), 100.0f));
        CHECK(Near(CritFor(burnedWithTalent, victim, 0.0f), 100.0f));
        victim.SetHealthOf(2500, 10000);
        CHECK(Near(CritFor(burned, victim, 0.0f), 100.0f));
        CHECK(Near(CritFor(burnedWithTalent, victim, 0.0f), 140.0f));
        CHECK(Near(CritFor(burnedWithTalent, victim, -90.0f), 50.0f));
        CHECK(Near(CritFor(plain, victim, 0.0f), 0.0f));

        // A victim with no maximum health is at no percent.
        BareCreature empty;
        empty.SetHealthOf(0, 0);
        CHECK(Near(CritFor(second, empty, 0.0f), 0.0f));
        CHECK(Near(CritFor(burnedWithTalent, empty, 0.0f), 100.0f));
    }
    ForgetStored();
}

TEST(WarlockFireTalents_SearingPainsHitRowIgnoresAHealAndAWarlockWithoutSoulburn)
{
    StoreHeld();
    {
        BareCreature warlock;
        BareCreature target;
        SpellRowStorage storage;
        SpellEntry const& spell = SpellRow(storage, SEARING_PAIN);

        // No Soulburn held: nothing is used up and nothing cast (a cast needs a world, which these creatures lack).
        AfterHitContext none(warlock, target, spell, 1200, false, 0, 0, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SEARING_PAIN, none).IsContinue());
        CHECK(warlock.GetSpellAuraHolderMap().empty());

        // A heal is no Searing Pain: Soulburn stays whatever the row is run for.
        Hold(warlock, SOULBURN);
        AfterHitContext heal(warlock, target, spell, 1200, false, 0, 0, true);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SEARING_PAIN, heal).IsContinue());
        CHECK(warlock.HasAura(SOULBURN));
        warlock.RemoveAurasDueToSpell(SOULBURN);
    }
    ForgetStored();
}

TEST(WarlockFireTalents_TheGlyphResetsOnlyForAHitThatLeavesTheTargetAliveWhileItsOwnCooldownIsNotRunning)
{
    // The truth table: the target alive, the glyph held and its own cooldown not running, all three; any other of the eight
    // combinations does not.
    for (int combination = 0; combination < 8; ++combination)
    {
        bool const alive = (combination & 1) != 0;
        bool const glyph = (combination & 2) != 0;
        bool const onCooldown = (combination & 4) != 0;
        CHECK_EQ(Warlock::ShadowburnResets(alive, glyph, onCooldown), alive && glyph && !onCooldown);
    }
    CHECK(Warlock::ShadowburnResets(true, true, false));
    CHECK(!Warlock::ShadowburnResets(false, true, false));
    CHECK(!Warlock::ShadowburnResets(true, false, false));
    CHECK(!Warlock::ShadowburnResets(true, true, true));

    // The glyph's own cooldown: six seconds.
    CHECK_EQ(Warlock::ShadowburnGlyphCooldownMs(), uint32(6000));
}

TEST(WarlockFireTalents_ShadowburnsHitRowChangesNothingForACasterThatIsNotAPlayer)
{
    StoreHeld();
    {
        BareCreature warlock;
        BareCreature target;
        SpellRowStorage storage;
        SpellEntry const& spell = SpellRow(storage, SHADOWBURN);

        // With the glyph, a living target and no cooldown of his: a creature has no cooldown store and no client, so the
        // reset and the glyph's six seconds change nothing, and the glyph stays on him; nothing is cast.
        Hold(warlock, GLYPH_OF_SHADOWBURN);
        AfterHitContext hit(warlock, target, spell, 900, false, 0, 0, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SHADOWBURN, hit).IsContinue());
        CHECK(warlock.HasAura(GLYPH_OF_SHADOWBURN));
        CHECK_EQ(warlock.GetSpellAuraHolderMap().size(), std::size_t(1));

        // Without the glyph, and for a heal: the same.
        BareCreature plain;
        AfterHitContext unglyphed(plain, target, spell, 900, false, 0, 0, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SHADOWBURN, unglyphed).IsContinue());
        CHECK(plain.GetSpellAuraHolderMap().empty());
        AfterHitContext heal(warlock, target, spell, 900, false, 0, 0, true);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SHADOWBURN, heal).IsContinue());
        CHECK(warlock.HasAura(GLYPH_OF_SHADOWBURN));
    }
    ForgetStored();
}

TEST(WarlockFireTalents_TheOverrideClassScriptLoopOfTheCritChanceIsGone)
{
    // No aura of the client's 4.3.4 data is an override-class-script aura with the misc value 7917 (the glyph's is a dummy
    // aura of it), so the loop that read it never matched: it is not in the crit chance any more.
    std::string const text = GameFile("spells/pipeline", "UnitSpellBonus.cpp");
    CHECK(!text.empty());
    CHECK(text.find("case 7917") == std::string::npos);
    CHECK(text.find("Glyph of Shadowburn") == std::string::npos);
}
