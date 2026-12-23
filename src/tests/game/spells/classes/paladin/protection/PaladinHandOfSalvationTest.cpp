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

/// Tests of Hand of Salvation (1038) with Glyph of Salvation (63225): the two rows (the apply row that takes the
/// periodic effect off the holder, the amount row that sets the second effect to all threat), their place in the
/// game's table and the golden, and what each does with and without the glyph on the paladin. The apply row's effect
/// is read on a holder of two effects, held by no unit yet as the call before the stacking checks finds it; scenario
/// 2063 reads the threat the glyph holds off.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/classes/paladin/protection/HandOfSalvation.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Hand of Salvation and its glyph (Spell.dbc), the periodic spell its first effect casts and the spells beside.
    uint32 const kHandOfSalvation = 1038;
    uint32 const kGlyphOfSalvation = 63225;
    uint32 const kThreatTick = 53055;
    uint32 const kHandOfProtection = 1022;

    // A creature with a guid of its own that holds auras by their spell ids alone (the zeroed holders of the test).
    class HoldingCreature : public BareCreature
    {
        public:
            explicit HoldingCreature(uint32 counter)
            {
                Be(50249, counter);
            }

            // Files `holder` under `spellId`, as UnitAuras::AddSpellAuraHolder files it; HasAura reads the key alone.
            void Hold(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    // A spell of the test's own with Hand of Salvation's two effects: a periodic trigger with a value (aura 227) at
    // effect 0 and a total-threat modifier (aura 103) at effect 1.
    uint32 const kTestHand = 94967;
    ServerSpell s_testHand;
    SpellEffectEntry s_testHandEffects[2];

    void StoreTestHand()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        uint32 const auras[2] = { SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE, SPELL_AURA_MOD_TOTAL_THREAT };
        s_testHand.Entry().ID = kTestHand;
        sSpellStore.SetEntry(kTestHand, &s_testHand.Entry());
        for (uint32 i = 0; i < 2; ++i)
        {
            s_testHandEffects[i] = SpellEffectEntry();
            s_testHandEffects[i].SpellID = kTestHand;
            s_testHandEffects[i].EffectIndex = i;
            s_testHandEffects[i].Effect = SPELL_EFFECT_APPLY_AURA;
            s_testHandEffects[i].EffectAura = auras[i];
            s_testHandEffects[i].ImplicitTarget_0 = TARGET_SELF;
            AddSpellEffectEntry(&s_testHandEffects[i]);
        }
    }
}

TEST(PaladinHandOfSalvation_TheTwoRowsOfTheSpellAreInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterHandOfSalvation(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraApplyHook>(kHandOfSalvation) != NULL);
    CHECK(registry.Find<AuraAmountHook>(kHandOfSalvation) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraApplyHook>(kHandOfSalvation) == registry.Find<AuraApplyHook>(kHandOfSalvation));
    CHECK(game.Find<AuraAmountHook>(kHandOfSalvation) == registry.Find<AuraAmountHook>(kHandOfSalvation));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), kHandOfSalvation)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), kHandOfSalvation)));

    // The glyph, the periodic spell and the other Hands hold none.
    for (uint32 spellId : { kGlyphOfSalvation, kThreatTick, kHandOfProtection, 6940u })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<AuraAmountHook>(spellId) == NULL);
    }
}

TEST(PaladinHandOfSalvation_TheGlyphMakesTheThreatReductionAllThreatAndNoGlyphLeavesTheEffectsOwnAmount)
{
    CHECK_EQ(Paladin::GLYPH_OF_SALVATION, kGlyphOfSalvation);
    CHECK(Paladin::THREAT_ALL > 0);

    // The threat the reduction names must be beyond what any unit holds, and a float holds it exactly enough.
    CHECK(Paladin::THREAT_ALL >= 1000000000);
    CHECK_EQ(Paladin::SalvationThreatAmount(true, 0), -Paladin::THREAT_ALL);
    CHECK_EQ(Paladin::SalvationThreatAmount(true, 7), -Paladin::THREAT_ALL);
    CHECK_EQ(Paladin::SalvationThreatAmount(false, 0), int32(0));
    CHECK_EQ(Paladin::SalvationThreatAmount(false, -5), int32(-5));

    SpellHandlerRegistry registry;
    Paladin::RegisterHandOfSalvation(registry);
    SpellRowStorage row;
    HolderStorage glyphStorage;

    HoldingCreature glyphed(1);
    glyphed.Hold(kGlyphOfSalvation, EmptyHolder(glyphStorage));
    HoldingCreature plain(2);
    HoldingCreature target(3);

    // The second effect's amount: all threat with the glyph on the caster; it stays 0 for a caster with none, for a
    // caster that cannot be found and for the first effect, whatever the caster holds.
    for (SpellEffectIndex index : { EFFECT_INDEX_0, EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        for (HoldingCreature* caster : { &glyphed, &plain })
        {
            int32 amount = 0;
            AuraAmountContext ctx(caster, target, SpellRow(row, kHandOfSalvation), index, amount);
            CHECK(registry.Dispatch<AuraAmountHook>(kHandOfSalvation, ctx).IsContinue());
            bool const reduces = index == EFFECT_INDEX_1 && caster == &glyphed;
            CHECK_EQ(amount, reduces ? -Paladin::THREAT_ALL : int32(0));
        }
        int32 orphanAmount = 0;
        AuraAmountContext orphan(NULL, target, SpellRow(row, kHandOfSalvation), index, orphanAmount);
        CHECK(registry.Dispatch<AuraAmountHook>(kHandOfSalvation, orphan).IsContinue());
        CHECK_EQ(orphanAmount, int32(0));
    }
}

TEST(PaladinHandOfSalvation_TheApplyRowTakesTheFirstEffectOffTheHolderBeforeItIsHeldAndOnlyWithTheGlyph)
{
    StoreTestHand();
    SpellEntry const* hand = sSpellStore.LookupEntry(kTestHand);
    REQUIRE(hand != NULL);

    SpellHandlerRegistry registry;
    Paladin::RegisterHandOfSalvation(registry);
    HolderStorage glyphStorage;
    HoldingCreature glyphed(4);
    glyphed.Hold(kGlyphOfSalvation, EmptyHolder(glyphStorage));
    HoldingCreature plain(5);

    // Each paladin casts a Hand of two effects at a friend; the holder is the friend's, not held by him yet.
    for (HoldingCreature* paladin : { &glyphed, &plain })
    {
        HoldingCreature friendUnit(6);
        SpellAuraHolder* holder = new SpellAuraHolder(hand, &friendUnit, NULL, NULL, NULL);
        for (uint32 i = 0; i < 2; ++i)
        {
            int32 basePoints = 0;
            holder->AddAura(CreateAura(hand, SpellEffectIndex(i), &basePoints, holder, &friendUnit),
                            SpellEffectIndex(i));
        }
        AuraHandle handle(*holder);
        REQUIRE(handle.HasEffect(EFFECT_INDEX_0));
        REQUIRE(handle.HasEffect(EFFECT_INDEX_1));

        // The call after the add changes nothing, with the glyph or without it.
        AuraApplyContext after(friendUnit, paladin, *hand, handle, true);
        CHECK(registry.Dispatch<AuraApplyHook>(kHandOfSalvation, after).IsContinue());
        CHECK(handle.HasEffect(EFFECT_INDEX_0));
        CHECK(handle.HasEffect(EFFECT_INDEX_1));

        // The call before the stacking checks: with the glyph the periodic effect leaves the holder, the threat
        // effect stays; without it both stay.
        AuraApplyContext before(friendUnit, paladin, *hand, handle, false);
        CHECK(registry.Dispatch<AuraApplyHook>(kHandOfSalvation, before).IsContinue());
        CHECK_EQ(handle.HasEffect(EFFECT_INDEX_0), paladin != &glyphed);
        CHECK(handle.HasEffect(EFFECT_INDEX_1));
        delete holder;
    }
}
