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

/// Tests of the warlock's damage-over-time files: affliction/BaneOfAgony.cpp, affliction/DrainLife.cpp,
/// affliction/DrainSoul.cpp (its tick row), destruction/FelFlame.cpp and destruction/Incinerate.cpp: the rows they
/// register, in the game's table too; Bane of Agony's ramp in elevenths over its twelve ticks and, with the glyph,
/// fourteen, and its tick row run on a real aura at each tick; the tick of Drain Life that heals; Drain Soul's execute
/// at each tick, at 25 and 26 percent of the victim's health; the time Fel Flame adds to the holders of his own
/// Immolate and Unstable Affliction, up to their whole duration; Incinerate's sixth on an Immolated target; and a
/// creature's crit chance from an all-crit aura. Rows run on bare Creatures (update fields allocated; no world, map,
/// template or AI) wherever they cast nothing. A row that casts the heal of Drain Life needs a world: scenario 1312
/// records it in play.

#include "TestHarness.h"
#include "spells/classes/warlock/affliction/BaneOfAgony.h"
#include "spells/classes/warlock/affliction/DrainLife.h"
#include "spells/classes/warlock/affliction/DrainSoul.h"
#include "spells/classes/warlock/destruction/FelFlame.h"
#include "spells/classes/warlock/destruction/Incinerate.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

#include <cstddef>
#include <cstdint>

namespace
{
    uint32 const BANE_OF_AGONY = 980;
    uint32 const DRAIN_LIFE = 689;
    uint32 const DRAIN_LIFE_SOULBURN = 89420;
    uint32 const DRAIN_LIFE_HEAL = 89653;
    uint32 const DRAIN_SOUL = 1120;
    uint32 const FEL_FLAME = 77799;
    uint32 const IMMOLATE = 348;
    uint32 const UNSTABLE_AFFLICTION = 30108;
    uint32 const INCINERATE = 29722;

    // Spells of the tests' own, with the rows that matter to each as the client's data holds them: a periodic damage aura
    // of 24 s every 2 s (Agony's), Drain Soul's third effect (25), Fel Flame's second (6) and an all-crit aura (7).
    uint32 const AGONY_ROW = 3000021;
    uint32 const EXECUTE_ROW = 3000022;
    uint32 const FLAME_ROW = 3000023;
    uint32 const CRIT_ROW = 3000024;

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
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
            }

            // Puts `holder` in the holder map under `spellId`, as Unit::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
            }

            // His critical chance at a melee swing at `victim`.
            float SwingCrit(Unit const* victim) const
            {
                return GetUnitCriticalChance(BASE_ATTACK, victim);
            }
    };

    // A creature that holds an all-crit aura on the per-type list the engine reads it from, from a holder made through
    // its constructor; it deletes the holder when it goes.
    class AllCritCreature : public BareCreature
    {
        public:
            AllCritCreature() : m_holder(NULL) {}

            ~AllCritCreature()
            {
                Drop();
            }

            // Holds `spell`'s effect 0, a SPELL_AURA_MOD_ALL_CRIT_CHANCE aura.
            void Hold(SpellEntry const* spell)
            {
                m_holder = new SpellAuraHolder(spell, this, NULL, NULL, NULL);
                m_holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, NULL, m_holder, this), EFFECT_INDEX_0);
                AddAuraToModList(m_holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
            }

            void Drop()
            {
                m_auras.ByType(SPELL_AURA_MOD_ALL_CRIT_CHANCE).clear();
                delete m_holder;
                m_holder = NULL;
            }

        private:
            SpellAuraHolder* m_holder;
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

    // A spell's records in the spell, effect and duration stores, kept alive for the rest of the run.
    struct StoredSpell
    {
        ServerSpell spell;
        SpellDurationEntry duration;
        SpellEffectEntry effect;
    };

    // Puts `spellId` into the stores once: its effect 0 of kind `effectKind` and aura `auraKind`, `basePoints`, ticking
    // every `period` ms, and a duration row of its own id of `duration` ms.
    SpellEntry const* Store(StoredSpell& row, uint32 spellId, uint32 effectKind, uint32 auraKind, int32 basePoints,
                            uint32 period, int32 duration)
    {
        if (row.spell.Entry().ID == spellId)
        {
            return &row.spell.Entry();
        }
        row.duration.ID = spellId;
        row.duration.Duration[0] = duration;
        row.duration.Duration[1] = 0;
        row.duration.Duration[2] = duration;
        sSpellDurationStore.SetEntry(spellId, &row.duration);
        row.spell.Entry().ID = spellId;
        row.spell.Entry().DurationIndex = spellId;
        row.effect = SpellEffectEntry();
        row.effect.SpellID = spellId;
        row.effect.EffectIndex = EFFECT_INDEX_0;
        row.effect.Effect = effectKind;
        row.effect.EffectAura = auraKind;
        row.effect.EffectBasePoints = basePoints;
        row.effect.EffectAuraPeriod = period;
        row.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(spellId, &row.spell.Entry());
        AddSpellEffectEntry(&row.effect);
        return &row.spell.Entry();
    }

    // The ticks Bane of Agony ramps, for a middle tick of 1100: a tenth under it, level with it and a tenth over it.
    uint32 const MIDDLE = 1100;
    uint32 const WEAK = 1000;
    uint32 const STRONG = 1200;

    // A holder of Agony's row on `target` with an aura loaded as saved so that it has made `ticks` ticks of its twelve
    // (fourteen with `glyph`: 28 s whole), a tick every 2 s.
    SpellAuraHolder* AgonyAfter(SpellEntry const* spell, BareCreature& target, uint32 ticks, bool glyph)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
        int32 basePoints = int32(MIDDLE);
        holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &basePoints, holder, &target), EFFECT_INDEX_0);
        int32 const whole = glyph ? 28000 : 24000;
        holder->SetAuraMaxDuration(whole);
        holder->SetAuraDuration(whole - 2000 * int32(ticks));
        holder->GetAuraByEffectIndex(EFFECT_INDEX_0)->SetLoadedState(int32(MIDDLE), 2000);
        return holder;
    }

    // What Agony's row leaves a tick of `amount` at, for the aura `holder` holds at effect 0.
    uint32 AgonyTickOf(SpellAuraHolder& holder, BareCreature& target, SpellEntry const& spell, uint32 amount)
    {
        uint32 tick = amount;
        PeriodicTickContext ctx(target, NULL, spell, EFFECT_INDEX_0, AuraHandle(holder), tick, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_AGONY, ctx).IsContinue());
        return tick;
    }

    // A holder of `spellId` on `target`, cast by `caster`, `whole` ms whole with `left` left, put in the map.
    SpellAuraHolder* Hold(uint32 spellId, BareCreature& target, BareCreature& caster, int32 whole, int32 left)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &caster, NULL, NULL);
        holder->SetAuraMaxDuration(whole);
        holder->SetAuraDuration(left);
        target.HoldAura(spellId, *holder);
        return holder;
    }

    uint32 const HELD[] = { IMMOLATE, UNSTABLE_AFFLICTION };
    ServerSpell s_held[2];

    // Puts the two damage over time spells into the spell store, with only their ids.
    void StoreHeld()
    {
        for (uint32 i = 0; i < 2; ++i)
        {
            s_held[i].Entry().ID = HELD[i];
            sSpellStore.SetEntry(HELD[i], &s_held[i].Entry());
        }
    }

    // Takes them out of the spell store again.
    void ForgetHeld()
    {
        for (uint32 spellId : HELD)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // A spell effect row of `spellId` at effect `index` with `basePoints`, kept in `row`, in the effect table.
    void StoreEffect(SpellEffectEntry& row, uint32 spellId, SpellEffectIndex index, int32 basePoints)
    {
        row = SpellEffectEntry();
        row.SpellID = spellId;
        row.EffectIndex = index;
        row.EffectBasePoints = basePoints;
        AddSpellEffectEntry(&row);
    }
}

TEST(WarlockDots_TheFilesHoldTheirRowsInTheGame)
{
    // Bane of Agony: the periodic-tick row of 980; Drain Life: that of 689 and of 89420; Fel Flame: the after-hit row of
    // 77799; Incinerate: the effect-value row of 29722; Drain Soul's rows are WarlockShardsTest's. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterBaneOfAgony(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterDrainLife(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterFelFlame(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterIncinerate(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { BANE_OF_AGONY, DRAIN_LIFE, DRAIN_LIFE_SOULBURN })
    {
        CHECK(registry.Find<PeriodicTickHook>(spellId) != NULL);
        CHECK(game.Find<PeriodicTickHook>(spellId) == registry.Find<PeriodicTickHook>(spellId));
    }
    CHECK(registry.Find<AfterHitHook>(FEL_FLAME) != NULL);
    CHECK(game.Find<AfterHitHook>(FEL_FLAME) == registry.Find<AfterHitHook>(FEL_FLAME));
    CHECK(registry.Find<EffectValueHook>(INCINERATE) != NULL);
    CHECK(game.Find<EffectValueHook>(INCINERATE) == registry.Find<EffectValueHook>(INCINERATE));

    // One body for both ids of Drain Life.
    CHECK(registry.Find<PeriodicTickHook>(DRAIN_LIFE) == registry.Find<PeriodicTickHook>(DRAIN_LIFE_SOULBURN));

    // The heal and the spells the rows name hold no row of these hooks.
    for (uint32 spellId : { DRAIN_LIFE_HEAL, IMMOLATE, UNSTABLE_AFFLICTION, INCINERATE, FEL_FLAME })
    {
        CHECK(game.Find<PeriodicTickHook>(spellId) == NULL);
    }
    CHECK(game.Find<EffectValueHook>(FEL_FLAME) == NULL);
    CHECK(game.Find<AfterHitHook>(INCINERATE) == NULL);
}

TEST(WarlockDots_AgonyTicksBuildUpInElevenths)
{
    // Ticks 1 to 4 a tenth under the middle tick (10/11), 5 to 8 the middle one, 9 on a tenth over (12/11); tick 0, not
    // counted yet, is the middle one.
    CHECK_EQ(Warlock::BaneOfAgonyElevenths(0), uint32(11));
    for (uint32 tick = 1; tick <= 4; ++tick)
    {
        CHECK_EQ(Warlock::BaneOfAgonyElevenths(tick), uint32(10));
    }
    for (uint32 tick = 5; tick <= 8; ++tick)
    {
        CHECK_EQ(Warlock::BaneOfAgonyElevenths(tick), uint32(11));
    }
    for (uint32 tick = 9; tick <= 14; ++tick)
    {
        CHECK_EQ(Warlock::BaneOfAgonyElevenths(tick), uint32(12));
    }
    CHECK_EQ(Warlock::BaneOfAgonyElevenths(1000), uint32(12));

    // The middle tick 1100: 1000, 1100 and 1200.
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 1), WEAK);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 4), WEAK);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 5), MIDDLE);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 8), MIDDLE);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 9), STRONG);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 12), STRONG);
    CHECK_EQ(Warlock::BaneOfAgonyTick(0, 3), uint32(0));
}

TEST(WarlockDots_AgonyRampMatchesTheSniffsTwoRunsToAPoint)
{
    // The retail 4.3.4 sniff's runs: 442, 487, 532 and 747, 822, 897. The weak and strong ticks of a run's middle tick
    // come within a point of its weak and strong ticks (the fraction is cut off).
    auto within = [](uint32 got, uint32 want) { return got + 1 >= want && got <= want + 1; };
    CHECK(within(Warlock::BaneOfAgonyTick(487, 1), 442));
    CHECK(within(Warlock::BaneOfAgonyTick(487, 9), 532));
    CHECK(within(Warlock::BaneOfAgonyTick(822, 1), 747));
    CHECK(within(Warlock::BaneOfAgonyTick(822, 9), 897));
    CHECK_EQ(Warlock::BaneOfAgonyTick(487, 5), uint32(487));
    CHECK_EQ(Warlock::BaneOfAgonyTick(822, 5), uint32(822));
}

TEST(WarlockDots_AgonyTwelveTicksAddUpToTwelveMiddleTicksAndTheGlyphsTicksAreStrong)
{
    // Twelve ticks of a middle tick of 1100: 4 x 1000 + 4 x 1100 + 4 x 1200, as 12 x 1100, the last over the first 1.2.
    uint32 total = 0;
    for (uint32 tick = 1; tick <= 12; ++tick)
    {
        total += Warlock::BaneOfAgonyTick(MIDDLE, tick);
    }
    CHECK_EQ(total, 12 * MIDDLE);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 12) * 10, Warlock::BaneOfAgonyTick(MIDDLE, 1) * 12);

    // With Glyph of Bane of Agony the aura makes fourteen: the two it adds are strong ones.
    uint32 glyphTotal = total;
    for (uint32 tick = 13; tick <= 14; ++tick)
    {
        CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, tick), STRONG);
        glyphTotal += Warlock::BaneOfAgonyTick(MIDDLE, tick);
    }
    CHECK_EQ(glyphTotal, 12 * MIDDLE + 2 * STRONG);

    // An amount that does not divide by 11 loses less than a point to each tick: twelve ticks stay within twelve points
    // of twelve middle ticks.
    uint32 sum = 0;
    for (uint32 tick = 1; tick <= 12; ++tick)
    {
        sum += Warlock::BaneOfAgonyTick(487, tick);
    }
    CHECK(sum <= 12 * 487 && sum + 12 >= 12 * 487);
}

TEST(WarlockDots_AgonyRowScalesTheTickByTheNumberOfTheTickTheAuraMakes)
{
    // A periodic damage aura at effect 0, 24 s every 2 s, loaded as saved at each tick of the run: the aura's own count
    // is the tick's number, and the row leaves the tick at the ramp of that number.
    static StoredSpell row;
    SpellEntry const* spell = Store(row, AGONY_ROW, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DAMAGE, 1, 2000, 24000);
    BareCreature target;
    uint32 total = 0;
    for (uint32 tick = 1; tick <= 12; ++tick)
    {
        SpellAuraHolder* holder = AgonyAfter(spell, target, tick, false);
        CHECK_EQ(AuraHandle(*holder).Ticks(EFFECT_INDEX_0), tick);
        uint32 const dealt = AgonyTickOf(*holder, target, *spell, MIDDLE);
        CHECK_EQ(dealt, Warlock::BaneOfAgonyTick(MIDDLE, tick));
        total += dealt;
        delete holder;
    }
    CHECK_EQ(total, 12 * MIDDLE);

    // The glyph's holder is 28 s whole and ticks fourteen times: its last two are strong.
    for (uint32 tick = 13; tick <= 14; ++tick)
    {
        SpellAuraHolder* holder = AgonyAfter(spell, target, tick, true);
        CHECK_EQ(AuraHandle(*holder).Ticks(EFFECT_INDEX_0), tick);
        CHECK_EQ(AgonyTickOf(*holder, target, *spell, MIDDLE), STRONG);
        delete holder;
    }

    // A dummy tick and a tick of another effect are left as they are.
    SpellAuraHolder* holder = AgonyAfter(spell, target, 1, false);
    uint32 tick = MIDDLE;
    PeriodicTickContext dummy(target, NULL, *spell, EFFECT_INDEX_0, AuraHandle(*holder), tick, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_AGONY, dummy).IsContinue());
    CHECK_EQ(tick, MIDDLE);
    PeriodicTickContext other(target, NULL, *spell, EFFECT_INDEX_1, AuraHandle(*holder), tick, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_AGONY, other).IsContinue());
    CHECK_EQ(tick, MIDDLE);
    delete holder;
}

TEST(WarlockDots_DrainLifeHealsAtEveryTickOfItsDamageEffectThatDealsDamage)
{
    // The first effect, no dummy tick, damage above 0 and a caster found: the heal. Any other effect, a dummy tick, a
    // tick of 0 or no caster: none.
    CHECK(Warlock::DrainLifeHeals(EFFECT_INDEX_0, false, 1, true));
    CHECK(Warlock::DrainLifeHeals(EFFECT_INDEX_0, false, 5000, true));
    CHECK(!Warlock::DrainLifeHeals(EFFECT_INDEX_0, false, 0, true));
    CHECK(!Warlock::DrainLifeHeals(EFFECT_INDEX_0, true, 5000, true));
    CHECK(!Warlock::DrainLifeHeals(EFFECT_INDEX_0, false, 5000, false));
    CHECK(!Warlock::DrainLifeHeals(EFFECT_INDEX_1, false, 5000, true));
    CHECK(!Warlock::DrainLifeHeals(EFFECT_INDEX_2, false, 5000, true));

    // The rows leave the tick to the engine, and with no caster cast nothing (a cast needs a world, which these
    // creatures lack).
    BareCreature target;
    SpellRowStorage storage;
    HolderStorage holderStorage;
    for (uint32 spellId : { DRAIN_LIFE, DRAIN_LIFE_SOULBURN })
    {
        uint32 tick = 4321;
        PeriodicTickContext ctx(target, NULL, SpellRow(storage, spellId), EFFECT_INDEX_0,
                                AuraHandle(EmptyHolder(holderStorage)), tick, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(spellId, ctx).IsContinue());
        CHECK_EQ(tick, uint32(4321));
    }
}

TEST(WarlockDots_DrainSoulDoublesEachTickAtOrBelowTheThirdEffectsPercentOfTheVictimsHealth)
{
    // 25 percent of the victim's health and under: twice; over it: once. The compare is exact: 2500 of 10000 doubles,
    // 2501 does not.
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(25, 100, 25), uint32(2));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(26, 100, 25), uint32(1));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(24, 100, 25), uint32(2));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(0, 100, 25), uint32(2));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(100, 100, 25), uint32(1));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(2500, 10000, 25), uint32(2));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(2501, 10000, 25), uint32(1));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(2599, 10000, 25), uint32(1));

    // A victim with no maximum health, or a percent below 0, is left as it is.
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(0, 0, 25), uint32(1));
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(10, 100, -1), uint32(1));

    // The tick: the amount times the factor, held to the largest uint32.
    CHECK_EQ(Warlock::DrainSoulTick(1001, 25, 100, 25), uint32(2002));
    CHECK_EQ(Warlock::DrainSoulTick(1001, 26, 100, 25), uint32(1001));
    CHECK_EQ(Warlock::DrainSoulTick(0xFFFFFFFFu, 0, 100, 25), 0xFFFFFFFFu);
    CHECK_EQ(Warlock::DrainSoulTick(1001, 0, 0, 25), uint32(1001));

    // The row on a bare victim, whose spell's third effect holds the 25: a tick at 26 stays whole, and on the same
    // holder, once the victim has fallen to 25, the next tick doubles; a dummy tick and another effect's tick stay.
    static SpellEffectEntry third;
    StoreEffect(third, EXECUTE_ROW, EFFECT_INDEX_2, 25);
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, EXECUTE_ROW);
    BareCreature victim;
    victim.SetMaxHealth(100);
    HolderStorage holderStorage;
    AuraHandle const holder(EmptyHolder(holderStorage));

    victim.SetHealth(26);
    uint32 before = 1001;
    PeriodicTickContext atHigh(victim, NULL, row, EFFECT_INDEX_0, holder, before, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, atHigh).IsContinue());
    CHECK_EQ(before, uint32(1001));

    victim.SetHealth(25);
    uint32 after = 1001;
    PeriodicTickContext atLow(victim, NULL, row, EFFECT_INDEX_0, holder, after, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, atLow).IsContinue());
    CHECK_EQ(after, uint32(2002));

    uint32 dummyTick = 1001;
    PeriodicTickContext dummy(victim, NULL, row, EFFECT_INDEX_0, holder, dummyTick, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, dummy).IsContinue());
    CHECK_EQ(dummyTick, uint32(1001));

    uint32 otherEffect = 1001;
    PeriodicTickContext other(victim, NULL, row, EFFECT_INDEX_1, holder, otherEffect, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(DRAIN_SOUL, other).IsContinue());
    CHECK_EQ(otherEffect, uint32(1001));
}

TEST(WarlockDots_FelFlameAddsSixSecondsToHisOwnImmolateAndUnstableAfflictionUpToTheirWholeDuration)
{
    CHECK_EQ(Warlock::FelFlameMilliseconds(6), 6000);
    CHECK_EQ(Warlock::FelFlameMilliseconds(0), 0);
    CHECK_EQ(Warlock::FelFlameMilliseconds(-6), 0);

    // His Immolate with 8 s of 15 s left (14 s after), his Unstable Affliction with 10 s left (15 s: the cap, not 16),
    // and another warlock's Immolate on the same target, left as it is.
    static SpellEffectEntry second;
    StoreEffect(second, FLAME_ROW, EFFECT_INDEX_1, 6);
    StoreHeld();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, FLAME_ROW);
    BareCreature warlock;
    warlock.Be(2961, 500001);
    BareCreature other;
    other.Be(2961, 500002);
    BareCreature target;
    target.Be(50249, 500003);
    SpellAuraHolder* immolate = Hold(IMMOLATE, target, warlock, 15000, 8000);
    SpellAuraHolder* affliction = Hold(UNSTABLE_AFFLICTION, target, warlock, 15000, 10000);
    SpellAuraHolder* theirs = Hold(IMMOLATE, target, other, 15000, 8000);

    AfterHitContext ctx(warlock, target, row, 1234, false, 0, 0, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(FEL_FLAME, ctx).IsContinue());
    CHECK_EQ(immolate->GetAuraDuration(), int32(14000));
    CHECK_EQ(affliction->GetAuraDuration(), int32(15000));
    CHECK_EQ(theirs->GetAuraDuration(), int32(8000));
    CHECK_EQ(immolate->GetAuraMaxDuration(), int32(15000));
    CHECK_EQ(affliction->GetAuraMaxDuration(), int32(15000));

    // A heal of that spell lengthens nothing.
    immolate->SetAuraDuration(8000);
    AfterHitContext heal(warlock, target, row, 1234, false, 0, 0, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(FEL_FLAME, heal).IsContinue());
    CHECK_EQ(immolate->GetAuraDuration(), int32(8000));

    // A target with neither of his holders is left as it is.
    BareCreature bare;
    bare.Be(50249, 500004);
    AfterHitContext none(warlock, bare, row, 1234, false, 0, 0, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(FEL_FLAME, none).IsContinue());

    delete immolate;
    delete affliction;
    delete theirs;
    ForgetHeld();
}

TEST(WarlockDots_IncinerateAddsASixthOfItsValueOnAnImmolatedTarget)
{
    // 1000 and a sixth: 1166 (the fraction cut off); 600: 700; 5: 5 (a sixth of 5 is 0); nothing for a target without
    // Immolate, and a value of 0 or less stays.
    CHECK_EQ(Warlock::IncinerateValue(1000, true), 1166);
    CHECK_EQ(Warlock::IncinerateValue(600, true), 700);
    CHECK_EQ(Warlock::IncinerateValue(5, true), 5);
    CHECK_EQ(Warlock::IncinerateValue(1000, false), 1000);
    CHECK_EQ(Warlock::IncinerateValue(0, true), 0);
    CHECK_EQ(Warlock::IncinerateValue(-60, true), -60);

    // The row on a bare target that holds Immolate of any warlock's: the first effect's value grows by its sixth; the
    // second effect's, a target with none and a hit with no target are left.
    StoreHeld();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, INCINERATE);
    BareCreature warlock;
    warlock.Be(2961, 500011);
    BareCreature other;
    other.Be(2961, 500012);
    BareCreature clean;
    clean.Be(50249, 500013);
    BareCreature burning;
    burning.Be(50249, 500014);
    SpellAuraHolder* immolate = Hold(IMMOLATE, burning, other, 15000, 9000);

    int32 value = 600;
    EffectValueContext hit(warlock, &burning, row, EFFECT_INDEX_0, value);
    CHECK(SpellHandlerRegistry::Game().Dispatch<EffectValueHook>(INCINERATE, hit).IsContinue());
    CHECK_EQ(value, 700);

    value = 600;
    EffectValueContext second(warlock, &burning, row, EFFECT_INDEX_1, value);
    CHECK(SpellHandlerRegistry::Game().Dispatch<EffectValueHook>(INCINERATE, second).IsContinue());
    CHECK_EQ(value, 600);

    value = 600;
    EffectValueContext cleanHit(warlock, &clean, row, EFFECT_INDEX_0, value);
    CHECK(SpellHandlerRegistry::Game().Dispatch<EffectValueHook>(INCINERATE, cleanHit).IsContinue());
    CHECK_EQ(value, 600);

    value = 600;
    EffectValueContext noTarget(warlock, NULL, row, EFFECT_INDEX_0, value);
    CHECK(SpellHandlerRegistry::Game().Dispatch<EffectValueHook>(INCINERATE, noTarget).IsContinue());
    CHECK_EQ(value, 600);

    delete immolate;
    ForgetHeld();
}

TEST(WarlockDots_ACreatureCritsWithItsAllCritAura)
{
    // A creature's melee crit is 5 percent and what its all-crit aura (7) adds: 12; a creature with none stays at 5.
    static StoredSpell row;
    SpellEntry const* spell = Store(row, CRIT_ROW, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_ALL_CRIT_CHANCE, 7, 0, 0);
    BareCreature victim;
    BareCreature plain;
    CHECK_EQ(plain.SwingCrit(&victim), 5.0f);
    AllCritCreature crit;
    CHECK_EQ(crit.SwingCrit(&victim), 5.0f);
    crit.Hold(spell);
    CHECK_EQ(crit.SwingCrit(&victim), 12.0f);
    crit.Drop();
    CHECK_EQ(crit.SwingCrit(&victim), 5.0f);
}
