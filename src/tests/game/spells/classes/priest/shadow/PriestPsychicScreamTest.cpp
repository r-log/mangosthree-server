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

/// Tests of priest/shadow/PsychicScream.cpp: the one aura-apply row it registers, with Silence's and Phantasm's, in the
/// game's table too; and Psychic Scream's root, which its row takes off a holder whose third effect holds no amount
/// above 0 and leaves on one that does, at the call before the holder is added and not after, and never as the
/// holder's last effect. The scripts run on bare Creatures (update fields allocated; no world, map, template or AI);
/// the spells whose effects a test reads are rows of the test's own, put into the spell store by the test that reads
/// them and taken out again. The removal of the roots needs a map: scenario 1242 records it in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/shadow/Phantasm.h"
#include "spells/classes/priest/shadow/PsychicScream.h"
#include "spells/classes/priest/shadow/Silence.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const PSYCHIC_SCREAM = 8122;
    uint32 const GLYPH_OF_PSYCHIC_SCREAM = 55676;

    /// A spell id no client data holds, whose three effect rows stand in for Psychic Scream's: the fear, the speed and
    /// the root, each a dummy aura here, so that a holder of it changes nothing on its unit.
    uint32 const TEST_SCREAM = 94490;

    StoredSpell s_scream;

    // A holder of the test's scream on `target`, made through its constructor with no caster, with an aura made
    // through CreateAura at each effect `mask` names, of the amounts Psychic Scream's data gives: 0 for the fear, 25 for
    // the speed, `root` for the third effect. The holder is not on its target.
    SpellAuraHolder* ScreamHolder(Unit& target, uint32 mask, int32 root)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(TEST_SCREAM);
        int32 const amounts[MAX_EFFECT_INDEX] = { 0, 25, root };
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
        for (int32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
        {
            if (mask & (1u << eff))
            {
                int32 points = amounts[eff];
                holder->AddAura(CreateAura(spell, SpellEffectIndex(eff), &points, holder, &target), SpellEffectIndex(eff));
            }
        }
        return holder;
    }

    // Which effects of `holder` hold an aura, as a mask of the effect indexes.
    uint32 EffectsHeld(SpellAuraHolder const& holder)
    {
        uint32 mask = 0;
        for (int32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
        {
            mask |= holder.GetAuraByEffectIndex(SpellEffectIndex(eff)) ? 1u << eff : 0u;
        }
        return mask;
    }
}

TEST(PriestShadowControl_TheThreeFilesHoldOneAuraApplyRowEachInTheGame)
{
    // Psychic Scream, Silence and Fade, each at the aura-apply hook: three rows, three keys, no default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterPsychicScream(registry), uint32(1));
    CHECK_EQ(Priest::RegisterSilence(registry), uint32(1));
    CHECK_EQ(Priest::RegisterPhantasm(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { PSYCHIC_SCREAM, SILENCE, FADE })
    {
        CHECK(registry.Find<AuraApplyHook>(spellId) != NULL);
        CHECK(game.Find<AuraApplyHook>(spellId) == registry.Find<AuraApplyHook>(spellId));

        // No other hook holds a row of the three.
        CHECK(registry.Find<AuraRemoveHook>(spellId) == NULL);
        CHECK(registry.Find<CheckProcHook>(spellId) == NULL);
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
        CHECK(registry.Find<AuraAmountHook>(spellId) == NULL);
    }
    CHECK(registry.Find<AuraApplyHook>(PSYCHIC_SCREAM) != registry.Find<AuraApplyHook>(SILENCE));
    CHECK(registry.Find<AuraApplyHook>(SILENCE) != registry.Find<AuraApplyHook>(FADE));

    // The glyph and the talent's own rows hold none: the glyph's modifier and Phantasm's dummy proc are the engine's.
    for (uint32 spellId : { GLYPH_OF_PSYCHIC_SCREAM, PHANTASM_RANK_1, PHANTASM_RANK_2 })
    {
        CHECK(registry.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
    }
}

TEST(PriestShadowControl_PsychicScreamsRootIsKeptForAnAmountAboveZeroOnly)
{
    // The client's value of the third effect is 0, and the glyph's flat addition of 1 is the only thing above it.
    CHECK(!Priest::PsychicScreamKeepsRoot(0));
    CHECK(Priest::PsychicScreamKeepsRoot(1));
    CHECK(Priest::PsychicScreamKeepsRoot(2));
    CHECK(Priest::PsychicScreamKeepsRoot(100));
    CHECK(!Priest::PsychicScreamKeepsRoot(-1));
    CHECK(!Priest::PsychicScreamKeepsRoot(-100));
}

TEST(PriestShadowControl_PsychicScreamsRowTakesTheRootOffAHolderWhoseThirdEffectHoldsNothing)
{
    SpellHandlerRegistry registry;
    Priest::RegisterPsychicScream(registry);
    s_scream.Store(TEST_SCREAM, 0, 25, 0);
    SpellRowStorage row;
    BareCreature target;
    BareCreature priest;

    // The call before the add, a priest without the glyph: the root, effect 2 of amount 0, is taken off the holder, and
    // the fear and the speed stay.
    SpellAuraHolder* plain = ScreamHolder(target, 0x7, 0);
    AuraApplyContext plainBefore(target, &priest, SpellRow(row, PSYCHIC_SCREAM), AuraHandle(*plain), false);
    CHECK(registry.Dispatch<AuraApplyHook>(PSYCHIC_SCREAM, plainBefore).IsContinue());
    CHECK_EQ(EffectsHeld(*plain), uint32(0x3));
    delete plain;

    // With the glyph the amount is 1 and the holder keeps all three; a larger amount keeps them too.
    for (int32 amount : { 1, 2 })
    {
        SpellAuraHolder* glyphed = ScreamHolder(target, 0x7, amount);
        AuraApplyContext glyphedBefore(target, &priest, SpellRow(row, PSYCHIC_SCREAM), AuraHandle(*glyphed), false);
        CHECK(registry.Dispatch<AuraApplyHook>(PSYCHIC_SCREAM, glyphedBefore).IsContinue());
        CHECK_EQ(EffectsHeld(*glyphed), uint32(0x7));
        delete glyphed;
    }

    // The call after the add does nothing, whatever the amount.
    SpellAuraHolder* added = ScreamHolder(target, 0x7, 0);
    AuraApplyContext plainAfter(target, &priest, SpellRow(row, PSYCHIC_SCREAM), AuraHandle(*added), true);
    CHECK(registry.Dispatch<AuraApplyHook>(PSYCHIC_SCREAM, plainAfter).IsContinue());
    CHECK_EQ(EffectsHeld(*added), uint32(0x7));
    delete added;

    // The row does not look at the caster: an apply with none loses the root all the same.
    SpellAuraHolder* orphan = ScreamHolder(target, 0x7, 0);
    AuraApplyContext noCaster(target, NULL, SpellRow(row, PSYCHIC_SCREAM), AuraHandle(*orphan), false);
    CHECK(registry.Dispatch<AuraApplyHook>(PSYCHIC_SCREAM, noCaster).IsContinue());
    CHECK_EQ(EffectsHeld(*orphan), uint32(0x3));
    delete orphan;

    // A holder with no third effect (a target immune to the root) is left as it is, and so is one whose third effect is
    // its last: a holder is removed whole, by its unit's own removal.
    SpellAuraHolder* immune = ScreamHolder(target, 0x3, 0);
    AuraApplyContext immuneBefore(target, &priest, SpellRow(row, PSYCHIC_SCREAM), AuraHandle(*immune), false);
    CHECK(registry.Dispatch<AuraApplyHook>(PSYCHIC_SCREAM, immuneBefore).IsContinue());
    CHECK_EQ(EffectsHeld(*immune), uint32(0x3));
    delete immune;
    SpellAuraHolder* alone = ScreamHolder(target, 0x4, 0);
    AuraApplyContext aloneBefore(target, &priest, SpellRow(row, PSYCHIC_SCREAM), AuraHandle(*alone), false);
    CHECK(registry.Dispatch<AuraApplyHook>(PSYCHIC_SCREAM, aloneBefore).IsContinue());
    CHECK_EQ(EffectsHeld(*alone), uint32(0x4));
    delete alone;

    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    s_scream.Forget(TEST_SCREAM);
}
