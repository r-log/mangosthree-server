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

/// Tests of the leaves of the warlock's seed of corruption (affliction/SeedOfCorruption.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "support/SpellHandlerGolden.h"
#include "entities/player/PlayerRegistry.h"
#include "session/WorldSession.h"
#include "ai/CreatureAI.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "spells/classes/warlock/affliction/SeedOfCorruption.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <string>
#include <utility>

using namespace WarlockTests;

namespace
{
    uint32 const SEED_DETONATION = 27285;

    uint32 const SOULBURN_SEED = 86664;

    uint32 const SOULBURN_MARK = 93313;

    uint32 const SOUL_SHARD = 87388;

    // The two auras the tests hold, with only their ids in the spell store.
    uint32 const STORED[] = { SOULBURN, SOULBURN_MARK };

    ServerSpell s_rows[2];

    // Puts the two spells into the spell store.
    void StoreSeedRows()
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

TEST(WarlockSoulburnSeed_TheFileHoldsItsNineRowsInTheGame)
{
    // The cast-start, aura-remove and on-proc rows of 27243 and the on-proc row of each of the six creatures' Seeds; no
    // default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterSeedOfCorruption(registry), uint32(9));
    CHECK_EQ(registry.Count(), std::size_t(9));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CastStartHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(7));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CastStartHook>(SEED_OF_CORRUPTION) != NULL);
    CHECK(game.Find<CastStartHook>(SEED_OF_CORRUPTION) == registry.Find<CastStartHook>(SEED_OF_CORRUPTION));
    CHECK(registry.Find<AuraRemoveHook>(SEED_OF_CORRUPTION) != NULL);
    CHECK(game.Find<AuraRemoveHook>(SEED_OF_CORRUPTION) == registry.Find<AuraRemoveHook>(SEED_OF_CORRUPTION));

    // The three keys of the Seed are lines of the golden.
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CastStartHook::Key), SEED_OF_CORRUPTION)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), SEED_OF_CORRUPTION)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), SEED_OF_CORRUPTION)));
    CHECK(registry.Find<OnProcHook>(SEED_OF_CORRUPTION) != NULL);
    CHECK(game.Find<OnProcHook>(SEED_OF_CORRUPTION) == registry.Find<OnProcHook>(SEED_OF_CORRUPTION));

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

    // The legacy warlock dummy proc site is gone (WL28): 63108 holds no on-proc row either.
    CHECK(game.Find<OnProcHook>(63108) == NULL);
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
    // The detonation's own removal (UnitAuras::HandleDummyAuraProc removes that caster's Seed by AURA_REMOVE_BY_DAMAGE before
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
    StoreSeedRows();
    {
        BareCreature warlock;
        Hold(SOULBURN, warlock);

        // A creature knows 86664 as it knows any spell it was not given: no. The row leaves Soulburn on him and casts no
        // mark.
        SpellRowStorage row;
        CastStartContext ctx(warlock, SpellRow(row, SEED_OF_CORRUPTION), NULL, 2000);
        CHECK(!warlock.HasSpell(SOULBURN_SEED));
        CHECK(SpellHandlerRegistry::Game().Dispatch<CastStartHook>(SEED_OF_CORRUPTION, ctx).IsContinue());
        CHECK(warlock.Auras().HasAura(SOULBURN));
        CHECK(!warlock.Auras().HasAura(SOULBURN_MARK));

        warlock.Auras().RemoveAurasDueToSpell(SOULBURN);
    }
    ForgetRows();
}

TEST(WarlockSoulburnSeed_ASeedThatLeavesAnyOtherWayThanTheDetonationLeavesTheMarkOnItsCaster)
{
    StoreSeedRows();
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
            CHECK(warlock.Auras().HasAura(SOULBURN_MARK));
        }

        // A detonation's removal whose caster cannot be found pays nobody, and the mark stays on the warlock.
        SeedLeaves(owner, NULL, AURA_REMOVE_BY_DAMAGE);
        CHECK(warlock.Auras().HasAura(SOULBURN_MARK));

        // A detonation's removal of a Seed whose caster holds no mark: nothing is cast and nothing is taken.
        warlock.Auras().RemoveAurasDueToSpell(SOULBURN_MARK);
        SeedLeaves(owner, &warlock, AURA_REMOVE_BY_DAMAGE);
        CHECK(!warlock.Auras().HasAura(SOULBURN_MARK));
        CHECK(owner.Auras().GetSpellAuraHolderMap().empty());
        CHECK(warlock.Auras().GetSpellAuraHolderMap().empty());
    }
    ForgetRows();
}

TEST(WarlockSoulburnSeed_TheDeadCasesAreGoneFromTheSourceAndTheSearchIsOneBody)
{
    // The branch of the trigger-spell proc that cast the Improved Drain Soul mana (18371) is gone; so is the Siphon Life
    // dummy proc, with the glyph aura (56216) it read and its row.
    std::string const proc = GameFile("entities/unit", "UnitAuraProcs.cpp");
    CHECK(!proc.empty());
    CHECK(proc.find("18371") == std::string::npos);
    CHECK(proc.find("Improved Drain Soul") == std::string::npos);
    std::string const handlers = GameFile("spells/handlers", "UnitAuraProcHandlerHandlers.cpp");
    CHECK(!handlers.empty());
    CHECK(handlers.find("56216") == std::string::npos);
    CHECK(handlers.find("63108") == std::string::npos);
    CHECK(handlers.find("DummyAuraProcWarlock63108") == std::string::npos);

    // The Seed's detonation case has left the proc handler with the warlock's case (WL28): the Seed's own on-proc row takes
    // the Seed off its unit with the damage's mode (AuraHandle::Remove passes it to UnitAuras::RemoveSpellAuraHolder;
    // RemoveAurasByCasterSpell drops the mode it is given), so the removal row sees AURA_REMOVE_BY_DAMAGE, and then casts
    // the detonation: the removal row's refund and Corruptions come before the engine casts the damage.
    CHECK(proc.find("27285") == std::string::npos);
    std::string const seed = GameFile("spells/classes/warlock/affliction", "SeedOfCorruption.cpp");
    CHECK(!seed.empty());
    std::size_t const removed = seed.find("ctx.aura.Remove(AURA_REMOVE_BY_DAMAGE);");
    CHECK(removed != std::string::npos);
    CHECK(seed.find("seedCaster->CastSpell(&ctx.caster, SEED_DETONATION,", removed) != std::string::npos);

    // The file does not name the client's second detonation row (87385).
    CHECK(seed.find("87385") == std::string::npos);

    // One area search, written once and called by the after-hit, the aura-remove and the select-targets contexts.
    std::string const hooks = GameFile("spells", "SpellScriptHooks.cpp");
    CHECK(!hooks.empty());
    CHECK_EQ(Count(hooks, "UnitListSearcher<"), std::size_t(1));
    CHECK_EQ(Count(hooks, "FillEnemiesAround("), std::size_t(4));
    CHECK_EQ(Count(hooks, "Context::EnemiesAround("), std::size_t(3));
}
