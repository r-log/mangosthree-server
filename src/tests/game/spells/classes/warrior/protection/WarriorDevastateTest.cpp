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

/// Tests of warrior/protection/Devastate.cpp and SunderArmor.cpp: Devastate's effect-value row and after-hit row and
/// Sunder Armor's select-targets row, in the game's table and the golden too; the value of Devastate's second effect
/// for each stack of Sunder Armor (854 on a clean target, 1708 at one stack, 2562 at two or three); the row dispatched
/// for each weapon effect of the spell, as Spell::EffectWeaponDmg dispatches it, leaving the first effect's percent,
/// the second effect's value on a target with no Sunder Armor and any other effect alone; the glyph's second target
/// picked by its distance; the rows that do nothing for a heal, without the glyph and with no enemy near; and the two
/// engine files whose warrior arms the rows replace, read as text: the weapon loop of Spell::EffectWeaponDmg dispatches
/// the row once for each weapon effect it reckons, and neither file holds a warrior arm any more. Scenarios 1970 and
/// 1971 judge the damage for each stack and the second target through the real cast.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/Devastate.h"
#include "spells/classes/warrior/protection/SunderArmor.h"
#include "spells/classes/warrior/arms/ColossusSmash.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <list>
#include <sstream>
#include <string>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI. The holders HoldAura put in the
    // holder map are the test's own storage and leave the map first.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its id, which the context names; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0: it has no aura and only stands for the glyph held.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // The text of a file of src/game (the tests' data directory is src/tests/goldens); empty when it cannot be read.
    std::string GameSource(char const* relative)
    {
        std::filesystem::path const file = std::filesystem::path(MANGOS_TEST_DATA_DIR) / ".." / ".." / "game" / relative;
        std::ifstream in(file, std::ios::binary);
        std::ostringstream text;
        text << in.rdbuf();
        return text.str();
    }

    // How many times `needle` stands in `text`, the occurrences not overlapping.
    std::size_t Occurrences(std::string const& text, std::string const& needle)
    {
        std::size_t count = 0;
        for (std::size_t at = text.find(needle); at != std::string::npos; at = text.find(needle, at + needle.size()))
        {
            ++count;
        }
        return count;
    }
}

TEST(WarriorDevastate_TheFileHoldsAPreHitRowAnEffectValueRowAndAnAfterHitRowForDevastateInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterDevastate(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PreHitHook>(Warrior::DEVASTATE) != NULL);
    CHECK(registry.Find<EffectValueHook>(Warrior::DEVASTATE) != NULL);
    CHECK(registry.Find<AfterHitHook>(Warrior::DEVASTATE) != NULL);
    CHECK(game.Find<PreHitHook>(Warrior::DEVASTATE) == registry.Find<PreHitHook>(Warrior::DEVASTATE));
    CHECK(game.Find<EffectValueHook>(Warrior::DEVASTATE) == registry.Find<EffectValueHook>(Warrior::DEVASTATE));
    CHECK(game.Find<AfterHitHook>(Warrior::DEVASTATE) == registry.Find<AfterHitHook>(Warrior::DEVASTATE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), Warrior::DEVASTATE)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), Warrior::DEVASTATE)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), Warrior::DEVASTATE)));
    CHECK_EQ(Warrior::DEVASTATE, uint32(20243));
    CHECK_EQ(Warrior::SUNDER_ARMOR_EFFECT, uint32(58567));
}

TEST(WarriorDevastate_TheValueIsTakenOnceForEachStackTheHitLeavesAndOnceForNone)
{
    // the second effect's 854 at level 85, with the debuff's three stacks, read after the hit's own Sunder Armor
    CHECK_EQ(Warrior::DevastateValue(854, 1, 3), int32(854));
    CHECK_EQ(Warrior::DevastateValue(854, 2, 3), int32(1708));
    CHECK_EQ(Warrior::DevastateValue(854, 3, 3), int32(2562));
    // no stack (an immune or refused Sunder Armor) still counts as one application
    CHECK_EQ(Warrior::DevastateValue(854, 0, 3), int32(854));
    // never above the limit, whatever the stacks the target holds
    CHECK_EQ(Warrior::DevastateValue(854, 100, 3), int32(2562));
    // a limit of 0 (the debuff's row missing) counts as 1: the value as it was
    CHECK_EQ(Warrior::DevastateValue(854, 0, 0), int32(854));
    CHECK_EQ(Warrior::DevastateValue(854, 2, 0), int32(854));
    // a limit of 1 or 2
    CHECK_EQ(Warrior::DevastateValue(854, 5, 1), int32(854));
    CHECK_EQ(Warrior::DevastateValue(854, 5, 2), int32(1708));
    // no value, no damage
    CHECK_EQ(Warrior::DevastateValue(0, 2, 3), int32(0));
}

TEST(WarriorDevastate_TheRowDispatchedForEachWeaponEffectChangesNothingOnACleanTarget)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterDevastate(registry);
    BareCreature caster;
    BareCreature target;
    SpellRowStorage row;

    // Spell::EffectWeaponDmg hands the row each weapon effect's value: the first effect's percent (150) and the second
    // effect's normalized damage (854) on a target that holds none of the caster's Sunder Armor; the third index is no
    // effect of the spell
    int32 const values[] = { 150, 854, 0 };
    for (std::size_t effect = 0; effect < 3; ++effect)
    {
        int32 value = values[effect];
        EffectValueContext context(caster, &target, SpellRow(row, Warrior::DEVASTATE), SpellEffectIndex(effect), value);
        SpellHandlerOutcome<void> const outcome = registry.Dispatch<EffectValueHook>(Warrior::DEVASTATE, context);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
        CHECK_EQ(value, values[effect]);
    }

    // a hit with no unit target changes nothing either
    int32 value = 854;
    EffectValueContext none(caster, NULL, SpellRow(row, Warrior::DEVASTATE), EFFECT_INDEX_1, value);
    CHECK(registry.Dispatch<EffectValueHook>(Warrior::DEVASTATE, none).IsContinue());
    CHECK_EQ(value, int32(854));
}

TEST(WarriorDevastate_TheAfterHitRowDoesNothingForAHeal)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterDevastate(registry);
    BareCreature caster;
    BareCreature target;
    SpellRowStorage row;

    // a heal event is no hit of Devastate: nothing is cast at the unit that was healed, and no unit is searched
    AfterHitContext heal(caster, target, SpellRow(row, Warrior::DEVASTATE), 100, false, 0, 0, true);
    SpellHandlerOutcome<void> const outcome = registry.Dispatch<AfterHitHook>(Warrior::DEVASTATE, heal);
    CHECK(outcome.IsContinue());
    CHECK(!outcome.IsReturn());
}

TEST(WarriorSunderArmor_TheFileHoldsOneSelectTargetsRowForSunderArmorInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterSunderArmor(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<SelectTargetsHook>(Warrior::SUNDER_ARMOR) != NULL);
    CHECK(game.Find<SelectTargetsHook>(Warrior::SUNDER_ARMOR) == registry.Find<SelectTargetsHook>(Warrior::SUNDER_ARMOR));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), Warrior::SUNDER_ARMOR)));
    CHECK_EQ(Warrior::SUNDER_ARMOR, uint32(7386));
    CHECK_EQ(Warrior::GLYPH_OF_SUNDER_ARMOR, uint32(58387));
    CHECK(Warrior::SUNDER_ARMOR_REACH == 5.0f);
}

TEST(WarriorSunderArmor_TheRowAddsNoTargetWithoutTheGlyphOrWithNoEnemyNear)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterSunderArmor(registry);
    BareCreature caster;
    BareCreature primary;
    SpellRowStorage row;
    HolderStorage glyph;
    uint32 maxTargets = 0;

    // no glyph: the list is the primary alone
    {
        std::list<Unit*> targets;
        targets.push_back(&primary);
        SelectTargetsContext context(caster, SpellRow(row, Warrior::SUNDER_ARMOR), EFFECT_INDEX_0, 6, targets, maxTargets);
        CHECK(registry.Dispatch<SelectTargetsHook>(Warrior::SUNDER_ARMOR, context).IsContinue());
        CHECK_EQ(targets.size(), std::size_t(1));
    }

    // the glyph held: with no enemy to find (a unit in no world has none around it) the list stays as it was, and an
    // empty list and an effect the spell does not have are left alone
    caster.HoldAura(Warrior::GLYPH_OF_SUNDER_ARMOR, EmptyHolder(glyph));
    CHECK(caster.Auras().HasAura(Warrior::GLYPH_OF_SUNDER_ARMOR));
    {
        std::list<Unit*> targets;
        targets.push_back(&primary);
        SelectTargetsContext context(caster, SpellRow(row, Warrior::SUNDER_ARMOR), EFFECT_INDEX_0, 6, targets, maxTargets);
        CHECK(registry.Dispatch<SelectTargetsHook>(Warrior::SUNDER_ARMOR, context).IsContinue());
        CHECK_EQ(targets.size(), std::size_t(1));
        CHECK(targets.front() == &primary);
    }
    {
        std::list<Unit*> targets;
        SelectTargetsContext context(caster, SpellRow(row, Warrior::SUNDER_ARMOR), EFFECT_INDEX_0, 6, targets, maxTargets);
        CHECK(registry.Dispatch<SelectTargetsHook>(Warrior::SUNDER_ARMOR, context).IsContinue());
        CHECK(targets.empty());
    }
    {
        std::list<Unit*> targets;
        targets.push_back(&primary);
        SelectTargetsContext context(caster, SpellRow(row, Warrior::SUNDER_ARMOR), EFFECT_INDEX_1, 6, targets, maxTargets);
        CHECK(registry.Dispatch<SelectTargetsHook>(Warrior::SUNDER_ARMOR, context).IsContinue());
        CHECK_EQ(targets.size(), std::size_t(1));
    }
}

TEST(WarriorSunderArmor_TheNearestOtherEnemyIsNeitherTheCenterNorOneAlreadyTaken)
{
    BareCreature center;
    BareCreature first;
    BareCreature second;
    std::list<Unit*> around;
    std::list<Unit*> taken;

    // nothing around, or only the center: no unit
    CHECK(Warrior::NearestOtherEnemy(center, around, taken) == NULL);
    around.push_back(&center);
    CHECK(Warrior::NearestOtherEnemy(center, around, taken) == NULL);

    // the center among others is skipped; units at one distance (bare creatures all stand at the origin) are told by
    // their order in the list
    around.push_back(&first);
    around.push_back(&second);
    CHECK(Warrior::NearestOtherEnemy(center, around, taken) == &first);

    // a unit already taken is skipped
    taken.push_back(&first);
    CHECK(Warrior::NearestOtherEnemy(center, around, taken) == &second);
    taken.push_back(&second);
    CHECK(Warrior::NearestOtherEnemy(center, around, taken) == NULL);

    // an empty entry is skipped
    around.push_front(NULL);
    taken.clear();
    CHECK(Warrior::NearestOtherEnemy(center, around, taken) == &first);
}

TEST(WarriorDevastate_TheWeaponLoopTakesEachWeaponEffectsValueThroughItsRowAndNoWarriorArmIsLeft)
{
    std::string const weapon = GameSource("spells/pipeline/SpellEffectSkillEnchantPet.cpp");
    std::string const spell = GameSource("spells/pipeline/Spell.cpp");
    REQUIRE(!weapon.empty());
    REQUIRE(!spell.empty());

    // one dispatch of the effect-value hook, in the function the loop calls once for each of its three weapon effect
    // cases (weapon damage and no-school weapon damage share one, normalized weapon damage, weapon percent damage), and
    // no weapon effect's value reckoned past it
    CHECK_EQ(Occurrences(weapon, "Dispatch<EffectValueHook>"), std::size_t(1));
    CHECK_EQ(Occurrences(weapon, "weaponEffectValue(SpellEffectIndex(j))"), std::size_t(3));
    CHECK_EQ(Occurrences(weapon, "CalculateDamage(SpellEffectIndex(j), unitTarget)"), std::size_t(0));

    // Devastate's arm (weapon damage) and the Sunder Armor glyph's (the target count) are gone: no warrior case in the
    // two files, and no Sunder Armor id (the glyph's 58387, the debuff's 58567)
    CHECK_EQ(Occurrences(weapon, "SPELLFAMILY_WARRIOR"), std::size_t(0));
    CHECK_EQ(Occurrences(spell, "SPELLFAMILY_WARRIOR"), std::size_t(0));
    CHECK_EQ(Occurrences(weapon, "58567"), std::size_t(0));
    CHECK_EQ(Occurrences(spell, "58387"), std::size_t(0));
}
