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

/// Tests of spells/classes/shaman/totems/SpiritLinkTotem.cpp: the two rows it registers, in the game's table too, the
/// share of health the players hold and what each gains or loses to stand at it, and the two rows run on bare creatures
/// (update fields allocated; no world, map, template or AI): a unit that is no player is dropped from the pulse's targets.
/// Scenario 1731 records the pulse on a live raid: the damage and the heal each of two friends takes, the friend at 30
/// yards left alone and the totem ending after its six seconds.

#include "support/TestHarness.h"
#include "spells/classes/shaman/totems/SpiritLinkTotem.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>
#include <list>

using namespace ShamanTests;

namespace
{
    /// Spirit Link (98020), the pulse.
    uint32 const SPIRIT_LINK_PULSE = 98020;
}

TEST(ShamanSpiritLinkTotem_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterSpiritLinkTotem(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<SelectTargetsHook>(SPIRIT_LINK_PULSE) != NULL);
    CHECK(registry.Find<DummyEffectHook>(SPIRIT_LINK_PULSE) != NULL);
    CHECK(game.Find<SelectTargetsHook>(SPIRIT_LINK_PULSE) == registry.Find<SelectTargetsHook>(SPIRIT_LINK_PULSE));
    CHECK(game.Find<DummyEffectHook>(SPIRIT_LINK_PULSE) == registry.Find<DummyEffectHook>(SPIRIT_LINK_PULSE));
    // The totem's aura (98017) and the damage-taken aura (98007) hold no row of the file.
    for (uint32 spellId : { 98017u, 98007u, 98021u })
    {
        CHECK(registry.Find<SelectTargetsHook>(spellId) == NULL);
        CHECK(registry.Find<DummyEffectHook>(spellId) == NULL);
    }
}

TEST(ShamanSpiritLinkTotem_TheShareIsTheHealthOverTheMaximumInMillionths)
{
    struct Vector
    {
        uint64 health;
        uint64 maxHealth;
        int32 share;
    };
    Vector const vectors[] =
    {
        // The two friends of the scenario, one full and one at 20 percent, of the same maximum: 60 percent.
        { 170000, 200000, 850000 }, { 100000 + 20000, 200000, 600000 },
        { 1, 3, 333333 }, { 5, 5, 1000000 }, { 0, 5, 0 },
        // No maximum, no share.
        { 5, 0, 0 }, { 0, 0, 0 },
        // No overflow at the largest sums.
        { UINT64_C(4000000000000), UINT64_C(4000000000000), 1000000 },
    };
    for (Vector const& v : vectors)
    {
        CHECK_EQ(Shaman::SpiritLinkAverage(v.health, v.maxHealth), v.share);
    }
}

TEST(ShamanSpiritLinkTotem_APlayerStandsAtTheShareOfHisOwnMaximum)
{
    // A full player and a player at 20 percent, both of 100000, at 60 percent: the first loses 40000, the second gains
    // 40000.
    CHECK_EQ(Shaman::SpiritLinkDelta(600000, 100000, 100000), int64(-40000));
    CHECK_EQ(Shaman::SpiritLinkDelta(600000, 20000, 100000), int64(40000));
    // One at the share already changes nothing.
    CHECK_EQ(Shaman::SpiritLinkDelta(600000, 60000, 100000), int64(0));
    // A different maximum takes the share of its own.
    CHECK_EQ(Shaman::SpiritLinkDelta(600000, 90000, 150000), int64(0));
    CHECK_EQ(Shaman::SpiritLinkDelta(600000, 150000, 150000), int64(-60000));
    // A share above 0 leaves at least 1 health.
    CHECK_EQ(Shaman::SpiritLinkDelta(1, 500, 1000), int64(-499));
    // No share and no maximum change nothing.
    CHECK_EQ(Shaman::SpiritLinkDelta(0, 500, 1000), int64(0));
    CHECK_EQ(Shaman::SpiritLinkDelta(-5, 500, 1000), int64(0));
    CHECK_EQ(Shaman::SpiritLinkDelta(600000, 500, 0), int64(0));
}

TEST(ShamanSpiritLinkTotem_ThePulseDropsEveryUnitThatIsNoPlayerAndLeavesAnotherEffect)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    SpellRowStorage storage;
    SpellEntry const& pulse = SpellRow(storage, SPIRIT_LINK_PULSE);
    BareCreature totem;
    totem.Be(53006, 8);
    BareCreature pet;
    pet.Be(417, 9);
    BareCreature creature;
    creature.Be(50249, 10);

    // A creature and a pet are no players: both are dropped, and a totem with no 98017 holder writes nothing.
    std::list<Unit*> targets;
    targets.push_back(&pet);
    targets.push_back(&creature);
    uint32 maxTargets = 0;
    SelectTargetsContext effect0(totem, pulse, EFFECT_INDEX_0, TARGET_ALL_RAID_AROUND_CASTER, targets, maxTargets);
    CHECK(game.Dispatch<SelectTargetsHook>(SPIRIT_LINK_PULSE, effect0).IsReturn());
    CHECK(targets.empty());

    // Another effect of the spell is left to the engine, its list as it was.
    targets.push_back(&pet);
    SelectTargetsContext effect1(totem, pulse, EFFECT_INDEX_1, TARGET_ALL_RAID_AROUND_CASTER, targets, maxTargets);
    CHECK(game.Dispatch<SelectTargetsHook>(SPIRIT_LINK_PULSE, effect1).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
}

TEST(ShamanSpiritLinkTotem_TheEffectRowChangesNothingWithoutTheTotemsAuraOrATargetAndLeavesAnotherEffect)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    SpellRowStorage storage;
    SpellEntry const& pulse = SpellRow(storage, SPIRIT_LINK_PULSE);
    BareCreature totem;
    totem.Be(53006, 11);
    BareCreature creature;
    creature.Be(50249, 12);
    creature.BeMaxHealth(1000);
    uint32 const healthBefore = creature.GetHealth();
    int32 value = 0;
    int32 word = 0;

    // A totem with no 98017 holder has no share: the effect ends and no one is touched.
    DummyEffectContext noAura(totem, &creature, NULL, NULL, pulse, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(game.Dispatch<DummyEffectHook>(SPIRIT_LINK_PULSE, noAura).IsReturn());
    CHECK_EQ(creature.GetHealth(), healthBefore);

    // No target: the effect ends as well.
    DummyEffectContext noTarget(totem, NULL, NULL, NULL, pulse, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(game.Dispatch<DummyEffectHook>(SPIRIT_LINK_PULSE, noTarget).IsReturn());

    // Another effect of the spell is left to the engine.
    DummyEffectContext other(totem, &creature, NULL, NULL, pulse, EFFECT_INDEX_1, value, ObjectGuid(), NULL, word);
    CHECK(game.Dispatch<DummyEffectHook>(SPIRIT_LINK_PULSE, other).IsContinue());
}
