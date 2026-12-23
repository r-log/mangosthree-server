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

/// Tests of the leaves of the warlock's health funnel (demonology/HealthFunnel.cpp).

#include "support/TestHarness.h"
#include "spells/classes/warlock/demonology/DemonSoul.h"
#include "spells/classes/warlock/demonology/HealthFunnel.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/warlock/demonology/SoulLink.h"
#include "spells/SpellCooldownMgr.h"
#include "ai/CreatureAI.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <cstdint>
#include <utility>

using namespace WarlockTests;

namespace
{
    uint32 const FUNNEL_ROW = 94562;

    uint32 const DEMON_COUNTER = 600023;

    // Health Funnel's cost effect (effect 2: 1), put in the effect table once.
    void StoreFunnelEffect()
    {
        static SpellEffectEntry cost;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        StoreEffect(cost, FUNNEL_ROW, EFFECT_INDEX_2, 0, 1);
    }

    uint32 const IMPROVED_HEALTH_FUNNEL_1 = 18703;

    uint32 const IMPROVED_HEALTH_FUNNEL_2 = 18704;

    uint32 const FUNNEL_CUT_1 = 60955;

    uint32 const FUNNEL_CUT_2 = 60956;

    uint32 const SOUL_LINK = 19028;

    // Spells of the tests' own: the row that holds Health Funnel's cost (effect 2: 1), the talent's two ranks and the
    // glyph. The effect table the tests add to is global, so no id is another test file's.
    uint32 const FUNNEL_ROW_DEMON_KEEPERS = 94581;

    uint32 const TALENT_RANK_1 = 94582;

    uint32 const TALENT_RANK_2 = 94583;

    // Health Funnel's cost effect (effect 2: 1), put in the effect table once, as the client's data holds it.
    void StoreFunnelEffectByHand()
    {
        static SpellEffectEntry cost;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        cost = SpellEffectEntry();
        cost.SpellID = FUNNEL_ROW_DEMON_KEEPERS;
        cost.EffectIndex = EFFECT_INDEX_2;
        cost.Effect = 0;
        cost.EffectBasePoints = 1;
        AddSpellEffectEntry(&cost);
    }

    // Two zeroed spells under the ids of the funnel's damage cuts, in the spell store for as long as the object lives, so
    // that a holder of either can be made on a bare unit and taken off it.
    class StoredCuts
    {
        public:
            StoredCuts()
            {
                m_first.Entry().ID = FUNNEL_CUT_1;
                m_second.Entry().ID = FUNNEL_CUT_2;
                sSpellStore.SetEntry(FUNNEL_CUT_1, &m_first.Entry());
                sSpellStore.SetEntry(FUNNEL_CUT_2, &m_second.Entry());
            }

            ~StoredCuts()
            {
                sSpellStore.SetEntry(FUNNEL_CUT_1, NULL);
                sSpellStore.SetEntry(FUNNEL_CUT_2, NULL);
            }

            // A holder of the cut `rank` (1 or 2) on `target`, made through its constructor with no caster, and put in the
            // target's holder map.
            SpellAuraHolder* HeldOn(BareCreature& target, uint32 rank)
            {
                ServerSpell& spell = rank == 1 ? m_first : m_second;
                SpellAuraHolder* holder = new SpellAuraHolder(&spell.Entry(), &target, NULL, NULL, NULL);
                target.HoldAura(rank == 1 ? FUNNEL_CUT_1 : FUNNEL_CUT_2, *holder);
                return holder;
            }

        private:
            ServerSpell m_first;
            ServerSpell m_second;
    };
}

TEST(WarlockControl_HealthFunnelCostsTheThirdEffectsShareOfHisMaxHealthUpToAllHeHas)
{
    // The client's number, 1 of the maximum health: a maximum of 1000 costs 10 a tick.
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 1000, 1, 0), uint32(10));
    CHECK_EQ(Warlock::HealthFunnelCost(500, 100000, 1, 0), uint32(500));
    CHECK_EQ(Warlock::HealthFunnelCost(100000, 100000, 1, 0), uint32(1000));

    // The fraction is cut off: a maximum of 199 costs 1, and one of 99 costs nothing.
    CHECK_EQ(Warlock::HealthFunnelCost(199, 199, 1, 0), uint32(1));
    CHECK_EQ(Warlock::HealthFunnelCost(99, 99, 1, 0), uint32(0));

    // The cost is held to the health he has: a health above the cost pays it whole, and a health at or below it pays
    // all of it (the tick that kills him); a health of 0 pays nothing.
    CHECK_EQ(Warlock::HealthFunnelCost(11, 1000, 1, 0), uint32(10));
    CHECK_EQ(Warlock::HealthFunnelCost(10, 1000, 1, 0), uint32(10));
    CHECK_EQ(Warlock::HealthFunnelCost(6, 1000, 1, 0), uint32(6));
    CHECK_EQ(Warlock::HealthFunnelCost(1, 1000, 1, 0), uint32(1));
    CHECK_EQ(Warlock::HealthFunnelCost(0, 1000, 1, 0), uint32(0));

    // A percent of 0 or less costs nothing, and the largest numbers wrap nowhere: 1 percent of 2^32 - 1 is 42949672.
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 1000, 0, 0), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 1000, -1, 0), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(UINT32_MAX, UINT32_MAX, 1, 0), uint32(42949672));
}

TEST(WarlockControl_HealthFunnelTakesTheCostFromHisHealthWhileHeCanPayIt)
{
    StoreFunnelEffect();
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, FUNNEL_ROW);
    BareCreature warlock;
    warlock.SetMaxHealth(1000);

    // At full health: 10 off his health a tick; again, from 990: 980.
    warlock.SetHealth(1000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, 0), uint32(10));
    CHECK_EQ(warlock.GetHealth(), uint32(990));
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, 0), uint32(10));
    CHECK_EQ(warlock.GetHealth(), uint32(980));

    // A health of 11 pays 10 and is left at 1, still alive. (A health of 10 or less would pay all of it and die
    // through the engine's self-damage path, which needs a world: the live check and the leaf above judge it.)
    warlock.SetHealth(11);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, 0), uint32(10));
    CHECK_EQ(warlock.GetHealth(), uint32(1));
    CHECK(warlock.IsAlive());

    // A percent of 0 pays nothing.
    warlock.SetHealth(1000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 0, 0), uint32(0));
    CHECK_EQ(warlock.GetHealth(), uint32(1000));
}

TEST(WarlockControl_HealthFunnelsTickCostsTheCasterOnTheHealEffectAlone)
{
    StoreFunnelEffect();
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, FUNNEL_ROW);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    warlock.SetMaxHealth(1000);
    warlock.SetHealth(1000);
    BareCreature demon;
    demon.Be(TARGET_ENTRY, DEMON_COUNTER);
    demon.SetMaxHealth(1000);
    demon.SetHealth(500);
    uint32 heal = 60;

    // A tick of the heal effect on the demon, cast by the warlock: 1 percent of his maximum, 10, off his health; the
    // heal amount is the engine's and is left as it was.
    PeriodicTickContext tick(demon, &warlock, funnel, EFFECT_INDEX_0, AuraHandle(holder), heal, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, tick).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(990));
    CHECK_EQ(demon.GetHealth(), uint32(500));
    CHECK_EQ(heal, uint32(60));
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, tick).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(980));

    // Another effect, a dummy tick, an aura with no caster and a tick on the caster himself cost nothing.
    PeriodicTickContext other(demon, &warlock, funnel, EFFECT_INDEX_1, AuraHandle(holder), heal, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, other).IsContinue());
    PeriodicTickContext dummy(demon, &warlock, funnel, EFFECT_INDEX_0, AuraHandle(holder), heal, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, dummy).IsContinue());
    PeriodicTickContext orphan(demon, NULL, funnel, EFFECT_INDEX_0, AuraHandle(holder), heal, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, orphan).IsContinue());
    PeriodicTickContext onSelf(warlock, &warlock, funnel, EFFECT_INDEX_0, AuraHandle(holder), heal, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, onSelf).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(980));

    // A tick he can still pay leaves him alive and lets the heal go on: from 11 health a tick of 10 leaves 1.
    warlock.SetHealth(11);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, tick).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(1));
    CHECK(warlock.IsAlive());
}

TEST(WarlockDemonKeepers_HealthFunnelsCostIsTheThirdEffectsShareCutByImprovedHealthFunnel)
{
    // The client's number, 1 of the maximum health, with no talent, with rank 1 (-10 percent) and with rank 2 (-20): 1000,
    // 900 and 800 of a maximum of 100000.
    CHECK_EQ(Warlock::HealthFunnelCost(100000, 100000, 1, 0), uint32(1000));
    CHECK_EQ(Warlock::HealthFunnelCost(100000, 100000, 1, -10), uint32(900));
    CHECK_EQ(Warlock::HealthFunnelCost(100000, 100000, 1, -20), uint32(800));

    // The fraction is cut off once, after the modifier: a maximum of 199 costs 1 at 80 percent of 1, one of 99 costs 0, and
    // one of 12345 costs 98 (98.76).
    CHECK_EQ(Warlock::HealthFunnelCost(199, 199, 1, -20), uint32(1));
    CHECK_EQ(Warlock::HealthFunnelCost(99, 99, 1, -20), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(12345, 12345, 1, -20), uint32(98));

    // The cost is held to the health he has, and a health equal to the cost is the tick that kills him.
    CHECK_EQ(Warlock::HealthFunnelCost(500, 100000, 1, -20), uint32(500));
    CHECK_EQ(Warlock::HealthFunnelCost(800, 100000, 1, -20), uint32(800));
    CHECK_EQ(Warlock::HealthFunnelCost(801, 100000, 1, -20), uint32(800));
    CHECK_EQ(Warlock::HealthFunnelCost(0, 100000, 1, -20), uint32(0));

    // A percent of 0 or less costs nothing, and so does a modifier that takes the whole cost off or more; a modifier that
    // raises the cost is taken as it stands, and the largest numbers wrap nowhere.
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 100000, 0, -20), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 100000, -1, -20), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 100000, 1, -100), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 100000, 1, -150), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(100000, 100000, 1, 50), uint32(1500));
    CHECK_EQ(Warlock::HealthFunnelCost(UINT32_MAX, UINT32_MAX, 1, 0), uint32(42949672));
    CHECK_EQ(Warlock::HealthFunnelCost(UINT32_MAX, UINT32_MAX, 1, -20), uint32(34359738));
}

TEST(WarlockDemonKeepers_HealthFunnelTakesTheCutCostFromHisHealth)
{
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, FUNNEL_ROW_DEMON_KEEPERS);
    BareCreature warlock;
    warlock.SetMaxHealth(100000);

    // With no talent: 1000 a tick; with rank 2: 800; with rank 1: 900.
    warlock.SetHealth(100000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, 0), uint32(1000));
    CHECK_EQ(warlock.GetHealth(), uint32(99000));
    warlock.SetHealth(100000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, -20), uint32(800));
    CHECK_EQ(warlock.GetHealth(), uint32(99200));
    warlock.SetHealth(100000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, -10), uint32(900));
    CHECK_EQ(warlock.GetHealth(), uint32(99100));

    // A modifier of the whole cost pays nothing.
    warlock.SetHealth(100000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, -100), uint32(0));
    CHECK_EQ(warlock.GetHealth(), uint32(100000));
}

TEST(WarlockDemonKeepers_ImprovedHealthFunnelGivesTheCutOfTheHighestRankHeld)
{
    CHECK_EQ(Warlock::ImprovedHealthFunnelAura(true, false), FUNNEL_CUT_1);
    CHECK_EQ(Warlock::ImprovedHealthFunnelAura(false, true), FUNNEL_CUT_2);
    CHECK_EQ(Warlock::ImprovedHealthFunnelAura(true, true), FUNNEL_CUT_2);
    CHECK_EQ(Warlock::ImprovedHealthFunnelAura(false, false), uint32(0));
}

TEST(WarlockDemonKeepers_TheFilesHoldTheirRowsInTheGameAndTheGoldenHoldsTheirKeys)
{
    // Health Funnel: the periodic-tick, aura-apply and aura-remove rows of 755; Soul Link: the aura-amount row of 25228;
    // Demon Soul: the after-cast row of 77801 and the aura-remove row of 79464. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterHealthFunnel(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterSoulLink(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterDemonSoul(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PeriodicTickHook>(HEALTH_FUNNEL) != NULL);
    CHECK(game.Find<PeriodicTickHook>(HEALTH_FUNNEL) == registry.Find<PeriodicTickHook>(HEALTH_FUNNEL));
    CHECK(registry.Find<AuraApplyHook>(HEALTH_FUNNEL) != NULL);
    CHECK(game.Find<AuraApplyHook>(HEALTH_FUNNEL) == registry.Find<AuraApplyHook>(HEALTH_FUNNEL));
    CHECK(registry.Find<AuraRemoveHook>(HEALTH_FUNNEL) != NULL);
    CHECK(game.Find<AuraRemoveHook>(HEALTH_FUNNEL) == registry.Find<AuraRemoveHook>(HEALTH_FUNNEL));
    CHECK(registry.Find<AuraAmountHook>(SOUL_LINK_AURA) != NULL);
    CHECK(game.Find<AuraAmountHook>(SOUL_LINK_AURA) == registry.Find<AuraAmountHook>(SOUL_LINK_AURA));
    CHECK(registry.Find<AfterCastHook>(DEMON_SOUL) != NULL);
    CHECK(game.Find<AfterCastHook>(DEMON_SOUL) == registry.Find<AfterCastHook>(DEMON_SOUL));
    CHECK(registry.Find<AuraRemoveHook>(VOIDWALKER_POWER) != NULL);
    CHECK(game.Find<AuraRemoveHook>(VOIDWALKER_POWER) == registry.Find<AuraRemoveHook>(VOIDWALKER_POWER));

    // The four keys this change adds, and the two it leaves, are in the golden.
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), HEALTH_FUNNEL)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), HEALTH_FUNNEL)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), SOUL_LINK_AURA)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), VOIDWALKER_POWER)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), HEALTH_FUNNEL)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), DEMON_SOUL)));

    // The talent, the damage cuts, Soul Link's spell, the glyph and the other demons' powers hold none of these rows, and
    // the funnel holds no after-cast row.
    for (uint32 spellId : { IMPROVED_HEALTH_FUNNEL_1, IMPROVED_HEALTH_FUNNEL_2, FUNNEL_CUT_1, FUNNEL_CUT_2, SOUL_LINK,
                            GLYPH_OF_SOUL_LINK, DEMON_SOUL_FELHUNTER })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
        CHECK(game.Find<AuraAmountHook>(spellId) == NULL);
    }
    CHECK(game.Find<AfterCastHook>(HEALTH_FUNNEL) == NULL);
    CHECK(game.Find<AuraAmountHook>(HEALTH_FUNNEL) == NULL);
    CHECK(game.Find<AuraApplyHook>(SOUL_LINK_AURA) == NULL);
    CHECK(game.Find<AuraRemoveHook>(SOUL_LINK_AURA) == NULL);
    CHECK(game.Find<AuraApplyHook>(VOIDWALKER_POWER) == NULL);
}

TEST(WarlockDemonKeepers_HealthFunnelsTickCostsWhatHisImprovedHealthFunnelLeaves)
{
    StoreFunnelEffectByHand();
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, FUNNEL_ROW_DEMON_KEEPERS);
    StandIn rankOne(TALENT_RANK_1, SPELL_AURA_ADD_PCT_MODIFIER, 10, SPELL_AURA_ADD_PCT_MODIFIER, -10);
    StandIn rankTwo(TALENT_RANK_2, SPELL_AURA_ADD_PCT_MODIFIER, 20, SPELL_AURA_ADD_PCT_MODIFIER, -20);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY_DEMON_KEEPERS, WARLOCK_COUNTER_DEMON_KEEPERS);
    warlock.SetMaxHealth(1000);
    BareCreature demon;
    demon.Be(VOIDWALKER_ENTRY, DEMON_COUNTER_DEMON_KEEPERS);
    demon.SetMaxHealth(1000);
    demon.SetHealth(500);
    uint32 heal = 60;

    // No talent: 1 percent of 1000, 10 a tick.
    warlock.SetHealth(1000);
    PeriodicTickContext plain(demon, &warlock, funnel, EFFECT_INDEX_0, AuraHandle(holder), heal, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, plain).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(990));

    // Rank 1 (-10 percent of the cost: 9) as the unit holds it under 18703, whose second effect holds the -10.
    SpellAuraHolder* first = rankOne.HolderOn(warlock);
    warlock.HoldAura(IMPROVED_HEALTH_FUNNEL_1, *first);
    warlock.SetHealth(1000);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, plain).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(991));

    // Rank 2 as well: the highest rank held answers (-20 percent: 8).
    SpellAuraHolder* second = rankTwo.HolderOn(warlock);
    warlock.HoldAura(IMPROVED_HEALTH_FUNNEL_2, *second);
    warlock.SetHealth(1000);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, plain).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(992));
    CHECK_EQ(demon.GetHealth(), uint32(500));
    CHECK_EQ(heal, uint32(60));

    warlock.ForgetAuras();
    delete first;
    delete second;
}

TEST(WarlockDemonKeepers_HealthFunnelsAuraOnTheDemonCastsNothingWhereTheCutIsNotDue)
{
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, HEALTH_FUNNEL);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY_DEMON_KEEPERS, WARLOCK_COUNTER_DEMON_KEEPERS);
    BareCreature demon;
    demon.Be(VOIDWALKER_ENTRY, DEMON_COUNTER_DEMON_KEEPERS);

    // A warlock who holds neither rank, at the call after the holder is added: no cut is cast (a bare unit has no world to
    // cast in, so a cast here would be the test's own end).
    AuraApplyContext plain(demon, &warlock, funnel, AuraHandle(holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(HEALTH_FUNNEL, plain).IsContinue());

    // The call before the holder is added, the warlock's own holder (his target is his caster) and an aura with no caster
    // cast nothing either, the talent held or not.
    StandIn rankTwo(TALENT_RANK_2, SPELL_AURA_ADD_PCT_MODIFIER, 20, SPELL_AURA_ADD_PCT_MODIFIER, -20);
    SpellAuraHolder* talent = rankTwo.HolderOn(warlock);
    warlock.HoldAura(IMPROVED_HEALTH_FUNNEL_2, *talent);
    AuraApplyContext before(demon, &warlock, funnel, AuraHandle(holder), false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(HEALTH_FUNNEL, before).IsContinue());
    AuraApplyContext onWarlock(warlock, &warlock, funnel, AuraHandle(holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(HEALTH_FUNNEL, onWarlock).IsContinue());
    AuraApplyContext orphan(demon, NULL, funnel, AuraHandle(holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(HEALTH_FUNNEL, orphan).IsContinue());

    warlock.ForgetAuras();
    delete talent;
}

TEST(WarlockDemonKeepers_HealthFunnelsAuraLeavingTheDemonTakesBothCutsOffIt)
{
    StoredCuts cuts;
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, HEALTH_FUNNEL);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY_DEMON_KEEPERS, WARLOCK_COUNTER_DEMON_KEEPERS);
    BareCreature demon;
    demon.Be(VOIDWALKER_ENTRY, DEMON_COUNTER_DEMON_KEEPERS);

    // Whatever the mode the funnel's holder on the demon leaves by, the cut of either rank leaves the demon with it.
    AuraRemoveMode const modes[] = { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL,
                                     AURA_REMOVE_BY_DEATH };
    for (AuraRemoveMode mode : modes)
    {
        cuts.HeldOn(demon, 1);
        cuts.HeldOn(demon, 2);
        CHECK(demon.Auras().GetSpellAuraHolder(FUNNEL_CUT_1) != NULL);
        CHECK(demon.Auras().GetSpellAuraHolder(FUNNEL_CUT_2) != NULL);
        AuraRemoveContext ends(demon, &warlock, funnel, AuraHandle(holder), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(HEALTH_FUNNEL, ends).IsContinue());
        CHECK(demon.Auras().GetSpellAuraHolder(FUNNEL_CUT_1) == NULL);
        CHECK(demon.Auras().GetSpellAuraHolder(FUNNEL_CUT_2) == NULL);
    }

    // The same when the caster is not found.
    cuts.HeldOn(demon, 2);
    AuraRemoveContext lost(demon, NULL, funnel, AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(HEALTH_FUNNEL, lost).IsContinue());
    CHECK(demon.Auras().GetSpellAuraHolder(FUNNEL_CUT_2) == NULL);

    // The warlock's own holder (his target is his caster) takes nothing off anyone: a cut held by the unit stays.
    SpellAuraHolder* kept = cuts.HeldOn(warlock, 2);
    AuraRemoveContext own(warlock, &warlock, funnel, AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(HEALTH_FUNNEL, own).IsContinue());
    CHECK(warlock.Auras().GetSpellAuraHolder(FUNNEL_CUT_2) == kept);

    warlock.ForgetAuras();
    delete kept;
}
