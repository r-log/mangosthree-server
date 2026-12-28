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

/// Tests of the mage's orbs (spells/classes/mage/fire/Orb.cpp): their table rows, the creatures they name, the hit each
/// casts for its owner, the cadence of their hits in scans, when an orb's end is due, when its owner may have it act,
/// the chance of its explosion, the cost share its hits refund through Master of Elements, the units an orb owned by
/// its mage takes, the enemy its scan keeps, their rows at the dummy-effect and target hooks with their creature AI's
/// factory, and the script words a script reads
/// of a unit's holder and the unit whose procs the end of an orb's cast starts (SpellScriptQueries). The spells and
/// faction templates the leaves read are put into the stores as the client's data holds them, once for the rest of the
/// run; no other test reads them. The units are bare creatures (update fields allocated; no map, template or AI)
/// placed in map 0's world frame, and a bare pet.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/fire/Orb.h"
#include "spells/classes/mage/fire/FireShared.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellScriptQueries.h"
#include "ai/CreatureAI.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "entities/unit/UnitAuras.h"

#include <cmath>
#include <cstddef>
#include <list>
#include <optional>
#include <vector>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI, whose creature type the test
    // names.
    class OrbTestCreature : public Creature
    {
        public:
            OrbTestCreature() : Creature(CREATURE_SUBTYPE_GENERIC), m_type(CREATURE_TYPE_BEAST)
            {
                _InitValues();
            }

            // The holders HoldAura put in the map are the test's own storage and leave the map first.
            ~OrbTestCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            uint32 GetCreatureType() const override { return m_type; }
            void SetCreatureType(uint32 type) { m_type = type; }

            // Puts `holder` in the holder map under `spellId`.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }

            // Places the creature in map 0's world frame at (x, 0, 0).
            void PlaceAt(float x)
            {
                Place().EnterFrame(Geometry::Frame::World(0, 0), Geometry::Vector3(x, 0.0f, 0.0f), 0.0f);
            }

            // Gives the creature a guid of its entry and `low`.
            void TakeGuid(uint32 low)
            {
                Object::_Create(low, GetEntry(), HIGHGUID_UNIT);
            }

        private:
            uint32 m_type;
    };

    // A pet with its update fields allocated and no world, map, template, owner or AI.
    class OrbTestPet : public Pet
    {
        public:
            OrbTestPet()
            {
                _InitValues();
            }

            ~OrbTestPet()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Gives the pet a guid of `low`.
            void TakeGuid(uint32 low)
            {
                Object::_Create(low, 0, HIGHGUID_PET);
            }
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A holder's storage without its constructor, every byte 0: the script words are read there.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    const uint32 kOrbPower = 94401;             // 82731's and 92283's SpellPower row
    const uint32 kSnareDuration = 94402;        // 82736's SpellDuration row
    const uint32 kPolymorphOptions = 94403;     // 118's SpellClassOptions row
    const uint32 kFirePowerOptions = 94404;     // the first of 18459's, 18460's and 54734's SpellAuraOptions rows

    // The spells the orb's leaves read, as the client's data holds them: Flame Orb 82731 and Frostfire Orb 92283 (6% of
    // base mana, a dummy effect on the caster), the orbs' own auras 82690 and 84717 (a trigger of the orb's scan every
    // 500 ms), the scans 82734 and 84718 (a dummy effect of 1000), the snare 82736 (15000 ms), the three ranks of Fire
    // Power 18459, 18460 and 54734 (proc chance 33, 66 and 100), and Polymorph 118 (a mage spell of class mask A
    // 0x1000000 whose effect 0 confuses), the transform IsPolymorphed asks for; and the faction templates 1 (the human
    // player's) and 7 (the Camel's and the training dummy's) as FactionTemplate.dbc holds them.
    void StoreOrbSpells()
    {
        static ServerSpell flameOrb, orbAura, scan, snare, polymorph;
        static ServerSpell frostfireOrb, frostfireAura, frostfireScan;
        static ServerSpell firePower[3];
        static SpellPowerEntry power;
        static SpellDurationEntry duration;
        static SpellClassOptionsEntry polymorphOptions;
        static SpellAuraOptionsEntry firePowerOptions[3];
        static FactionTemplateEntry human, creature;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;

        power = SpellPowerEntry();
        power.PowerCost = 6;
        sSpellPowerStore.SetEntry(kOrbPower, &power);
        flameOrb.Entry().ID = 82731;
        flameOrb.Entry().PowerDisplayID = kOrbPower;
        flameOrb.effect.SpellID = 82731;
        flameOrb.effect.EffectIndex = EFFECT_INDEX_0;
        flameOrb.effect.Effect = SPELL_EFFECT_DUMMY;
        flameOrb.effect.EffectBasePoints = 1;
        flameOrb.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(82731, &flameOrb.Entry());
        AddSpellEffectEntry(&flameOrb.effect);

        frostfireOrb.Entry().ID = 92283;
        frostfireOrb.Entry().PowerDisplayID = kOrbPower;
        frostfireOrb.effect.SpellID = 92283;
        frostfireOrb.effect.EffectIndex = EFFECT_INDEX_0;
        frostfireOrb.effect.Effect = SPELL_EFFECT_DUMMY;
        frostfireOrb.effect.EffectBasePoints = 1;
        frostfireOrb.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(92283, &frostfireOrb.Entry());
        AddSpellEffectEntry(&frostfireOrb.effect);

        orbAura.Entry().ID = 82690;
        orbAura.effect.SpellID = 82690;
        orbAura.effect.EffectIndex = EFFECT_INDEX_0;
        orbAura.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        orbAura.effect.EffectAura = SPELL_AURA_PERIODIC_TRIGGER_SPELL;
        orbAura.effect.EffectAuraPeriod = 500;
        orbAura.effect.EffectTriggerSpell = 82734;
        orbAura.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(82690, &orbAura.Entry());
        AddSpellEffectEntry(&orbAura.effect);

        scan.Entry().ID = 82734;
        scan.effect.SpellID = 82734;
        scan.effect.EffectIndex = EFFECT_INDEX_0;
        scan.effect.Effect = SPELL_EFFECT_DUMMY;
        scan.effect.EffectBasePoints = 1000;
        scan.effect.ImplicitTarget_0 = TARGET_EFFECT_SELECT;
        scan.effect.ImplicitTarget_1 = TARGET_ALL_ENEMY_IN_AREA_INSTANT;
        sSpellStore.SetEntry(82734, &scan.Entry());
        AddSpellEffectEntry(&scan.effect);

        frostfireAura.Entry().ID = 84717;
        frostfireAura.effect.SpellID = 84717;
        frostfireAura.effect.EffectIndex = EFFECT_INDEX_0;
        frostfireAura.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        frostfireAura.effect.EffectAura = SPELL_AURA_PERIODIC_TRIGGER_SPELL;
        frostfireAura.effect.EffectAuraPeriod = 500;
        frostfireAura.effect.EffectTriggerSpell = 84718;
        frostfireAura.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(84717, &frostfireAura.Entry());
        AddSpellEffectEntry(&frostfireAura.effect);

        frostfireScan.Entry().ID = 84718;
        frostfireScan.effect.SpellID = 84718;
        frostfireScan.effect.EffectIndex = EFFECT_INDEX_0;
        frostfireScan.effect.Effect = SPELL_EFFECT_DUMMY;
        frostfireScan.effect.EffectBasePoints = 1000;
        frostfireScan.effect.ImplicitTarget_0 = TARGET_EFFECT_SELECT;
        frostfireScan.effect.ImplicitTarget_1 = TARGET_ALL_ENEMY_IN_AREA_INSTANT;
        sSpellStore.SetEntry(84718, &frostfireScan.Entry());
        AddSpellEffectEntry(&frostfireScan.effect);

        duration.ID = kSnareDuration;
        duration.Duration[0] = 15000;
        duration.Duration[1] = 0;
        duration.Duration[2] = 15000;
        sSpellDurationStore.SetEntry(kSnareDuration, &duration);
        snare.Entry().ID = 82736;
        snare.Entry().DurationIndex = kSnareDuration;
        snare.effect.SpellID = 82736;
        snare.effect.EffectIndex = EFFECT_INDEX_0;
        snare.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        snare.effect.EffectAura = SPELL_AURA_MOD_DECREASE_SPEED;
        snare.effect.EffectBasePoints = -90;
        snare.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(82736, &snare.Entry());
        AddSpellEffectEntry(&snare.effect);

        uint32 const ranks[3] = { 18459, 18460, 54734 };
        uint32 const chances[3] = { 33, 66, 100 };
        for (uint32 i = 0; i < 3; ++i)
        {
            firePowerOptions[i] = SpellAuraOptionsEntry();
            firePowerOptions[i].ProcChance = chances[i];
            sSpellAuraOptionsStore.SetEntry(kFirePowerOptions + i, &firePowerOptions[i]);
            firePower[i].Entry().ID = ranks[i];
            firePower[i].Entry().AuraOptionsID = kFirePowerOptions + i;
            sSpellStore.SetEntry(ranks[i], &firePower[i].Entry());
        }

        polymorphOptions.SpellClassMask = ClassFamilyMask(0x1000000);
        polymorphOptions.SpellClassSet = SPELLFAMILY_MAGE;
        sSpellClassOptionsStore.SetEntry(kPolymorphOptions, &polymorphOptions);
        polymorph.Entry().ID = 118;
        polymorph.Entry().ClassOptionsID = kPolymorphOptions;
        polymorph.effect.SpellID = 118;
        polymorph.effect.EffectIndex = EFFECT_INDEX_0;
        polymorph.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        polymorph.effect.EffectAura = SPELL_AURA_MOD_CONFUSE;
        polymorph.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(118, &polymorph.Entry());
        AddSpellEffectEntry(&polymorph.effect);

        human = FactionTemplateEntry();
        human.ID = 1;
        human.Faction = 1;
        human.Flags = 72;
        human.FactionGroup = 3;
        human.FriendGroup = 2;
        human.EnemyGroup = 12;
        sFactionTemplateStore.SetEntry(1, &human);
        creature = FactionTemplateEntry();
        creature.ID = 7;
        creature.Faction = 7;
        sFactionTemplateStore.SetEntry(7, &creature);
    }
}

TEST(MageOrb_TheRowNamesTheSpellsAndTheCreatureOfFlameOrb)
{
    Mage::OrbSpells const* orb = Mage::OrbSpellsFor(82731);
    REQUIRE(orb != NULL);
    CHECK_EQ(orb->castSpell, uint32(82731));
    CHECK_EQ(orb->summonSpell, uint32(84765));
    CHECK_EQ(orb->creature, uint32(44214));
    CHECK_EQ(orb->orbAura, uint32(82690));
    CHECK_EQ(orb->scanSpell, uint32(82734));
    CHECK_EQ(orb->hitSpell, uint32(82739));
    CHECK_EQ(orb->snareSpell, uint32(82736));
    CHECK_EQ(orb->explosionSpell, uint32(83619));
    CHECK_EQ(orb->explosionTalents[0], uint32(18459));
    CHECK_EQ(orb->explosionTalents[1], uint32(18460));
    CHECK_EQ(orb->explosionTalents[2], uint32(54734));
    CHECK_EQ(orb->rankHitSpell, uint32(0));
    CHECK_EQ(orb->rankHitTalent, uint32(0));

    // The summon finds the same row, as the orb does by the spell that created it; the other spells of the chain and
    // no spell find none.
    CHECK(Mage::OrbSpellsFor(84765) == orb);
    for (uint32 spellId : { 82690u, 82734u, 82739u, 83619u, 0u })
    {
        CHECK(Mage::OrbSpellsFor(spellId) == NULL);
    }

    // The orb creatures are the Flaming Orb and the Frostfire Orb; the Camel and no creature are not.
    CHECK(Mage::IsOrbCreature(44214));
    CHECK(Mage::IsOrbCreature(45322));
    for (uint32 entry : { 50249u, 0u })
    {
        CHECK(!Mage::IsOrbCreature(entry));
    }
}

TEST(MageOrb_TheSecondRowNamesTheSpellsAndTheCreatureOfFrostfireOrb)
{
    Mage::OrbSpells const* orb = Mage::OrbSpellsFor(92283);
    REQUIRE(orb != NULL);
    CHECK_EQ(orb->castSpell, uint32(92283));
    CHECK_EQ(orb->summonSpell, uint32(84714));
    CHECK_EQ(orb->creature, uint32(45322));
    CHECK_EQ(orb->orbAura, uint32(84717));
    CHECK_EQ(orb->scanSpell, uint32(84718));
    CHECK_EQ(orb->hitSpell, uint32(95969));
    CHECK_EQ(orb->snareSpell, uint32(82736));
    CHECK_EQ(orb->explosionSpell, uint32(0));
    CHECK_EQ(orb->explosionTalents[0], uint32(0));
    CHECK_EQ(orb->explosionTalents[1], uint32(0));
    CHECK_EQ(orb->explosionTalents[2], uint32(0));
    CHECK_EQ(orb->rankHitSpell, uint32(84721));
    CHECK_EQ(orb->rankHitTalent, uint32(84727));

    // Its summon finds the same row and the Flame Orb's spell the other one; the rest of its chain, its talent ranks,
    // the override buff and Polymorph find none.
    CHECK(Mage::OrbSpellsFor(84714) == orb);
    CHECK(Mage::OrbSpellsFor(82731) != orb);
    for (uint32 spellId : { 84717u, 84718u, 95969u, 84721u, 84726u, 84727u, 92294u, 118u })
    {
        CHECK(Mage::OrbSpellsFor(spellId) == NULL);
    }
}

TEST(MageOrb_TheFrostfireOrbHitsWithItsChillForAnOwnerWhoKnowsTheSecondRank)
{
    Mage::OrbSpells const* frostfire = Mage::OrbSpellsFor(92283);
    Mage::OrbSpells const* flame = Mage::OrbSpellsFor(82731);
    REQUIRE(frostfire != NULL);
    REQUIRE(flame != NULL);
    OrbTestCreature owner;
    HolderStorage rankOneStorage;
    HolderStorage rankTwoStorage;

    // An owner who knows no rank, and one who knows the first (84726): the frostfire hit without a chill (95969).
    CHECK_EQ(Mage::OrbHitSpellFor(*frostfire, owner), uint32(95969));
    owner.HoldAura(84726, EmptyHolder(rankOneStorage));
    CHECK_EQ(Mage::OrbHitSpellFor(*frostfire, owner), uint32(95969));

    // The second rank (84727): the hit with the chill (84721).
    owner.HoldAura(84727, EmptyHolder(rankTwoStorage));
    CHECK_EQ(Mage::OrbHitSpellFor(*frostfire, owner), uint32(84721));

    // The Flame Orb's row names no rank's hit: its hit (82739) for any owner.
    CHECK_EQ(Mage::OrbHitSpellFor(*flame, owner), uint32(82739));

    // A row that names a rank's hit and no talent keeps its own hit.
    Mage::OrbSpells noTalent = *frostfire;
    noTalent.rankHitTalent = 0;
    CHECK_EQ(Mage::OrbHitSpellFor(noTalent, owner), uint32(95969));
}

TEST(MageOrb_TheCadenceIsTheScanValueAndTheSnareOverTheAurasPeriod)
{
    StoreOrbSpells();
    Mage::OrbSpells const* orb = Mage::OrbSpellsFor(82731);
    REQUIRE(orb != NULL);

    // 1000 ms over 500 ms: a hit on every second scan; 15000 ms over 500 ms: 30 scans of snare.
    Mage::OrbCadence const cadence = Mage::OrbCadenceFor(*orb);
    CHECK_EQ(cadence.scansPerHit, uint32(2));
    CHECK_EQ(cadence.window, uint32(30));

    // The Frostfire Orb's aura and scan hold the same period and value, and it shares the snare: the same cadence.
    Mage::OrbSpells const* frostfire = Mage::OrbSpellsFor(92283);
    REQUIRE(frostfire != NULL);
    Mage::OrbCadence const second = Mage::OrbCadenceFor(*frostfire);
    CHECK_EQ(second.scansPerHit, uint32(2));
    CHECK_EQ(second.window, uint32(30));

    // A row whose spells the store lacks has no cadence.
    Mage::OrbSpells unknown = *orb;
    unknown.orbAura = 94399;
    Mage::OrbCadence const none = Mage::OrbCadenceFor(unknown);
    CHECK_EQ(none.scansPerHit, uint32(0));
    CHECK_EQ(none.window, uint32(0));
}

TEST(MageOrb_AHitIsDueOnEverySecondScanFromTheFirstFindForTheSnaresScans)
{
    Mage::OrbCadence const cadence = { 2, 30 };

    // The first find and every second scan after it: scans 0, 2, ..., 28, fifteen hits.
    uint32 hits = 0;
    for (uint32 scan = 0; scan < 40; ++scan)
    {
        if (Mage::OrbHitDue(scan, cadence))
        {
            CHECK_EQ(scan % 2, uint32(0));
            ++hits;
        }
    }
    CHECK_EQ(hits, uint32(15));
    CHECK(Mage::OrbHitDue(0, cadence));
    CHECK(!Mage::OrbHitDue(1, cadence));
    CHECK(Mage::OrbHitDue(28, cadence));
    CHECK(!Mage::OrbHitDue(29, cadence));

    // Past the snare's scans nothing is due, even on an even scan.
    CHECK(!Mage::OrbHitDue(30, cadence));
    CHECK(!Mage::OrbHitDue(32, cadence));

    // No cadence, no hit.
    Mage::OrbCadence const none = { 0, 0 };
    CHECK(!Mage::OrbHitDue(0, none));
}

TEST(MageOrb_TheOwnerActsOnlyWhenFoundAliveInTheWorldAndOnTheOrbsMap)
{
    // A living owner in the world on the orb's map: the orb acts for him.
    CHECK(Mage::OrbOwnerActs(true, true, true, true));

    // No owner found: no explosion and no hit, whatever the other answers say.
    CHECK(!Mage::OrbOwnerActs(false, false, false, false));
    CHECK(!Mage::OrbOwnerActs(false, true, true, true));

    // A dead owner.
    CHECK(!Mage::OrbOwnerActs(true, false, true, true));

    // An owner out of the world.
    CHECK(!Mage::OrbOwnerActs(true, true, false, true));
    CHECK(!Mage::OrbOwnerActs(true, false, false, true));

    // An owner on another map.
    CHECK(!Mage::OrbOwnerActs(true, true, true, false));
}

TEST(MageOrb_TheEndIsDueWhenTheSnareRanOutAfterAFindOrTheLifeDid)
{
    // Flying with life left and no enemy found: not due; just snared, or snared and firing: not due.
    CHECK(!Mage::OrbEndDue(false, false, 18000));
    CHECK(!Mage::OrbEndDue(false, true, 17500));
    CHECK(!Mage::OrbEndDue(true, true, 2500));

    // The snare ran out after the orb held it: its firing is over, the end is due with life to spare.
    CHECK(Mage::OrbEndDue(true, false, 2000));

    // The life ran out: due whether or not the orb ever found an enemy, and while it still holds its snare.
    CHECK(Mage::OrbEndDue(false, false, 0));
    CHECK(Mage::OrbEndDue(false, false, -50));
    CHECK(Mage::OrbEndDue(true, true, -50));
}

TEST(MageOrb_TheExplosionsChanceIsTheFirePowerRanksProcChance)
{
    StoreOrbSpells();
    CHECK_EQ(Mage::OrbExplosionChance(18459), uint32(33));
    CHECK_EQ(Mage::OrbExplosionChance(18460), uint32(66));
    CHECK_EQ(Mage::OrbExplosionChance(54734), uint32(100));
    // No talent, and a spell that is no explosion talent (Combustion), give no chance.
    CHECK_EQ(Mage::OrbExplosionChance(0), uint32(0));
    CHECK_EQ(Mage::OrbExplosionChance(11129), uint32(0));
}

TEST(MageOrb_AHitRefundsAFifteenthOfTheOrbSpellsCost)
{
    StoreOrbSpells();
    OrbTestCreature mage;
    mage.SetCreateMana(20000);

    // 6% of 20000 is 1200, over 15000 / 1000 = 15 hits: 80, for the Flame Orb's hit and the Frostfire Orb's of both
    // ranks.
    CHECK_EQ(Mage::OrbCostShare(82739, mage), int32(80));
    CHECK_EQ(Mage::OrbCostShare(95969, mage), int32(80));
    CHECK_EQ(Mage::OrbCostShare(84721, mage), int32(80));
    // A spell that is no orb hit has no share: Fireball, the orb spells themselves, Fire Power's explosion, no spell.
    for (uint32 spellId : { 133u, 82731u, 92283u, 83619u, 0u })
    {
        CHECK_EQ(Mage::OrbCostShare(spellId, mage), int32(0));
    }
    // With no base mana the share is 0.
    OrbTestCreature broke;
    CHECK_EQ(Mage::OrbCostShare(82739, broke), int32(0));
}

TEST(MageOrb_TheScanKeepsTheClosestEnemyTheOrbMayStrike)
{
    StoreOrbSpells();
    OrbTestCreature orb;
    OrbTestCreature at3;
    OrbTestCreature at5;
    OrbTestCreature at8;
    OrbTestCreature unplaced;
    orb.PlaceAt(0.0f);
    at3.PlaceAt(3.0f);
    at5.PlaceAt(5.0f);
    at8.PlaceAt(8.0f);
    auto const seesAll = [](Unit const&) { return true; };
    std::list<Unit*> candidates;
    candidates.push_back(&at8);
    candidates.push_back(&at3);
    candidates.push_back(&unplaced);
    candidates.push_back(&at5);

    // The closest of the three, whatever the order of the list; a unit outside the orb's frame is never kept.
    CHECK(Mage::ClosestOrbTarget(orb, candidates, seesAll) == &at3);

    // An enemy the orb cannot see is skipped for the next closest one, and with none in sight there is none.
    auto const hides = [&at3](Unit const& unit) { return &unit != &at3; };
    CHECK(Mage::ClosestOrbTarget(orb, candidates, hides) == &at5);
    auto const seesNone = [](Unit const&) { return false; };
    CHECK(Mage::ClosestOrbTarget(orb, candidates, seesNone) == NULL);

    // A critter is skipped for the next one.
    at3.SetCreatureType(CREATURE_TYPE_CRITTER);
    CHECK(Mage::ClosestOrbTarget(orb, candidates, seesAll) == &at5);
    at3.SetCreatureType(CREATURE_TYPE_BEAST);

    // A polymorphed unit is skipped, and with every unit polymorphed there is none.
    at3.SetTransform(118);
    CHECK(at3.Auras().IsPolymorphed());
    CHECK(Mage::ClosestOrbTarget(orb, candidates, seesAll) == &at5);
    at5.SetTransform(118);
    at8.SetTransform(118);
    CHECK(Mage::ClosestOrbTarget(orb, candidates, seesAll) == NULL);

    // No candidates, no target.
    CHECK(Mage::ClosestOrbTarget(orb, std::list<Unit*>(), seesAll) == NULL);
}

TEST(MageOrb_AnUnflaggedMagesOrbLeavesTheFlaggedAlone)
{
    OrbTestCreature mage;
    OrbTestCreature enemy;
    // Neither flagged, and no owner to ask.
    CHECK(Mage::OrbMayEngage(&mage, enemy));
    enemy.SetByteFlag(UNIT_FIELD_BYTES_2, 1, UNIT_BYTE2_FLAG_PVP);
    CHECK(Mage::OrbMayEngage(NULL, enemy));

    // The enemy flagged and the mage not: left alone. Once the mage is flagged too, it is a target.
    CHECK(!Mage::OrbMayEngage(&mage, enemy));
    mage.SetByteFlag(UNIT_FIELD_BYTES_2, 1, UNIT_BYTE2_FLAG_PVP);
    CHECK(Mage::OrbMayEngage(&mage, enemy));

    // Both in free-for-all PvP need no PvP flag of the mage's.
    mage.RemoveByteFlag(UNIT_FIELD_BYTES_2, 1, UNIT_BYTE2_FLAG_PVP);
    mage.SetByteFlag(UNIT_FIELD_BYTES_2, 1, UNIT_BYTE2_FLAG_FFA_PVP);
    enemy.SetByteFlag(UNIT_FIELD_BYTES_2, 1, UNIT_BYTE2_FLAG_FFA_PVP);
    CHECK(Mage::OrbMayEngage(&mage, enemy));
}

TEST(MageOrb_AnOrbOwnedByItsMageTakesTheUnitsHeMayAttack)
{
    // The area fill keeps, for a player-controlled caster, every unit not friendly to it, and for any other caster only
    // the units it is hostile to. An orb of a human mage's faction (1) is neither hostile nor friendly to a Camel or a
    // training dummy (7).
    StoreOrbSpells();
    OrbTestCreature orb;
    OrbTestCreature camel;
    orb.setFaction(1);
    camel.setFaction(7);
    CHECK(!orb.IsHostileTo(&camel));
    CHECK(!orb.IsFriendlyTo(&camel));

    // With no owner the orb is no player's, so its scan would keep nothing of the Camel's faction.
    CHECK(!orb.IsControlledByPlayer());

    // Owned by its mage (a player guid), it is his, so its scan keeps the Camel, which is not friendly to it.
    orb.SetOwnerGuid(ObjectGuid(HIGHGUID_PLAYER, uint32(4711)));
    CHECK(orb.IsControlledByPlayer());
    CHECK(!orb.IsFriendlyTo(&camel));
}

TEST(MageOrb_TheScansTargetHookKeepsOnlyWhatTheOrbSees)
{
    StoreOrbSpells();
    SpellHandlerRegistry registry;
    Mage::RegisterOrb(registry);
    SpellEntry const* scan = sSpellStore.LookupEntry(82734);
    REQUIRE(scan != NULL);

    OrbTestCreature orb;
    OrbTestCreature at3;
    OrbTestCreature at5;
    orb.PlaceAt(0.0f);
    at3.PlaceAt(3.0f);
    at5.PlaceAt(5.0f);
    at3.SetCreatureType(CREATURE_TYPE_CRITTER);
    std::list<Unit*> targets;
    targets.push_back(&at3);
    targets.push_back(&at5);
    uint32 maxTargets = 0;
    SelectTargetsContext ctx(orb, *scan, EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA_INSTANT, targets, maxTargets);
    // The units here stand in no world, so the engine's sight test sees none of them and the scan keeps none; the
    // choice among seen units is MageOrb_TheScanKeepsTheClosestEnemyTheOrbMayStrike.
    CHECK(registry.Dispatch<SelectTargetsHook>(82734, ctx).IsContinue());
    CHECK(targets.empty());
    CHECK_EQ(maxTargets, uint32(0));
}

TEST(MageOrb_KeepClosestOrbTargetLeavesTheClosestSeenEnemyAlone)
{
    OrbTestCreature orb;
    OrbTestCreature at3;
    OrbTestCreature at5;
    orb.PlaceAt(0.0f);
    at3.PlaceAt(3.0f);
    at5.PlaceAt(5.0f);
    at3.SetCreatureType(CREATURE_TYPE_CRITTER);
    std::list<Unit*> targets;
    targets.push_back(&at3);
    targets.push_back(&at5);
    Mage::KeepClosestOrbTarget(orb, targets, [](Unit const&) { return true; });
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(targets.front() == &at5);

    targets.push_back(&at3);
    Mage::KeepClosestOrbTarget(orb, targets, [](Unit const&) { return false; });
    CHECK(targets.empty());
}

TEST(MageOrb_TheRowsSitOnTheirHooksAndTheOrbHasItsAI)
{
    // For each orb, its spell at the dummy-effect hook and its scan at the target hook and at the dummy-effect hook:
    // six rows, six keys, each the game's body too; the two orbs share the three bodies.
    SpellHandlerRegistry registry;
    CHECK_EQ(Mage::RegisterOrb(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    uint32 const casts[] = { 82731, 92283 };
    uint32 const scans[] = { 82734, 84718 };
    for (uint32 i = 0; i < 2; ++i)
    {
        CHECK(registry.Find<DummyEffectHook>(casts[i]) != NULL);
        CHECK(registry.Find<SelectTargetsHook>(scans[i]) != NULL);
        CHECK(registry.Find<DummyEffectHook>(scans[i]) != NULL);
        CHECK(registry.Find<DummyEffectHook>(casts[i]) != registry.Find<DummyEffectHook>(scans[i]));
        CHECK(registry.Find<DummyEffectHook>(casts[i]) == registry.Find<DummyEffectHook>(casts[0]));
        CHECK(registry.Find<SelectTargetsHook>(scans[i]) == registry.Find<SelectTargetsHook>(scans[0]));
        CHECK(registry.Find<DummyEffectHook>(scans[i]) == registry.Find<DummyEffectHook>(scans[0]));
        CHECK(game.Find<DummyEffectHook>(casts[i]) == registry.Find<DummyEffectHook>(casts[i]));
        CHECK(game.Find<SelectTargetsHook>(scans[i]) == registry.Find<SelectTargetsHook>(scans[i]));
        CHECK(game.Find<DummyEffectHook>(scans[i]) == registry.Find<DummyEffectHook>(scans[i]));
    }
    for (uint32 spellId : { 84765u, 82690u, 82739u, 83619u, 84714u, 84717u, 95969u, 84721u })
    {
        CHECK(game.Find<DummyEffectHook>(spellId) == NULL);
    }

    // The orb's AI is chosen by its permit for the orb creature alone, and registering again keeps the one factory.
    SelectableAI const* factory = CreatureAIRepository::Instance().GetRegistryItem("OrbAI");
    REQUIRE(factory != NULL);
    OrbTestCreature orb;
    orb.SetEntry(44214);
    OrbTestCreature frostfire;
    frostfire.SetEntry(45322);
    OrbTestCreature camel;
    camel.SetEntry(50249);
    CHECK_EQ(factory->Permit(&orb), int(PERMIT_BASE_SPECIAL));
    CHECK_EQ(factory->Permit(&frostfire), int(PERMIT_BASE_SPECIAL));
    CHECK_EQ(factory->Permit(&camel), int(PERMIT_BASE_NO));
    Mage::RegisterOrb(registry);
    CHECK(CreatureAIRepository::Instance().GetRegistryItem("OrbAI") == factory);

    // An orb creature that no spell created does nothing: its AI finds no row and ends.
    CreatureAI* ai = factory->Create(&orb);
    REQUIRE(ai != NULL);
    ai->UpdateAI(100);
    ai->UpdateAI(30000);
    CHECK(orb.IsAlive());
    delete ai;
}

TEST(MageOrb_AScriptReadsTheWordsOfAUnitsHolder)
{
    OrbTestCreature orb;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // No holder of the spell: no word.
    CHECK(ScriptWordOf(orb, 82690, EFFECT_INDEX_0) == NULL);

    // The holder's own words, each effect its own.
    orb.HoldAura(82690, holder);
    int32* scans = ScriptWordOf(orb, 82690, EFFECT_INDEX_0);
    int32* found = ScriptWordOf(orb, 82690, EFFECT_INDEX_1);
    REQUIRE(scans != NULL);
    REQUIRE(found != NULL);
    CHECK(scans == &holder.ScriptWord(EFFECT_INDEX_0));
    CHECK(found == &holder.ScriptWord(EFFECT_INDEX_1));
    *found = 1;
    *scans = 8;
    CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_1), int32(1));
    CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_0), int32(8));

    // Another spell's holder is not this one's, and a deleted holder has no word.
    CHECK(ScriptWordOf(orb, 82733, EFFECT_INDEX_0) == NULL);
    holder.SetDeleted();
    CHECK(ScriptWordOf(orb, 82690, EFFECT_INDEX_0) == NULL);
}

TEST(MageOrb_TheEndOfACastAnOwnedOrbMakesForItsOwnerStartsHisProcs)
{
    OrbTestCreature mage;
    OrbTestCreature orb;
    OrbTestCreature camel;
    OrbTestPet pet;
    mage.TakeGuid(1);
    orb.TakeGuid(2);
    camel.TakeGuid(3);
    pet.TakeGuid(4);

    // An orb no one owns keeps the procs of its cast's end, with the mage as the original caster or with none.
    CHECK(&Spells::CastEndProcOwner(orb, &mage) == &orb);
    CHECK(&Spells::CastEndProcOwner(orb, NULL) == &orb);

    // Owned by the mage, its cast for him starts his procs; with no original caster, or itself as the original
    // caster, it keeps them, and so it does for an original caster other than its owner.
    orb.SetOwnerGuid(mage.GetObjectGuid());
    CHECK(&Spells::CastEndProcOwner(orb, &mage) == &mage);
    CHECK(&Spells::CastEndProcOwner(orb, NULL) == &orb);
    CHECK(&Spells::CastEndProcOwner(orb, &orb) == &orb);
    CHECK(&Spells::CastEndProcOwner(orb, &camel) == &orb);

    // A Camel no one owns that casts on itself for the mage, as Living Bomb's explosion and Improved Cone of Cold's
    // freeze are cast, keeps the procs; so does a Camel another player owns. The mage casting for his orb keeps his.
    CHECK(&Spells::CastEndProcOwner(camel, &mage) == &camel);
    camel.SetOwnerGuid(ObjectGuid(HIGHGUID_PLAYER, uint32(4711)));
    CHECK(&Spells::CastEndProcOwner(camel, &mage) == &camel);
    CHECK(&Spells::CastEndProcOwner(mage, &orb) == &mage);

    // A pet's cast for its owner starts his procs; for a mage who does not own it, its own.
    CHECK(&Spells::CastEndProcOwner(pet, &mage) == &pet);
    pet.SetOwnerGuid(mage.GetObjectGuid());
    CHECK(&Spells::CastEndProcOwner(pet, &mage) == &mage);
    CHECK(&Spells::CastEndProcOwner(pet, NULL) == &pet);
}

namespace
{
    typedef std::optional<float> Floor;

    bool GlideNear(float a, float b, float tolerance)
    {
        return std::fabs(a - b) <= tolerance;
    }

    // The floor 10 under every point.
    Floor FlatFloor(float, float, float) { return 10.0f; }

    // The floor 10 for x below 5 and 5 beyond.
    Floor SteppedFloor(float x, float, float) { return x < 5.0f ? 10.0f : 5.0f; }

    // The floor 10 for x below 3 and 14.5 beyond.
    Floor RisingFloor(float x, float, float) { return x < 3.0f ? 10.0f : 14.5f; }

    // The floor 10 under the start and none beyond.
    Floor FloorUnderTheStartOnly(float x, float, float) { return x < 0.5f ? Floor(10.0f) : Floor(); }
}

TEST(MageOrb_AnOrbThatWalksOnWaterGlidesToTheHigherOfTheFloorAndTheWater)
{
    typedef std::optional<float> Level;
    // the water above the floor: the surface
    CHECK(GlideNear(*Mage::OrbGlideFloor(Level(10.0f), Level(14.0f), true), 14.0f, 0.001f));
    // the water below the floor: the floor
    CHECK(GlideNear(*Mage::OrbGlideFloor(Level(10.0f), Level(6.0f), true), 10.0f, 0.001f));
    // no water: the floor
    CHECK(GlideNear(*Mage::OrbGlideFloor(Level(10.0f), Level(), true), 10.0f, 0.001f));
    // no floor under the water: the surface
    CHECK(GlideNear(*Mage::OrbGlideFloor(Level(), Level(14.0f), true), 14.0f, 0.001f));
    // a unit that does not walk on water: the floor, whatever the water
    CHECK(GlideNear(*Mage::OrbGlideFloor(Level(10.0f), Level(14.0f), false), 10.0f, 0.001f));
    CHECK(!Mage::OrbGlideFloor(Level(), Level(14.0f), false).has_value());
}

TEST(MageOrb_AGlideReachesTheSpeedOverTheSlowFallsTime)
{
    CHECK(GlideNear(Mage::OrbGlideDistance(10.0f, 4.0f), 7.529f, 0.005f));
    CHECK(GlideNear(Mage::OrbGlideDistance(10.0f, 50.0f), 73.24f, 0.01f));
    CHECK(GlideNear(Mage::OrbGlideDistance(1.0f, 4.0f), 0.753f, 0.001f));
    CHECK(GlideNear(Mage::OrbGlideDistance(10.0f, 1.0f), 3.220f, 0.005f));
    CHECK(GlideNear(Mage::OrbGlideDistance(10.0f, 0.0f), 0.0f, 0.0001f));
}

TEST(MageOrb_TheGlideLandsAHoverHeightOverTheFloorAheadAndRefusesARise)
{
    const Mage::OrbGlidePoint high = { 0.0f, 0.0f, 15.0f };

    std::optional<Mage::OrbGlidePoint> landing = Mage::OrbGlideLanding(high, 0.0f, 10.0f, 1.0f, FlatFloor);
    REQUIRE(landing.has_value());
    CHECK(GlideNear(landing->x, 7.53f, 0.01f));
    CHECK(GlideNear(landing->y, 0.0f, 0.001f));
    CHECK(GlideNear(landing->z, 11.0f, 0.001f));

    landing = Mage::OrbGlideLanding(high, 0.0f, 10.0f, 1.0f, SteppedFloor);
    REQUIRE(landing.has_value());
    CHECK(GlideNear(landing->x, 14.67f, 0.01f));
    CHECK(GlideNear(landing->z, 6.0f, 0.001f));

    CHECK(!Mage::OrbGlideLanding(high, 0.0f, 10.0f, 1.0f, RisingFloor).has_value());

    landing = Mage::OrbGlideLanding(high, 0.0f, 10.0f, 1.0f, FloorUnderTheStartOnly);
    REQUIRE(landing.has_value());
    CHECK(GlideNear(landing->x, 7.53f, 0.01f));
    CHECK(GlideNear(landing->z, 11.0f, 0.001f));
}

TEST(MageOrb_TheGlideStartsOnlyTwoHoverHeightsAboveTheFloor)
{
    const Mage::OrbGlidePoint within = { 0.0f, 0.0f, 11.9f };
    CHECK(!Mage::OrbGlideLanding(within, 0.0f, 10.0f, 1.0f, FlatFloor).has_value());

    const Mage::OrbGlidePoint atTheBand = { 0.0f, 0.0f, 12.0f };
    const std::optional<Mage::OrbGlidePoint> landing = Mage::OrbGlideLanding(atTheBand, 0.0f, 10.0f, 1.0f, FlatFloor);
    REQUIRE(landing.has_value());
    CHECK(GlideNear(landing->x, 3.22f, 0.01f));
    CHECK(GlideNear(landing->z, 11.0f, 0.001f));
}

TEST(MageOrb_TheLookAheadIsHalfASecondOfFlightAndAtLeastAYard)
{
    CHECK(GlideNear(Mage::OrbLookAhead(10.0f), 5.0f, 0.0001f));
    CHECK(GlideNear(Mage::OrbLookAhead(1.0f), 1.0f, 0.0001f));
    CHECK(GlideNear(Mage::OrbLookAhead(1.42857f), 1.0f, 0.0001f));
    CHECK(GlideNear(Mage::OrbLookAhead(20.0f), 10.0f, 0.0001f));
}

TEST(MageOrb_TheClimbGoesToTheHoverLineOverTheFloorAheadUpToTheLookAhead)
{
    typedef std::optional<float> Level;
    // a flat floor, and a sag within a quarter yard: no climb
    CHECK(!Mage::OrbClimbTo(11.0f, Level(10.0f), 1.0f, 5.0f).has_value());
    CHECK(!Mage::OrbClimbTo(11.0f, Level(10.2f), 1.0f, 5.0f).has_value());
    // a line 0.3 yd over the orb, one yard over it and at the look-ahead
    CHECK(GlideNear(*Mage::OrbClimbTo(11.0f, Level(10.3f), 1.0f, 5.0f), 11.3f, 0.001f));
    CHECK(GlideNear(*Mage::OrbClimbTo(11.0f, Level(11.0f), 1.0f, 5.0f), 12.0f, 0.001f));
    CHECK(GlideNear(*Mage::OrbClimbTo(11.0f, Level(15.0f), 1.0f, 5.0f), 16.0f, 0.001f));
    // a rise over the look-ahead is a wall
    CHECK(!Mage::OrbClimbTo(11.0f, Level(15.1f), 1.0f, 5.0f).has_value());
    // the snared crawl: a 1 yd look-ahead
    CHECK(GlideNear(*Mage::OrbClimbTo(11.0f, Level(10.5f), 1.0f, 1.0f), 11.5f, 0.001f));
    CHECK(!Mage::OrbClimbTo(11.0f, Level(12.5f), 1.0f, 1.0f).has_value());
    // no floor ahead, and a floor below the orb's line (the descent's, not the climb's)
    CHECK(!Mage::OrbClimbTo(11.0f, Level(), 1.0f, 5.0f).has_value());
    CHECK(!Mage::OrbClimbTo(11.0f, Level(9.0f), 1.0f, 5.0f).has_value());
}
