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

/// Tests of the leaves of the warlock's infernal (pets/Infernal.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/classes/warlock/pets/Doomguard.h"
#include "spells/classes/warlock/pets/Infernal.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <vector>

using namespace WarlockTests;

namespace
{
    uint32 const SUMMON_INFERNAL = 1122;

    Warlock::BaneCandidate Candidate(float distance, bool holdsBane)
    {
        Warlock::BaneCandidate candidate;
        candidate.distance = distance;
        candidate.holdsBane = holdsBane;
        return candidate;
    }

    uint32 const INFERNAL = 89;

    uint32 const DOOMGUARD = 11859;

    uint32 const TAMED_PET_PASSIVE_OF_FAMILY_19 = 96101;
}

TEST(WarlockGuardians_TheFilesHoldTheirRowsAndRegisterTheirAIs)
{
    // The Infernal: the effect-value row of 1122; the Doomguard: no row. Each file registers its creature AI by the name
    // the world's AIName column gives its creature.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterInfernal(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterDoomguard(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(SUMMON_INFERNAL) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(SUMMON_INFERNAL) == registry.Find<EffectValueHook>(SUMMON_INFERNAL));

    // Summon Doomguard (18540, 60478) and the Banes hold none of the Infernal's rows.
    CHECK(game.Find<EffectValueHook>(18540) == NULL);
    CHECK(game.Find<EffectValueHook>(60478) == NULL);
    CHECK(game.Find<EffectValueHook>(BANE_OF_DOOM) == NULL);

    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    CHECK(ais.HasItem("InfernalAI"));
    CHECK(ais.HasItem("DoomguardAI"));

    // A second registration adds neither AI again.
    std::size_t const known = ais.GetRegisteredItems().size();
    SpellHandlerRegistry again;
    CHECK_EQ(Warlock::RegisterInfernal(again), uint32(1));
    CHECK_EQ(Warlock::RegisterDoomguard(again), uint32(0));
    CHECK_EQ(ais.GetRegisteredItems().size(), known);
}

TEST(WarlockGuardians_AGuardianIsDrawnToBaneOfAgonyAndBaneOfDoomOnly)
{
    CHECK(Warlock::IsGuardianBane(BANE_OF_AGONY));
    CHECK(Warlock::IsGuardianBane(BANE_OF_DOOM));

    // Bane of Havoc (80240), Summon Doomguard (18540), Corruption (172), the ids beside the two and one no table holds.
    for (uint32 spellId : { BANE_OF_HAVOC, 18540u, 172u, 979u, 981u, 602u, 604u, 12345u, 0u })
    {
        CHECK(!Warlock::IsGuardianBane(spellId));
    }
    CHECK_EQ(Warlock::GUARDIAN_BANE_RANGE, 40.0f);
}

TEST(WarlockGuardians_TheNearestHolderOfTheBaneWithinRangeIsPicked)
{
    float const range = Warlock::GUARDIAN_BANE_RANGE;

    // Nobody around: none.
    CHECK_EQ(Warlock::NearestBaneHolder(std::vector<Warlock::BaneCandidate>(), range), -1);

    // A holder 25 yards away beside a nearer unit that holds nothing (the Camel the Infernal landed beside): the holder.
    std::vector<Warlock::BaneCandidate> units;
    units.push_back(Candidate(2.0f, false));
    units.push_back(Candidate(25.0f, true));
    CHECK_EQ(Warlock::NearestBaneHolder(units, range), 1);

    // Two holders: the nearer, whichever stands first.
    units.push_back(Candidate(12.0f, true));
    CHECK_EQ(Warlock::NearestBaneHolder(units, range), 2);
    units.insert(units.begin(), Candidate(30.0f, true));
    CHECK_EQ(Warlock::NearestBaneHolder(units, range), 3);

    // Two at the same distance: the first.
    std::vector<Warlock::BaneCandidate> tied;
    tied.push_back(Candidate(10.0f, true));
    tied.push_back(Candidate(10.0f, true));
    CHECK_EQ(Warlock::NearestBaneHolder(tied, range), 0);

    // The range is inclusive at 40 yards and no farther.
    std::vector<Warlock::BaneCandidate> distant;
    distant.push_back(Candidate(40.0f, true));
    CHECK_EQ(Warlock::NearestBaneHolder(distant, range), 0);
    distant[0].distance = 40.01f;
    CHECK_EQ(Warlock::NearestBaneHolder(distant, range), -1);

    // A holder out of range does not hide a unit in range that holds it too.
    distant.push_back(Candidate(39.0f, true));
    CHECK_EQ(Warlock::NearestBaneHolder(distant, range), 1);

    // Nothing holds the Bane: none.
    std::vector<Warlock::BaneCandidate> none;
    none.push_back(Candidate(1.0f, false));
    none.push_back(Candidate(5.0f, false));
    CHECK_EQ(Warlock::NearestBaneHolder(none, range), -1);
}

TEST(WarlockGuardians_TheBaneTargetComesBeforeTheOwnersVictim)
{
    // hasVictim, victimHoldsBane, baneHolderFound, ownerHasVictim.
    // A victim that holds the Bane is kept, whatever else stands.
    CHECK(Warlock::ChooseGuardianTarget(true, true, true, true) == Warlock::GUARDIAN_KEEPS_VICTIM);
    CHECK(Warlock::ChooseGuardianTarget(true, true, false, false) == Warlock::GUARDIAN_KEEPS_VICTIM);

    // A victim that holds none gives way to a unit that does: the Bane target over the owner's victim and over the unit
    // the guardian landed beside.
    CHECK(Warlock::ChooseGuardianTarget(true, false, true, true) == Warlock::GUARDIAN_TAKES_BANE_TARGET);
    CHECK(Warlock::ChooseGuardianTarget(true, false, true, false) == Warlock::GUARDIAN_TAKES_BANE_TARGET);

    // With no victim the Bane target comes before the owner's victim.
    CHECK(Warlock::ChooseGuardianTarget(false, false, true, true) == Warlock::GUARDIAN_TAKES_BANE_TARGET);
    CHECK(Warlock::ChooseGuardianTarget(false, false, true, false) == Warlock::GUARDIAN_TAKES_BANE_TARGET);

    // No Bane target: a victim is kept, else the owner's victim is taken, else the guardian follows.
    CHECK(Warlock::ChooseGuardianTarget(true, false, false, true) == Warlock::GUARDIAN_KEEPS_VICTIM);
    CHECK(Warlock::ChooseGuardianTarget(true, false, false, false) == Warlock::GUARDIAN_KEEPS_VICTIM);
    CHECK(Warlock::ChooseGuardianTarget(false, false, false, true) == Warlock::GUARDIAN_TAKES_OWNERS_VICTIM);
    CHECK(Warlock::ChooseGuardianTarget(false, false, false, false) == Warlock::GUARDIAN_FOLLOWS);
}

TEST(WarlockGuardians_ACastOfSummonInfernalMakesOneInfernal)
{
    // The summon effect's value (85 at level 85: the effect's 50 base points and one for each level above its level 50) is a count to the
    // summon, so it is one whatever it is; the trigger effect of Infernal Awakening keeps its value.
    CHECK_EQ(Warlock::InfernalSummonValue(SPELL_EFFECT_SUMMON, 85), 1);
    CHECK_EQ(Warlock::InfernalSummonValue(SPELL_EFFECT_SUMMON, 51), 1);
    CHECK_EQ(Warlock::InfernalSummonValue(SPELL_EFFECT_SUMMON, 0), 1);
    CHECK_EQ(Warlock::InfernalSummonValue(SPELL_EFFECT_TRIGGER_SPELL, 85), 85);
    CHECK_EQ(Warlock::InfernalSummonValue(SPELL_EFFECT_TRIGGER_SPELL, 0), 0);
    CHECK_EQ(Warlock::InfernalSummonValue(0, 7), 7);
}

TEST(WarlockGuardians_OnlyAGuardianPetTakesTheGuardianAIs)
{
    // PetAI's constructor needs a Pet: the Infernal (89) and the Doomguard (11859) take their AIs as a Pet only. A wild
    // summon of the entry (Inferno 33679 makes creature 89 a TemporarySummon) keeps the selector's other choices.
    uint32 const infernal = 89;
    uint32 const doomguard = 11859;
    CHECK_EQ(Warlock::GuardianAIPermit(true, infernal, infernal), int(PERMIT_BASE_SPECIAL));
    CHECK_EQ(Warlock::GuardianAIPermit(true, doomguard, doomguard), int(PERMIT_BASE_SPECIAL));
    CHECK_EQ(Warlock::GuardianAIPermit(false, infernal, infernal), int(PERMIT_BASE_NO));
    CHECK_EQ(Warlock::GuardianAIPermit(false, doomguard, doomguard), int(PERMIT_BASE_NO));
    CHECK_EQ(Warlock::GuardianAIPermit(true, 90, infernal), int(PERMIT_BASE_NO));
    CHECK_EQ(Warlock::GuardianAIPermit(true, infernal, doomguard), int(PERMIT_BASE_NO));
}

TEST(WarlockMastery_TheInfernalAndTheDoomguardHoldTheDoomguardFamilysPassiveAndNoOtherCreatureDoes)
{
    CHECK_EQ(Warlock::GuardianMasteryPassive(INFERNAL), TAMED_PET_PASSIVE_OF_FAMILY_19);
    CHECK_EQ(Warlock::GuardianMasteryPassive(DOOMGUARD), TAMED_PET_PASSIVE_OF_FAMILY_19);

    // The Felguard (17252), the Imp (416), the Voidwalker (1860), the Succubus (1863), the Felhunter (417), the entries
    // beside the two guardians and no creature are none.
    for (uint32 entry : { 17252u, 416u, 1860u, 1863u, 417u, 88u, 90u, 11858u, 11860u, 0u })
    {
        CHECK_EQ(Warlock::GuardianMasteryPassive(entry), uint32(0));
    }
}

TEST(WarlockMastery_AGuardianCastsItsPassiveOnceWhileAliveForAWarlockPlayer)
{
    // The first update of a live guardian whose owner is a warlock player: the cast.
    CHECK(Warlock::GuardianCastsPassive(false, true, true));

    // Any later update: the flag is set, so no second holder.
    CHECK(!Warlock::GuardianCastsPassive(true, true, true));
    CHECK(!Warlock::GuardianCastsPassive(true, true, false));

    // A dead guardian and a guardian whose owner is no warlock player (another class, a creature, none) cast nothing.
    CHECK(!Warlock::GuardianCastsPassive(false, false, true));
    CHECK(!Warlock::GuardianCastsPassive(false, true, false));
    CHECK(!Warlock::GuardianCastsPassive(false, false, false));
    CHECK(!Warlock::GuardianCastsPassive(true, false, true));
    CHECK(!Warlock::GuardianCastsPassive(true, false, false));
}
