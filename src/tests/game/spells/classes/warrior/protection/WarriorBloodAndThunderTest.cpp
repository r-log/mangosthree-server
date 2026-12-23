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

/// Tests of warrior/protection/BloodAndThunder.cpp: its one after-hit row on Thunder Clap (6343), in the game's table
/// and the golden too; the two leaves of the roll (made at the first hit of a cast and only with his Rend in reach, and
/// the answer one word keeps for the cast's later hits); the first-of-cast rule the row reads its words by (two hits of
/// one cast in one update roll once, a later update rolls again); and the row run on bare units: a warrior with no
/// rank, a heal, and a warrior with a rank and no Rend in reach cast nothing and roll nothing, the words keeping the
/// cast. The Rend's cast and the roll's draw need a live world: scenario 1964 records the spread to three Camels, the
/// roll that fails and the cast with no Rend.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/BloodAndThunder.h"
#include "spells/classes/warrior/arms/ArmsShared.h"
#include "spells/classes/warrior/arms/Rend.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI. The holders HoldAura put in the
    // holder map are the test's own storage and leave the map first.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its id, which the context names; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0: the aura handle reads its script words there.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(WarriorBloodAndThunder_TheFileHoldsOneAfterHitRowOnThunderClapInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterBloodAndThunder(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterHitHook>(Warrior::THUNDER_CLAP) != NULL);
    CHECK(game.Find<AfterHitHook>(Warrior::THUNDER_CLAP) == registry.Find<AfterHitHook>(Warrior::THUNDER_CLAP));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), Warrior::THUNDER_CLAP)));
    CHECK(registry.Find<AfterHitHook>(Warrior::REND_BLEED) == NULL);
}

TEST(WarriorBloodAndThunder_TheRollIsMadeAtTheFirstHitOnlyAndOnlyWithHisRendInReach)
{
    CHECK(Warrior::BloodAndThunderRolls(true, true));
    CHECK(!Warrior::BloodAndThunderRolls(true, false));
    CHECK(!Warrior::BloodAndThunderRolls(false, true));
    CHECK(!Warrior::BloodAndThunderRolls(false, false));
}

TEST(WarriorBloodAndThunder_TheThirdWordKeepsTheFirstHitsAnswerForTheCastsLaterHits)
{
    // the first hit takes the roll's answer, whatever the word held before
    CHECK_EQ(Warrior::BloodAndThunderAnswer(true, 0, true), int32(1));
    CHECK_EQ(Warrior::BloodAndThunderAnswer(true, 1, true), int32(1));
    CHECK_EQ(Warrior::BloodAndThunderAnswer(true, 1, false), int32(0));
    CHECK_EQ(Warrior::BloodAndThunderAnswer(true, 0, false), int32(0));
    // a later hit keeps it, and a roll that was not asked for changes nothing
    CHECK_EQ(Warrior::BloodAndThunderAnswer(false, 1, false), int32(1));
    CHECK_EQ(Warrior::BloodAndThunderAnswer(false, 0, false), int32(0));
    CHECK_EQ(Warrior::BloodAndThunderAnswer(false, 0, true), int32(0));
    // a word that holds anything but 1 means no
    CHECK_EQ(Warrior::BloodAndThunderAnswer(false, 7, false), int32(0));
}

TEST(WarriorBloodAndThunder_TwoHitsOfOneCastInOneUpdateRollOnceAndALaterUpdateRollsAgain)
{
    int32 lastSpell = 0;
    int32 lastUpdate = 0;
    // the first hit of a Thunder Clap in the update 5000 is the first of its cast; the second hit of that cast, and the
    // first hit of a second Thunder Clap in the same update (the Retaliation case), are not
    CHECK(Warrior::FirstOfCast(lastSpell, lastUpdate, Warrior::CastKeyOf(Warrior::THUNDER_CLAP), 5000));
    CHECK(!Warrior::FirstOfCast(lastSpell, lastUpdate, Warrior::CastKeyOf(Warrior::THUNDER_CLAP), 5000));
    CHECK(!Warrior::FirstOfCast(lastSpell, lastUpdate, Warrior::CastKeyOf(Warrior::THUNDER_CLAP), 5000));
    // the next update is a new cast
    CHECK(Warrior::FirstOfCast(lastSpell, lastUpdate, Warrior::CastKeyOf(Warrior::THUNDER_CLAP), 5100));
    CHECK_EQ(lastSpell, int32(Warrior::THUNDER_CLAP));
    CHECK_EQ(lastUpdate, int32(5100));
}

TEST(WarriorBloodAndThunder_TheRowCastsAndRollsNothingWithNoRankNoRendInReachOrAHeal)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBloodAndThunder(registry);
    BareCreature warrior;
    BareCreature target;
    SpellRowStorage row;

    // no rank held: Continue, nothing cast
    AfterHitContext none(warrior, target, SpellRow(row, Warrior::THUNDER_CLAP), 5000, false, 0, 0, false);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<AfterHitHook>(Warrior::THUNDER_CLAP, none);
    CHECK(outcome.IsContinue());
    CHECK(!outcome.IsReturn());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // rank 2 held, a heal: Continue, the words untouched
    HolderStorage talent;
    SpellAuraHolder& holder = EmptyHolder(talent);
    warrior.HoldAura(Warrior::BLOOD_AND_THUNDER_RANK_2, holder);
    AfterHitContext heal(warrior, target, SpellRow(row, Warrior::THUNDER_CLAP), 5000, false, 0, 0, true);
    CHECK(registry.Dispatch<AfterHitHook>(Warrior::THUNDER_CLAP, heal).IsContinue());
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_0), int32(0));
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_2), int32(0));

    // rank 2 held, a hit with no Rend in reach (the bare unit stands in no world, so nothing is in reach): the cast is
    // keyed in the first two words, the roll is not made, the answer is no, and nothing is cast
    AfterHitContext hit(warrior, target, SpellRow(row, Warrior::THUNDER_CLAP), 5000, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(Warrior::THUNDER_CLAP, hit).IsContinue());
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_0), int32(Warrior::THUNDER_CLAP));
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_2), int32(0));
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    CHECK(warrior.Auras().GetSpellAuraHolderMap().size() == std::size_t(1));
}

TEST(WarriorBloodAndThunder_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::BLOOD_AND_THUNDER_RANK_1, uint32(84614));
    CHECK_EQ(Warrior::BLOOD_AND_THUNDER_RANK_2, uint32(84615));
    CHECK_EQ(Warrior::THUNDER_CLAP, uint32(6343));
    CHECK_EQ(Warrior::REND_BLEED, uint32(94009));
}
