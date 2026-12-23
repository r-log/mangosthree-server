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

/// Tests of the mage's Brain Freeze, the script of spells/classes/mage/frost/BrainFreeze.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/FrostShared.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

using namespace MageTests;

TEST(MageScripts_BrainFreezesBuffIsUsedByTheFireballOrFrostfireBoltItMadeInstant)
{
    // A Fireball or a Frostfire Bolt that went off as it started, cast while the buff is held: the buff made it
    // instant, so it uses the buff. One that took its cast time, another spell, or a caster without the buff: no.
    BareCreature none;
    BareCreature brainFreeze;
    HolderStorage brainFreezeStorage;
    brainFreeze.HoldAura(kBrainFreezeBuff, EmptyHolder(brainFreezeStorage));
    SpellRowStorage row;
    for (uint32 spellId : { 133u, kFrostfireBoltSpell })
    {
        CHECK(Mage::UsesBrainFreeze(brainFreeze, SpellRow(row, spellId), 0));
        CHECK(!Mage::UsesBrainFreeze(brainFreeze, SpellRow(row, spellId), 2500));
        CHECK(!Mage::UsesBrainFreeze(brainFreeze, SpellRow(row, spellId), 1));
        CHECK(!Mage::UsesBrainFreeze(none, SpellRow(row, spellId), 0));
    }
    for (uint32 spellId : { kFrostbolt, kIceLance, kDeepFreeze, 2136u, 11366u, 92315u })
    {
        CHECK(!Mage::UsesBrainFreeze(brainFreeze, SpellRow(row, spellId), 0));
    }
}

TEST(MageScripts_BrainFreezeRefusesFrostArmorsChillAndTheFirstRankOrb)
{
    // The check-proc hook of the three ranks, Fingers of Frost's body: Frost Armor's Chilled and the first-rank orb hit
    // are dropped; Frostbolt, Cone of Cold, Blizzard's Chilled and the second-rank orb hit go on.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    BareCreature owner;
    HolderStorage holder;
    SpellRowStorage talentRow;
    SpellRowStorage eventRow;
    for (uint32 talent : BRAIN_FREEZE_IDS)
    {
        CHECK(registry.Find<CheckProcHook>(talent) == registry.Find<CheckProcHook>(FINGERS_OF_FROST_IDS[0]));
        CHECK(game.Find<CheckProcHook>(talent) == registry.Find<CheckProcHook>(talent));
        CHECK(game.Find<OnProcHook>(talent) == NULL);
        struct Vector
        {
            uint32 procSpell;
            bool refused;
        };
        Vector const vectors[] =
        {
            { 7321, true }, { 95969, true }, { 116, false }, { 120, false }, { 12484, false }, { 84721, false },
        };
        for (Vector const& v : vectors)
        {
            CheckProcContext ctx(owner, NULL, SpellRow(talentRow, talent), AuraHandle(EmptyHolder(holder)),
                                 &SpellRow(eventRow, v.procSpell), 0x10000, PROC_EX_CAST_END, 0);
            SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(talent, ctx);
            CHECK_EQ(outcome.IsReturn() && !outcome.GetValue(), v.refused);
            CHECK_EQ(outcome.IsContinue(), !v.refused);
        }
    }
}

TEST(MageScripts_BrainFreezesBuffGivesPushingTheLimitOnlyWhenUsedUpWithTheTier10Bonus)
{
    // The buff (57761) has a body at the aura-remove hook, on this table and the game's: it casts Pushing the Limit
    // when the buff is used up by a caster holding Item - Mage T10 2P Bonus (70752), as Hot Streak's buff does
    // (Mage::PushingTheLimitOnRemove), and ends the removal's boosts every time. It is held at no legacy site.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    uint32 const buff[] = { 57761 };
    CheckRowsInTheGame<AuraRemoveHook>(registry, buff);

    // With no caster, a caster without the bonus, or a caster with it and a removal other than the default, nothing is
    // cast, and each removal ends. (The bodies of this row and Hot Streak's are one code: the linker may fold them.)
    BareCreature target;
    BareCreature caster;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    AuraRemoveContext noCaster(target, NULL, SpellRow(row, 57761), AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(registry.Dispatch<AuraRemoveHook>(57761, noCaster).IsReturn());
    AuraRemoveContext noBonus(target, &caster, SpellRow(row, 57761), AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(registry.Dispatch<AuraRemoveHook>(57761, noBonus).IsReturn());
    HolderStorage bonusStorage;
    caster.HoldAura(70752, EmptyHolder(bonusStorage));
    AuraRemoveMode const silent[] =
    {
        AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_DEATH,
    };
    for (AuraRemoveMode mode : silent)
    {
        AuraRemoveContext ranOut(target, &caster, SpellRow(row, 57761), AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(57761, ranOut).IsReturn());
    }
    CHECK(!target.Auras().HasAura(70753));
    CHECK(!caster.Auras().HasAura(70753));
}
