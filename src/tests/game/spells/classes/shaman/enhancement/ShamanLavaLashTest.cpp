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

/// Tests of spells/classes/shaman/enhancement/LavaLash.cpp: the four rows it registers (Lava Lash's cast check,
/// done-damage row and after-hit row, and Flame Shock's pre-hit row), in the game's table too; the cast rule with and
/// without an off-hand weapon; the bonus sum of Flametongue and Searing Flames stacks; the spread's picks and count; the
/// pre-hit row that skips a copy's direct damage and no other cast's; and what the rows do for a caster who wields
/// nothing. Scenarios 1701, 1707 and 1708 record the cast and the amounts in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/enhancement/LavaLash.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const LAVA_LASH = 60103;
    uint32 const FLAME_SHOCK = 8050;
}

TEST(ShamanLavaLash_TheFileHoldsItsFourRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterLavaLash(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK(registry.Find<CheckCastHook>(LAVA_LASH) != NULL);
    CHECK(registry.Find<DamageDoneHook>(LAVA_LASH) != NULL);
    CHECK(registry.Find<AfterHitHook>(LAVA_LASH) != NULL);
    CHECK(registry.Find<PreHitHook>(FLAME_SHOCK) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckCastHook>(LAVA_LASH) == registry.Find<CheckCastHook>(LAVA_LASH));
    CHECK(game.Find<DamageDoneHook>(LAVA_LASH) == registry.Find<DamageDoneHook>(LAVA_LASH));
    CHECK(game.Find<AfterHitHook>(LAVA_LASH) == registry.Find<AfterHitHook>(LAVA_LASH));
    CHECK(game.Find<PreHitHook>(FLAME_SHOCK) == registry.Find<PreHitHook>(FLAME_SHOCK));
}

TEST(ShamanLavaLash_TheCastNeedsAnOffHandWeapon)
{
    CHECK(Shaman::LavaLashCastable(true));
    CHECK(!Shaman::LavaLashCastable(false));

    // A caster who wields no weapon is refused with the off-hand result (32) by the game's row.
    SpellRowStorage storage;
    SpellEntry const& lash = SpellRow(storage, LAVA_LASH);
    BareCreature shaman;
    shaman.Be(50249, 3);
    BareCreature target;
    target.Be(50249, 2);
    CheckCastContext check(shaman, &target, lash, true);
    SpellHandlerOutcome<SpellCastResult> const refused =
        SpellHandlerRegistry::Game().Dispatch<CheckCastHook>(LAVA_LASH, check);
    CHECK(refused.IsReturn());
    CHECK_EQ(int32(refused.GetValue()), int32(SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND));
}

TEST(ShamanLavaLash_TheBonusIsThePercentOnlyForAFlametongueOffHand)
{
    CHECK_EQ(Shaman::LavaLashBonus(true, 40, 0, 0), 1.4f);
    CHECK_EQ(Shaman::LavaLashBonus(false, 40, 0, 0), 1.0f);
    CHECK_EQ(Shaman::LavaLashBonus(true, 0, 0, 0), 1.0f);
}

TEST(ShamanLavaLash_EachSearingFlamesStackAddsItsPercentInOneSumWithFlametongue)
{
    // Five stacks at 20 percent: 100 + 100 over 100, with and without the Flametongue 40 (a sum, not a product).
    CHECK_EQ(Shaman::LavaLashBonus(false, 40, 5, 20), 2.0f);
    CHECK_EQ(Shaman::LavaLashBonus(true, 40, 5, 20), 2.4f);
    CHECK_EQ(Shaman::LavaLashBonus(false, 40, 5, 10), 1.5f);
    CHECK_EQ(Shaman::LavaLashBonus(false, 40, 3, 20), 1.6f);
    // No rank (0 a stack) and no stacks add nothing.
    CHECK_EQ(Shaman::LavaLashBonus(false, 40, 5, 0), 1.0f);
    CHECK_EQ(Shaman::LavaLashBonus(false, 40, 0, 20), 1.0f);
}

TEST(ShamanLavaLash_TheSpreadSkipsTheTargetEveryHolderOfHisShockAndEveryUnitUnderControl)
{
    CHECK(Shaman::SpreadTakes(false, false, false));
    CHECK(!Shaman::SpreadTakes(true, false, false));
    CHECK(!Shaman::SpreadTakes(false, true, false));
    CHECK(!Shaman::SpreadTakes(false, false, true));
    CHECK(!Shaman::SpreadTakes(true, true, true));
}

TEST(ShamanLavaLash_TheSpreadReachesFourEnemies)
{
    CHECK_EQ(Shaman::SpreadCount(), uint32(4));
}

TEST(ShamanLavaLash_TheFlameShockRowSkipsTheDirectHitOfLavaLashsCopyAndNoOtherCast)
{
    SpellRowStorage storage;
    SpellEntry const& shock = SpellRow(storage, FLAME_SHOCK);
    BareCreature shaman;
    shaman.Be(50249, 3);
    BareCreature target;
    target.Be(50249, 2);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    uint32 const all = (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1);

    // A copy triggered by Lava Lash loses effect 0 and keeps the DoT.
    uint32 effects = all;
    PreHitContext copy(shaman, target, shock, NULL, &effects, LAVA_LASH);
    CHECK(game.Dispatch<PreHitHook>(FLAME_SHOCK, copy).IsContinue());
    CHECK_EQ(effects, uint32(1u << EFFECT_INDEX_1));

    // The shaman's own cast, and a cast another spell triggered, keep both.
    effects = all;
    PreHitContext own(shaman, target, shock, NULL, &effects);
    CHECK(game.Dispatch<PreHitHook>(FLAME_SHOCK, own).IsContinue());
    CHECK_EQ(effects, all);
    PreHitContext other(shaman, target, shock, NULL, &effects, 1535);
    CHECK(game.Dispatch<PreHitHook>(FLAME_SHOCK, other).IsContinue());
    CHECK_EQ(effects, all);
}

TEST(ShamanLavaLash_TheDamageAndHitRowsLeaveAnUnarmedCasterAlone)
{
    SpellRowStorage storage;
    SpellEntry const& lash = SpellRow(storage, LAVA_LASH);
    BareCreature shaman;
    shaman.Be(50249, 3);
    BareCreature target;
    target.Be(50249, 2);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    float done = 1.0f;
    DamageDoneContext damage(shaman, target, lash, SPELL_DIRECT_DAMAGE, done);
    CHECK(game.Dispatch<DamageDoneHook>(LAVA_LASH, damage).IsContinue());
    CHECK_EQ(done, 1.0f);

    AfterHitContext hit(shaman, target, lash, 100, false, 0, 0, false);
    CHECK(game.Dispatch<AfterHitHook>(LAVA_LASH, hit).IsContinue());
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}
