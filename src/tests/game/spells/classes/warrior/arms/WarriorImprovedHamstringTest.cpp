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

/// Tests of warrior/arms/ImprovedHamstring.cpp: its three rows (the pre-hit row of Hamstring and one on-proc row for
/// each rank of the talent, in the game's table and the golden too), the note the pre-hit row keeps and the proc
/// cooldown each rank sets (60 and 30 seconds: the first effect's points), and the rows themselves run on bare units:
/// the pre-hit row's note by caster, and the proc row's refusal on word 0, its clearing of the word, its cooldown for
/// each rank and its leaving the other effects alone. The root's own cast needs a live world (the test's spell store
/// holds no 23694): scenario 1878 records the root against the stepped clock.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/ImprovedHamstring.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PreHitHook.h"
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

            // The holders HoldAura put in the map are the test's own storage, and leave the map first.
            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`, as UnitAuras::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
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

    // A holder's storage without its constructor, every byte 0: no aura, a caster guid of 0 and script words of 0.
    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];

        HolderStorage()
        {
            for (unsigned char& byte : bytes)
            {
                byte = 0;
            }
        }

        SpellAuraHolder& Holder()
        {
            return *reinterpret_cast<SpellAuraHolder*>(bytes);
        }
    };
}

TEST(WarriorImprovedHamstring_TheFileHoldsAPreHitRowForHamstringAndAnOnProcRowForEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterImprovedHamstring(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    CHECK(registry.Find<PreHitHook>(Warrior::HAMSTRING) != NULL);
    CHECK(game.Find<PreHitHook>(Warrior::HAMSTRING) == registry.Find<PreHitHook>(Warrior::HAMSTRING));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), Warrior::HAMSTRING)));

    for (uint32 rank : { Warrior::IMPROVED_HAMSTRING_RANK_1, Warrior::IMPROVED_HAMSTRING_RANK_2 })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }

    // The root holds no row of this file, nor does Hamstring at the on-proc hook.
    CHECK(registry.Find<OnProcHook>(Warrior::IMPROVED_HAMSTRING_ROOT) == NULL);
    CHECK(registry.Find<PreHitHook>(Warrior::IMPROVED_HAMSTRING_ROOT) == NULL);
    CHECK(registry.Find<OnProcHook>(Warrior::HAMSTRING) == NULL);
}

TEST(WarriorImprovedHamstring_TheSpellsAreTheClientsIds)
{
    CHECK_EQ(Warrior::HAMSTRING, uint32(1715));
    CHECK_EQ(Warrior::IMPROVED_HAMSTRING_RANK_1, uint32(12289));
    CHECK_EQ(Warrior::IMPROVED_HAMSTRING_RANK_2, uint32(12668));
    CHECK_EQ(Warrior::IMPROVED_HAMSTRING_ROOT, uint32(23694));
}

TEST(WarriorImprovedHamstring_TheNoteIsOneForAHamstringTheTargetHeldAndZeroForAFirstOne)
{
    CHECK_EQ(Warrior::HamstringReappliedWord(true), int32(1));
    CHECK_EQ(Warrior::HamstringReappliedWord(false), int32(0));
}

TEST(WarriorImprovedHamstring_TheProcCooldownIsTheRanksSecondsInMilliseconds)
{
    CHECK_EQ(Warrior::ImprovedHamstringCooldownMs(60), uint32(60000));
    CHECK_EQ(Warrior::ImprovedHamstringCooldownMs(30), uint32(30000));
    CHECK_EQ(Warrior::ImprovedHamstringCooldownMs(0), uint32(0));
    CHECK_EQ(Warrior::ImprovedHamstringCooldownMs(-5), uint32(0));
}

TEST(WarriorImprovedHamstring_ThePreHitRowNotesTheWarriorsOwnHamstringOnTheTargetInTheTalentsHolder)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterImprovedHamstring(registry);
    SpellRowStorage row;

    // The warrior's guid is 0 and so is the caster guid of a holder of the zeroed storage: those holders are his.
    {
        BareCreature warrior;
        BareCreature target;
        HolderStorage talent;
        HolderStorage hamstring;
        warrior.HoldAura(Warrior::IMPROVED_HAMSTRING_RANK_2, talent.Holder());

        // a first Hamstring: the target holds none, the note is 0 (whatever it held before)
        talent.Holder().ScriptWord(EFFECT_INDEX_0) = 7;
        PreHitContext first(warrior, target, SpellRow(row, Warrior::HAMSTRING), NULL);
        CHECK(registry.Dispatch<PreHitHook>(Warrior::HAMSTRING, first).IsContinue());
        CHECK_EQ(talent.Holder().ScriptWord(EFFECT_INDEX_0), int32(0));

        // a re-application: the target holds his Hamstring, the note is 1
        target.HoldAura(Warrior::HAMSTRING, hamstring.Holder());
        PreHitContext again(warrior, target, SpellRow(row, Warrior::HAMSTRING), NULL);
        CHECK(registry.Dispatch<PreHitHook>(Warrior::HAMSTRING, again).IsContinue());
        CHECK_EQ(talent.Holder().ScriptWord(EFFECT_INDEX_0), int32(1));
    }

    // The rank 1 holder is found as well
    {
        BareCreature warrior;
        BareCreature target;
        HolderStorage talent;
        HolderStorage hamstring;
        warrior.HoldAura(Warrior::IMPROVED_HAMSTRING_RANK_1, talent.Holder());
        target.HoldAura(Warrior::HAMSTRING, hamstring.Holder());
        PreHitContext hit(warrior, target, SpellRow(row, Warrior::HAMSTRING), NULL);
        CHECK(registry.Dispatch<PreHitHook>(Warrior::HAMSTRING, hit).IsContinue());
        CHECK_EQ(talent.Holder().ScriptWord(EFFECT_INDEX_0), int32(1));
    }

    // A warrior of another guid is not the caster of those holders: his lookup finds no talent of his own (and the
    // target's Hamstring would be another's), so nothing is written
    {
        BareCreature warrior;
        BareCreature target;
        HolderStorage talent;
        HolderStorage hamstring;
        warrior.SetGuidValue(OBJECT_FIELD_GUID, WarriorTests::UnitGuid(1, 1));
        warrior.HoldAura(Warrior::IMPROVED_HAMSTRING_RANK_2, talent.Holder());
        target.HoldAura(Warrior::HAMSTRING, hamstring.Holder());
        talent.Holder().ScriptWord(EFFECT_INDEX_0) = 7;
        PreHitContext hit(warrior, target, SpellRow(row, Warrior::HAMSTRING), NULL);
        CHECK(registry.Dispatch<PreHitHook>(Warrior::HAMSTRING, hit).IsContinue());
        CHECK_EQ(talent.Holder().ScriptWord(EFFECT_INDEX_0), int32(7));
    }

    // A warrior who holds no talent writes nothing and the row continues
    {
        BareCreature warrior;
        BareCreature target;
        PreHitContext hit(warrior, target, SpellRow(row, Warrior::HAMSTRING), NULL);
        CHECK(registry.Dispatch<PreHitHook>(Warrior::HAMSTRING, hit).IsContinue());
    }
}

TEST(WarriorImprovedHamstring_TheProcRowFailsOnWordZeroAndOtherwiseClearsTheWordAndSetsTheRanksCooldown)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterImprovedHamstring(registry);
    SpellRowStorage row;
    SpellCooldownMgr cooldowns;

    struct Rank
    {
        uint32 spell;
        int32 seconds;
        uint32 cooldownMs;
    };
    Rank const ranks[] =
    {
        { Warrior::IMPROVED_HAMSTRING_RANK_1, 60, 60000 },
        { Warrior::IMPROVED_HAMSTRING_RANK_2, 30, 30000 },
    };
    for (Rank const& rank : ranks)
    {
        BareCreature warrior;
        BareCreature victim;
        HolderStorage storage;
        SpellAuraHolder& holder = storage.Holder();
        uint32 const flags = PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT;

        // word 0: the proc fails, the word stays 0 and no cooldown is set
        OnProcContext none(warrior, &victim, SpellRow(row, rank.spell), EFFECT_INDEX_0, AuraHandle(holder), NULL, flags,
                           PROC_EX_NORMAL_HIT, 100, rank.seconds, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> failed = registry.Dispatch<OnProcHook>(rank.spell, none);
        CHECK(failed.IsReturn());
        CHECK_EQ(int(failed.GetValue()), int(SPELL_AURA_PROC_FAILED));
        CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_0), int32(0));
        CHECK_EQ(none.cooldown, uint32(0));

        // word 1 but no victim: fails, the word stays
        holder.ScriptWord(EFFECT_INDEX_0) = 1;
        OnProcContext noVictim(warrior, NULL, SpellRow(row, rank.spell), EFFECT_INDEX_0, AuraHandle(holder), NULL,
                               flags, PROC_EX_NORMAL_HIT, 100, rank.seconds, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> lonely = registry.Dispatch<OnProcHook>(rank.spell, noVictim);
        CHECK(lonely.IsReturn());
        CHECK_EQ(int(lonely.GetValue()), int(SPELL_AURA_PROC_FAILED));
        CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_0), int32(1));

        // the second effect leaves the word and the cooldown alone
        OnProcContext second(warrior, &victim, SpellRow(row, rank.spell), EFFECT_INDEX_1, AuraHandle(holder), NULL,
                             flags, PROC_EX_NORMAL_HIT, 100, rank.seconds, ObjectGuid(), 0, NULL, cooldowns);
        CHECK(registry.Dispatch<OnProcHook>(rank.spell, second).IsContinue());
        CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_0), int32(1));
        CHECK_EQ(second.cooldown, uint32(0));

        // word 1 with a victim: the word is cleared and the cooldown is the rank's seconds in milliseconds (the root's
        // cast itself needs the world and its spell store: scenario 1878 reads it land)
        OnProcContext hit(warrior, &victim, SpellRow(row, rank.spell), EFFECT_INDEX_0, AuraHandle(holder), NULL, flags,
                          PROC_EX_NORMAL_HIT, 100, rank.seconds, ObjectGuid(), 0, NULL, cooldowns);
        CHECK(registry.Dispatch<OnProcHook>(rank.spell, hit).IsReturn());
        CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_0), int32(0));
        CHECK_EQ(hit.cooldown, rank.cooldownMs);
    }
}
