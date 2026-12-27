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

#ifndef MANGOS_HARNESS_STAGEDHUNTERPET_H
#define MANGOS_HARNESS_STAGEDHUNTERPET_H

#include "StagedHunterScenario.h"
#include "HarnessAI.h"
#include "data/records/CreatureRecords.h"
#include "data/stores/KeyedRecordStore.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "entities/unit/CharmInfo.h"
#include "maps/Map.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <map>
#include <vector>

/**
 * @file StagedHunterPet.h
 * @brief StagedHunterPetScenario, the base of every scenario with a hunter's pet: a StagedHunterScenario that builds a
 * pet of the type HUNTER_PET in memory, reads it, ends it and prints the spells of its family.
 *
 * It names no spells/classes/hunter/ header and calls no Hunter:: leaf, so that it builds on master as on the head;
 * later changes extend it append-only.
 */

namespace Harness
{
    /**
     * A level 85 orc hunter (StagedHunterScenario) who can be given a pet. BuildHunterPet makes one as the server makes
     * a hunter's pet that is loaded, with no `character_pet` row; the scenario ends it before the run ends (EndPet; a
     * pet a spell made, whose row was saved, by EndSavedPet). No pet number or guid reaches a trace or a note.
     */
    class StagedHunterPetScenario : public StagedHunterScenario
    {
    public:
        StagedHunterPetScenario(char const* name, int order, char const* ownCategory)
            : StagedHunterScenario(name, order, ownCategory) {}

    protected:
        /// CreatureFamily.dbc ids.
        enum Family
        {
            FAMILY_WOLF         = 1,
            FAMILY_CAT          = 2,
            FAMILY_BEAR         = 4,
            FAMILY_GORILLA      = 9,
            FAMILY_BIRD_OF_PREY = 26,
            FAMILY_WIND_SERPENT = 27,
            FAMILY_DEVILSAUR    = 39,
            FAMILY_SPIRIT_BEAST = 46,
            FAMILY_TURTLE       = 21,
            FAMILY_FOX          = 50
        };

        /// "Hunter Pet Scaling 01" to "05" of the client's data.
        static constexpr uint32 kPetScaling[5] = { 34902, 34903, 34904, 61017, 89446 };

        /// What BuildHunterPet builds.
        struct PetPlan
        {
            uint32 family = FAMILY_CAT;
            uint32 level = 85;                 ///< put on it after it is made, also below the owner's
            std::vector<uint32> talents;       ///< rank spells, learnt by Pet::learnSpell
            uint32 focus = 100;
            bool keepAI = false;               ///< its own PetAI runs (autocast scenarios)
            float x = 4.0f;                    ///< yards in front of the hunter
        };

        /// The lowest creature entry of `family` that is a tameable beast (CREATURE_TYPEFLAGS_TAMEABLE); 0 for none.
        static uint32 EntryOf(uint32 family)
        {
            uint32 const end = sObjectMgr.GetCreatureTemplates().GetMaxEntry();
            for (uint32 entry = 1; entry < end; ++entry)
            {
                CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(entry);
                if (info && info->CreatureType == CREATURE_TYPE_BEAST && info->Family == family &&
                    (info->CreatureTypeFlags & CREATURE_TYPEFLAGS_TAMEABLE) != 0)
                {
                    return entry;
                }
            }
            return 0;
        }

        /// A hunter pet of `owner` in memory, in front of him, at `plan`'s level, at full health, with `plan`'s talents
        /// and focus; its stats follow its auras, as a loaded pet's do. NULL (noted) when he has a pet already, the
        /// family has no creature or Pet::Create fails. The scenario ends it by EndPet.
        Pet* BuildHunterPet(Player& owner, PetPlan const& plan)
        {
            Map* map = GetMap();
            uint32 const entry = EntryOf(plan.family);
            CreatureInfo const* info = entry ? ObjectMgr::GetCreatureTemplate(entry) : NULL;
            if (!map || !info || owner.GetPet())
            {
                m_rec.Note("no hunter pet: no map, a pet already, or no tameable creature of family " + U(plan.family));
                return NULL;
            }
            float const facing = owner.Where().Facing();
            float const x = owner.Where().X() + plan.x * std::cos(facing);
            float const y = owner.Where().Y() + plan.x * std::sin(facing);
            Load(x, y);
            Pet* pet = new Pet(HUNTER_PET);
            CreatureCreatePos pos(map, x, y, Ground(x, y, owner.Where().Z()), facing, 1);
            uint32 const petNumber = sObjectMgr.GeneratePetNumber();
            if (!pet->Create(map->GenerateLocalLowGuid(HIGHGUID_PET), pos, info, petNumber))
            {
                delete pet;
                m_rec.Note("no hunter pet: Pet::Create failed for creature " + U(entry));
                return NULL;
            }
            pet->SetSpawn(pos);
            pet->SetPowerType(POWER_FOCUS);
            pet->SetOwnerGuid(owner.GetObjectGuid());      // before InitStatsForLevel and AIM_Initialize
            pet->SetCreatorGuid(owner.GetObjectGuid());
            pet->setFaction(owner.getFaction());
            pet->SetUInt32Value(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
            pet->SetUInt32Value(UNIT_FIELD_PET_NAME_TIMESTAMP, 0);
            pet->SetCanModifyStats(true);                  // as LoadPetFromDB does
            pet->InitStatsForLevel(plan.level);
            pet->GetCharmInfo()->SetPetNumber(petNumber, pet->isControlled());
            pet->GetCharmInfo()->SetReactState(REACT_DEFENSIVE);
            pet->InitPetCreateSpells();
            pet->InitLevelupSpellsForLevel();
            pet->InitTalentForLevel();
            pet->SetActiveObjectState(true);               // before Map::Add
            map->Add<Creature>(pet);
            pet->AIM_Initialize();
            HarnessAI* recording = new HarnessAI(pet, pet->AI(), this);
            pet->SetAI(recording);
            if (!plan.keepAI)
            {
                delete recording->Release();               // as Scenario::BuildOwnedPet does
            }
            owner.SetPet(pet);
            for (uint32 talent : plan.talents)
            {
                pet->learnSpell(talent);
            }
            pet->SetHealth(pet->GetMaxHealth());
            SetPetFocus(*pet, plan.focus);
            return pet;
        }

        /// `owner`'s pet; NULL when he has none.
        static Pet* PetOf(Player& owner)
        {
            return owner.GetPet();
        }

        /// The end of a pet of BuildHunterPet: the owner is taken off it first, so that nothing saves a row for it.
        static void EndPet(Player& owner)
        {
            if (Pet* pet = owner.GetPet())
            {
                pet->SetOwnerGuid(ObjectGuid());
                owner.SetPet(NULL);
                owner.RemovePetActionBar();
                pet->Unsummon(PET_SAVE_NOT_IN_SLOT);
            }
        }

        /// The end of a pet that a spell made: the `character_pet` row it saved is deleted with it (as
        /// StagedWarlockScenario::EndSummonedDemon does).
        static void EndSavedPet(Player& owner)
        {
            if (Pet* pet = owner.GetPet())
            {
                pet->Unsummon(PET_SAVE_AS_DELETED);
            }
        }

        /// The pet's focus set to `points`, held to its maximum; the value held.
        static uint32 SetPetFocus(Pet& pet, uint32 points)
        {
            pet.SetPower(POWER_FOCUS, std::min<uint32>(points, pet.GetMaxPower(POWER_FOCUS)));
            return PetFocus(pet);
        }

        /// The focus the pet holds.
        static uint32 PetFocus(Pet const& pet)
        {
            return pet.GetPower(POWER_FOCUS);
        }

        /// The owner's maximum health and cast haste (UNIT_MOD_CAST_HASTE: below 1 for haste) set by call, so that a
        /// line's values follow from the client data alone. A stat change of the owner reckons them anew: call it again
        /// before every read.
        static void HoldOwner(Player& owner, uint32 maxHealth, float castHaste)
        {
            owner.SetMaxHealth(maxHealth);
            owner.SetFloatValue(UNIT_MOD_CAST_HASTE, castHaste);
        }

        /// What ReadPet reads of a pet.
        struct PetRead
        {
            uint32 maxHealth = 0;
            int32 attackPower = 0;     ///< the field and its positive mods
            int32 spellDamage = 0;     ///< SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE)
            int32 armor = 0;
            int32 nature = 0;
            int32 crit = 0;            ///< total of SPELL_AURA_MOD_ALL_CRIT_CHANCE
            float castHaste = 1.0f;
            float swing = 0.0f;        ///< UNIT_FIELD_BASEATTACKTIME, ms
            uint32 scaling = 0;        ///< how many of kPetScaling it holds
        };

        static PetRead ReadPet(Pet& pet)
        {
            PetRead read;
            read.maxHealth = pet.GetMaxHealth();
            read.attackPower =
                pet.GetInt32Value(UNIT_FIELD_ATTACK_POWER) + pet.GetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS);
            read.spellDamage = pet.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE);
            read.armor = int32(pet.GetArmor());
            read.nature = int32(pet.GetResistance(SPELL_SCHOOL_NATURE));
            read.crit = pet.Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE);
            read.castHaste = pet.GetFloatValue(UNIT_MOD_CAST_HASTE);
            read.swing = pet.GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
            for (uint32 spell : kPetScaling)
            {
                read.scaling += pet.Auras().GetSpellAuraHolder(spell) ? 1u : 0u;
            }
            return read;
        }

        /// The prints of every spell a pet of `family` learns without talents (its family's skill line and line 270)
        /// and of those they trigger, appended to `prints`; a spell the list already holds is not added again. A family
        /// that Family does not name gets the spells of line 270 alone.
        static void AppendPetPrints(std::vector<SpellPrint>& prints, uint32 family)
        {
            static std::map<uint32, std::vector<uint32> > const own =
            {
                { FAMILY_WOLF, { 17223, 17253, 24604, 87887 } },
                { FAMILY_CAT, { 16827, 17210, 24450, 87887, 93435 } },
                { FAMILY_BEAR, { 16827, 17208, 50256, 87891, 94019 } },
                { FAMILY_GORILLA, { 17214, 26090, 49966, 87891 } },
                { FAMILY_BIRD_OF_PREY, { 16827, 17216, 87884, 91644, 94022 } },
                { FAMILY_WIND_SERPENT, { 17222, 17253, 24844, 87884 } },
                { FAMILY_DEVILSAUR, { 17253, 54676, 54680, 87887, 90309, 93273 } },
                { FAMILY_SPIRIT_BEAST, { 16827, 61199, 87887, 90328, 90361, 93273, 93435 } },
                { FAMILY_TURTLE, { 17221, 17253, 87891 } },
                { FAMILY_FOX, { 17253, 87467, 87884 } },
            };
            static std::vector<uint32> const common =
            {
                1742, 2649, 8875, 19580, 19581, 19582, 19589, 19591, 19615, 20782, 20784, 34666, 34667, 34675,
                34902, 34903, 34904, 53397, 53412, 55566, 61017, 65220, 83408, 83727, 88680, 89446, 94003
            };

            std::vector<uint32> wanted = common;
            std::map<uint32, std::vector<uint32> >::const_iterator const more = own.find(family);
            if (more != own.end())
            {
                wanted.insert(wanted.end(), more->second.begin(), more->second.end());
            }
            for (SpellPrint const& print : PetSpellPrints())
            {
                if (std::find(wanted.begin(), wanted.end(), print.spell) == wanted.end())
                {
                    continue;
                }
                bool held = false;
                for (SpellPrint const& other : prints)
                {
                    held = held || other.spell == print.spell;
                }
                if (!held)
                {
                    prints.push_back(print);
                }
            }
        }

    private:
        /// The fingerprints of every spell of the families Family names, each once.
        static std::vector<SpellPrint> const& PetSpellPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 1742: 49 fields, fnv 08044795
{ 1742, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2649: 26 fields, fnv 1920a525
{ 2649, { { "eff0.present", 1 }, { "eff0.Effect", 63 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1069547520 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8875: 49 fields, fnv 79df7074
{ 8875, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 4398046511104 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16827: 26 fields, fnv 3284c579
{ 16827, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 17208: 72 fields, fnv 9b4f9042
{ 17208, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 133 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 17210: 72 fields, fnv 9b4f9042
{ 17210, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 133 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 17214: 72 fields, fnv 9b4f9042
{ 17214, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 133 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 17216: 72 fields, fnv 9b4f9042
{ 17216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 133 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 17221: 72 fields, fnv 9b4f9042
{ 17221, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 133 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 17222: 72 fields, fnv 9b4f9042
{ 17222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 133 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 17223: 72 fields, fnv 9b4f9042
{ 17223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 133 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 17253: 26 fields, fnv 3284c579
{ 17253, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19580: 26 fields, fnv a1efa568
{ 19580, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19581: 26 fields, fnv 04b483dc
{ 19581, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 133 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19582: 26 fields, fnv 57bbf8b1
{ 19582, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19589: 26 fields, fnv a75285f5
{ 19589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 110 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19591: 49 fields, fnv 54c3d904
{ 19591, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 52 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 57 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 19615: 26 fields, fnv c93d31fc
{ 19615, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20782: 49 fields, fnv f8a07f32
{ 20782, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 157 }, { "eff0.EffectBasePoints", -46 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 214 }, { "eff1.EffectBasePoints", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20784: 26 fields, fnv ffa3c5bd
{ 20784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 19615 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 24450: 72 fields, fnv 84a6c097
{ 24450, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 16 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 65 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 24604: 26 fields, fnv 38facd21
{ 24604, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 24844: 26 fields, fnv d49e7222
{ 24844, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26090: 26 fields, fnv 4daf6710
{ 26090, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34666: 49 fields, fnv e77fc234
{ 34666, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34667: 26 fields, fnv a6e57572
{ 34667, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34675: 26 fields, fnv b0d0ac41
{ 34675, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34902: 72 fields, fnv 3f9b767d
{ 34902, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 230 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 99 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 13 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 34903: 72 fields, fnv d2491dba
{ 34903, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 22 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 22 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 8 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 34904: 72 fields, fnv c776ad35
{ 34904, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 22 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 64 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 22 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 49966: 26 fields, fnv 3284c579
{ 49966, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50256: 26 fields, fnv 6d1a5bc0
{ 50256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53397: 26 fields, fnv 501ace64
{ 53397, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.EffectTriggerSpell", 53412 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53412: 26 fields, fnv 35a11501
{ 53412, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 27 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54676: 72 fields, fnv bb296347
{ 54676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 133 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 54680: 26 fields, fnv 6f23ff9c
{ 54680, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55566: 26 fields, fnv 5b355a82
{ 55566, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 124 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61017: 72 fields, fnv 1f7e5d18
{ 61017, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 240 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 61199: 72 fields, fnv 9b4f9042
{ 61199, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 133 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 65220: 26 fields, fnv c98cbb9b
{ 65220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 310 }, { "eff0.EffectBasePoints", -90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 83408: 26 fields, fnv cbcb14a9
{ 83408, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 163 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 83727: 26 fields, fnv cbe461e1
{ 83727, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87467: 72 fields, fnv 9b4f9042
{ 87467, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 133 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 87884: 49 fields, fnv dc56aa5f
{ 87884, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87887: 49 fields, fnv dc56aa5f
{ 87887, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87891: 49 fields, fnv dc56aa5f
{ 87891, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 88680: 26 fields, fnv eb1f9832
{ 88680, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89446: 72 fields, fnv 6cbf1986
{ 89446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 193 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 123 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 90309: 26 fields, fnv 38facd21
{ 90309, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90328: 72 fields, fnv d2eaf903
{ 90328, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 16 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 65 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 90361: 49 fields, fnv 32ea6eb8
{ 90361, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 91644: 49 fields, fnv 3bf8eaa7
{ 91644, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 278 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 3 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93273: 26 fields, fnv 07d15130
{ 93273, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93435: 49 fields, fnv b2d9fdf6
{ 93435, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94003: 26 fields, fnv cbe461e1
{ 94003, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94019: 49 fields, fnv 55175a8c
{ 94019, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 12 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 94022: 26 fields, fnv 231e36a4
{ 94022, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }
    };
}

#endif
