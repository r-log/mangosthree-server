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

/// Tests of the warlock's drain talents: affliction/DeathsEmbrace.cpp, affliction/SoulSiphon.cpp and the tick row of
/// affliction/DrainLife.cpp. The rows they register, in the game's table and the golden; the spells Death's Embrace
/// raises (the Shadow spells of the client's mask) and the effects Soul Siphon counts (the ruled list), as fixed-order
/// tables; the ranks read from the passive auras the warlock holds; the numbers read from the client's data (25, 4, 8, 12,
/// 1, 2, 3; 3, 6, 9, 18); the threshold at its boundary ("at or below"); the heal's percent; the two damage-done bodies on
/// bare Creatures (update fields allocated; no world, map, template or AI): a row raises only the spell it is keyed on, a
/// victim at or below 25% takes the rank's percent, Soul Siphon counts the warlock's own effects once each and holds the
/// cap; and the engine's low-health query, which no longer names Death's Embrace's scripts and keeps Molten Fury's
/// (SpellScriptHooksTest reads the query with the auras). What a bare creature cannot show (the heal of a Drain Life tick
/// at low health, a Drain Life channel's multiplier, a bolt and a damage over time read at the victim's health) is in
/// scenarios 1335, 1336 and 1337.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/warlock/affliction/DeathsEmbrace.h"
#include "spells/classes/warlock/affliction/DrainLife.h"
#include "spells/classes/warlock/affliction/SoulSiphon.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

namespace
{
    uint32 const DEATHS_EMBRACE_1 = 47198;
    uint32 const DEATHS_EMBRACE_2 = 47199;
    uint32 const DEATHS_EMBRACE_3 = 47200;
    uint32 const SOUL_SIPHON_1 = 17804;
    uint32 const SOUL_SIPHON_2 = 17805;
    uint32 const DRAIN_LIFE = 689;
    uint32 const DRAIN_LIFE_SOULBURN = 89420;
    uint32 const DRAIN_SOUL = 1120;
    uint32 const DRAIN_LIFE_HEAL = 89653;
    uint32 const CORRUPTION = 172;
    uint32 const BANE_OF_AGONY = 980;
    uint32 const BANE_OF_DOOM = 603;
    uint32 const SEED_OF_CORRUPTION = 27243;
    uint32 const UNSTABLE_AFFLICTION = 30108;
    uint32 const HAUNT = 48181;
    uint32 const SHADOW_BOLT = 686;
    uint32 const FEAR = 5782;
    uint32 const SHADOW_EMBRACE_1 = 32386;
    uint32 const SHADOW_EMBRACE_2 = 32388;
    uint32 const SHADOW_EMBRACE_3 = 32389;
    uint32 const NIGHTMARE_1 = 60946;
    uint32 const NIGHTMARE_2 = 60947;
    uint32 const SHADOWFLAME_DOT = 47960;
    uint32 const JINX_1 = 85547;
    uint32 const JINX_2 = 86105;
    uint32 const FIRE_SPELL = 133;

    // The Shadow spells of Death's Embrace, ascending.
    uint32 const DEATHS_EMBRACE_SPELLS[] = { 172, 603, 686, 980, 6789, 7814, 17877, 27243, 27285, 30108, 30283, 47897, 48181, 87385 };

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

            // His health as `health` of `maxHealth`.
            void SetHealthOf(uint32 health, uint32 maxHealth)
            {
                SetMaxHealth(maxHealth);
                SetHealth(health);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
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

    // A talent's rows in the spell and effect stores, kept alive for the rest of the run.
    struct StoredTalent
    {
        ServerSpell spell;
        SpellEffectEntry more[2];
    };

    StoredTalent s_deathsEmbrace[3];
    StoredTalent s_soulSiphon[2];

    // Puts the talent `spellId` into the stores with the base points of its three effects (0 for an effect the rank lacks).
    void StoreTalent(StoredTalent& rows, uint32 spellId, int32 first, int32 second, int32 third)
    {
        int32 const points[3] = { first, second, third };
        rows.spell.Entry().ID = spellId;
        for (uint32 eff = 0; eff < 3; ++eff)
        {
            SpellEffectEntry& row = eff == 0 ? rows.spell.effect : rows.more[eff - 1];
            row = SpellEffectEntry();
            row.SpellID = spellId;
            row.EffectIndex = eff;
            row.Effect = points[eff] ? SPELL_EFFECT_APPLY_AURA : 0;
            row.EffectBasePoints = points[eff];
            AddSpellEffectEntry(&row);
        }
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
    }

    // The client's numbers: Death's Embrace 1 / 2 / 3 on Drain Life's heal, 4 / 8 / 12 on the damage, 25 on the first
    // rank alone; Soul Siphon 3 / 6 and 9 / 18.
    void StoreTalents()
    {
        StoreTalent(s_deathsEmbrace[0], DEATHS_EMBRACE_1, 1, 4, 25);
        StoreTalent(s_deathsEmbrace[1], DEATHS_EMBRACE_2, 2, 8, 0);
        StoreTalent(s_deathsEmbrace[2], DEATHS_EMBRACE_3, 3, 12, 0);
        StoreTalent(s_soulSiphon[0], SOUL_SIPHON_1, 3, 9, 0);
        StoreTalent(s_soulSiphon[1], SOUL_SIPHON_2, 6, 18, 0);
    }

    // The spells the tests hold, with only their ids in the spell store.
    uint32 const HELD[] =
    {
        CORRUPTION, BANE_OF_AGONY, BANE_OF_DOOM, SEED_OF_CORRUPTION, UNSTABLE_AFFLICTION, HAUNT, SHADOW_EMBRACE_1,
        SHADOW_EMBRACE_2, SHADOW_EMBRACE_3, 1490, 702, 1714, 18223, FEAR, 5484, 6789, NIGHTMARE_1, NIGHTMARE_2, DRAIN_LIFE,
        DRAIN_LIFE_SOULBURN, DRAIN_SOUL, SHADOWFLAME_DOT, JINX_1, JINX_2
    };
    ServerSpell s_held[sizeof(HELD) / sizeof(HELD[0])];

    // Puts the held spells into the spell store.
    void StoreHeld()
    {
        for (std::size_t i = 0; i < sizeof(HELD) / sizeof(HELD[0]); ++i)
        {
            s_held[i].Entry().ID = HELD[i];
            sSpellStore.SetEntry(HELD[i], &s_held[i].Entry());
        }
    }

    // Takes the held spells and the talents out of the spell store again (the talents' effect rows stay in the effect
    // map, unreachable without their spell rows).
    void ForgetStored()
    {
        for (uint32 spellId : HELD)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
        for (uint32 spellId : { DEATHS_EMBRACE_1, DEATHS_EMBRACE_2, DEATHS_EMBRACE_3, SOUL_SIPHON_1, SOUL_SIPHON_2 })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // The holders a test made, deleted with it; declared after the creatures that hold them, so they go first.
    class Holders
    {
        public:
            ~Holders()
            {
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
            }

            // A holder of `spellId` on `target`, cast by `caster`, put in the map.
            void Hold(uint32 spellId, BareCreature& target, BareCreature& caster)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &caster, NULL, NULL);
                target.HoldAura(spellId, *holder);
                m_held.push_back(holder);
            }

        private:
            std::vector<SpellAuraHolder*> m_held;
    };

    bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 1e-5f;
    }

    // The text of a file of src/game, read whole; empty when it cannot be read.
    std::string GameFile(char const* folder, char const* name)
    {
        std::filesystem::path const path = std::filesystem::path(MANGOS_TEST_DATA_DIR) / ".." / ".." / "game" / folder / name;
        std::ifstream file(path.string().c_str(), std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }

    // The multiplier the damage-done row `key` of the game's table makes of 1 for the damage of `spellId` that `caster`
    // deals `victim`, dispatched as the engine dispatches it.
    float DoneFor(uint32 key, uint32 spellId, BareCreature& caster, BareCreature& victim)
    {
        SpellRowStorage storage;
        float mod = 1.0f;
        DamageDoneContext ctx(caster, victim, SpellRow(storage, spellId), DOT, mod);
        CHECK(SpellHandlerRegistry::Game().Dispatch<DamageDoneHook>(key, ctx).IsContinue());
        return mod;
    }
}

TEST(WarlockDrainTalents_TheFilesHoldTheirRowsInTheGameAndTheGoldenHoldsTheirKeys)
{
    // Death's Embrace: a damage-done row on each of the fourteen Shadow spells of its mask; Soul Siphon: three; Drain
    // Life's two tick rows are as before. No default.
    SpellHandlerRegistry deaths;
    CHECK_EQ(Warlock::RegisterDeathsEmbrace(deaths), uint32(14));
    CHECK_EQ(deaths.Count(), std::size_t(14));
    CHECK_EQ(deaths.CountDefaults(), std::size_t(0));
    CHECK_EQ(deaths.CountAt(DamageDoneHook::Key), std::size_t(14));
    SpellHandlerRegistry siphon;
    CHECK_EQ(Warlock::RegisterSoulSiphon(siphon), uint32(3));
    CHECK_EQ(siphon.Count(), std::size_t(3));
    CHECK_EQ(siphon.CountDefaults(), std::size_t(0));
    CHECK_EQ(siphon.CountAt(DamageDoneHook::Key), std::size_t(3));
    SpellHandlerRegistry drain;
    CHECK_EQ(Warlock::RegisterDrainLife(drain), uint32(2));
    CHECK_EQ(drain.CountAt(PeriodicTickHook::Key), std::size_t(2));

    // Every key is the game's, and a line of the golden; no id is both files'.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    std::set<uint32> keyed;
    for (uint32 spellId : DEATHS_EMBRACE_SPELLS)
    {
        CHECK(deaths.Find<DamageDoneHook>(spellId) != NULL);
        CHECK(game.Find<DamageDoneHook>(spellId) == deaths.Find<DamageDoneHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
        CHECK(keyed.insert(spellId).second);
    }
    for (uint32 spellId : { DRAIN_LIFE, DRAIN_LIFE_SOULBURN, DRAIN_SOUL })
    {
        CHECK(siphon.Find<DamageDoneHook>(spellId) != NULL);
        CHECK(game.Find<DamageDoneHook>(spellId) == siphon.Find<DamageDoneHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
        CHECK(keyed.insert(spellId).second);
    }
    CHECK_EQ(keyed.size(), std::size_t(17));

    // The talents' own spells, Drain Life's heal, Shadowflame's damage over time and Jinx's two curses hold no
    // damage-done row: the talents' auras are read from the warlock, and the others are outside the lists. (A Fire spell
    // is no proof here: Fireball holds Frostburn's row.)
    for (uint32 spellId : { DEATHS_EMBRACE_1, DEATHS_EMBRACE_2, DEATHS_EMBRACE_3, SOUL_SIPHON_1, SOUL_SIPHON_2,
                            DRAIN_LIFE_HEAL, SHADOWFLAME_DOT, JINX_1, JINX_2, 85421u, 1454u, 86230u, 35195u, 50027u })
    {
        CHECK(game.Find<DamageDoneHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
    }
}

TEST(WarlockDrainTalents_DeathsEmbracesSpellsAreTheShadowSpellsOfItsMaskInAscendingOrder)
{
    // Corruption, Bane of Doom, Shadow Bolt, Bane of Agony, Death Coil, the Succubus's Lash of Pain, Shadowburn, Seed of
    // Corruption, its detonation, Unstable Affliction, Shadowfury, Shadowflame's hit, Haunt and the Seed's second
    // detonation row: the client's second effect of the talent over [533635, 366867, 0], less Drain Life's heal (no
    // spell carries its bit), the creatures' Lash, Siphon Life and Tug Soul, and the Physical and Fire spells of the mask.
    CHECK_EQ(Warlock::DeathsEmbraceSpellIdCount(), sizeof(DEATHS_EMBRACE_SPELLS) / sizeof(DEATHS_EMBRACE_SPELLS[0]));
    uint32 const* ids = Warlock::DeathsEmbraceSpellIds();
    CHECK(ids != NULL);
    for (std::size_t i = 0; i < Warlock::DeathsEmbraceSpellIdCount(); ++i)
    {
        CHECK_EQ(ids[i], DEATHS_EMBRACE_SPELLS[i]);
        CHECK(i == 0 || ids[i - 1] < ids[i]);
    }

    // Neither drain is in it: Drain Soul's x2 is its own, and Drain Life's talent effect is the heal.
    for (std::size_t i = 0; i < Warlock::DeathsEmbraceSpellIdCount(); ++i)
    {
        CHECK(ids[i] != DRAIN_LIFE && ids[i] != DRAIN_LIFE_SOULBURN && ids[i] != DRAIN_SOUL);
    }
}

TEST(WarlockDrainTalents_DeathsEmbracesRankIsTheHighestPassiveAuraTheWarlockHolds)
{
    StoreTalents();

    BareCreature none;
    CHECK_EQ(Warlock::DeathsEmbraceRank(none), uint32(0));

    BareCreature first, second, both;
    Holders holders;
    holders.Hold(DEATHS_EMBRACE_1, first, first);
    holders.Hold(DEATHS_EMBRACE_2, second, second);
    CHECK_EQ(Warlock::DeathsEmbraceRank(first), uint32(1));
    CHECK_EQ(Warlock::DeathsEmbraceRank(second), uint32(2));

    // Two at once, as a talent learned over a lower rank may leave them for an instant: the higher.
    holders.Hold(DEATHS_EMBRACE_1, both, both);
    holders.Hold(DEATHS_EMBRACE_3, both, both);
    CHECK_EQ(Warlock::DeathsEmbraceRank(both), uint32(3));
    ForgetStored();
}

TEST(WarlockDrainTalents_AtOrBelowPercentIncludesTheBoundary)
{
    // 25.0% is at 25, 25.1% is not; a victim with no health is at any percent, one with no maximum at none.
    CHECK(Warlock::AtOrBelowPercent(2500, 10000, 25));
    CHECK(!Warlock::AtOrBelowPercent(2501, 10000, 25));
    CHECK(Warlock::AtOrBelowPercent(2499, 10000, 25));
    CHECK(Warlock::AtOrBelowPercent(0, 10000, 25));
    CHECK(Warlock::AtOrBelowPercent(25, 100, 25));
    CHECK(!Warlock::AtOrBelowPercent(26, 100, 25));
    CHECK(Warlock::AtOrBelowPercent(10000, 10000, 100));
    CHECK(!Warlock::AtOrBelowPercent(1, 0, 25));
    CHECK(!Warlock::AtOrBelowPercent(0, 0, 25));
    CHECK(!Warlock::AtOrBelowPercent(0, 10000, -1));

    // Exact for the largest health: all of it is above 25 and at 100.
    CHECK(!Warlock::AtOrBelowPercent(0xFFFFFFFFu, 0xFFFFFFFFu, 25));
    CHECK(Warlock::AtOrBelowPercent(0xFFFFFFFFu, 0xFFFFFFFFu, 100));
}

TEST(WarlockDrainTalents_DeathsEmbracesNumbersAreTheClientsData)
{
    // 47198 to 47200: the first effect 1, 2, 3 (Drain Life's heal), the second 4, 8, 12 (the damage), the first rank's
    // third effect 25 (the percent of health).
    StoreTalents();
    CHECK_EQ(Warlock::DeathsEmbraceThreshold(), int32(25));
    CHECK_EQ(Warlock::DeathsEmbraceDamagePercent(1), int32(4));
    CHECK_EQ(Warlock::DeathsEmbraceDamagePercent(2), int32(8));
    CHECK_EQ(Warlock::DeathsEmbraceDamagePercent(3), int32(12));
    CHECK_EQ(Warlock::DeathsEmbraceHealPercent(1), int32(1));
    CHECK_EQ(Warlock::DeathsEmbraceHealPercent(2), int32(2));
    CHECK_EQ(Warlock::DeathsEmbraceHealPercent(3), int32(3));

    // No rank, a rank above the third: none.
    for (uint32 rank : { 0u, 4u, 0xFFFFFFFFu })
    {
        CHECK_EQ(Warlock::DeathsEmbraceDamagePercent(rank), int32(0));
        CHECK_EQ(Warlock::DeathsEmbraceHealPercent(rank), int32(0));
    }
    ForgetStored();
}

TEST(WarlockDrainTalents_DeathsEmbracesFactorAndHealExtraAreGivenAtOrBelowThe25)
{
    StoreTalents();

    // The damage: (100 + 4, 8, 12) / 100 for a victim at or below 25%, 1 above it and for no rank.
    CHECK(Near(Warlock::DeathsEmbraceFactor(1, 2500, 10000), 1.04f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(2, 2500, 10000), 1.08f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(3, 2500, 10000), 1.12f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(3, 1, 10000), 1.12f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(3, 2501, 10000), 1.0f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(3, 10000, 10000), 1.0f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(0, 100, 10000), 1.0f));
    CHECK(Near(Warlock::DeathsEmbraceFactor(3, 100, 0), 1.0f));

    // The heal: the rank's 1, 2, 3 while the warlock himself is at or below 25%, none above it.
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(1, 2500, 10000), int32(1));
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(2, 2500, 10000), int32(2));
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(3, 2500, 10000), int32(3));
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(3, 2501, 10000), int32(0));
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(0, 100, 10000), int32(0));
    CHECK_EQ(Warlock::DeathsEmbraceHealExtra(3, 100, 0), int32(0));
    ForgetStored();
}

TEST(WarlockDrainTalents_DrainLifesHealPercentAddsTheTalentsExtraToTheHealsOwn)
{
    // The heal's own 2% alone, and with the extra of rank 1, 2 and 3: 3, 4 and 5%.
    CHECK_EQ(Warlock::DrainLifeHealPercent(2, 0), int32(2));
    CHECK_EQ(Warlock::DrainLifeHealPercent(2, 1), int32(3));
    CHECK_EQ(Warlock::DrainLifeHealPercent(2, 2), int32(4));
    CHECK_EQ(Warlock::DrainLifeHealPercent(2, 3), int32(5));

    // An extra below 0 adds nothing.
    CHECK_EQ(Warlock::DrainLifeHealPercent(2, -1), int32(2));
}

TEST(WarlockDrainTalents_ADeathsEmbraceRowRaisesOnlyTheSpellItIsKeyedOnForAVictimAtOrBelow25)
{
    StoreTalents();
    StoreHeld();

    BareCreature talented, plain, victim;
    Holders holders;
    holders.Hold(DEATHS_EMBRACE_3, talented, talented);

    // A Shadow Bolt at a victim at 25%: x 1.12; at 26%: unchanged; for a warlock without the talent: unchanged.
    victim.SetHealthOf(2500, 10000);
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, talented, victim), 1.12f));
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, plain, victim), 1.0f));
    victim.SetHealthOf(2600, 10000);
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, talented, victim), 1.0f));

    // A damage over time is read the same, at the amount it is applied with: Corruption at 20%.
    victim.SetHealthOf(2000, 10000);
    CHECK(Near(DoneFor(CORRUPTION, CORRUPTION, talented, victim), 1.12f));

    // Every row of the file raises its own spell, and is read for it alone: the engine runs a damage-done row for the
    // damage spell and again for each dummy aura its caster holds, keyed by that aura's spell, so a row dispatched for
    // another spell's damage (a Fire spell, or a Shadow spell of another row) leaves it as it is.
    for (std::size_t i = 0; i < Warlock::DeathsEmbraceSpellIdCount(); ++i)
    {
        uint32 const id = Warlock::DeathsEmbraceSpellIds()[i];
        CHECK(Near(DoneFor(id, id, talented, victim), 1.12f));
        CHECK(Near(DoneFor(id, FIRE_SPELL, talented, victim), 1.0f));
        CHECK(Near(DoneFor(id, SHADOW_BOLT == id ? CORRUPTION : SHADOW_BOLT, talented, victim), 1.0f));
    }

    // A victim with no maximum health is at no percent.
    BareCreature empty;
    empty.SetHealthOf(0, 0);
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, talented, empty), 1.0f));
    ForgetStored();
}

TEST(WarlockDrainTalents_TheRanksGiveFourEightAndTwelvePercent)
{
    StoreTalents();
    StoreHeld();

    BareCreature one, two, three, victim;
    Holders holders;
    holders.Hold(DEATHS_EMBRACE_1, one, one);
    holders.Hold(DEATHS_EMBRACE_2, two, two);
    holders.Hold(DEATHS_EMBRACE_3, three, three);
    victim.SetHealthOf(1000, 10000);
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, one, victim), 1.04f));
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, two, victim), 1.08f));
    CHECK(Near(DoneFor(SHADOW_BOLT, SHADOW_BOLT, three, victim), 1.12f));
    ForgetStored();
}

TEST(WarlockDrainTalents_SoulSiphonsEffectsAreTheRuledListInOrder)
{
    // Corruption, Bane of Agony, Bane of Doom, Seed of Corruption, Unstable Affliction, Haunt, Shadow Embrace (the
    // debuffs of its three ranks), the four curses, Fear, Howl of Terror, Death Coil and the Nightmare (its two ranks).
    uint32 const wanted[][3] =
    {
        { 172, 0, 0 }, { 980, 0, 0 }, { 603, 0, 0 }, { 27243, 0, 0 }, { 30108, 0, 0 }, { 48181, 0, 0 },
        { 32386, 32388, 32389 }, { 1490, 0, 0 }, { 702, 0, 0 }, { 1714, 0, 0 }, { 18223, 0, 0 }, { 5782, 0, 0 },
        { 5484, 0, 0 }, { 6789, 0, 0 }, { 60946, 60947, 0 }
    };
    CHECK_EQ(Warlock::SoulSiphonEffectCount(), sizeof(wanted) / sizeof(wanted[0]));
    for (std::size_t effect = 0; effect < sizeof(wanted) / sizeof(wanted[0]); ++effect)
    {
        for (std::size_t alternative = 0; alternative < 3; ++alternative)
        {
            CHECK_EQ(Warlock::SoulSiphonEffectSpell(effect, alternative), wanted[effect][alternative]);
        }
    }

    // Beyond the list and the three alternatives: 0.
    CHECK_EQ(Warlock::SoulSiphonEffectSpell(sizeof(wanted) / sizeof(wanted[0]), 0), uint32(0));
    CHECK_EQ(Warlock::SoulSiphonEffectSpell(0, 3), uint32(0));
    CHECK_EQ(Warlock::SoulSiphonEffectSpell(0xFFFFFFFFu, 0), uint32(0));

    // The drains, Shadowflame's damage over time and Jinx's two curses are not in it.
    for (std::size_t effect = 0; effect < Warlock::SoulSiphonEffectCount(); ++effect)
    {
        for (std::size_t alternative = 0; alternative < 3; ++alternative)
        {
            uint32 const spellId = Warlock::SoulSiphonEffectSpell(effect, alternative);
            CHECK(spellId != DRAIN_LIFE && spellId != DRAIN_LIFE_SOULBURN && spellId != DRAIN_SOUL);
            CHECK(spellId != SHADOWFLAME_DOT && spellId != JINX_1 && spellId != JINX_2);
        }
    }
}

TEST(WarlockDrainTalents_SoulSiphonCountsTheWarlocksOwnEffectsOnceEach)
{
    StoreHeld();

    BareCreature warlock, other, victim, clean;
    warlock.Be(50249, 710001);
    other.Be(50249, 710002);
    Holders holders;
    CHECK_EQ(Warlock::SoulSiphonCount(clean, warlock.GetObjectGuid()), uint32(0));
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(0));

    // His Corruption and Unstable Affliction: two.
    holders.Hold(CORRUPTION, victim, warlock);
    holders.Hold(UNSTABLE_AFFLICTION, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(2));

    // Another warlock's Bane of Agony, and his own drains, Shadowflame's damage over time and Jinx's curses, are not
    // his effects.
    holders.Hold(BANE_OF_AGONY, victim, other);
    holders.Hold(DRAIN_LIFE, victim, warlock);
    holders.Hold(DRAIN_LIFE_SOULBURN, victim, warlock);
    holders.Hold(DRAIN_SOUL, victim, warlock);
    holders.Hold(SHADOWFLAME_DOT, victim, warlock);
    holders.Hold(JINX_1, victim, warlock);
    holders.Hold(JINX_2, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(2));
    CHECK_EQ(Warlock::SoulSiphonCount(victim, other.GetObjectGuid()), uint32(1));

    // Shadow Embrace and the Nightmare count once, whichever of their ranks' debuffs the victim holds, and all of them
    // together once.
    holders.Hold(SHADOW_EMBRACE_1, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(3));
    holders.Hold(SHADOW_EMBRACE_2, victim, warlock);
    holders.Hold(SHADOW_EMBRACE_3, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(3));
    holders.Hold(NIGHTMARE_2, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(4));
    holders.Hold(NIGHTMARE_1, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(4));

    // A curse, Fear, Howl of Terror, Death Coil, Haunt, Seed and Bane of Doom: each one more.
    uint32 expected = 4;
    for (uint32 spellId : { 1490u, 702u, 1714u, 18223u, FEAR, 5484u, 6789u, HAUNT, SEED_OF_CORRUPTION, BANE_OF_DOOM })
    {
        holders.Hold(spellId, victim, warlock);
        CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), ++expected);
    }
    CHECK_EQ(expected, uint32(14));

    // Bane of Agony of his own: the fifteenth, the whole list.
    holders.Hold(BANE_OF_AGONY, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(15));
    ForgetStored();
}

TEST(WarlockDrainTalents_SoulSiphonsNumbersAreTheClientsDataAndTheCapHolds)
{
    StoreTalents();

    // 17804 and 17805: the first effect 3 and 6 percent for each effect, the second 9 and 18 at most.
    CHECK_EQ(Warlock::SoulSiphonStep(1), int32(3));
    CHECK_EQ(Warlock::SoulSiphonStep(2), int32(6));
    CHECK_EQ(Warlock::SoulSiphonCap(1), int32(9));
    CHECK_EQ(Warlock::SoulSiphonCap(2), int32(18));
    for (uint32 rank : { 0u, 3u, 0xFFFFFFFFu })
    {
        CHECK_EQ(Warlock::SoulSiphonStep(rank), int32(0));
        CHECK_EQ(Warlock::SoulSiphonCap(rank), int32(0));
    }

    // Zero to four effects at each rank: 0, 3, 6, 9, 9 and 0, 6, 12, 18, 18.
    int32 const first[] = { 0, 3, 6, 9, 9 };
    int32 const second[] = { 0, 6, 12, 18, 18 };
    for (uint32 count = 0; count < 5; ++count)
    {
        CHECK_EQ(Warlock::SoulSiphonPercent(count, Warlock::SoulSiphonStep(1), Warlock::SoulSiphonCap(1)), first[count]);
        CHECK_EQ(Warlock::SoulSiphonPercent(count, Warlock::SoulSiphonStep(2), Warlock::SoulSiphonCap(2)), second[count]);
    }

    // The whole list, and a count well above it, stay at the cap; a step or a cap of 0 gives none.
    CHECK_EQ(Warlock::SoulSiphonPercent(15, 6, 18), int32(18));
    CHECK_EQ(Warlock::SoulSiphonPercent(0xFFFFFFFFu, 0x7FFFFFFF, 18), int32(18));
    CHECK_EQ(Warlock::SoulSiphonPercent(3, 0, 18), int32(0));
    CHECK_EQ(Warlock::SoulSiphonPercent(3, 6, 0), int32(0));
    CHECK_EQ(Warlock::SoulSiphonPercent(3, -6, 18), int32(0));
    ForgetStored();
}

TEST(WarlockDrainTalents_SoulSiphonsRankIsTheHighestPassiveAuraTheWarlockHolds)
{
    StoreTalents();

    BareCreature none, first, second, both;
    Holders holders;
    holders.Hold(SOUL_SIPHON_1, first, first);
    holders.Hold(SOUL_SIPHON_2, second, second);
    holders.Hold(SOUL_SIPHON_1, both, both);
    holders.Hold(SOUL_SIPHON_2, both, both);
    CHECK_EQ(Warlock::SoulSiphonRank(none), uint32(0));
    CHECK_EQ(Warlock::SoulSiphonRank(first), uint32(1));
    CHECK_EQ(Warlock::SoulSiphonRank(second), uint32(2));
    CHECK_EQ(Warlock::SoulSiphonRank(both), uint32(2));
    ForgetStored();
}

TEST(WarlockDrainTalents_ASoulSiphonRowRaisesADrainByTheWarlocksOwnEffectsUpToTheCap)
{
    StoreTalents();
    StoreHeld();

    BareCreature warlock, first, plain, other, victim;
    warlock.Be(50249, 710011);
    first.Be(50249, 710012);
    plain.Be(50249, 710013);
    other.Be(50249, 710014);
    Holders holders;
    holders.Hold(SOUL_SIPHON_2, warlock, warlock);
    holders.Hold(SOUL_SIPHON_1, first, first);

    // A clean victim: 1.00 on each of the three drains.
    for (uint32 drain : { DRAIN_LIFE, DRAIN_LIFE_SOULBURN, DRAIN_SOUL })
    {
        CHECK(Near(DoneFor(drain, drain, warlock, victim), 1.0f));
    }

    // His Corruption and Unstable Affliction: 1.12 (rank 2: 6% each), on each of the three.
    holders.Hold(CORRUPTION, victim, warlock);
    holders.Hold(UNSTABLE_AFFLICTION, victim, warlock);
    for (uint32 drain : { DRAIN_LIFE, DRAIN_LIFE_SOULBURN, DRAIN_SOUL })
    {
        CHECK(Near(DoneFor(drain, drain, warlock, victim), 1.12f));
    }

    // Another warlock's Corruption beside his own, and his own drain, change nothing; a third effect of his is the cap.
    holders.Hold(CORRUPTION, victim, other);
    holders.Hold(DRAIN_LIFE, victim, warlock);
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, warlock, victim), 1.12f));
    holders.Hold(BANE_OF_AGONY, victim, warlock);
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, warlock, victim), 1.18f));
    holders.Hold(HAUNT, victim, warlock);
    holders.Hold(FEAR, victim, warlock);
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, warlock, victim), 1.18f));

    // Rank 1 gets 3% each up to 9%; no talent gets nothing.
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, first, victim), 1.0f));
    holders.Hold(CORRUPTION, victim, first);
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, first, victim), 1.03f));
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, plain, victim), 1.0f));
    ForgetStored();
}

TEST(WarlockDrainTalents_TheEnginesLowHealthQueryNamesMoltenFurysScriptsAndNoLongerDeathsEmbraces)
{
    // The class-script list of Spells::LowHealthDamageMultiplier holds Molten Fury's three scripts and none of Death's
    // Embrace's (6917, 6926, 6928); SpellScriptHooksTest reads the query itself with the auras. The two legacy cases of
    // Unit::SpellDamageBonusDone, Soul Siphon's (4992, 4993) and Death's Embrace's unreachable one (6916, 6925, 6927),
    // are gone with it.
    std::string const queries = GameFile("spells/auras", "SpellScriptQueries.cpp");
    CHECK(!queries.empty());
    std::size_t const list = queries.find("LOW_HEALTH_SCRIPTS[] = {");
    CHECK(list != std::string::npos);
    std::string const body = list == std::string::npos ? std::string() : queries.substr(list, queries.find('}', list) - list);
    for (char const* script : { "4919", "4920", "12368" })
    {
        CHECK(body.find(script) != std::string::npos);
    }
    for (char const* script : { "6917", "6926", "6928" })
    {
        CHECK(body.find(script) == std::string::npos);
    }

    std::string const bonus = GameFile("spells/pipeline", "UnitSpellBonus.cpp");
    CHECK(!bonus.empty());
    for (char const* label : { "case 4992", "case 4993", "case 6916", "case 6925", "case 6927", "Soul Siphon" })
    {
        CHECK(bonus.find(label) == std::string::npos);
    }
}
