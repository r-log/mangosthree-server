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

/// Tests of the warlock's Soul Shard files: demonology/SoulHarvest.cpp, affliction/DrainSoul.cpp and
/// destruction/Shadowburn.cpp: the rows they register, in the game's table too; the tick of Soul Harvest that gives a
/// shard (every third, three in all); the rule that pays a kill (the aura left by the target's death, the caster a
/// player, experience or honor for the kill) with every removal mode; and the rows run on bare Creatures (update
/// fields allocated; no world, map, template or AI) at every removal that pays nothing, and at the ticks that give no
/// shard. A row that would cast needs a world and a player, which no unit test has: scenarios 1300 and 1301 record the
/// shards, the glyph's mana and the kill gate in play. Drain Soul's tick row is WarlockDotsTest's.

#include "TestHarness.h"
#include "spells/classes/warlock/affliction/DrainSoul.h"
#include "spells/classes/warlock/demonology/SoulHarvest.h"
#include "spells/classes/warlock/destruction/Shadowburn.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "Creature.h"
#include "DBCStructure.h"
#include "combat/Formulas.h"

#include <cstddef>
#include <cstdint>

namespace
{
    uint32 const SOUL_HARVEST = 79268;
    uint32 const SOUL_HARVEST_TWIN = 101976;
    uint32 const SOUL_HARVEST_SHARD = 101977;
    uint32 const DRAIN_SOUL = 1120;
    uint32 const DRAIN_SOUL_SHARDS = 79264;
    uint32 const GLYPH_OF_DRAIN_SOUL = 58070;
    uint32 const GLYPH_OF_DRAIN_SOUL_MANA = 58068;
    uint32 const SHADOWBURN = 17877;
    uint32 const SHADOWBURN_MARKER = 29341;
    uint32 const SOUL_SHARD_ENERGIZE = 95810;

    /// Every way a holder leaves its unit.
    AuraRemoveMode const MODES[] =
    {
        AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL,
        AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_DELETE, AURA_REMOVE_BY_SHIELD_BREAK, AURA_REMOVE_BY_EXPIRE,
        AURA_REMOVE_BY_TRACKING, AURA_REMOVE_BY_TARGET_LIMIT, AURA_REMOVE_BY_DAMAGE,
    };

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the contexts.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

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

TEST(WarlockShards_TheFilesHoldTheirSixRowsInTheGame)
{
    // Soul Harvest's two ids at the periodic-tick hook, Drain Soul and Shadowburn's marker at the aura-remove hook, Drain
    // Soul's periodic-tick row and Shadowburn's own after-hit row (Glyph of Shadowburn's reset); no default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterSoulHarvest(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterDrainSoul(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterShadowburn(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(0));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { SOUL_HARVEST, SOUL_HARVEST_TWIN })
    {
        CHECK(registry.Find<PeriodicTickHook>(spellId) != NULL);
        CHECK(game.Find<PeriodicTickHook>(spellId) == registry.Find<PeriodicTickHook>(spellId));
    }
    // One body for both ids of the channel.
    CHECK(registry.Find<PeriodicTickHook>(SOUL_HARVEST) == registry.Find<PeriodicTickHook>(SOUL_HARVEST_TWIN));
    for (uint32 spellId : { DRAIN_SOUL, SHADOWBURN_MARKER })
    {
        CHECK(registry.Find<AuraRemoveHook>(spellId) != NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(spellId));
    }
    CHECK(registry.Find<PeriodicTickHook>(DRAIN_SOUL) != NULL);
    CHECK(game.Find<PeriodicTickHook>(DRAIN_SOUL) == registry.Find<PeriodicTickHook>(DRAIN_SOUL));

    // The shards' own energizes, the glyph and its mana, and Shadowburn itself hold no row at either hook (Shadowburn's own
    // row is at the after-hit hook).
    for (uint32 spellId : { SOUL_HARVEST_SHARD, DRAIN_SOUL_SHARDS, GLYPH_OF_DRAIN_SOUL, GLYPH_OF_DRAIN_SOUL_MANA,
                            SHADOWBURN, SOUL_SHARD_ENERGIZE })
    {
        CHECK(game.Find<PeriodicTickHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
    }
    // Soul Harvest has no remove row.
    CHECK(game.Find<AuraRemoveHook>(SOUL_HARVEST) == NULL);
    CHECK(game.Find<AuraRemoveHook>(SOUL_HARVEST_TWIN) == NULL);
}

TEST(WarlockShards_SoulHarvestGivesAShardOnTheThirdSixthAndNinthTick)
{
    // Ticks 1 to 10: a shard on 3, 6 and 9, none on the rest; the tenth, which a hasted channel makes, gives none.
    bool const wanted[10] = { false, false, true, false, false, true, false, false, true, false };
    for (int32 tick = 1; tick <= 10; ++tick)
    {
        CHECK(Warlock::SoulHarvestGivesShard(tick) == wanted[tick - 1]);
    }

    // Past the ninth no tick gives one, whatever the haste: the cap of three holds.
    for (int32 tick = 11; tick <= 40; ++tick)
    {
        CHECK(!Warlock::SoulHarvestGivesShard(tick));
    }

    // No tick before the first: the holder's word starts at 0 and the tick counts itself first.
    CHECK(!Warlock::SoulHarvestGivesShard(0));
    CHECK(!Warlock::SoulHarvestGivesShard(-3));
    CHECK(!Warlock::SoulHarvestGivesShard(INT32_MIN));
}

TEST(WarlockShards_ASoulHarvestThatTicksAnyNumberOfTimesGivesThreeShardsAtMost)
{
    // The shards of a channel that ticked n times: one for each of its third, sixth and ninth tick that came.
    uint32 const wanted[21] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 };
    for (int32 ticks = 0; ticks <= 20; ++ticks)
    {
        uint32 shards = 0;
        for (int32 tick = 1; tick <= ticks; ++tick)
        {
            shards += Warlock::SoulHarvestGivesShard(tick) ? 1 : 0;
        }
        CHECK_EQ(shards, wanted[ticks]);
    }
}

TEST(WarlockShards_SoulHarvestsTickRowCountsEffectZeroAndLeavesTheHealthTickAlone)
{
    SpellHandlerRegistry registry;
    Warlock::RegisterSoulHarvest(registry);
    BareCreature warlock;
    BareCreature other;
    HolderStorage storage;
    SpellRowStorage row;
    uint32 amount = 0;

    for (uint32 spellId : { SOUL_HARVEST, SOUL_HARVEST_TWIN })
    {
        // Each tick of effect 0 counts itself in the holder's word and is the script's; the first two give no shard,
        // so nothing is cast. The word is the holder's, so a second holder of the other id starts from 0 again.
        AuraHandle word(EmptyHolder(storage));
        for (int32 tick = 1; tick <= 2; ++tick)
        {
            PeriodicTickContext ctx(warlock, &warlock, SpellRow(row, spellId), EFFECT_INDEX_0, word, amount, true);
            CHECK(registry.Dispatch<PeriodicTickHook>(spellId, ctx).IsReturn());
            CHECK_EQ(word.ScriptWord(EFFECT_INDEX_0), tick);
            CHECK_EQ(word.ScriptWord(EFFECT_INDEX_1), 0);
        }
    }

    // The health tick, effect 1, is the engine's: the row neither counts nor ends it.
    {
        SpellRowStorage healthRow;
        AuraHandle word(EmptyHolder(storage));
        PeriodicTickContext ctx(warlock, &warlock, SpellRow(healthRow, SOUL_HARVEST), EFFECT_INDEX_1, word, amount,
                                false);
        CHECK(registry.Dispatch<PeriodicTickHook>(SOUL_HARVEST, ctx).IsContinue());
        CHECK_EQ(word.ScriptWord(EFFECT_INDEX_0), 0);
        CHECK_EQ(word.ScriptWord(EFFECT_INDEX_1), 0);
    }

    // An aura whose caster is not found counts nothing and gives nothing.
    {
        SpellRowStorage noCasterRow;
        AuraHandle word(EmptyHolder(storage));
        PeriodicTickContext ctx(other, NULL, SpellRow(noCasterRow, SOUL_HARVEST), EFFECT_INDEX_0, word, amount, true);
        CHECK(registry.Dispatch<PeriodicTickHook>(SOUL_HARVEST, ctx).IsContinue());
        CHECK_EQ(word.ScriptWord(EFFECT_INDEX_0), 0);
    }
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
        CHECK_EQ(Warlock::GrayLevelOf(entry.level), entry.gray);
    }

    // A level 85 warlock gets nothing for a level 76 unit and something for a level 77 one; a unit that grants no
    // experience (a totem, a pet, a creature flagged so) is nothing at any level.
    CHECK(!Warlock::YieldsExperienceOrHonor(85, 76, true));
    CHECK(Warlock::YieldsExperienceOrHonor(85, 77, true));
    CHECK(Warlock::YieldsExperienceOrHonor(85, 85, true));
    CHECK(Warlock::YieldsExperienceOrHonor(85, 90, true));
    CHECK(!Warlock::YieldsExperienceOrHonor(85, 85, false));
    CHECK(!Warlock::YieldsExperienceOrHonor(85, 90, false));
    CHECK(!Warlock::YieldsExperienceOrHonor(60, 51, true));
    CHECK(Warlock::YieldsExperienceOrHonor(60, 52, true));
    CHECK(Warlock::YieldsExperienceOrHonor(1, 1, true));
    CHECK(!Warlock::YieldsExperienceOrHonor(5, 0, true));

    // The gray level is the engine's for every level: Player::isHonorOrXPTarget's own table.
    for (uint32 level = 0; level <= 100; ++level)
    {
        CHECK_EQ(Warlock::GrayLevelOf(level), MaNGOS::XP::GetGrayLevel(level));
    }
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
