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

/// Tests of Guardian of Ancient Kings (86150): the two rows (the cast check that refuses a paladin with no primary
/// tree, the dummy effect that casts the form of his tree), their place in the game's table and the golden, and the
/// form chosen for each combination of the three spells the forms are keyed on (Holy Shock 20473, Avenger's Shield
/// 31935, Templar's Verdict 85256). The unit tests' spell store holds none of the forms, so a row's cast lands nothing
/// here; scenario 2061 reads the summons of each tree.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/protection/GuardianOfAncientKings.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DummyEffectHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Guardian of Ancient Kings and its three forms (Spell.dbc), Holy's, Protection's and Retribution's.
    uint32 const kGuardian = 86150;
    uint32 const kHolyForm = 86669;
    uint32 const kProtectionForm = 86659;
    uint32 const kRetributionForm = 86698;

    // The first primary spell of each tree (Spell.dbc): Holy Shock, Avenger's Shield and Templar's Verdict.
    uint32 const kHolyShock = 20473;
    uint32 const kAvengersShield = 31935;
    uint32 const kTemplarsVerdict = 85256;

    // A creature with a guid of its own and a list of the spells it knows.
    class KnowingCreature : public BareCreature
    {
        public:
            explicit KnowingCreature(uint32 counter)
            {
                Be(50249, counter);
            }

            // He knows `spellId` (the first free place of the creature's list).
            void Know(uint32 spellId)
            {
                for (uint32& slot : m_spells)
                {
                    if (!slot)
                    {
                        slot = spellId;
                        return;
                    }
                }
            }
    };
}

TEST(PaladinGuardianOfAncientKings_TheTwoRowsOfTheSpellAreInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterGuardianOfAncientKings(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckCastHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckCastHook>(kGuardian) != NULL);
    CHECK(registry.Find<DummyEffectHook>(kGuardian) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckCastHook>(kGuardian) == registry.Find<CheckCastHook>(kGuardian));
    CHECK(game.Find<DummyEffectHook>(kGuardian) == registry.Find<DummyEffectHook>(kGuardian));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckCastHook::Key), kGuardian)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), kGuardian)));

    // The three forms hold no row of these two kinds: each is a summon with its own aura.
    for (uint32 spellId : { kHolyForm, kProtectionForm, kRetributionForm })
    {
        CHECK(game.Find<CheckCastHook>(spellId) == NULL);
        CHECK(game.Find<DummyEffectHook>(spellId) == NULL);
    }
}

TEST(PaladinGuardianOfAncientKings_TheFormIsTheOneOfTheTreeWhoseFirstPrimarySpellHeKnows)
{
    CHECK_EQ(Paladin::HOLY_SHOCK, kHolyShock);
    CHECK_EQ(Paladin::AVENGERS_SHIELD, kAvengersShield);
    CHECK_EQ(Paladin::TEMPLARS_VERDICT, kTemplarsVerdict);
    CHECK_EQ(Paladin::GUARDIAN_HOLY, kHolyForm);
    CHECK_EQ(Paladin::GUARDIAN_PROTECTION, kProtectionForm);
    CHECK_EQ(Paladin::GUARDIAN_RETRIBUTION, kRetributionForm);

    // One tree: its form; none: no form, the cast is refused.
    CHECK_EQ(Paladin::GuardianOfAncientKingsForm(true, false, false), kHolyForm);
    CHECK_EQ(Paladin::GuardianOfAncientKingsForm(false, true, false), kProtectionForm);
    CHECK_EQ(Paladin::GuardianOfAncientKingsForm(false, false, true), kRetributionForm);
    CHECK_EQ(Paladin::GuardianOfAncientKingsForm(false, false, false), uint32(0));

    // More than one (a paladin who changed his tree and kept a spell): Holy's first, then Protection's.
    CHECK_EQ(Paladin::GuardianOfAncientKingsForm(true, true, true), kHolyForm);
    CHECK_EQ(Paladin::GuardianOfAncientKingsForm(true, true, false), kHolyForm);
    CHECK_EQ(Paladin::GuardianOfAncientKingsForm(true, false, true), kHolyForm);
    CHECK_EQ(Paladin::GuardianOfAncientKingsForm(false, true, true), kProtectionForm);
}

TEST(PaladinGuardianOfAncientKings_TheCastIsRefusedForAPaladinWithNoTreeAndNotForAnyOtherOne)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterGuardianOfAncientKings(registry);
    SpellRowStorage row;

    KnowingCreature none(1);
    CheckCastContext refused(none, NULL, SpellRow(row, kGuardian), true);
    SpellHandlerOutcome<SpellCastResult> const outcome = registry.Dispatch<CheckCastHook>(kGuardian, refused);
    CHECK(outcome.IsReturn());
    CHECK_EQ(int(outcome.GetValue()), int(SPELL_FAILED_NOT_KNOWN));

    // Each first primary spell lets the cast go on; so do all three, and the strict and the loose check alike.
    for (uint32 spellId : { kHolyShock, kAvengersShield, kTemplarsVerdict })
    {
        KnowingCreature paladin(2);
        paladin.Know(spellId);
        for (bool strict : { false, true })
        {
            CheckCastContext allowed(paladin, NULL, SpellRow(row, kGuardian), strict);
            CHECK(registry.Dispatch<CheckCastHook>(kGuardian, allowed).IsContinue());
        }
    }

    // A paladin who knows other spells of the trees only is refused as one with no tree.
    KnowingCreature other(3);
    other.Know(35395);                                          // Crusader Strike
    other.Know(20271);                                          // Judgement
    CheckCastContext stillRefused(other, NULL, SpellRow(row, kGuardian), true);
    SpellHandlerOutcome<SpellCastResult> const again = registry.Dispatch<CheckCastHook>(kGuardian, stillRefused);
    CHECK(again.IsReturn());
    CHECK_EQ(int(again.GetValue()), int(SPELL_FAILED_NOT_KNOWN));
}

TEST(PaladinGuardianOfAncientKings_TheDummyEffectEndsAtEffectZeroForEveryPaladinAndLeavesTheOthersToTheEngine)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterGuardianOfAncientKings(registry);
    SpellRowStorage row;
    int32 value = 0;
    int32 word = 0;

    // Effect 0 is the dummy: the row ends it for each tree and for a paladin with none (the cast check refuses him
    // first); the unit tests' spell store holds no form, so no holder lands and nothing changes in the context.
    for (uint32 spellId : { kHolyShock, kAvengersShield, kTemplarsVerdict, uint32(0) })
    {
        KnowingCreature paladin(4);
        if (spellId)
        {
            paladin.Know(spellId);
        }
        DummyEffectContext ctx(paladin, &paladin, NULL, NULL, SpellRow(row, kGuardian), EFFECT_INDEX_0, value,
                               ObjectGuid(), NULL, word);
        CHECK(registry.Dispatch<DummyEffectHook>(kGuardian, ctx).IsReturn());
        CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
        CHECK_EQ(value, int32(0));
        CHECK_EQ(word, int32(0));
    }

    // The spell has no other effect: a call for one goes on to the engine.
    KnowingCreature holy(5);
    holy.Know(kHolyShock);
    for (SpellEffectIndex index : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        DummyEffectContext ctx(holy, &holy, NULL, NULL, SpellRow(row, kGuardian), index, value, ObjectGuid(), NULL,
                               word);
        CHECK(registry.Dispatch<DummyEffectHook>(kGuardian, ctx).IsContinue());
    }
}
