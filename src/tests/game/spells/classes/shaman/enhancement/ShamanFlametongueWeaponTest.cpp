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

/// Tests of spells/classes/shaman/enhancement/FlametongueWeapon.cpp: the one row it registers, in the game's table too,
/// the damage of a hit by weapon speed and power (the client's base of 7,644 x speed / 100, plus 0.1253 x speed / 4 of
/// the power), the hand a swing came from, and what the row answers for the events it leaves alone. Scenario 1640
/// records the hits in play, against the same formula, for an Enhancement shaman and for another.

#include "support/TestHarness.h"
#include "spells/classes/shaman/enhancement/FlametongueWeapon.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

TEST(ShamanFlametongueWeapon_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterFlametongueWeapon(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(FLAMETONGUE_WEAPON_PASSIVE) != NULL);
    CHECK(registry.Find<AuraApplyHook>(FLAMETONGUE_WEAPON_PASSIVE) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<OnProcHook>(FLAMETONGUE_WEAPON_PASSIVE) == registry.Find<OnProcHook>(FLAMETONGUE_WEAPON_PASSIVE));
    CHECK(game.Find<AuraApplyHook>(FLAMETONGUE_WEAPON_PASSIVE) == registry.Find<AuraApplyHook>(FLAMETONGUE_WEAPON_PASSIVE));
    // The imbue itself (8024) and the hit's spell (10444) hold no row of the file.
    CHECK(registry.Find<OnProcHook>(8024) == NULL);
    CHECK(registry.Find<OnProcHook>(10444) == NULL);
    CHECK(registry.Find<AuraApplyHook>(8024) == NULL);
    CHECK(registry.Find<AuraApplyHook>(10444) == NULL);
}

TEST(ShamanFlametongueWeapon_TheSecondHolderKeepsTheHitAlone)
{
    // Effect 0 (the proc that casts the hit) stays; effect 1 (the 5 percent) and effect 2 (the crit, which the glyph
    // raises) stay with the first holder.
    CHECK(Shaman::FlametongueSecondHolderKeeps(EFFECT_INDEX_0));
    CHECK(!Shaman::FlametongueSecondHolderKeeps(EFFECT_INDEX_1));
    CHECK(!Shaman::FlametongueSecondHolderKeeps(EFFECT_INDEX_2));
}

TEST(ShamanFlametongueWeapon_AHitIsTheScaledBaseByWeaponSpeedPlusTheShareOfThePower)
{
    struct Vector
    {
        uint32 delayMs;
        int32 scaledBase;
        int32 power;
        int32 hit;
    };
    // 8024 effect 1 is 7,644 at level 85. The hit is 7644 x speed / 100 + 0.1253 x speed / 4 x power, rounded down.
    Vector const vectors[] =
    {
        // No power: the client text's base: 99 at speed 1.3, 305.76 at speed 4.0, 145.236 at 1.9, 76.44 at 1.0.
        { 1300, 7644, 0, 99 }, { 4000, 7644, 0, 305 }, { 1900, 7644, 0, 145 }, { 1000, 7644, 0, 76 },
        // 145.236 + 0.1253 x 0.475 x 400 (23.807), 305.76 + 0.1253 x 1 x 1000 (125.3), 198.744 + 0.1253 x 0.65 x 3000
        // (244.335), 122.304 + 0.1253 x 0.4 x 250 (12.53).
        { 1900, 7644, 400, 169 }, { 4000, 7644, 1000, 431 }, { 2600, 7644, 3000, 443 }, { 1600, 7644, 250, 134 },
        // A negative power takes from the base: 145.236 - 5.95175.
        { 1900, 7644, -100, 139 },
        // No weapon speed, no base and a sum below 1 give no hit.
        { 0, 7644, 500, 0 }, { 1900, 0, 0, 0 }, { 1900, 7644, -5000, 0 },
        // No overflow: the longest speed of the largest base.
        { UINT32_MAX, INT32_MAX, 0, INT32_MAX },
    };
    for (Vector const& v : vectors)
    {
        CHECK_EQ(Shaman::FlametongueHit(v.delayMs, v.scaledBase, v.power), v.hit);
    }
    // A hit is never the bare base once there is power to add: the same weapon, the same base, 400 power more.
    CHECK(Shaman::FlametongueHit(1900, 7644, 400) > Shaman::FlametongueHit(1900, 7644, 0));
    CHECK(Shaman::FlametongueCoefficient() > 0.1252f && Shaman::FlametongueCoefficient() < 0.1254f);
}

TEST(ShamanFlametongueWeapon_ASwingIsTheOffHandsOnlyWithTheOffHandFlag)
{
    CHECK(Shaman::FlametongueHand(PROC_FLAG_SUCCESSFUL_MELEE_HIT) == BASE_ATTACK);
    CHECK(Shaman::FlametongueHand(PROC_FLAG_SUCCESSFUL_MELEE_HIT | PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) == OFF_ATTACK);
    CHECK(Shaman::FlametongueHand(PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) == OFF_ATTACK);
    CHECK(Shaman::FlametongueHand(PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT) == BASE_ATTACK);
    CHECK(Shaman::FlametongueHand(0) == BASE_ATTACK);
}

TEST(ShamanFlametongueWeapon_AUnitThatIsNoShamanUsesNoAttackPower)
{
    BareCreature unit;
    unit.Be(50249, 1);
    CHECK(!Shaman::FlametongueUsesAttackPower(unit));
}

TEST(ShamanFlametongueWeapon_TheRowProcsOnlyForAPlayersHitAtEffectZero)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterFlametongueWeapon(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage rowStorage;
    SpellEntry const& imbue = SpellRow(rowStorage, FLAMETONGUE_WEAPON_PASSIVE);
    SpellCooldownMgr cooldowns;

    // Effect 1 (the damage aura) and effect 2 (the crit aura) are no proc of the imbue: the aura types' own handlers
    // run for them, as for any holder.
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        OnProcContext other(owner, &victim, imbue, effect, AuraHandle(holder), NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                            PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
        CHECK(registry.Dispatch<OnProcHook>(FLAMETONGUE_WEAPON_PASSIVE, other).IsContinue());
    }

    // Effect 0 of a unit that is no player, or with no victim, ends the proc with nothing cast.
    OnProcContext notPlayer(owner, &victim, imbue, EFFECT_INDEX_0, AuraHandle(holder), NULL,
                            PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
    SpellHandlerOutcome<SpellAuraProcResult> refused = registry.Dispatch<OnProcHook>(FLAMETONGUE_WEAPON_PASSIVE, notPlayer);
    CHECK(refused.IsReturn());
    CHECK(refused.GetValue() == SPELL_AURA_PROC_FAILED);
    OnProcContext noVictim(owner, NULL, imbue, EFFECT_INDEX_0, AuraHandle(holder), NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                           PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
    SpellHandlerOutcome<SpellAuraProcResult> none = registry.Dispatch<OnProcHook>(FLAMETONGUE_WEAPON_PASSIVE, noVictim);
    CHECK(none.IsReturn());
    CHECK(none.GetValue() == SPELL_AURA_PROC_FAILED);
    CHECK_EQ(victim.Auras().GetSpellAuraHolderMap().size(), std::size_t(0));
}
