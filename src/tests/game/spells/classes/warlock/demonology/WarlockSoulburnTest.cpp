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

/// Tests of the warlock's Soulburn files: demonology/Soulburn.cpp, demonology/SummonDemon.cpp,
/// destruction/SoulFire.cpp, demonology/Healthstone.cpp and demonology/DemonicCircle.cpp: the rows they register, in
/// the game's table too; Soulburn's use-up (held, not held) and the companion aura that goes with it however it
/// leaves; the base health a Healthstone heals from, read at levels 80 and 85, and the percents of it; the 79437
/// amount; the circle's range rule at its edge; and the rows run on bare Creatures (update fields allocated; no world,
/// map, template or AI) wherever they cast nothing. A row that would cast or move the warlock needs a world and a
/// player, which no unit test has: scenarios 1306 to 1308 record the Soulburn use-ups, the Healthstone and the circle in
/// play.

#include "support/TestHarness.h"
#include "spells/classes/warlock/demonology/DemonicCircle.h"
#include "spells/classes/warlock/demonology/Healthstone.h"
#include "spells/classes/warlock/demonology/Soulburn.h"
#include "spells/classes/warlock/demonology/SummonDemon.h"
#include "spells/classes/warlock/destruction/SoulFire.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <cstdint>

namespace
{
    uint32 const SOULBURN = 74434;
    uint32 const SOULBURN_DUMMY = 93312;
    uint32 const SUMMONS[] = { 688, 697, 712, 691, 30146 };
    uint32 const SOUL_FIRE = 6353;
    uint32 const HEALTHSTONE = 6262;
    uint32 const SOULBURN_HEALTH = 79437;
    uint32 const CIRCLE_SUMMON = 48018;
    uint32 const CIRCLE_TELEPORT = 48020;
    uint32 const CIRCLE_REACH = 62388;
    uint32 const EMPOWERED_IMP = 47283;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // The holders HoldAura put in the map and the engine did not remove are the test's own, and leave the
            // map first.
            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His level and maximum health.
            void Stand(uint32 level, uint32 maxHealth)
            {
                SetUInt32Value(UNIT_FIELD_LEVEL, level);
                SetUInt32Value(UNIT_FIELD_MAXHEALTH, maxHealth);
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

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the contexts.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // The auras the tests hold, with only their ids in the spell store.
    uint32 const STORED[] = { SOULBURN, SOULBURN_DUMMY, CIRCLE_SUMMON, CIRCLE_REACH, EMPOWERED_IMP };
    ServerSpell s_rows[5];

    // Puts the spells into the spell store.
    void StoreRows()
    {
        for (uint32 i = 0; i < 5; ++i)
        {
            s_rows[i].Entry().ID = STORED[i];
            sSpellStore.SetEntry(STORED[i], &s_rows[i].Entry());
        }
    }

    // Takes them out of the spell store again.
    void ForgetRows()
    {
        for (uint32 spellId : STORED)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // A holder of `spellId`, from the store, cast by `target` on itself, put in its map.
    void Hold(uint32 spellId, BareCreature& target)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &target, NULL, NULL);
        target.HoldAura(spellId, *holder);
    }

    // The effects the rows read, as the client's data holds them: Healthstone's effect 0, a heal of 45 (percent), and
    // Soulburn: Healthstone's effect 0, 20 (percent).
    void StoreEffects()
    {
        static SpellEffectEntry heal, boost;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;

        heal = SpellEffectEntry();
        heal.SpellID = HEALTHSTONE;
        heal.EffectIndex = EFFECT_INDEX_0;
        heal.Effect = SPELL_EFFECT_HEAL;
        heal.EffectBasePoints = 45;
        heal.ImplicitTarget_0 = TARGET_SELF;
        AddSpellEffectEntry(&heal);

        boost = SpellEffectEntry();
        boost.SpellID = SOULBURN_HEALTH;
        boost.EffectIndex = EFFECT_INDEX_0;
        boost.Effect = SPELL_EFFECT_APPLY_AURA;
        boost.EffectAura = SPELL_AURA_MOD_INCREASE_HEALTH;
        boost.EffectBasePoints = 20;
        boost.ImplicitTarget_0 = TARGET_SELF;
        AddSpellEffectEntry(&boost);
    }

    struct GtRow
    {
        uint32 id;
        GtOCTBaseHPByClassEntry entry;
    };

    // Rows of gtOCTBaseHPByClass.dbc (15595), each at its row id (class - 1) x 100 + level - 1: the warlock (class 9) at
    // levels 1, 80, 84, 85, 86 and 100, the mage (class 8) at 85.
    GtRow s_hp[] =
    {
        { 800, { 23.0f } }, { 879, { 7164.0f } }, { 883, { 27324.0f } }, { 884, { 38184.0f } }, { 885, { 5297.0f } },
        { 899, { 7189.0f } },
        { 784, { 37113.0f } },
    };

    // Puts the rows into the player base health table, once.
    void SeedBaseHealth()
    {
        static bool seeded = false;
        if (seeded)
        {
            return;
        }
        seeded = true;
        for (GtRow& row : s_hp)
        {
            sGtOCTBaseHPByClassStore.SetEntry(row.id, &row.entry);
        }
    }

    // The effect-value row of Healthstone for `caster`, the effect's own value being `value`.
    int32 HealthstoneValue(BareCreature& caster, SpellEffectIndex index, int32 value)
    {
        SpellRowStorage row;
        EffectValueContext ctx(caster, &caster, SpellRow(row, HEALTHSTONE), index, value);
        CHECK(SpellHandlerRegistry::Game().Dispatch<EffectValueHook>(HEALTHSTONE, ctx).IsContinue());
        return value;
    }

    // The amount of effect `index` of Soulburn: Healthstone on `target`, the effect's own amount being `amount`.
    int32 BoostAmount(BareCreature& target, SpellEffectIndex index, int32 amount)
    {
        SpellRowStorage row;
        AuraAmountContext ctx(NULL, target, SpellRow(row, SOULBURN_HEALTH), index, amount);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOULBURN_HEALTH, ctx).IsContinue());
        return amount;
    }

    // The cast-start row of `spellId` for a cast of `caster`.
    void CastBegins(BareCreature& caster, uint32 spellId)
    {
        SpellRowStorage row;
        CastStartContext ctx(caster, SpellRow(row, spellId), NULL, 0);
        CHECK(SpellHandlerRegistry::Game().Dispatch<CastStartHook>(spellId, ctx).IsContinue());
    }
}

TEST(WarlockSoulburn_TheFilesHoldTheirSixteenRowsInTheGame)
{
    // Soulburn: the after-cast and aura-remove rows of 74434; the summons: five cast-start rows; Soul Fire: two;
    // Healthstone: effect-value and cast-start rows of 6262, the aura-amount row of 79437 and the dummy-effect row of
    // 6201 (WL28); the circle: the periodic-tick and aura-remove rows of 48018 and the after-cast row of 48020. No
    // default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterSoulburn(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterSummonDemon(registry), uint32(5));
    CHECK_EQ(Warlock::RegisterSoulFire(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterHealthstone(registry), uint32(4));
    CHECK_EQ(Warlock::RegisterDemonicCircle(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(16));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(CastStartHook::Key), std::size_t(7));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { SOULBURN, CIRCLE_TELEPORT })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) != NULL);
        CHECK(game.Find<AfterCastHook>(spellId) == registry.Find<AfterCastHook>(spellId));
    }
    for (uint32 spellId : { SOULBURN, CIRCLE_SUMMON })
    {
        CHECK(registry.Find<AuraRemoveHook>(spellId) != NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(spellId));
    }
    for (uint32 spellId : { SUMMONS[0], SUMMONS[1], SUMMONS[2], SUMMONS[3], SUMMONS[4], SOUL_FIRE, HEALTHSTONE })
    {
        CHECK(registry.Find<CastStartHook>(spellId) != NULL);
        CHECK(game.Find<CastStartHook>(spellId) == registry.Find<CastStartHook>(spellId));
    }
    // The five summons share one body and Healthstone has its own. Soul Fire's body is a copy of the summons' (both
    // only use Soulburn up), so a release link that folds identical functions (MSVC /OPT:ICF) gives both one address:
    // the two are not compared.
    for (uint32 spellId : SUMMONS)
    {
        CHECK(registry.Find<CastStartHook>(spellId) == registry.Find<CastStartHook>(SUMMONS[0]));
    }
    CHECK(registry.Find<CastStartHook>(HEALTHSTONE) != registry.Find<CastStartHook>(SOUL_FIRE));
    CHECK(registry.Find<CastStartHook>(HEALTHSTONE) != registry.Find<CastStartHook>(SUMMONS[0]));
    CHECK(game.Find<EffectValueHook>(HEALTHSTONE) == registry.Find<EffectValueHook>(HEALTHSTONE));
    CHECK(game.Find<AuraAmountHook>(SOULBURN_HEALTH) == registry.Find<AuraAmountHook>(SOULBURN_HEALTH));
    CHECK(game.Find<PeriodicTickHook>(CIRCLE_SUMMON) == registry.Find<PeriodicTickHook>(CIRCLE_SUMMON));

    // The companion, Teleport's aura, Drain Life's Soulburn spell and the speed aura hold no row of these files: the
    // files cast and remove the first two, Drain Life's use-up is the engine's, the speed aura is generic.
    for (uint32 spellId : { SOULBURN_DUMMY, CIRCLE_REACH, uint32(89420), uint32(79438) })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
        CHECK(registry.Find<AuraRemoveHook>(spellId) == NULL);
        CHECK(registry.Find<CastStartHook>(spellId) == NULL);
        CHECK(registry.Find<AuraAmountHook>(spellId) == NULL);
    }
}

TEST(WarlockSoulburn_AnUsedUpSoulburnTakesItsCompanionAndAnswersTrue)
{
    StoreRows();
    {
        BareCreature warlock;

        // Not held: false, and nothing is taken off him, the companion alone included.
        CHECK(!Warlock::ConsumeSoulburn(warlock));
        Hold(SOULBURN_DUMMY, warlock);
        CHECK(!Warlock::ConsumeSoulburn(warlock));
        CHECK(warlock.Auras().HasAura(SOULBURN_DUMMY));
        warlock.Auras().RemoveAurasDueToSpell(SOULBURN_DUMMY);

        // Held with its companion: true, and both go; the next call finds none.
        Hold(SOULBURN, warlock);
        Hold(SOULBURN_DUMMY, warlock);
        CHECK(Warlock::ConsumeSoulburn(warlock));
        CHECK(!warlock.Auras().HasAura(SOULBURN));
        CHECK(!warlock.Auras().HasAura(SOULBURN_DUMMY));
        CHECK(!Warlock::ConsumeSoulburn(warlock));

        // Held with no companion: true, and it goes.
        Hold(SOULBURN, warlock);
        CHECK(Warlock::ConsumeSoulburn(warlock));
        CHECK(!warlock.Auras().HasAura(SOULBURN));
    }
    ForgetRows();
}

TEST(WarlockSoulburn_TheCompanionGoesWheneverSoulburnLeavesHim)
{
    SpellHandlerRegistry registry;
    Warlock::RegisterSoulburn(registry);
    StoreRows();
    {
        BareCreature warlock;
        HolderStorage storage;
        SpellRowStorage row;

        // Every removal mode takes the companion with the aura: an expiry, a cancel, a dispel, a death, a replacement.
        for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL,
                                     AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_EXPIRE })
        {
            Hold(SOULBURN_DUMMY, warlock);
            AuraRemoveContext ctx(warlock, &warlock, SpellRow(row, SOULBURN), AuraHandle(EmptyHolder(storage)), mode);
            CHECK(registry.Dispatch<AuraRemoveHook>(SOULBURN, ctx).IsContinue());
            CHECK(!warlock.Auras().HasAura(SOULBURN_DUMMY));
        }

        // A removal when he holds no companion changes nothing.
        AuraRemoveContext none(warlock, &warlock, SpellRow(row, SOULBURN), AuraHandle(EmptyHolder(storage)), AURA_REMOVE_BY_EXPIRE);
        CHECK(registry.Dispatch<AuraRemoveHook>(SOULBURN, none).IsContinue());
        CHECK(!warlock.Auras().HasAura(SOULBURN_DUMMY));

        // Through the engine: the removal of Soulburn takes the companion with it.
        Hold(SOULBURN, warlock);
        Hold(SOULBURN_DUMMY, warlock);
        warlock.Auras().RemoveAurasDueToSpell(SOULBURN);
        CHECK(!warlock.Auras().HasAura(SOULBURN));
        CHECK(!warlock.Auras().HasAura(SOULBURN_DUMMY));
    }
    ForgetRows();
}

TEST(WarlockSoulburn_EachSummonAndSoulFireUseSoulburnUpWhenTheyBegin)
{
    StoreRows();
    {
        BareCreature warlock;
        for (uint32 spellId : { SUMMONS[0], SUMMONS[1], SUMMONS[2], SUMMONS[3], SUMMONS[4], SOUL_FIRE })
        {
            // Held: both go as the cast begins.
            Hold(SOULBURN, warlock);
            Hold(SOULBURN_DUMMY, warlock);
            CastBegins(warlock, spellId);
            CHECK(!warlock.Auras().HasAura(SOULBURN));
            CHECK(!warlock.Auras().HasAura(SOULBURN_DUMMY));

            // Not held: the companion alone stays, as it was.
            Hold(SOULBURN_DUMMY, warlock);
            CastBegins(warlock, spellId);
            CHECK(warlock.Auras().HasAura(SOULBURN_DUMMY));
            warlock.Auras().RemoveAurasDueToSpell(SOULBURN_DUMMY);
        }

        // Healthstone's cast start with no Soulburn held uses none and casts nothing (the held case casts 79437, which
        // scenario 1307 records).
        Hold(SOULBURN_DUMMY, warlock);
        CastBegins(warlock, HEALTHSTONE);
        CHECK(warlock.Auras().HasAura(SOULBURN_DUMMY));
        warlock.Auras().RemoveAurasDueToSpell(SOULBURN_DUMMY);
    }
    ForgetRows();
}

TEST(WarlockSoulburn_SoulFireWithEmpoweredImpHeldLeavesSoulburn)
{
    StoreRows();
    {
        BareCreature warlock;
        Hold(SOULBURN, warlock);
        Hold(SOULBURN_DUMMY, warlock);
        Hold(EMPOWERED_IMP, warlock);
        CastBegins(warlock, SOUL_FIRE);
        CHECK(warlock.Auras().HasAura(SOULBURN));
        CHECK(warlock.Auras().HasAura(SOULBURN_DUMMY));

        // With the buff gone the next Soul Fire uses Soulburn up.
        warlock.Auras().RemoveAurasDueToSpell(EMPOWERED_IMP);
        CastBegins(warlock, SOUL_FIRE);
        CHECK(!warlock.Auras().HasAura(SOULBURN));
        CHECK(!warlock.Auras().HasAura(SOULBURN_DUMMY));
    }
    ForgetRows();
}

TEST(WarlockSoulburn_TheClassBaseHealthIsTheTablesRowOfTheClassAtTheLevel)
{
    SeedBaseHealth();

    // The warlock's row at levels 80 and 85, and the rows on either side of 85.
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_WARLOCK, 80), uint32(7164));
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_WARLOCK, 85), uint32(38184));
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_WARLOCK, 84), uint32(27324));
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_WARLOCK, 86), uint32(5297));

    // Another class's row at the same level, level 0 reading the first row and a level past the table's last the last.
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_MAGE, 85), uint32(37113));
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_WARLOCK, 0), uint32(23));
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_WARLOCK, 1), uint32(23));
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_WARLOCK, 100), uint32(7189));
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_WARLOCK, 255), uint32(7189));

    // No class, a class past the table's last, and a row the table does not hold.
    CHECK_EQ(Warlock::ClassBaseHealth(0, 85), uint32(0));
    CHECK_EQ(Warlock::ClassBaseHealth(MAX_CLASSES, 85), uint32(0));
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_WARRIOR, 85), uint32(0));
    CHECK_EQ(Warlock::ClassBaseHealth(CLASS_WARLOCK, 50), uint32(0));
}

TEST(WarlockSoulburn_APercentOfHealthCutsTheFractionOff)
{
    // 45 percent of the level 85 and 80 bases: 17182.8 and 3223.8, whole.
    CHECK_EQ(Warlock::PercentOfHealth(38184, 45), uint32(17182));
    CHECK_EQ(Warlock::PercentOfHealth(7164, 45), uint32(3223));
    CHECK_EQ(Warlock::PercentOfHealth(100, 45), uint32(45));
    CHECK_EQ(Warlock::PercentOfHealth(0, 45), uint32(0));

    // 20 percent of a maximum health, and a percent that is 0 or below gives none.
    CHECK_EQ(Warlock::PercentOfHealth(52183, 20), uint32(10436));
    CHECK_EQ(Warlock::PercentOfHealth(52183, 0), uint32(0));
    CHECK_EQ(Warlock::PercentOfHealth(52183, -20), uint32(0));

    // A health close to the type's top keeps its percent: the product is reckoned in 64 bits.
    CHECK_EQ(Warlock::PercentOfHealth(4000000000u, 20), uint32(800000000));
    CHECK_EQ(Warlock::PercentOfHealth(4000000000u, 100), uint32(4000000000u));
}

TEST(WarlockSoulburn_TheHealthstoneHealsItsPercentOfTheCastersLevelBaseHealth)
{
    SeedBaseHealth();
    StoreEffects();
    BareCreature user;

    // Level 85: 45 percent of 38184; level 80: of 7164; whatever the effect's own value was.
    user.Stand(85, 1);
    CHECK_EQ(HealthstoneValue(user, EFFECT_INDEX_0, 45), int32(17183));
    CHECK_EQ(HealthstoneValue(user, EFFECT_INDEX_0, 46), int32(17183));
    user.Stand(80, 1);
    CHECK_EQ(HealthstoneValue(user, EFFECT_INDEX_0, 45), int32(3224));

    // Another effect keeps its value; so does a level the table holds no row of.
    user.Stand(85, 1);
    CHECK_EQ(HealthstoneValue(user, EFFECT_INDEX_1, 45), int32(45));
    CHECK_EQ(HealthstoneValue(user, EFFECT_INDEX_2, 7), int32(7));
    user.Stand(50, 1);
    CHECK_EQ(HealthstoneValue(user, EFFECT_INDEX_0, 45), int32(45));
}

TEST(WarlockSoulburn_TheBoostIsItsPercentOfTheMaximumHealthOfItsTarget)
{
    StoreEffects();
    BareCreature target;

    // Effect 0 of 79437 holds 20: a fifth of the maximum health he holds, whatever the amount was.
    target.Stand(85, 52183);
    CHECK_EQ(BoostAmount(target, EFFECT_INDEX_0, 20), int32(10436));
    CHECK_EQ(BoostAmount(target, EFFECT_INDEX_0, 21), int32(10436));
    target.Stand(85, 100);
    CHECK_EQ(BoostAmount(target, EFFECT_INDEX_0, 21), int32(20));
    target.Stand(85, 0);
    CHECK_EQ(BoostAmount(target, EFFECT_INDEX_0, 21), int32(0));

    // Another effect keeps its amount.
    target.Stand(85, 52183);
    CHECK_EQ(BoostAmount(target, EFFECT_INDEX_1, 5), int32(5));
}

TEST(WarlockSoulburn_TheCircleHoldsWithinItsRangeAndTheEdgeIsWithin)
{
    // The 40 yards of Teleport's range row: held at 39.9, at the edge and at the circle itself, not at 40.1.
    CHECK(Warlock::DemonicCircleHolds(39.9f, 40.0f));
    CHECK(Warlock::DemonicCircleHolds(40.0f, 40.0f));
    CHECK(Warlock::DemonicCircleHolds(0.0f, 40.0f));
    CHECK(!Warlock::DemonicCircleHolds(40.1f, 40.0f));
    CHECK(!Warlock::DemonicCircleHolds(45.0f, 40.0f));

    // The range is the maximum of the range row 48020 names: 40 here, 0 when the spell or the row is not held.
    CHECK_EQ(Warlock::DemonicCircleRange(), 0.0f);
    static SpellRangeEntry range;
    range = SpellRangeEntry();
    range.ID = 9991;
    range.RangeMax_0 = 40.0f;
    range.RangeMax_1 = 40.0f;
    sSpellRangeStore.SetEntry(9991, &range);
    CHECK_EQ(Warlock::DemonicCircleRange(), 0.0f);
    static ServerSpell teleport;
    teleport.Entry().ID = CIRCLE_TELEPORT;
    teleport.Entry().RangeIndex = 9991;
    sSpellStore.SetEntry(CIRCLE_TELEPORT, &teleport.Entry());
    CHECK_EQ(Warlock::DemonicCircleRange(), 40.0f);
    sSpellStore.SetEntry(CIRCLE_TELEPORT, NULL);
    sSpellRangeStore.SetEntry(9991, NULL);
    CHECK_EQ(Warlock::DemonicCircleRange(), 0.0f);
}

TEST(WarlockSoulburn_TheCircleTickDropsTheReachWhenNoCircleStandsAndTheSummonAuraTakesItOff)
{
    SpellHandlerRegistry registry;
    Warlock::RegisterDemonicCircle(registry);
    StoreRows();
    {
        BareCreature warlock;
        HolderStorage storage;
        SpellRowStorage row;
        uint32 amount = 0;

        // Effect 1 and a tick with no caster are the engine's.
        Hold(CIRCLE_REACH, warlock);
        PeriodicTickContext other(warlock, &warlock, SpellRow(row, CIRCLE_SUMMON), EFFECT_INDEX_1, AuraHandle(EmptyHolder(storage)), amount, true);
        CHECK(registry.Dispatch<PeriodicTickHook>(CIRCLE_SUMMON, other).IsContinue());
        PeriodicTickContext orphan(warlock, NULL, SpellRow(row, CIRCLE_SUMMON), EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)), amount, true);
        CHECK(registry.Dispatch<PeriodicTickHook>(CIRCLE_SUMMON, orphan).IsContinue());
        CHECK(warlock.Auras().HasAura(CIRCLE_REACH));

        // Effect 0 with no circle standing: the tick is the script's, and the reach goes.
        PeriodicTickContext tick(warlock, &warlock, SpellRow(row, CIRCLE_SUMMON), EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)), amount, true);
        CHECK(registry.Dispatch<PeriodicTickHook>(CIRCLE_SUMMON, tick).IsReturn());
        CHECK(!warlock.Auras().HasAura(CIRCLE_REACH));

        // The summon aura's removal, in every mode, takes the reach off; and through the engine.
        for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_EXPIRE })
        {
            Hold(CIRCLE_REACH, warlock);
            AuraRemoveContext ctx(warlock, &warlock, SpellRow(row, CIRCLE_SUMMON), AuraHandle(EmptyHolder(storage)), mode);
            CHECK(registry.Dispatch<AuraRemoveHook>(CIRCLE_SUMMON, ctx).IsContinue());
            CHECK(!warlock.Auras().HasAura(CIRCLE_REACH));
        }
        Hold(CIRCLE_SUMMON, warlock);
        Hold(CIRCLE_REACH, warlock);
        warlock.Auras().RemoveAurasDueToSpell(CIRCLE_SUMMON);
        CHECK(!warlock.Auras().HasAura(CIRCLE_SUMMON));
        CHECK(!warlock.Auras().HasAura(CIRCLE_REACH));
    }
    ForgetRows();
}

TEST(WarlockSoulburn_ATeleportWithNoCircleMovesNoOneAndUsesNoSoulburn)
{
    SpellHandlerRegistry registry;
    Warlock::RegisterDemonicCircle(registry);
    StoreRows();
    {
        BareCreature warlock;
        SpellRowStorage row;
        Hold(SOULBURN, warlock);
        Hold(SOULBURN_DUMMY, warlock);

        AfterCastContext ctx(warlock, SpellRow(row, CIRCLE_TELEPORT), 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
        CHECK(registry.Dispatch<AfterCastHook>(CIRCLE_TELEPORT, ctx).IsContinue());
        CHECK(warlock.Auras().HasAura(SOULBURN));
        CHECK(warlock.Auras().HasAura(SOULBURN_DUMMY));
    }
    ForgetRows();
}
