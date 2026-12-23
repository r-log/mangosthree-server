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

/// Tests of priest/ItemSpells.cpp: the six proc rows it registers, in the game's table too, the proc spells the
/// Priest Tier 6 Trinket tells apart, the base points of the heals the item auras cast, and the events the rows
/// refuse: no unit healed (Greater Heal's Tier 3 bonus, the T10 bonus, Greater Heal Refund), a proc spell of the wrong
/// school (Frozen Shadoweave) or of neither list (the trinket), and a heal that leaves the unit short of full health
/// or finds it at full health (Greater Heal Refund). A cast needs a map, and the spell store of these tests holds none
/// of the spells the rows cast, so a proc a row accepts ends at the store check with FAILED, which no refusal's
/// outcome tells from: the cases that reach it are the ones the base-point leaves are tested through. The scripts run
/// on bare Creatures (update fields allocated; no world, map, template or AI).

#include "support/TestHarness.h"
#include "spells/classes/priest/ItemSpells.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const PRIEST_TIER_6_TRINKET = 40438;
    uint32 const ORACLE_HEALING_BONUS = 26169;
    uint32 const FROZEN_SHADOWEAVE = 39372;
    uint32 const GREATER_HEAL_TIER_3 = 28809;
    uint32 const PRIEST_T10_HEALER_2P = 70770;
    uint32 const GREATER_HEAL_REFUND = 37594;
    uint32 const IDS[] = { PRIEST_TIER_6_TRINKET, ORACLE_HEALING_BONUS, FROZEN_SHADOWEAVE, GREATER_HEAL_TIER_3,
                           PRIEST_T10_HEALER_2P, GREATER_HEAL_REFUND };

    // A bare creature with the health the cases of Greater Heal Refund set.
    class HealthCreature : public BareCreature
    {
        public:
            HealthCreature(uint32 health, uint32 maxHealth)
            {
                SetUInt32Value(UNIT_FIELD_MAXHEALTH, maxHealth);
                SetUInt32Value(UNIT_FIELD_HEALTH, health);
            }
    };

    // The store the cases keep a proc spell of a school in: a spell row with its school mask, which is not in the spell
    // store.
    SpellEntry const& SchoolSpell(SpellRowStorage& storage, uint32 spellId, uint32 schoolMask)
    {
        SpellEntry& row = SpellRow(storage, spellId);
        row.SchoolMask = schoolMask;
        return row;
    }

    bool Failed(SpellHandlerOutcome<SpellAuraProcResult> const& outcome)
    {
        return outcome.IsReturn() && outcome.GetValue() == SPELL_AURA_PROC_FAILED;
    }
}

TEST(PriestItemSpells_TheFileHoldsSixProcRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterItemSpells(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(6));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : IDS)
    {
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
    }
}

TEST(PriestItemSpells_TheTrinketTellsShadowWordPainFromTheSpellItTookForRenew)
{
    CHECK_EQ(Priest::TierSixTrinketSpell(589), uint32(40441));
    CHECK_EQ(Priest::TierSixTrinketSpell(27605), uint32(40441));
    CHECK_EQ(Priest::TierSixTrinketSpell(8129), uint32(40440));
    CHECK_EQ(Priest::TierSixTrinketSpell(139), uint32(0));      // Renew
    CHECK_EQ(Priest::TierSixTrinketSpell(0), uint32(0));
}

TEST(PriestItemSpells_GreaterHealRefundNeedsAUnitShortOfFullThatTheHealFills)
{
    CHECK(!Priest::GreaterHealRefundFills(1000, 1000, 5000));   // at full health
    CHECK(!Priest::GreaterHealRefundFills(1000, 5000, 3999));   // the heal leaves it short of full
    CHECK(Priest::GreaterHealRefundFills(1000, 5000, 4000));    // the heal just fills the gap
    CHECK(Priest::GreaterHealRefundFills(1000, 5000, 4001));
    CHECK(Priest::GreaterHealRefundFills(4999, 5000, 1));   // one point short, one point healed
    CHECK(!Priest::GreaterHealRefundFills(4999, 5000, 0));
}

TEST(PriestItemSpells_FrozenShadoweaveTakesTheFrostAndShadowSchoolsAlone)
{
    CHECK(Priest::FrozenShadoweaveTakes(SPELL_SCHOOL_MASK_FROST));
    CHECK(Priest::FrozenShadoweaveTakes(SPELL_SCHOOL_MASK_SHADOW));
    CHECK(Priest::FrozenShadoweaveTakes(SPELL_SCHOOL_MASK_FROST | SPELL_SCHOOL_MASK_HOLY));
    CHECK(!Priest::FrozenShadoweaveTakes(SPELL_SCHOOL_MASK_HOLY));
    CHECK(!Priest::FrozenShadoweaveTakes(SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_NATURE));
    CHECK(!Priest::FrozenShadoweaveTakes(0));
}

TEST(PriestItemSpells_TheHealsTakeTheirBasePointsFromTheDamageAndTheAurasPercent)
{
    // Oracle Healing Bonus: a tenth of the heal, the fraction dropped.
    CHECK_EQ(Priest::OracleHealingPoints(1000), int32(100));
    CHECK_EQ(Priest::OracleHealingPoints(1009), int32(100));
    CHECK_EQ(Priest::OracleHealingPoints(0), int32(0));
    // Frozen Shadoweave: the aura's percent of the damage.
    CHECK_EQ(Priest::FrozenShadoweavePoints(1000, 15), int32(150));
    CHECK_EQ(Priest::FrozenShadoweavePoints(999, 15), int32(149));
    // The T10 bonus: the percent of the heal, split over the ticks of its heal over time.
    CHECK_EQ(Priest::BlessedHealingPoints(5, 2000, 5), int32(20));
    CHECK_EQ(Priest::BlessedHealingPoints(5, 2000, 3), int32(33));
}

TEST(PriestItemSpells_TheRowsRefuseWhatTheirAurasDoNotTake)
{
    AddPriestProcEffectRows();
    SpellHandlerRegistry registry;
    Priest::RegisterItemSpells(registry);
    BareCreature owner;
    BareCreature other;
    SpellRowStorage row;

    // The trinket: no proc spell, and a proc spell outside both lists, fail.
    CHECK(Failed(DispatchProc(registry, owner, PRIEST_TIER_6_TRINKET, EFFECT_INDEX_0, &other, NULL, 900, 15)));
    CHECK(Failed(DispatchProc(registry, owner, PRIEST_TIER_6_TRINKET, EFFECT_INDEX_0, &other, &SpellRow(row, 139), 900,
                              15)));

    // Frozen Shadoweave: no proc spell, and one of the holy school, fail.
    CHECK(Failed(DispatchProc(registry, owner, FROZEN_SHADOWEAVE, EFFECT_INDEX_0, &other, NULL, 900, 15)));
    CHECK(Failed(DispatchProc(registry, owner, FROZEN_SHADOWEAVE, EFFECT_INDEX_0, &other,
                              &SchoolSpell(row, 635, SPELL_SCHOOL_MASK_HOLY), 900, 15)));

    // The two heals' bonuses cast at the unit healed: with none in the event the proc fails.
    CHECK(Failed(DispatchProc(registry, owner, GREATER_HEAL_TIER_3, EFFECT_INDEX_0, NULL, NULL, 900, 15)));
    CHECK(Failed(DispatchProc(registry, owner, PRIEST_T10_HEALER_2P, EFFECT_INDEX_0, NULL, NULL, 900, 15)));

    // Greater Heal Refund: no unit healed, a unit at full health, and a heal that leaves it short of full fail; so
    // does the full one, with the store lacking 37595 (the end of the proc).
    CHECK(Failed(DispatchProc(registry, owner, GREATER_HEAL_REFUND, EFFECT_INDEX_0, NULL, NULL, 900, 0)));
    HealthCreature full(1000, 1000);
    CHECK(Failed(DispatchProc(registry, owner, GREATER_HEAL_REFUND, EFFECT_INDEX_0, &full, NULL, 900, 0)));
    HealthCreature hurt(1000, 5000);
    CHECK(Failed(DispatchProc(registry, owner, GREATER_HEAL_REFUND, EFFECT_INDEX_0, &hurt, NULL, 3999, 0)));
    HealthCreature nearlyFull(4000, 5000);
    CHECK(Failed(DispatchProc(registry, owner, GREATER_HEAL_REFUND, EFFECT_INDEX_0, &nearlyFull, NULL, 1000, 0)));

    // An effect of another aura type goes on to the engine's handler: the effect store holds none at the second index
    // of these three, so the effect the proc runs for is no dummy or proc-trigger one.
    CHECK(DispatchProc(registry, owner, GREATER_HEAL_REFUND, EFFECT_INDEX_1, &hurt, NULL, 3999, 0).IsContinue());
    CHECK(DispatchProc(registry, owner, GREATER_HEAL_TIER_3, EFFECT_INDEX_1, NULL, NULL, 900, 15).IsContinue());
    CHECK(DispatchProc(registry, owner, PRIEST_T10_HEALER_2P, EFFECT_INDEX_1, NULL, NULL, 900, 15).IsContinue());
    CHECK(owner.Auras().GetSpellAuraHolderMap().empty());
}
