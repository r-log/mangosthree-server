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

/// Tests of Selfless Healer's part of spells/classes/paladin/holy/WordOfGlory.cpp (the done row and the after-cast row
/// of 85673): the factor the done row multiplies the heal's done total by, (1 + summed modifiers + talent) over
/// (1 + summed modifiers), so that the talent adds to the glyphs' percents the engine takes after the done total; what
/// the rows leave alone (a heal at the paladin himself, a heal by one without the talent, a cast with no Holy Power
/// spent). The heal and the buff in play, with the glyph, are scenario 2090's.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/WordOfGlory.h"
#include "spells/paladin/PaladinTestHelpers.h"

#include <cmath>
#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Word of Glory and the two ranks of Selfless Healer (Spell.dbc), the glyphs that move its heal: Glyph of Word of
    // Glory (+10) and Glyph of the Long Word (-50 on the direct heal), and the buff the talent gives.
    uint32 const kWordOfGlory = 85673;
    uint32 const kRankOne = 85803;
    uint32 const kRankTwo = 85804;
    uint32 const kBuff = 90811;

    bool Near(float a, float b)
    {
        return std::fabs(a - b) < 0.0001f;
    }

    // A paladin with the update fields allocated, who can hold the talent's holder (a bare one).
    class Selfless : public BareCreature
    {
        public:
            Selfless()
            {
                Be(50249, 9);
            }

            // Puts `holder` in his holder map under `spellId`; the test keeps the holder.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
            }
    };

    // The done multiplier the done row of 85673 leaves from `done` for a heal by `paladin` at `victim`.
    float DoneAt(SpellHandlerRegistry& registry, Selfless& paladin, Unit& victim, float done, DamageEffectType type)
    {
        SpellRowStorage storage;
        DamageDoneContext ctx(paladin, victim, SpellRow(storage, kWordOfGlory), type, done);
        CHECK(registry.Dispatch<DamageDoneHook>(kWordOfGlory, ctx).IsContinue());
        return done;
    }
}

TEST(PaladinSelflessHealer_TheTalentAddsToTheSummedModifiersAndNeverMultipliesThem)
{
    // Without a glyph: the talent alone, 1.25 at rank 1 and 1.5 at rank 2.
    CHECK(Near(Paladin::SelflessHealerFactor(25, 0.0f), 1.25f));
    CHECK(Near(Paladin::SelflessHealerFactor(50, 0.0f), 1.5f));

    // With Glyph of Word of Glory (+10 percent): 1.6 of the base over the glyph's 1.1 the engine takes after the
    // factor, the talent beside the glyph and not on it (1.65 would be the two multiplied).
    CHECK(Near(Paladin::SelflessHealerFactor(50, 0.1f), 1.6f / 1.1f));
    CHECK(Near(Paladin::SelflessHealerFactor(25, 0.1f), 1.35f / 1.1f));

    // With both glyphs (+10 and -50, the sum -40): 1.1 over 0.6.
    CHECK(Near(Paladin::SelflessHealerFactor(50, -0.4f), 1.1f / 0.6f));
    CHECK(Near(Paladin::SelflessHealerFactor(25, -0.4f), 0.85f / 0.6f));

    // For every sum the engine's modifier takes after the factor leaves the heal at 1 + summed + talent of its base.
    for (float summed : { 0.0f, 0.1f, -0.4f, -0.5f, 0.35f })
    {
        for (int32 percent : { 25, 50 })
        {
            float const factor = Paladin::SelflessHealerFactor(percent, summed);
            CHECK(Near(factor * (1.0f + summed), 1.0f + summed + float(percent) / 100.0f));
        }
    }

    // No talent percent changes nothing; a sum that leaves nothing of the heal (the engine's product is 0 then) leaves
    // the factor at 1, and so does a sum below it.
    CHECK(Near(Paladin::SelflessHealerFactor(0, 0.1f), 1.0f));
    CHECK(Near(Paladin::SelflessHealerFactor(50, -1.0f), 1.0f));
    CHECK(Near(Paladin::SelflessHealerFactor(50, -2.0f), 1.0f));
}

TEST(PaladinSelflessHealer_TheDoneRowLeavesTheDoneTotalAloneForAHealAtHimselfOrWithoutTheTalent)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    BareCreature friendUnit;
    friendUnit.Be(50249, 10);
    HolderStorage holderStorage;
    SpellAuraHolder& talent = EmptyHolder(holderStorage);

    // A paladin without the talent: a heal at a friend, direct or over time, keeps its done total.
    {
        Selfless paladin;
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 1.2f, HEAL), 1.2f));
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 1.2f, DOT), 1.2f));
    }

    // A paladin with the talent heals himself: the row stops at his own guid, before it reads the talent.
    {
        Selfless paladin;
        paladin.HoldAura(kRankTwo, talent);
        CHECK(Near(DoneAt(registry, paladin, paladin, 1.2f, HEAL), 1.2f));
        CHECK(Near(DoneAt(registry, paladin, paladin, 1.0f, DOT), 1.0f));
    }
}

TEST(PaladinSelflessHealer_TheAfterCastRowCastsNothingWithoutTheTalentOrAnyHolyPowerSpent)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    CHECK(registry.Find<AfterCastHook>(kWordOfGlory) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(kWordOfGlory) == registry.Find<AfterCastHook>(kWordOfGlory));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), kWordOfGlory)));

    // The talent and its buff hold no row of the after-cast hook: the row is the spell's.
    for (uint32 spellId : { kRankOne, kRankTwo, kBuff })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), spellId)));
    }

    // A cast that spent no Holy Power (a context made outside a cast spent none), at a friend, himself or no one, gives
    // no buff to a paladin with the talent or without it.
    BareCreature friendUnit;
    friendUnit.Be(50249, 10);
    HolderStorage holderStorage;
    SpellAuraHolder& talent = EmptyHolder(holderStorage);
    for (bool withTalent : { false, true })
    {
        Selfless paladin;
        if (withTalent)
        {
            paladin.HoldAura(kRankTwo, talent);
        }
        for (Unit* target : { static_cast<Unit*>(&friendUnit), static_cast<Unit*>(&paladin), static_cast<Unit*>(NULL) })
        {
            SpellRowStorage storage;
            AfterCastContext ctx(paladin, SpellRow(storage, kWordOfGlory), 0, target, false, 0.0f, 0.0f, 0.0f, 0);
            CHECK(registry.Dispatch<AfterCastHook>(kWordOfGlory, ctx).IsContinue());
        }
        CHECK(!paladin.HasAura(kBuff));
    }
}
