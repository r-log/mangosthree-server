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

/// Tests of the resistance buffs' rule (spells/classes/shared/ResistanceBuffs.cpp) and of what it rests on: the rows
/// the file registers (ten aura-amount rows, in the game's table and the golden too); the table of the spells and the
/// effect each holds; the level formula (the leaf at the levels of the retail 4.3.4 sniff, build 15595, 2012-05-28, and
/// halved); the rows run on bare creatures (update fields allocated; no world, map, template or AI), the amount being
/// the formula at the lower of the caster's and the unit's level; Spells::HighestExclusive and Spells::ExclusiveChange
/// (the highest-only rule of Aura::HandleAuraModResistanceExclusive: one effect, two, a negative, a removal);
/// Spells::SameStatRaidBuff (Blessing of Kings, Mark of the Wild and Embrace of the Shale Spider, each pair both ways),
/// the no-stack rule that reads it, and
/// Spells::IsRaidStatBuffAura against RaidBuffTable. Scenarios 2008 to 2011 record the rule in play.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/shared/ResistanceBuffs.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/StackingTables.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "Utilities/ObjectGuid.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <set>
#include <utility>

namespace
{
    /// The ten spells of the table, by id: Elemental Resistance, Resistance Aura, Aspect of the Wild, the two Marks of
    /// the Wild, the two Blessings of Kings, the two Shadow Protections and Embrace of the Shale Spider.
    uint32 const TABLE[] = { 8185, 19891, 20043, 79060, 79061, 79062, 79063, 79106, 79107, 90363 };

    /// A creature with its update fields allocated and no world, map, template or AI.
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

            /// His guid, as a unit of the entry and counter carries it, and his level, as the update fields hold them.
            void Be(uint32 entry, uint32 counter, uint32 level)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
                SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
                SetUInt32Value(UNIT_FIELD_LEVEL, level);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    /// A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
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

    /// What the table's row of `spellId` leaves of `amount` for a caster of level `casterLevel` (NULL for no caster)
    /// and a unit of level `unitLevel`, at effect `effect`, as the game's table dispatches it.
    int32 AmountOf(uint32 spellId, SpellEffectIndex effect, int32 amount, uint32 const* casterLevel, uint32 unitLevel)
    {
        SpellRowStorage storage;
        SpellEntry const& row = SpellRow(storage, spellId);
        BareCreature caster;
        caster.Be(50249, 1, casterLevel ? *casterLevel : 0);
        BareCreature unit;
        unit.Be(50249, 2, unitLevel);
        int32 value = amount;
        AuraAmountContext ctx(casterLevel ? &caster : NULL, unit, row, effect, value);
        SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(spellId, ctx);
        return value;
    }
}

TEST(ResistanceBuffs_TheFileHoldsTenAuraAmountRowsAndTheMarksDummyRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shared::RegisterResistanceBuffs(registry), uint32(11));
    CHECK_EQ(registry.Count(), std::size_t(11));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(10));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    SpellHandler<AuraAmountHook>::Function const body = registry.Find<AuraAmountHook>(TABLE[0]);
    CHECK(body != NULL);
    for (uint32 spellId : TABLE)
    {
        // one body, a row of the golden and a key of the game's table, which holds the same body
        CHECK(registry.Find<AuraAmountHook>(spellId) == body);
        CHECK(game.Find<AuraAmountHook>(spellId) == body);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), spellId)));
    }

    // Mark of the Wild's and Blessing of Kings' cast spells (a dummy each, not an aura), Shadow Protection's cast
    // spell, the Fortitude auras and Elemental Resistance Totem's summon hold no row
    for (uint32 spellId : { 1126u, 20217u, 27683u, 79104u, 79105u, 8184u, 79064u, 0u })
    {
        CHECK(registry.Find<AuraAmountHook>(spellId) == NULL);
    }
}

TEST(ResistanceBuffs_EachRowNamesTheEffectThatHoldsItsResistance)
{
    // The effect of aura 143 in the client data: effect 0 for Elemental Resistance, Resistance Aura, Aspect of the Wild
    // and Shadow Protection; effect 1 for the Marks of the Wild, the Blessings of Kings and Embrace of the Shale
    // Spider, whose effect 0 is the stat percent. The five that print the formula over two are halved.
    for (uint32 spellId : { 8185u, 19891u, 20043u, 79106u, 79107u })
    {
        Shared::ResistanceBuffRow const* row = Shared::FindResistanceBuff(spellId);
        CHECK(row != NULL);
        CHECK_EQ(row->spellId, spellId);
        CHECK_EQ(int(row->effect), int(EFFECT_INDEX_0));
        CHECK(!row->halved);
    }
    for (uint32 spellId : { 79060u, 79061u, 79062u, 79063u, 90363u })
    {
        Shared::ResistanceBuffRow const* row = Shared::FindResistanceBuff(spellId);
        CHECK(row != NULL);
        CHECK_EQ(row->spellId, spellId);
        CHECK_EQ(int(row->effect), int(EFFECT_INDEX_1));
        CHECK(row->halved);
    }
    for (uint32 spellId : { 1126u, 20217u, 79104u, 79105u, 79064u, 0u })
    {
        CHECK(Shared::FindResistanceBuff(spellId) == NULL);
    }

    // The table holds the ten, once each
    std::size_t rows = 0;
    for (uint32 spellId = 0; spellId < 100000; ++spellId)
    {
        rows += Shared::FindResistanceBuff(spellId) ? 1 : 0;
    }
    CHECK_EQ(rows, std::size_t(10));
}

TEST(ResistanceBuffs_TheAmountIsTheClientsLevelFormulaAndHalved)
{
    struct Vector
    {
        uint32 level;
        int32 whole;
        int32 halved;
    };
    Vector const vectors[] =
    {
        // Up to level 70 the level; from 71 the level and 5 for each level above 70; from 81 7 more for each above 80.
        // Levels of the retail 4.3.4 sniff: Blessing of Kings 16, 30, 41, 91 and 97 at 33, 61, 72, 84 and 85; Shadow
        // Protection 195, 182 and 100 at 85, 84 and 75.
        { 0, 0, 0 }, { 1, 1, 0 }, { 33, 33, 16 }, { 60, 60, 30 }, { 61, 61, 30 }, { 70, 70, 35 }, { 71, 76, 38 },
        { 72, 82, 41 }, { 75, 100, 50 }, { 76, 106, 53 }, { 80, 130, 65 }, { 81, 143, 71 }, { 84, 182, 91 },
        { 85, 195, 97 },
    };
    for (Vector const& v : vectors)
    {
        CHECK_EQ(Shared::ResistanceBuffAmount(v.level), v.whole);
        CHECK_EQ(Shared::ResistanceBuffAmount(v.level, false), v.whole);
        CHECK_EQ(Shared::ResistanceBuffAmount(v.level, true), v.halved);
    }
}

TEST(ResistanceBuffs_TheRowsRunOnTheLowerOfTheCastersAndTheUnitsLevel)
{
    uint32 const level85 = 85;
    uint32 const level75 = 75;
    uint32 const level84 = 84;

    // Resistance Aura (effect 0, 1.04 of the level 85 value in the data): the formula at the lower level; nothing but
    // the amount the data gives at another effect
    CHECK_EQ(AmountOf(19891, EFFECT_INDEX_0, 461, &level85, 85), 195);
    CHECK_EQ(AmountOf(19891, EFFECT_INDEX_0, 461, &level85, 84), 182);
    CHECK_EQ(AmountOf(19891, EFFECT_INDEX_0, 461, &level75, 85), 100);
    CHECK_EQ(AmountOf(19891, EFFECT_INDEX_0, 461, &level84, 85), 182);
    CHECK_EQ(AmountOf(19891, EFFECT_INDEX_1, 461, &level85, 85), 461);
    CHECK_EQ(AmountOf(19891, EFFECT_INDEX_2, 461, &level85, 85), 461);

    // Shadow Protection, the raid and the single aura: the same
    CHECK_EQ(AmountOf(79107, EFFECT_INDEX_0, 145, &level85, 85), 195);
    CHECK_EQ(AmountOf(79106, EFFECT_INDEX_0, 145, &level85, 84), 182);

    // Elemental Resistance and Aspect of the Wild
    CHECK_EQ(AmountOf(8185, EFFECT_INDEX_0, 30, &level85, 85), 195);
    CHECK_EQ(AmountOf(8185, EFFECT_INDEX_0, 30, &level85, 84), 182);
    CHECK_EQ(AmountOf(20043, EFFECT_INDEX_0, 45, &level85, 85), 195);
    CHECK_EQ(AmountOf(20043, EFFECT_INDEX_0, 45, &level75, 85), 100);

    // Blessing of Kings, Mark of the Wild and Embrace of the Shale Spider: the whole half, at effect 1 only (effect 0
    // is the stat percent, which stays the data's)
    for (uint32 spellId : { 79060u, 79061u, 79062u, 79063u, 90363u })
    {
        CHECK_EQ(AmountOf(spellId, EFFECT_INDEX_1, 269, &level85, 85), 97);
        CHECK_EQ(AmountOf(spellId, EFFECT_INDEX_1, 269, &level85, 84), 91);
        CHECK_EQ(AmountOf(spellId, EFFECT_INDEX_1, 269, &level75, 85), 50);
        CHECK_EQ(AmountOf(spellId, EFFECT_INDEX_0, 5, &level85, 85), 5);
    }

    // An aura with no caster keeps the amount its data gives, whatever the unit's level
    for (uint32 spellId : TABLE)
    {
        CHECK_EQ(AmountOf(spellId, EFFECT_INDEX_0, 61, NULL, 85), 61);
        CHECK_EQ(AmountOf(spellId, EFFECT_INDEX_1, 61, NULL, 85), 61);
    }

    // A spell outside the table is no row
    CHECK_EQ(AmountOf(79105, EFFECT_INDEX_0, 43, &level85, 85), 43);
}

TEST(SpellTables_HighestExclusiveIsTheHighestPositiveAmount)
{
    // No amount: nothing
    CHECK_EQ(Spells::HighestExclusive(NULL, 0), 0);

    // One amount, two (either order), three
    int32 const one[] = { 97 };
    CHECK_EQ(Spells::HighestExclusive(one, 1), 97);
    int32 const two[] = { 97, 195 };
    CHECK_EQ(Spells::HighestExclusive(two, 2), 195);
    int32 const twoBack[] = { 195, 97 };
    CHECK_EQ(Spells::HighestExclusive(twoBack, 2), 195);
    int32 const three[] = { 85, 97, 195 };
    CHECK_EQ(Spells::HighestExclusive(three, 3), 195);

    // A negative amount is no buff: it holds no place, alone or beside a positive one
    int32 const debuff[] = { -50 };
    CHECK_EQ(Spells::HighestExclusive(debuff, 1), 0);
    int32 const mixed[] = { -50, 97 };
    CHECK_EQ(Spells::HighestExclusive(mixed, 2), 97);
}

TEST(SpellTables_AnExclusiveEffectChangesWhatIsCarriedByTheDifferenceItMakes)
{
    // Applied alone: all of it, 97 for Mark of the Wild at level 85
    CHECK_EQ(Spells::ExclusiveChange(NULL, 0, 97, true), 97);

    // Applied under a higher one: nothing; passing a lower one: the part above it; beside an equal one: nothing
    int32 const shadowProtection[] = { 195 };
    CHECK_EQ(Spells::ExclusiveChange(shadowProtection, 1, 97, true), 0);
    int32 const racial[] = { 85 };
    CHECK_EQ(Spells::ExclusiveChange(racial, 1, 97, true), 12);
    CHECK_EQ(Spells::ExclusiveChange(racial, 1, 195, true), 110);
    int32 const equal[] = { 97 };
    CHECK_EQ(Spells::ExclusiveChange(equal, 1, 97, true), 0);

    // Taken off: the opposite of what it made when applied beside the same others
    CHECK_EQ(Spells::ExclusiveChange(NULL, 0, 97, false), -97);
    CHECK_EQ(Spells::ExclusiveChange(shadowProtection, 1, 97, false), 0);
    CHECK_EQ(Spells::ExclusiveChange(racial, 1, 97, false), -12);
    CHECK_EQ(Spells::ExclusiveChange(racial, 1, 195, false), -110);
    CHECK_EQ(Spells::ExclusiveChange(equal, 1, 97, false), 0);

    // The highest leaves and the next one stands: with 195 and 97 held, the 195's removal changes what is carried by
    // 97 - 195
    int32 const markOfTheWild[] = { 97 };
    CHECK_EQ(Spells::ExclusiveChange(markOfTheWild, 1, 195, false), -98);
    // A lower one's removal under it changes nothing
    int32 const shadow[] = { 195 };
    CHECK_EQ(Spells::ExclusiveChange(shadow, 1, 97, false), 0);

    // A walk: a racial 85, then Mark of the Wild 97, then Shadow Protection 195, then Mark off, then Shadow off, then
    // the racial off carries 85, 97, 195, 195, 85 and 0
    int32 carried = 0;
    carried += Spells::ExclusiveChange(NULL, 0, 85, true);
    CHECK_EQ(carried, 85);
    int32 const withRacial[] = { 85 };
    carried += Spells::ExclusiveChange(withRacial, 1, 97, true);
    CHECK_EQ(carried, 97);
    int32 const withRacialAndMark[] = { 85, 97 };
    carried += Spells::ExclusiveChange(withRacialAndMark, 2, 195, true);
    CHECK_EQ(carried, 195);
    int32 const markGoes[] = { 85, 195 };
    carried += Spells::ExclusiveChange(markGoes, 2, 97, false);
    CHECK_EQ(carried, 195);
    int32 const shadowGoes[] = { 85 };
    carried += Spells::ExclusiveChange(shadowGoes, 1, 195, false);
    CHECK_EQ(carried, 85);
    carried += Spells::ExclusiveChange(NULL, 0, 85, false);
    CHECK_EQ(carried, 0);

    // A negative amount carries in full, beside any other: +amount applied, -amount taken off
    int32 const buffs[] = { 195, 97 };
    CHECK_EQ(Spells::ExclusiveChange(buffs, 2, -50, true), -50);
    CHECK_EQ(Spells::ExclusiveChange(buffs, 2, -50, false), 50);
    CHECK_EQ(Spells::ExclusiveChange(NULL, 0, -50, true), -50);
    // and so does a zero, which changes nothing
    CHECK_EQ(Spells::ExclusiveChange(buffs, 2, 0, true), 0);
    CHECK_EQ(Spells::ExclusiveChange(buffs, 2, 0, false), 0);
}

TEST(SpellTables_BlessingOfKingsAndMarkOfTheWildAreTheSameStatBuffInEitherOrder)
{
    // A Kings aura (79062, 79063) against a Mark of the Wild aura (79060, 79061), each way round
    for (uint32 kings : { 79062u, 79063u })
    {
        for (uint32 mark : { 79060u, 79061u })
        {
            CHECK(Spells::SameStatRaidBuff(kings, mark));
            CHECK(Spells::SameStatRaidBuff(mark, kings));
        }
        // and against Embrace of the Shale Spider, the exotic pet's same buff
        CHECK(Spells::SameStatRaidBuff(kings, 90363));
        CHECK(Spells::SameStatRaidBuff(90363, kings));
    }
    for (uint32 mark : { 79060u, 79061u })
    {
        CHECK(Spells::SameStatRaidBuff(mark, 90363));
        CHECK(Spells::SameStatRaidBuff(90363, mark));
    }
    CHECK(!Spells::SameStatRaidBuff(90363, 90363));

    // each source's partners are the other two sources' auras, in table order; none for any other spell
    uint32 partners[4] = {};
    CHECK_EQ(Spells::StatRaidBuffPartners(90363, partners), 4u);
    CHECK_EQ(partners[0], 79062u);
    CHECK_EQ(partners[1], 79063u);
    CHECK_EQ(partners[2], 79060u);
    CHECK_EQ(partners[3], 79061u);
    CHECK_EQ(Spells::StatRaidBuffPartners(79063, partners), 3u);
    CHECK_EQ(partners[0], 79060u);
    CHECK_EQ(partners[1], 79061u);
    CHECK_EQ(partners[2], 90363u);
    CHECK_EQ(Spells::StatRaidBuffPartners(79105, partners), 0u);

    // Two of one buff, a spell beside itself and the other raid buffs are no such pair: the two Kings, the two Marks, a
    // Kings beside itself, and each against Power Word: Fortitude, Might, Shadow Protection and the two Brilliances;
    // the cast spells, which hold no aura, and ids no table holds
    CHECK(!Spells::SameStatRaidBuff(79062, 79063));
    CHECK(!Spells::SameStatRaidBuff(79063, 79062));
    CHECK(!Spells::SameStatRaidBuff(79060, 79061));
    CHECK(!Spells::SameStatRaidBuff(79061, 79060));
    CHECK(!Spells::SameStatRaidBuff(79062, 79062));
    CHECK(!Spells::SameStatRaidBuff(79061, 79061));
    for (uint32 other : { 79104u, 79105u, 79101u, 79102u, 79106u, 79107u, 79057u, 79058u, 79039u, 79038u,
                          1126u, 20217u, 0u })
    {
        CHECK(!Spells::SameStatRaidBuff(79062, other));
        CHECK(!Spells::SameStatRaidBuff(other, 79063));
        CHECK(!Spells::SameStatRaidBuff(79060, other));
        CHECK(!Spells::SameStatRaidBuff(other, 79061));
    }
}

TEST(SpellTables_TheNoStackRuleLetsKingsMarkOfTheWildAndTheShaleSpiderReplaceEachOtherAndNoOtherRaidBuff)
{
    // Rows of the client's ids with no icon, class options or effects: the generic rules answer false for any two of
    // them, so that only the table can make a pair of them true.
    uint32 const rowIds[] = { 79060, 79061, 79062, 79063, 79105, 79102, 79107, 90363, 72586 };
    static ServerSpell rows[9];
    for (std::size_t i = 0; i < 9; ++i)
    {
        SpellEntry& row = rows[i].Entry();
        row.ID = rowIds[i];
        sSpellStore.SetEntry(rowIds[i], &row);
    }

    for (uint32 kings : { 79062u, 79063u })
    {
        for (uint32 mark : { 79060u, 79061u })
        {
            CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kings, mark));
            CHECK(sSpellMgr.IsNoStackSpellDueToSpell(mark, kings));
        }
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kings, 90363));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(90363, kings));
    }
    for (uint32 mark : { 79060u, 79061u })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(mark, 90363));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(90363, mark));
    }
    // the drums' Forgotten Kings is the same buff as each of the three, and no other's
    for (uint32 full : { 79060u, 79061u, 79062u, 79063u, 90363u })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(72586, full));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(full, 72586));
    }
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(72586, 79105));
    // the other raid buffs stand beside both
    for (uint32 other : { 79105u, 79102u, 79107u })
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(79063, other));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(other, 79063));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(79061, other));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(other, 79061));
    }

    for (uint32 spellId : rowIds)
    {
        sSpellStore.SetEntry(spellId, NULL);
    }
    CHECK(sSpellStore.LookupEntry(79063) == NULL);
}

TEST(SpellTables_TheRaidStatBuffAurasAreTheRaidIdsOfTheRaidBuffTable)
{
    // Each row of RaidBuffTable names its cast spell, its single-target aura and its raid aura; only the raid aura is
    // one the raid fill takes no pets for
    std::set<uint32> raid;
    for (RaidBuffSpells const& buff : RaidBuffTable())
    {
        CHECK(Spells::IsRaidStatBuffAura(buff.raidSpellId));
        CHECK(!Spells::IsRaidStatBuffAura(buff.singleSpellId));
        CHECK(!Spells::IsRaidStatBuffAura(buff.castSpellId));
        raid.insert(buff.raidSpellId);
    }
    CHECK_EQ(raid.size(), std::size_t(7));

    // and no other id is one
    std::set<uint32> found;
    for (uint32 spellId = 0; spellId < 100000; ++spellId)
    {
        if (Spells::IsRaidStatBuffAura(spellId))
        {
            found.insert(spellId);
        }
    }
    CHECK(found == raid);

    // the seven: Fortitude, Shadow Protection, Mark of the Wild, Arcane Brilliance, Dalaran Brilliance, Might, Kings
    for (uint32 spellId : { 79105u, 79107u, 79061u, 79058u, 79038u, 79102u, 79063u })
    {
        CHECK(Spells::IsRaidStatBuffAura(spellId));
    }
    // an area aura of the paladin (Devotion Aura, Resistance Aura) keeps its pets, as do the single-target auras
    for (uint32 spellId : { 465u, 19891u, 79104u, 79060u, 79062u, 0u })
    {
        CHECK(!Spells::IsRaidStatBuffAura(spellId));
    }
}
