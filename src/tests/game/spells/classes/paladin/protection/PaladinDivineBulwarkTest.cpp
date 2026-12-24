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

/// The numbers behind the block chance of a mastery (Player::UpdateBlockPercentage): Divine Bulwark's coefficient of
/// 2.25 a point on effect 0 (aura 51), none on its dummy effect (225 is text only), the warrior's Critical Block 1.5
/// on effects 0 (aura 253) and 1 (aura 51), and the amount that keeps its fraction: 8 points of the Mastery passive
/// and 412 rating (179.28 a point at level 85) are 10.298 points, 23.17 percent and not the whole 23. The block sum of
/// the player is scenario 2197's; it is read in play.

#include <cmath>

#include "support/TestHarness.h"
#include "combat/SpellBonus.h"
#include "data/dbc/DBCStructure.h"
#include "spells/data/SpellMgr.h"

namespace
{
    bool Near(float a, float b, float tolerance)
    {
        return std::fabs(a - b) <= tolerance;
    }

    /// A Spell.dbc row as the loader makes it (SpellEntry has no default constructor), with its id and AttributesEx8.
    struct MasteryRow
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];

        MasteryRow(uint32 id, uint32 attributesEx8) : bytes()
        {
            SpellEntry* row = reinterpret_cast<SpellEntry*>(bytes);
            row->ID = id;
            row->AttributesExH = attributesEx8;
        }

        SpellEntry const* Get() const
        {
            return reinterpret_cast<SpellEntry const*>(bytes);
        }
    };

    SpellEffectEntry AuraEffect(uint32 aura, int32 basePoints, float coefficient)
    {
        SpellEffectEntry row = {};
        row.Effect = SPELL_EFFECT_APPLY_AURA;
        row.EffectAura = aura;
        row.EffectBasePoints = basePoints;
        row.EffectBonusCoefficient = coefficient;
        return row;
    }

    /// The masteries' AttributesEx8: 0x20000000 and 0x2000.
    uint32 const kMastery = 0x20002000;

    /// 8 points of the Mastery passive and 412 rating at 179.28 a point.
    float const kPoints = 8.0f + 412.0f / 179.28f;
}

TEST(PaladinDivineBulwark_TheBlockKeepsItsFractionOfThePoints)
{
    CHECK(Near(kPoints, 10.298f, 1e-3f));
    float const amount = Combat::MasteryAmount(2.25f, kPoints);
    CHECK(Near(amount, 23.1705f, 1e-3f));
    CHECK_EQ(int32(amount), int32(23));
    CHECK_EQ(int32(std::lround(amount * 100.0f)), int32(2317));
}

TEST(PaladinDivineBulwark_TenPointsThreeGiveTheClientsTwentyThreePointOneSevenFive)
{
    CHECK(Near(Combat::MasteryAmount(2.25f, 10.3f), 23.175f, 1e-4f));
}

TEST(PaladinDivineBulwark_TheCoefficientIsEffectZeroAndNotTheDummy)
{
    MasteryRow const bulwark(76671, kMastery);
    SpellEffectEntry const block = AuraEffect(SPELL_AURA_MOD_BLOCK_CHANCE_PERCENT, 0, 2.25f);
    SpellEffectEntry const dummy = AuraEffect(SPELL_AURA_DUMMY, 225, 0.0f);

    CHECK(MasteryCoefficient(bulwark.Get(), &block) == 2.25f);
    CHECK(MasteryCoefficient(bulwark.Get(), &dummy) == 0.0f);
}

TEST(PaladinDivineBulwark_TheWarriorsCriticalBlockHoldsOneAndAHalfOnBothEffects)
{
    MasteryRow const criticalBlock(76857, kMastery);
    SpellEffectEntry const criticalChance = AuraEffect(AuraType(253), 0, 1.5f);
    SpellEffectEntry const block = AuraEffect(SPELL_AURA_MOD_BLOCK_CHANCE_PERCENT, 0, 1.5f);

    CHECK(MasteryCoefficient(criticalBlock.Get(), &criticalChance) == 1.5f);
    CHECK(MasteryCoefficient(criticalBlock.Get(), &block) == 1.5f);
    // 8 points of the warrior's passive are 12 percent exactly, and with ten points more
    // (1793 rating, 18.0011 points) 27.0017
    CHECK(Near(Combat::MasteryAmount(1.5f, 8.0f), 12.0f, 1e-5f));
    CHECK(Near(Combat::MasteryAmount(1.5f, 18.0011f), 27.0017f, 1e-3f));
}

TEST(PaladinDivineBulwark_AnOrdinaryBlockAuraHasNoCoefficient)
{
    MasteryRow const shieldSpecialization(12345, 0);
    SpellEffectEntry const block = AuraEffect(SPELL_AURA_MOD_BLOCK_CHANCE_PERCENT, 5, 0.0f);

    CHECK(MasteryCoefficient(shieldSpecialization.Get(), &block) == 0.0f);
}
