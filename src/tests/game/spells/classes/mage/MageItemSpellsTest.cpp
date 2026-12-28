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

/// Tests of the mage's item spells, the script of spells/classes/mage/ItemSpells.cpp: the two rows at the proc hook,
/// the Scarab Brooch's Persistent Shield (26467) and Val'anyr's Blessing of Ancient Kings (64411), as the client's data
/// holds the spells they name. The units are bare creatures (update fields allocated; no map, template or AI).

#include "support/TestHarness.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/ItemSpells.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/OnProcHook.h"

using namespace MageTests;

namespace
{
    // A spell with a row of its own and no effect in the spell store for the scope: such a spell has no negative
    // effect, so IsPositiveSpell answers true for it. The store lacks it again after.
    class StoredPositiveSpell
    {
        public:
            explicit StoredPositiveSpell(uint32 spellId) : m_id(spellId)
            {
                m_spell.Entry().ID = spellId;
                sSpellStore.SetEntry(spellId, &m_spell.Entry());
            }

            ~StoredPositiveSpell()
            {
                sSpellStore.SetEntry(m_id, NULL);
            }

        private:
            uint32 m_id;
            ServerSpell m_spell;
    };

    // A spell id the store never holds: IsPositiveSpell answers false for it, as for a damage over time.
    uint32 const ABSENT_SPELL = 9421411;
    uint32 const POSITIVE_SPELL = 9421412;
}

TEST(MageScripts_TheItemSpellsStandAtTheProcHookInTheGameToo)
{
    // Both rows are the mage's own, on this table and the game's, and the table registers three rows of this file.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<OnProcHook>(registry, PERSISTENT_SHIELD_IDS);
    CheckRowsInTheGame<OnProcHook>(registry, ANCIENT_KINGS_IDS);
    CHECK(registry.Find<OnProcHook>(26467) != registry.Find<OnProcHook>(64411));

    SpellHandlerRegistry own;
    CHECK_EQ(Mage::RegisterItemSpells(own), uint32(3));
    CHECK_EQ(own.Count(), std::size_t(3));
    CHECK(own.Find<AuraRemoveHook>(70748) != NULL);
    CHECK_EQ(own.CountDefaults(), std::size_t(0));
}

TEST(MageScripts_PersistentShieldKeepsItsRefusals)
{
    // With no 26470 in the spell store the proc is refused, as the proc-trigger handler refuses a trigger spell the
    // store lacks; an effect that is no proc-trigger one goes on to the engine's handler.
    AddProcEffectRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellHandlerOutcome<SpellAuraProcResult> noShield = Proc(registry, owner, 26467, EFFECT_INDEX_0, holder, NULL, PROC_EX_NORMAL_HIT, 0);
    CHECK(noShield.IsReturn());
    CHECK_EQ(int(noShield.GetValue()), int(SPELL_AURA_PROC_FAILED));
    SpellHandlerOutcome<SpellAuraProcResult> otherEffect = Proc(registry, owner, 26467, EFFECT_INDEX_2, holder, NULL, PROC_EX_NORMAL_HIT, 0);
    CHECK(otherEffect.IsContinue());
}

TEST(MageScripts_BlessingOfAncientKingsRefusesWhatIsNoPositiveSpellOrHasNoVictim)
{
    AddProcEffectRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature owner;
    BareCreature camel;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage eventRow;

    // A negative spell of the event (a damage over time that procs it too: the store lacks the id, so it is no
    // positive one), and an event with no spell: the proc fails.
    SpellHandlerOutcome<SpellAuraProcResult> negative = Proc(registry, owner, 64411, EFFECT_INDEX_0, holder,
                                                             &SpellRow(eventRow, ABSENT_SPELL), PROC_EX_NORMAL_HIT, 0,
                                                             &camel, 900);
    CHECK(negative.IsReturn());
    CHECK_EQ(int(negative.GetValue()), int(SPELL_AURA_PROC_FAILED));
    SpellHandlerOutcome<SpellAuraProcResult> noSpell = Proc(registry, owner, 64411, EFFECT_INDEX_0, holder, NULL,
                                                            PROC_EX_NORMAL_HIT, 0, &camel, 900);
    CHECK(noSpell.IsReturn());
    CHECK_EQ(int(noSpell.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // A positive spell with no other unit in the event: the proc fails.
    StoredPositiveSpell positiveSpell(POSITIVE_SPELL);
    SpellHandlerOutcome<SpellAuraProcResult> noVictim = Proc(registry, owner, 64411, EFFECT_INDEX_0, holder,
                                                             &SpellRow(eventRow, POSITIVE_SPELL), PROC_EX_NORMAL_HIT, 0,
                                                             NULL, 900);
    CHECK(noVictim.IsReturn());
    CHECK_EQ(int(noVictim.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // With a victim the shield (64413), which the test's spell store lacks, is refused at the store, and the proc fails
    // with nothing cast.
    SpellHandlerOutcome<SpellAuraProcResult> noShield = Proc(registry, owner, 64411, EFFECT_INDEX_0, holder,
                                                             &SpellRow(eventRow, POSITIVE_SPELL), PROC_EX_NORMAL_HIT, 0,
                                                             &camel, 900);
    CHECK(noShield.IsReturn());
    CHECK_EQ(int(noShield.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // An effect that is no dummy one goes on to the engine's handler.
    SpellHandlerOutcome<SpellAuraProcResult> otherEffect = Proc(registry, owner, 64411, EFFECT_INDEX_1, holder,
                                                                &SpellRow(eventRow, POSITIVE_SPELL), PROC_EX_NORMAL_HIT,
                                                                0, &camel, 900);
    CHECK(otherEffect.IsContinue());
}
