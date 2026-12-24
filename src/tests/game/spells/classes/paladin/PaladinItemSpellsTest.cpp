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

/// Tests of spells/classes/paladin/ItemSpells.cpp: the fourteen on-proc rows and Blessing of Faith's dummy-effect row
/// it registers, in the game's table too, and the maps and limits its bodies read: Holy Power's and Blessing of Faith's
/// buff by class, the Ashtongue talisman's cast by proc spell, Heartpierce's buff by power, the charged trinkets'
/// charge and release, the motes' release stack and the released strikes that grant no mote. The casts, the charge
/// cooldown and the proc rows' filters are scenarios 2210 to 2212.

#include "support/TestHarness.h"
#include "spells/classes/paladin/ItemSpells.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/OnProcHook.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"

#include <cstddef>

namespace
{
    uint32 const ITEM_AURAS[] = { 28789, 40470, 64890, 71406, 71545, 71880, 71892,
                                  37705, 60510, 37657, 54841, 67712, 67758, 40971 };
}

TEST(PaladinItemSpells_TheFileHoldsItsFifteenRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterItemSpells(registry), uint32(15));
    CHECK_EQ(registry.Count(), std::size_t(15));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(14));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK(registry.Find<DummyEffectHook>(37877) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<DummyEffectHook>(37877) == registry.Find<DummyEffectHook>(37877));
    for (uint32 spellId : ITEM_AURAS)
    {
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
    }
    // The two ranks of a trinket share a body, as do the four charged trinkets; the charges hold no row.
    CHECK(registry.Find<OnProcHook>(71545) == registry.Find<OnProcHook>(71406));
    CHECK(registry.Find<OnProcHook>(71892) == registry.Find<OnProcHook>(71880));
    CHECK(registry.Find<OnProcHook>(54841) == registry.Find<OnProcHook>(37657));
    CHECK(registry.Find<OnProcHook>(67758) == registry.Find<OnProcHook>(37657));
    CHECK(registry.Find<OnProcHook>(37658) == NULL);
}

TEST(PaladinItemSpells_HolyPowerBuffsByTheClassOfTheUnitHealed)
{
    struct ClassBuff { uint8 classId; uint32 buff; };
    ClassBuff const buffs[] =
    {
        { CLASS_PALADIN, 28795 }, { CLASS_PRIEST, 28795 }, { CLASS_SHAMAN, 28795 }, { CLASS_DRUID, 28795 },
        { CLASS_MAGE, 28793 }, { CLASS_WARLOCK, 28793 }, { CLASS_HUNTER, 28791 }, { CLASS_ROGUE, 28791 },
        { CLASS_WARRIOR, 28790 }, { CLASS_DEATH_KNIGHT, 0 },
    };
    for (ClassBuff const& buff : buffs)
    {
        CHECK_EQ(Paladin::HolyPowerBuff(buff.classId), buff.buff);
    }
}

TEST(PaladinItemSpells_BlessingOfFaithBuffsByTheClassOfTheTarget)
{
    CHECK_EQ(Paladin::BlessingOfFaithBuff(CLASS_DRUID), uint32(37878));
    CHECK_EQ(Paladin::BlessingOfFaithBuff(CLASS_PALADIN), uint32(37879));
    CHECK_EQ(Paladin::BlessingOfFaithBuff(CLASS_PRIEST), uint32(37880));
    CHECK_EQ(Paladin::BlessingOfFaithBuff(CLASS_SHAMAN), uint32(37881));
    CHECK_EQ(Paladin::BlessingOfFaithBuff(CLASS_WARRIOR), uint32(0));
    CHECK_EQ(Paladin::BlessingOfFaithBuff(CLASS_MAGE), uint32(0));
}

TEST(PaladinItemSpells_TheTalismanCastsByTheHealOrTheJudgement)
{
    for (uint32 heal : { 635u, 19750u })
    {
        CHECK_EQ(Paladin::TalismanOfZealCast(heal).spellId, uint32(40471));
        CHECK(Paladin::TalismanOfZealCast(heal).chance == 15.0f);
    }
    // Every Judgement, the one of the seals of Insight and Justice (54158) included.
    for (uint32 judgement : { 20187u, 31804u, 54158u })
    {
        CHECK_EQ(Paladin::TalismanOfZealCast(judgement).spellId, uint32(40472));
        CHECK(Paladin::TalismanOfZealCast(judgement).chance == 50.0f);
    }
    // The Judgement's own cast (20271), Divine Light (82326) and no spell at all cast nothing.
    for (uint32 other : { 20271u, 82326u, 35395u, 0u })
    {
        CHECK_EQ(Paladin::TalismanOfZealCast(other).spellId, uint32(0));
    }
}

TEST(PaladinItemSpells_HeartpierceCastsTheBuffOfThePowerAndTheRank)
{
    CHECK_EQ(Paladin::HeartpierceBuff(71880, POWER_ENERGY), uint32(71882));
    CHECK_EQ(Paladin::HeartpierceBuff(71880, POWER_RAGE), uint32(71883));
    CHECK_EQ(Paladin::HeartpierceBuff(71880, POWER_MANA), uint32(71881));
    CHECK_EQ(Paladin::HeartpierceBuff(71892, POWER_ENERGY), uint32(71887));
    CHECK_EQ(Paladin::HeartpierceBuff(71892, POWER_RAGE), uint32(71886));
    CHECK_EQ(Paladin::HeartpierceBuff(71892, POWER_MANA), uint32(71888));
    CHECK_EQ(Paladin::HeartpierceBuff(71880, POWER_RUNIC_POWER), uint32(0));
}

TEST(PaladinItemSpells_TheChargedTrinketsNameTheirChargeAndRelease)
{
    Paladin::ChargedTrinket const wanted[] =
    {
        { 37657, 37658, 37661 }, { 54841, 54842, 54843 }, { 67712, 67713, 67714 }, { 67758, 67759, 67760 },
    };
    for (Paladin::ChargedTrinket const& trinket : wanted)
    {
        Paladin::ChargedTrinket const* found = Paladin::FindChargedTrinket(trinket.aura);
        REQUIRE(found != NULL);
        CHECK_EQ(found->charge, trinket.charge);
        CHECK_EQ(found->release, trinket.release);
    }
    CHECK(Paladin::FindChargedTrinket(37705) == NULL);
}

TEST(PaladinItemSpells_TheMotesReleaseAtTheLimitAndOneFewerForTheHeroicAndTheStrikeGrantsNone)
{
    CHECK_EQ(Paladin::MoteReleaseStack(71406, 8), uint32(8));
    CHECK_EQ(Paladin::MoteReleaseStack(71545, 8), uint32(7));
    CHECK(Paladin::IsManifestAnger(71433));
    CHECK(Paladin::IsManifestAnger(71434));
    CHECK(!Paladin::IsManifestAnger(71432));
    CHECK(!Paladin::IsManifestAnger(35395));
    CHECK(!Paladin::IsManifestAnger(0));
}
