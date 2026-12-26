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

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "spells/SpellModMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/classes/druid/restoration/Harmony.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/HookKeys.h"
#include "spells/hooks/PreHitHook.h"

#include <cmath>
#include <utility>

/**
 * @file DruidHarmonyTest.cpp
 * @brief Harmony over time (spells/classes/druid/restoration/Harmony.cpp): the percent, the rows, the amount written
 * with its fraction and tier 11's Spirit beside Efflorescence.
 */

namespace
{
    uint32 const kModifierSpell = 94971;            // ids no other test uses
    uint32 const kHealSpell = 94972;
    uint32 const kHealOptions = 94973;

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

    ServerSpell s_modifier;
    ServerSpell s_heal;
    SpellClassOptionsEntry s_healOptions;

    /// A percent modifier of periodic amounts on the druid spells of mask bit 0x10, and such a spell.
    void StoreModifierAndHeal()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;

        s_modifier.Entry().ID = kModifierSpell;
        s_modifier.effect = SpellEffectEntry();
        s_modifier.effect.SpellID = kModifierSpell;
        s_modifier.effect.EffectIndex = EFFECT_INDEX_0;
        s_modifier.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        s_modifier.effect.EffectAura = SPELL_AURA_ADD_PCT_MODIFIER;
        s_modifier.effect.EffectMiscValue_0 = SPELLMOD_DOT;
        s_modifier.effect.EffectSpellClassMask = ClassFamilyMask(UI64LIT(0x10));
        s_modifier.effect.ImplicitTarget_0 = TARGET_SELF;
        AddSpellEffectEntry(&s_modifier.effect);
        sSpellStore.SetEntry(kModifierSpell, &s_modifier.Entry());

        s_healOptions.SpellClassSet = SPELLFAMILY_DRUID;
        s_healOptions.SpellClassMask = ClassFamilyMask(UI64LIT(0x10));
        sSpellClassOptionsStore.SetEntry(kHealOptions, &s_healOptions);
        s_heal.Entry().ID = kHealSpell;
        s_heal.Entry().ClassOptionsID = kHealOptions;
        sSpellStore.SetEntry(kHealSpell, &s_heal.Entry());
    }

    bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 0.01f;
    }
}

TEST(DruidHarmony_ThePercentIsTheCoefficientTimesTheMasteryWithItsFraction)
{
    CHECK(Near(Druid::HarmonyPercent(1.25f, 8.0f), 10.0f));
    CHECK(Near(Druid::HarmonyPercent(1.25f, 11.87f), 14.8375f));
    CHECK(Near(Druid::HarmonyPercent(1.25f, 0.0f), 0.0f));
}

TEST(DruidHarmony_TheRowsAreTheFourHealsTheAuraAndTheSet)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterHarmony(registry), uint32(7));
    CHECK_EQ(registry.Count(), std::size_t(7));
    for (uint32 heal : { 5185u, 8936u, 18562u, 50464u })
    {
        CHECK(registry.Find<PreHitHook>(heal) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), heal)));
    }
    CHECK(registry.Find<AuraApplyHook>(100977) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(100977) != NULL);
    CHECK(registry.Find<CheckProcHook>(90158) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), 100977u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), 100977u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), 90158u)));
}

TEST(DruidHarmony_AnExactAmountIsReadByTheModifierListAndShownWhole)
{
    StoreModifierAndHeal();
    BareCreature druid;
    SpellAuraHolder* holder = new SpellAuraHolder(&s_modifier.Entry(), &druid, NULL, NULL, NULL);
    int32 percent = 14;
    Aura* aura = CreateAura(&s_modifier.Entry(), EFFECT_INDEX_0, &percent, holder, &druid);
    holder->AddAura(aura, EFFECT_INDEX_0);

    // listed as Player::AddSpellMod lists it: the list reads the aura's own value
    SpellModMgr mods;
    SpellModEntry const entry = { aura, false, &aura->ModifierValue(), SPELLMOD_DOT, SPELLFAMILY_DRUID,
                                  &aura->GetAuraSpellClassMask(), false, kModifierSpell, 0 };
    mods.Change(entry, true, [](SpellModChangedFact const&) {});

    float tick = 10000.0f;
    mods.ApplySpellMod(kHealSpell, SPELLMOD_DOT, tick);
    CHECK(Near(tick, 11400.0f));

    AuraHandle(*holder).SetExactAmount(EFFECT_INDEX_0, 14.8375f);
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_0), int32(14));
    tick = 10000.0f;
    mods.ApplySpellMod(kHealSpell, SPELLMOD_DOT, tick);
    CHECK(Near(tick, 11483.75f));

    // an effect the holder does not have is left alone
    AuraHandle(*holder).SetExactAmount(EFFECT_INDEX_1, 20.5f);
    CHECK(!AuraHandle(*holder).HasEffect(EFFECT_INDEX_1));

    mods.Change(entry, false, [](SpellModChangedFact const&) {});
    delete holder;
}

TEST(DruidHarmony_TierElevensSpiritStandsBesideEfflorescenceInBothOrders)
{
    // both carry icon 2886; the test puts back what the spell store held
    uint32 const spirit = 90159;
    uint32 const efflorescence = 81262;
    static ServerSpell rows[2];
    SpellEntry const* const held[2] = { sSpellStore.LookupEntry(spirit), sSpellStore.LookupEntry(efflorescence) };
    rows[0].Entry().ID = spirit;
    rows[1].Entry().ID = efflorescence;
    rows[0].Entry().SpellIconID = 2886;
    rows[1].Entry().SpellIconID = 2886;
    sSpellStore.SetEntry(spirit, &rows[0].Entry());
    sSpellStore.SetEntry(efflorescence, &rows[1].Entry());

    CHECK(Spells::StandsBesideIconMates(spirit));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(spirit, efflorescence));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(efflorescence, spirit));

    sSpellStore.SetEntry(spirit, const_cast<SpellEntry*>(held[0]));
    sSpellStore.SetEntry(efflorescence, const_cast<SpellEntry*>(held[1]));
}

TEST(DruidHarmony_HarmonyAndDarkIntentStandTogetherInBothOrders)
{
    // two auras of the druid's class set with the same percent modifiers (periodic, then direct) and different icons:
    // the shape rule would call them one buff. A third such spell shows that it does; the test puts back the store
    uint32 const ids[3] = { 100977, 94318, 94982 };
    uint32 const icons[3] = { 1929, 4684, 1 };
    uint32 const options = 94983;
    static ServerSpell rows[3];
    static SpellEffectEntry effects[3][2];
    static SpellClassOptionsEntry druidOptions;
    static bool stored = false;
    druidOptions.SpellClassSet = SPELLFAMILY_DRUID;
    sSpellClassOptionsStore.SetEntry(options, &druidOptions);

    SpellEntry const* held[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        held[i] = sSpellStore.LookupEntry(ids[i]);
        rows[i].Entry().ID = ids[i];
        rows[i].Entry().ClassOptionsID = options;
        rows[i].Entry().SpellIconID = icons[i];
        for (uint32 eff = 0; !stored && eff < 2; ++eff)
        {
            SpellEffectEntry& effect = effects[i][eff];
            effect = SpellEffectEntry();
            effect.SpellID = ids[i];
            effect.EffectIndex = SpellEffectIndex(eff);
            effect.Effect = SPELL_EFFECT_APPLY_AURA;
            effect.EffectAura = SPELL_AURA_ADD_PCT_MODIFIER;
            effect.EffectMiscValue_0 = eff == 0 ? SPELLMOD_DOT : SPELLMOD_DAMAGE;
            AddSpellEffectEntry(&effect);
        }
        sSpellStore.SetEntry(ids[i], &rows[i].Entry());
    }
    stored = true;

    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(94982, 94318));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(100977, 94318));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(94318, 100977));
    // one Harmony of a druid at a time still
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(100977, 100977));

    for (uint32 i = 0; i < 3; ++i)
    {
        sSpellStore.SetEntry(ids[i], const_cast<SpellEntry*>(held[i]));
    }
}
