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

/// Tests of priest/holy/Smite.cpp: the one damage-done row it registers on Smite (585), in the game's table too and on
/// no other spell, and the done multiplier it leaves: untouched with no Holy Fire on the victim, or with it and no
/// Glyph of Smite on the caster, and raised by the glyph's effect 0 percent (20 in the client's data: x 1.2) with both.
/// The glyph is a spell row of the test's own put into the spell store for the one test that reads it and taken out
/// again. The scripts run on bare Creatures (update fields allocated; no world, map, template or AI). Scenario 1524
/// records the damage with and without the glyph in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/holy/Smite.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const SMITE = 585;
    uint32 const GLYPH_OF_SMITE = 55692;
    uint32 const HOLY_FIRE_RANKS[] = { 14914, 17141, 17142, 18165, 23860, 29563, 36947, 38585 };
    uint32 const HOLY_FIRE_WITHOUT_DOT = 18167;

    StoredSpell s_glyph;

    // The multiplier the row leaves for a Smite of `caster` at `victim`, from 1.
    float DoneMultiplier(SpellHandlerRegistry const& registry, Unit& caster, Unit& victim)
    {
        SpellRowStorage row;
        float multiplier = 1.0f;
        DamageDoneContext ctx(caster, victim, SpellRow(row, SMITE), SPELL_DIRECT_DAMAGE, multiplier);
        CHECK(registry.Dispatch<DamageDoneHook>(SMITE, ctx).IsContinue());
        return multiplier;
    }
}

TEST(PriestSmite_TheFileHoldsOneDamageDoneRowOnSmiteInTheGameToo)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterSmite(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(1));
    CHECK(registry.Find<DamageDoneHook>(SMITE) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<DamageDoneHook>(SMITE) == registry.Find<DamageDoneHook>(SMITE));

    // Holy Fire and the glyph hold no damage-done row of this file.
    for (uint32 spellId : { 14914u, HOLY_FIRE_WITHOUT_DOT, GLYPH_OF_SMITE })
    {
        CHECK(registry.Find<DamageDoneHook>(spellId) == NULL);
    }
}

TEST(PriestSmite_TheGlyphRaisesTheDoneMultiplierOnlyAtAVictimHoldingHolyFire)
{
    SpellHandlerRegistry registry;
    Priest::RegisterSmite(registry);
    s_glyph.Store(GLYPH_OF_SMITE, 20, 0, 0);

    // No Holy Fire on the victim: the multiplier stays, with the glyph and without it.
    {
        BareCreature priest;
        BareCreature victim;
        CHECK_EQ(DoneMultiplier(registry, priest, victim), 1.0f);
        SpellAuraHolder* glyph = new SpellAuraHolder(sSpellStore.LookupEntry(GLYPH_OF_SMITE), &priest, NULL, NULL, NULL);
        int32 points = 20;
        glyph->AddAura(CreateAura(sSpellStore.LookupEntry(GLYPH_OF_SMITE), EFFECT_INDEX_0, &points, glyph, &priest),
                       EFFECT_INDEX_0);
        priest.HoldAura(GLYPH_OF_SMITE, *glyph);
        CHECK_EQ(DoneMultiplier(registry, priest, victim), 1.0f);

        // Holy Fire's rank with no damage over time (18167) is none of the ranks the row reads.
        HolderStorage noDot;
        Hold(victim, HOLY_FIRE_WITHOUT_DOT, noDot);
        CHECK_EQ(DoneMultiplier(registry, priest, victim), 1.0f);
        delete glyph;
    }

    // Holy Fire on the victim, and no glyph on the caster: the multiplier stays; a glyph holder of the caster that has
    // no aura at effect 0 adds nothing (its amount reads 0).
    {
        BareCreature priest;
        BareCreature victim;
        HolderStorage dot;
        Hold(victim, HOLY_FIRE_RANKS[0], dot);
        CHECK_EQ(DoneMultiplier(registry, priest, victim), 1.0f);
        HolderStorage emptyGlyph;
        Hold(priest, GLYPH_OF_SMITE, emptyGlyph);
        CHECK_EQ(DoneMultiplier(registry, priest, victim), 1.0f);
    }

    // Both: x 1.2 for each rank of Holy Fire the victim may hold, from any caster.
    for (uint32 rank : HOLY_FIRE_RANKS)
    {
        BareCreature priest;
        BareCreature victim;
        HolderStorage dot;
        Hold(victim, rank, dot);
        SpellAuraHolder* glyph = new SpellAuraHolder(sSpellStore.LookupEntry(GLYPH_OF_SMITE), &priest, NULL, NULL, NULL);
        int32 points = 20;
        glyph->AddAura(CreateAura(sSpellStore.LookupEntry(GLYPH_OF_SMITE), EFFECT_INDEX_0, &points, glyph, &priest),
                       EFFECT_INDEX_0);
        priest.HoldAura(GLYPH_OF_SMITE, *glyph);
        CHECK_EQ(DoneMultiplier(registry, priest, victim), (20 + 100.0f) / 100.0f);
        delete glyph;
    }
    s_glyph.Forget(GLYPH_OF_SMITE);
}
