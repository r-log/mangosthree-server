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

/// Tests of priest/shadow/VampiricEmbrace.cpp: the rows it and SinAndPunishment.cpp register, in the game's table too,
/// and the dummy-proc label the legacy table no longer holds; and the heal split of Vampiric Embrace and the events
/// its proc row refuses. The scripts run on bare Creatures (update fields allocated; no world, map, template or AI);
/// the spells whose effects a test reads are rows of the test's own, put into the spell store by the test that reads
/// them and taken out again. The cast of the heal needs a map: scenario 1238 records it in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/shadow/SinAndPunishment.h"
#include "spells/classes/priest/shadow/VampiricEmbrace.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const VAMPIRIC_EMBRACE = 15286;

    /// Two spell ids no client data holds, whose effect rows the test makes: one that strikes one unit, one that
    /// strikes every enemy in an area.
    uint32 const SINGLE_TARGET_SPELL = 94401;
    uint32 const AREA_SPELL = 94402;

    // The one effect row a spell the test names takes its targets from, which `Bind` puts where the spell's id finds it.
    struct TargetedSpell
    {
        SpellEffectEntry effect;

        // Effect 0 of `spellId` damages its targets, named by the two implicit target modes.
        void Bind(uint32 spellId, uint32 targetA, uint32 targetB)
        {
            effect = SpellEffectEntry();
            effect.SpellID = spellId;
            effect.EffectIndex = EFFECT_INDEX_0;
            effect.Effect = SPELL_EFFECT_SCHOOL_DAMAGE;
            effect.ImplicitTarget_0 = targetA;
            effect.ImplicitTarget_1 = targetB;
            AddSpellEffectEntry(&effect);
        }
    };

    TargetedSpell s_single;
    TargetedSpell s_area;

    // Vampiric Embrace's proc on `priest`, for an event of `procSpell` (NULL for a melee event) that dealt `damage` to
    // `victim`, on effect `eff`.
    SpellAuraProcResult EmbraceProc(SpellHandlerRegistry const& registry, BareCreature& priest, Unit* victim,
                                    SpellEffectIndex eff, SpellEntry const* procSpell, uint32 damage)
    {
        SpellCooldownMgr cooldowns;
        HolderStorage storage;
        SpellRowStorage auraRow;
        OnProcContext ctx(priest, victim, SpellRow(auraRow, VAMPIRIC_EMBRACE), eff, AuraHandle(EmptyHolder(storage)),
                          procSpell, DEALT_HIT, PROC_EX_NORMAL_HIT, damage, 6, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(VAMPIRIC_EMBRACE, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }
}

TEST(PriestVampiric_TheFilesHoldTheirSixRowsInTheGame)
{
    // Vampiric Embrace: its one proc row. Sin and Punishment: Vampiric Touch's remove row, and a check-proc and a proc
    // row on each of the two ranks. No default.
    SpellHandlerRegistry embrace;
    CHECK_EQ(Priest::RegisterVampiricEmbrace(embrace), uint32(1));
    CHECK_EQ(embrace.Count(), std::size_t(1));
    CHECK_EQ(embrace.CountDefaults(), std::size_t(0));
    CHECK_EQ(embrace.CountAt(OnProcHook::Key), std::size_t(1));

    SpellHandlerRegistry sin;
    CHECK_EQ(Priest::RegisterSinAndPunishment(sin), uint32(5));
    CHECK_EQ(sin.Count(), std::size_t(5));
    CHECK_EQ(sin.CountDefaults(), std::size_t(0));
    CHECK_EQ(sin.CountAt(AuraRemoveHook::Key), std::size_t(1));
    CHECK_EQ(sin.CountAt(CheckProcHook::Key), std::size_t(2));
    CHECK_EQ(sin.CountAt(OnProcHook::Key), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<OnProcHook>(VAMPIRIC_EMBRACE) == embrace.Find<OnProcHook>(VAMPIRIC_EMBRACE));
    CHECK(game.Find<OnProcHook>(VAMPIRIC_EMBRACE) != NULL);
    CHECK(game.Find<AuraRemoveHook>(VAMPIRIC_TOUCH) == sin.Find<AuraRemoveHook>(VAMPIRIC_TOUCH));
    CHECK(game.Find<AuraRemoveHook>(VAMPIRIC_TOUCH) != NULL);
    for (uint32 rank : { SIN_AND_PUNISHMENT_RANK_1, SIN_AND_PUNISHMENT_RANK_2 })
    {
        CHECK(game.Find<CheckProcHook>(rank) == sin.Find<CheckProcHook>(rank));
        CHECK(game.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == sin.Find<OnProcHook>(rank));
        CHECK(game.Find<OnProcHook>(rank) != NULL);
    }
    CHECK(sin.Find<CheckProcHook>(SIN_AND_PUNISHMENT_RANK_1) == sin.Find<CheckProcHook>(SIN_AND_PUNISHMENT_RANK_2));
    CHECK(sin.Find<OnProcHook>(SIN_AND_PUNISHMENT_RANK_1) == sin.Find<OnProcHook>(SIN_AND_PUNISHMENT_RANK_2));

    // The rows belong to no other spell, and Vampiric Touch holds no proc row of this file.
    CHECK(embrace.Find<OnProcHook>(VAMPIRIC_TOUCH) == NULL);
    CHECK(sin.Find<OnProcHook>(VAMPIRIC_TOUCH) == NULL);
    CHECK(sin.Find<AuraRemoveHook>(SIN_AND_PUNISHMENT_RANK_1) == NULL);
}

TEST(PriestVampiric_TheLegacyDummyProcTableNoLongerHoldsVampiricEmbrace)
{
    // Site 67, the priest's dummy-proc site, held 15286 and six other labels; it is retired, and no other legacy site
    // holds the spell's id: the proc row of VampiricEmbrace.cpp is the only handler. The six other ids are proc rows
    // of the priest's files now (ItemSpells.cpp, PrayerOfHealing.cpp), as is Vampiric Touch's (VampiricTouch.cpp).
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<DummyAuraProcGenericSite>(VAMPIRIC_EMBRACE) == NULL);
    CHECK(game.Find<OnProcHook>(VAMPIRIC_EMBRACE) != NULL);
    for (uint32 spellId : { 40438u, 26169u, 39372u, 28809u, 55680u, 70770u, 34914u })
    {
        CHECK(game.Find<OnProcHook>(spellId) != NULL);
    }
}

TEST(PriestVampiric_VampiricEmbraceHealsHalfThePercentToTheGroupAndTheRestToHim)
{
    // 6 in the client's data: a hit of 1000 heals the party 30 (3%) and him 30 more on the heal's second effect, and
    // the first effect heals him as well: 60 (6%) in all.
    CHECK_EQ(Priest::VampiricEmbracePartyHeal(6, 1000), int32(30));
    CHECK_EQ(Priest::VampiricEmbraceSelfHeal(6, 1000), int32(30));
    CHECK_EQ(Priest::VampiricEmbracePartyHeal(6, 5000), int32(150));
    CHECK_EQ(Priest::VampiricEmbraceSelfHeal(6, 5000), int32(150));

    // The fractions are dropped from the party's share and from the whole percent: 1999 gives the party 59 (59.97) and
    // the whole 119 (119.94), so he is healed 60 on the second effect and 59 on the first, 119 in all.
    CHECK_EQ(Priest::VampiricEmbracePartyHeal(6, 1999), int32(59));
    CHECK_EQ(Priest::VampiricEmbraceSelfHeal(6, 1999), int32(60));
    CHECK_EQ(Priest::VampiricEmbracePartyHeal(6, 1999) + Priest::VampiricEmbraceSelfHeal(6, 1999), int32(119));

    // A hit that would heal less than 1 gives nothing of either; 17 gives the party 0 and him 1.
    CHECK_EQ(Priest::VampiricEmbracePartyHeal(6, 10), int32(0));
    CHECK_EQ(Priest::VampiricEmbraceSelfHeal(6, 10), int32(0));
    CHECK_EQ(Priest::VampiricEmbracePartyHeal(6, 17), int32(0));
    CHECK_EQ(Priest::VampiricEmbraceSelfHeal(6, 17), int32(1));

    // An aura amount of 0 or less and no damage heal nothing; the whole percent is of the hit, whatever its size.
    CHECK_EQ(Priest::VampiricEmbracePartyHeal(0, 1000), int32(0));
    CHECK_EQ(Priest::VampiricEmbraceSelfHeal(0, 1000), int32(0));
    CHECK_EQ(Priest::VampiricEmbracePartyHeal(-6, 1000), int32(0));
    CHECK_EQ(Priest::VampiricEmbraceSelfHeal(-6, 1000), int32(0));
    CHECK_EQ(Priest::VampiricEmbracePartyHeal(6, 0), int32(0));
    CHECK_EQ(Priest::VampiricEmbraceSelfHeal(6, 0), int32(0));
    CHECK_EQ(Priest::VampiricEmbracePartyHeal(6, 4000000000u), int32(120000000));
    CHECK_EQ(Priest::VampiricEmbraceSelfHeal(6, 4000000000u), int32(120000000));

    // A hit heals unless he dealt it to himself, an area spell dealt it or it dealt nothing.
    CHECK(Priest::VampiricEmbraceHeals(false, false, 1));
    CHECK(!Priest::VampiricEmbraceHeals(true, false, 1000));
    CHECK(!Priest::VampiricEmbraceHeals(false, true, 1000));
    CHECK(!Priest::VampiricEmbraceHeals(true, true, 1000));
    CHECK(!Priest::VampiricEmbraceHeals(false, false, 0));
}

TEST(PriestVampiric_VampiricEmbraceRefusesDamageHeDealtHimselfAnAreaSpellAndAnEffectOfTheAuraAfterTheFirst)
{
    SpellHandlerRegistry registry;
    Priest::RegisterVampiricEmbrace(registry);
    s_single.Bind(SINGLE_TARGET_SPELL, TARGET_CHAIN_DAMAGE, 0);
    s_area.Bind(AREA_SPELL, 0, TARGET_ALL_ENEMY_IN_AREA_INSTANT);
    SpellRowStorage singleRow, areaRow;
    SpellEntry const& single = SpellRow(singleRow, SINGLE_TARGET_SPELL);
    SpellEntry const& area = SpellRow(areaRow, AREA_SPELL);

    // The engine's test of an area spell, which the row asks: the spell with the area mode is one and the other is not.
    CHECK(!IsAreaOfEffectSpell(&single));
    CHECK(IsAreaOfEffectSpell(&area));

    // Each of these fails the proc before the heal is cast: the row answers FAILED with a priest that casts nothing,
    // which a bare creature could not.
    BareCreature priest;
    BareCreature victim;
    CHECK_EQ(int(EmbraceProc(registry, priest, &priest, EFFECT_INDEX_0, &single, 5000)), int(SPELL_AURA_PROC_FAILED));
    CHECK_EQ(int(EmbraceProc(registry, priest, &victim, EFFECT_INDEX_0, &area, 5000)), int(SPELL_AURA_PROC_FAILED));
    CHECK_EQ(int(EmbraceProc(registry, priest, &victim, EFFECT_INDEX_0, &single, 0)), int(SPELL_AURA_PROC_FAILED));
    CHECK_EQ(int(EmbraceProc(registry, priest, &victim, EFFECT_INDEX_1, &single, 5000)), int(SPELL_AURA_PROC_FAILED));

    // A hit of his own at himself with a melee event (no spell) is refused the same.
    CHECK_EQ(int(EmbraceProc(registry, priest, &priest, EFFECT_INDEX_0, NULL, 5000)), int(SPELL_AURA_PROC_FAILED));
}
