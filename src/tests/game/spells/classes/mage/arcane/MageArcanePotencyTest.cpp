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

/// Tests of the mage's Arcane Potency, the script of spells/classes/mage/arcane/ArcanePotency.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/ArcanePotency.h"
#include "spells/classes/mage/arcane/ArcaneShared.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>

using namespace MageTests;

namespace
{
    // Arcane Potency's second-rank buff (57531) as a Spell.dbc row with its id alone, put into the spell store by the
    // channel launch test, which takes it out again.
    ServerSpell s_potencyBuffRow;

    // The class options and the Spell.dbc rows of the Arcane Potency stacking test: mage spells of class mask 0 and
    // icon 2120, as Arcane Potency's buffs (57529, 57531) and their hidden auras (33421, 33713) are; the test rows
    // carry no effects. The test takes the rows out of the spell store again.
    const uint32 kOptionsArcanePotencyAuras = 94280;
    const uint32 kOtherIcon2120Spell = 94281;
    uint32 const ARCANE_POTENCY_AURA_IDS[] = { 57529, 33421, 57531, 33713 };

    SpellClassOptionsEntry s_optionsArcanePotencyAuras;
    ServerSpell s_arcanePotencyAuras[4];
    ServerSpell s_otherIcon2120Spell;

    void StoreIcon2120Spell(ServerSpell& spell, uint32 spellId)
    {
        spell.Entry().ID = spellId;
        spell.Entry().ClassOptionsID = kOptionsArcanePotencyAuras;
        spell.Entry().SpellIconID = 2120;
        sSpellStore.SetEntry(spellId, &spell.Entry());
    }
}

TEST(MageScripts_ArcanePotencyBuffsDropTheEventsOfSpellsThatDealOrTriggerNoDamage)
{
    // The rows: both buffs at the check-proc hook, one body of their own, the same in the game's table; no proc script.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<CheckProcHook>(registry, ARCANE_POTENCY_BUFF_IDS);
    CHECK(registry.Find<CheckProcHook>(57529) == registry.Find<CheckProcHook>(57531));
    CHECK(registry.Find<CheckProcHook>(57531) != registry.Find<CheckProcHook>(36032));
    for (uint32 buffId : ARCANE_POTENCY_BUFF_IDS)
    {
        CHECK(registry.Find<OnProcHook>(buffId) == NULL);
    }

    AddDamageCheckRows();
    AddTriggerCheckRows();
    BareCreature mage;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage buffRow;
    SpellRowStorage eventRow;
    for (uint32 buffId : ARCANE_POTENCY_BUFF_IDS)
    {
        // The end of a cast of a spell that deals no damage and triggers none that does is dropped, as the cast of
        // Arcane Blast's buff (36032) is: Slow's auras, a confuse, a stun, a trigger of a stun alone.
        for (uint32 spellId : { ROW_SLOW_AURAS, ROW_CONFUSE, ROW_STUN, ROW_TRIGGERS_STUN })
        {
            SpellEntry const& event = SpellRow(eventRow, spellId);
            CHECK(!Mage::DealsOrTriggersDamage(event));
            CheckProcContext ctx(mage, NULL, SpellRow(buffRow, buffId), AuraHandle(holder), &event, 0x10000,
                                 PROC_EX_CAST_END, 0);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(buffId, ctx);
            CHECK(outcome.IsReturn());
            CHECK(!outcome.GetValue());
        }

        // The end of a cast of a spell that deals damage, or of a channel whose missile does, and an event with no
        // spell go on to the engine's proc handling.
        for (uint32 spellId : { ROW_DIRECT_DAMAGE, ROW_PERIODIC_DAMAGE_WITH_DUMMY, ROW_MISSILE_CHANNEL })
        {
            SpellEntry const& event = SpellRow(eventRow, spellId);
            CHECK(Mage::DealsOrTriggersDamage(event));
            CheckProcContext ctx(mage, NULL, SpellRow(buffRow, buffId), AuraHandle(holder), &event, 0x10000,
                                 PROC_EX_CAST_END, 0);
            CHECK(registry.Dispatch<CheckProcHook>(buffId, ctx).IsContinue());
        }
        CheckProcContext noSpell(mage, NULL, SpellRow(buffRow, buffId), AuraHandle(holder), NULL, 0x10000,
                                 PROC_EX_CAST_END, 0);
        CHECK(registry.Dispatch<CheckProcHook>(buffId, noSpell).IsContinue());
    }
}

TEST(MageScripts_ArcaneMissilesAndBlizzardTakeOneArcanePotencyChargeEachAsTheyStart)
{
    // The hidden aura of each buff, from the table: 33421 (+7%) for the first rank's buff and 33713 (+15%) for the
    // second's; none for any other spell.
    CHECK_EQ(GetArcanePotencyHiddenAura(57529), uint32(33421));
    CHECK_EQ(GetArcanePotencyHiddenAura(57531), uint32(33713));
    CHECK_EQ(GetArcanePotencyHiddenAura(0), uint32(0));

    // The rows: Blizzard and Arcane Missiles share one body at the launch hook, the same in the game's table, and hold
    // no after-cast row; the missile, Blizzard's tick and Frostbolt hold no launch row.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<LaunchHook>(registry, ARCANE_POTENCY_CHANNEL_IDS);
    CHECK(registry.Find<LaunchHook>(10) == registry.Find<LaunchHook>(5143));
    for (uint32 spellId : ARCANE_POTENCY_CHANNEL_IDS)
    {
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
    }
    for (uint32 spellId : { 7268u, 42208u, 116u })
    {
        CHECK(registry.Find<LaunchHook>(spellId) == NULL);
    }

    // A caster without either buff: neither launch takes a charge or casts anything.
    SpellRowStorage row;
    BareCreature none;
    CHECK_EQ(Mage::UseArcanePotencyCharge(none), uint32(0));
    for (uint32 spellId : ARCANE_POTENCY_CHANNEL_IDS)
    {
        LaunchContext launch(none, SpellRow(row, spellId), 0);
        CHECK(registry.Dispatch<LaunchHook>(spellId, launch).IsContinue());
    }
    CHECK(none.Auras().GetSpellAuraHolderMap().empty());

    // The second rank's buff at its two charges, a holder made through its constructor on its row put into the spell
    // store. Arcane Missiles' launch takes one charge and casts 33713, which the test's spell store lacks, so nothing is
    // cast; a spell with no launch row (Frostbolt) takes none; Blizzard's launch takes the last, and the unit's own
    // removal takes the holder off him, as the engine's proc handling removes a buff whose last charge it took.
    s_potencyBuffRow.Entry().ID = 57531;
    sSpellStore.SetEntry(57531, &s_potencyBuffRow.Entry());
    CHECK(sSpellStore.LookupEntry(33713) == NULL);
    BareCreature mage;
    SpellAuraHolder* buff = new SpellAuraHolder(&s_potencyBuffRow.Entry(), &mage, NULL, NULL, NULL);
    buff->SetAuraCharges(2, false);
    mage.HoldAura(57531, *buff);
    LaunchContext missiles(mage, SpellRow(row, 5143), 0);
    CHECK(registry.Dispatch<LaunchHook>(5143, missiles).IsContinue());
    CHECK(mage.Auras().GetSpellAuraHolder(57531) == buff);
    CHECK_EQ(buff->GetAuraCharges(), uint32(1));
    CHECK(!mage.Auras().HasAura(33713));
    LaunchContext frostbolt(mage, SpellRow(row, 116), 0);
    CHECK(registry.Dispatch<LaunchHook>(116, frostbolt).IsMiss());
    CHECK_EQ(buff->GetAuraCharges(), uint32(1));
    LaunchContext blizzard(mage, SpellRow(row, 10), 0);
    CHECK(registry.Dispatch<LaunchHook>(10, blizzard).IsContinue());
    CHECK(mage.Auras().GetSpellAuraHolder(57531) == NULL);
    CHECK(mage.Auras().GetSpellAuraHolderMap().empty());
    sSpellStore.SetEntry(57531, NULL);
    CHECK(sSpellStore.LookupEntry(57531) == NULL);

    // Of both buffs, the second rank's gives the charge. A holder with no charge left, as the engine's proc handling
    // leaves one it is about to remove, is passed over and the other buff gives it; with no charge on either, nothing
    // is taken.
    BareCreature both;
    HolderStorage secondStorage;
    HolderStorage firstStorage;
    SpellAuraHolder& second = EmptyHolder(secondStorage);
    SpellAuraHolder& first = EmptyHolder(firstStorage);
    second.SetAuraCharges(2, false);
    first.SetAuraCharges(2, false);
    both.HoldAura(57531, second);
    both.HoldAura(57529, first);
    CHECK_EQ(Mage::UseArcanePotencyCharge(both), uint32(57531));
    CHECK_EQ(second.GetAuraCharges(), uint32(1));
    CHECK_EQ(first.GetAuraCharges(), uint32(2));
    second.SetAuraCharges(0, false);
    CHECK_EQ(Mage::UseArcanePotencyCharge(both), uint32(57529));
    CHECK_EQ(second.GetAuraCharges(), uint32(0));
    CHECK_EQ(first.GetAuraCharges(), uint32(1));
    first.SetAuraCharges(0, false);
    CHECK_EQ(Mage::UseArcanePotencyCharge(both), uint32(0));
    CHECK_EQ(first.GetAuraCharges(), uint32(0));

    // The cast end of either hidden aura deals no damage, so the buffs' check-proc script drops it and it spends no
    // charge; 33421's own class mask holds a bit the buffs' crit modifier names.
    HolderStorage checkStorage;
    SpellAuraHolder& checked = EmptyHolder(checkStorage);
    SpellRowStorage buffRow;
    SpellRowStorage eventRow;
    for (uint32 buffId : ARCANE_POTENCY_BUFF_IDS)
    {
        for (uint32 hiddenId : { 33421u, 33713u })
        {
            SpellEntry const& event = SpellRow(eventRow, hiddenId);
            CheckProcContext ctx(both, NULL, SpellRow(buffRow, buffId), AuraHandle(checked), &event,
                                 PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_CAST_END, 0);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(buffId, ctx);
            CHECK(outcome.IsReturn());
            CHECK(!outcome.GetValue());
        }
    }
}

TEST(MageScripts_ArcanePotencysBuffsAndTheirHiddenAurasStackWithEachOther)
{
    // In the client's data a buff and its hidden aura are mage auras of icon 2120 with the same crit modifier effect,
    // which the generic rule takes for one aura: a new holder of either would remove the other's from the mage. The
    // test rows hold the icon alone, which the generic same-icon rule refuses the same way. Each buff and the hidden
    // aura of its rank are exempt from it, both ways.
    s_optionsArcanePotencyAuras.SpellClassMask = ClassFamilyMask(0, 0);
    s_optionsArcanePotencyAuras.SpellClassSet = SPELLFAMILY_MAGE;
    sSpellClassOptionsStore.SetEntry(kOptionsArcanePotencyAuras, &s_optionsArcanePotencyAuras);
    for (std::size_t i = 0; i < 4; ++i)
    {
        StoreIcon2120Spell(s_arcanePotencyAuras[i], ARCANE_POTENCY_AURA_IDS[i]);
    }
    StoreIcon2120Spell(s_otherIcon2120Spell, kOtherIcon2120Spell);
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(57529, 33421));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(33421, 57529));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(57531, 33713));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(33713, 57531));

    // The rule itself stands for another aura of the icon.
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(57529, kOtherIcon2120Spell));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherIcon2120Spell, 33421));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(57531, kOtherIcon2120Spell));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherIcon2120Spell, 33713));

    for (uint32 spellId : ARCANE_POTENCY_AURA_IDS)
    {
        sSpellStore.SetEntry(spellId, NULL);
    }
    sSpellStore.SetEntry(kOtherIcon2120Spell, NULL);
    CHECK(sSpellStore.LookupEntry(57531) == NULL);
    CHECK(sSpellStore.LookupEntry(33713) == NULL);
}
