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

/// Tests of deathknight/unholy/Diseases.cpp: the rows of the seven strikes,
/// the multiplier, the count on a target with no aura and the two diseases Blood Boil asks for.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/Diseases.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DamageDoneHook.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"

#include <cmath>
#include <cstddef>
#include <utility>

TEST(DeathKnightDiseases_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterDiseases(registry), uint32(7));
    CHECK_EQ(registry.Count(), std::size_t(7));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(7));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 45902u, 66215u, 49020u, 66198u, 55050u, 50463u, 61895u })
    {
        CHECK(registry.Find<DamageDoneHook>(spellId) != NULL);
        CHECK(game.Find<DamageDoneHook>(spellId) == registry.Find<DamageDoneHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
    }
}

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // Puts a holder of `spellId` with no effect and no caster in `unit`'s holder map; a bare creature's guid is empty,
    // so the holder is that creature's own.
    void HoldAura(Unit& unit, uint32 spellId, HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        unit.Auras().GetSpellAuraHolderMap().insert(
            std::make_pair(spellId, reinterpret_cast<SpellAuraHolder*>(storage.bytes)));
    }
}

TEST(DeathKnightDiseases_EachDiseaseAddsTheStrikesShare)
{
    // Blood Strike holds 125 (tenths of a percent), Obliterate 25 (twice the share), Heart Strike 15 (whole).
    CHECK(DeathKnight::DiseaseStrikeMultiplier(0, 125, 10.0f) == 1.0f);
    CHECK(DeathKnight::DiseaseStrikeMultiplier(2, 125, 10.0f) == 1.25f);
    CHECK(DeathKnight::DiseaseStrikeMultiplier(2, 25, 2.0f) == 1.25f);
    CHECK(DeathKnight::DiseaseStrikeMultiplier(2, 15, 1.0f) == 1.3f);
}

TEST(DeathKnightDiseases_TheTierEightBonusRaisesEachShare)
{
    // 12.5% a disease becomes 15% with the set's 20, and stays 12.5% with none.
    CHECK(std::fabs(DeathKnight::DiseaseStrikeMultiplier(2, 125, 10.0f, 20) - 1.3f) < 0.0001f);
    CHECK(DeathKnight::DiseaseStrikeMultiplier(2, 125, 10.0f, 0) == 1.25f);
}

TEST(DeathKnightDiseases_ATargetWithNoAuraHoldsNone)
{
    BareCreature knight;
    BareCreature target;
    CHECK_EQ(DeathKnight::OwnDiseases(knight, target), uint32(0));
    CHECK(!DeathKnight::HasOwnPlagueOrFever(knight, target));
}

TEST(DeathKnightDiseases_OnlyHisBloodPlagueOrFrostFeverIsAPlagueOrFever)
{
    BareCreature knight;
    // Ebon Plague alone is neither
    BareCreature plagued;
    HolderStorage ebon;
    HoldAura(plagued, 65142, ebon);
    CHECK(!DeathKnight::HasOwnPlagueOrFever(knight, plagued));
    for (uint32 disease : { 55078u, 55095u })
    {
        BareCreature target;
        HolderStorage storage;
        HoldAura(target, disease, storage);
        CHECK(DeathKnight::HasOwnPlagueOrFever(knight, target));
        // another knight's is not his
        BareCreature other;
        other.SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_PLAYER, uint32(2)));
        CHECK(!DeathKnight::HasOwnPlagueOrFever(other, target));
    }
}
