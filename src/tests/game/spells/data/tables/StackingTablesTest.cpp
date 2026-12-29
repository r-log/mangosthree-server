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

#include "Auth/BigNumber.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/StackingTables.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <vector>

// Divine Aegis and Power Word: Shield stand together. The rows are the client's shapes, built in the stores: each a
// priest spell (class set 6) whose one effect applies a school absorb of every school (6/69/127), Power Word: Shield
// on mask 0x1 and icon 566, Divine Aegis on mask 0x1 << 56 and icon 2820, beside a third priest absorb of that shape,
// which the generic rule (same class set, same effects) keeps from standing beside either. The test takes the spell
// rows out of the spell store again; the effects stay with the static rows they point at.
namespace
{
    const uint32 kPowerWordShield = 17;
    const uint32 kDivineAegis = 47753;
    const uint32 kOtherPriestAbsorb = 94338;
    const uint32 kOptionsPowerWordShield = 94460;
    const uint32 kOptionsDivineAegis = 94461;
    const uint32 kOptionsOtherAbsorb = 94462;

    SpellClassOptionsEntry s_optionsPowerWordShield;
    SpellClassOptionsEntry s_optionsDivineAegis;
    SpellClassOptionsEntry s_optionsOtherAbsorb;
    ServerSpell s_priestAbsorbRows[3];

    /// Puts the three priest absorbs into the spell store, their class options into theirs and their effects beside
    /// them; the class options and the effects once.
    void StorePriestAbsorbs()
    {
        static bool stored = false;
        struct Row
        {
            uint32 spellId;
            uint32 icon;
            uint32 options;
            SpellClassOptionsEntry* optionsRow;
            uint64 mask;
        };
        Row const rows[3] =
        {
            { kPowerWordShield, 566, kOptionsPowerWordShield, &s_optionsPowerWordShield, UI64LIT(0x1) },
            { kDivineAegis, 2820, kOptionsDivineAegis, &s_optionsDivineAegis, UI64LIT(0x1) << 56 },
            { kOtherPriestAbsorb, 0, kOptionsOtherAbsorb, &s_optionsOtherAbsorb, UI64LIT(0x2) },
        };
        for (std::size_t i = 0; i < 3; ++i)
        {
            SpellEntry& row = s_priestAbsorbRows[i].Entry();
            row.ID = rows[i].spellId;
            row.SpellIconID = rows[i].icon;
            row.ClassOptionsID = rows[i].options;
            sSpellStore.SetEntry(rows[i].spellId, &row);
            if (stored)
            {
                continue;
            }
            rows[i].optionsRow->SpellClassSet = SPELLFAMILY_PRIEST;
            rows[i].optionsRow->SpellClassMask = ClassFamilyMask(rows[i].mask);
            sSpellClassOptionsStore.SetEntry(rows[i].options, rows[i].optionsRow);
            SpellEffectEntry& effect = s_priestAbsorbRows[i].effect;
            effect.SpellID = rows[i].spellId;
            effect.EffectIndex = EFFECT_INDEX_0;
            effect.Effect = SPELL_EFFECT_APPLY_AURA;
            effect.EffectAura = SPELL_AURA_SCHOOL_ABSORB;
            effect.EffectMiscValue_0 = SPELL_SCHOOL_MASK_ALL;
            AddSpellEffectEntry(&effect);
        }
        stored = true;
    }

    /// Takes the three priest absorbs out of the spell store.
    void ForgetPriestAbsorbs()
    {
        for (uint32 spellId : { kPowerWordShield, kDivineAegis, kOtherPriestAbsorb })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_DivineAegisAndPowerWordShieldStandTogetherInEitherOrder)
{
    StorePriestAbsorbs();

    // Either arriving beside the other keeps it.
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivineAegis, kPowerWordShield));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kPowerWordShield, kDivineAegis));

    // The generic rule stands for every other priest absorb of their shape, against each of them both ways.
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kPowerWordShield));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kPowerWordShield, kOtherPriestAbsorb));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kDivineAegis));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kDivineAegis, kOtherPriestAbsorb));

    ForgetPriestAbsorbs();
    CHECK(sSpellStore.LookupEntry(kDivineAegis) == NULL);
}

// Strength of Soul's immunities and Weakened Soul stand together. The rows are the client's shapes, built in the
// stores: each a priest spell (class set 6) of icon 177, Weakened Soul (6788) on mask 0x20000000, the two immunities
// (96266, 96267) on mask 0, beside a third priest aura of that icon and mask, which the generic same-icon rule keeps
// from standing beside any of them. The rows hold no effect: the rule reads the effects only for a spell modifier,
// which none of the client's three holds. The test takes the spell rows out of the spell store again.
namespace
{
    const uint32 kWeakenedSoul = 6788;
    const uint32 kSoulImmunities[] = { 96266, 96267 };
    const uint32 kOtherSoulIconAura = 94339;
    const uint32 kOptionsWeakenedSoul = 94463;
    const uint32 kOptionsSoulImmunity = 94464;

    SpellClassOptionsEntry s_optionsWeakenedSoul;
    SpellClassOptionsEntry s_optionsSoulImmunity;
    ServerSpell s_soulIconRows[4];

    /// Puts Weakened Soul, the two immunities and the third aura into the spell store and their class options into
    /// theirs; the class options once.
    void StoreSoulIconRows()
    {
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            s_optionsWeakenedSoul.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsWeakenedSoul.SpellClassMask = ClassFamilyMask(UI64LIT(0x20000000));
            s_optionsSoulImmunity.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsSoulImmunity.SpellClassMask = ClassFamilyMask(UI64LIT(0));
            sSpellClassOptionsStore.SetEntry(kOptionsWeakenedSoul, &s_optionsWeakenedSoul);
            sSpellClassOptionsStore.SetEntry(kOptionsSoulImmunity, &s_optionsSoulImmunity);
        }
        uint32 const ids[4] = { kWeakenedSoul, kSoulImmunities[0], kSoulImmunities[1], kOtherSoulIconAura };
        for (std::size_t i = 0; i < 4; ++i)
        {
            SpellEntry& row = s_soulIconRows[i].Entry();
            row.ID = ids[i];
            row.SpellIconID = 177;
            row.ClassOptionsID = ids[i] == kWeakenedSoul ? kOptionsWeakenedSoul : kOptionsSoulImmunity;
            sSpellStore.SetEntry(ids[i], &row);
        }
    }

    /// Takes them out of the spell store.
    void ForgetSoulIconRows()
    {
        for (uint32 spellId : { kWeakenedSoul, kSoulImmunities[0], kSoulImmunities[1], kOtherSoulIconAura })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_StrengthOfSoulsImmunitiesAndWeakenedSoulStandTogetherInEitherOrder)
{
    StoreSoulIconRows();

    // Either immunity arriving beside Weakened Soul keeps it, and Weakened Soul arriving beside either keeps it.
    for (uint32 immunity : kSoulImmunities)
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(immunity, kWeakenedSoul));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kWeakenedSoul, immunity));
    }

    // The generic rule stands for the icon's other pairs: the third aura against each of them both ways, and the two
    // immunities against each other.
    for (uint32 spellId : { kWeakenedSoul, kSoulImmunities[0], kSoulImmunities[1] })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherSoulIconAura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherSoulIconAura));
    }
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSoulImmunities[0], kSoulImmunities[1]));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSoulImmunities[1], kSoulImmunities[0]));

    // Divine Aegis and Power Word: Shield still stand together beside them, and the generic rule still keeps the third
    // priest absorb from either.
    StorePriestAbsorbs();
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivineAegis, kPowerWordShield));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kPowerWordShield, kDivineAegis));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kPowerWordShield));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kDivineAegis));
    ForgetPriestAbsorbs();

    ForgetSoulIconRows();
    CHECK(sSpellStore.LookupEntry(kWeakenedSoul) == NULL);
}

// Echo of Light's heal (77489) and Divine Plea (54428) stand together. The rows are the client's shapes, built in the
// stores: both of icon 2821, the heal a spell of no class options whose effect 0 is a periodic heal, Divine Plea a
// paladin spell (class set 10, mask 0 / 0x1) whose effect 0 restores mana over time and whose effect 1 is a percent
// spell modifier, at an index the heal has no effect at, so the generic same-icon rule would keep them apart; beside a
// third aura of that icon and the heal's shape (the encounters' Fountain of Light and Twilight Renewal are such
// auras), which the rule keeps from standing beside either. The test takes the spell rows out of the spell store
// again; the class options and the effects stay with the static rows they point at.
namespace
{
    const uint32 kEchoOfLightHeal = 77489;
    const uint32 kDivinePlea = 54428;
    const uint32 kOtherEchoIconAura = 94345;
    const uint32 kOptionsDivinePlea = 94466;
    const uint32 kEchoIcon = 2821;

    SpellClassOptionsEntry s_optionsDivinePlea;
    ServerSpell s_echoIconRows[3];
    SpellEffectEntry s_divinePleaModifier;

    /// Puts the heal, Divine Plea and the third aura into the spell store, Divine Plea's class options into theirs and
    /// the effects beside them; the class options and the effects once.
    void StoreEchoIconRows()
    {
        static bool stored = false;
        uint32 const ids[3] = { kEchoOfLightHeal, kDivinePlea, kOtherEchoIconAura };
        for (std::size_t i = 0; i < 3; ++i)
        {
            SpellEntry& row = s_echoIconRows[i].Entry();
            row.ID = ids[i];
            row.SpellIconID = kEchoIcon;
            row.ClassOptionsID = ids[i] == kDivinePlea ? kOptionsDivinePlea : 0;
            sSpellStore.SetEntry(ids[i], &row);
            if (stored)
            {
                continue;
            }
            SpellEffectEntry& effect = s_echoIconRows[i].effect;
            effect.SpellID = ids[i];
            effect.EffectIndex = EFFECT_INDEX_0;
            effect.Effect = SPELL_EFFECT_APPLY_AURA;
            effect.EffectAura = ids[i] == kDivinePlea ? SPELL_AURA_OBS_MOD_MANA : SPELL_AURA_PERIODIC_HEAL;
            AddSpellEffectEntry(&effect);
        }
        if (!stored)
        {
            s_optionsDivinePlea.SpellClassSet = SPELLFAMILY_PALADIN;
            s_optionsDivinePlea.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0x1);
            sSpellClassOptionsStore.SetEntry(kOptionsDivinePlea, &s_optionsDivinePlea);
            s_divinePleaModifier.SpellID = kDivinePlea;
            s_divinePleaModifier.EffectIndex = EFFECT_INDEX_1;
            s_divinePleaModifier.Effect = SPELL_EFFECT_APPLY_AURA;
            s_divinePleaModifier.EffectAura = SPELL_AURA_ADD_PCT_MODIFIER;
            AddSpellEffectEntry(&s_divinePleaModifier);
        }
        stored = true;
    }

    /// Takes them out of the spell store.
    void ForgetEchoIconRows()
    {
        for (uint32 spellId : { kEchoOfLightHeal, kDivinePlea, kOtherEchoIconAura })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_EchoOfLightsHealAndDivinePleaStandTogetherInEitherOrder)
{
    StoreEchoIconRows();
    CHECK(sSpellStore.LookupEntry(kDivinePlea)->GetSpellFamilyName() == SPELLFAMILY_PALADIN);
    CHECK(sSpellStore.LookupEntry(kEchoOfLightHeal)->GetSpellClassOptions() == NULL);

    // The heal arriving beside Divine Plea keeps it, and Divine Plea arriving beside the heal keeps it.
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kEchoOfLightHeal, kDivinePlea));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivinePlea, kEchoOfLightHeal));

    // The generic rule stands for the icon's other pairs: the third aura against each of them, both ways.
    for (uint32 spellId : { kEchoOfLightHeal, kDivinePlea })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherEchoIconAura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherEchoIconAura));
    }

    // Divine Aegis and Power Word: Shield still stand together beside them.
    StorePriestAbsorbs();
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivineAegis, kPowerWordShield));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kPowerWordShield, kDivineAegis));
    ForgetPriestAbsorbs();

    ForgetEchoIconRows();
    CHECK(sSpellStore.LookupEntry(kEchoOfLightHeal) == NULL);
    CHECK(sSpellStore.LookupEntry(kDivinePlea) == NULL);
}

// Holy Word: Sanctuary's caster aura (88685) and Divine Hymn's healing buff (64844) stand together. The rows are the
// client's shapes, built in the stores: each a priest spell (class set 6) of icon 2845, Sanctuary on mask 0x200000 /
// 0 / 0x400000 and the buff on mask 0 / 0 / 0x4, beside a third priest aura of that icon, which the generic same-icon
// rule keeps from standing beside either. The rows hold no effect: the rule reads the effects only for a spell
// modifier, which neither of the client's two holds. The test takes the spell rows out of the spell store again.
namespace
{
    const uint32 kSanctuaryAura = 88685;
    const uint32 kHymnBuff = 64844;
    const uint32 kOtherSanctuaryIconAura = 94343;
    const uint32 kOptionsSanctuary = 94467;
    const uint32 kOptionsHymnBuff = 94468;
    const uint32 kSanctuaryIcon = 2845;

    SpellClassOptionsEntry s_optionsSanctuary;
    SpellClassOptionsEntry s_optionsHymnBuff;
    ServerSpell s_sanctuaryIconRows[3];

    /// Puts Sanctuary's aura, the Hymn's buff and the third aura into the spell store and their class options into
    /// theirs; the class options once.
    void StoreSanctuaryIconRows()
    {
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            s_optionsSanctuary.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsSanctuary.SpellClassMask = ClassFamilyMask(UI64LIT(0x200000), 0x400000);
            s_optionsHymnBuff.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsHymnBuff.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0x4);
            sSpellClassOptionsStore.SetEntry(kOptionsSanctuary, &s_optionsSanctuary);
            sSpellClassOptionsStore.SetEntry(kOptionsHymnBuff, &s_optionsHymnBuff);
        }
        uint32 const ids[3] = { kSanctuaryAura, kHymnBuff, kOtherSanctuaryIconAura };
        for (std::size_t i = 0; i < 3; ++i)
        {
            SpellEntry& row = s_sanctuaryIconRows[i].Entry();
            row.ID = ids[i];
            row.SpellIconID = kSanctuaryIcon;
            row.ClassOptionsID = ids[i] == kSanctuaryAura ? kOptionsSanctuary : kOptionsHymnBuff;
            sSpellStore.SetEntry(ids[i], &row);
        }
    }

    /// Takes them out of the spell store.
    void ForgetSanctuaryIconRows()
    {
        for (uint32 spellId : { kSanctuaryAura, kHymnBuff, kOtherSanctuaryIconAura })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_SanctuarysAuraAndDivineHymnsBuffStandTogetherInEitherOrder)
{
    StoreSanctuaryIconRows();

    // Either arriving beside the other keeps it.
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kSanctuaryAura, kHymnBuff));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kHymnBuff, kSanctuaryAura));

    // The generic rule stands for the icon's other pairs: the third aura against each of them, both ways.
    for (uint32 spellId : { kSanctuaryAura, kHymnBuff })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherSanctuaryIconAura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherSanctuaryIconAura));
    }

    // The two pairs of the priest's earlier waves still stand together beside them, and the generic rule still keeps
    // the third priest absorb from either of the first.
    StorePriestAbsorbs();
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivineAegis, kPowerWordShield));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kPowerWordShield, kDivineAegis));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kPowerWordShield));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kDivineAegis));
    ForgetPriestAbsorbs();
    StoreEchoIconRows();
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kEchoOfLightHeal, kDivinePlea));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivinePlea, kEchoOfLightHeal));
    ForgetEchoIconRows();

    ForgetSanctuaryIconRows();
    CHECK(sSpellStore.LookupEntry(kSanctuaryAura) == NULL);
    CHECK(sSpellStore.LookupEntry(kHymnBuff) == NULL);
}

TEST(SpellTables_ShadowformAndItsTwoLooksAreTheOnlyPairsOfTheLookTable)
{
    CHECK(Spells::IsShadowformWithItsLook(15473, 107903));
    CHECK(Spells::IsShadowformWithItsLook(15473, 107904));

    // The form comes first: the answer is for the pair in that order, and the looks are not a pair of each other.
    CHECK(!Spells::IsShadowformWithItsLook(107903, 15473));
    CHECK(!Spells::IsShadowformWithItsLook(107904, 15473));
    CHECK(!Spells::IsShadowformWithItsLook(107903, 107904));
    CHECK(!Spells::IsShadowformWithItsLook(15473, 15473));

    // Glyph of Shadow (107906), the form's own boost (49868), the second form visual (105431) and an id no table holds
    // are no look of the form.
    for (uint32 spellId : { 107906u, 49868u, 105431u, 12345u, 0u })
    {
        CHECK(!Spells::IsShadowformWithItsLook(15473, spellId));
    }
    CHECK(!Spells::IsShadowformWithItsLook(0, 107903));
    CHECK(!Spells::IsShadowformWithItsLook(49868, 107903));
}

TEST(SpellTables_JinxSecondariesAndTheFourCostAurasAreTheOnlyPairsOfTheJinxTables)
{
    for (uint32 secondaryId : { 85547u, 86105u })
    {
        for (uint32 costId : { 85539u, 85540u, 85541u, 85542u })
        {
            CHECK(Spells::IsJinxSecondaryWithACostAura(secondaryId, costId));
            // The secondary comes first: the answer is for the pair in that order.
            CHECK(!Spells::IsJinxSecondaryWithACostAura(costId, secondaryId));
        }
    }

    // The two secondaries are no pair of each other, nor the cost auras; the curses themselves (Curse of the Elements
    // 1490, Curse of Weakness 702), the talents (18179, 85479) and an id no table holds are in neither table.
    CHECK(!Spells::IsJinxSecondaryWithACostAura(85547, 86105));
    CHECK(!Spells::IsJinxSecondaryWithACostAura(85539, 85540));
    for (uint32 spellId : { 1490u, 702u, 18179u, 85479u, 12345u, 0u })
    {
        CHECK(!Spells::IsJinxSecondaryWithACostAura(spellId, 85539));
        CHECK(!Spells::IsJinxSecondaryWithACostAura(86105, spellId));
    }
}

TEST(SpellTables_BaneOfDoomBaneOfAgonyAndBaneOfHavocAreTheOnlyWarlockBanes)
{
    for (uint32 spellId : { 603u, 980u, 80240u })
    {
        CHECK(Spells::IsWarlockBane(spellId));
    }

    // The four curses (Weakness 702, the Elements 1490, Tongues 1714, Exhaustion 18223), the old Curse of Agony and its
    // two copies (18671, 69404, 71112), the spells beside the three and an id no table holds are no bane.
    for (uint32 spellId : { 702u, 1490u, 1714u, 18223u, 18671u, 69404u, 71112u, 602u, 604u, 979u, 981u, 80239u, 80241u,
                            12345u, 0u })
    {
        CHECK(!Spells::IsWarlockBane(spellId));
    }

    // The table holds exactly its three rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::IsWarlockBane(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(3));
}

// Shadowform (15473) and its looks (107903, 107904) stand together. The rows are the client's shapes, built in the
// stores: priest spells (class set 6, mask 0) of icon 1552, with no effect, which the same-icon rule reads only for a
// spell modifier that neither the form nor a look holds, beside a third priest aura of that icon, which the generic rule
// keeps from standing beside any of them. The test takes the spell rows out of the spell store again.
namespace
{
    const uint32 kShadowform = 15473;
    const uint32 kShadowformLook = 107903;
    const uint32 kShadowformGlyphedLook = 107904;
    const uint32 kOtherShadowformIconAura = 94346;
    const uint32 kOptionsShadowform = 94469;
    const uint32 kShadowformIcon = 1552;

    SpellClassOptionsEntry s_optionsShadowform;
    ServerSpell s_shadowformIconRows[4];

    /// Puts the form, its two looks and the third aura into the spell store and their class options into theirs; the
    /// class options once.
    void StoreShadowformIconRows()
    {
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            s_optionsShadowform.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsShadowform.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0);
            sSpellClassOptionsStore.SetEntry(kOptionsShadowform, &s_optionsShadowform);
        }
        uint32 const ids[4] = { kShadowform, kShadowformLook, kShadowformGlyphedLook, kOtherShadowformIconAura };
        for (std::size_t i = 0; i < 4; ++i)
        {
            SpellEntry& row = s_shadowformIconRows[i].Entry();
            row.ID = ids[i];
            row.SpellIconID = kShadowformIcon;
            row.ClassOptionsID = kOptionsShadowform;
            sSpellStore.SetEntry(ids[i], &row);
        }
    }

    /// Takes them out of the spell store.
    void ForgetShadowformIconRows()
    {
        for (uint32 spellId : { kShadowform, kShadowformLook, kShadowformGlyphedLook, kOtherShadowformIconAura })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_ShadowformAndItsLookStandTogetherInEitherOrder)
{
    StoreShadowformIconRows();

    // The look arriving beside the form keeps it, and the form arriving beside a look keeps it, for both looks.
    for (uint32 look : { kShadowformLook, kShadowformGlyphedLook })
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(look, kShadowform));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kShadowform, look));
    }

    // The generic rule stands for the icon's other pairs: the two looks against each other, and the third aura against
    // each of the three, both ways.
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kShadowformLook, kShadowformGlyphedLook));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kShadowformGlyphedLook, kShadowformLook));
    for (uint32 spellId : { kShadowform, kShadowformLook, kShadowformGlyphedLook })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherShadowformIconAura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherShadowformIconAura));
    }

    ForgetShadowformIconRows();
    CHECK(sSpellStore.LookupEntry(kShadowform) == NULL);
    CHECK(sSpellStore.LookupEntry(kShadowformLook) == NULL);
}

namespace
{
    const uint32 kAftermathDaze = 18118;
    const uint32 kAftermathStun = 85387;
    const uint32 kBaneOfHavoc = 80240;
    const uint32 kHavocTracker = 85466;
    const uint32 kOtherIcon11Aura = 94300;
    const uint32 kOtherIcon5005Aura = 94340;
    const uint32 kOptionsWarlockPairs = 94341;
    const uint32 kDazeIcon = 11;
    const uint32 kHavocIcon = 5005;

    SpellClassOptionsEntry s_optionsWarlockPairs;
    ServerSpell s_warlockPairRows[6];

    /// Puts the two pairs the warlock's talents add to the stacking table into the spell store, each pair's spells and
    /// one other aura of their icon beside them: Aftermath's daze and stun (icon 11, no class set), Bane of Havoc (a
    /// warlock spell) and its tracker (no class set, as the client's data has it) of icon 5005, and a warlock aura of
    /// icon 5005 the table does not name. None has an effect, so no spell modifier exempts the generic same-icon rule.
    void StoreWarlockPairRows()
    {
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            s_optionsWarlockPairs.SpellClassSet = SPELLFAMILY_WARLOCK;
            s_optionsWarlockPairs.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0);
            sSpellClassOptionsStore.SetEntry(kOptionsWarlockPairs, &s_optionsWarlockPairs);
        }
        struct Row
        {
            uint32 spellId;
            uint32 icon;
            uint32 options;
        };
        Row const rows[6] =
        {
            { kAftermathDaze, kDazeIcon, 0 }, { kAftermathStun, kDazeIcon, 0 }, { kOtherIcon11Aura, kDazeIcon, 0 },
            { kBaneOfHavoc, kHavocIcon, kOptionsWarlockPairs }, { kHavocTracker, kHavocIcon, 0 },
            { kOtherIcon5005Aura, kHavocIcon, kOptionsWarlockPairs },
        };
        for (std::size_t i = 0; i < 6; ++i)
        {
            SpellEntry& row = s_warlockPairRows[i].Entry();
            row.ID = rows[i].spellId;
            row.SpellIconID = rows[i].icon;
            row.ClassOptionsID = rows[i].options;
            sSpellStore.SetEntry(rows[i].spellId, &row);
        }
    }

    /// Takes them out of the spell store.
    void ForgetWarlockPairRows()
    {
        for (uint32 spellId : { kAftermathDaze, kAftermathStun, kOtherIcon11Aura, kBaneOfHavoc, kHavocTracker,
                                kOtherIcon5005Aura })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_AftermathsDazeAndStunStandTogetherInEitherOrder)
{
    StoreWarlockPairRows();

    // The two share an icon and have no modifier effect, so the generic rule would have either replace the other; the
    // warlock's table answers first, in either order.
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kAftermathDaze, kAftermathStun));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kAftermathStun, kAftermathDaze));

    // The generic rule stands for another aura of their icon, against each of the two, both ways.
    for (uint32 spellId : { kAftermathDaze, kAftermathStun })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherIcon11Aura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherIcon11Aura));
    }

    // The table's own answer, both ways.
    CHECK_EQ(int(Spells::WarlockStackingAnswer(kAftermathDaze, kAftermathStun)), int(Spells::WARLOCK_STACKING_STACK));
    CHECK_EQ(int(Spells::WarlockStackingAnswer(kAftermathStun, kAftermathDaze)), int(Spells::WARLOCK_STACKING_STACK));

    ForgetWarlockPairRows();
    CHECK(sSpellStore.LookupEntry(kAftermathDaze) == NULL);
}

TEST(SpellTables_BaneOfHavocAndItsTrackerStandTogetherInEitherOrder)
{
    StoreWarlockPairRows();

    // Bane of Havoc (a warlock spell) and its tracker (no class set) share an icon and are neither passive: another
    // warlock's Havoc would take his tracker off a warlock, and his own tracker would take an enemy's Havoc off him. The
    // table answers first, in either order.
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kBaneOfHavoc, kHavocTracker));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kHavocTracker, kBaneOfHavoc));

    // The generic rule stands for another aura of their icon, a warlock's too, against each of the two, both ways.
    for (uint32 spellId : { kBaneOfHavoc, kHavocTracker })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherIcon5005Aura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherIcon5005Aura));
    }

    CHECK_EQ(int(Spells::WarlockStackingAnswer(kBaneOfHavoc, kHavocTracker)), int(Spells::WARLOCK_STACKING_STACK));
    CHECK_EQ(int(Spells::WarlockStackingAnswer(kHavocTracker, kBaneOfHavoc)), int(Spells::WARLOCK_STACKING_STACK));

    ForgetWarlockPairRows();
    CHECK(sSpellStore.LookupEntry(kBaneOfHavoc) == NULL);
}

// The warlock's buffs that cut a casting time have one same effect in one family; the table answers before the rule of
// equal effects would. Two ranks of Backdraft, and a buff beside itself, are left to the other rules.
TEST(SpellTables_TheWarlocksCastTimeBuffsStandTogether)
{
    uint32 const buffs[] = { 17941, 34936, 47283, 54277, 88448 };
    for (uint32 one : buffs)
    {
        for (uint32 other : buffs)
        {
            CHECK_EQ(int(Spells::WarlockStackingAnswer(one, other)),
                     int(one == other ? Spells::WARLOCK_STACKING_NONE : Spells::WARLOCK_STACKING_STACK));
        }
        CHECK_EQ(int(Spells::WarlockStackingAnswer(one, 172)), int(Spells::WARLOCK_STACKING_NONE));
    }
    CHECK_EQ(int(Spells::WarlockStackingAnswer(54274, 54277)), int(Spells::WARLOCK_STACKING_NONE));
    for (uint32 school = 54370; school <= 54375; ++school)
    {
        CHECK(Spells::StandsBesideIconMates(school));
    }
}

TEST(SpellTables_TheMagesArmorsAndPolymorphsAreClassifiedById)
{
    for (uint32 spellId : { 6117u, 7302u, 30482u, 35915u, 35917u, 36881u, 79563u })
    {
        CHECK_EQ(int(Spells::MageSpellSpecific(spellId)), int(SPELL_MAGE_ARMOR));
    }
    for (uint32 spellId : { 118u, 28271u, 28272u, 61305u, 61721u, 53325u, 59634u, 61025u, 61780u, 71319u })
    {
        CHECK_EQ(int(Spells::MageSpellSpecific(spellId)), int(SPELL_MAGE_POLYMORPH));
    }

    // Blink, Fireball, Demon Armor (the warlock's table) and ids no table holds are normal
    for (uint32 spellId : { 0u, 12345u, 1953u, 133u, 687u })
    {
        CHECK_EQ(int(Spells::MageSpellSpecific(spellId)), int(SPELL_NORMAL));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::MageSpellSpecific(spellId) != SPELL_NORMAL)
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(17));
}

TEST(SpellTables_TheMagesBlizzardChilledLivingBombIgnitePyroblastAndIntellectPairsStandTogetherInEitherOrder)
{
    // Blizzard and a Chilled or Cone of Cold, Living Bomb and Ignite (and Languish), Fireball (and a creature's Throw) and
    // Pyroblast, Arcane Brilliance or Intellect and Insight
    const uint32 pairs[][2] =
    {
        { 10, 12485 }, { 10, 6136 }, { 44457, 12654 }, { 82886, 71023 }, { 133, 11366 }, { 38557, 92315 }, { 18820, 1459 },
        { 18820, 32557 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::MageSpellsStack(pair[0], pair[1]));
        CHECK(Spells::MageSpellsStack(pair[1], pair[0]));
    }

    // A spell beside itself, two kinds that no rule pairs, two spells of one kind, Blink and Improved Blink (family 0 in
    // the data, no rule), Mana Shield and the missing Detect Invisibility (132), Insight beside itself and 0 do not
    const uint32 apart[][2] =
    {
        { 10, 10 }, { 10, 133 }, { 133, 12654 }, { 1459, 13326 }, { 1953, 61995 }, { 1463, 132 }, { 18820, 18820 }, { 0, 10 },
    };
    for (auto const& pair : apart)
    {
        CHECK(!Spells::MageSpellsStack(pair[0], pair[1]));
        CHECK(!Spells::MageSpellsStack(pair[1], pair[0]));
    }

    // Each kind's partners, counted against one id of the partner kind: the table's 126 rows, each of one kind
    const uint32 probes[][2] =
    {
        { 12485, 14 }, { 10, 44 }, { 12654, 2 }, { 44457, 2 }, { 11366, 50 }, { 133, 2 }, { 18820, 11 }, { 1459, 1 },
    };
    for (auto const& probe : probes)
    {
        uint32 rows = 0;
        for (uint32 spellId = 0; spellId < 1000000; ++spellId)
        {
            if (Spells::MageSpellsStack(spellId, probe[0]))
            {
                ++rows;
            }
        }
        CHECK_EQ(rows, probe[1]);
    }
}

TEST(SpellTables_ThePriestsWellFedFoodsAreClassifiedById)
{
    // Blessed Sunfruit, Blessed Sunfruit Juice and Alterac Spring Water
    for (uint32 spellId : { 18125u, 18141u, 23697u })
    {
        CHECK_EQ(int(Spells::PriestSpellSpecific(spellId)), int(SPELL_WELL_FED));
    }

    // Mage Armor (the mage's table) and ids no table holds are normal
    for (uint32 spellId : { 0u, 12345u, 17u, 585u, 6117u })
    {
        CHECK_EQ(int(Spells::PriestSpellSpecific(spellId)), int(SPELL_NORMAL));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::PriestSpellSpecific(spellId) != SPELL_NORMAL)
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(3));
}

TEST(SpellTables_ThePriestsDevouringPlagueChakraStarshardsShadowWordPainAndDispersionPairsStandTogetherInEitherOrder)
{
    // Devouring Plague and Chakra, a Starshards or a Holy Word and Shadow Word: Pain, Dispersion and its regeneration
    const uint32 pairs[][2] =
    {
        { 2944, 14751 }, { 27636, 589 }, { 88625, 27605 }, { 88684, 589 }, { 88685, 589 }, { 88686, 27605 },
        { 47585, 60069 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::PriestSpellsStack(pair[0], pair[1]));
        CHECK(Spells::PriestSpellsStack(pair[1], pair[0]));
    }

    // A spell beside itself, two kinds that no rule pairs, two spells of one kind, Dispersion and Power Word: Shield's
    // Weakened Soul (6788 is not a row), Chakra and Shadow Word: Pain, 0, and the mage's Blizzard and Chilled (this
    // table says false) do not
    const uint32 apart[][2] =
    {
        { 2944, 2944 }, { 2944, 589 }, { 589, 27605 }, { 88625, 88684 }, { 47585, 63230 }, { 14751, 589 }, { 0, 2944 },
        { 10, 12485 },
    };
    for (auto const& pair : apart)
    {
        CHECK(!Spells::PriestSpellsStack(pair[0], pair[1]));
        CHECK(!Spells::PriestSpellsStack(pair[1], pair[0]));
    }

    // Each kind's partners, counted against one id of the partner kind: the table's 11 rows, each of one kind
    const uint32 probes[][2] =
    {
        { 14751, 1 }, { 2944, 1 }, { 589, 5 }, { 27636, 2 }, { 60069, 1 }, { 47585, 1 },
    };
    uint32 sum = 0;
    for (auto const& probe : probes)
    {
        uint32 rows = 0;
        for (uint32 spellId = 0; spellId < 1000000; ++spellId)
        {
            if (Spells::PriestSpellsStack(spellId, probe[0]))
            {
                ++rows;
            }
        }
        CHECK_EQ(rows, probe[1]);
        sum += rows;
    }
    CHECK_EQ(sum, uint32(11));
}

TEST(SpellTables_TheShamansElementalShieldsAreClassifiedById)
{
    // Lightning Shield, Earth Shield, the Ten Storms free shield (by id), the damage spells and creature copies carrying
    // the mask bits 10, 37 or 42, and Water Shield with its copy and their orbs
    for (uint32 spellId : { 324u, 974u, 23552u, 26364u, 27635u, 32642u, 34828u, 35320u, 52127u, 52128u, 79949u, 79950u,
                            88767u })
    {
        CHECK_EQ(int(Spells::ShamanSpellSpecific(spellId)), int(SPELL_ELEMENTAL_SHIELD));
    }

    // Ghost Wolf, Windfury Weapon, Bloodlust, the mage's and priest's rows and ids no table holds are normal
    for (uint32 spellId : { 0u, 12345u, 2645u, 8232u, 2825u, 6117u, 18125u, 23553u })
    {
        CHECK_EQ(int(Spells::ShamanSpellSpecific(spellId)), int(SPELL_NORMAL));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::ShamanSpellSpecific(spellId) != SPELL_NORMAL)
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(13));
}

TEST(SpellTables_TheShamansGhostWolfAurasAndBloodlustWithBloodthirstStandTogetherInEitherOrder)
{
    // The six pairs of the four Ghost Wolf auras, and Bloodlust with the warrior's Bloodthirst aura
    const uint32 pairs[][2] =
    {
        { 2645, 67116 }, { 2645, 45528 }, { 2645, 47017 }, { 67116, 45528 }, { 67116, 47017 }, { 45528, 47017 },
        { 2825, 23885 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::ShamanSpellsStack(pair[0], pair[1]));
        CHECK(Spells::ShamanSpellsStack(pair[1], pair[0]));
    }

    // A spell beside itself, two shields, Bloodlust with itself, a Windfury Weapon with its passive, Bloodthirst with
    // Ghost Wolf and 0 do not
    const uint32 apart[][2] =
    {
        { 2645, 2645 }, { 324, 52127 }, { 2825, 2825 }, { 8232, 33757 }, { 23885, 2645 }, { 0, 2645 }, { 2825, 2645 },
    };
    for (auto const& pair : apart)
    {
        CHECK(!Spells::ShamanSpellsStack(pair[0], pair[1]));
        CHECK(!Spells::ShamanSpellsStack(pair[1], pair[0]));
    }

    // Each kind's partners, counted over every id: a Ghost Wolf aura stands with the three others, Bloodlust and
    // Bloodthirst with each other alone
    const uint32 probes[][2] =
    {
        { 2645, 3 }, { 45528, 3 }, { 47017, 3 }, { 67116, 3 }, { 2825, 1 }, { 23885, 1 },
    };
    for (auto const& probe : probes)
    {
        uint32 rows = 0;
        for (uint32 spellId = 0; spellId < 1000000; ++spellId)
        {
            if (Spells::ShamanSpellsStack(spellId, probe[0]))
            {
                ++rows;
            }
        }
        CHECK_EQ(rows, probe[1]);
    }
}

TEST(SpellTables_TheWarriorsHamstringRendAndStanceAurasStandTogetherWithTheirPartnersInEitherOrder)
{
    // Hamstring (and the second Improved Hamstring spell of its mask bit) with Improved Hamstring's root; Rend (and the
    // Gushing Wounds) with Deep Wounds (and Deep Wound); Defensive Stance with each of the ten Armor auras
    const uint32 pairs[][2] =
    {
        { 1715, 23694 }, { 24428, 23694 },
        { 772, 12721 }, { 94009, 12721 }, { 84939, 43104 }, { 84124, 12721 }, { 84154, 43104 },
        { 71, 8091 }, { 71, 8094 }, { 71, 8095 }, { 71, 9234 }, { 71, 12175 }, { 71, 33079 }, { 71, 43196 },
        { 71, 58452 }, { 71, 58453 }, { 71, 89344 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::WarriorSpellsStack(pair[0], pair[1]));
        CHECK(Spells::WarriorSpellsStack(pair[1], pair[0]));
    }

    // A pair the table does not name falls to the old rules: a spell beside itself, Hamstring with Rend, the root with
    // Deep Wounds, an Armor aura with Hamstring, two scrolls, Battle Shout with Rampage, the stance with a stance,
    // Bloodthirst with Bloodlust (the shaman's), and 0
    const uint32 apart[][2] =
    {
        { 1715, 1715 }, { 1715, 772 }, { 23694, 12721 }, { 8091, 1715 }, { 8091, 8094 }, { 6673, 29801 },
        { 71, 2457 }, { 71, 71 }, { 23885, 2825 }, { 0, 1715 }, { 23694, 23694 }, { 772, 94009 }, { 12721, 43104 },
    };
    for (auto const& pair : apart)
    {
        CHECK(!Spells::WarriorSpellsStack(pair[0], pair[1]));
        CHECK(!Spells::WarriorSpellsStack(pair[1], pair[0]));
    }

    // Each kind's partners, counted over every id: the root stands with the two Hamstring spells, a Hamstring with the
    // root alone, Rend with the two Deep Wounds, Deep Wounds with the five Rend spells, the stance with ten scrolls,
    // a scroll with the stance alone
    const uint32 probes[][2] =
    {
        { 23694, 2 }, { 1715, 1 }, { 24428, 1 }, { 772, 2 }, { 12721, 5 }, { 43104, 5 }, { 71, 10 }, { 89344, 1 },
    };
    for (auto const& probe : probes)
    {
        uint32 rows = 0;
        for (uint32 spellId = 0; spellId < 1000000; ++spellId)
        {
            if (Spells::WarriorSpellsStack(spellId, probe[0]))
            {
                ++rows;
            }
        }
        CHECK_EQ(rows, probe[1]);
    }
}

TEST(SpellTables_TheWarriorsNineStancesExcludeEachOtherInEitherOrderAndNothingElseDoes)
{
    // The players' three (2457, 71, 2458), the Black Temple creature's (41099, 41100, 41101) and Bjarngrim's (53790,
    // 53791, 53792): every pair of two different ids, in both orders (36 pairs, 72 answers)
    const uint32 stances[] = { 2457, 71, 2458, 41099, 41100, 41101, 53790, 53791, 53792 };
    uint32 answers = 0;
    for (uint32 a : stances)
    {
        for (uint32 b : stances)
        {
            if (a != b)
            {
                CHECK(Spells::WarriorStancesExclude(a, b));
                ++answers;
            }
        }
        // a stance beside itself is no pair
        CHECK(!Spells::WarriorStancesExclude(a, a));
    }
    CHECK_EQ(answers, uint32(72));

    // a stance with another warrior spell, the W1 pair, the shaman's pair and 0
    CHECK(!Spells::WarriorStancesExclude(71, 8091));
    CHECK(!Spells::WarriorStancesExclude(8091, 71));
    CHECK(!Spells::WarriorStancesExclude(2457, 1715));
    CHECK(!Spells::WarriorStancesExclude(23885, 2825));
    CHECK(!Spells::WarriorStancesExclude(0, 2457));
    CHECK(!Spells::WarriorStancesExclude(0, 0));

    // each stance excludes exactly the eight others, counted over every id
    for (uint32 stance : stances)
    {
        uint32 rows = 0;
        for (uint32 spellId = 0; spellId < 100000; ++spellId)
        {
            if (Spells::WarriorStancesExclude(spellId, stance))
            {
                ++rows;
            }
        }
        CHECK_EQ(rows, uint32(8));
    }
}

TEST(SpellTables_TheWarriorsStancesReachTheStackingRuleInEitherOrder)
{
    // Rows with the client's ids and no icon, effects or class options, so that only the table can answer true
    uint32 const ids[] = { 41099, 41100, 53790, 53792, 2457, 71, 8091 };
    static ServerSpell rows[7];
    for (std::size_t i = 0; i < 7; ++i)
    {
        SpellEntry& row = rows[i].Entry();
        row.ID = ids[i];
        sSpellStore.SetEntry(ids[i], &row);
    }

    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(41099, 41100));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(41100, 41099));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(53790, 53792));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(53792, 53790));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(2457, 71));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(71, 2457));

    // the W1 pair stands: Defensive Stance with an Armor scroll
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(71, 8091));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(8091, 71));

    // Bloodlust (2825) beside Bloodthirst's aura (23885) stands in both orders: the shaman's tests pin it, and the
    // warrior's family case no longer holds a line for the pair

    for (uint32 id : ids)
    {
        sSpellStore.SetEntry(id, NULL);
    }
}

// The old stance rule (SpellMgr.cpp, the warrior case of the family switch) tested bit 23 of the class mask's first
// word on both spells and the family of the first alone, so a stance gained (UnitAuras.cpp's no-stack pass names the new
// holder first) was answered "no stack" against any non-passive aura held, of any caster and of any family, whose mask
// holds that bit: the client data holds 217 such spells outside the warrior's, among them Blood Pact (6307, a
// warlock's), Rip (1079) and Hemorrhage (16511). The table names the nine stances and nothing else, so those auras now
// stand beside a stance: the 4.3.4 client keeps them. Rows of the client's ids and class options (family and mask) with
// distinct icons and no effects: only the table, or the old bit, could answer true.
namespace
{
    const uint32 kOptionsStanceBattle = 94500;
    const uint32 kOptionsStanceDefensive = 94501;
    const uint32 kOptionsStanceOtherFamily = 94502;
    const uint32 kOptionsStanceOtherFamilyTwo = 94503;
    SpellClassOptionsEntry s_optionsStances[4];
    ServerSpell s_stanceRows[4];
}

TEST(SpellTables_AStanceStandsBesideAnotherFamilysAuraThatHoldsBit23TheOldRuleStrippedAndStancesStillExcludeEachOther)
{
    struct Row
    {
        uint32 spellId;
        uint32 icon;
        uint32 options;
        uint32 family;
    };
    // 2457 and 71 the warrior's (family 4), 6307 Blood Pact (family 5) and 1079 Rip (family 7), each on mask 0x800000
    Row const rows[4] =
    {
        { 2457, 2001, kOptionsStanceBattle, SPELLFAMILY_WARRIOR },
        { 71, 2002, kOptionsStanceDefensive, SPELLFAMILY_WARRIOR },
        { 6307, 2003, kOptionsStanceOtherFamily, SPELLFAMILY_WARLOCK },
        { 1079, 2004, kOptionsStanceOtherFamilyTwo, SPELLFAMILY_DRUID },
    };
    for (std::size_t i = 0; i < 4; ++i)
    {
        s_optionsStances[i].SpellClassSet = rows[i].family;
        s_optionsStances[i].SpellClassMask = ClassFamilyMask(UI64LIT(0x800000));
        sSpellClassOptionsStore.SetEntry(rows[i].options, &s_optionsStances[i]);
        SpellEntry& row = s_stanceRows[i].Entry();
        row.ID = rows[i].spellId;
        row.SpellIconID = rows[i].icon;
        row.ClassOptionsID = rows[i].options;
        sSpellStore.SetEntry(rows[i].spellId, &row);
    }

    // A stance gained beside Blood Pact or Rip leaves it: the master answered "no stack" here (bit 23 on both)
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(2457, 6307));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(71, 6307));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(2457, 1079));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(71, 1079));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(6307, 2457));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(1079, 71));

    // The stances against each other still replace one another, in both orders
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(2457, 71));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(71, 2457));

    for (std::size_t i = 0; i < 4; ++i)
    {
        sSpellStore.SetEntry(rows[i].spellId, NULL);
        sSpellClassOptionsStore.SetEntry(rows[i].options, NULL);
    }
}

TEST(SpellTables_TheWarriorsStackingPairsReachTheStackingRuleAndTheTableBeatsTheSameIconRule)
{
    // Rows of the client's ids and icons, with no effects and no class options, so that the generic rule of one icon
    // answers true (no stack) for any two of them that the table does not name: Defensive Stance (71) and the Armor
    // scroll (89344), both icon 276; Hamstring (1715) and its root (23694), one icon; Rend (772) and Deep Wounds' bleed
    // (12721), one icon; and a spare row of each icon that no table names.
    uint32 const kSpareStanceIcon = 94457;
    uint32 const kSpareHamstringIcon = 94458;
    uint32 const kSpareRendIcon = 94459;
    struct Row
    {
        uint32 spellId;
        uint32 icon;
    };
    Row const stored[] =
    {
        { 71, 276 }, { 89344, 276 }, { 1715, 1486 }, { 23694, 1486 }, { 772, 1900 }, { 12721, 1900 },
        { kSpareStanceIcon, 276 }, { kSpareHamstringIcon, 1486 }, { kSpareRendIcon, 1900 },
    };
    static ServerSpell rows[9];
    for (std::size_t i = 0; i < 9; ++i)
    {
        SpellEntry& row = rows[i].Entry();
        row.ID = stored[i].spellId;
        row.SpellIconID = stored[i].icon;
        sSpellStore.SetEntry(stored[i].spellId, &row);
    }

    // The three pairs stand together in either order, through the table
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(71, 89344));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(89344, 71));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(1715, 23694));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(23694, 1715));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(772, 12721));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(12721, 772));

    // The controls: another aura of each icon is a rival of the generic rule, which the table does not touch
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(71, kSpareStanceIcon));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSpareStanceIcon, 89344));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(1715, kSpareHamstringIcon));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSpareHamstringIcon, 23694));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(772, kSpareRendIcon));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSpareRendIcon, 12721));

    for (Row const& row : stored)
    {
        sSpellStore.SetEntry(row.spellId, NULL);
    }
    CHECK(sSpellStore.LookupEntry(71) == NULL);
}

TEST(SpellTables_TheShamansStackingPairsReachTheStackingRuleAndTheShieldsStayOnePerTarget)
{
    // Rows of the client's ids, icons and class options, with no effects, so that the generic rule of one icon answers
    // true for any two of them that the table does not name: Ghost Wolf (2645) and its speed floor (67116), icon 67,
    // under the shaman's options; Bloodlust (2825, icon 38, visual 7870) under the shaman's options; the warrior's
    // Bloodthirst aura (23885, icon 38, visual 0) under the warrior's; Lightning Shield (324); and a spare row for each
    // pair, of the pair's icon, that no table names.
    uint32 const kOptionsShaman = 94450;
    uint32 const kOptionsWarrior = 94451;
    uint32 const kSpareGhostWolfIcon = 94452;
    uint32 const kSpareBloodlustIcon = 94453;
    struct Row
    {
        uint32 spellId;
        uint32 icon;
        uint32 visual;
        uint32 options;                             // 0 for a generic spell
    };
    Row const stored[] =
    {
        { 2645, 67, 0, kOptionsShaman }, { 67116, 67, 0, kOptionsShaman }, { 2825, 38, 7870, kOptionsShaman },
        { 23885, 38, 0, kOptionsWarrior }, { 324, 0, 0, kOptionsShaman }, { kSpareGhostWolfIcon, 67, 0, kOptionsShaman },
        { kSpareBloodlustIcon, 38, 0, 0 },
    };
    static SpellClassOptionsEntry optionsShaman;
    static SpellClassOptionsEntry optionsWarrior;
    static ServerSpell rows[7];
    optionsShaman.SpellClassSet = SPELLFAMILY_SHAMAN;
    optionsShaman.SpellClassMask = ClassFamilyMask(UI64LIT(0x40) << 32);
    optionsWarrior.SpellClassSet = SPELLFAMILY_WARRIOR;
    optionsWarrior.SpellClassMask = ClassFamilyMask(UI64LIT(0x20000000) << 32);
    sSpellClassOptionsStore.SetEntry(kOptionsShaman, &optionsShaman);
    sSpellClassOptionsStore.SetEntry(kOptionsWarrior, &optionsWarrior);
    for (std::size_t i = 0; i < 7; ++i)
    {
        SpellEntry& row = rows[i].Entry();
        row.ID = stored[i].spellId;
        row.SpellIconID = stored[i].icon;
        row.SpellVisualID[0] = stored[i].visual;
        row.ClassOptionsID = stored[i].options;
        sSpellStore.SetEntry(stored[i].spellId, &row);
    }

    // The two pairs stand together in either order, through the table
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(2645, 67116));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(67116, 2645));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(2825, 23885));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(23885, 2825));

    // The controls: another aura of each pair's icon is a rival of the generic rule, which the table does not touch
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(2645, kSpareGhostWolfIcon));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSpareGhostWolfIcon, 2645));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(67116, kSpareGhostWolfIcon));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(2825, kSpareBloodlustIcon));

    // A shield is one per target from any caster: the specific both answer, the rule that makes it single
    CHECK_EQ(int(GetSpellSpecific(324)), int(SPELL_ELEMENTAL_SHIELD));
    CHECK(IsSingleFromSpellSpecificPerTarget(GetSpellSpecific(324), SPELL_ELEMENTAL_SHIELD));

    for (Row const& row : stored)
    {
        sSpellStore.SetEntry(row.spellId, NULL);
    }
    sSpellClassOptionsStore.SetEntry(kOptionsShaman, NULL);
    sSpellClassOptionsStore.SetEntry(kOptionsWarrior, NULL);
    CHECK(sSpellStore.LookupEntry(2645) == NULL);
    CHECK(sSpellClassOptionsStore.LookupEntry(kOptionsShaman) == NULL);
}

TEST(SpellTables_ThePaladinsSealsBlessingsHandsJudgementsAndAurasAreClassifiedById)
{
    // The four seals of a player (Righteousness, Justice, Insight, Truth, Justice by id) and the creatures' (Seal of
    // Command, Mark of Light, the two Seals of Blood) are seals. Protector of the Innocent's three heals (94286,
    // 94288, 94289) are instant heals, no seal.
    for (uint32 spellId : { 20154u, 20164u, 20165u, 31801u, 33127u, 37555u, 38008u, 41459u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_SEAL));
    }
    // One seal stands on a unit: the specific is the rule that makes two of them exclude each other
    CHECK(IsSingleFromSpellSpecificPerTarget(SPELL_SEAL, SPELL_SEAL));
    for (uint32 spellId : { 94286u, 94288u, 94289u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_NORMAL));
    }
    // A blessing is a blessing whichever caster's: Might (19740, 79101), Kings (20217, 79062, 79063), the greater ones,
    // Salvation and Light; a hand is a hand (Protection 1022, Salvation 1038, Freedom 1044, Sacrifice 6940)
    for (uint32 spellId : { 19740u, 20217u, 29381u, 31745u, 32770u, 41450u, 43223u, 79062u, 79063u, 79101u, 79102u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_BLESSING));
    }
    for (uint32 spellId : { 1022u, 1038u, 1044u, 6940u, 66115u, 68756u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_HAND));
    }
    // The judgements the old test caught: Truth, Righteousness, Command, Blood, Corruption, the Just
    for (uint32 spellId : { 31804u, 20187u, 32778u, 41461u, 53733u, 68055u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_JUDGEMENT));
    }
    // The auras: Devotion, Retribution, Concentration, Resistance, Crusader
    for (uint32 spellId : { 465u, 7294u, 19746u, 19891u, 32223u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_AURA));
    }

    // The spells the paladin casts that are none of them, an id of another class and ids no table holds are normal:
    // Judgement (20271), Judgement (54158, which the old test did not catch), Crusader Strike, Seal of Truth's Censure
    // and its extra hit, Seal of Justice's strike, Seal of Insight's proc, Seal of Righteousness' strike, Hand of
    // Reckoning, Divine Shield, a mage's Blink and a warlock's Demon Armor
    for (uint32 spellId : { 0u, 12345u, 20271u, 54158u, 35395u, 31803u, 42463u, 20170u, 20167u, 25742u, 62124u, 642u,
                            1953u, 687u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_NORMAL));
    }

    // The table holds 54 rows: 8 seals, 27 blessings, 8 hands, 6 judgements and 5 auras
    uint32 counts[5] = { 0, 0, 0, 0, 0 };
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        switch (Spells::PaladinSpellSpecific(spellId))
        {
            case SPELL_SEAL:        ++counts[0]; break;
            case SPELL_BLESSING:    ++counts[1]; break;
            case SPELL_HAND:        ++counts[2]; break;
            case SPELL_JUDGEMENT:   ++counts[3]; break;
            case SPELL_AURA:        ++counts[4]; break;
            default:                break;
        }
    }
    CHECK_EQ(counts[0], uint32(8));
    CHECK_EQ(counts[1], uint32(27));
    CHECK_EQ(counts[2], uint32(8));
    CHECK_EQ(counts[3], uint32(6));
    CHECK_EQ(counts[4], uint32(5));
}

TEST(SpellTables_RetributionAurasOverflowIsPulsedForEachPaladin)
{
    // The overflow's percent is the casting paladin's Communion's, 0 without it: each paladin's stands on a unit, and
    // the raid effect group counts the highest once
    CHECK(Spells::PulseStandsPerCaster(63531, EFFECT_INDEX_0));
    CHECK(Spells::PulseStandsPerCaster(63531, EFFECT_INDEX_1));
    CHECK(!Spells::PulseStandsPerCaster(63510, EFFECT_INDEX_0));
    CHECK_EQ(Spells::RaidEffectGroup(63531), uint32(6));
}

TEST(SpellTables_RetributionAuraStandsBesideAnotherPaladinsOverflowPlaceholder)
{
    // Retribution Aura (7294) and Retribution Aura Overflow (63531) share icon 555: they stand together, either order
    CHECK(Spells::PaladinSpellsStack(7294, 63531));
    CHECK(Spells::PaladinSpellsStack(63531, 7294));
    // a spell beside itself, the other auras and the other overflows are no such pair
    CHECK(!Spells::PaladinSpellsStack(7294, 7294));
    CHECK(!Spells::PaladinSpellsStack(63531, 63531));
    CHECK(!Spells::PaladinSpellsStack(465, 63531));
    CHECK(!Spells::PaladinSpellsStack(7294, 63510));
    CHECK(!Spells::PaladinSpellsStack(7294, 63514));
    CHECK(!Spells::PaladinSpellsStack(7294, 465));
}

TEST(SpellTables_ConcentrationAuraStandsBesideItsImprovedAuraAndAuraMasterysImmunity)
{
    // Concentration Aura (19746), Improved Concentration Aura (63510) and Aura Mastery's immunity aura (64364) share icon
    // 1487: each pair stands together, either order
    CHECK(Spells::PaladinSpellsStack(19746, 64364));
    CHECK(Spells::PaladinSpellsStack(64364, 19746));
    CHECK(Spells::PaladinSpellsStack(19746, 63510));
    CHECK(Spells::PaladinSpellsStack(63510, 19746));
    CHECK(Spells::PaladinSpellsStack(63510, 64364));
    CHECK(Spells::PaladinSpellsStack(64364, 63510));
    // the other paladin auras and overflows are no such pair, and neither is a spell beside itself
    CHECK(!Spells::PaladinSpellsStack(465, 64364));
    CHECK(!Spells::PaladinSpellsStack(64364, 465));
    CHECK(!Spells::PaladinSpellsStack(19746, 465));
    CHECK(!Spells::PaladinSpellsStack(63514, 64364));
    CHECK(!Spells::PaladinSpellsStack(19746, 19746));
    CHECK(!Spells::PaladinSpellsStack(64364, 64364));
    // Retribution Aura's pair is unchanged and still excludes the other overflows
    CHECK(Spells::PaladinSpellsStack(7294, 63531));
    CHECK(!Spells::PaladinSpellsStack(7294, 63510));
}

TEST(SpellTables_AvengingWrathStandsBesideSanctifiedWrathsAura)
{
    // Avenging Wrath (31884) and Sanctified Wrath's aura (57318) share icon 2168: they stand together, either order
    CHECK(Spells::PaladinSpellsStack(31884, 57318));
    CHECK(Spells::PaladinSpellsStack(57318, 31884));
    // a spell beside itself and either with another paladin aura is no such pair
    CHECK(!Spells::PaladinSpellsStack(31884, 31884));
    CHECK(!Spells::PaladinSpellsStack(57318, 57318));
    CHECK(!Spells::PaladinSpellsStack(31884, 7294));
    CHECK(!Spells::PaladinSpellsStack(57318, 63531));
}

TEST(SpellTables_DivineGuardianStandsBesidePowerWordBarriersWard)
{
    // Divine Guardian (70940) and Power Word: Barrier's ward (81782) share icon 3837: they stand together, either order
    CHECK(Spells::PaladinSpellsStack(70940, 81782));
    CHECK(Spells::PaladinSpellsStack(81782, 70940));
    // and so does the healing of the barrier's glyph (90785), which the barrier renews together with the ward
    CHECK(Spells::PaladinSpellsStack(70940, 90785));
    CHECK(Spells::PaladinSpellsStack(90785, 70940));
    // the pairs name those spells alone: each beside itself, and any beside another spell of that icon (the barrier's
    // area aura 81781, Divine Sacrifice 64205), is left to the generic rule; the ward and the glyph are the priest's
    CHECK(!Spells::PaladinSpellsStack(70940, 70940));
    CHECK(!Spells::PaladinSpellsStack(81782, 81782));
    CHECK(!Spells::PaladinSpellsStack(81782, 90785));
    CHECK(!Spells::PaladinSpellsStack(70940, 81781));
    CHECK(!Spells::PaladinSpellsStack(70940, 64205));
    CHECK(!Spells::PaladinSpellsStack(81782, 64205));
    // the pairs the table held before are unchanged
    CHECK(Spells::PaladinSpellsStack(7294, 63531));
    CHECK(Spells::PaladinSpellsStack(31884, 57318));
}

TEST(SpellTables_DivinePurposesAuraStandsBesideEveryAuraThatSharesItsIcon)
{
    // Divine Purpose's aura (90174) has icon 502, which dozens of item and creature auras share (Great Fortitude 92172
    // among them): any pair that holds it stands, either order, and it stands beside a second 90174 too (the generic
    // rule of one icon already skips a pair with a modifier effect: this is the rule written out)
    CHECK(Spells::PaladinSpellsStack(90174, 92172));
    CHECK(Spells::PaladinSpellsStack(92172, 90174));
    CHECK(Spells::PaladinSpellsStack(90174, 90174));
    CHECK(Spells::PaladinSpellsStack(465, 90174));
    // Saint's Vigor (105742) holds one aura 108 of misc 14 like 90174's: the family rule of equal effects would take
    // one off the other
    CHECK(Spells::PaladinSpellsStack(90174, 105742));
    CHECK(Spells::PaladinSpellsStack(105742, 90174));
    // the pairs the table held before are unchanged, and a pair that holds no 90174 is no such pair
    CHECK(Spells::PaladinSpellsStack(7294, 63531));
    CHECK(Spells::PaladinSpellsStack(63531, 7294));
    CHECK(Spells::PaladinSpellsStack(31884, 57318));
    CHECK(!Spells::PaladinSpellsStack(7294, 7294));
    CHECK(!Spells::PaladinSpellsStack(92172, 92172));
    CHECK(!Spells::PaladinSpellsStack(92172, 7294));
    CHECK(!Spells::PaladinSpellsStack(90175, 92172));
    CHECK(!Spells::PaladinSpellsStack(0, 0));
}

// The no-stack rule meets a paladin aura beside an aura with no class row. The rows are built in the stores: a paladin
// spell of icon 502 whose one effect is a percent modifier (Divine Purpose's shape; its own id is answered by the
// table's pair before the family switch, so the shape has an id of its own here), beside three auras with no
// ClassOptions row, the family of none: icon 502 with the visual 969 of Great Fortitude, icon 502 with no visual, and
// another icon. A rule that reads the second spell's class row has to guard it: no row is the generic family. The
// spell rows go out of the spell store again; the class row and the effects stay with the static rows they point at.
namespace
{
    const uint32 kPaladinIcon502 = 95010;
    const uint32 kNoRowVisual969 = 95011;
    const uint32 kNoRowIcon502 = 95012;
    const uint32 kNoRowOtherIcon = 95013;
    const uint32 kOptionsPaladinIcon502 = 95010;

    SpellClassOptionsEntry s_optionsPaladinIcon502;
    ServerSpell s_noRowRows[4];

    /// Puts the four spells into the spell store, the class options of the first into theirs and every effect beside
    /// them; the class options and the effects once.
    void StoreNoRowAuras()
    {
        static bool stored = false;
        struct Row
        {
            uint32 spellId;
            uint32 icon;
            uint32 visual;
            uint32 options;
            uint32 aura;
        };
        Row const rows[4] =
        {
            { kPaladinIcon502, 502, 6597, kOptionsPaladinIcon502, SPELL_AURA_ADD_PCT_MODIFIER },
            { kNoRowVisual969, 502, 969, 0, SPELL_AURA_MOD_INCREASE_HEALTH_2 },
            { kNoRowIcon502, 502, 0, 0, SPELL_AURA_MOD_INCREASE_HEALTH_2 },
            { kNoRowOtherIcon, 3000, 0, 0, SPELL_AURA_MOD_INCREASE_HEALTH_2 },
        };
        for (std::size_t i = 0; i < 4; ++i)
        {
            SpellEntry& row = s_noRowRows[i].Entry();
            row.ID = rows[i].spellId;
            row.SpellIconID = rows[i].icon;
            row.SpellVisualID[0] = rows[i].visual;
            row.ClassOptionsID = rows[i].options;
            sSpellStore.SetEntry(rows[i].spellId, &row);
            if (stored)
            {
                continue;
            }
            SpellEffectEntry& effect = s_noRowRows[i].effect;
            effect.SpellID = rows[i].spellId;
            effect.EffectIndex = EFFECT_INDEX_0;
            effect.Effect = SPELL_EFFECT_APPLY_AURA;
            effect.EffectAura = rows[i].aura;
            AddSpellEffectEntry(&effect);
        }
        if (!stored)
        {
            s_optionsPaladinIcon502.SpellClassSet = SPELLFAMILY_PALADIN;
            sSpellClassOptionsStore.SetEntry(kOptionsPaladinIcon502, &s_optionsPaladinIcon502);
        }
        stored = true;
    }

    /// Takes the four spells out of the spell store again.
    void ForgetNoRowAuras()
    {
        for (uint32 spellId : { kPaladinIcon502, kNoRowVisual969, kNoRowIcon502, kNoRowOtherIcon })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_TheNoStackRuleReadsNoClassRowOfAnAuraThatHasNone)
{
    StoreNoRowAuras();

    // The paladin shape landing beside each aura with no class row, and each of them landing beside it: every pair
    // stands (the icon rule skips a pair with a modifier effect, and the family rule reads no class row of a spell
    // that has none).
    for (uint32 other : { kNoRowVisual969, kNoRowIcon502, kNoRowOtherIcon })
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kPaladinIcon502, other));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(other, kPaladinIcon502));
    }

    ForgetNoRowAuras();
    CHECK(sSpellStore.LookupEntry(kPaladinIcon502) == NULL);
}

// The paladin's auras of one icon that stand together. The rows are built in the stores with the client's shapes: class
// set 10 (Band of the Eternal Champion has no class row), icon and visual, and on Devotion Aura the third mask word's
// 0x20. No effect is stored, so the generic rule of one icon would make each pair replace each other: the table
// answers.
namespace
{
    const uint32 kOptionsDevotionAura = 95020;
    const uint32 kOptionsPaladinNoMask = 95021;

    SpellClassOptionsEntry s_optionsDevotionAura;
    SpellClassOptionsEntry s_optionsPaladinNoMask;
    ServerSpell s_paladinPairRows[7];

    struct PaladinPairSpell
    {
        uint32 spellId;
        uint32 icon;
        uint32 visual;
        uint32 options;
    };

    PaladinPairSpell const kPaladinPairSpells[7] =
    {
        { 465, 291, 160, kOptionsDevotionAura },     // Devotion Aura
        { 63514, 291, 0, kOptionsPaladinNoMask },    // Improved Devotion Aura's area aura
        { 31801, 2292, 8062, kOptionsPaladinNoMask }, // Seal of Truth
        { 31803, 2292, 7902, kOptionsPaladinNoMask }, // Censure
        { 33127, 561, 7992, kOptionsPaladinNoMask },  // Seal of Command, a creature's
        { 41469, 561, 7992, kOptionsPaladinNoMask },  // Seal of Command, another creature's
        { 35081, 561, 870, 0 },                       // Band of the Eternal Champion
    };

    /// Puts the seven spells into the spell store and the two class rows into theirs.
    void StorePaladinPairSpells()
    {
        s_optionsDevotionAura.SpellClassSet = SPELLFAMILY_PALADIN;
        s_optionsDevotionAura.SpellClassMask = ClassFamilyMask(0, 0x20);
        s_optionsPaladinNoMask.SpellClassSet = SPELLFAMILY_PALADIN;
        sSpellClassOptionsStore.SetEntry(kOptionsDevotionAura, &s_optionsDevotionAura);
        sSpellClassOptionsStore.SetEntry(kOptionsPaladinNoMask, &s_optionsPaladinNoMask);
        for (std::size_t i = 0; i < 7; ++i)
        {
            SpellEntry& row = s_paladinPairRows[i].Entry();
            row.ID = kPaladinPairSpells[i].spellId;
            row.SpellIconID = kPaladinPairSpells[i].icon;
            row.SpellVisualID[0] = kPaladinPairSpells[i].visual;
            row.ClassOptionsID = kPaladinPairSpells[i].options;
            sSpellStore.SetEntry(row.ID, &row);
        }
    }

    /// Takes the seven spells and the two class rows out again.
    void ForgetPaladinPairSpells()
    {
        for (PaladinPairSpell const& spell : kPaladinPairSpells)
        {
            sSpellStore.SetEntry(spell.spellId, NULL);
        }
        sSpellClassOptionsStore.SetEntry(kOptionsDevotionAura, NULL);
        sSpellClassOptionsStore.SetEntry(kOptionsPaladinNoMask, NULL);
    }
}

TEST(SpellTables_ThePaladinsAurasOfOneIconStandTogether)
{
    StorePaladinPairSpells();

    // Devotion Aura with the improved aura, Seal of Truth with Censure, two paladins' Censures, and Band of the Eternal
    // Champion with a creature's Seal of Command: both orders
    uint32 const pairs[4][2] =
    {
        { 465, 63514 }, { 31801, 31803 }, { 31803, 31803 }, { 33127, 35081 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(pair[0], pair[1]));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(pair[1], pair[0]));
    }

    // The two creatures' Seals of Command still replace each other
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(33127, 41469));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(41469, 33127));

    ForgetPaladinPairSpells();
    CHECK(sSpellStore.LookupEntry(465) == NULL);
}

TEST(SpellTables_ASpellStandsPerCasterByTheClientsAttributeOrAsOneOfAList)
{
    ServerSpell row;
    SpellEntry& spell = row.Entry();

    // Divine Aegis, Frost Fever, Necrotic Strike, Resistance is Futile's watch and Find Weakness lack the attribute
    for (uint32 id : { 47753u, 55095u, 73975u, 83676u, 91021u })
    {
        spell.ID = id;
        CHECK(Spells::StandsPerCaster(spell));
    }

    // Any other spell stands per caster by the attribute alone: Serpent Sting, a Trauma
    for (uint32 id : { 1978u, 46857u, 47752u, 55096u })
    {
        spell.ID = id;
        spell.AttributesExC = 0xFFFFFFFF & ~uint32(SPELL_ATTR_EX3_STACK_PER_CASTER);
        CHECK(!Spells::StandsPerCaster(spell));
        spell.AttributesExC = SPELL_ATTR_EX3_STACK_PER_CASTER;
        CHECK(Spells::StandsPerCaster(spell));
    }
}

TEST(SpellTables_DamageAndHealingOverTimeStandPerCaster)
{
    for (uint32 aura : { SPELL_AURA_DUMMY, SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_DAMAGE_PERCENT,
                         SPELL_AURA_PERIODIC_LEECH, SPELL_AURA_PERIODIC_HEAL, SPELL_AURA_OBS_MOD_HEALTH,
                         SPELL_AURA_PERIODIC_MANA_LEECH, SPELL_AURA_OBS_MOD_MANA, SPELL_AURA_POWER_BURN_MANA,
                         SPELL_AURA_CONTROL_VEHICLE, SPELL_AURA_TRIGGER_LINKED_AURA, SPELL_AURA_PERIODIC_DUMMY })
    {
        CHECK(Spells::AuraStandsPerCaster(aura));
    }

    // Buffs, slows, stuns, absorbs and energy over time do not
    for (uint32 aura : { SPELL_AURA_NONE, SPELL_AURA_PERIODIC_ENERGIZE, SPELL_AURA_MOD_STAT,
                         SPELL_AURA_MOD_DECREASE_SPEED, SPELL_AURA_MOD_STUN, SPELL_AURA_SCHOOL_ABSORB,
                         SPELL_AURA_MOD_DAMAGE_FROM_CASTER, SPELL_AURA_PERIODIC_TRIGGER_SPELL })
    {
        CHECK(!Spells::AuraStandsPerCaster(aura));
    }
}

TEST(SpellTables_TheSevenMagicVulnerabilitiesAreTheDebuffsWhoseHighestCounts)
{
    uint32 const ids[] = { 1490, 24844, 34889, 60433, 85547, 86105, 93068 };
    for (uint32 id : ids)
    {
        CHECK(Spells::IsMagicVulnerability(id));
        CHECK(!Spells::IsMagicVulnerability(id - 1));
        CHECK(!Spells::IsMagicVulnerability(id + 1));
    }
    // Ebon Plague has no aura for its percent, and the three other auras of the same number are not of the group
    CHECK(!Spells::IsMagicVulnerability(65142));
    CHECK(!Spells::IsMagicVulnerability(30423));
    CHECK(!Spells::IsMagicVulnerability(61729));
    CHECK(!Spells::IsMagicVulnerability(79956));
}

TEST(SpellTables_OnlyEbonPlagueGivesAVulnerabilityWithoutAnAura)
{
    // Ebon Plague's second effect (index 1) holds 8; the effect stays in the store for the rest of the run
    static SpellEffectEntry effect = {};
    effect.SpellID = 65142;
    effect.EffectIndex = EFFECT_INDEX_1;
    effect.Effect = SPELL_EFFECT_TRIGGER_SPELL;
    effect.EffectBasePoints = 8;
    AddSpellEffectEntry(&effect);

    ServerSpell row;
    SpellEntry& spell = row.Entry();
    spell.ID = 65142;
    CHECK_EQ(Spells::MagicVulnerabilityWithoutAura(spell), int32(8));

    // another spell gives nothing
    uint32 const others[] = { 1490, 65141, 65143 };
    for (uint32 id : others)
    {
        spell.ID = id;
        CHECK_EQ(Spells::MagicVulnerabilityWithoutAura(spell), int32(0));
    }
}

// The bleed debuffs, in the client's shapes under ids no other test uses: aura 255 of mechanic 15 at the effect index
// the client holds it (Mangle 1, Trauma and Gore 0, Hemorrhage 2), with 30 percent or Trauma's first rank's 15; beside
// them a periodic effect of the bleed mechanic (Rip's shape), the same aura of another mechanic and a negative one. The
// effects stay in the store for the rest of the run; the spell rows are taken out again.
namespace
{
    struct BleedShape
    {
        uint32 spellId;
        SpellEffectIndex effIndex;
        uint32 aura;
        int32 misc;
        int32 amount;
        int32 answer;
    };

    const BleedShape BLEED_SHAPES[] =
    {
        { 94650, EFFECT_INDEX_1, SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, MECHANIC_BLEED, 30, 30 },
        { 94651, EFFECT_INDEX_0, SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, MECHANIC_BLEED, 30, 30 },
        { 94652, EFFECT_INDEX_2, SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, MECHANIC_BLEED, 30, 30 },
        { 94653, EFFECT_INDEX_0, SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, MECHANIC_BLEED, 15, 15 },
        { 94654, EFFECT_INDEX_0, SPELL_AURA_PERIODIC_DAMAGE, 0, 3, 0 },
        { 94655, EFFECT_INDEX_0, SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, MECHANIC_KNOCKOUT, 30, 0 },
        { 94656, EFFECT_INDEX_0, SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, MECHANIC_BLEED, -30, 0 },
    };
    const std::size_t BLEED_SHAPE_COUNT = sizeof(BLEED_SHAPES) / sizeof(BLEED_SHAPES[0]);

    ServerSpell s_bleedRows[BLEED_SHAPE_COUNT];

    /// Puts the shapes' spell rows into the spell store and, once, their effects beside them.
    void StoreBleedShapes()
    {
        static bool stored = false;
        for (std::size_t i = 0; i < BLEED_SHAPE_COUNT; ++i)
        {
            BleedShape const& shape = BLEED_SHAPES[i];
            SpellEntry& row = s_bleedRows[i].Entry();
            row.ID = shape.spellId;
            sSpellStore.SetEntry(shape.spellId, &row);
            if (stored)
            {
                continue;
            }
            SpellEffectEntry& effect = s_bleedRows[i].effect;
            effect.SpellID = shape.spellId;
            effect.EffectIndex = shape.effIndex;
            effect.Effect = SPELL_EFFECT_APPLY_AURA;
            effect.EffectAura = shape.aura;
            effect.EffectMiscValue_0 = shape.misc;
            effect.EffectBasePoints = shape.amount;
            AddSpellEffectEntry(&effect);
        }
        stored = true;
    }

    /// Takes the shapes' spell rows out of the spell store.
    void ForgetBleedShapes()
    {
        for (BleedShape const& shape : BLEED_SHAPES)
        {
            sSpellStore.SetEntry(shape.spellId, NULL);
        }
    }
}

TEST(SpellTables_TheBleedVulnerabilityIsTheAmountOfTheBleedAuraAlone)
{
    StoreBleedShapes();
    for (std::size_t i = 0; i < BLEED_SHAPE_COUNT; ++i)
    {
        CHECK_EQ(Spells::BleedVulnerability(s_bleedRows[i].Entry()), BLEED_SHAPES[i].answer);
    }
    ForgetBleedShapes();
}

TEST(SpellTables_TwoDifferentBleedDebuffsDoNotStandTogether)
{
    StoreBleedShapes();
    for (uint32 other : { 94651u, 94652u, 94653u })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(94650, other));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(other, 94650));
    }
    ForgetBleedShapes();
}


// Every ordered pair of the ids below, each beside itself included: true for the listed pairs in either order and for
// no other. The ids beside the table's are druid auras a later rule parts from nothing here (Lifebloom, Wild Growth
// and their glyphs, Frenzied Regeneration and Savage Defense, the ranks of Blood Frenzy's icon that are no Blood
// Frenzy).
TEST(DruidSpellsStack_TheListedPairsInBothOrdersAndNoOther)
{
    static const uint32 pairs[][2] =
    {
        { 24932, 8099 }, { 24932, 8100 }, { 24932, 8101 }, { 24932, 12178 }, { 24932, 33081 }, { 24932, 43198 },
        { 24932, 48101 }, { 24932, 48102 }, { 24932, 89345 }, { 16864, 16952 }, { 16864, 16954 }, { 16864, 37306 },
        { 16864, 37311 }, { 61336, 50322 }, { 52610, 52610 }, { 52610, 62071 }, { 62071, 62071 }, { 63055, 63055 },
        { 29166, 29166 }, { 29166, 54833 }, { 54833, 54833 }, { 49307, 49307 }, { 49307, 54832 }, { 54832, 54832 },
        { 40216, 42016 },
    };
    static const uint32 others[] =
    {
        740, 1079, 22842, 62606, 33763, 94447, 48438, 54826, 62970, 33891, 34123, 45282, 54818,
    };
    std::vector<uint32> ids(std::begin(others), std::end(others));
    for (auto const& pair : pairs)
    {
        ids.push_back(pair[0]);
        ids.push_back(pair[1]);
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    for (uint32 first : ids)
    {
        for (uint32 second : ids)
        {
            bool listed = false;
            for (auto const& pair : pairs)
            {
                listed = listed || (first == pair[0] && second == pair[1]) || (first == pair[1] && second == pair[0]);
            }
            CHECK_EQ(Spells::DruidSpellsStack(first, second), listed);
        }
    }
}

// The no-stack rule asks the table: rows of Savage Roar's icon (2865) with no effects and no class options are taken
// one off the other by the icon rule, except the listed pair. The test puts back what the spell store held.
TEST(DruidSpellsStack_IsAskedByTheNoStackRuleInBothOrders)
{
    static ServerSpell s_roarRows[3];
    uint32 const ids[3] = { 52610, 62071, 63055 };
    SpellEntry const* held[3];
    for (std::size_t i = 0; i < 3; ++i)
    {
        held[i] = sSpellStore.LookupEntry(ids[i]);
        SpellEntry& row = s_roarRows[i].Entry();
        row.ID = ids[i];
        row.SpellIconID = 2865;
        sSpellStore.SetEntry(ids[i], &row);
    }
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(52610, 62071));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(62071, 52610));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(52610, 63055));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(63055, 52610));
    for (std::size_t i = 0; i < 3; ++i)
    {
        sSpellStore.SetEntry(ids[i], const_cast<SpellEntry*>(held[i]));
    }
}

// A hunter's and his pets' auras that stand beside the others of their icon. Not named: the hiding of Camouflage (51755),
// Rabid (53401), Mend Pet (136) and Bullheaded's immunity (53490), each the mate of one that is; nor Deterrence
// (19263), the mate of its other two auras.
TEST(StandsBesideIconMates_NamesTheHuntersAndHisPetsAuras)
{
    for (uint32 spell : { 3355u, 3674u, 4167u, 5116u, 13797u, 13810u, 13812u, 24131u, 24844u, 26064u, 35101u, 51740u,
                          53301u, 53403u, 53426u, 53476u, 54644u, 54706u, 63468u, 63896u, 67801u, 80326u, 82604u,
                          90327u, 91644u, 95711u, 96201u, 114406u })
    {
        CHECK(Spells::StandsBesideIconMates(spell));
    }
    for (uint32 spell : { 136u, 19263u, 51755u, 53401u, 53490u })
    {
        CHECK(!Spells::StandsBesideIconMates(spell));
    }
}

// The no-stack rule asks the list: rows of Camouflage's icon (2235) with no effects and no class options are taken one
// off the other by the icon rule, except its watch (80326). The test puts back what the spell store held.
TEST(StandsBesideIconMates_KeepsCamouflagesHidingBesideItsWatch)
{
    static ServerSpell s_camouflageRows[3];
    uint32 const ids[3] = { 51755, 80326, 80325 };
    SpellEntry const* held[3];
    for (std::size_t i = 0; i < 3; ++i)
    {
        held[i] = sSpellStore.LookupEntry(ids[i]);
        SpellEntry& row = s_camouflageRows[i].Entry();
        row.ID = ids[i];
        row.SpellIconID = 2235;
        sSpellStore.SetEntry(ids[i], &row);
    }
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(51755, 80326));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(80326, 51755));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(51755, 80325));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(80325, 51755));
    for (std::size_t i = 0; i < 3; ++i)
    {
        sSpellStore.SetEntry(ids[i], const_cast<SpellEntry*>(held[i]));
    }
}
