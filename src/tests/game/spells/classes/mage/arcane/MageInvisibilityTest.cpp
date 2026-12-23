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

/// Tests of the mage's Invisibility, the script of spells/classes/mage/arcane/Invisibility.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/Invisibility.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/handlers/AuraPeriodicHandlers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"

using namespace MageTests;

namespace
{
    const uint32 kInvisibility = 32612;
    const uint32 kInvisibilitySpeed = 87833;
    const uint32 kThirdEffectSpell = 94290;

    // A spell of three auras at the target whose apply and removal change nothing on the unit, put into the stores
    // once; a holder of it stands in for Invisibility's, its third effect the one Glyph of Invisibility raises.
    SpellEntry const* StoredThirdEffectSpell()
    {
        static StoredAuras rows;
        return StoreAuras(rows, kThirdEffectSpell, MAX_EFFECT_INDEX, 0);
    }

    // Invisibility Speed in the spell store for the scope, a row with only its id, so that a holder of it can be made
    // through its constructor and leave through the engine's removal; the store lacks it again after.
    class StoredInvisibilitySpeed
    {
        public:
            StoredInvisibilitySpeed()
            {
                m_spell.Entry().ID = kInvisibilitySpeed;
                sSpellStore.SetEntry(kInvisibilitySpeed, &m_spell.Entry());
            }

            ~StoredInvisibilitySpeed()
            {
                sSpellStore.SetEntry(kInvisibilitySpeed, NULL);
            }

        private:
            ServerSpell m_spell;
    };
}

TEST(MageScripts_InvisibilityFadeTakesATenthPerTick)
{
    // Only the fade (66) takes threat; the state it ends in (32612), its trigger id and other spells take none.
    CHECK_EQ(Mage::InvisibilityThreatPercent(66), int32(-10));
    CHECK_EQ(Mage::InvisibilityThreatPercent(32612), int32(0));
    CHECK_EQ(Mage::InvisibilityThreatPercent(35009), int32(0));
    CHECK_EQ(Mage::InvisibilityThreatPercent(2136), int32(0));
    CHECK_EQ(Mage::InvisibilityThreatPercent(0), int32(0));
}

TEST(MageScripts_InvisibilitysFadeTicksAtThePeriodicTickHookForItsDummyEffectOnly)
{
    // The fade (66) is a periodic trigger whose trigger spell, 35009, the client's data lacks: its tick takes a tenth of
    // the mage's threat and casts nothing. Its one aura is effect 1; the row stands at the periodic-tick hook on this
    // table and the game's, and at no trigger-spell site.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    uint32 const fade[] = { 66 };
    CheckRowsInTheGame<PeriodicTickHook>(registry, fade);
    CHECK(SpellHandlerRegistry::Game().Find<AuraPeriodicTriggerSite>(66) != NULL);

    // The tick of effect 1 ends the trigger: the mage's list is emptied of a tenth of what it holds, here nothing.
    BareCreature mage;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    uint32 amount = 0;
    PeriodicTickContext tick(mage, &mage, SpellRow(row, 66), EFFECT_INDEX_1, AuraHandle(holder), amount, true);
    CHECK(registry.Dispatch<PeriodicTickHook>(66, tick).IsReturn());

    // Another effect, and a tick that deals damage or heals (not the dummy tick of a trigger), go on to the engine's own.
    PeriodicTickContext otherEffect(mage, &mage, SpellRow(row, 66), EFFECT_INDEX_2, AuraHandle(holder), amount, true);
    CHECK(registry.Dispatch<PeriodicTickHook>(66, otherEffect).IsContinue());
    PeriodicTickContext damage(mage, &mage, SpellRow(row, 66), EFFECT_INDEX_1, AuraHandle(holder), amount, false);
    CHECK(registry.Dispatch<PeriodicTickHook>(66, damage).IsContinue());
    CHECK_EQ(amount, uint32(0));
}

TEST(MageScripts_InvisibilityRunsOnTheAuraApplyAndRemoveHooksAndActsOnlyForAPetOrItsSpeed)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);

    // Invisibility's state (32612) has a body at each hook, on this table and the game's; the fade (66) and the pet's
    // own Invisibility (96243) have none.
    CheckRowsInTheGame<AuraApplyHook>(registry, INVISIBILITY_IDS);
    CheckRowsInTheGame<AuraRemoveHook>(registry, INVISIBILITY_IDS);
    CHECK(registry.Find<AuraApplyHook>(32612) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(32612) != NULL);
    for (uint32 spellId : { 66u, 96243u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<AuraApplyHook>(spellId) == NULL);
        CHECK(SpellHandlerRegistry::Game().Find<AuraRemoveHook>(spellId) == NULL);
    }

    // A mage with no pet and no Invisibility Speed, of a holder with no third effect: the apply, at the call before the
    // add and after it, and the removal for every reason, cast nothing, take nothing off him and let the holder's
    // other steps run.
    BareCreature mage;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    HolderStorage stateStorage;
    mage.HoldAura(32612, EmptyHolder(stateStorage));
    CHECK(mage.GetPet() == NULL);
    for (bool real : { false, true })
    {
        AuraApplyContext apply(mage, &mage, SpellRow(row, 32612), AuraHandle(holder), real);
        CHECK(registry.Dispatch<AuraApplyHook>(32612, apply).IsContinue());
    }
    AuraRemoveMode const modes[] =
    {
        AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DEATH,
        AURA_REMOVE_BY_STACK,
    };
    for (AuraRemoveMode mode : modes)
    {
        AuraRemoveContext remove(mage, &mage, SpellRow(row, 32612), AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(32612, remove).IsContinue());
    }
    CHECK(mage.Auras().HasAura(32612));
    CHECK(!mage.Auras().HasAura(96243));
}

TEST(MageScripts_InvisibilitysSpeedIsSwitchedByTheAmountOfItsHoldersThirdEffect)
{
    // Glyph of Invisibility raises Invisibility's third effect (SEE_WHILE_INVISIBLE, 0 in the client's data) to 40
    // through SPELLMOD_EFFECT3. A holder whose third effect holds 40, or any amount above 0, gives Invisibility Speed
    // (87833); one whose third effect holds 0 or less gives none, and so do one with 40 at another effect and one with
    // no aura at all.
    SpellEntry const* spell = StoredThirdEffectSpell();
    BareCreature mage;
    for (int32 amount : { 40, 1 })
    {
        SpellAuraHolder* switched = HolderWithOneAura(spell, mage, EFFECT_INDEX_2, amount);
        CHECK_EQ(Mage::InvisibilitySpeedFor(AuraHandle(*switched)), kInvisibilitySpeed);
        delete switched;
    }
    for (int32 amount : { 0, -40 })
    {
        SpellAuraHolder* unswitched = HolderWithOneAura(spell, mage, EFFECT_INDEX_2, amount);
        CHECK_EQ(Mage::InvisibilitySpeedFor(AuraHandle(*unswitched)), uint32(0));
        delete unswitched;
    }
    for (SpellEffectIndex other : { EFFECT_INDEX_0, EFFECT_INDEX_1 })
    {
        SpellAuraHolder* elsewhere = HolderWithOneAura(spell, mage, other, 40);
        CHECK_EQ(Mage::InvisibilitySpeedFor(AuraHandle(*elsewhere)), uint32(0));
        delete elsewhere;
    }
    HolderStorage storage;
    CHECK_EQ(Mage::InvisibilitySpeedFor(AuraHandle(EmptyHolder(storage))), uint32(0));
}

TEST(MageScripts_InvisibilityCastsItsSpeedForASwitchedHolderAndTakesItAwayHoweverItEnds)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellEntry const* spell = StoredThirdEffectSpell();
    SpellRowStorage row;
    BareCreature mage;
    REQUIRE(sSpellStore.LookupEntry(kInvisibilitySpeed) == NULL);
    SpellAuraHolder* unswitched = HolderWithOneAura(spell, mage, EFFECT_INDEX_2, 0);
    SpellAuraHolder* switched = HolderWithOneAura(spell, mage, EFFECT_INDEX_2, 40);

    // A holder whose third effect holds 0, at the call before the add and at the call after it, and a holder whose
    // third effect holds 40 at the call before the add, cast nothing and let the holder's other steps run. At the call
    // after the add the holder of 40 goes on to the mage's cast of Invisibility Speed (87833) at himself, which the
    // test's spell store lacks, so nothing is cast. The mage holds no holder after any of them.
    for (bool real : { false, true })
    {
        AuraApplyContext apply(mage, &mage, SpellRow(row, kInvisibility), AuraHandle(*unswitched), real);
        CHECK(registry.Dispatch<AuraApplyHook>(kInvisibility, apply).IsContinue());
    }
    AuraApplyContext beforeTheAdd(mage, &mage, SpellRow(row, kInvisibility), AuraHandle(*switched), false);
    CHECK(registry.Dispatch<AuraApplyHook>(kInvisibility, beforeTheAdd).IsContinue());
    AuraApplyContext afterTheAdd(mage, &mage, SpellRow(row, kInvisibility), AuraHandle(*switched), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kInvisibility, afterTheAdd).IsContinue());
    CHECK(mage.Auras().GetSpellAuraHolderMap().empty());

    // The removal takes his Invisibility Speed off him for every reason Invisibility ends, whatever its holder's third
    // effect held, and lets the holder's other steps run; the speed's holder leaves through the engine's removal.
    StoredInvisibilitySpeed stored;
    AuraRemoveMode const modes[] =
    {
        AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DEATH,
        AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_DAMAGE,
    };
    for (SpellAuraHolder* invisibility : { unswitched, switched })
    {
        for (AuraRemoveMode mode : modes)
        {
            SpellAuraHolder* speed = new SpellAuraHolder(sSpellStore.LookupEntry(kInvisibilitySpeed), &mage, NULL, NULL,
                                                         NULL);
            mage.HoldAura(kInvisibilitySpeed, *speed);
            CHECK(mage.Auras().GetSpellAuraHolder(kInvisibilitySpeed) == speed);
            AuraRemoveContext remove(mage, &mage, SpellRow(row, kInvisibility), AuraHandle(*invisibility), mode);
            CHECK(registry.Dispatch<AuraRemoveHook>(kInvisibility, remove).IsContinue());
            CHECK(mage.Auras().GetSpellAuraHolder(kInvisibilitySpeed) == NULL);
            CHECK(mage.Auras().GetSpellAuraHolderMap().empty());
        }
    }
    delete unswitched;
    delete switched;
}
