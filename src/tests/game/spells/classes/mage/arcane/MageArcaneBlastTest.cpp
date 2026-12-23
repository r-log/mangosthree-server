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

/// Tests of the mage's Arcane Blast, the script of spells/classes/mage/arcane/ArcaneBlast.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/ArcaneBlast.h"
#include "spells/classes/mage/arcane/ArcaneShared.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/SpellScriptQueries.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "entities/unit/UnitCasting.h"

using namespace MageTests;

TEST(MageScripts_ArcaneBlastBuffEndsOnlyAtTheCastOfAnotherArcaneDamageSpell)
{
    // The end of the mage's own cast of an Arcane damage spell ends the buff: Arcane Missiles (5143), Arcane Barrage
    // (44425), and by its school any other, one of several schools Arcane among them.
    for (uint32 spellId : { 5143u, 44425u, ROW_DIRECT_DAMAGE })
    {
        CHECK(Mage::ArcaneBlastBuffEnds(spellId, SPELL_SCHOOL_MASK_ARCANE, true, true, true));
    }
    CHECK(Mage::ArcaneBlastBuffEnds(ROW_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_ARCANE | SPELL_SCHOOL_MASK_FIRE, true, true,
                                    true));

    // Arcane Blast (30451) and Arcane Explosion (1449) never end it.
    for (uint32 spellId : { 30451u, 1449u })
    {
        CHECK(!Mage::ArcaneBlastBuffEnds(spellId, SPELL_SCHOOL_MASK_ARCANE, true, true, true));
    }

    // Nor does a hit, a triggered cast (Arcane Missiles' missile, 7268), a spell of other schools (Fireball, 133;
    // Frostfire Bolt, 44614), or an Arcane spell that deals no damage (Slow, 31589; Polymorph, 118; Counterspell,
    // 2139).
    CHECK(!Mage::ArcaneBlastBuffEnds(44425, SPELL_SCHOOL_MASK_ARCANE, true, false, true));
    CHECK(!Mage::ArcaneBlastBuffEnds(7268, SPELL_SCHOOL_MASK_ARCANE, true, true, false));
    CHECK(!Mage::ArcaneBlastBuffEnds(133, SPELL_SCHOOL_MASK_FIRE, true, true, true));
    CHECK(!Mage::ArcaneBlastBuffEnds(44614, SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_FROST, true, true, true));
    for (uint32 spellId : { 31589u, 118u, 2139u })
    {
        CHECK(!Mage::ArcaneBlastBuffEnds(spellId, SPELL_SCHOOL_MASK_ARCANE, false, true, true));
    }
}

TEST(MageScripts_DealsOrTriggersDamageReadsOneTriggerDown)
{
    AddDamageCheckRows();
    AddTriggerCheckRows();
    SpellRowStorage row;

    // A spell's own damage rows count, as Spells::DealsDamage reads them.
    for (uint32 spellId : { ROW_DIRECT_DAMAGE, ROW_PERIODIC_DAMAGE_WITH_DUMMY, ROW_PERIODIC_PERCENT, ROW_PERIODIC_LEECH,
                            ROW_WEAPON_DAMAGE })
    {
        CHECK(Mage::DealsOrTriggersDamage(SpellRow(row, spellId)));
    }

    // A channel whose periodic trigger casts a damaging missile counts through it.
    CHECK(!Spells::DealsDamage(SpellRow(row, ROW_MISSILE_CHANNEL)));
    CHECK(Mage::DealsOrTriggersDamage(SpellRow(row, ROW_MISSILE_CHANNEL)));

    // A spell that deals none and triggers none that does is not counted: Slow's auras, a confuse, an interrupt, a
    // stun, a trigger with no spell named, a trigger of a stun alone and a trigger of a spell the store lacks.
    CHECK(sSpellStore.LookupEntry(ROW_ABSENT) == NULL);
    for (uint32 spellId : { ROW_SLOW_AURAS, ROW_CONFUSE, ROW_INTERRUPT, ROW_STUN, ROW_TRIGGERS_DAMAGE,
                            ROW_TRIGGERS_STUN, ROW_TRIGGERS_ABSENT, 0u })
    {
        CHECK(!Mage::DealsOrTriggersDamage(SpellRow(row, spellId)));
    }
}

TEST(MageScripts_ArcaneBlastBuffDropsEveryEventButAnOwnCastsEnd)
{
    // The row: the buff at the check-proc hook, a body of its own, the same in the game's table; no proc script.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<CheckProcHook>(registry, ARCANE_BLAST_BUFF_IDS);
    CHECK(registry.Find<OnProcHook>(36032) == NULL);
    CHECK(registry.Find<CheckProcHook>(36032) != registry.Find<CheckProcHook>(11103));

    // On a mage with no cast in his current spell slots, as when the event's spell is a triggered one, every event of
    // an Arcane damage spell is dropped: the end of its cast, a hit and a crit; and so is an event with no spell.
    AddDamageCheckRows();
    BareCreature mage;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage buffRow;
    SpellRowStorage eventRow;
    SpellRow(eventRow, ROW_DIRECT_DAMAGE);
    reinterpret_cast<SpellEntry*>(eventRow.bytes)->SchoolMask = SPELL_SCHOOL_MASK_ARCANE;
    SpellEntry const& arcaneDamage = *reinterpret_cast<SpellEntry const*>(eventRow.bytes);
    CHECK(Mage::DealsOrTriggersDamage(arcaneDamage));
    CHECK(mage.Casting().FindCurrentSpellBySpellId(ROW_DIRECT_DAMAGE) == NULL);
    for (uint32 procEx : { uint32(PROC_EX_CAST_END), uint32(PROC_EX_NORMAL_HIT), uint32(PROC_EX_CRITICAL_HIT) })
    {
        CheckProcContext ctx(mage, NULL, SpellRow(buffRow, 36032), AuraHandle(holder), &arcaneDamage, 0x10000, procEx,
                             0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(36032, ctx);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
    CheckProcContext noSpell(mage, NULL, SpellRow(buffRow, 36032), AuraHandle(holder), NULL, 0x10000, PROC_EX_CAST_END,
                             0);
    SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(36032, noSpell);
    CHECK(outcome.IsReturn());
    CHECK(!outcome.GetValue());
}

TEST(MageScripts_DealsDamageReadsTheSpellsOwnEffectRows)
{
    AddDamageCheckRows();
    SpellRowStorage row;
    for (uint32 spellId : { ROW_DIRECT_DAMAGE, ROW_PERIODIC_DAMAGE_WITH_DUMMY, ROW_PERIODIC_PERCENT, ROW_PERIODIC_LEECH,
                            ROW_WEAPON_DAMAGE })
    {
        CHECK(Spells::DealsDamage(SpellRow(row, spellId)));
    }
    for (uint32 spellId : { ROW_SLOW_AURAS, ROW_CONFUSE, ROW_INTERRUPT, ROW_STUN, ROW_TRIGGERS_DAMAGE, 0u })
    {
        CHECK(!Spells::DealsDamage(SpellRow(row, spellId)));
    }
}
