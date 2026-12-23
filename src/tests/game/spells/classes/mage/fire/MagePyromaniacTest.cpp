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

/// Tests of the mage's Pyromaniac, the script of spells/classes/mage/fire/Pyromaniac.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/fire/Pyromaniac.h"
#include "spells/classes/mage/fire/FireShared.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"

#include <cstddef>

using namespace MageTests;

namespace
{
    // Pyromaniac's two ranks (34293, 34295) as the client's data holds them: effect 0 a dummy aura on the caster of 5
    // and 10, the haste each rank gives. Put into the spell and effect stores once for the rest of the run; no other
    // test reads them.
    void AddPyromaniacRanks()
    {
        static ServerSpell ranks[2];
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        uint32 const ids[2] = { 34293, 34295 };
        int32 const haste[2] = { 5, 10 };
        for (std::size_t i = 0; i < 2; ++i)
        {
            ranks[i].Entry().ID = ids[i];
            ranks[i].effect.SpellID = ids[i];
            ranks[i].effect.EffectIndex = EFFECT_INDEX_0;
            ranks[i].effect.Effect = SPELL_EFFECT_APPLY_AURA;
            ranks[i].effect.EffectAura = SPELL_AURA_DUMMY;
            ranks[i].effect.EffectBasePoints = haste[i];
            ranks[i].effect.ImplicitTarget_0 = TARGET_SELF;
            sSpellStore.SetEntry(ids[i], &ranks[i].Entry());
            AddSpellEffectEntry(&ranks[i].effect);
        }
    }
}

TEST(MageScripts_PyromaniacCountsTheMagesFireDamageOverTime)
{
    // The holders of the talent's text, "Fire damage over time from your spells": Flamestrike's ground effect,
    // Pyroblast, Ignite, Living Bomb, Frostfire Bolt, Combustion, the free Flamestrike's ground effect and Pyroblast!.
    for (uint32 spellId : PYROMANIAC_DOT_IDS)
    {
        CHECK(Mage::PyromaniacCounts(spellId));
    }

    // Direct hits and the haste itself count for nothing: Fireball, Fire Blast, Combustion's own cast, Living Bomb's
    // explosion, Flame Orb's hit, Fire Power's explosion and Pyromaniac's haste.
    for (uint32 spellId : { 133u, 2136u, 11129u, 44461u, 82739u, 83619u, 83582u })
    {
        CHECK(!Mage::PyromaniacCounts(spellId));
    }
}

TEST(MageScripts_PyromaniacCountsAFrostfireBoltOnlyWhileItDealsDamageOverTime)
{
    // Frostfire Bolt's holder makes its enemy burn with its periodic damage (the glyphed bolt) and not without it (the
    // unglyphed bolt, which only slows).
    CHECK(Mage::PyromaniacBurns(44614, true));
    CHECK(!Mage::PyromaniacBurns(44614, false));

    // Every other DoT the talent counts makes its enemy burn whatever the flag, and a spell it does not count never.
    for (uint32 spellId : PYROMANIAC_DOT_IDS)
    {
        if (spellId != 44614)
        {
            CHECK(Mage::PyromaniacBurns(spellId, true));
            CHECK(Mage::PyromaniacBurns(spellId, false));
        }
    }
    for (uint32 spellId : { 133u, 2136u, 44461u, 83582u })
    {
        CHECK(!Mage::PyromaniacBurns(spellId, true));
        CHECK(!Mage::PyromaniacBurns(spellId, false));
    }
}

TEST(MageScripts_PyromaniacsHasteIsUpFromThreeBurningEnemies)
{
    for (uint32 targets : { 0u, 1u, 2u })
    {
        CHECK(!Mage::PyromaniacActive(targets));
    }
    for (uint32 targets : { 3u, 4u, 9u })
    {
        CHECK(Mage::PyromaniacActive(targets));
    }
}

TEST(MageScripts_PyromaniacsHasteIsTheRanksEffectValue)
{
    // Rank 1 gives its effect 0 value of 5, rank 2 its 10; the haste spell (83582) and no spell are no rank.
    AddPyromaniacRanks();
    CHECK_EQ(Mage::PyromaniacHaste(34293), int32(5));
    CHECK_EQ(Mage::PyromaniacHaste(34295), int32(10));
    CHECK_EQ(Mage::PyromaniacHaste(83582), int32(0));
    CHECK_EQ(Mage::PyromaniacHaste(0), int32(0));
}

TEST(MageScripts_PyromaniacFindsNoBurningEnemyForAMageNoEnemyHates)
{
    // No unit's threat list holds a bare creature, so its walk finds no enemy.
    BareCreature mage;
    CHECK_EQ(Mage::PyromaniacTargets(mage), uint32(0));
}

TEST(MageScripts_PyromaniacRunsOnTheAuraApplyAndRemoveHooks)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // At the remove hook the eight DoTs share one body; at the apply hook the seven but Frostfire Bolt share it, and
    // Frostfire Bolt's apply is a row of its own, whose body takes one effect off the holder and then counts as theirs
    // does. The two ranks share one body at each hook. The same in the game's table.
    SpellHandler<AuraApplyHook>::Function const dotApply = registry.Find<AuraApplyHook>(PYROMANIAC_DOT_IDS[0]);
    SpellHandler<AuraRemoveHook>::Function const dotRemove = registry.Find<AuraRemoveHook>(PYROMANIAC_DOT_IDS[0]);
    SpellHandler<AuraApplyHook>::Function const frostfireApply = registry.Find<AuraApplyHook>(44614);
    SpellHandler<AuraApplyHook>::Function const talentApply = registry.Find<AuraApplyHook>(PYROMANIAC_IDS[0]);
    SpellHandler<AuraRemoveHook>::Function const talentRemove = registry.Find<AuraRemoveHook>(PYROMANIAC_IDS[0]);
    CHECK(dotApply != NULL);
    CHECK(dotRemove != NULL);
    CHECK(frostfireApply != NULL);
    CHECK(talentApply != NULL);
    CHECK(talentRemove != NULL);
    CHECK(talentApply != dotApply);
    CHECK(talentApply != frostfireApply);
    CHECK(frostfireApply != dotApply);
    CHECK(talentRemove != dotRemove);
    for (uint32 spellId : PYROMANIAC_DOT_IDS)
    {
        CHECK(registry.Find<AuraApplyHook>(spellId) == (spellId == 44614 ? frostfireApply : dotApply));
        CHECK(registry.Find<AuraRemoveHook>(spellId) == dotRemove);
        CHECK(game.Find<AuraApplyHook>(spellId) == registry.Find<AuraApplyHook>(spellId));
        CHECK(game.Find<AuraRemoveHook>(spellId) == dotRemove);
    }
    for (uint32 spellId : PYROMANIAC_IDS)
    {
        CHECK(registry.Find<AuraApplyHook>(spellId) == talentApply);
        CHECK(registry.Find<AuraRemoveHook>(spellId) == talentRemove);
        CHECK(game.Find<AuraApplyHook>(spellId) == talentApply);
        CHECK(game.Find<AuraRemoveHook>(spellId) == talentRemove);
    }
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key),
             sizeof(PYROMANIAC_DOT_IDS) / sizeof(uint32) + sizeof(PYROMANIAC_IDS) / sizeof(uint32) +
             sizeof(ARCANE_MISSILES_BUFF_IDS) / sizeof(uint32) + sizeof(ARCANE_MISSILES_IDS) / sizeof(uint32) +
             sizeof(INVISIBILITY_IDS) / sizeof(uint32) +
             sizeof(ICE_BARRIER_IDS) / sizeof(uint32) + sizeof(POLYMORPH_IDS) / sizeof(uint32));
    CHECK_EQ(game.CountAt(AuraApplyHook::Key), SpellHandlerGolden::RowsWithClassScripts(registry, AuraApplyHook::Key));

    // The DoTs' bodies count only for a caster they may touch: an apply with no caster or a caster that is no player,
    // the call before the add, and a removal by re-application or with no caster, change nothing and let the holder's
    // boosts run.
    BareCreature target;
    BareCreature caster;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    AuraRemoveMode const modes[] =
    {
        AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_EXPIRE,
        AURA_REMOVE_BY_TARGET_LIMIT,
    };
    for (uint32 spellId : PYROMANIAC_DOT_IDS)
    {
        AuraApplyContext noCaster(target, NULL, SpellRow(row, spellId), AuraHandle(holder), true);
        CHECK(registry.Dispatch<AuraApplyHook>(spellId, noCaster).IsContinue());
        AuraApplyContext creatureCaster(target, &caster, SpellRow(row, spellId), AuraHandle(holder), true);
        CHECK(registry.Dispatch<AuraApplyHook>(spellId, creatureCaster).IsContinue());
        AuraApplyContext beforeAdd(target, &caster, SpellRow(row, spellId), AuraHandle(holder), false);
        CHECK(registry.Dispatch<AuraApplyHook>(spellId, beforeAdd).IsContinue());
        AuraRemoveContext refreshed(target, &caster, SpellRow(row, spellId), AuraHandle(holder), AURA_REMOVE_BY_STACK);
        CHECK(registry.Dispatch<AuraRemoveHook>(spellId, refreshed).IsContinue());
        for (AuraRemoveMode mode : modes)
        {
            AuraRemoveContext removed(target, NULL, SpellRow(row, spellId), AuraHandle(holder), mode);
            CHECK(registry.Dispatch<AuraRemoveHook>(spellId, removed).IsContinue());
        }
    }

    // The talent's bodies take the haste off the mage, which holds none here, at the add and not before it, and let
    // the holder's boosts run.
    BareCreature mage;
    for (uint32 spellId : PYROMANIAC_IDS)
    {
        AuraApplyContext learned(mage, &mage, SpellRow(row, spellId), AuraHandle(holder), true);
        CHECK(registry.Dispatch<AuraApplyHook>(spellId, learned).IsContinue());
        AuraApplyContext beforeAdd(mage, &mage, SpellRow(row, spellId), AuraHandle(holder), false);
        CHECK(registry.Dispatch<AuraApplyHook>(spellId, beforeAdd).IsContinue());
        AuraRemoveContext unlearned(mage, &mage, SpellRow(row, spellId), AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
        CHECK(registry.Dispatch<AuraRemoveHook>(spellId, unlearned).IsContinue());
        CHECK(!mage.Auras().HasAura(83582));
    }
}
