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

/// Tests of the leaves of the warlock's drain soul (affliction/DrainSoul.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "entities/player/PlayerRegistry.h"
#include "session/WorldSession.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/classes/warlock/affliction/DrainSoul.h"
#include "spells/classes/warlock/destruction/Shadowburn.h"
#include "ai/CreatureAI.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "combat/GrayLevel.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

namespace
{
    uint32 const EXECUTE_ROW = 3000022;

    // The aura-remove row of `spellId` for a holder `caster` cast on `target`, leaving by `mode`.
    SpellHandlerOutcome<void> Removed(SpellHandlerRegistry const& registry, uint32 spellId, BareCreature& target,
                                      Unit* caster, AuraRemoveMode mode)
    {
        HolderStorage storage;
        SpellRowStorage row;
        AuraRemoveContext ctx(target, caster, SpellRow(row, spellId), AuraHandle(EmptyHolder(storage)), mode);
        return registry.Dispatch<AuraRemoveHook>(spellId, ctx);
    }
}

TEST(WarlockDots_DrainSoulDoublesEachTickAtOrBelowTheThirdEffectsPercentOfTheVictimsHealth)
{
    // 25 percent of the victim's health and under: twice; over it: once. The compare is exact: 2500 of 10000 doubles,
    // 2501 does not.
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(25, 100, 25), uint32(2));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(26, 100, 25), uint32(1));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(24, 100, 25), uint32(2));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(0, 100, 25), uint32(2));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(100, 100, 25), uint32(1));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(2500, 10000, 25), uint32(2));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(2501, 10000, 25), uint32(1));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(2599, 10000, 25), uint32(1));

    // A victim with no maximum health, or a percent below 0, is left as it is.
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(0, 0, 25), uint32(1));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(10, 100, -1), uint32(1));

    // The tick: the amount times the factor, held to the largest uint32.
    CHECK_EQ(Warlock::DrainSoulTick(1001, 25, 100, 25), uint32(2002));
    CHECK_EQ(Warlock::DrainSoulTick(1001, 26, 100, 25), uint32(1001));
    CHECK_EQ(Warlock::DrainSoulTick(0xFFFFFFFFu, 0, 100, 25), 0xFFFFFFFFu);
    CHECK_EQ(Warlock::DrainSoulTick(1001, 0, 0, 25), uint32(1001));

    // The row on a bare victim, whose spell's third effect holds the 25: a tick at 26 stays whole, and on the same
    // holder, once the victim has fallen to 25, the next tick doubles; a dummy tick and another effect's tick stay.
    static SpellEffectEntry third;
    StoreEffectWithoutKind(third, EXECUTE_ROW, EFFECT_INDEX_2, 25);
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, EXECUTE_ROW);
    BareCreature victim;
    victim.SetMaxHealth(100);
    HolderStorage holderStorage;
    AuraHandle const holder(EmptyHolder(holderStorage));

    victim.SetHealth(26);
    uint32 before = 1001;
    PeriodicTickContext atHigh(victim, NULL, row, EFFECT_INDEX_0, holder, before, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, atHigh).IsContinue());
    CHECK_EQ(before, uint32(1001));

    victim.SetHealth(25);
    uint32 after = 1001;
    PeriodicTickContext atLow(victim, NULL, row, EFFECT_INDEX_0, holder, after, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, atLow).IsContinue());
    CHECK_EQ(after, uint32(2002));

    uint32 dummyTick = 1001;
    PeriodicTickContext dummy(victim, NULL, row, EFFECT_INDEX_0, holder, dummyTick, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, dummy).IsContinue());
    CHECK_EQ(dummyTick, uint32(1001));

    uint32 otherEffect = 1001;
    PeriodicTickContext other(victim, NULL, row, EFFECT_INDEX_1, holder, otherEffect, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, other).IsContinue());
    CHECK_EQ(otherEffect, uint32(1001));
}

TEST(WarlockRefreshes_DrainSoulsTickRowKeepsItsDoublingAndCastsNothingForAWarlockWithNeitherTalent)
{
    // The periodic-tick row of 1120 on bare creatures: a victim at 20% of its health takes double (the percent is the
    // third effect, 25), one at 30% does not, a dummy tick and another effect deal nothing and change nothing. The
    // warlock holds neither talent, so no chance rolls and no refresh is cast (a cast needs a world).
    StoreRefreshTalents();
    SpellRowStorage row;
    SpellEntry const& spell = SpellRow(row, DRAIN_SOUL);
    CHECK_EQ(spell.CalculateSimpleValue(EFFECT_INDEX_2), int32(25));
    HolderStorage storage;
    BareCreature warlock;
    BareCreature victim;
    victim.SetMaxHealth(1000);

    victim.SetHealth(200);
    uint32 amount = 1000;
    PeriodicTickContext low(victim, &warlock, spell, EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, low).IsContinue());
    CHECK_EQ(amount, uint32(2000));

    victim.SetHealth(300);
    amount = 1000;
    PeriodicTickContext high(victim, &warlock, spell, EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, high).IsContinue());
    CHECK_EQ(amount, uint32(1000));

    // No caster found: the doubling is the engine's own step and nothing else runs.
    victim.SetHealth(200);
    amount = 1000;
    PeriodicTickContext lost(victim, NULL, spell, EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, lost).IsContinue());
    CHECK_EQ(amount, uint32(2000));

    // A dummy tick and the channel's other effects: untouched.
    amount = 1000;
    PeriodicTickContext dummy(victim, &warlock, spell, EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)), amount, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, dummy).IsContinue());
    CHECK_EQ(amount, uint32(1000));
    PeriodicTickContext other(victim, &warlock, spell, EFFECT_INDEX_1, AuraHandle(EmptyHolder(storage)), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, other).IsContinue());
    CHECK_EQ(amount, uint32(1000));
}

TEST(WarlockShards_TheGrayLevelIsTheEnginesAndAKillYieldsAboveIt)
{
    // The engine's gray level (MaNGOS::XP::GetGrayLevel): 0 to level 5, then level - 5 - level / 10 to 39,
    // level - 1 - level / 5 to 59, level - 9 above.
    struct Gray { uint32 level; uint32 gray; };
    Gray const grays[] =
    {
        { 1, 0 }, { 5, 0 }, { 6, 1 }, { 10, 4 }, { 39, 31 }, { 40, 31 }, { 59, 47 }, { 60, 51 }, { 70, 61 },
        { 80, 71 }, { 85, 76 },
    };
    for (Gray const& entry : grays)
    {
        CHECK_EQ(MaNGOS::XP::GetGrayLevel(entry.level), entry.gray);
    }

    // A level 85 warlock gets nothing for a level 76 unit and something for a level 77 one; a unit that grants no
    // experience (a totem, a pet, a creature flagged so) is nothing at any level.
    CHECK(!MaNGOS::XP::YieldsExperienceOrHonor(85, 76, true));
    CHECK(MaNGOS::XP::YieldsExperienceOrHonor(85, 77, true));
    CHECK(MaNGOS::XP::YieldsExperienceOrHonor(85, 85, true));
    CHECK(MaNGOS::XP::YieldsExperienceOrHonor(85, 90, true));
    CHECK(!MaNGOS::XP::YieldsExperienceOrHonor(85, 85, false));
    CHECK(!MaNGOS::XP::YieldsExperienceOrHonor(85, 90, false));
    CHECK(!MaNGOS::XP::YieldsExperienceOrHonor(60, 51, true));
    CHECK(MaNGOS::XP::YieldsExperienceOrHonor(60, 52, true));
    CHECK(MaNGOS::XP::YieldsExperienceOrHonor(1, 1, true));
    CHECK(!MaNGOS::XP::YieldsExperienceOrHonor(5, 0, true));
}

TEST(WarlockShards_AKillPaysOnlyWhenTheTargetsDeathTookTheAuraAndAPlayerGetsTheReward)
{
    // Of the eleven modes only the death pays, and then only for a player whose kill yields experience or honor:
    // the other ten pay nothing for any combination.
    for (AuraRemoveMode mode : MODES)
    {
        for (bool player : { false, true })
        {
            for (bool yields : { false, true })
            {
                CHECK(Warlock::KillPays(mode, player, yields) == (mode == AURA_REMOVE_BY_DEATH && player && yields));
            }
        }
    }
    CHECK(Warlock::KillPays(AURA_REMOVE_BY_DEATH, true, true));
    CHECK(!Warlock::KillPays(AURA_REMOVE_BY_EXPIRE, true, true));
    CHECK(!Warlock::KillPays(AURA_REMOVE_BY_DISPEL, true, true));
    CHECK(!Warlock::KillPays(AURA_REMOVE_BY_CANCEL, true, true));
    CHECK(!Warlock::KillPays(AURA_REMOVE_BY_DEATH, false, true));
    CHECK(!Warlock::KillPays(AURA_REMOVE_BY_DEATH, true, false));
}

TEST(WarlockShards_NoRemovalPaysWithoutACasterWhoIsAPlayer)
{
    // The marker of Shadowburn and Drain Soul's holder, in every mode, with no caster found and with a caster who is
    // no player (a bare creature): nothing is cast (a cast needs a world, which these creatures lack), and the row
    // answers Continue so the holder's own boosts run. The target's template is never asked: the row reads the
    // target only once the removal is a death and the caster a player.
    SpellHandlerRegistry registry;
    Warlock::RegisterDrainSoul(registry);
    Warlock::RegisterShadowburn(registry);
    BareCreature target;
    BareCreature creatureCaster;
    for (uint32 spellId : { DRAIN_SOUL, SHADOWBURN_MARKER })
    {
        for (AuraRemoveMode mode : MODES)
        {
            CHECK(Removed(registry, spellId, target, NULL, mode).IsContinue());
            CHECK(Removed(registry, spellId, target, &creatureCaster, mode).IsContinue());
        }
    }
}

TEST(WarlockShards_TheRemovalGateReadsTheModeAndTheCasterBeforeTheTarget)
{
    // Warlock::KillPaysAtRemoval is false for every mode when the caster is not found or is no player, and for every
    // mode but the death when he is a player; the first cases never read the target, whose creature template the
    // bare creature lacks.
    BareCreature target;
    BareCreature creatureCaster;
    HolderStorage storage;
    SpellRowStorage row;
    for (AuraRemoveMode mode : MODES)
    {
        AuraRemoveContext none(target, NULL, SpellRow(row, DRAIN_SOUL), AuraHandle(EmptyHolder(storage)), mode);
        CHECK(!Warlock::KillPaysAtRemoval(none));
        AuraRemoveContext creature(target, &creatureCaster, SpellRow(row, DRAIN_SOUL), AuraHandle(EmptyHolder(storage)),
                                   mode);
        CHECK(!Warlock::KillPaysAtRemoval(creature));
    }
}
