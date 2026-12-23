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

/// Tests of spells/classes/shaman/ItemSpells.cpp: the eleven rows it registers, in the game's table too, the two gates of
/// the ticks, what each tick does for a unit that holds no Lightning Shield and has no totem down, the Stormstrike set
/// bonus's row, the leaves of the eight proc rows and what those rows refuse. Scenario 1663 records both set spells in
/// play and scenario 1702 the Stormstrike buff; 1739 and 1740 record the eight proc rows.

#include "support/TestHarness.h"
#include "spells/classes/shaman/ItemSpells.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const LIGHTNING_SHIELD_SET = 28820;
    uint32 const TOTEMIC_MASTERY_SET = 38443;
    uint32 const STORMSTRIKE = 17364;
    uint32 const PROC_ROWS[] = { 23551, 23552, 23572, 28823, 40463, 64928, 67228, 70808 };

    bool Failed(SpellHandlerOutcome<SpellAuraProcResult> const& outcome)
    {
        return outcome.IsReturn() && outcome.GetValue() == SPELL_AURA_PROC_FAILED;
    }

    /// What the proc row of `spellId` answers for an owner with an event of `procSpell` (or none) on `victim` (or none),
    /// the aura's amount `amount`.
    SpellHandlerOutcome<SpellAuraProcResult> DispatchProc(SpellHandlerRegistry const& registry, BareCreature& owner,
                                                          uint32 spellId, BareCreature* victim, uint32 procSpell,
                                                          int32 amount)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, spellId);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, EFFECT_INDEX_0, AuraHandle(EmptyHolder(holderStorage)), event,
                          PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_NORMAL_HIT, 900, amount, ObjectGuid(), 0, NULL,
                          cooldowns);
        return registry.Dispatch<OnProcHook>(spellId, ctx);
    }
}

TEST(ShamanItemSpells_TheFileHoldsItsElevenRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterItemSpells(registry), uint32(11));
    CHECK_EQ(registry.Count(), std::size_t(11));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(8));
    for (uint32 spellId : PROC_ROWS)
    {
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
    }
    CHECK(registry.Find<AfterCastHook>(STORMSTRIKE) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(STORMSTRIKE) == registry.Find<AfterCastHook>(STORMSTRIKE));
    CHECK(registry.Find<PeriodicTickHook>(LIGHTNING_SHIELD_SET) != NULL);
    CHECK(registry.Find<PeriodicTickHook>(TOTEMIC_MASTERY_SET) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<PeriodicTickHook>(LIGHTNING_SHIELD_SET) == registry.Find<PeriodicTickHook>(LIGHTNING_SHIELD_SET));
    CHECK(game.Find<PeriodicTickHook>(TOTEMIC_MASTERY_SET) == registry.Find<PeriodicTickHook>(TOTEMIC_MASTERY_SET));
}

TEST(ShamanItemSpells_TheTicksGoOnTheirHoldersState)
{
    // 28820 stays while its holder holds a Lightning Shield and goes when he holds none.
    CHECK(Shaman::LightningShieldSetKeeps(true));
    CHECK(!Shaman::LightningShieldSetKeeps(false));
    // 38443 casts Totemic Mastery while all four totem slots are used and takes it off otherwise.
    CHECK(Shaman::TotemicMasteryCasts(true));
    CHECK(!Shaman::TotemicMasteryCasts(false));
}

TEST(ShamanItemSpells_TheTicksAreTheScriptsEvenForAUnitWithNothingToChange)
{
    SpellRowStorage setStorage;
    SpellEntry const& lightningSet = SpellRow(setStorage, LIGHTNING_SHIELD_SET);
    SpellRowStorage masteryStorage;
    SpellEntry const& masterySet = SpellRow(masteryStorage, TOTEMIC_MASTERY_SET);
    BareCreature wearer;
    wearer.Be(50249, 1);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    uint32 amount = 0;
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // The wearer holds no Lightning Shield: 28820's tick takes the aura off (there is none to take) and ends the tick, so
    // the engine looks for no trigger spell (18350, which the client data lacks).
    PeriodicTickContext shield(wearer, &wearer, lightningSet, EFFECT_INDEX_1, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(LIGHTNING_SHIELD_SET, shield).IsReturn());
    // He has no totem down: 38443's tick takes 38437 off (there is none to take) and ends the tick.
    PeriodicTickContext mastery(wearer, &wearer, masterySet, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(TOTEMIC_MASTERY_SET, mastery).IsReturn());
    CHECK_EQ(wearer.Auras().GetSpellAuraHolderMap().size(), std::size_t(0));
}

TEST(ShamanItemSpells_AStormstrikeGivesTheBuffOnlyToAHolderOfTheSetBonus)
{
    CHECK(Shaman::StormstrikeSetBuffs(true));
    CHECK(!Shaman::StormstrikeSetBuffs(false));

    // A shaman with no set bonus casts Stormstrike: the row goes on and casts nothing.
    SpellRowStorage storage;
    SpellEntry const& stormstrike = SpellRow(storage, STORMSTRIKE);
    BareCreature shaman;
    shaman.Be(50249, 3);
    AfterCastContext cast(shaman, stormstrike, 1, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterCastHook>(STORMSTRIKE, cast).IsContinue());
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
}

TEST(ShamanItemSpells_TotemicPowerGivesEachClassItsBuff)
{
    // Mana regeneration, damage and healing, attack power, armor; a death knight and an unknown class get none.
    for (uint8 classId : { CLASS_PALADIN, CLASS_PRIEST, CLASS_SHAMAN, CLASS_DRUID })
    {
        CHECK_EQ(Shaman::TotemicPowerBuff(classId), uint32(28824));
    }
    for (uint8 classId : { CLASS_MAGE, CLASS_WARLOCK })
    {
        CHECK_EQ(Shaman::TotemicPowerBuff(classId), uint32(28825));
    }
    for (uint8 classId : { CLASS_HUNTER, CLASS_ROGUE })
    {
        CHECK_EQ(Shaman::TotemicPowerBuff(classId), uint32(28826));
    }
    CHECK_EQ(Shaman::TotemicPowerBuff(CLASS_WARRIOR), uint32(28827));
    CHECK_EQ(Shaman::TotemicPowerBuff(CLASS_DEATH_KNIGHT), uint32(0));
    CHECK_EQ(Shaman::TotemicPowerBuff(0), uint32(0));
}

TEST(ShamanItemSpells_ManaSurgeIsThirtyFivePercentOfTheHealsBaseCost)
{
    // Healing Surge costs 27 percent of base mana, Healing Wave 9 percent.
    CHECK_EQ(Shaman::ManaSurgeAmount(27, 23430), uint32(2214));
    CHECK_EQ(Shaman::ManaSurgeAmount(9, 23430), uint32(738));
    CHECK_EQ(Shaman::ManaSurgeAmount(0, 23430), uint32(0));
    CHECK_EQ(Shaman::ManaSurgeAmount(27, 0), uint32(0));
}

TEST(ShamanItemSpells_TheTierSixTrinketNamesItsThreeSpells)
{
    uint32 spellId = 0;
    uint32 chance = 0;
    CHECK(Shaman::Tier6TrinketProc(8004, spellId, chance));
    CHECK_EQ(spellId, uint32(40465));
    CHECK_EQ(chance, uint32(10));
    CHECK(Shaman::Tier6TrinketProc(403, spellId, chance));
    CHECK_EQ(spellId, uint32(40465));
    CHECK_EQ(chance, uint32(15));
    CHECK(Shaman::Tier6TrinketProc(17364, spellId, chance));
    CHECK_EQ(spellId, uint32(40466));
    CHECK_EQ(chance, uint32(50));

    // Any other spell leaves the outputs as they were.
    spellId = 1;
    chance = 2;
    CHECK(!Shaman::Tier6TrinketProc(172, spellId, chance));
    CHECK(!Shaman::Tier6TrinketProc(0, spellId, chance));
    CHECK_EQ(spellId, uint32(1));
    CHECK_EQ(chance, uint32(2));
}

TEST(ShamanItemSpells_ASetBonusDotIsItsPercentOfTheEventSplitOverTheTicks)
{
    CHECK_EQ(Shaman::SetBonusDotPoints(8, 1000, 2), int32(40));
    CHECK_EQ(Shaman::SetBonusDotPoints(10, 1000, 3), int32(33));
    CHECK_EQ(Shaman::SetBonusDotPoints(25, 1000, 3), int32(83));
    // An odd amount rounds down twice, as the engine's case did: 8 percent of 1001 is 80, half of it 40.
    CHECK_EQ(Shaman::SetBonusDotPoints(8, 1001, 2), int32(40));
    CHECK_EQ(Shaman::SetBonusDotPoints(8, 1000, 0), int32(0));
}

TEST(ShamanItemSpells_TheProcRowsRefuseWhatTheirAurasDoNotTake)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterItemSpells(registry);
    BareCreature owner;

    // Every row but Mana Surge and the trinket casts at the other unit of the event: with none, the proc fails.
    for (uint32 spellId : { 23551u, 23552u, 28823u, 64928u, 67228u, 70808u })
    {
        CHECK(Failed(DispatchProc(registry, owner, spellId, NULL, 8004, 8)));
    }

    // Mana Surge and the trinket read the proc spell: with none, the proc fails.
    BareCreature other;
    CHECK(Failed(DispatchProc(registry, owner, 23572, &other, 0, 0)));
    CHECK(Failed(DispatchProc(registry, owner, 40463, &other, 0, 0)));

    // Mana Surge for a spell with no power-cost percentage energizes 0, so it fails; the trinket refuses a proc spell
    // outside its three.
    CHECK(Failed(DispatchProc(registry, owner, 23572, &other, 172, 0)));
    CHECK(Failed(DispatchProc(registry, owner, 40463, &other, 172, 0)));
    CHECK(owner.Auras().GetSpellAuraHolderMap().empty());
}
