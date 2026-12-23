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

/// Tests of the rule that a totem whose owner is a player takes its crit chance from its owner: UnitCombat::IsSpellCrit
/// reads the owner's spell crit field of the spell's school (PLAYER_SPELL_CRIT_PERCENTAGE1 + school) in place of the
/// creature's base chance (5 percent), and adds the victim's part as for any caster. A creature crits only when a player
/// owns it, so a totem with no player owner on the map never crits, and a player's own chance is his field as before.
/// The totem is a Totem with its update fields allocated (no map, template or AI), its owner a Player flagged in world
/// and registered so that a guid lookup finds it, never in a world; the hit is a row of the tests' own (a fire magic
/// damage spell at an enemy) put into the spell stores while a test runs. Scenario 1627 records a Searing Totem's
/// bolts at the owner's chance in play.

#include "support/TestHarness.h"
#include "Auth/BigNumber.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/creature/Totem.h"
#include "session/WorldSession.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <vector>

namespace
{
    // The spell ids and the categories id of the tests' own; no client spell and no other test in this binary holds them.
    uint32 const kHitSpell = 94281;                 // a fire magic damage spell at an enemy
    uint32 const kAuraSpell = 94282;                // an aura that raises the crit chance of every spell at its holder
    uint32 const kCategoriesMagic = 94283;

    SpellCategoriesEntry s_categoriesMagic;
    ServerSpell s_hit;
    ServerSpell s_aura;

    /// Puts the two spells into the spell store, their categories and their effects beside them; the categories and
    /// the effects once.
    void StoreRows()
    {
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            s_categoriesMagic = SpellCategoriesEntry();
            s_categoriesMagic.DefenseType = SPELL_DAMAGE_CLASS_MAGIC;
            sSpellCategoriesStore.SetEntry(kCategoriesMagic, &s_categoriesMagic);

            s_hit.Entry().ID = kHitSpell;
            s_hit.Entry().CategoriesID = kCategoriesMagic;
            s_hit.Entry().SchoolMask = SPELL_SCHOOL_MASK_FIRE;
            s_hit.effect.SpellID = kHitSpell;
            s_hit.effect.EffectIndex = EFFECT_INDEX_0;
            s_hit.effect.Effect = SPELL_EFFECT_SCHOOL_DAMAGE;
            s_hit.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            AddSpellEffectEntry(&s_hit.effect);

            s_aura.Entry().ID = kAuraSpell;
            s_aura.effect.SpellID = kAuraSpell;
            s_aura.effect.EffectIndex = EFFECT_INDEX_0;
            s_aura.effect.Effect = SPELL_EFFECT_APPLY_AURA;
            s_aura.effect.EffectAura = SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE;
            s_aura.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            AddSpellEffectEntry(&s_aura.effect);
        }
        sSpellStore.SetEntry(kHitSpell, &s_hit.Entry());
        sSpellStore.SetEntry(kAuraSpell, &s_aura.Entry());
    }

    /// Takes the two spells out of the spell store again.
    void ForgetRows()
    {
        sSpellStore.SetEntry(kHitSpell, NULL);
        sSpellStore.SetEntry(kAuraSpell, NULL);
    }

    /// A shaman of the guid `guidLow`: once it arrives it is flagged in world and registered, until it leaves.
    class OwnerPlayer : public Player
    {
        public:
            OwnerPlayer(WorldSession& session, uint32 guidLow) : Player(&session), m_arrived(false)
            {
                Object::_Create(guidLow, 0, HIGHGUID_PLAYER);
                SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_SHAMAN);
            }

            ~OwnerPlayer()
            {
                Leave();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            void Arrive()
            {
                Object::AddToWorld();
                sPlayerRegistry.Add(this);
                m_arrived = true;
            }

            void Leave()
            {
                if (m_arrived)
                {
                    sPlayerRegistry.Remove(this);
                    Object::RemoveFromWorld();
                    m_arrived = false;
                }
            }

            /// His update field `index` set to `value` as a stat recompute leaves it, without marking him for a client
            /// update: an arrived test player has no map, and SetFloatValue would reach GetMap's assert.
            void Sheet(uint16 index, float value)
            {
                m_floatValues[index] = value;
            }

        private:
            bool m_arrived;
    };

    /// A totem of the entry and the counter it is given, with its own base crit chance settable; never in a world.
    class CritTotem : public Totem
    {
        public:
            CritTotem(uint32 entry, uint32 counter)
            {
                _InitValues();
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
                SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
            }

            ~CritTotem()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            /// The base chance a creature has of its own: 5 by default.
            void BaseChance(int32 percent)
            {
                Combat().m_baseSpellCritChance = percent;
            }
    };

    /// A creature of the guid `guidLow` that holds an aura through the list of its type.
    class CritVictim : public Creature
    {
        public:
            explicit CritVictim(uint32 guidLow)
            {
                Object::_Create(guidLow, 50249, HIGHGUID_UNIT);
            }

            ~CritVictim()
            {
                for (AuraType type : m_listedTypes)
                {
                    Auras().ByType(type).clear();
                }
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            /// Puts `aura` in the list of `type`, so the unit's reads of that aura type read it.
            void ListAura(AuraType type, Aura* aura)
            {
                Auras().ByType(type).push_back(aura);
                m_listedTypes.push_back(type);
            }

            void Unlist(AuraType type)
            {
                Auras().ByType(type).clear();
            }

        private:
            std::vector<AuraType> m_listedTypes;
    };

    /// How many of `rolls` casts of the hit crit for `caster` at `victim`, in the school `mask`.
    int Crits(Unit& caster, Unit* victim, SpellSchoolMask mask, int rolls)
    {
        int crits = 0;
        for (int i = 0; i < rolls; ++i)
        {
            crits += caster.Combat().IsSpellCrit(victim, &s_hit.Entry(), mask, BASE_ATTACK, SPELL_DIRECT_DAMAGE) ? 1 : 0;
        }
        return crits;
    }

    uint16 const kFireSheet = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE);
    uint16 const kFrostSheet = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FROST);
    int const kRolls = 40;
}

TEST(ShamanTotemCrit_ATotemOfAPlayerCritsAtItsOwnersSpellCritChanceForTheSchoolAndNotAtItsOwn)
{
    StoreRows();
    {
        WorldSession session(94281, "totem crit", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
        OwnerPlayer owner(session, 94281);
        owner.Arrive();
        CritTotem totem(2523, 94281);
        totem.SetOwnerGuid(owner.GetObjectGuid());
        CHECK(totem.IsTotem());
        CHECK_EQ(s_hit.Entry().GetDmgClass(), uint32(SPELL_DAMAGE_CLASS_MAGIC));

        // The owner's fire field at 100: every bolt crits, whatever the totem's own chance is (0 here).
        totem.BaseChance(0);
        owner.Sheet(kFireSheet, 100.0f);
        CHECK_EQ(Crits(totem, NULL, SPELL_SCHOOL_MASK_FIRE, kRolls), kRolls);

        // The field at 0 and the totem's own chance at 100: none crits, the owner's field is read in place of the totem's.
        owner.Sheet(kFireSheet, 0.0f);
        totem.BaseChance(100);
        CHECK_EQ(Crits(totem, NULL, SPELL_SCHOOL_MASK_FIRE, kRolls), 0);

        // The field below 0 (the crit aura at -100 leaves a school close to -90): none crits.
        owner.Sheet(kFireSheet, -90.0f);
        CHECK_EQ(Crits(totem, NULL, SPELL_SCHOOL_MASK_FIRE, kRolls), 0);

        // The school of the spell picks the field: frost at 100 and fire at 0, a frost hit crits and a fire hit does not.
        owner.Sheet(kFireSheet, 0.0f);
        owner.Sheet(kFrostSheet, 100.0f);
        CHECK_EQ(Crits(totem, NULL, SPELL_SCHOOL_MASK_FROST, kRolls), kRolls);
        CHECK_EQ(Crits(totem, NULL, SPELL_SCHOOL_MASK_FIRE, kRolls), 0);

        // A player's own spell is his field as before: 100 crits, 0 does not.
        owner.Sheet(kFireSheet, 100.0f);
        CHECK_EQ(Crits(owner, NULL, SPELL_SCHOOL_MASK_FIRE, kRolls), kRolls);
        owner.Sheet(kFireSheet, 0.0f);
        CHECK_EQ(Crits(owner, NULL, SPELL_SCHOOL_MASK_FIRE, kRolls), 0);
    }
    ForgetRows();
    CHECK(sSpellStore.LookupEntry(kHitSpell) == NULL);
}

TEST(ShamanTotemCrit_ATotemWithNoPlayerOwnerOnTheMapNeverCrits)
{
    StoreRows();
    {
        WorldSession session(94282, "totem crit", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
        OwnerPlayer owner(session, 94282);
        owner.Sheet(kFireSheet, 100.0f);
        CritTotem totem(2523, 94282);
        totem.BaseChance(100);

        // No owner at all: a creature crits only when a player owns it, so even a base chance of 100 is nothing.
        CHECK_EQ(Crits(totem, NULL, SPELL_SCHOOL_MASK_FIRE, kRolls), 0);

        // A player owner the registry does not find (not arrived): nothing either.
        totem.SetOwnerGuid(owner.GetObjectGuid());
        CHECK_EQ(Crits(totem, NULL, SPELL_SCHOOL_MASK_FIRE, kRolls), 0);

        // A unit guid the lookup cannot find (the totem is in no world): nothing either.
        totem.SetOwnerGuid(ObjectGuid(HIGHGUID_UNIT, uint32(50249), uint32(94282)));
        CHECK_EQ(Crits(totem, NULL, SPELL_SCHOOL_MASK_FIRE, kRolls), 0);

        // The owner arrived: his field decides.
        owner.Arrive();
        totem.SetOwnerGuid(owner.GetObjectGuid());
        CHECK_EQ(Crits(totem, NULL, SPELL_SCHOOL_MASK_FIRE, kRolls), kRolls);
        owner.Leave();
    }
    ForgetRows();
}

TEST(ShamanTotemCrit_TheVictimsPartIsAddedToTheOwnersFieldAsForAnyCaster)
{
    StoreRows();
    {
        WorldSession session(94283, "totem crit", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
        OwnerPlayer owner(session, 94283);
        owner.Arrive();
        CritTotem totem(2523, 94283);
        totem.SetOwnerGuid(owner.GetObjectGuid());
        totem.BaseChance(0);
        CritVictim victim(94284);
        SpellEntry const* auraSpell = &s_aura.Entry();

        // A victim with nothing on it and the field at 0: nothing crits.
        owner.Sheet(kFireSheet, 0.0f);
        CHECK_EQ(Crits(totem, &victim, SPELL_SCHOOL_MASK_FIRE, kRolls), 0);

        // A victim that holds an aura of +100 to the crit chance of every spell cast at it: every bolt crits, the field
        // still 0.
        SpellAuraHolder* holder = new SpellAuraHolder(auraSpell, &victim, NULL, NULL, NULL);
        int32 points = 100;
        holder->AddAura(CreateAura(auraSpell, EFFECT_INDEX_0, &points, holder, &victim), EFFECT_INDEX_0);
        victim.ListAura(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE, holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
        CHECK_EQ(Crits(totem, &victim, SPELL_SCHOOL_MASK_FIRE, kRolls), kRolls);

        // The aura gone: back to the field.
        victim.Unlist(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE);
        delete holder;
        CHECK_EQ(Crits(totem, &victim, SPELL_SCHOOL_MASK_FIRE, kRolls), 0);
    }
    ForgetRows();
}
