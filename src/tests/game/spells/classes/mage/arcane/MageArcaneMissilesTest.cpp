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

/// Tests of the mage's Arcane Missiles, the script of spells/classes/mage/arcane/ArcaneMissiles.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/ArcaneMissiles.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/pipeline/Spell.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "entities/unit/UnitCasting.h"

#include <memory>

using namespace MageTests;

namespace
{
    uint32 const ROW_OWN_TARGET_CHANNEL = 9420017;

    // A channel's Spell.dbc row in the spell store, where a Spell's constructor checks it: only its id and the channel
    // attribute, so its cast takes the caster's channel slot. Put there once for the rest of the run; no other test
    // reads it.
    SpellEntry const* OwnTargetChannelRow()
    {
        static SpellRowStorage storage;
        static bool added = false;
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        if (!added)
        {
            added = true;
            SpellRow(storage, ROW_OWN_TARGET_CHANNEL);
            row->AttributesEx = SPELL_ATTR_EX_CHANNELED_1;
            sSpellStore.SetEntry(ROW_OWN_TARGET_CHANNEL, row);
        }
        return row;
    }

    // A bare creature that a unit guid of its own names.
    class NamedCreature : public BareCreature
    {
        public:
            explicit NamedCreature(uint32 low)
            {
                Object::_Create(low, 50249, HIGHGUID_UNIT);
            }
    };

    // The class options and the Spell.dbc rows of the Arcane Missiles stacking test: mage spells of class mask 0 and
    // icon 1952, as Arcane Missiles! (79683) and Arcane Missiles Aurastate (79808) are; the test rows carry no effects.
    // The test takes the rows out of the spell store again.
    const uint32 kOptionsArcaneMissilesAuras = 94210;
    const uint32 kOtherIcon1952Spell = 94211;

    SpellClassOptionsEntry s_optionsArcaneMissilesAuras;
    ServerSpell s_arcaneMissilesBuff;
    ServerSpell s_arcaneMissilesAurastate;
    ServerSpell s_otherIcon1952Spell;

    void StoreIcon1952Spell(ServerSpell& spell, uint32 spellId)
    {
        spell.Entry().ID = spellId;
        spell.Entry().ClassOptionsID = kOptionsArcaneMissilesAuras;
        spell.Entry().SpellIconID = 1952;
        sSpellStore.SetEntry(spellId, &spell.Entry());
    }
}

TEST(MageScripts_ArcaneMissilesAurastateFollowsArcaneMissilesBuff)
{
    // The decision: the aurastate (79808) is cast on a mage who holds Arcane Missiles! (79683) without it, taken off a
    // mage who holds it without the buff, and left as it is when he holds both or neither.
    CHECK_EQ(int(Mage::ArcaneMissilesAurastateStep(true, false)), int(Mage::AURASTATE_APPLY));
    CHECK_EQ(int(Mage::ArcaneMissilesAurastateStep(false, true)), int(Mage::AURASTATE_REMOVE));
    CHECK_EQ(int(Mage::ArcaneMissilesAurastateStep(true, true)), int(Mage::AURASTATE_KEEP));
    CHECK_EQ(int(Mage::ArcaneMissilesAurastateStep(false, false)), int(Mage::AURASTATE_KEEP));

    // The rows: the buff at the aura-apply and aura-remove hooks and the channel at the aura-apply hook, the buff's
    // apply and the channel's each a body of its own, the same in the game's table. The aurastate and the missiles
    // hold no row.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<AuraApplyHook>(registry, ARCANE_MISSILES_BUFF_IDS);
    CheckRowsInTheGame<AuraRemoveHook>(registry, ARCANE_MISSILES_BUFF_IDS);
    CheckRowsInTheGame<AuraApplyHook>(registry, ARCANE_MISSILES_IDS);
    CHECK(registry.Find<AuraApplyHook>(79683) != registry.Find<AuraApplyHook>(5143));
    CHECK(registry.Find<AuraRemoveHook>(5143) == NULL);
    for (uint32 spellId : { 79808u, 7268u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<AuraApplyHook>(spellId) == NULL);
        CHECK(SpellHandlerRegistry::Game().Find<AuraRemoveHook>(spellId) == NULL);
    }

    // The buff's hooks leave a mage alone when he holds both or neither, whatever the removal's mode, and let the
    // holder's boosts run. A mage who holds the buff without the aurastate goes on to its cast, which the test's
    // spell store lacks, so nothing is cast.
    BareCreature mage;
    SpellRowStorage buffRow;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    AuraRemoveMode const modes[] =
    {
        AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DEATH,
        AURA_REMOVE_BY_STACK,
    };
    for (AuraRemoveMode mode : modes)
    {
        AuraRemoveContext neither(mage, &mage, SpellRow(buffRow, 79683), AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(79683, neither).IsContinue());
    }
    CHECK(!mage.Auras().HasAura(79808));
    HolderStorage buffStorage;
    HolderStorage aurastateStorage;
    mage.HoldAura(79683, EmptyHolder(buffStorage));
    CHECK(sSpellStore.LookupEntry(79808) == NULL);
    AuraApplyContext withoutAurastate(mage, &mage, SpellRow(buffRow, 79683), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(79683, withoutAurastate).IsContinue());
    CHECK(!mage.Auras().HasAura(79808));
    mage.HoldAura(79808, EmptyHolder(aurastateStorage));
    AuraApplyContext both(mage, &mage, SpellRow(buffRow, 79683), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(79683, both).IsContinue());
    for (AuraRemoveMode mode : modes)
    {
        AuraRemoveContext stillHeld(mage, &mage, SpellRow(buffRow, 79683), AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(79683, stillHeld).IsContinue());
    }
    CHECK(mage.Auras().HasAura(79683));
    CHECK(mage.Auras().HasAura(79808));

    // The channel's script acts only for its holder on the mage himself: its holder on the target, or one whose caster
    // cannot be found, takes nothing off the unit it is on.
    BareCreature target;
    HolderStorage targetBuffStorage;
    target.HoldAura(79683, EmptyHolder(targetBuffStorage));
    SpellRowStorage channelRow;
    AuraApplyContext onTarget(target, &mage, SpellRow(channelRow, 5143), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(5143, onTarget).IsContinue());
    AuraApplyContext noCaster(target, NULL, SpellRow(channelRow, 5143), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(5143, noCaster).IsContinue());
    CHECK(target.Auras().HasAura(79683));
}

TEST(MageScripts_ArcaneMissilesAimAtTheUnitTheChannelStartedOn)
{
    // The missiles' implicit target 77 is his channel object while Arcane Missiles (5143) is his channel, whatever his
    // target; a channel object of another channel, one that is no unit, or none, with no channel of 5143 cast, is none.
    const ObjectGuid camelA(HIGHGUID_UNIT, uint32(50249), uint32(1));
    const ObjectGuid camelB(HIGHGUID_UNIT, uint32(50249), uint32(2));
    const ObjectGuid bobber(HIGHGUID_GAMEOBJECT, uint32(35591), uint32(3));
    BareCreature mage;
    mage.SetTargetGuid(camelA);
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, 5143).IsEmpty());

    mage.SetUInt32Value(UNIT_CHANNEL_SPELL, 5143);
    mage.SetChannelObjectGuid(camelA);
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, 5143) == camelA);
    mage.SetTargetGuid(camelB);
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, 5143) == camelA);
    mage.SetTargetGuid(ObjectGuid());
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, 5143) == camelA);
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, 47758).IsEmpty());

    mage.SetTargetGuid(camelB);
    mage.SetChannelObjectGuid(bobber);
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, 5143).IsEmpty());
    mage.SetChannelObjectGuid(ObjectGuid());
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, 5143).IsEmpty());
}

TEST(MageScripts_AChannelWithNoChannelObjectAimsAtItsOwnUnitTarget)
{
    // With his channel object empty, as the server leaves it for some channels at him and an enemy, the target is the
    // unit target of the channel he is casting when its id is the one asked for: the Camel it was cast at, or himself
    // for a channel at himself. A channel with no unit target, another spell's id, and no channel at all give none; a
    // unit in his channel object for that channel answers first.
    std::unique_ptr<Spell> channel;
    NamedCreature mage(1);
    NamedCreature camel(2);
    CHECK(!camel.GetObjectGuid().IsEmpty());
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, ROW_OWN_TARGET_CHANNEL).IsEmpty());

    channel.reset(new Spell(&mage, OwnTargetChannelRow(), false));
    mage.Casting().SetCurrentCastedSpell(channel.get());
    CHECK(mage.Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL) == channel.get());
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, ROW_OWN_TARGET_CHANNEL).IsEmpty());

    channel->m_targets.setUnitTarget(&camel);
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, ROW_OWN_TARGET_CHANNEL) == camel.GetObjectGuid());
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, 5143).IsEmpty());

    channel->m_targets.setUnitTarget(&mage);
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, ROW_OWN_TARGET_CHANNEL) == mage.GetObjectGuid());

    mage.SetUInt32Value(UNIT_CHANNEL_SPELL, ROW_OWN_TARGET_CHANNEL);
    mage.SetChannelObjectGuid(camel.GetObjectGuid());
    CHECK(SingleEnemyTargetAura::ChannelTargetOf(mage, ROW_OWN_TARGET_CHANNEL) == camel.GetObjectGuid());
}

TEST(MageScripts_ArcaneMissilesBuffAndItsAurastateStackWithEachOther)
{
    // The two share icon 1952 and hold no spell modifier effect, so the generic same-icon rule would have a new holder
    // of either remove the other's from the mage. They are exempt from it, both ways.
    s_optionsArcaneMissilesAuras.SpellClassMask = ClassFamilyMask(0, 0);
    s_optionsArcaneMissilesAuras.SpellClassSet = SPELLFAMILY_MAGE;
    sSpellClassOptionsStore.SetEntry(kOptionsArcaneMissilesAuras, &s_optionsArcaneMissilesAuras);
    StoreIcon1952Spell(s_arcaneMissilesBuff, 79683);
    StoreIcon1952Spell(s_arcaneMissilesAurastate, 79808);
    StoreIcon1952Spell(s_otherIcon1952Spell, kOtherIcon1952Spell);
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(79683, 79808));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(79808, 79683));

    // The rule itself stands for another aura of the icon.
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(79808, kOtherIcon1952Spell));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherIcon1952Spell, 79683));

    sSpellStore.SetEntry(79683, NULL);
    sSpellStore.SetEntry(79808, NULL);
    sSpellStore.SetEntry(kOtherIcon1952Spell, NULL);
    CHECK(sSpellStore.LookupEntry(79808) == NULL);
}
