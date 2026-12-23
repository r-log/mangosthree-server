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

/// Tests of warrior/protection/Vigilance.cpp: its two rows, the damage-taken row of Vigilance (50720) and the
/// dummy-effect row of the script effect its proc casts (50725), in the game's table and the golden too, and the three
/// legacy rows they replace (the proc-trigger row and the generic boost row of 50720, the generic script-effect row of
/// 50725), in neither; the share (20 percent of the hit, the fraction cut off: 2000 of 10000); the damage-taken row on
/// a hit that left no damage; the dummy-effect row on bare units (the first effect ends the effect, any other leaves
/// it); the leaf that decides whether the warrior takes Vengeance (a warrior who holds no 93098 gets none); and the
/// ids. The Vengeance the share gives, the redirect that is no longer cast and the Taunt reset (the category of 355, 82 in the client data) need a live world: scenario 1975
/// records them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/Vigilance.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/AuraPeriodicHandlers.h"
#include "spells/handlers/AurasHandlers.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

namespace
{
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
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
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

    // A holder's storage without its constructor, every byte 0.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(WarriorVigilance_TheFileHoldsTwoRowsInTheGameAndTheThreeLegacyRowsAreGone)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterVigilance(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DamageTakenHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DamageTakenHook>(Warrior::VIGILANCE) != NULL);
    CHECK(registry.Find<DummyEffectHook>(Warrior::VIGILANCE_RESET) != NULL);
    CHECK(game.Find<DamageTakenHook>(Warrior::VIGILANCE) == registry.Find<DamageTakenHook>(Warrior::VIGILANCE));
    CHECK(game.Find<DummyEffectHook>(Warrior::VIGILANCE_RESET) ==
          registry.Find<DummyEffectHook>(Warrior::VIGILANCE_RESET));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageTakenHook::Key), Warrior::VIGILANCE)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), Warrior::VIGILANCE_RESET)));

    // the aura's other spell holds no row, and the legacy rows are gone, in the golden and the game's table
    CHECK(registry.Find<DamageTakenHook>(Warrior::VIGILANCE_RESET) == NULL);
    CHECK(registry.Find<DummyEffectHook>(Warrior::VIGILANCE) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AuraProcTriggerSite::Key), Warrior::VIGILANCE)));
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AuraBoostGenericSite::Key), Warrior::VIGILANCE)));
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(SpellEffectScriptGenericSite::Key),
                                                    Warrior::VIGILANCE_RESET)));
    CHECK(game.Find<AuraProcTriggerSite>(Warrior::VIGILANCE) == NULL);
    CHECK(game.Find<AuraBoostGenericSite>(Warrior::VIGILANCE) == NULL);
    CHECK(game.Find<SpellEffectScriptGenericSite>(Warrior::VIGILANCE_RESET) == NULL);

    CHECK_EQ(Warrior::VIGILANCE, uint32(50720));
    CHECK_EQ(Warrior::VIGILANCE_RESET, uint32(50725));
    CHECK_EQ(Warrior::TAUNT, uint32(355));
    CHECK(Warrior::VIGILANCE_SHARE_EFFECT == EFFECT_INDEX_1);
    CHECK(Warrior::VIGILANCE_RESET_EFFECT == EFFECT_INDEX_0);
}

TEST(WarriorVigilance_TheShareIsTheEffectsPercentOfTheHitWithTheFractionCutOff)
{
    // 20 percent of 10000
    CHECK_EQ(Warrior::VigilanceShare(10000, 20), uint32(2000));
    // the fraction is cut off: 20 percent of 12345 is 2469
    CHECK_EQ(Warrior::VigilanceShare(12345, 20), uint32(2469));
    CHECK_EQ(Warrior::VigilanceShare(4, 20), uint32(0));
    CHECK_EQ(Warrior::VigilanceShare(5, 20), uint32(1));
    // no hit or no percent: nothing; a negative percent too
    CHECK_EQ(Warrior::VigilanceShare(0, 20), uint32(0));
    CHECK_EQ(Warrior::VigilanceShare(10000, 0), uint32(0));
    CHECK_EQ(Warrior::VigilanceShare(10000, -20), uint32(0));
    // a hit that overflows the product's 32 bits is still reckoned whole
    CHECK_EQ(Warrior::VigilanceShare(4000000000u, 20), uint32(800000000));
}

TEST(WarriorVigilance_TheDamageTakenRowLeavesAHitThatLeftNoDamageAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterVigilance(registry);
    BareCreature friendUnit;
    BareCreature attacker;
    BareCreature warrior;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // a hit with no damage left (all absorbed): Continue, and no Vengeance cast on anyone
    DamageTakenContext ctx(friendUnit, attacker, SpellRow(row, Warrior::VIGILANCE), AuraHandle(holder), 0, 500);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<DamageTakenHook>(Warrior::VIGILANCE, ctx);
    CHECK(outcome.IsContinue());
    CHECK(!outcome.IsReturn());
    CHECK(friendUnit.Auras().GetSpellAuraHolderMap().empty());
    CHECK(warrior.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarriorVigilance_PinTheDummyRowEndsTheFirstEffectAndLeavesTheOthers)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterVigilance(registry);
    BareCreature caster;
    SpellRowStorage row;
    int32 value = 0;
    int32 word = 5;

    // the second and third effects are not the script effect: Continue, nothing changed
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        DummyEffectContext other(caster, &caster, NULL, NULL, SpellRow(row, Warrior::VIGILANCE_RESET), effect, value,
                                 ObjectGuid(), &caster, word);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::VIGILANCE_RESET, other);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // the first effect ends the effect. A pin only: the caster is a bare creature and the spell store is empty, so
    // this cannot tell whether the player guard or the category read is there; scenario 1975 proves the Taunt reset
    DummyEffectContext first(caster, &caster, NULL, NULL, SpellRow(row, Warrior::VIGILANCE_RESET), EFFECT_INDEX_0,
                             value, ObjectGuid(), &caster, word);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::VIGILANCE_RESET, first);
    CHECK(outcome.IsReturn());
    CHECK_EQ(value, int32(0));
    CHECK_EQ(word, int32(5));
}

TEST(WarriorVigilance_AWarriorWithoutVengeanceOrTheFriendHimselfTakesNoVengeance)
{
    BareCreature friendUnit;
    BareCreature warrior;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // no warrior, the friend himself, and a warrior who holds no 93098: none of them gets Vengeance
    CHECK(!Warrior::VigilanceFeedsVengeance(NULL, friendUnit));
    CHECK(!Warrior::VigilanceFeedsVengeance(&friendUnit, friendUnit));
    CHECK(!Warrior::VigilanceFeedsVengeance(&warrior, friendUnit));

    // the same warrior once he holds the passive does
    warrior.Auras().GetSpellAuraHolderMap().insert(std::make_pair(uint32(93098), &holder));
    CHECK(Warrior::VigilanceFeedsVengeance(&warrior, friendUnit));
    CHECK(!Warrior::VigilanceFeedsVengeance(&warrior, warrior));
}
