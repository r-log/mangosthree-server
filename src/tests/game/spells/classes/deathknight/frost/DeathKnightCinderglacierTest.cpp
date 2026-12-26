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

/// Tests of deathknight/frost/Cinderglacier.cpp: the one check-proc row it registers on the buff 53386 (in the game's
/// table and the golden too) and the damage rule.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/frost/Cinderglacier.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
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
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A row with its id alone.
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

    // The buff's row, in the spell store while a test holds its holder.
    ServerSpell s_buffRow;
}

TEST(DeathKnightCinderglacier_TheFileHoldsOneCheckProcRowForTheBuffInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterCinderglacier(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(53386) != NULL);
    CHECK(game.Find<CheckProcHook>(53386) == registry.Find<CheckProcHook>(53386));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(53386))));
}

TEST(DeathKnightCinderglacier_OnlyAnEventThatDealtDamageTakesACharge)
{
    CHECK(!DeathKnight::CinderglacierSpends(0, 0));
    CHECK(DeathKnight::CinderglacierSpends(1, 0));
    CHECK(DeathKnight::CinderglacierSpends(0, 1));
    CHECK(DeathKnight::CinderglacierSpends(500, 200));
}

TEST(DeathKnightCinderglacier_AHowlingBlastTakesItsOneChargeAfterTheCast)
{
    CHECK(DeathKnight::CinderglacierSpendsAfterCast(49184));
    CHECK(!DeathKnight::CinderglacierSpendsAfterCast(45477));
    CHECK(!DeathKnight::CinderglacierSpendsAfterCast(48721));

    s_buffRow.Entry().ID = 53386;
    sSpellStore.SetEntry(53386, &s_buffRow.Entry());
    BareCreature knight;
    SpellAuraHolder* buff = new SpellAuraHolder(&s_buffRow.Entry(), &knight, NULL, NULL, NULL);
    buff->SetAuraCharges(2, false);
    knight.HoldAura(53386, *buff);
    SpellHandlerRegistry registry;
    DeathKnight::RegisterCinderglacier(registry);

    SpellRowStorage auraRow;
    SpellRowStorage blastRow;
    SpellRowStorage touchRow;
    SpellEntry const& blast = SpellRow(blastRow, 49184);
    SpellEntry const& touch = SpellRow(touchRow, 45477);

    // a hit of another spell goes on to the proc row, and leaves nothing for the cast's end
    CheckProcContext single(knight, NULL, SpellRow(auraRow, 53386), AuraHandle(*buff), &touch, 0x10000,
                            PROC_EX_NORMAL_HIT, 100);
    CHECK(registry.Dispatch<CheckProcHook>(53386, single).IsContinue());
    AfterCastContext noted(knight, blast, 3, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    DeathKnight::SpendCinderglacierAfterCast(noted);
    CHECK_EQ(buff->GetAuraCharges(), uint32(2));

    // three hits of one Howling Blast take no charge of their own; the cast's end takes one, once
    for (int hit = 0; hit < 3; ++hit)
    {
        CheckProcContext area(knight, NULL, SpellRow(auraRow, 53386), AuraHandle(*buff), &blast, 0x10000,
                              PROC_EX_NORMAL_HIT, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(53386, area);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
    CHECK_EQ(buff->GetAuraCharges(), uint32(2));
    DeathKnight::SpendCinderglacierAfterCast(noted);
    CHECK_EQ(buff->GetAuraCharges(), uint32(1));
    DeathKnight::SpendCinderglacierAfterCast(noted);
    CHECK_EQ(buff->GetAuraCharges(), uint32(1));

    // a hit that dealt and lost nothing notes nothing; the last charge takes the buff off
    CheckProcContext none(knight, NULL, SpellRow(auraRow, 53386), AuraHandle(*buff), &blast, 0x10000,
                          PROC_EX_NORMAL_HIT, 0, 0);
    registry.Dispatch<CheckProcHook>(53386, none);
    DeathKnight::SpendCinderglacierAfterCast(noted);
    CHECK_EQ(buff->GetAuraCharges(), uint32(1));
    CheckProcContext absorbed(knight, NULL, SpellRow(auraRow, 53386), AuraHandle(*buff), &blast, 0x10000,
                              PROC_EX_NORMAL_HIT, 0, 100);
    registry.Dispatch<CheckProcHook>(53386, absorbed);
    DeathKnight::SpendCinderglacierAfterCast(noted);
    CHECK(knight.Auras().GetSpellAuraHolder(53386) == NULL);
    sSpellStore.SetEntry(53386, NULL);
}
