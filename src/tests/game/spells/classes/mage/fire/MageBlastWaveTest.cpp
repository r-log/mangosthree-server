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

/// Tests of the mage's Blast Wave, the script of spells/classes/mage/fire/BlastWave.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/fire/BlastWave.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "entities/unit/UnitCasting.h"

#include <cstddef>

using namespace MageTests;

namespace
{
    // The id the after-cast script holds: Blast Wave, which calls the free Flamestrike for Improved Flamestrike.
    uint32 const BLAST_WAVE_IDS[] = { 11113 };

    // Improved Flamestrike's two ranks (84673, 84674) as the client's data holds them: effect 0 a dummy aura on the
    // caster of 50 and 100, the chance each rank gives Blast Wave to call the free Flamestrike. Put into the spell and
    // effect stores once for the rest of the run; no other test reads them. The free Flamestrike (88148) is not put in.
    void AddImprovedFlamestrikeRanks()
    {
        static ServerSpell ranks[2];
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        uint32 const ids[2] = { 84673, 84674 };
        int32 const chance[2] = { 50, 100 };
        for (std::size_t i = 0; i < 2; ++i)
        {
            ranks[i].Entry().ID = ids[i];
            ranks[i].effect.SpellID = ids[i];
            ranks[i].effect.EffectIndex = EFFECT_INDEX_0;
            ranks[i].effect.Effect = SPELL_EFFECT_APPLY_AURA;
            ranks[i].effect.EffectAura = SPELL_AURA_DUMMY;
            ranks[i].effect.EffectBasePoints = chance[i];
            ranks[i].effect.ImplicitTarget_0 = TARGET_SELF;
            sSpellStore.SetEntry(ids[i], &ranks[i].Entry());
            AddSpellEffectEntry(&ranks[i].effect);
        }
    }
}

TEST(MageScripts_ImprovedFlamestrikesChanceIsTheRanksEffectValue)
{
    // Rank 1's effect 0 value is 50 and rank 2's 100, as the client's data holds them; the chance is read from the
    // store. Blast Wave, the free Flamestrike (88148) and no spell are no rank.
    AddImprovedFlamestrikeRanks();
    SpellEntry const* rank1 = sSpellStore.LookupEntry(84673);
    SpellEntry const* rank2 = sSpellStore.LookupEntry(84674);
    CHECK(rank1 != NULL);
    CHECK(rank2 != NULL);
    if (rank1 && rank2)
    {
        CHECK_EQ(rank1->CalculateSimpleValue(EFFECT_INDEX_0), int32(50));
        CHECK_EQ(rank2->CalculateSimpleValue(EFFECT_INDEX_0), int32(100));
    }
    CHECK_EQ(Mage::ImprovedFlamestrikeChance(84673), int32(50));
    CHECK_EQ(Mage::ImprovedFlamestrikeChance(84674), int32(100));
    CHECK_EQ(Mage::ImprovedFlamestrikeChance(11113), int32(0));
    CHECK_EQ(Mage::ImprovedFlamestrikeChance(88148), int32(0));
    CHECK_EQ(Mage::ImprovedFlamestrikeChance(0), int32(0));
}

TEST(MageScripts_BlastWaveRunsOnTheAfterCastHookAndCallsNothingBelowTwoEnemies)
{
    // Blast Wave holds an after-cast row, in the game's table too; the free Flamestrike and the talent's ranks hold
    // none. The mage's other rows at the hook are Replenish Mana's and the Water Elemental's Freeze's.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : BLAST_WAVE_IDS)
    {
        CHECK(registry.Find<AfterCastHook>(spellId) != NULL);
        CHECK(game.Find<AfterCastHook>(spellId) == registry.Find<AfterCastHook>(spellId));
    }
    CHECK_EQ(registry.CountAt(AfterCastHook::Key),
             (sizeof(BLAST_WAVE_IDS) + sizeof(REPLENISH_MANA_IDS) + sizeof(WATER_ELEMENTAL_FREEZE_IDS)) /
                 sizeof(uint32));
    CHECK_EQ(game.CountAt(AfterCastHook::Key), SpellHandlerGolden::RowsWithClassScripts(registry, AfterCastHook::Key));
    for (uint32 spellId : { 88148u, 84673u, 84674u, 2120u })
    {
        CHECK(game.Find<AfterCastHook>(spellId) == NULL);
    }

    // The body through hand-built contexts, as the cast's end calls it. Every one answers Continue, and the caster has
    // started no cast of his own.
    AddImprovedFlamestrikeRanks();
    SpellHandler<AfterCastHook>::Function const body = registry.Find<AfterCastHook>(11113);
    CHECK(body != NULL);
    if (!body)
    {
        return;
    }
    BareCreature caster;
    BareCreature aimedAt;
    SpellRowStorage row;
    SpellEntry const& blastWave = SpellRow(row, 11113);

    // Two enemies hit by a caster without Improved Flamestrike: nothing.
    AfterCastContext noTalent(caster, blastWave, 2, &aimedAt, true, 10.0f, 20.0f, 5.0f, 0);
    CHECK(body(noTalent).IsContinue());
    CHECK(caster.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) == NULL);

    // With rank 2 held: none or one enemy hit, nothing; two enemies hit by a cast with neither a destination nor a
    // unit target, nothing, since the cast has no point of its own.
    HolderStorage talentStorage;
    caster.HoldAura(84674, EmptyHolder(talentStorage));
    for (uint32 enemies : { 0u, 1u })
    {
        AfterCastContext few(caster, blastWave, enemies, &aimedAt, true, 10.0f, 20.0f, 5.0f, 0);
        CHECK(body(few).IsContinue());
        CHECK(caster.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) == NULL);
    }
    AfterCastContext pointless(caster, blastWave, 2, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(body(pointless).IsContinue());
    CHECK(caster.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) == NULL);

    // A smoke case: two enemies hit with rank 2 held and a point runs the chance and the cast of 88148 at the point.
    // The test's store holds no 88148, so the cast ends at its lookup and builds nothing, and this case cannot tell
    // an attempt from none; scenario 980 pins the cast itself. The caster holds only the talent afterwards.
    AfterCastContext two(caster, blastWave, 2, &aimedAt, true, 10.0f, 20.0f, 5.0f, 0);
    CHECK(body(two).IsContinue());
    CHECK(caster.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) == NULL);
    CHECK_EQ(caster.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
}
