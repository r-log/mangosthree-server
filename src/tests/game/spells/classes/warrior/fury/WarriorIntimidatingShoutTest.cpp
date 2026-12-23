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

/// Tests of warrior/fury/IntimidatingShout.cpp: the two rows it registers on Intimidating Shout (5246), a target row and a
/// pre-hit row, in the game's table and the golden too; the target row takes the cast's unit target out of the second effect's
/// list and leaves the third effect's, the cut and the other units alone (it continues, so that the engine's cut to five
/// follows); the pre-hit row takes the fear and the speed effects off every unit but the cast's target when the warrior holds
/// the glyph, and nothing otherwise; the leaves and the ids. Scenario 1860 records the cower, the flight of five Camels and
/// the glyph's cower of them all.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/IntimidatingShout.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <iterator>
#include <list>
#include <utility>

namespace
{
    uint32 const ALL_THREE = (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1) | (1u << EFFECT_INDEX_2);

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
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it, and his entry.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
                SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
            }

            // The unit he has selected, as the update field holds it.
            void Select(ObjectGuid const& guid)
            {
                SetGuidValue(UNIT_FIELD_TARGET, guid);
            }

            // Puts `holder` in his holder map under `spellId`; the test keeps the holder, and his destructor clears the map.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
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

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A holder's storage without its constructor, every byte 0: it has no aura and only stands in the contexts.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    /// The effect mask a unit's hit keeps after the pre-hit row of 5246, cast by `warrior`, starting from all three effects.
    uint32 HitEffectsAfterRow(BareCreature& warrior, BareCreature& hit)
    {
        SpellRowStorage spellStorage;
        SpellEntry const& shout = SpellRow(spellStorage, Warrior::INTIMIDATING_SHOUT);
        uint32 effects = ALL_THREE;
        PreHitContext ctx(warrior, hit, shout, NULL, &effects);
        CHECK(SpellHandlerRegistry::Game().Dispatch<PreHitHook>(Warrior::INTIMIDATING_SHOUT, ctx).IsContinue());
        return effects;
    }
}

TEST(WarriorIntimidatingShout_TheFileHoldsATargetRowAndAPreHitRowForTheShoutInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterIntimidatingShout(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<SelectTargetsHook>(Warrior::INTIMIDATING_SHOUT) != NULL);
    CHECK(registry.Find<PreHitHook>(Warrior::INTIMIDATING_SHOUT) != NULL);
    CHECK(game.Find<SelectTargetsHook>(Warrior::INTIMIDATING_SHOUT) == registry.Find<SelectTargetsHook>(Warrior::INTIMIDATING_SHOUT));
    CHECK(game.Find<PreHitHook>(Warrior::INTIMIDATING_SHOUT) == registry.Find<PreHitHook>(Warrior::INTIMIDATING_SHOUT));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), Warrior::INTIMIDATING_SHOUT)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), Warrior::INTIMIDATING_SHOUT)));

    // The cower and the glyph hold no row of this file.
    for (uint32 spellId : { Warrior::INTIMIDATING_SHOUT_COWER, Warrior::GLYPH_OF_INTIMIDATING_SHOUT })
    {
        CHECK(registry.Find<SelectTargetsHook>(spellId) == NULL);
        CHECK(registry.Find<PreHitHook>(spellId) == NULL);
    }
}

TEST(WarriorIntimidatingShout_TheCastsUnitTargetLeavesTheListAndTheRestKeepsItsOrder)
{
    BareCreature main;
    main.Be(50249, 1);
    BareCreature a;
    a.Be(50249, 2);
    BareCreature b;
    b.Be(50249, 3);
    BareCreature c;
    c.Be(50249, 4);

    std::list<Unit*> targets = { &a, &main, &b, &c };
    Warrior::IntimidatingShoutDropCastTarget(targets, &main);
    CHECK_EQ(targets.size(), std::size_t(3));
    CHECK(targets.front() == &a);
    CHECK(*std::next(targets.begin()) == &b);
    CHECK(targets.back() == &c);

    // Dropped again, or not in the list: nothing changes.
    Warrior::IntimidatingShoutDropCastTarget(targets, &main);
    CHECK_EQ(targets.size(), std::size_t(3));

    // No cast target: nothing is dropped.
    Warrior::IntimidatingShoutDropCastTarget(targets, NULL);
    CHECK_EQ(targets.size(), std::size_t(3));
}

TEST(WarriorIntimidatingShout_TheTargetRowDropsTheCastTargetFromTheSecondEffectsListAndContinues)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterIntimidatingShout(registry);
    BareCreature warrior;
    warrior.Be(50250, 1);
    BareCreature main;
    main.Be(50249, 1);
    BareCreature a;
    a.Be(50249, 2);
    BareCreature b;
    b.Be(50249, 3);
    SpellRowStorage row;

    // The second effect: the cast's unit target leaves the list, the maximum count (5) is untouched, and the outcome continues
    // so that the engine's cut to five follows.
    std::list<Unit*> targets = { &a, &main, &b };
    uint32 maxTargets = 5;
    SelectTargetsContext second(warrior, SpellRow(row, Warrior::INTIMIDATING_SHOUT), EFFECT_INDEX_1, TARGET_ALL_ENEMY_IN_AREA, targets,
                                maxTargets, &main);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<SelectTargetsHook>(Warrior::INTIMIDATING_SHOUT, second);
    CHECK(outcome.IsContinue());
    CHECK(!outcome.IsReturn());
    CHECK_EQ(targets.size(), std::size_t(2));
    CHECK(targets.front() == &a);
    CHECK(targets.back() == &b);
    CHECK_EQ(maxTargets, uint32(5));

    // The first and third effects: the list stays as it is.
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        std::list<Unit*> whole = { &a, &main, &b };
        SelectTargetsContext other(warrior, SpellRow(row, Warrior::INTIMIDATING_SHOUT), effect, TARGET_ALL_ENEMY_IN_AREA, whole,
                                   maxTargets, &main);
        CHECK(registry.Dispatch<SelectTargetsHook>(Warrior::INTIMIDATING_SHOUT, other).IsContinue());
        CHECK_EQ(whole.size(), std::size_t(3));
    }

    // A cast with no unit target drops nothing.
    std::list<Unit*> untargeted = { &a, &main, &b };
    SelectTargetsContext none(warrior, SpellRow(row, Warrior::INTIMIDATING_SHOUT), EFFECT_INDEX_1, TARGET_ALL_ENEMY_IN_AREA, untargeted,
                              maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(Warrior::INTIMIDATING_SHOUT, none).IsContinue());
    CHECK_EQ(untargeted.size(), std::size_t(3));
}

TEST(WarriorIntimidatingShout_TheGlyphTakesTheFearAndTheSpeedOffEveryUnitButTheCastsTarget)
{
    // The leaf: with the glyph, a unit that is not the cast's target cowers in place of fleeing; without it, none.
    CHECK(Warrior::IntimidatingShoutCowersInstead(true, false));
    CHECK(!Warrior::IntimidatingShoutCowersInstead(true, true));
    CHECK(!Warrior::IntimidatingShoutCowersInstead(false, false));
    CHECK(!Warrior::IntimidatingShoutCowersInstead(false, true));

    BareCreature warrior;
    warrior.Be(50250, 1);
    BareCreature main;
    main.Be(50249, 1);
    BareCreature a;
    a.Be(50249, 2);
    warrior.Select(main.GetObjectGuid());

    // Without the glyph every unit's hit keeps all three effects: the fear and the speed stay.
    CHECK_EQ(HitEffectsAfterRow(warrior, a), ALL_THREE);
    CHECK_EQ(HitEffectsAfterRow(warrior, main), ALL_THREE);

    // With it the unit that is not his target loses effects 1 and 2 and keeps effect 0; his target is left as it is (the first
    // effect cowers it and the target row took it out of the second and third effects' list).
    HolderStorage glyphStorage;
    warrior.HoldAura(Warrior::GLYPH_OF_INTIMIDATING_SHOUT, EmptyHolder(glyphStorage));
    CHECK_EQ(HitEffectsAfterRow(warrior, a), uint32(1u << EFFECT_INDEX_0));
    CHECK_EQ(HitEffectsAfterRow(warrior, main), ALL_THREE);
}

TEST(WarriorIntimidatingShout_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::INTIMIDATING_SHOUT, uint32(5246));
    CHECK_EQ(Warrior::INTIMIDATING_SHOUT_COWER, uint32(20511));
    CHECK_EQ(Warrior::GLYPH_OF_INTIMIDATING_SHOUT, uint32(63327));
}
