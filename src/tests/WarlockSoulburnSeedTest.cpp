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

/// Tests of the warlock's Soulburn: Seed of Corruption file, affliction/SeedOfCorruption.cpp, and of the two dead cases
/// that went with it: its two rows of 27243 in the game's table and the golden; the legacy dummy proc row of 63108
/// gone from both; the two leaves (when a Seed spends Soulburn and marks its caster, when the removal of a Seed pays
/// him); the rows run on bare Creatures (update fields allocated; no world, map, template or AI) wherever they cast
/// nothing: a Seed that begins for a warlock who does not know the spell, and every removal but the engine's own
/// detonation, which leave Soulburn and the mark as they were; and the source of the files the dead cases sat in, which
/// no longer names the Improved Drain Soul spell (18371) nor the Siphon Life glyph (56216), and of SpellScriptHooks.cpp,
/// which holds one area search for both of its contexts. What a bare creature cannot show (the mark cast at the Seed's
/// start, the refund and the Corruptions cast at the detonation) is in scenarios 1331 and 1332.
///
/// The client's data, which these tests do not load, is what shows the dead cases dead: the spell 18371 is in no row of
/// Spell.dbc and no effect triggers it; 56216 is in no row either; 63108's first effect is a proc-trigger aura (63106),
/// not a dummy one. The wave's report reads each from the client's data.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/warlock/affliction/SeedOfCorruption.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
    uint32 const SEED_OF_CORRUPTION = 27243;
    uint32 const SEED_DETONATION = 27285;
    uint32 const SOULBURN_SEED = 86664;
    uint32 const SOULBURN = 74434;
    uint32 const SOULBURN_MARK = 93313;
    uint32 const SOUL_SHARD = 87388;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // The holders HoldAura put in the map and the engine did not remove are the test's own, and leave the
            // map first.
            ~BareCreature()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`, as Unit::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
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

    // The two auras the tests hold, with only their ids in the spell store.
    uint32 const STORED[] = { SOULBURN, SOULBURN_MARK };
    ServerSpell s_rows[2];

    // Puts the two spells into the spell store.
    void StoreRows()
    {
        for (uint32 i = 0; i < 2; ++i)
        {
            s_rows[i].Entry().ID = STORED[i];
            sSpellStore.SetEntry(STORED[i], &s_rows[i].Entry());
        }
    }

    // Takes them out of the spell store again.
    void ForgetRows()
    {
        for (uint32 spellId : STORED)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // A holder of `spellId`, from the store, cast by `target` on itself, put in its map.
    void Hold(uint32 spellId, BareCreature& target)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &target, NULL, NULL);
        target.HoldAura(spellId, *holder);
    }

    // The text of a file of src/game, read whole; empty when it cannot be read.
    std::string GameFile(char const* folder, char const* name)
    {
        std::filesystem::path const path = std::filesystem::path(MANGOS_TEST_DATA_DIR) / ".." / ".." / "game" / folder / name;
        std::ifstream file(path.string().c_str(), std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }

    // How many times `needle` stands in `text`.
    std::size_t Count(std::string const& text, char const* needle)
    {
        std::size_t count = 0;
        for (std::size_t at = text.find(needle); at != std::string::npos; at = text.find(needle, at + 1))
        {
            ++count;
        }
        return count;
    }

    // The aura-remove row of Seed of Corruption run for a Seed of `caster`'s (NULL for one whose caster is lost) that
    // leaves `owner` by `mode`.
    void SeedLeaves(BareCreature& owner, Unit* caster, AuraRemoveMode mode)
    {
        SpellRowStorage row;
        HolderStorage storage;
        AuraRemoveContext ctx(owner, caster, SpellRow(row, SEED_OF_CORRUPTION), AuraHandle(EmptyHolder(storage)), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(SEED_OF_CORRUPTION, ctx).IsContinue());
    }
}

TEST(WarlockSoulburnSeed_TheFileHoldsItsTwoRowsInTheGameAndTheLegacyRowOf63108IsGone)
{
    // The cast-start row and the aura-remove row of 27243; no default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterSeedOfCorruption(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CastStartHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CastStartHook>(SEED_OF_CORRUPTION) != NULL);
    CHECK(game.Find<CastStartHook>(SEED_OF_CORRUPTION) == registry.Find<CastStartHook>(SEED_OF_CORRUPTION));
    CHECK(registry.Find<AuraRemoveHook>(SEED_OF_CORRUPTION) != NULL);
    CHECK(game.Find<AuraRemoveHook>(SEED_OF_CORRUPTION) == registry.Find<AuraRemoveHook>(SEED_OF_CORRUPTION));

    // The two keys are lines of the golden.
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CastStartHook::Key), SEED_OF_CORRUPTION)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), SEED_OF_CORRUPTION)));

    // No other hook holds the Seed's ids, and the Seed's own detonation, the refund, the mark and the spell that is
    // known hold no row of the file: the engine casts the first, and the others are only cast or learned.
    for (uint32 spellId : { SEED_DETONATION, SOULBURN_SEED, SOULBURN_MARK, SOUL_SHARD })
    {
        CHECK(game.Find<CastStartHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
        CHECK(game.Find<AfterHitHook>(spellId) == NULL);
        CHECK(game.Find<DummyEffectHook>(spellId) == NULL);
    }
    CHECK(game.Find<AfterHitHook>(SEED_OF_CORRUPTION) == NULL);
    CHECK(game.Find<AfterCastHook>(SEED_OF_CORRUPTION) == NULL);
    CHECK(game.Find<DummyEffectHook>(SEED_OF_CORRUPTION) == NULL);
    CHECK(game.Find<DamageDoneHook>(SEED_OF_CORRUPTION) == NULL);

    // The legacy warlock dummy proc site holds no row of 63108, in the game's table or in the golden; the rows it
    // still holds are the other nine.
    CHECK(game.Find<DummyAuraProcWarlockSite>(63108) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(DummyAuraProcWarlockSite::Key), uint32(63108))));
    for (uint32 spellId : { 18094u, 18095u, 56218u, 30293u, 30295u, 30296u, 37377u, 37381u, 39437u })
    {
        CHECK(game.Find<DummyAuraProcWarlockSite>(spellId) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyAuraProcWarlockSite::Key), spellId)));
    }
}

TEST(WarlockSoulburnSeed_ASeedSpendsSoulburnOnlyForAWarlockWhoKnowsTheSpellAndHoldsIt)
{
    CHECK(Warlock::SoulburnSeedArmed(true, true));
    CHECK(!Warlock::SoulburnSeedArmed(true, false));
    CHECK(!Warlock::SoulburnSeedArmed(false, true));
    CHECK(!Warlock::SoulburnSeedArmed(false, false));
}

TEST(WarlockSoulburnSeed_ADetonationPaysOnlyTheEnginesOwnRemovalOfAWarlockWhoHoldsTheMark)
{
    // The detonation's own removal (Unit::HandleDummyAuraProc removes that caster's Seed by AURA_REMOVE_BY_DAMAGE before
    // it casts the damage), the caster found and holding the mark: it pays.
    CHECK(Warlock::SeedDetonationPays(AURA_REMOVE_BY_DAMAGE, true, true));

    // No mark, or no caster, or both: nothing.
    CHECK(!Warlock::SeedDetonationPays(AURA_REMOVE_BY_DAMAGE, false, true));
    CHECK(!Warlock::SeedDetonationPays(AURA_REMOVE_BY_DAMAGE, true, false));
    CHECK(!Warlock::SeedDetonationPays(AURA_REMOVE_BY_DAMAGE, false, false));

    // Every other way a Seed leaves, whatever the caster holds: a replacement by his next Seed, Soul Swap's inhale (a
    // cancel), a dispel, the target's death, an absorb's break, an expiry, a tracking or target limit, the engine's own
    // removals (a Corruption's replacement of the Seed, an evade); the delete never reaches a removal row.
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEATH,
                                 AURA_REMOVE_BY_DELETE, AURA_REMOVE_BY_SHIELD_BREAK, AURA_REMOVE_BY_EXPIRE,
                                 AURA_REMOVE_BY_TRACKING, AURA_REMOVE_BY_TARGET_LIMIT, AURA_REMOVE_BY_DEFAULT })
    {
        CHECK(!Warlock::SeedDetonationPays(mode, true, true));
        CHECK(!Warlock::SeedDetonationPays(mode, false, true));
        CHECK(!Warlock::SeedDetonationPays(mode, true, false));
    }
}

TEST(WarlockSoulburnSeed_ASeedThatBeginsForAWarlockWhoDoesNotKnowTheSpellUsesNoSoulburn)
{
    StoreRows();
    {
        BareCreature warlock;
        Hold(SOULBURN, warlock);

        // A creature knows 86664 as it knows any spell it was not given: no. The row leaves Soulburn on him and casts no
        // mark.
        SpellRowStorage row;
        CastStartContext ctx(warlock, SpellRow(row, SEED_OF_CORRUPTION), NULL, 2000);
        CHECK(!warlock.HasSpell(SOULBURN_SEED));
        CHECK(SpellHandlerRegistry::Game().Dispatch<CastStartHook>(SEED_OF_CORRUPTION, ctx).IsContinue());
        CHECK(warlock.HasAura(SOULBURN));
        CHECK(!warlock.HasAura(SOULBURN_MARK));

        warlock.RemoveAurasDueToSpell(SOULBURN);
    }
    ForgetRows();
}

TEST(WarlockSoulburnSeed_ASeedThatLeavesAnyOtherWayThanTheDetonationLeavesTheMarkOnItsCaster)
{
    StoreRows();
    {
        BareCreature owner;
        BareCreature warlock;
        Hold(SOULBURN_MARK, warlock);

        // The ways a Seed leaves that are no detonation: the mark stays, and nothing is cast (a bare creature has no
        // world to cast in, so a row that cast would not return).
        for (AuraRemoveMode mode : { AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL,
                                     AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_SHIELD_BREAK, AURA_REMOVE_BY_EXPIRE,
                                     AURA_REMOVE_BY_TRACKING, AURA_REMOVE_BY_TARGET_LIMIT, AURA_REMOVE_BY_DEFAULT })
        {
            SeedLeaves(owner, &warlock, mode);
            CHECK(warlock.HasAura(SOULBURN_MARK));
        }

        // A detonation's removal whose caster cannot be found pays nobody, and the mark stays on the warlock.
        SeedLeaves(owner, NULL, AURA_REMOVE_BY_DAMAGE);
        CHECK(warlock.HasAura(SOULBURN_MARK));

        // A detonation's removal of a Seed whose caster holds no mark: nothing is cast and nothing is taken.
        warlock.RemoveAurasDueToSpell(SOULBURN_MARK);
        SeedLeaves(owner, &warlock, AURA_REMOVE_BY_DAMAGE);
        CHECK(!warlock.HasAura(SOULBURN_MARK));
        CHECK(owner.GetSpellAuraHolderMap().empty());
        CHECK(warlock.GetSpellAuraHolderMap().empty());
    }
    ForgetRows();
}

TEST(WarlockSoulburnSeed_TheDeadCasesAreGoneFromTheSourceAndTheSearchIsOneBody)
{
    // The branch of the trigger-spell proc that cast the Improved Drain Soul mana (18371) is gone; so is the Siphon Life
    // dummy proc, with the glyph aura (56216) it read and its row.
    std::string const proc = GameFile("spells/auras", "UnitAuraProcHandler.cpp");
    CHECK(!proc.empty());
    CHECK(proc.find("18371") == std::string::npos);
    CHECK(proc.find("Improved Drain Soul") == std::string::npos);
    std::string const handlers = GameFile("spells/handlers", "UnitAuraProcHandlerHandlers.cpp");
    CHECK(!handlers.empty());
    CHECK(handlers.find("56216") == std::string::npos);
    CHECK(handlers.find("63108") == std::string::npos);
    CHECK(handlers.find("DummyAuraProcWarlock63108") == std::string::npos);

    // The Seed's detonation case stays in the proc handler: the engine casts the damage after the Seed's removal, which
    // the removal row's refund and Corruptions come before. The removal passes its mode on (RemoveAurasByCasterSpell
    // drops the mode it is given), so the removal row sees the detonation's AURA_REMOVE_BY_DAMAGE.
    CHECK(proc.find("27285") != std::string::npos);
    CHECK(proc.find("RemoveSpellAuraHolder(triggeredByAura->GetHolder(), AURA_REMOVE_BY_DAMAGE);\n\n"
                    "                    // Cast finish spell (triggeredByAura already not exist!)\n"
                    "                    CastSpell(this, 27285, true,") != std::string::npos);

    // The file does not name the client's second detonation row (87385).
    std::string const seed = GameFile("spells/classes/warlock/affliction", "SeedOfCorruption.cpp");
    CHECK(!seed.empty());
    CHECK(seed.find("87385") == std::string::npos);

    // One area search, written once and called by the after-hit and the aura-remove contexts.
    std::string const hooks = GameFile("spells", "SpellScriptHooks.cpp");
    CHECK(!hooks.empty());
    CHECK_EQ(Count(hooks, "UnitListSearcher<"), std::size_t(1));
    CHECK_EQ(Count(hooks, "FillEnemiesAround("), std::size_t(3));
    CHECK_EQ(Count(hooks, "Context::EnemiesAround("), std::size_t(2));
}
