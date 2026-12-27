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

/// Tests of the leaves of a hunter pet's scaling (pets/PetScaling.cpp) and of the haste a pet and its owner both hold.

#include "support/TestHarness.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/classes/hunter/pets/PetScaling.h"
#include "combat/PetOwnerShare.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"

#include <cmath>
#include <cstddef>
#include <vector>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI, which holds speed auras on the
    // lists the engine reads them from; it deletes their holders when it goes.
    class HastedUnit : public Creature
    {
        public:
            HastedUnit()
            {
                _InitValues();
            }

            ~HastedUnit()
            {
                for (AuraType type : m_types)
                {
                    Auras().ByType(type).clear();
                }
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Holds `spell`'s effect `index`.
            void Hold(SpellEntry const* spell, SpellEffectIndex index)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(spell, this, NULL, NULL, NULL);
                holder->AddAura(CreateAura(spell, index, NULL, holder, this), index);
                Aura* aura = holder->GetAuraByEffectIndex(index);
                Auras().AddAuraToModList(aura);
                m_types.push_back(aura->GetModifier()->m_auraname);
                m_held.push_back(holder);
            }

        private:
            std::vector<SpellAuraHolder*> m_held;
            std::vector<AuraType> m_types;
    };

    // Puts the effect `index` of `spellId`, an aura `type` of 30, into the effect store; `row` lives for the rest of the
    // run. The answer is the spell of `row`.
    SpellEntry const* StoreHaste(ServerSpell& row, uint32 spellId, SpellEffectIndex index, AuraType type)
    {
        row.Entry().ID = spellId;
        row.effect.SpellID = spellId;
        row.effect.EffectIndex = index;
        row.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        row.effect.EffectAura = type;
        row.effect.EffectBasePoints = 30;
        row.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(spellId, &row.Entry());
        AddSpellEffectEntry(&row.effect);
        return &row.Entry();
    }

    uint32 const FEROCITY = 87887;
    uint32 const CUNNING = 87884;
    uint32 const TENACITY = 87891;

    bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 1e-5f;
    }
}

TEST(HunterPetScaling_TheFileHoldsItsFourAuraAmountRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterPetScaling(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(4));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 34902u, 34903u, 34904u, 89446u })
    {
        CHECK(registry.Find<AuraAmountHook>(spellId) != NULL);
        CHECK(game.Find<AuraAmountHook>(spellId) == registry.Find<AuraAmountHook>(spellId));
    }

    // Hit, spell hit and expertise keep the data's 0: a pet's rolls already take its owner's hit.
    CHECK(game.Find<AuraAmountHook>(61017) == NULL);
}

TEST(HunterPetScaling_EachShareOfTheOwnersNumbers)
{
    CHECK_EQ(Hunter::PetHealthShare(0, FEROCITY, 85), 0);
    CHECK_EQ(Hunter::PetHealthShare(1, FEROCITY, 85), 0);
    CHECK_EQ(Hunter::PetHealthShare(100000, FEROCITY, 85), 63797);
    CHECK_EQ(Hunter::PetHealthShare(120000, FEROCITY, 85), 76556);
    CHECK_EQ(Hunter::PetHealthShare(100000, 0, 85), 63797);
    CHECK_EQ(Hunter::PetHealthShare(100000, CUNNING, 85), 69113);
    CHECK_EQ(Hunter::PetHealthShare(100000, TENACITY, 85), 74429);
    CHECK_EQ(Hunter::PetHealthShare(100000, FEROCITY, 1), 0);
    CHECK_EQ(Hunter::PetAttackPowerShare(0.0f), 0);
    CHECK_EQ(Hunter::PetAttackPowerShare(1.0f), 0);
    CHECK_EQ(Hunter::PetAttackPowerShare(10000.0f), 4250);
    CHECK_EQ(Hunter::PetAttackPowerShare(-100.0f), 0);
    CHECK_EQ(Hunter::PetSpellDamageShare(0.0f), 0);
    CHECK_EQ(Hunter::PetSpellDamageShare(1.0f), 0);
    CHECK_EQ(Hunter::PetSpellDamageShare(10000.0f), 1250);
    CHECK_EQ(Hunter::PetSpellDamageShare(-100.0f), 0);
    CHECK_EQ(Hunter::PetArmorShare(0), 0);
    CHECK_EQ(Hunter::PetArmorShare(1), 0);
    CHECK_EQ(Hunter::PetArmorShare(10000), 7000);
    CHECK_EQ(Hunter::PetArmorShare(12345), 8641);
    CHECK_EQ(Hunter::PetResistanceShare(0), 0);
    CHECK_EQ(Hunter::PetResistanceShare(1), 0);
    CHECK_EQ(Hunter::PetResistanceShare(100), 40);
    CHECK_EQ(Hunter::PetCrit(0.0f), 0);
    CHECK_EQ(Hunter::PetCrit(1.0f), 1);
    CHECK_EQ(Hunter::PetCrit(23.99f), 23);
}

// Pets of the retail 4.3.4 sniff (build 15595). A pet's maximum health is its level's base (6141 at 85, 1006 at 31,
// 198 at 10) and the share, x 1.05 of its family's passive and x its Great Stamina, within 2 health.
TEST(HunterPetScaling_TheHealthShareFitsTheCapturedPets)
{
    struct Captured
    {
        uint32 owner;
        uint32 marker;
        uint32 level;
        uint32 base;
        double stamina;
        int32 share;
        uint32 maximum;
    };
    Captured const pets[] =
    {
        { 153451, TENACITY, 85, 6141, 1.12, 114213, 141537 },   // turtle
        { 146381, CUNNING,  85, 6141, 1.00, 101169, 112675 },   // monkey
        { 1007,   CUNNING,  31, 1006, 1.00, 248,    1317 },     // monkey
        { 219,    TENACITY, 10, 198,  1.00, 17,     226 },      // boar
    };
    for (Captured const& pet : pets)
    {
        int32 const share = Hunter::PetHealthShare(pet.owner, pet.marker, pet.level);
        CHECK_EQ(share, pet.share);
        CHECK(std::fabs(double(pet.base + share) * 1.05 * pet.stamina - double(pet.maximum)) <= 2.0);
    }
}

TEST(HunterPetScaling_AHuntersPetStaminaAndHealthPercentage)
{
    CHECK_EQ(Combat::PetHealthPerStamina(2043, true), 14.0f);
    CHECK_EQ(Combat::PetHealthPerStamina(2043), 10.0f);
    // the captured change: 93865 of 101625 as the maximum fell to 92847 (85763 in the capture)
    CHECK_EQ(Combat::PetHealthKept(93865, 101625, 92847), 85757u);
    CHECK_EQ(Combat::PetHealthKept(101625, 101625, 92847), 92847u);
    CHECK_EQ(Combat::PetHealthKept(100, 100000, 100), 1u);
    CHECK_EQ(Combat::PetHealthKept(0, 100, 200), 1u);
}

TEST(HunterPetScaling_APetAndItsOwnerHoldNoHasteWithoutASharedAura)
{
    static ServerSpell row;
    SpellEntry const* spell = StoreHaste(row, 900861, EFFECT_INDEX_0, SPELL_AURA_HASTE_ALL);
    HastedUnit pet;
    HastedUnit owner;
    CHECK(Near(Combat::HasteHeldByBoth(pet, owner), 1.0f));

    // on the pet alone, or on the owner alone
    pet.Hold(spell, EFFECT_INDEX_0);
    CHECK(Near(Combat::HasteHeldByBoth(pet, owner), 1.0f));
    CHECK(Near(Combat::HasteHeldByBoth(owner, pet), 1.0f));
}

TEST(HunterPetScaling_AHasteAuraOnBothIsTakenOnce)
{
    static ServerSpell row;
    SpellEntry const* spell = StoreHaste(row, 900862, EFFECT_INDEX_0, SPELL_AURA_HASTE_ALL);
    HastedUnit pet;
    HastedUnit owner;
    pet.Hold(spell, EFFECT_INDEX_0);
    owner.Hold(spell, EFFECT_INDEX_0);
    CHECK(Near(Combat::HasteHeldByBoth(pet, owner), 1.3f));
}

TEST(HunterPetScaling_ASwingAndCastHasteOfOneSpellOnBothIsTakenOnce)
{
    // as Heroism: a melee and ranged haste effect beside a casting speed effect
    static ServerSpell swingRow;
    static ServerSpell castRow;
    SpellEntry const* spell = StoreHaste(swingRow, 900863, EFFECT_INDEX_0, SPELL_AURA_MOD_MELEE_RANGED_HASTE);
    StoreHaste(castRow, 900863, EFFECT_INDEX_1, SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK);
    sSpellStore.SetEntry(900863, &swingRow.Entry());
    HastedUnit pet;
    HastedUnit owner;
    pet.Hold(spell, EFFECT_INDEX_0);
    owner.Hold(spell, EFFECT_INDEX_0);
    // the owner holds the swing effect alone: his cast haste has nothing of it
    CHECK(Near(Combat::HasteHeldByBoth(pet, owner), 1.0f));
    owner.Hold(spell, EFFECT_INDEX_1);
    CHECK(Near(Combat::HasteHeldByBoth(pet, owner), 1.3f));
}
