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

/// Tests of the leaves of the warlock's fire and brimstone (destruction/FireAndBrimstone.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "support/SpellHandlerGolden.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "Utilities/ObjectGuid.h"
#include "spells/classes/warlock/destruction/FireAndBrimstone.h"
#include "spells/classes/warlock/destruction/SearingPain.h"
#include "spells/classes/warlock/destruction/Shadowburn.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <utility>

using namespace WarlockTests;

namespace
{
    uint32 const SOULBURN_SEARING_PAIN = 79440;

    uint32 const CHAOS_BOLT = 50796;

    uint32 const FIREBALL = 133;

    // The guid parts of the units the tests stand two warlocks and a target up as.
    uint32 const WARLOCK_ENTRY_FIRE_TALENTS = 600041;

    uint32 const FIRST_COUNTER = 600041;

    uint32 const SECOND_COUNTER = 600042;

    uint32 const TARGET_COUNTER_FIRE_TALENTS = 600043;

    // An Immolate on `target`, put by the unit of guid `caster`, filed under Immolate's id.
    void ImmolateOn(BareCreature& target, ObjectGuid const& caster)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(IMMOLATE), &target, NULL, NULL, NULL);
        holder->SetCasterGuid(caster);
        target.HoldAura(IMMOLATE, *holder);
    }

    // The multiplier the row keyed `rank` of the game's table makes of 1 for the damage of `spellId` of kind `type` that
    // `caster` deals `victim`, dispatched as the engine dispatches it for each dummy aura of the caster.
    float DoneForByRankAndType(uint32 rank, uint32 spellId, DamageEffectType type, BareCreature& caster, BareCreature& victim)
    {
        SpellRowStorage storage;
        float mod = 1.0f;
        DamageDoneContext ctx(caster, victim, SpellRow(storage, spellId), type, mod);
        CHECK(SpellHandlerRegistry::Game().Dispatch<DamageDoneHook>(rank, ctx).IsContinue());
        return mod;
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
    StoreFireTalents();
    CHECK_EQ(Warlock::FireAndBrimstonePercent(FIRE_AND_BRIMSTONE_1), int32(5));
    CHECK_EQ(Warlock::FireAndBrimstonePercent(FIRE_AND_BRIMSTONE_2), int32(10));
    CHECK_EQ(Warlock::FireAndBrimstonePercent(FIRE_AND_BRIMSTONE_3), int32(15));

    // Any other spell, a neighbouring id, an Improved Searing Pain rank that does have a first effect: none.
    for (uint32 spellId : { 0u, 47265u, 47269u, IMMOLATE, INCINERATE, IMPROVED_SEARING_PAIN_1, IMPROVED_SEARING_PAIN_2,
                            0xFFFFFFFFu })
    {
        CHECK_EQ(Warlock::FireAndBrimstonePercent(spellId), int32(0));
    }
    ForgetStoredForFireTalents();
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
    StoreFireTalents();
    StoreHeldForFireTalents();
    {
        BareCreature warlock;
        warlock.Be(WARLOCK_ENTRY_FIRE_TALENTS, FIRST_COUNTER);
        BareCreature other;
        other.Be(WARLOCK_ENTRY_FIRE_TALENTS, SECOND_COUNTER);
        BareCreature clean;
        clean.Be(TARGET_ENTRY, TARGET_COUNTER_FIRE_TALENTS);
        BareCreature theirs;
        theirs.Be(TARGET_ENTRY, TARGET_COUNTER_FIRE_TALENTS + 1);
        BareCreature mine;
        mine.Be(TARGET_ENTRY, TARGET_COUNTER_FIRE_TALENTS + 2);
        ImmolateOn(theirs, other.GetObjectGuid());
        ImmolateOn(mine, warlock.GetObjectGuid());

        // No Immolate, or another warlock's alone: the hit is as it was, whatever the rank.
        for (uint32 rank : { FIRE_AND_BRIMSTONE_1, FIRE_AND_BRIMSTONE_2, FIRE_AND_BRIMSTONE_3 })
        {
            for (uint32 spellId : { INCINERATE, CHAOS_BOLT })
            {
                CHECK(Near(DoneForByRankAndType(rank, spellId, SPELL_DIRECT_DAMAGE, warlock, clean), 1.0f));
                CHECK(Near(DoneForByRankAndType(rank, spellId, SPELL_DIRECT_DAMAGE, warlock, theirs), 1.0f));
            }
        }

        // His own Immolate on the target: x 1.05, 1.10 and 1.15 for the two spells' direct hit.
        for (uint32 spellId : { INCINERATE, CHAOS_BOLT })
        {
            CHECK(Near(DoneForByRankAndType(FIRE_AND_BRIMSTONE_1, spellId, SPELL_DIRECT_DAMAGE, warlock, mine), 1.05f));
            CHECK(Near(DoneForByRankAndType(FIRE_AND_BRIMSTONE_2, spellId, SPELL_DIRECT_DAMAGE, warlock, mine), 1.10f));
            CHECK(Near(DoneForByRankAndType(FIRE_AND_BRIMSTONE_3, spellId, SPELL_DIRECT_DAMAGE, warlock, mine), 1.15f));

            // Not a damage over time of the spell: the engine reads the row for a periodic amount too.
            CHECK(Near(DoneForByRankAndType(FIRE_AND_BRIMSTONE_3, spellId, DOT, warlock, mine), 1.0f));
        }

        // The other spells of the warlock, whose damage the engine runs the row for as well: Immolate, Shadow Bolt,
        // Fireball and Searing Pain.
        for (uint32 spellId : { IMMOLATE, SHADOW_BOLT, FIREBALL, SEARING_PAIN })
        {
            CHECK(Near(DoneForByRankAndType(FIRE_AND_BRIMSTONE_3, spellId, SPELL_DIRECT_DAMAGE, warlock, mine), 1.0f));
        }

        // Another warlock's hit at the target that holds the first's Immolate: his own Immolate is not on it.
        CHECK(Near(DoneForByRankAndType(FIRE_AND_BRIMSTONE_3, INCINERATE, SPELL_DIRECT_DAMAGE, other, mine), 1.0f));
    }
    ForgetStoredForFireTalents();
}
