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

/// Tests of the Felguard's file, pets/Felguard.cpp: the divisor of Legion Strike's added part and the division as the
/// engine cuts it, and the row the file registers at the weapon damage site, run on a target list and a context made
/// here (the site's context holds the spell's list and the function's locals, no world). The hit itself, its weapon
/// damage whole on each target and its added part divided among them, needs a world, a Felguard and Camels: scenarios
/// 1342 and 1343 record it.

#include "support/TestHarness.h"
#include "spells/classes/warlock/pets/Felguard.h"
#include "spells/handlers/SpellEffectSkillEnchantPetHandlers.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "data/dbc/DBCStructure.h"

#include <cstddef>
#include <initializer_list>

namespace
{
    uint32 const LEGION_STRIKE = 30213;

    // The six NPC spells whose final damage the site divides among the targets: Meteor Fists (66765, 66809, 67331,
    // 67333), Bone Slice (69055) and Saber Lash (71021).
    uint32 const NPC_WEAPON_DAMAGE_IDS[] = { 66765, 66809, 67331, 67333, 69055, 71021 };

    // A SpellEffect.dbc row in raw storage, as the loader makes it; zeroed here, with the effect index set.
    struct EffectRow
    {
        alignas(SpellEffectEntry) unsigned char bytes[sizeof(SpellEffectEntry)];
    };

    EffectRow s_effects[2] = {};

    SpellEffectEntry const* EffectAt(std::size_t slot, uint32 effectIndex)
    {
        SpellEffectEntry* row = reinterpret_cast<SpellEffectEntry*>(s_effects[slot].bytes);
        row->EffectIndex = effectIndex;
        return row;
    }

    // A target list whose entries carry the effect masks `masks` name.
    Spell::TargetList TargetsWithMasks(std::initializer_list<uint8> masks)
    {
        Spell::TargetList targets;
        for (uint8 mask : masks)
        {
            Spell::TargetList::value_type entry = Spell::TargetList::value_type();
            entry.effectMask = mask;
            targets.push_back(entry);
        }
        return targets;
    }
}

TEST(WarlockFelguard_LegionStrikeDividesItsAddedPartByTheTargetsAndByNoLessThanOne)
{
    // No target and one target divide nothing; each target more divides by their number.
    CHECK(Warlock::LegionStrikeDivisor(0) == 1.0f);
    CHECK(Warlock::LegionStrikeDivisor(1) == 1.0f);
    CHECK(Warlock::LegionStrikeDivisor(2) == 2.0f);
    CHECK(Warlock::LegionStrikeDivisor(3) == 3.0f);
    CHECK(Warlock::LegionStrikeDivisor(8) == 8.0f);
}

TEST(WarlockFelguard_TheAddedPartIsCutToAWholeNumberAsTheEngineCutsIt)
{
    // 930, the added part at 3,000 spell power: 0.264 of it plus the flat 138, before the weapon total percent.
    CHECK_EQ(Warlock::LegionStrikeAddedPart(930, 3), int32(310));
    CHECK_EQ(Warlock::LegionStrikeAddedPart(930, 1), int32(930));
    CHECK_EQ(Warlock::LegionStrikeAddedPart(930, 0), int32(930));
    CHECK_EQ(Warlock::LegionStrikeAddedPart(930, 2), int32(465));

    // The fraction is cut off, not rounded: 931 / 3 is 310.33, 929 / 3 is 309.67, 930 / 8 is 116.25, 2 / 3 is 0.67.
    CHECK_EQ(Warlock::LegionStrikeAddedPart(931, 3), int32(310));
    CHECK_EQ(Warlock::LegionStrikeAddedPart(929, 3), int32(309));
    CHECK_EQ(Warlock::LegionStrikeAddedPart(930, 8), int32(116));
    CHECK_EQ(Warlock::LegionStrikeAddedPart(2, 3), int32(0));
    CHECK_EQ(Warlock::LegionStrikeAddedPart(0, 3), int32(0));
}

TEST(WarlockFelguard_TheFileRegistersLegionStrikeAtTheWeaponDamageSiteAndTheGameHoldsItWithTheSixNpcRows)
{
    // One row, no default, at the weapon damage site.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterFelguard(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(SpellEffectWeaponDmgSite::Key), std::size_t(1));
    CHECK(registry.Find<SpellEffectWeaponDmgSite>(LEGION_STRIKE) != NULL);

    // The game's table holds that row, the six NPC rows the legacy file keeps, and no default.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<SpellEffectWeaponDmgSite>(LEGION_STRIKE) == registry.Find<SpellEffectWeaponDmgSite>(LEGION_STRIKE));
    for (uint32 spellId : NPC_WEAPON_DAMAGE_IDS)
    {
        CHECK(game.Find<SpellEffectWeaponDmgSite>(spellId) != NULL);
    }
    CHECK(game.FindDefault<SpellEffectWeaponDmgSite>() == NULL);

    // The spells beside Legion Strike (its Felguard neighbours: Pursuit 30151, Axe Toss 89766, Felstorm 89751 and its
    // tick 89753) and an id no table holds have no row there.
    for (uint32 spellId : { 30212u, 30214u, 30151u, 89766u, 89751u, 89753u, 12345u })
    {
        CHECK(game.Find<SpellEffectWeaponDmgSite>(spellId) == NULL);
    }
}

TEST(WarlockFelguard_TheRowWritesTheDivisorOfTheTargetsThatHoldTheEffectAndNothingElse)
{
    SpellHandlerRegistry registry;
    Warlock::RegisterFelguard(registry);

    // The cast's own target holds the healing cut (effect 0) and the weapon damage (effect 1); two more enemies in the
    // six yards hold the weapon damage alone: three targets hold effect 1, one holds effect 0.
    Spell::TargetList targets = TargetsWithMasks({ uint8(3), uint8(2), uint8(2) });
    SpellEffectEntry const* effect = EffectAt(0, 1);
    float totalDamagePercentMod = 1.0f;
    SpellEffectWeaponDmgContext ctx(targets, effect, totalDamagePercentMod);
    CHECK(ctx.addedPartDivisor == 1.0f);

    SpellHandlerOutcome<void> outcome = registry.Dispatch<SpellEffectWeaponDmgSite>(LEGION_STRIKE, ctx);
    CHECK(outcome.IsContinue());
    CHECK(!outcome.IsReturn());
    CHECK(ctx.addedPartDivisor == 3.0f);
    CHECK(totalDamagePercentMod == 1.0f);
    CHECK_EQ(targets.size(), std::size_t(3));

    // The same list asked for effect 0: one target holds it, so nothing is divided.
    effect = EffectAt(1, 0);
    ctx.addedPartDivisor = 1.0f;
    outcome = registry.Dispatch<SpellEffectWeaponDmgSite>(LEGION_STRIKE, ctx);
    CHECK(outcome.IsContinue());
    CHECK(ctx.addedPartDivisor == 1.0f);
    CHECK(totalDamagePercentMod == 1.0f);

    // A lone target, and a list with no target holding the effect: no division either, never a divisor under one.
    effect = EffectAt(0, 1);
    Spell::TargetList alone = TargetsWithMasks({ uint8(3) });
    SpellEffectWeaponDmgContext aloneCtx(alone, effect, totalDamagePercentMod);
    CHECK(registry.Dispatch<SpellEffectWeaponDmgSite>(LEGION_STRIKE, aloneCtx).IsContinue());
    CHECK(aloneCtx.addedPartDivisor == 1.0f);

    Spell::TargetList none = TargetsWithMasks({ uint8(1), uint8(1) });
    SpellEffectWeaponDmgContext noneCtx(none, effect, totalDamagePercentMod);
    CHECK(registry.Dispatch<SpellEffectWeaponDmgSite>(LEGION_STRIKE, noneCtx).IsContinue());
    CHECK(noneCtx.addedPartDivisor == 1.0f);

    // Eight enemies, all holding the effect.
    Spell::TargetList eight = TargetsWithMasks({ uint8(3), uint8(2), uint8(2), uint8(2), uint8(2), uint8(2), uint8(2), uint8(2) });
    SpellEffectWeaponDmgContext eightCtx(eight, effect, totalDamagePercentMod);
    CHECK(registry.Dispatch<SpellEffectWeaponDmgSite>(LEGION_STRIKE, eightCtx).IsContinue());
    CHECK(eightCtx.addedPartDivisor == 8.0f);
}

TEST(WarlockFelguard_TheSixNpcRowsKeepDividingTheWholeDamageAndLeaveTheAddedPartWhole)
{
    // The game's table: the NPC rows halve the final multiplier for the two targets that hold effect 0 and write no
    // divisor of the added part.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    Spell::TargetList targets = TargetsWithMasks({ uint8(1), uint8(1), uint8(2) });
    for (uint32 spellId : NPC_WEAPON_DAMAGE_IDS)
    {
        SpellEffectEntry const* effect = EffectAt(0, 0);
        float totalDamagePercentMod = 1.0f;
        SpellEffectWeaponDmgContext ctx(targets, effect, totalDamagePercentMod);
        SpellHandlerOutcome<void> outcome = game.Dispatch<SpellEffectWeaponDmgSite>(spellId, ctx);
        CHECK(outcome.IsContinue());
        CHECK(totalDamagePercentMod == 0.5f);
        CHECK(ctx.addedPartDivisor == 1.0f);
    }
}
