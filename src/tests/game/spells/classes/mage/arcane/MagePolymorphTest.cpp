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

/// Tests of the mage's Polymorph, the script of spells/classes/mage/arcane/Polymorph.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/Polymorph.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

using namespace MageTests;

TEST(MageScripts_ImprovedPolymorphStunsOnlyWhenDamageBreaksAPolymorphOnAnUnmarkedTarget)
{
    // Damage broke the Polymorph of a caster who knows a rank, on a target without the marker: the second rank's 3 s
    // stun (83047), the first rank's 1.5 s one (83046); a caster who holds both takes the second's.
    CHECK_EQ(Mage::ImprovedPolymorphStun(AURA_REMOVE_BY_DAMAGE, false, true, false), uint32(83047));
    CHECK_EQ(Mage::ImprovedPolymorphStun(AURA_REMOVE_BY_DAMAGE, true, false, false), uint32(83046));
    CHECK_EQ(Mage::ImprovedPolymorphStun(AURA_REMOVE_BY_DAMAGE, true, true, false), uint32(83047));

    // None for a caster who knows neither rank, and none while the target holds Improved Polymorph Marker (87515).
    CHECK_EQ(Mage::ImprovedPolymorphStun(AURA_REMOVE_BY_DAMAGE, false, false, false), uint32(0));
    CHECK_EQ(Mage::ImprovedPolymorphStun(AURA_REMOVE_BY_DAMAGE, false, true, true), uint32(0));
    CHECK_EQ(Mage::ImprovedPolymorphStun(AURA_REMOVE_BY_DAMAGE, true, false, true), uint32(0));

    // None for a Polymorph that ran out, was dispelled, cancelled, removed by the plain call, replaced, taken off at a
    // death or by a delete, or by any other removal.
    AuraRemoveMode const silent[] =
    {
        AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEATH,
        AURA_REMOVE_BY_DELETE, AURA_REMOVE_BY_SHIELD_BREAK, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_TRACKING,
        AURA_REMOVE_BY_TARGET_LIMIT,
    };
    for (AuraRemoveMode mode : silent)
    {
        CHECK_EQ(Mage::ImprovedPolymorphStun(mode, true, true, false), uint32(0));
    }
}

TEST(MageScripts_PolymorphsRemovalRunsImprovedPolymorph)
{
    // The rows: the seven forms at the aura-remove hook, one body, the same in the game's table. The forms no mage
    // learns (Polymorph - Penguin 59634, the other Turkey 71319, SelfSheep 53325), the talent's ranks, its stuns and
    // its marker hold no row there or at the aura-apply hook.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CheckRowsInTheGame<AuraRemoveHook>(registry, POLYMORPH_IDS);
    SpellHandler<AuraRemoveHook>::Function const polymorph = registry.Find<AuraRemoveHook>(118);
    for (uint32 spellId : POLYMORPH_IDS)
    {
        CHECK(registry.Find<AuraRemoveHook>(spellId) == polymorph);
    }
    for (uint32 spellId : { 59634u, 71319u, 53325u, 11210u, 12592u, 83046u, 83047u, 87515u })
    {
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
    }

    // The script lets the removal's boosts run every time. A Polymorph that ran out, was dispelled, cancelled or
    // removed by the plain call casts nothing, and so does a break by damage whose caster cannot be found or knows no
    // rank, or whose target holds the marker. A break by damage of a caster who knows the second rank, on a target
    // without the marker, goes on to the casts of the stun and the marker, which the test's spell store lacks, so
    // nothing is cast.
    BareCreature mage;
    BareCreature camel;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    AuraRemoveMode const notDamage[] =
    {
        AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DEFAULT,
    };
    for (AuraRemoveMode mode : notDamage)
    {
        AuraRemoveContext removed(camel, &mage, SpellRow(row, 118), AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(118, removed).IsContinue());
    }
    AuraRemoveContext noCaster(camel, NULL, SpellRow(row, 118), AuraHandle(holder), AURA_REMOVE_BY_DAMAGE);
    CHECK(registry.Dispatch<AuraRemoveHook>(118, noCaster).IsContinue());
    AuraRemoveContext noTalent(camel, &mage, SpellRow(row, 118), AuraHandle(holder), AURA_REMOVE_BY_DAMAGE);
    CHECK(registry.Dispatch<AuraRemoveHook>(118, noTalent).IsContinue());
    HolderStorage talentStorage;
    mage.HoldAura(12592, EmptyHolder(talentStorage));
    CHECK(mage.Auras().HasAura(12592));
    BareCreature marked;
    HolderStorage markerStorage;
    marked.HoldAura(87515, EmptyHolder(markerStorage));
    AuraRemoveContext onMarked(marked, &mage, SpellRow(row, 61305), AuraHandle(holder), AURA_REMOVE_BY_DAMAGE);
    CHECK(registry.Dispatch<AuraRemoveHook>(61305, onMarked).IsContinue());
    CHECK(sSpellStore.LookupEntry(83047) == NULL);
    CHECK(sSpellStore.LookupEntry(87515) == NULL);
    AuraRemoveContext broken(camel, &mage, SpellRow(row, 118), AuraHandle(holder), AURA_REMOVE_BY_DAMAGE);
    CHECK(registry.Dispatch<AuraRemoveHook>(118, broken).IsContinue());
    CHECK(!camel.Auras().HasAura(83047));
    CHECK(!camel.Auras().HasAura(87515));
}

TEST(MageScripts_GlyphOfPolymorphTakesOffTheDamageOverTimeAurasAloneForAGlyphedCaster)
{
    // For a caster who holds the glyph: periodic damage, a periodic health leech and periodic damage of a percent of
    // the target's maximum health, and no other aura type. For a caster without it: none.
    AuraType const removed[] =
    {
        SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_LEECH, SPELL_AURA_PERIODIC_DAMAGE_PERCENT,
    };
    uint32 taken = 0;
    for (uint32 type = 0; type < uint32(TOTAL_AURAS); ++type)
    {
        bool damageOverTime = false;
        for (AuraType dot : removed)
        {
            damageOverTime = damageOverTime || type == uint32(dot);
        }
        CHECK(Mage::GlyphOfPolymorphRemoves(type, true) == damageOverTime);
        CHECK(!Mage::GlyphOfPolymorphRemoves(type, false));
        taken += Mage::GlyphOfPolymorphRemoves(type, true) ? 1 : 0;
    }
    CHECK_EQ(taken, uint32(3));

    // The periodic auras that deal the target no damage stay: a periodic heal, a mana leech, a health funnel, a power
    // burn, a periodic trigger and a periodic dummy; so do Polymorph's own confuse and transform.
    AuraType const kept[] =
    {
        SPELL_AURA_PERIODIC_HEAL, SPELL_AURA_PERIODIC_MANA_LEECH, SPELL_AURA_PERIODIC_HEALTH_FUNNEL,
        SPELL_AURA_POWER_BURN_MANA, SPELL_AURA_PERIODIC_TRIGGER_SPELL, SPELL_AURA_PERIODIC_DUMMY,
        SPELL_AURA_MOD_CONFUSE, SPELL_AURA_TRANSFORM,
    };
    for (AuraType type : kept)
    {
        CHECK(!Mage::GlyphOfPolymorphRemoves(type, true));
    }
}

TEST(MageScripts_PolymorphsApplyRunsGlyphOfPolymorph)
{
    // The rows: the seven forms at the aura-apply hook, one body, the same in the game's table. The glyph holds no row
    // at the dummy proc site, the proc hook, the check-proc hook or the aura-apply hook.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CheckRowsInTheGame<AuraApplyHook>(registry, POLYMORPH_IDS);
    SpellHandler<AuraApplyHook>::Function const polymorph = registry.Find<AuraApplyHook>(118);
    CHECK(polymorph != NULL);
    for (uint32 spellId : POLYMORPH_IDS)
    {
        CHECK(registry.Find<AuraApplyHook>(spellId) == polymorph);
    }
    CHECK(game.Find<OnProcHook>(56375) == NULL);
    CHECK(game.Find<CheckProcHook>(56375) == NULL);
    CHECK(game.Find<AuraApplyHook>(56375) == NULL);

    // The script lets the holder's boosts run every time. A Polymorph whose caster holds no glyph, one with no caster,
    // and the call before the add take nothing off: the Camel's damage over time lists keep their entries. A glyphed
    // caster's Polymorph landing on a Camel with no damage over time aura finds nothing to take off.
    AuraType const damageOverTime[] =
    {
        SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_LEECH, SPELL_AURA_PERIODIC_DAMAGE_PERCENT,
    };
    BareCreature mage;
    BareCreature camel;
    for (AuraType type : damageOverTime)
    {
        camel.MarkAuraType(type);
    }
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    AuraApplyContext unglyphed(camel, &mage, SpellRow(row, 118), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(118, unglyphed).IsContinue());
    AuraApplyContext noCaster(camel, NULL, SpellRow(row, 118), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(118, noCaster).IsContinue());
    HolderStorage glyphStorage;
    mage.HoldAura(56375, EmptyHolder(glyphStorage));
    CHECK(mage.Auras().HasAura(56375));
    AuraApplyContext beforeAdd(camel, &mage, SpellRow(row, 61305), AuraHandle(holder), false);
    CHECK(registry.Dispatch<AuraApplyHook>(61305, beforeAdd).IsContinue());
    for (AuraType type : damageOverTime)
    {
        CHECK(camel.Auras().HasAuraType(type));
    }
    BareCreature clean;
    AuraApplyContext landed(clean, &mage, SpellRow(row, 118), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(118, landed).IsContinue());
    for (AuraType type : damageOverTime)
    {
        CHECK(!clean.Auras().HasAuraType(type));
    }
}
