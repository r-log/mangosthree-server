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

/// Tests of deathknight/unholy/AntiMagicShell.cpp: its two rows on the shell 48707 (in the game's table and the golden
/// too), what the shell takes of a blow, the pool the aura-amount row gives effect 1 and the absorb row's own step on
/// the blow and the pool. The runic power and the shell's end need a map: a scenario of the death knight's campaign
/// judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/AntiMagicShell.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "entities/creature/Creature.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"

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
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A spell of the test's own (no client row) with two dummy auras, standing for the shell's share and pool.
    uint32 const kTestShell = 94974;
    ServerSpell s_testShell;
    SpellEffectEntry s_testShellEffects[2];

    void StoreTestShell()
    {
        static bool stored = false;
        s_testShell.Entry().ID = kTestShell;
        sSpellStore.SetEntry(kTestShell, &s_testShell.Entry());
        if (stored)
        {
            return;
        }
        stored = true;
        for (int i = 0; i < 2; ++i)
        {
            s_testShellEffects[i] = SpellEffectEntry();
            s_testShellEffects[i].SpellID = kTestShell;
            s_testShellEffects[i].EffectIndex = SpellEffectIndex(i);
            s_testShellEffects[i].Effect = SPELL_EFFECT_APPLY_AURA;
            s_testShellEffects[i].EffectAura = SPELL_AURA_DUMMY;
            s_testShellEffects[i].ImplicitTarget_0 = TARGET_SELF;
            AddSpellEffectEntry(&s_testShellEffects[i]);
        }
    }
}

TEST(DeathKnightAntiMagicShell_TheFileHoldsAnAuraAmountAnAbsorbAndAnAuraApplyRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterAntiMagicShell(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(48707))));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AbsorbHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraAmountHook>(48707) == registry.Find<AuraAmountHook>(48707));
    CHECK(game.Find<AbsorbHook>(48707) == registry.Find<AbsorbHook>(48707));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(48707))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AbsorbHook::Key), uint32(48707))));
    CHECK_EQ(DeathKnight::ANTI_MAGIC_SHELL_POWER, uint32(49088));
}

TEST(DeathKnightAntiMagicShell_TakesItsPercentOfABlowUpToThePool)
{
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(20000, 50000, 75), int32(15000));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(80000, 35000, 75), int32(35000));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(2000, 50000, 100), int32(2000));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(2000, 50000, 250), int32(2000));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(1, 50000, 75), int32(0));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(0, 50000, 75), int32(0));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(2000, 0, 75), int32(0));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(2000, 50000, 0), int32(0));
}

TEST(DeathKnightAntiMagicShell_TheAuraAmountRowGivesEffectOneThePoolAndLeavesEffectZeroAlone)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterAntiMagicShell(registry);
    BareCreature knight;
    knight.SetUInt32Value(UNIT_FIELD_MAXHEALTH, 100000);
    SpellRowStorage storage = {};
    SpellEntry const& spell = *reinterpret_cast<SpellEntry const*>(storage.bytes);

    int32 pool = 50;
    AuraAmountContext second(&knight, knight, spell, EFFECT_INDEX_1, pool);
    registry.Dispatch<AuraAmountHook>(48707, second);
    CHECK_EQ(pool, int32(50000));

    int32 share = 75;
    AuraAmountContext first(&knight, knight, spell, EFFECT_INDEX_0, share);
    registry.Dispatch<AuraAmountHook>(48707, first);
    CHECK_EQ(share, int32(75));
}

TEST(DeathKnightAntiMagicShell_TheAbsorbRowLowersTheBlowAndThePoolAndAnswersReturn)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterAntiMagicShell(registry);
    BareCreature knight;
    BareCreature attacker;

    StoreTestShell();
    SpellAuraHolder* holder = new SpellAuraHolder(&s_testShell.Entry(), &knight, NULL, NULL, NULL);
    int32 share = 75;
    int32 pool = 50000;
    holder->AddAura(CreateAura(&s_testShell.Entry(), EFFECT_INDEX_0, &share, holder, &knight), EFFECT_INDEX_0);
    holder->AddAura(CreateAura(&s_testShell.Entry(), EFFECT_INDEX_1, &pool, holder, &knight), EFFECT_INDEX_1);

    int32 remaining = 20000;
    int32 absorb = 75;
    uint32 reflectSpell = 0;
    int32 reflectDamage = 0;
    Aura* reflectAura = NULL;
    AbsorbContext ctx(knight, attacker, s_testShell.Entry(), EFFECT_INDEX_0, AuraHandle(*holder), remaining, absorb,
                      false, reflectSpell, reflectDamage, reflectAura);
    CHECK(registry.Dispatch<AbsorbHook>(48707, ctx).IsReturn());
    CHECK_EQ(remaining, int32(5000));
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_0), int32(75));
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_1), int32(35000));
    CHECK_EQ(absorb, int32(75));

    delete holder;
    s_testShell.Entry().ID = 0;
    sSpellStore.SetEntry(kTestShell, NULL);
}
