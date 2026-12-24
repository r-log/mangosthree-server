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

/// Tests of spells/classes/paladin/protection/GuardedByTheLight.cpp and of Word of Glory's done row for a heal on the
/// paladin himself: the file registers no row of its own, the ids it names are the client's (85639 and 85646 with 5 and
/// 10 in their dummy effect, the shield 88063), the shield's base points (the wasted part and what is left of his own
/// shield, held at INT32_MAX and nowhere else), the factor (the talent added to the glyphs' percent, never multiplied
/// by it), the percent read from the held rank (the second before the first, none without either), the done row's
/// branch for a heal on himself and what it leaves alone (a heal on a friend, a paladin without the talent), and the
/// after-hit context's overheal, which is 0 unless the cast gives it. The shield cast in play, with the glyph's ticks,
/// is scenarios 2193 and 2194.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/classes/paladin/holy/WordOfGlory.h"
#include "spells/classes/paladin/protection/GuardedByTheLight.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageDoneHook.h"
#include "entities/unit/UnitAuras.h"

#include <cmath>
#include <cstdint>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const kWordOfGlory = 85673;
    uint32 const kRankOne = 85639;
    uint32 const kRankTwo = 85646;
    uint32 const kShield = 88063;

    // A stand-in for a rank's holder: a spell of the test's store (test range 95030 to 95039) with one dummy effect.
    uint32 const kRankRow = 95036;
    ServerSpell s_rank;
    SpellEffectEntry s_rankEffect;

    void StoreRankRow()
    {
        static bool stored = false;
        if (!stored)
        {
            s_rankEffect = SpellEffectEntry();
            s_rankEffect.SpellID = kRankRow;
            s_rankEffect.EffectIndex = EFFECT_INDEX_0;
            s_rankEffect.Effect = SPELL_EFFECT_APPLY_AURA;
            s_rankEffect.EffectAura = SPELL_AURA_DUMMY;
            s_rankEffect.ImplicitTarget_0 = TARGET_SELF;
            AddSpellEffectEntry(&s_rankEffect);
            stored = true;
        }
        s_rank.Entry().ID = kRankRow;
        sSpellStore.SetEntry(kRankRow, &s_rank.Entry());
    }

    void ForgetRankRow()
    {
        sSpellStore.SetEntry(kRankRow, NULL);
    }

    // A holder of the stand-in on `unit` whose effect 0 holds `percent`; the caller holds and deletes it.
    SpellAuraHolder* RankHolder(Unit& unit, int32 percent)
    {
        SpellEntry const* entry = &s_rank.Entry();
        SpellAuraHolder* holder = new SpellAuraHolder(entry, &unit, NULL, NULL, NULL);
        int32 points = percent;
        holder->AddAura(CreateAura(entry, EFFECT_INDEX_0, &points, holder, &unit), EFFECT_INDEX_0);
        return holder;
    }

    bool Near(float a, float b)
    {
        return std::fabs(a - b) < 0.0001f;
    }

    class Guarded : public BareCreature
    {
        public:
            Guarded()
            {
                Be(50249, 9);
            }

            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    // The done multiplier the done row of 85673 leaves from `done` for a heal by `paladin` at `victim`.
    float DoneAt(SpellHandlerRegistry& registry, Unit& paladin, Unit& victim, float done, DamageEffectType type)
    {
        SpellRowStorage storage;
        DamageDoneContext ctx(paladin, victim, SpellRow(storage, kWordOfGlory), type, done);
        CHECK(registry.Dispatch<DamageDoneHook>(kWordOfGlory, ctx).IsContinue());
        return done;
    }
}

TEST(PaladinGuardedByTheLight_TheFileRegistersNoRowAndNamesTheClientsIds)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterGuardedByTheLight(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));

    // The ranks (5 and 10 in effect 0, icon 3026, passive) and the shield (base points 1, all schools, 6 s), 4.3.4.
    CHECK_EQ(Paladin::GUARDED_BY_THE_LIGHT_RANKS[0], kRankTwo);
    CHECK_EQ(Paladin::GUARDED_BY_THE_LIGHT_RANKS[1], kRankOne);
    CHECK_EQ(Paladin::GUARDED_BY_THE_LIGHT_SHIELD_RANK, kRankTwo);
    CHECK_EQ(Paladin::GUARDED_SHIELD, kShield);

    // Word of Glory's rows stay eight: the talent has none of its own.
    SpellHandlerRegistry wordOfGlory;
    CHECK_EQ(Paladin::RegisterWordOfGlory(wordOfGlory), uint32(8));
    for (uint32 spellId : { kRankOne, kRankTwo, kShield })
    {
        CHECK(wordOfGlory.Find<DamageDoneHook>(spellId) == NULL);
        CHECK(wordOfGlory.Find<AfterHitHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), spellId)));
    }
}

TEST(PaladinGuardedByTheLight_TheShieldIsTheWastedPartAddedToWhatIsLeftAndHeldAtTheMaximum)
{
    CHECK_EQ(Paladin::GuardedShield(500, 0), 500);
    CHECK_EQ(Paladin::GuardedShield(500, 300), 800);
    CHECK_EQ(Paladin::GuardedShield(0, 300), 300);

    // A left of 0 or less (no shield stands) adds nothing.
    CHECK_EQ(Paladin::GuardedShield(500, -40), 500);

    // The sum stops at INT32_MAX and at no smaller cap.
    CHECK_EQ(Paladin::GuardedShield(2000000000u, 0), 2000000000);
    CHECK_EQ(Paladin::GuardedShield(2000000000u, 2000000000), INT32_MAX);
    CHECK_EQ(Paladin::GuardedShield(4000000000u, INT32_MAX), INT32_MAX);
    CHECK_EQ(Paladin::GuardedShield(1u, INT32_MAX), INT32_MAX);
}

TEST(PaladinGuardedByTheLight_TheTalentAddsToTheGlyphsPercentAndNeverMultipliesIt)
{
    // Without a glyph: the talent alone, 1.05 at rank 1 and 1.1 at rank 2.
    CHECK(Near(Paladin::GuardedByTheLightFactor(5, 0.0f), 1.05f));
    CHECK(Near(Paladin::GuardedByTheLightFactor(10, 0.0f), 1.1f));

    // With Glyph of Word of Glory (+10 percent): 1.2 of the base over the glyph's 1.1 the engine takes after the
    // factor, the talent beside the glyph and not on it; with Glyph of the Long Word on the direct heal (-50): 0.6
    // over 0.5.
    CHECK(Near(Paladin::GuardedByTheLightFactor(10, 0.1f), 1.2f / 1.1f));
    CHECK(Near(Paladin::GuardedByTheLightFactor(5, 0.1f), 1.15f / 1.1f));
    CHECK(Near(Paladin::GuardedByTheLightFactor(10, -0.5f), 0.6f / 0.5f));

    // A sum that leaves nothing of the heal leaves the done total alone.
    CHECK(Near(Paladin::GuardedByTheLightFactor(10, -1.0f), 1.0f));
}

TEST(PaladinGuardedByTheLight_ThePercentIsTheHeldRanksTheSecondBeforeTheFirst)
{
    StoreRankRow();
    {
        Guarded paladin;
        CHECK_EQ(Paladin::GuardedByTheLightPercent(paladin), 0);
    }
    {
        Guarded paladin;
        SpellAuraHolder* one = RankHolder(paladin, 5);
        paladin.HoldAura(kRankOne, *one);
        CHECK_EQ(Paladin::GuardedByTheLightPercent(paladin), 5);
        delete one;
    }
    {
        Guarded paladin;
        SpellAuraHolder* two = RankHolder(paladin, 10);
        paladin.HoldAura(kRankTwo, *two);
        CHECK_EQ(Paladin::GuardedByTheLightPercent(paladin), 10);
        delete two;
    }
    {
        // both held (a respec's leftover): the second counts, once
        Guarded paladin;
        SpellAuraHolder* one = RankHolder(paladin, 5);
        SpellAuraHolder* two = RankHolder(paladin, 10);
        paladin.HoldAura(kRankOne, *one);
        paladin.HoldAura(kRankTwo, *two);
        CHECK_EQ(Paladin::GuardedByTheLightPercent(paladin), 10);
        delete one;
        delete two;
    }
    ForgetRankRow();
}

TEST(PaladinGuardedByTheLight_TheDoneRowAddsThePercentForAHealOnHimselfAndForNobodyElse)
{
    StoreRankRow();
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    BareCreature friendUnit;
    friendUnit.Be(50249, 10);

    // Without the talent: a heal on himself keeps its done total.
    {
        Guarded paladin;
        CHECK(Near(DoneAt(registry, paladin, paladin, 1.2f, HEAL), 1.2f));
        CHECK(Near(DoneAt(registry, paladin, paladin, 1.2f, DOT), 1.2f));
    }

    // Rank 2 (10): the direct heal and the heal over time on himself, a bare unit holding no spell modifier; a heal on
    // a friend keeps its done total.
    {
        Guarded paladin;
        SpellAuraHolder* rank = RankHolder(paladin, 10);
        paladin.HoldAura(kRankTwo, *rank);
        CHECK(Near(DoneAt(registry, paladin, paladin, 1.0f, HEAL), 1.1f));
        CHECK(Near(DoneAt(registry, paladin, paladin, 2.0f, DOT), 2.2f));
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 1.2f, HEAL), 1.2f));
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 1.2f, DOT), 1.2f));
        delete rank;
    }

    // Rank 1 (5): 1.05.
    {
        Guarded paladin;
        SpellAuraHolder* rank = RankHolder(paladin, 5);
        paladin.HoldAura(kRankOne, *rank);
        CHECK(Near(DoneAt(registry, paladin, paladin, 1.0f, HEAL), 1.05f));
        delete rank;
    }
    ForgetRankRow();
}

TEST(PaladinGuardedByTheLight_TheAfterHitContextWastesNothingUnlessTheCastGivesIt)
{
    Guarded paladin;
    BareCreature friendUnit;
    friendUnit.Be(50249, 10);
    SpellRowStorage storage;
    AfterHitContext plain(paladin, friendUnit, SpellRow(storage, kWordOfGlory), 100, false, 0, 0, true);
    CHECK_EQ(plain.overheal, uint32(0));
    int32 word = 0;
    AfterHitContext wasted(paladin, paladin, SpellRow(storage, kWordOfGlory), 100, false, 0, 0, true, &word, 40);
    CHECK_EQ(wasted.overheal, uint32(40));
    CHECK_EQ(wasted.amount, uint32(100));

    // The row casts no shield for a paladin without rank 2, whatever was wasted, nor for a heal on a friend.
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    CHECK(registry.Dispatch<AfterHitHook>(kWordOfGlory, wasted).IsContinue());
    CHECK(!paladin.Auras().HasAura(kShield));
    AfterHitContext toFriend(paladin, friendUnit, SpellRow(storage, kWordOfGlory), 100, false, 0, 0, true, &word, 40);
    CHECK(registry.Dispatch<AfterHitHook>(kWordOfGlory, toFriend).IsContinue());
    CHECK(!friendUnit.Auras().HasAura(kShield));
}
