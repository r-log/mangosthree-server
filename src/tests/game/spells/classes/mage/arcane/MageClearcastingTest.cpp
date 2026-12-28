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

/// Tests of the mage's Clearcasting, the script of spells/classes/mage/arcane/Clearcasting.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>

using namespace MageTests;

namespace
{
    // The ids of the Clearcasting test's own rows: two modifiers on Clearcasting's class mask, spells of the client's
    // kinds that no 4.3.4 id stands for, and the first of its class options and power rows.
    const uint32 kRaisingCostModifier = 94520;
    const uint32 kCastTimeModifier = 94521;
    const uint32 kFlatCostSpell = 94522;
    const uint32 kGenericCostSpell = 94523;
    const uint32 kPriestCostSpell = 94524;
    const uint32 kRageCostSpell = 94525;
    const uint32 kFirstClearcastingOptions = 94530;
    const uint32 kFirstClearcastingPower = 94545;

    // A spell the Clearcasting test casts: its class options (family 0: none), its power and mana cost, and whether
    // Clearcasting makes it cheaper.
    struct ClearcastingEvent
    {
        uint32 spellId;
        uint32 family;
        uint32 maskA;
        uint32 maskB;
        uint32 maskC;
        uint32 powerType;
        uint32 manaCost;
        uint32 manaCostPct;
        bool reduced;
    };

    // As the client's data holds them: Fireball (133), Pyroblast (11366) and Flame Orb (82731), each a percent of base
    // mana; a mage spell of a flat mana cost; Pyroblast! (92315), the free Flamestrike (88148) and Blizzard's damage
    // (42208), none with a cost; Mage Ward (543), outside Clearcasting's mask; a spell with no class options and a
    // cost, as an item's spell is; a priest spell and a mage spell of a rage cost, on Fireball's mask bit; and Scorch
    // (2948), last, which a test below casts for a mage with Improved Scorch too.
    ClearcastingEvent const CLEARCASTING_EVENTS[] =
    {
        { 133, SPELLFAMILY_MAGE, 0x00000001, 0, 0x00000008, POWER_MANA, 0, 9, true },
        { 11366, SPELLFAMILY_MAGE, 0x00400000, 0, 0x00001008, POWER_MANA, 0, 17, true },
        { 82731, SPELLFAMILY_MAGE, 0, 0, 0x00000880, POWER_MANA, 0, 6, true },
        { kFlatCostSpell, SPELLFAMILY_MAGE, 0x00000001, 0, 0, POWER_MANA, 100, 0, true },
        { 92315, SPELLFAMILY_MAGE, 0x00400000, 0, 0x00000008, POWER_MANA, 0, 0, false },
        { 88148, SPELLFAMILY_MAGE, 0x00000004, 0, 0, POWER_MANA, 0, 0, false },
        { 42208, SPELLFAMILY_MAGE, 0x00080080, 0, 0, POWER_MANA, 0, 0, false },
        { 543, SPELLFAMILY_MAGE, 0x00000008, 0, 0x00000008, POWER_MANA, 0, 16, false },
        { kGenericCostSpell, 0, 0, 0, 0, POWER_MANA, 0, 5, false },
        { kPriestCostSpell, SPELLFAMILY_PRIEST, 0x00000001, 0, 0, POWER_MANA, 0, 9, false },
        { kRageCostSpell, SPELLFAMILY_MAGE, 0x00000001, 0, 0, POWER_RAGE, 100, 0, false },
        { 2948, SPELLFAMILY_MAGE, 0x00000010, 0, 0, POWER_MANA, 0, 8, true },
    };
    std::size_t const CLEARCASTING_EVENT_COUNT = sizeof(CLEARCASTING_EVENTS) / sizeof(CLEARCASTING_EVENTS[0]);

    ServerSpell s_clearcasting;
    ServerSpell s_raisingCostModifier;
    ServerSpell s_castTimeModifier;
    ServerSpell s_clearcastingEvents[CLEARCASTING_EVENT_COUNT];
    SpellClassOptionsEntry s_clearcastingOptions[CLEARCASTING_EVENT_COUNT + 1];
    SpellPowerEntry s_clearcastingPower[CLEARCASTING_EVENT_COUNT];

    // `spell` as a mage spell whose effect 0 is a percent modifier of `op` by `amount` on Clearcasting's class mask
    // (A 0x20C212F7, B 0x00029040, C 0x00000800), its effect put into the effect store.
    void StoreClearcastingModifier(ServerSpell& spell, uint32 spellId, int32 op, int32 amount)
    {
        spell.Entry().ID = spellId;
        spell.Entry().ClassOptionsID = kFirstClearcastingOptions;
        spell.effect.SpellID = spellId;
        spell.effect.EffectIndex = EFFECT_INDEX_0;
        spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        spell.effect.EffectAura = SPELL_AURA_ADD_PCT_MODIFIER;
        spell.effect.EffectMiscValue_0 = op;
        spell.effect.EffectBasePoints = amount;
        spell.effect.EffectSpellClassMask = ClassFamilyMask(0x20C212F7 | (uint64(0x00029040) << 32), 0x00000800);
        AddSpellEffectEntry(&spell.effect);
    }

    // Clearcasting (12536, a cost modifier of -1000), a cost modifier of +150 and a cast-time modifier of -100 on its
    // mask, and the spells of CLEARCASTING_EVENTS with their class options and power rows, put into the stores once.
    void StoreClearcastingSpells()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        s_clearcastingOptions[0].SpellClassMask = ClassFamilyMask(uint64(0x00000002) << 32, 0x00000008);
        s_clearcastingOptions[0].SpellClassSet = SPELLFAMILY_MAGE;
        sSpellClassOptionsStore.SetEntry(kFirstClearcastingOptions, &s_clearcastingOptions[0]);
        StoreClearcastingModifier(s_clearcasting, 12536, SPELLMOD_COST, -1000);
        StoreClearcastingModifier(s_raisingCostModifier, kRaisingCostModifier, SPELLMOD_COST, 150);
        StoreClearcastingModifier(s_castTimeModifier, kCastTimeModifier, SPELLMOD_CASTING_TIME, -100);
        for (std::size_t i = 0; i < CLEARCASTING_EVENT_COUNT; ++i)
        {
            ClearcastingEvent const& event = CLEARCASTING_EVENTS[i];
            SpellEntry& row = s_clearcastingEvents[i].Entry();
            row.ID = event.spellId;
            row.PowerType = event.powerType;
            if (event.family)
            {
                uint32 const optionsId = kFirstClearcastingOptions + 1 + uint32(i);
                s_clearcastingOptions[i + 1].SpellClassMask =
                    ClassFamilyMask(event.maskA | (uint64(event.maskB) << 32), event.maskC);
                s_clearcastingOptions[i + 1].SpellClassSet = event.family;
                sSpellClassOptionsStore.SetEntry(optionsId, &s_clearcastingOptions[i + 1]);
                row.ClassOptionsID = optionsId;
            }
            if (event.manaCost || event.manaCostPct)
            {
                uint32 const powerId = kFirstClearcastingPower + uint32(i);
                s_clearcastingPower[i] = SpellPowerEntry();
                s_clearcastingPower[i].ManaCost = event.manaCost;
                s_clearcastingPower[i].PowerCost = event.manaCostPct;
                sSpellPowerStore.SetEntry(powerId, &s_clearcastingPower[i]);
                row.PowerDisplayID = powerId;
            }
        }
    }
}

TEST(MageScripts_ClearcastingIsTakenOnlyByASpellItMakesCheaper)
{
    StoreClearcastingSpells();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<CheckProcHook>(registry, CLEARCASTING_IDS);

    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellEntry const& clearcasting = s_clearcasting.Entry();

    // A spell of the modifier's family and class mask with a mana cost, flat or a percent of base mana, is made
    // cheaper, and the check-proc row lets its cast's end go on to the other checks. Every other spell's is refused,
    // so the charge stays: Pyroblast!, the free Flamestrike and Blizzard's damage cost nothing, Mage Ward is outside
    // the mask, and a spell with no class options, a priest spell and a rage cost are not Clearcasting's.
    for (std::size_t i = 0; i < CLEARCASTING_EVENT_COUNT; ++i)
    {
        ClearcastingEvent const& event = CLEARCASTING_EVENTS[i];
        SpellEntry const* const spell = &s_clearcastingEvents[i].Entry();
        CHECK(IsCostReducedByModifier(&clearcasting, EFFECT_INDEX_0, spell) == event.reduced);
        CheckProcContext ctx(owner, NULL, clearcasting, AuraHandle(holder), spell, 0x10000, PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(12536, ctx);
        CHECK(outcome.IsContinue() == event.reduced);
        CHECK(outcome.IsReturn() == !event.reduced);
        CHECK(!outcome.IsReturn() || !outcome.GetValue());
    }

    // An event with no spell is refused.
    CheckProcContext melee(owner, NULL, clearcasting, AuraHandle(holder), NULL, 0x10000, PROC_EX_CAST_END, 0);
    SpellHandlerOutcome<bool> const noSpell = registry.Dispatch<CheckProcHook>(12536, melee);
    CHECK(noSpell.IsReturn());
    CHECK(!noSpell.GetValue());

    // Scorch (2948) is made cheaper and takes the charge, but not for a mage with Improved Scorch rank 2 (11367),
    // whose Scorch is free already.
    SpellEntry const* const scorch = &s_clearcastingEvents[CLEARCASTING_EVENT_COUNT - 1].Entry();
    CheckProcContext plain(owner, NULL, clearcasting, AuraHandle(holder), scorch, 0x10000, PROC_EX_CAST_END, 0);
    CHECK(registry.Dispatch<CheckProcHook>(12536, plain).IsContinue());
    HolderStorage talentStorage;
    owner.HoldAura(11367, EmptyHolder(talentStorage));
    CheckProcContext free(owner, NULL, clearcasting, AuraHandle(holder), scorch, 0x10000, PROC_EX_CAST_END, 0);
    SpellHandlerOutcome<bool> const freeScorch = registry.Dispatch<CheckProcHook>(12536, free);
    CHECK(freeScorch.IsReturn());
    CHECK(freeScorch.IsReturn() && !freeScorch.GetValue());

    // Only a cost modifier below 0 makes a spell cheaper: a cost modifier above 0, a cast-time modifier and an effect
    // the modifier does not have make even Fireball no cheaper.
    SpellEntry const* const fireball = &s_clearcastingEvents[0].Entry();
    CHECK(!IsCostReducedByModifier(&s_raisingCostModifier.Entry(), EFFECT_INDEX_0, fireball));
    CHECK(!IsCostReducedByModifier(&s_castTimeModifier.Entry(), EFFECT_INDEX_0, fireball));
    CHECK(!IsCostReducedByModifier(&clearcasting, EFFECT_INDEX_1, fireball));
}
