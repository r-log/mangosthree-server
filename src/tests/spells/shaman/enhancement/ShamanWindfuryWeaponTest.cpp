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

/// Tests of spells/classes/shaman/enhancement/WindfuryWeapon.cpp: the one row it registers, in the game's table too, the
/// three attacks of a proc, the bonus damage of an attack by the hand's swing time, the attack spell of each hand and
/// the hand a swing came from, and what the row answers for the events it leaves alone. Scenario 1641 records the
/// attacks of a proc in play.

#include "TestHarness.h"
#include "spells/classes/shaman/enhancement/WindfuryWeapon.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/SpellScriptHooks.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

TEST(ShamanWindfuryWeapon_TheFileHoldsItsOneRowInTheGameAndTheLegacySiteHoldsNone)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterWindfuryWeapon(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(WINDFURY_WEAPON_PASSIVE) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<OnProcHook>(WINDFURY_WEAPON_PASSIVE) == registry.Find<OnProcHook>(WINDFURY_WEAPON_PASSIVE));
    // The row moved from the shaman site of the dummy proc: no legacy row keeps the label, and the attacks (25504,
    // 33750) and the imbue (8232) hold no row.
    CHECK(game.Find<DummyAuraProcShamanSite>(WINDFURY_WEAPON_PASSIVE) == NULL);
    for (uint32 spellId : { 25504u, 33750u, 8232u })
    {
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(ShamanWindfuryWeapon_AProcMakesThreeAttacks)
{
    CHECK_EQ(Shaman::WindfuryAttackCount(), uint32(3));
}

TEST(ShamanWindfuryWeapon_AnAttackCarriesTheBonusAsDamageOfTheHandsSwingTime)
{
    struct Vector
    {
        int32 bonusAttackPower;
        uint32 attackTimeMs;
        bool offHand;
        int32 damage;
    };
    // 4,430 over 14 is 316.43 a second of swing: 632.857 at 2.0 s, 601.214 at 1.9 s and 822.714 at 2.6 s for the main
    // hand; the off hand's 474.643 at 1.5 s is halved to 237.32.
    Vector const vectors[] =
    {
        { 4430, 2000, false, 632 }, { 4430, 1900, false, 601 }, { 4430, 2600, false, 822 }, { 4430, 1500, true, 237 },
        // Whole numbers: 28 over 14 is 2 a second.
        { 28, 1000, false, 2 }, { 28, 1000, true, 1 },
        // No bonus, no damage.
        { 0, 2000, false, 0 }, { 0, 1500, true, 0 },
    };
    for (Vector const& v : vectors)
    {
        CHECK_EQ(Shaman::WindfuryBonusDamage(v.bonusAttackPower, v.attackTimeMs, v.offHand), v.damage);
    }
}

TEST(ShamanWindfuryWeapon_EachHandHasItsOwnAttackSpell)
{
    CHECK_EQ(Shaman::WindfuryAttackSpell(false), uint32(25504));
    CHECK_EQ(Shaman::WindfuryAttackSpell(true), uint32(33750));
    CHECK(Shaman::WindfuryHand(PROC_FLAG_SUCCESSFUL_MELEE_HIT) == BASE_ATTACK);
    CHECK(Shaman::WindfuryHand(PROC_FLAG_SUCCESSFUL_MELEE_HIT | PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) == OFF_ATTACK);
    CHECK(Shaman::WindfuryHand(PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) == OFF_ATTACK);
    CHECK(Shaman::WindfuryHand(0) == BASE_ATTACK);
}

TEST(ShamanWindfuryWeapon_TheRowProcsOnlyForAPlayersHitAtEffectZero)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterWindfuryWeapon(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage rowStorage;
    SpellEntry const& passive = SpellRow(rowStorage, WINDFURY_WEAPON_PASSIVE);
    SpellCooldownMgr cooldowns;

    // The passive has one effect; a second would reach the aura type's own handler.
    OnProcContext second(owner, &victim, passive, EFFECT_INDEX_1, AuraHandle(holder), NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                         PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 3, NULL, cooldowns);
    CHECK(registry.Dispatch<OnProcHook>(WINDFURY_WEAPON_PASSIVE, second).IsContinue());

    // A unit that is no player, or with no victim, ends the proc with nothing cast.
    OnProcContext notPlayer(owner, &victim, passive, EFFECT_INDEX_0, AuraHandle(holder), NULL,
                            PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 3, NULL, cooldowns);
    SpellHandlerOutcome<SpellAuraProcResult> refused = registry.Dispatch<OnProcHook>(WINDFURY_WEAPON_PASSIVE, notPlayer);
    CHECK(refused.IsReturn());
    CHECK(refused.GetValue() == SPELL_AURA_PROC_FAILED);
    OnProcContext noVictim(owner, NULL, passive, EFFECT_INDEX_0, AuraHandle(holder), NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                           PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 3, NULL, cooldowns);
    SpellHandlerOutcome<SpellAuraProcResult> none = registry.Dispatch<OnProcHook>(WINDFURY_WEAPON_PASSIVE, noVictim);
    CHECK(none.IsReturn());
    CHECK(none.GetValue() == SPELL_AURA_PROC_FAILED);
    CHECK_EQ(victim.GetSpellAuraHolderMap().size(), std::size_t(0));
}
