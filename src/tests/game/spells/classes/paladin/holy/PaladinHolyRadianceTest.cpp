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

/// Tests of spells/classes/paladin/holy/HolyRadiance.cpp: the five rows it registers (the tick on 82327, the target
/// count and the done share on 82327 and on its pulse 86452), in the game's table and the golden too, the share each
/// ally takes past six (HolyRadianceShare: the whole up to six, 6 / n above), what the count rows write into the cast's
/// word and leave alone, what the done rows do with the word set, unset and at the edges (1, 6, 7, 8 and 12 allies),
/// and what the tick row does for an effect that is none of its and for an aura with no paladin. The heals and the
/// pulses in play, with three and with eight allies, are scenario 2041's (a unit test builds no map for a sight line).

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/HolyRadiance.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstddef>
#include <list>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const kHolyRadiance = 82327;
    uint32 const kHolyRadiancePulse = 86452;

    /// A bare creature that can be made dead: the update fields and no world, as BareCreature has.
    class DeadCreature : public BareCreature
    {
        public:
            void Die()
            {
                m_deathState = DEAD;
            }
    };

    /// The done multiplier the done row of `spellId` leaves from 1, for a cast whose word holds `word` (no word at all
    /// when `withWord` is false: a call that passes none).
    float DoneWith(SpellHandlerRegistry& registry, uint32 spellId, int32 word, bool withWord)
    {
        BareCreature paladin;
        paladin.Be(50249, 3);
        BareCreature ally;
        ally.Be(50249, 2);
        SpellRowStorage storage;
        float done = 1.0f;
        int32 castWord = word;
        DamageDoneContext ctx(paladin, ally, SpellRow(storage, spellId), HEAL, done, withWord ? &castWord : NULL);
        CHECK(registry.Dispatch<DamageDoneHook>(spellId, ctx).IsContinue());
        return done;
    }
}

TEST(PaladinHolyRadiance_TheFileHoldsItsFiveRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterHolyRadiance(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    // The cast has the tick, the count and the share; the pulse the count and the share, and no tick row of its own.
    CHECK(registry.Find<PeriodicTickHook>(kHolyRadiance) != NULL);
    CHECK(registry.Find<PeriodicTickHook>(kHolyRadiancePulse) == NULL);
    for (uint32 spellId : { kHolyRadiance, kHolyRadiancePulse })
    {
        CHECK(registry.Find<SelectTargetsHook>(spellId) != NULL);
        CHECK(registry.Find<DamageDoneHook>(spellId) != NULL);
        CHECK(game.Find<SelectTargetsHook>(spellId) == registry.Find<SelectTargetsHook>(spellId));
        CHECK(game.Find<DamageDoneHook>(spellId) == registry.Find<DamageDoneHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), spellId)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
    }
    CHECK(game.Find<PeriodicTickHook>(kHolyRadiance) == registry.Find<PeriodicTickHook>(kHolyRadiance));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), kHolyRadiance)));
}

TEST(PaladinHolyRadiance_TheShareIsWholeUpToSixAndSixOverTheCountPastIt)
{
    CHECK_EQ(Paladin::HOLY_RADIANCE_FULL_TARGETS, uint32(6));
    CHECK(Paladin::HolyRadianceShare(1) == 1.0f);
    CHECK(Paladin::HolyRadianceShare(6) == 1.0f);
    CHECK(Paladin::HolyRadianceShare(7) == 6.0f / 7.0f);
    CHECK(Paladin::HolyRadianceShare(8) == 0.75f);
    CHECK(Paladin::HolyRadianceShare(12) == 0.5f);
    // No count is the whole heal.
    CHECK(Paladin::HolyRadianceShare(0) == 1.0f);
}

TEST(PaladinHolyRadiance_TheDoneRowsTakeTheShareTheCastsWordLeavesEachAlly)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterHolyRadiance(registry);

    for (uint32 spellId : { kHolyRadiance, kHolyRadiancePulse })
    {
        // 1, 6, 7, 8 and 12 allies healed: the whole up to six, then 6 / n of it.
        CHECK(DoneWith(registry, spellId, 1, true) == 1.0f);
        CHECK(DoneWith(registry, spellId, 6, true) == 1.0f);
        CHECK(DoneWith(registry, spellId, 7, true) == 6.0f / 7.0f);
        CHECK(DoneWith(registry, spellId, 8, true) == 0.75f);
        CHECK(DoneWith(registry, spellId, 12, true) == 0.5f);
        // A word that holds nothing (no count written) and a call that passes none heal in full.
        CHECK(DoneWith(registry, spellId, 0, true) == 1.0f);
        CHECK(DoneWith(registry, spellId, 0, false) == 1.0f);
    }
}

TEST(PaladinHolyRadiance_TheCountRowsWriteTheAlliesTheEngineWouldHealIntoTheCastsWord)
{
    // The row counts what the engine will heal: the dead, an empty entry and a unit the caster cannot see (a unit that
    // is in no world has no sight line to him) are not counted, the caster himself always is (Spell::CheckTarget never
    // tests him). The count goes to the cast's word and the list stays as it was. A count of eight allies in sight is
    // scenario 2041's.
    SpellHandlerRegistry registry;
    Paladin::RegisterHolyRadiance(registry);
    SpellRowStorage storage;
    BareCreature paladin;
    paladin.Be(50249, 3);
    BareCreature distant;
    distant.Be(50249, 4);
    DeadCreature dead;
    dead.Be(50249, 5);
    dead.Die();

    for (uint32 spellId : { kHolyRadiance, kHolyRadiancePulse })
    {
        // The first heal's list is effect 1's, the pulse's effect 0's
        SpellEffectIndex const own = spellId == kHolyRadiance ? EFFECT_INDEX_1 : EFFECT_INDEX_0;
        SpellEffectIndex const other = spellId == kHolyRadiance ? EFFECT_INDEX_0 : EFFECT_INDEX_1;
        SpellEntry const& spell = SpellRow(storage, spellId);
        std::list<Unit*> targets;
        targets.push_back(&distant);
        targets.push_back(&dead);
        targets.push_back(NULL);
        targets.push_back(&paladin);
        uint32 maxTargets = 0;

        int32 word = 0;
        SelectTargetsContext counted(paladin, spell, own, TARGET_ALL_FRIENDLY_UNITS_IN_AREA, targets, maxTargets, NULL,
                                     NULL, 0.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(spellId, counted).IsContinue());
        CHECK_EQ(word, 1);
        CHECK_EQ(targets.size(), std::size_t(4));
        CHECK_EQ(maxTargets, uint32(0));

        // The destination's call (the first of an effect's two target modes) fills no unit: a list with no ally writes
        // nothing, so the later fill's count stands
        std::list<Unit*> none;
        SelectTargetsContext destination(paladin, spell, own, TARGET_DUELVSPLAYER_COORDINATES, none, maxTargets, NULL,
                                         NULL, 0.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(spellId, destination).IsContinue());
        CHECK_EQ(word, 1);

        // Another effect's list is none of the row's: the word stays
        word = 5;
        SelectTargetsContext otherEffect(paladin, spell, other, TARGET_ALL_FRIENDLY_UNITS_IN_AREA, targets, maxTargets,
                                         NULL, NULL, 0.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(spellId, otherEffect).IsContinue());
        CHECK_EQ(word, 5);

        // A context built with no word (a unit test's) keeps nothing and does not fail
        SelectTargetsContext noWord(paladin, spell, own, TARGET_ALL_FRIENDLY_UNITS_IN_AREA, targets, maxTargets);
        CHECK(registry.Dispatch<SelectTargetsHook>(spellId, noWord).IsContinue());
    }
}

TEST(PaladinHolyRadiance_TheTickRowCastsNothingForAnEffectItIsNotAndForAnAuraWithNoPaladin)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterHolyRadiance(registry);
    SpellRowStorage storage;
    SpellEntry const& cast = SpellRow(storage, kHolyRadiance);
    BareCreature paladin;
    paladin.Be(50249, 3);
    BareCreature friendUnit;
    friendUnit.Be(50249, 2);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    uint32 amount = 1;

    // Effect 1 (the heal) and effect 2 (the energize) are no tick of the aura: the row leaves them to the engine
    PeriodicTickContext heal(friendUnit, &paladin, cast, EFFECT_INDEX_1, AuraHandle(holder), amount, true);
    CHECK(registry.Dispatch<PeriodicTickHook>(kHolyRadiance, heal).IsContinue());
    PeriodicTickContext energize(friendUnit, &paladin, cast, EFFECT_INDEX_2, AuraHandle(holder), amount, true);
    CHECK(registry.Dispatch<PeriodicTickHook>(kHolyRadiance, energize).IsContinue());

    // An aura whose paladin cannot be found is left to the engine as well
    PeriodicTickContext orphan(friendUnit, NULL, cast, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(registry.Dispatch<PeriodicTickHook>(kHolyRadiance, orphan).IsContinue());

    // The aura's own tick (effect 0) ends the tick; a context built with no aura casts nothing, so no holder lands on
    // either unit (the pulse in play is scenario 2041's)
    PeriodicTickContext tick(friendUnit, &paladin, cast, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(registry.Dispatch<PeriodicTickHook>(kHolyRadiance, tick).IsReturn());
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    CHECK(friendUnit.Auras().GetSpellAuraHolderMap().empty());
}
