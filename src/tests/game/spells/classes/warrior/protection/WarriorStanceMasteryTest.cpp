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

/// Tests of warrior/protection/StanceMastery.cpp: the three stance rows the file registers, in the game's table too; the
/// rage a stance change keeps with no spell (0), Stance Mastery (250), and Tactical Mastery's first (500) and second
/// (750) rank, each read from effect 0 of the spell in the store, the second rank replacing the first; and the rage held
/// to the cap, untouched under it. The spells are put into the stores with only the fields the file reads, and the spell
/// rows are taken out of the spell store again. Scenario 1810 records a warrior's rage through a stance change.

#include "support/TestHarness.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/StanceMastery.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/AuraApplyHook.h"

#include <cstddef>

namespace
{
    uint32 const STANCE_MASTERY = 12678;
    uint32 const TACTICAL_MASTERY_RANK_1 = 12295;
    uint32 const TACTICAL_MASTERY_RANK_2 = 12676;

    // The rage points of effect 0 in the client's data: 25, 25 and 50.
    struct MasterySpell
    {
        uint32 spellId;
        int32 points;
    };

    MasterySpell const MASTERIES[] =
    {
        { STANCE_MASTERY, 25 },
        { TACTICAL_MASTERY_RANK_1, 25 },
        { TACTICAL_MASTERY_RANK_2, 50 },
    };
    std::size_t const MASTERY_COUNT = sizeof(MASTERIES) / sizeof(MASTERIES[0]);

    ServerSpell s_spells[MASTERY_COUNT];
    SpellEffectEntry s_effects[MASTERY_COUNT];

    // Puts the three spells and their first effect into the stores, as the client's data holds them.
    void StoreMasteries()
    {
        static bool effectsAdded = false;
        for (std::size_t i = 0; i < MASTERY_COUNT; ++i)
        {
            s_spells[i].Entry().ID = MASTERIES[i].spellId;
            sSpellStore.SetEntry(MASTERIES[i].spellId, &s_spells[i].Entry());
            if (!effectsAdded)
            {
                s_effects[i] = SpellEffectEntry();
                s_effects[i].SpellID = MASTERIES[i].spellId;
                s_effects[i].EffectIndex = 0;
                s_effects[i].Effect = SPELL_EFFECT_APPLY_AURA;
                s_effects[i].EffectBasePoints = MASTERIES[i].points;
                AddSpellEffectEntry(&s_effects[i]);
            }
        }
        effectsAdded = true;
    }

    void ForgetMasteries()
    {
        for (std::size_t i = 0; i < MASTERY_COUNT; ++i)
        {
            sSpellStore.SetEntry(MASTERIES[i].spellId, NULL);
        }
    }

    // A creature with its update fields allocated and no world, map, template or AI, that knows the spells it was given.
    class KnowingCreature : public Creature
    {
        public:
            KnowingCreature() : m_stanceMastery(false), m_tactical1(false), m_tactical2(false)
            {
                _InitValues();
            }

            ~KnowingCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            bool HasSpell(uint32 spellId) const override
            {
                return (spellId == STANCE_MASTERY && m_stanceMastery) ||
                       (spellId == TACTICAL_MASTERY_RANK_1 && m_tactical1) ||
                       (spellId == TACTICAL_MASTERY_RANK_2 && m_tactical2);
            }

            void Learn(bool stanceMastery, bool tactical1, bool tactical2)
            {
                m_stanceMastery = stanceMastery;
                m_tactical1 = tactical1;
                m_tactical2 = tactical2;
            }

        private:
            bool m_stanceMastery;
            bool m_tactical1;
            bool m_tactical2;
    };
}

TEST(WarriorStanceMastery_TheFileHoldsItsThreeStanceRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterStanceMastery(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 stance : { WarriorTests::BATTLE_STANCE, WarriorTests::DEFENSIVE_STANCE, WarriorTests::BERSERKER_STANCE })
    {
        CHECK(registry.Find<AuraApplyHook>(stance) != NULL);
        CHECK(game.Find<AuraApplyHook>(stance) == registry.Find<AuraApplyHook>(stance));
    }
    CHECK(registry.Find<AuraApplyHook>(STANCE_MASTERY) == NULL);
}

TEST(WarriorStanceMastery_TheCapIsTenTimesWhatTheMasteriesKeep)
{
    StoreMasteries();
    // Nothing known keeps nothing; Stance Mastery 25 rage; Tactical Mastery's ranks add 25 and 50, the second replacing
    // the first; Tactical Mastery alone (no Stance Mastery) keeps only its own.
    CHECK_EQ(Warrior::StanceRageCap(false, 0), uint32(0));
    CHECK_EQ(Warrior::StanceRageCap(true, 0), uint32(250));
    CHECK_EQ(Warrior::StanceRageCap(true, 1), uint32(500));
    CHECK_EQ(Warrior::StanceRageCap(true, 2), uint32(750));
    CHECK_EQ(Warrior::StanceRageCap(false, 1), uint32(250));
    CHECK_EQ(Warrior::StanceRageCap(false, 2), uint32(500));

    // The same from what a unit knows (Unit::HasSpell); both ranks known read the second.
    KnowingCreature warrior;
    CHECK_EQ(Warrior::StanceRageCap(warrior), uint32(0));
    warrior.Learn(true, false, false);
    CHECK_EQ(Warrior::StanceRageCap(warrior), uint32(250));
    warrior.Learn(true, true, false);
    CHECK_EQ(Warrior::StanceRageCap(warrior), uint32(500));
    warrior.Learn(true, false, true);
    CHECK_EQ(Warrior::StanceRageCap(warrior), uint32(750));
    warrior.Learn(true, true, true);
    CHECK_EQ(Warrior::StanceRageCap(warrior), uint32(750));
    ForgetMasteries();

    // Without the spells in the store the cap is 0.
    CHECK_EQ(Warrior::StanceRageCap(true, 2), uint32(0));
}

TEST(WarriorStanceMastery_RageAboveTheCapIsSetToItAndRageUnderItIsLeft)
{
    CHECK_EQ(Warrior::StanceRageKept(1000, 0), uint32(0));
    CHECK_EQ(Warrior::StanceRageKept(1000, 250), uint32(250));
    CHECK_EQ(Warrior::StanceRageKept(1000, 500), uint32(500));
    CHECK_EQ(Warrior::StanceRageKept(1000, 750), uint32(750));
    CHECK_EQ(Warrior::StanceRageKept(251, 250), uint32(250));
    CHECK_EQ(Warrior::StanceRageKept(250, 250), uint32(250));
    CHECK_EQ(Warrior::StanceRageKept(249, 250), uint32(249));
    CHECK_EQ(Warrior::StanceRageKept(0, 250), uint32(0));
}
