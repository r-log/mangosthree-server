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

/// Tests of the rules the warlock's four last engine arms gave up (WL28): affliction/SeedOfCorruption.cpp (the on-proc
/// rows of the Seed and of the creatures' Seeds), demonology/FelSynergy.cpp, affliction/Nightfall.cpp,
/// warlock/ItemSpells.cpp (the three set bonuses), demonology/DemonicEmpowerment.cpp and demonology/Healthstone.cpp (Create
/// Healthstone), and the two tables of StackingTables.cpp that took the classifier's and the stacking rules' place
/// (Spells::WarlockSpellSpecific, Spells::WarlockStackingAnswer): the rows each file registers, in the game's table and the
/// golden too (seventeen new keys, the nineteen of the two legacy sites gone); the leaves, each at its edges; the rows that
/// run on bare Creatures (update fields allocated; no world, map, template or AI), the cast they make refused by the
/// empty spell store; and the old rules, written here as they were in SpellMgr.cpp over the client's own icons, visuals,
/// dispel types and masks of every spell the old tests caught, held against the tables for each spell and each pair.
/// Scenarios 1369 to 1371 record the moved rules in play.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/warlock/ItemSpells.h"
#include "spells/classes/warlock/affliction/Nightfall.h"
#include "spells/classes/warlock/affliction/SeedOfCorruption.h"
#include "spells/classes/warlock/demonology/DemonicEmpowerment.h"
#include "spells/classes/warlock/demonology/FelSynergy.h"
#include "spells/classes/warlock/demonology/Healthstone.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "Utilities/ObjectGuid.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>
#include <vector>

namespace
{
    uint32 const SEED = 27243;
    uint32 const CREATURE_SEEDS[] = { 32863, 36123, 38252, 39367, 44141, 70388 };
    uint32 const FEL_SYNERGY_RANKS[] = { 47230, 47231 };
    uint32 const NIGHTFALL_AURAS[] = { 18094, 18095, 56218 };
    uint32 const SHADOWFLAME_SET = 37377;
    uint32 const PET_HEALING_SET = 37381;
    uint32 const SHADOWFLAME_HELLFIRE_SET = 39437;
    uint32 const CREATE_HEALTHSTONE = 6201;
    uint32 const DEMONIC_EMPOWERMENT = 47193;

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

            // The creature given a pet: the summon guid its client reads, which Unit::GetPetGuid answers (any guid but the
            // empty one; the pet is never looked up), and the guid cleared again.
            void GivePet()
            {
                SetGuidValue(UNIT_FIELD_SUMMON, ObjectGuid(HIGHGUID_PLAYER, uint32(9)));
            }

            void TakePet()
            {
                SetGuidValue(UNIT_FIELD_SUMMON, ObjectGuid());
            }

            // The creature at `health`, which the Seed's count reads: a bare creature has none.
            void SetHealthTo(uint32 health)
            {
                SetUInt32Value(UNIT_FIELD_HEALTH, health);
            }

            // The creature made a demon of the entry `entry`.
            void SetEntryTo(uint32 entry)
            {
                SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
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

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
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

    // A holder's storage without its constructor, every byte 0: it has no aura, no target and no caster.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // What the on-proc row of `spellId` answered for an event of `damage` at effect `index` of an aura of `amount` held by
    // `owner`, `victim` the other unit of the event: the answer, and whether the row ended the proc (Return) or left it
    // to the engine (Continue).
    struct ProcAnswer
    {
        bool returned;
        SpellAuraProcResult result;
    };

    ProcAnswer OnProcHeld(SpellAuraHolder& holder, uint32 spellId, BareCreature& owner, BareCreature* victim,
                          SpellEffectIndex index, int32 amount, uint32 damage)
    {
        SpellRowStorage auraRow;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, SpellRow(auraRow, spellId), index, AuraHandle(holder), NULL,
                          PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, amount, ObjectGuid(), 0,
                          NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<OnProcHook>(spellId, ctx);
        ProcAnswer answer;
        answer.returned = outcome.IsReturn();
        answer.result = answer.returned ? outcome.GetValue() : SPELL_AURA_PROC_CANT_TRIGGER;
        if (!answer.returned)
        {
            CHECK(outcome.IsContinue());
        }
        return answer;
    }

    ProcAnswer OnProc(uint32 spellId, BareCreature& owner, BareCreature* victim, SpellEffectIndex index, int32 amount,
                      uint32 damage)
    {
        HolderStorage storage;
        return OnProcHeld(EmptyHolder(storage), spellId, owner, victim, index, amount, damage);
    }

    // What the dummy-effect row of `spellId` answered for effect `index` aimed at `target` (NULL for none): 1 for Return,
    // 0 for Continue, -1 for a spell with no row.
    int DummyEffect(uint32 spellId, BareCreature& caster, BareCreature* target, SpellEffectIndex index)
    {
        SpellRowStorage row;
        int32 value = 0;
        int32 word = 0;
        DummyEffectContext ctx(caster, target, NULL, NULL, SpellRow(row, spellId), index, value, ObjectGuid(), target, word);
        SpellHandlerOutcome<void> outcome = SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(spellId, ctx);
        if (outcome.IsReturn())
        {
            return 1;
        }
        return outcome.IsContinue() ? 0 : -1;
    }

    // The old classifier's and the old stacking case's inputs for one spell of the warlock's family, as the client's data
    // holds them: its icon and visual (the stacking case), its dispel type and the two words of its class mask (the
    // classifier), and what the old tests answered for it.
    struct SpecificRow
    {
        uint32 spellId;
        uint32 dispel;
        uint64 mask;
        uint32 mask2;
        SpellSpecific old;
    };

    // The 42 spells of the family that the old tests caught, and eleven that they did not.
    SpecificRow const SPECIFIC_ROWS[] =
    {
        { 172, 1, UI64LIT(0x2), 0x0, SPELL_NORMAL },
        { 265, 0, UI64LIT(0x4), 0x0, SPELL_UA_IMMOLATE },
        { 348, 1, UI64LIT(0x4), 0x0, SPELL_UA_IMMOLATE },
        { 603, 2, UI64LIT(0x200000000), 0x0, SPELL_BANE },
        { 686, 0, UI64LIT(0x1), 0x0, SPELL_NORMAL },
        { 687, 0, UI64LIT(0x2000000000), 0x0, SPELL_WARLOCK_ARMOR },
        { 702, 2, UI64LIT(0x8000), 0x0, SPELL_CURSE },
        { 980, 2, UI64LIT(0x400), 0x0, SPELL_BANE },
        { 1120, 0, UI64LIT(0x4000), 0x0, SPELL_NORMAL },
        { 1490, 2, UI64LIT(0x20000000000), 0x0, SPELL_CURSE },
        { 1714, 2, UI64LIT(0x80000000), 0x800, SPELL_CURSE },
        { 5782, 1, UI64LIT(0x40000000000), 0x0, SPELL_NORMAL },
        { 6201, 0, UI64LIT(0x200), 0x0, SPELL_NORMAL },
        { 6262, 0, UI64LIT(0x10000), 0x0, SPELL_NORMAL },
        { 12256, 0, UI64LIT(0x4), 0x0, SPELL_UA_IMMOLATE },
        { 17941, 1, UI64LIT(0x0), 0x0, SPELL_NORMAL },
        { 18223, 2, UI64LIT(0x400000), 0x0, SPELL_CURSE },
        { 18671, 2, UI64LIT(0x10000), 0x0, SPELL_CURSE },
        { 27243, 1, UI64LIT(0x1000000000), 0x0, SPELL_NORMAL },
        { 28176, 0, UI64LIT(0x2000000000000000), 0x0, SPELL_WARLOCK_ARMOR },
        { 29539, 2, UI64LIT(0x400000), 0x0, SPELL_CURSE },
        { 29540, 2, UI64LIT(0x400000), 0x0, SPELL_CURSE },
        { 30108, 1, UI64LIT(0x10000000000), 0x0, SPELL_UA_IMMOLATE },
        { 30879, 0, UI64LIT(0x4), 0x0, SPELL_UA_IMMOLATE },
        { 34438, 1, UI64LIT(0x10000000000), 0x0, SPELL_UA_IMMOLATE },
        { 34439, 1, UI64LIT(0x10000000000), 0x0, SPELL_UA_IMMOLATE },
        { 35183, 1, UI64LIT(0x10000000000), 0x0, SPELL_UA_IMMOLATE },
        { 35958, 0, UI64LIT(0x4), 0x0, SPELL_UA_IMMOLATE },
        { 36541, 2, UI64LIT(0x20000000000), 0x0, SPELL_CURSE },
        { 36831, 2, UI64LIT(0x20000000000), 0x0, SPELL_CURSE },
        { 38027, 2, UI64LIT(0x800000), 0x0, SPELL_CURSE },
        { 43556, 2, UI64LIT(0x20000000000), 0x0, SPELL_CURSE },
        { 44267, 1, UI64LIT(0x4), 0x0, SPELL_UA_IMMOLATE },
        { 44332, 2, UI64LIT(0x20000000000), 0x0, SPELL_CURSE },
        { 44520, 1, UI64LIT(0x2000000000), 0x0, SPELL_WARLOCK_ARMOR },
        { 44977, 1, UI64LIT(0x2000000000), 0x0, SPELL_WARLOCK_ARMOR },
        { 46191, 1, UI64LIT(0x4), 0x0, SPELL_UA_IMMOLATE },
        { 47193, 0, UI64LIT(0x0), 0x1040, SPELL_NORMAL },
        { 47960, 1, UI64LIT(0x0), 0x2, SPELL_NORMAL },
        { 51261, 1, UI64LIT(0x2000000000), 0x0, SPELL_WARLOCK_ARMOR },
        { 51264, 1, UI64LIT(0x2000000000), 0x0, SPELL_WARLOCK_ARMOR },
        { 52592, 2, UI64LIT(0x100000000000), 0x0, SPELL_CURSE },
        { 54090, 0, UI64LIT(0x4), 0x0, SPELL_UA_IMMOLATE },
        { 59368, 2, UI64LIT(0x100000000000), 0x0, SPELL_CURSE },
        { 69404, 2, UI64LIT(0x400), 0x0, SPELL_CURSE },
        { 71112, 2, UI64LIT(0x400), 0x0, SPELL_CURSE },
        { 75015, 2, UI64LIT(0x20000000000), 0x0, SPELL_CURSE },
        { 75021, 2, UI64LIT(0x20000000000), 0x0, SPELL_CURSE },
        { 75527, 2, UI64LIT(0x8000), 0x0, SPELL_CURSE },
        { 80240, 2, UI64LIT(0x400), 0x0, SPELL_BANE },
        { 86000, 0, UI64LIT(0x0), 0x0, SPELL_NORMAL },
        { 89420, 1, UI64LIT(0x8), 0x10, SPELL_WARLOCK_ARMOR },
        { 95737, 1, UI64LIT(0x2000000000), 0x0, SPELL_WARLOCK_ARMOR },
    };

    // The old classifier, SpellMgr.cpp's `case SPELLFAMILY_WARLOCK` of GetSpellSpecific as it stood: the bane table, the
    // curse dispel type, the armor mask and its third word's bit, the mask of Unstable Affliction and Immolate.
    SpellSpecific OldSpecific(SpecificRow const& row)
    {
        if (Spells::IsWarlockBane(row.spellId))
        {
            return SPELL_BANE;
        }
        if (row.dispel == DISPEL_CURSE)
        {
            return SPELL_CURSE;
        }
        if ((row.mask & UI64LIT(0x2000002000000000)) || (row.mask2 & 0x10))
        {
            return SPELL_WARLOCK_ARMOR;
        }
        if (row.mask & UI64LIT(0x0000010000000004))
        {
            return SPELL_UA_IMMOLATE;
        }
        return SPELL_NORMAL;
    }

    struct IconRow
    {
        uint32 spellId;
        uint32 icon;
        uint32 visual;
    };

    // The 44 spells of the family that a unit can hold (an aura effect, not passive) and whose icon the old stacking case
    // named: 172, its icon 313 and its visual 8629, and so on, from the client's data.
    IconRow const ICON_ROWS[] =
    {
        { 172, 313, 8629 },
        { 603, 91, 5019 },
        { 689, 546, 12655 },
        { 980, 544, 824 },
        { 18376, 313, 381 },
        { 18671, 544, 185 },
        { 21068, 313, 381 },
        { 27243, 1932, 8339 },
        { 30108, 2039, 8141 },
        { 30412, 546, 177 },
        { 30938, 313, 381 },
        { 31405, 313, 381 },
        { 32063, 313, 381 },
        { 32197, 313, 381 },
        { 32863, 1932, 7511 },
        { 34438, 2039, 8141 },
        { 34439, 2039, 8141 },
        { 35183, 2039, 8141 },
        { 35195, 152, 381 },
        { 36123, 1932, 7511 },
        { 37113, 313, 381 },
        { 38252, 1932, 7511 },
        { 39212, 313, 381 },
        { 39367, 1932, 7511 },
        { 39621, 313, 381 },
        { 41597, 152, 381 },
        { 41988, 313, 381 },
        { 44141, 1932, 7511 },
        { 47241, 3314, 12118 },
        { 47782, 313, 381 },
        { 47960, 3317, 11247 },
        { 50027, 152, 381 },
        { 54501, 91, 0 },
        { 54817, 3314, 0 },
        { 54879, 3314, 0 },
        { 56898, 313, 381 },
        { 58811, 313, 381 },
        { 61610, 3314, 0 },
        { 69404, 544, 824 },
        { 70388, 1932, 7511 },
        { 71112, 544, 824 },
        { 82811, 313, 381 },
        { 87389, 313, 18460 },
        { 89420, 546, 12655 },
    };

    enum OldAnswer { OLD_NONE, OLD_STACK, OLD_NO_STACK };

    // The old stacking case, SpellMgr.cpp's `case SPELLFAMILY_WARLOCK` of IsNoStackSpellDueToSpell as it stood, for two spells
    // of the family: the rules by icon, in their order; none when the generic rules below the switch decide.
    OldAnswer OldStacking(IconRow const& a, IconRow const& b)
    {
        // Siphon Life and Drain Life
        if ((a.icon == 152 && b.icon == 546) || (b.icon == 152 && a.icon == 546))
        {
            return OLD_STACK;
        }
        // Corruption and Seed of Corruption, both with a visual
        if ((a.icon == 313 && b.icon == 1932) || (b.icon == 313 && a.icon == 1932))
        {
            if (a.visual != 0 && b.visual != 0)
            {
                return OLD_NO_STACK;
            }
        }
        // Corruption and Unstable Affliction
        if ((a.icon == 313 && b.icon == 2039) || (b.icon == 313 && a.icon == 2039))
        {
            return OLD_STACK;
        }
        // (Corruption or Unstable Affliction) and (Curse of Agony or Curse of Doom)
        if (((a.icon == 313 || a.icon == 2039) && (b.icon == 544 || b.icon == 91)) ||
            ((b.icon == 313 || b.icon == 2039) && (a.icon == 544 || a.icon == 91)))
        {
            return OLD_STACK;
        }
        // Shadowflame and Curse of Agony, Shadowflame and Curse of Doom
        if ((a.icon == 544 && b.icon == 3317) || (b.icon == 544 && a.icon == 3317) ||
            (a.icon == 91 && b.icon == 3317) || (b.icon == 91 && a.icon == 3317))
        {
            return OLD_STACK;
        }
        // Metamorphosis, diff effects
        if (a.icon == 3314 && b.icon == 3314)
        {
            return OLD_STACK;
        }
        return OLD_NONE;
    }

    Spells::WarlockStacking Expected(OldAnswer answer)
    {
        return answer == OLD_STACK ? Spells::WARLOCK_STACKING_STACK
                                   : answer == OLD_NO_STACK ? Spells::WARLOCK_STACKING_NO_STACK : Spells::WARLOCK_STACKING_NONE;
    }
}

TEST(WarlockArmsZero_TheSixFilesHoldTheirRowsInTheGameAndTheGoldenAndTheLegacySitesAreGone)
{
    // Seed of Corruption: the cast-start and aura-remove rows of 27243 and an on-proc row for it and for each of six
    // creatures' Seeds; Fel Synergy's two ranks; Nightfall's two ranks and the glyph; the item spells' Cheat Death check-proc
    // row and the three set bonuses' on-proc rows; Demonic Empowerment's dummy-effect row; Healthstone's effect-value,
    // cast-start, aura-amount and dummy-effect rows. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterSeedOfCorruption(registry), uint32(9));
    CHECK_EQ(Warlock::RegisterFelSynergy(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterNightfall(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterItemSpells(registry), uint32(4));
    CHECK_EQ(Warlock::RegisterDemonicEmpowerment(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterHealthstone(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(23));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(15));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(2));

    // The seventeen keys the PR adds are lines of the golden and of the game's table, and the nineteen of the two legacy
    // sites (site 54, the script effects, ten lines; site 66, the dummy aura procs, nine) are no lines of it.
    std::vector<uint32> onProc = { SEED, SHADOWFLAME_SET, PET_HEALING_SET, SHADOWFLAME_HELLFIRE_SET };
    onProc.insert(onProc.end(), std::begin(CREATURE_SEEDS), std::end(CREATURE_SEEDS));
    onProc.insert(onProc.end(), std::begin(FEL_SYNERGY_RANKS), std::end(FEL_SYNERGY_RANKS));
    onProc.insert(onProc.end(), std::begin(NIGHTFALL_AURAS), std::end(NIGHTFALL_AURAS));
    CHECK_EQ(onProc.size(), std::size_t(15));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : onProc)
    {
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
    }
    for (uint32 spellId : { CREATE_HEALTHSTONE, DEMONIC_EMPOWERMENT })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) != NULL);
        CHECK(game.Find<DummyEffectHook>(spellId) == registry.Find<DummyEffectHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), spellId)));
    }
    for (uint32 spellId : { 5699u, 6201u, 6202u, 11729u, 11730u, 27230u, 47193u, 47871u, 47878u, 63521u })
    {
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(54), spellId)));
    }
    for (uint32 spellId : { 18094u, 18095u, 30293u, 30295u, 30296u, 37377u, 37381u, 39437u, 56218u })
    {
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(66), spellId)));
    }

    // Shared bodies: the two Fel Synergy ranks, the three Nightfall auras, the creatures' Seeds each other, and a Seed is not a
    // creature's Seed.
    CHECK(registry.Find<OnProcHook>(47230) == registry.Find<OnProcHook>(47231));
    CHECK(registry.Find<OnProcHook>(18094) == registry.Find<OnProcHook>(18095));
    CHECK(registry.Find<OnProcHook>(18094) == registry.Find<OnProcHook>(56218));
    for (uint32 spellId : CREATURE_SEEDS)
    {
        CHECK(registry.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(CREATURE_SEEDS[0]));
    }
    CHECK(registry.Find<OnProcHook>(SEED) != registry.Find<OnProcHook>(CREATURE_SEEDS[0]));

    // The detonations, the heal, Shadow Trance and the buffs hold no row of these files: they are cast.
    for (uint32 spellId : { 27285u, 32865u, 54181u, 17941u, 37379u, 37378u, 37382u, 54444u, 54509u, 54443u, 54435u, 54508u })
    {
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
        CHECK(registry.Find<DummyEffectHook>(spellId) == NULL);
    }
}

TEST(WarlockArmsZero_ASeedCountsTheDamageDownAndDetonatesAtItsThresholdOrItsUnitsDeath)
{
    // Short of both: the threshold falls by the damage.
    Warlock::SeedCount count = Warlock::SeedCountsDown(2033, 500, 100000);
    CHECK(!count.detonates);
    CHECK_EQ(count.amount, int32(1533));

    // At the threshold and over it: it detonates, the threshold as it stood.
    count = Warlock::SeedCountsDown(2033, 2033, 100000);
    CHECK(count.detonates);
    CHECK_EQ(count.amount, int32(2033));
    count = Warlock::SeedCountsDown(2033, 2034, 100000);
    CHECK(count.detonates);
    count = Warlock::SeedCountsDown(2033, 2032, 100000);
    CHECK(!count.detonates);
    CHECK_EQ(count.amount, int32(1));

    // A hit that takes the unit's life, or leaves none (health at the damage), detonates whatever the threshold.
    count = Warlock::SeedCountsDown(2033, 100, 100);
    CHECK(count.detonates);
    count = Warlock::SeedCountsDown(2033, 100, 99);
    CHECK(count.detonates);
    count = Warlock::SeedCountsDown(2033, 100, 101);
    CHECK(!count.detonates);
    CHECK_EQ(count.amount, int32(1933));

    // A creature's Seed has no clause for the unit's death.
    count = Warlock::CreatureSeedCountsDown(2500, 2499);
    CHECK(!count.detonates);
    CHECK_EQ(count.amount, int32(1));
    count = Warlock::CreatureSeedCountsDown(2500, 2500);
    CHECK(count.detonates);
    count = Warlock::CreatureSeedCountsDown(5000, 100);
    CHECK(!count.detonates);
    CHECK_EQ(count.amount, int32(4900));
}

TEST(WarlockArmsZero_TheSeedRowsCountEffectOneAndLeaveTheDoTToTheEngine)
{
    BareCreature seeded;
    BareCreature other;
    seeded.SetHealthTo(100000);

    // Effect 0, the periodic damage, and effect 2: the row continues, so the engine's own rule for the effect stands.
    for (uint32 spellId : { SEED, CREATURE_SEEDS[0], CREATURE_SEEDS[2] })
    {
        ProcAnswer const dot = OnProc(spellId, seeded, &other, EFFECT_INDEX_0, 2033, 500);
        CHECK(!dot.returned);
        ProcAnswer const third = OnProc(spellId, seeded, &other, EFFECT_INDEX_2, 2033, 500);
        CHECK(!third.returned);
    }

    // Effect 1, short of its threshold: counted, OK. A holder with no aura keeps nothing, so the amount is not read back
    // here: scenario 1369 reads the threshold before and after the Seed's first tick and judges that it went down.
    for (uint32 spellId : { SEED, CREATURE_SEEDS[0], CREATURE_SEEDS[2] })
    {
        ProcAnswer const counted = OnProc(spellId, seeded, &other, EFFECT_INDEX_1, 2033, 500);
        CHECK(counted.returned);
        CHECK_EQ(int(counted.result), int(SPELL_AURA_PROC_OK));
    }

    // At the threshold: the detonation is cast (the empty spell store refuses it here), OK.
    for (uint32 spellId : { CREATURE_SEEDS[0], CREATURE_SEEDS[2] })
    {
        ProcAnswer const detonated = OnProc(spellId, seeded, &other, EFFECT_INDEX_1, 2033, 2033);
        CHECK(detonated.returned);
        CHECK_EQ(int(detonated.result), int(SPELL_AURA_PROC_OK));
    }

    // The warlock's Seed asks its holder for its caster, so it is a holder of the seeded unit's own, in its holder map:
    // the Seed is taken off, and a caster who is in no world casts nothing.
    SpellRowStorage seedRow;
    SpellEntry const& seed = SpellRow(seedRow, SEED);
    sSpellStore.SetEntry(SEED, const_cast<SpellEntry*>(&seed));
    SpellAuraHolder* holder = new SpellAuraHolder(&seed, &seeded, NULL, NULL, NULL);
    seeded.Auras().AddHolder(SEED, holder);
    ProcAnswer const detonated = OnProcHeld(*holder, SEED, seeded, &other, EFFECT_INDEX_1, 2033, 2033);
    CHECK(detonated.returned);
    CHECK_EQ(int(detonated.result), int(SPELL_AURA_PROC_OK));
    CHECK(!seeded.Auras().HasAura(SEED));
    sSpellStore.SetEntry(SEED, NULL);
}

TEST(WarlockArmsZero_FelSynergyHealsAFractionOfTheDamageAndFailsForAWarlockWithNoPet)
{
    CHECK_EQ(Warlock::FelSynergyHeal(1000, 15), int32(150));
    CHECK_EQ(Warlock::FelSynergyHeal(7, 15), int32(1));             // 105 over 100
    CHECK_EQ(Warlock::FelSynergyHeal(6, 15), int32(0));             // 90 over 100
    CHECK_EQ(Warlock::FelSynergyHeal(0, 15), int32(0));
    CHECK_EQ(Warlock::FelSynergyHeal(INT32_MAX, 15), int32(322122547));     // reckoned wide: no overflow

    BareCreature warlock;
    BareCreature other;
    for (uint32 spellId : FEL_SYNERGY_RANKS)
    {
        // An effect but the first: the row continues.
        CHECK(!OnProc(spellId, warlock, &other, EFFECT_INDEX_1, 15, 1000).returned);
        // No pet: the proc fails, as the engine's handler answered.
        ProcAnswer const none = OnProc(spellId, warlock, &other, EFFECT_INDEX_0, 15, 1000);
        CHECK(none.returned);
        CHECK_EQ(int(none.result), int(SPELL_AURA_PROC_FAILED));
    }

    // With a pet the heal is cast at the warlock (the empty spell store refuses it here): OK.
    warlock.GivePet();
    for (uint32 spellId : FEL_SYNERGY_RANKS)
    {
        ProcAnswer const healed = OnProc(spellId, warlock, &other, EFFECT_INDEX_0, 15, 1000);
        CHECK(healed.returned);
        CHECK_EQ(int(healed.result), int(SPELL_AURA_PROC_OK));

        // a hit absorbed whole: nothing to heal, nothing cast
        ProcAnswer const absorbed = OnProc(spellId, warlock, &other, EFFECT_INDEX_0, 15, 0);
        CHECK(absorbed.returned);
        CHECK_EQ(int(absorbed.result), int(SPELL_AURA_PROC_FAILED));
    }
    warlock.TakePet();
}

TEST(WarlockArmsZero_NightfallAndItsGlyphCastShadowTranceAtTheirWarlock)
{
    for (uint32 spellId : NIGHTFALL_AURAS)
    {
        CHECK_EQ(Warlock::NightfallTrance(spellId), uint32(17941));
    }
    for (uint32 spellId : { 0u, 17941u, 18093u, 18096u, 56217u, 172u })
    {
        CHECK_EQ(Warlock::NightfallTrance(spellId), uint32(0));
    }

    BareCreature warlock;
    BareCreature other;
    for (uint32 spellId : NIGHTFALL_AURAS)
    {
        CHECK(!OnProc(spellId, warlock, &other, EFFECT_INDEX_1, 1, 100).returned);
        ProcAnswer const trance = OnProc(spellId, warlock, &other, EFFECT_INDEX_0, 1, 100);
        CHECK(trance.returned);
        CHECK_EQ(int(trance.result), int(SPELL_AURA_PROC_OK));
    }
}

TEST(WarlockArmsZero_TheThreeSetBonusesCastAtTheEventsOtherUnitOrHealTheWearersPet)
{
    CHECK_EQ(Warlock::PetHealingAmount(1000, 15), int32(150));
    CHECK_EQ(Warlock::PetHealingAmount(6, 15), int32(0));
    CHECK_EQ(Warlock::PetHealingAmount(INT32_MAX, 15), int32(322122547));

    BareCreature wearer;
    BareCreature victim;

    // 37377 and 39437 cast at the other unit of the event: with none, the proc fails; with one, OK.
    for (uint32 spellId : { SHADOWFLAME_SET, SHADOWFLAME_HELLFIRE_SET })
    {
        ProcAnswer const none = OnProc(spellId, wearer, NULL, EFFECT_INDEX_0, 45, 800);
        CHECK(none.returned);
        CHECK_EQ(int(none.result), int(SPELL_AURA_PROC_FAILED));
        ProcAnswer const cast = OnProc(spellId, wearer, &victim, EFFECT_INDEX_0, 45, 800);
        CHECK(cast.returned);
        CHECK_EQ(int(cast.result), int(SPELL_AURA_PROC_OK));
    }

    // 37381 heals the wearer's pet: no pet, the proc fails; with one, OK.
    ProcAnswer const noPet = OnProc(PET_HEALING_SET, wearer, &victim, EFFECT_INDEX_0, 15, 800);
    CHECK(noPet.returned);
    CHECK_EQ(int(noPet.result), int(SPELL_AURA_PROC_FAILED));
    wearer.GivePet();
    ProcAnswer const healed = OnProc(PET_HEALING_SET, wearer, &victim, EFFECT_INDEX_0, 15, 800);
    CHECK(healed.returned);
    CHECK_EQ(int(healed.result), int(SPELL_AURA_PROC_OK));
    wearer.TakePet();
}

TEST(WarlockArmsZero_DemonicEmpowermentPicksTheBuffOfTheDemonsEntry)
{
    CHECK_EQ(Warlock::DemonicEmpowermentBuff(416), uint32(54444));      // Imp
    CHECK_EQ(Warlock::DemonicEmpowermentBuff(417), uint32(54509));      // Felhunter
    CHECK_EQ(Warlock::DemonicEmpowermentBuff(1860), uint32(54443));     // Voidwalker
    CHECK_EQ(Warlock::DemonicEmpowermentBuff(1863), uint32(54435));     // Succubus
    CHECK_EQ(Warlock::DemonicEmpowermentBuff(17252), uint32(54508));    // Felguard
    CHECK_EQ(Warlock::DemonicEmpowermentBuff(0), uint32(0));
    CHECK_EQ(Warlock::DemonicEmpowermentBuff(415), uint32(0));
    CHECK_EQ(Warlock::DemonicEmpowermentBuff(50249), uint32(0));        // a Camel

    // The row: an effect but the first continues; effect 0 ends the effect for no unit target, a creature that is no demon
    // and each demon (whose cast the empty spell store refuses here).
    BareCreature warlock;
    BareCreature demon;
    CHECK_EQ(DummyEffect(DEMONIC_EMPOWERMENT, warlock, &demon, EFFECT_INDEX_1), 0);
    CHECK_EQ(DummyEffect(DEMONIC_EMPOWERMENT, warlock, NULL, EFFECT_INDEX_0), 1);
    demon.SetEntryTo(50249);
    CHECK_EQ(DummyEffect(DEMONIC_EMPOWERMENT, warlock, &demon, EFFECT_INDEX_0), 1);
    for (uint32 entry : { 416u, 417u, 1860u, 1863u, 17252u })
    {
        demon.SetEntryTo(entry);
        CHECK_EQ(DummyEffect(DEMONIC_EMPOWERMENT, warlock, &demon, EFFECT_INDEX_0), 1);
    }
}

TEST(WarlockArmsZero_CreateHealthstoneEndsItsEffectAndMakesNothingWithoutACast)
{
    // The effect after the first continues; the first ends, for a cast with no unit target and for one with a target and
    // no cast to make the item through (a context built outside a cast: CreateItem is a no-op).
    BareCreature warlock;
    BareCreature target;
    CHECK_EQ(DummyEffect(CREATE_HEALTHSTONE, warlock, &target, EFFECT_INDEX_1), 0);
    CHECK_EQ(DummyEffect(CREATE_HEALTHSTONE, warlock, NULL, EFFECT_INDEX_0), 1);
    CHECK_EQ(DummyEffect(CREATE_HEALTHSTONE, warlock, &target, EFFECT_INDEX_0), 1);

    SpellRowStorage row;
    int32 value = 45;
    int32 word = 0;
    DummyEffectContext ctx(warlock, &warlock, NULL, NULL, SpellRow(row, CREATE_HEALTHSTONE), EFFECT_INDEX_0, value,
                           ObjectGuid(), &warlock, word);
    ctx.CreateItem(5512);
    CHECK_EQ(value, int32(45));
}

TEST(WarlockArmsZero_TheClassifierTablesAnswerEverySpellTheOldTestsCaughtAsTheyDid)
{
    // 53 spells of the warlock's family from the client's data: the 42 the old tests caught (the three banes, nineteen
    // curses by dispel type, eight armors by mask, twelve of the Unstable Affliction and Immolate mask) and eleven they did
    // not, among them Shadow Bolt, Fear, Corruption, the Seed, Shadowflame, Curse of Gul'dan (whose dispel type is none) and
    // the two spells of this PR's scripts. Each is answered as the old tests answered it.
    std::size_t caught = 0;
    // One answer moves on purpose: Drain Life under Soulburn (89420) met the old armor test through its third mask word's
    // bit, so it and an enemy warlock's armor on one unit took each other off; the table leaves it a plain spell.
    for (SpecificRow const& row : SPECIFIC_ROWS)
    {
        CHECK_EQ(int(OldSpecific(row)), int(row.old));
        SpellSpecific const now = row.spellId == 89420 ? SPELL_NORMAL : row.old;
        CHECK_EQ(int(Spells::WarlockSpellSpecific(row.spellId)), int(now));
        caught += row.old != SPELL_NORMAL ? 1 : 0;
    }
    CHECK_EQ(int(Spells::WarlockSpellSpecific(89420)), int(SPELL_NORMAL));
    CHECK_EQ(std::size(SPECIFIC_ROWS), std::size_t(53));
    CHECK_EQ(caught, std::size_t(42));

    // The ids the plan named, and what is not a warlock spell of the table.
    CHECK_EQ(int(Spells::WarlockSpellSpecific(603)), int(SPELL_BANE));
    CHECK_EQ(int(Spells::WarlockSpellSpecific(980)), int(SPELL_BANE));
    CHECK_EQ(int(Spells::WarlockSpellSpecific(80240)), int(SPELL_BANE));
    for (uint32 spellId : { 702u, 1490u, 1714u, 18223u })
    {
        CHECK_EQ(int(Spells::WarlockSpellSpecific(spellId)), int(SPELL_CURSE));
    }
    CHECK_EQ(int(Spells::WarlockSpellSpecific(687)), int(SPELL_WARLOCK_ARMOR));
    CHECK_EQ(int(Spells::WarlockSpellSpecific(28176)), int(SPELL_WARLOCK_ARMOR));
    CHECK_EQ(int(Spells::WarlockSpellSpecific(348)), int(SPELL_UA_IMMOLATE));
    CHECK_EQ(int(Spells::WarlockSpellSpecific(30108)), int(SPELL_UA_IMMOLATE));
    CHECK_EQ(int(Spells::WarlockSpellSpecific(686)), int(SPELL_NORMAL));
    CHECK_EQ(int(Spells::WarlockSpellSpecific(5782)), int(SPELL_NORMAL));
    CHECK_EQ(int(Spells::WarlockSpellSpecific(86000)), int(SPELL_NORMAL));
    CHECK_EQ(int(Spells::WarlockSpellSpecific(0)), int(SPELL_NORMAL));
    CHECK_EQ(int(Spells::WarlockSpellSpecific(12345)), int(SPELL_NORMAL));

    // The table is sorted, each id once: a binary search finds every row (the rows are the table's own through its
    // answers, and an id between two rows is none).
    for (std::size_t i = 1; i < std::size(SPECIFIC_ROWS); ++i)
    {
        CHECK(SPECIFIC_ROWS[i - 1].spellId < SPECIFIC_ROWS[i].spellId);
    }
}

TEST(WarlockArmsZero_TheStackingTableAnswersEveryPairOfItsSpellsAsTheOldCaseDidBothWays)
{
    CHECK_EQ(std::size(ICON_ROWS), std::size_t(44));
    std::size_t stack = 0;
    std::size_t noStack = 0;
    for (IconRow const& a : ICON_ROWS)
    {
        for (IconRow const& b : ICON_ROWS)
        {
            OldAnswer const old = OldStacking(a, b);
            CHECK_EQ(int(Spells::WarlockStackingAnswer(a.spellId, b.spellId)), int(Expected(old)));
            stack += old == OLD_STACK ? 1 : 0;
            noStack += old == OLD_NO_STACK ? 1 : 0;
        }
    }
    // Ordered pairs (a pair is counted once for each order, a spell with itself once): the table answers some of each kind.
    CHECK(stack > 0);
    CHECK(noStack > 0);
    CHECK_EQ(noStack % 2, std::size_t(0));

    // The pairs the plan names, each both ways: a Corruption with an Unstable Affliction and with a bane, an Unstable
    // Affliction with a bane, Shadowflame with a bane; the Seed does not stand with a Corruption, nor a creature's Seed.
    for (std::pair<uint32, uint32> const& pair : { std::make_pair(172u, 30108u), std::make_pair(172u, 980u),
                                                    std::make_pair(172u, 603u), std::make_pair(30108u, 980u),
                                                    std::make_pair(30108u, 603u), std::make_pair(47960u, 980u),
                                                    std::make_pair(47960u, 603u) })
    {
        CHECK_EQ(int(Spells::WarlockStackingAnswer(pair.first, pair.second)), int(Spells::WARLOCK_STACKING_STACK));
        CHECK_EQ(int(Spells::WarlockStackingAnswer(pair.second, pair.first)), int(Spells::WARLOCK_STACKING_STACK));
    }
    for (uint32 seed : { 27243u, 32863u, 36123u, 38252u })
    {
        CHECK_EQ(int(Spells::WarlockStackingAnswer(172, seed)), int(Spells::WARLOCK_STACKING_NO_STACK));
        CHECK_EQ(int(Spells::WarlockStackingAnswer(seed, 172)), int(Spells::WARLOCK_STACKING_NO_STACK));
    }

    // Metamorphosis' form and each companion aura stand together, a spell beside itself included.
    for (uint32 first : { 47241u, 54817u, 54879u, 61610u })
    {
        for (uint32 second : { 47241u, 54817u, 54879u, 61610u })
        {
            CHECK_EQ(int(Spells::WarlockStackingAnswer(first, second)), int(Spells::WARLOCK_STACKING_STACK));
        }
    }

    // A spell the tables do not name, beside a spell they do, is the generic rules' to answer; so are two of one kind.
    CHECK_EQ(int(Spells::WarlockStackingAnswer(686, 172)), int(Spells::WARLOCK_STACKING_NONE));
    CHECK_EQ(int(Spells::WarlockStackingAnswer(172, 686)), int(Spells::WARLOCK_STACKING_NONE));
    CHECK_EQ(int(Spells::WarlockStackingAnswer(172, 172)), int(Spells::WARLOCK_STACKING_NONE));
    CHECK_EQ(int(Spells::WarlockStackingAnswer(980, 603)), int(Spells::WARLOCK_STACKING_NONE));
    CHECK_EQ(int(Spells::WarlockStackingAnswer(0, 0)), int(Spells::WARLOCK_STACKING_NONE));
    CHECK_EQ(int(Spells::WarlockStackingAnswer(348, 30108)), int(Spells::WARLOCK_STACKING_NONE));

    // The two pairs outside the old case: Aftermath's daze and stun, Bane of Havoc and its tracker.
    for (std::pair<uint32, uint32> const& pair : { std::make_pair(18118u, 85387u), std::make_pair(80240u, 85466u) })
    {
        CHECK_EQ(int(Spells::WarlockStackingAnswer(pair.first, pair.second)), int(Spells::WARLOCK_STACKING_STACK));
        CHECK_EQ(int(Spells::WarlockStackingAnswer(pair.second, pair.first)), int(Spells::WARLOCK_STACKING_STACK));
    }
    CHECK_EQ(int(Spells::WarlockStackingAnswer(18118, 80240)), int(Spells::WARLOCK_STACKING_NONE));
}
