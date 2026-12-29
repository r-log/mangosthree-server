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

/// Tests of spells/classes/paladin/retribution/EyeForAnEye.cpp: the two on-proc rows it registers (the ranks 9799 and
/// 25988, one body), in the game's table and the golden too, and the generic dummy-proc rows they replace gone from
/// both; the base points of the hit it casts (the aura's percent of the damage taken, whole, at most half the maximum
/// health), the cap among them; and the row's answer for a hit it casts and for each refusal before it casts: the
/// aura's other effects, a proc with no attacker, a hit of less than a point and an owner with no health. The hits
/// themselves and the periodic tick that gives none are scenario 2072's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/EyeForAnEye.h"
#include "spells/SpellCooldownMgr.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <limits>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The two ranks of Eye for an Eye (Spell.dbc) and the hit they cast; the percent their first effect holds.
    uint32 const kRankOne = 9799;
    uint32 const kRankTwo = 25988;
    uint32 const kHit = 25997;
    int32 const kPercent = 30;

    // The on-proc row's answer, for `rank`, to a hit of `damage` taken from `attacker` (a unit or NULL) at the aura's
    // effect `eff`: 0 when it fails the proc (Return with SPELL_AURA_PROC_FAILED), 1 when it casts the hit (Return
    // with SPELL_AURA_PROC_OK; the unit tests' spell store lacks 25997, so the cast lands nothing), -1 for any other
    // outcome. The cap is half the owner's maximum health, so an owner with none has a cap of 0.
    int ProcAnswer(SpellHandlerRegistry& registry, uint32 rank, BareCreature& owner, BareCreature* attacker,
                   SpellEffectIndex eff, uint32 damage)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, rank);
        SpellEntry const& procSpell = SpellRow(procStorage, 1);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, attacker, aura, eff, AuraHandle(EmptyHolder(holderStorage)), &procSpell,
                          PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, kPercent, ObjectGuid(), 0,
                          NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(rank, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() == SPELL_AURA_PROC_FAILED ? 0 : outcome.GetValue() == SPELL_AURA_PROC_OK ? 1 : -1;
    }
}

TEST(PaladinEyeForAnEye_TheFileHoldsItsFourRowsInTheGameAndTheGoldenAndTheLegacyRowsAreGone)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterEyeForAnEye(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    CHECK(registry.Find<OnProcHook>(kRankOne) != NULL);
    CHECK(registry.Find<OnProcHook>(kRankTwo) == registry.Find<OnProcHook>(kRankOne));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    for (uint32 rank : { kRankOne, kRankTwo })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<OnProcHook>(kRankOne) == registry.Find<OnProcHook>(kRankOne));
    CHECK(game.Find<OnProcHook>(kRankTwo) == registry.Find<OnProcHook>(kRankTwo));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kRankOne)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kRankTwo)));

    // The two labels of the generic dummy-proc site are gone from the table and the golden: the hit is the file's.
    for (uint32 rank : { kRankOne, kRankTwo })
    {
        CHECK(game.Find<DummyAuraProcGenericSite>(rank) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(DummyAuraProcGenericSite::Key), rank)));
    }

    // The hit holds no row of its own.
    CHECK(registry.Find<OnProcHook>(kHit) == NULL);
}

TEST(PaladinEyeForAnEye_TheHitIsThePercentOfTheDamageTakenWholeAndAtMostHalfTheMaximumHealth)
{
    // 30 percent of 1000 is 300; the cut is a truncation, as the aura's percent of a whole number of points: 30
    // percent of 7 is 2 (2.1), of 3 is 0 (0.9), of 4 is 1 (1.2).
    CHECK_EQ(Paladin::EyeForAnEyeDamage(1000, kPercent, 1000000), int32(300));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(7, kPercent, 1000000), int32(2));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(3, kPercent, 1000000), int32(0));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(4, kPercent, 1000000), int32(1));

    // The cap is half the maximum health: a hit of 100000 at 30 percent is 30000, which 50000 maximum health (a cap of
    // 25000) cuts and 200000 (a cap of 100000) does not; a share that equals the cap is the cap.
    CHECK_EQ(Paladin::EyeForAnEyeDamage(100000, kPercent, 50000), int32(25000));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(100000, kPercent, 200000), int32(30000));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(100000, kPercent, 60000), int32(30000));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(100000, kPercent, 60001), int32(30000));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(100000, kPercent, 59999), int32(29999));

    // An odd maximum health halves down.
    CHECK_EQ(Paladin::EyeForAnEyeDamage(1000000, kPercent, 20001), int32(10000));
}

TEST(PaladinEyeForAnEye_NoDamageNoPercentOrNoHealthGiveNoPointsAndAHugeHitSaturates)
{
    CHECK_EQ(Paladin::EyeForAnEyeDamage(0, kPercent, 1000000), int32(0));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(1000, 0, 1000000), int32(0));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(1000, -30, 1000000), int32(0));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(1000, kPercent, 0), int32(0));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(1000, kPercent, 1), int32(0));

    // The largest damage and health give a number that fits the base points.
    CHECK_EQ(Paladin::EyeForAnEyeDamage(4000000000u, 100, 4000000000u), int32(2000000000));
    CHECK_EQ(Paladin::EyeForAnEyeDamage(4000000000u, 100, 4294967295u), std::numeric_limits<int32>::max());
}

TEST(PaladinEyeForAnEye_TheRowsCastForAHitAndFailTheAurasOtherEffectsNoAttackerNoPointAndNoHealth)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterEyeForAnEye(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    owner.SetUInt32Value(UNIT_FIELD_MAXHEALTH, 100000);
    BareCreature healthless;
    healthless.Be(50249, 4);
    BareCreature attacker;
    attacker.Be(50249, 3);

    for (uint32 rank : { kRankOne, kRankTwo })
    {
        // The first effect, an attacker and a hit of 1000 taken by an owner of 100000 health cast the hit (300
        // points, below the cap of 50000): each refusal below differs from it in one thing.
        CHECK_EQ(ProcAnswer(registry, rank, owner, &attacker, EFFECT_INDEX_0, 1000), 1);

        // The second and third effects never cast; a proc with no attacker casts none.
        CHECK_EQ(ProcAnswer(registry, rank, owner, &attacker, EFFECT_INDEX_1, 1000), 0);
        CHECK_EQ(ProcAnswer(registry, rank, owner, &attacker, EFFECT_INDEX_2, 1000), 0);
        CHECK_EQ(ProcAnswer(registry, rank, owner, NULL, EFFECT_INDEX_0, 1000), 0);

        // No damage taken, and a hit of 3 (0.9 of a point), are no point.
        CHECK_EQ(ProcAnswer(registry, rank, owner, &attacker, EFFECT_INDEX_0, 0), 0);
        CHECK_EQ(ProcAnswer(registry, rank, owner, &attacker, EFFECT_INDEX_0, 3), 0);

        // An owner with no health has a cap of 0, so the same hit of 1000 is no point either.
        CHECK_EQ(ProcAnswer(registry, rank, healthless, &attacker, EFFECT_INDEX_0, 1000), 0);
    }
}

TEST(PaladinEyeForAnEye_TheCheckRefusesASpellOfNoDamageClassAndKeepsAMagicOne)
{
    // "All magical attacks against you": the proc mask of a harmful spell of no damage class is the magic one, so the
    // row asks the class of the spell of the hit, read from its categories row.
    static SpellCategoriesEntry magic = SpellCategoriesEntry();
    static SpellCategoriesEntry none = SpellCategoriesEntry();
    uint32 const kMagicRow = 2000000001u;
    uint32 const kNoneRow = 2000000002u;
    magic.DefenseType = SPELL_DAMAGE_CLASS_MAGIC;
    none.DefenseType = SPELL_DAMAGE_CLASS_NONE;
    sSpellCategoriesStore.SetEntry(kMagicRow, &magic);
    sSpellCategoriesStore.SetEntry(kNoneRow, &none);

    SpellHandlerRegistry registry;
    Paladin::RegisterEyeForAnEye(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    SpellRowStorage auraStorage;
    SpellRowStorage procStorage;
    SpellEntry const& procSpell = SpellRow(procStorage, 1);
    HolderStorage holderStorage;

    for (uint32 rank : { kRankOne, kRankTwo })
    {
        SpellEntry const& aura = SpellRow(auraStorage, rank);
        for (uint32 categories : { kMagicRow, kNoneRow })
        {
            reinterpret_cast<SpellEntry*>(procStorage.bytes)->CategoriesID = categories;
            CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), &procSpell,
                                 PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, 1000);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
            CHECK_EQ(outcome.IsReturn(), categories == kNoneRow);
            if (outcome.IsReturn())
            {
                CHECK(!outcome.GetValue());
            }
        }
    }

    sSpellCategoriesStore.SetEntry(kMagicRow, NULL);
    sSpellCategoriesStore.SetEntry(kNoneRow, NULL);
}
