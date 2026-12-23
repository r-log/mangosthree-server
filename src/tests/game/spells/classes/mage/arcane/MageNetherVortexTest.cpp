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

/// Tests of the mage's Nether Vortex, the script of spells/classes/mage/arcane/NetherVortex.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/NetherVortex.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/mage/MageTestHelpers.h"

#include <utility>

using namespace MageTests;

TEST(MageScripts_NetherVortexSlowsOnlyAtADamagingArcaneBlastHitWithNoSlowOut)
{
    // An Arcane Blast hit or crit that dealt damage, with none of his Slow out; a partly absorbed hit too.
    CHECK(Mage::NetherVortexSlows(30451, PROC_EX_NORMAL_HIT, 900, false));
    CHECK(Mage::NetherVortexSlows(30451, PROC_EX_CRITICAL_HIT, 900, false));
    CHECK(Mage::NetherVortexSlows(30451, PROC_EX_NORMAL_HIT | PROC_EX_ABSORB, 900, false));

    // Never while his Slow is out, for a hit that dealt nothing, the end of the cast, a miss, a resist or an immunity.
    CHECK(!Mage::NetherVortexSlows(30451, PROC_EX_NORMAL_HIT, 900, true));
    CHECK(!Mage::NetherVortexSlows(30451, PROC_EX_NORMAL_HIT | PROC_EX_ABSORB, 0, false));
    for (uint32 procEx : { uint32(PROC_EX_CAST_END), uint32(PROC_EX_MISS), uint32(PROC_EX_RESIST),
                           uint32(PROC_EX_IMMUNE), uint32(PROC_EX_NONE) })
    {
        CHECK(!Mage::NetherVortexSlows(30451, procEx, 900, false));
    }

    // Never for another spell: Fireball, Arcane Barrage, Arcane Missiles and its missile, Arcane Explosion, Frostfire
    // Bolt, or an event with no spell.
    for (uint32 spellId : { 133u, 44425u, 5143u, 7268u, 1449u, 44614u, 0u })
    {
        CHECK(!Mage::NetherVortexSlows(spellId, PROC_EX_NORMAL_HIT, 900, false));
    }
}

TEST(MageScripts_HasSlowOutReadsHisSingleTargetAura)
{
    // Slow (31589) among the single-target auras he tracks; another spell there, or Slow in another tracked list, is
    // not.
    BareCreature mage;
    CHECK(!Mage::HasSlowOut(mage));
    SpellRowStorage slowRow;
    SpellRowStorage polymorphRow;
    SpellEntry const& slow = SpellRow(slowRow, 31589);
    SpellEntry const& polymorph = SpellRow(polymorphRow, 118);
    UnitAuras::TrackedAuraTargetMap& single = mage.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
    single.insert(std::make_pair(&polymorph, ObjectGuid()));
    CHECK(!Mage::HasSlowOut(mage));
    single.insert(std::make_pair(&slow, ObjectGuid()));
    CHECK(Mage::HasSlowOut(mage));
    single.clear();
    UnitAuras::TrackedAuraTargetMap& limited = mage.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_TARGET_LIMIT);
    limited.insert(std::make_pair(&slow, ObjectGuid()));
    CHECK(!Mage::HasSlowOut(mage));
    limited.clear();
}

TEST(MageScripts_NetherVortexRefusesEveryEventButAnArcaneBlastHitWithNoSlowOut)
{
    AddProcEffectRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature mage;
    BareCreature camel;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage blastRow;
    SpellRowStorage fireballRow;
    SpellRowStorage barrageRow;
    SpellEntry const& blast = SpellRow(blastRow, 30451);
    SpellEntry const& fireball = SpellRow(fireballRow, 133);
    SpellEntry const& barrage = SpellRow(barrageRow, 44425);

    // Refused, nothing cast and no charge: a Fireball or Arcane Barrage hit, Arcane Blast's cast end, its miss, its hit
    // with no target, and an event with no spell; for both ranks.
    struct Event
    {
        SpellEntry const* spell;
        uint32 procEx;
        Unit* victim;
        uint32 damage;
    };
    Event const refused[] =
    {
        { &fireball, PROC_EX_NORMAL_HIT, &camel, 900 }, { &barrage, PROC_EX_CRITICAL_HIT, &camel, 900 },
        { &blast, PROC_EX_CAST_END, &camel, 0 }, { &blast, PROC_EX_MISS, &camel, 0 },
        { &blast, PROC_EX_NORMAL_HIT, NULL, 900 }, { NULL, PROC_EX_NORMAL_HIT, &camel, 900 },
    };
    for (uint32 rank : NETHER_VORTEX_IDS)
    {
        for (Event const& event : refused)
        {
            SpellHandlerOutcome<SpellAuraProcResult> outcome = Proc(registry, mage, rank, EFFECT_INDEX_0, holder,
                                                                    event.spell, event.procEx, 1, event.victim,
                                                                    event.damage);
            CHECK(outcome.IsReturn());
            CHECK_EQ(int(outcome.GetValue()), int(SPELL_AURA_PROC_CANT_TRIGGER));
        }
    }

    // While his Slow is out, Arcane Blast's hit is refused too.
    SpellRowStorage slowRow;
    UnitAuras::TrackedAuraTargetMap& single = mage.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
    single.insert(std::make_pair(&SpellRow(slowRow, 31589), ObjectGuid()));
    SpellHandlerOutcome<SpellAuraProcResult> slowOut = Proc(registry, mage, 86209, EFFECT_INDEX_0, holder, &blast,
                                                            PROC_EX_NORMAL_HIT, 1, &camel, 900);
    CHECK(slowOut.IsReturn());
    CHECK_EQ(int(slowOut.GetValue()), int(SPELL_AURA_PROC_CANT_TRIGGER));
    single.clear();

    // With none out, the hit goes on to the cast of Slow, which the test's spell store lacks: FAILED, nothing cast.
    CHECK(sSpellStore.LookupEntry(31589) == NULL);
    if (sSpellStore.LookupEntry(31589) == NULL)
    {
        SpellHandlerOutcome<SpellAuraProcResult> reached = Proc(registry, mage, 86209, EFFECT_INDEX_0, holder, &blast,
                                                                PROC_EX_NORMAL_HIT, 1, &camel, 900);
        CHECK(reached.IsReturn());
        CHECK_EQ(int(reached.GetValue()), int(SPELL_AURA_PROC_FAILED));
    }
}
