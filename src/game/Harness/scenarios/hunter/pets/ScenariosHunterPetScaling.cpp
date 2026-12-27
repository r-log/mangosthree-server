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

#include "Harness/scenarios/hunter/pets/HunterPetScalingHelpers.h"
#include "spells/auras/SpellAuras.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetScaling.cpp
 * @brief What a hunter's pet takes of its owner through its scaling passives: health, power, armor, resistance, crit,
 * the passives his talents fill, and the guard that other classes' pets keep their numbers. Orders 2651 to 2654, 2657
 * and 2658.
 */

namespace Harness
{
    namespace
    {

        /**
         * S2651 `hunter-pet-health`: a cat beside an owner held at 100000 maximum health, then at 120000, then at
         * 100000 with Great Stamina (61688, 12%) on the pet.
         *
         * `base=<maximum>,gain=<more at 120000>,stamina=<maximum with 61688>`. OK at
         * `base=73434,gain=13397,stamina=82247`: (6141 + int(0.637971 x owner)) x 1.05 of the family's passive, x 1.12.
         * The old code takes 30% of the owner's stamina, so nothing moves with his health: `gain=0`.
         */
        class HunterPetHealth : public CatScenario
        {
        public:
            HunterPetHealth() : CatScenario("hunter-pet-health", 2651, "hunterPetHealth") {}

        protected:
            uint32 StepCount() const override { return 3; }

            std::vector<SpellPrint> Extras() const override
            {
                return {
// 61688: 26 fields, fnv 9fbf717f
{ 61688, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 133 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void Act(uint32 k, Player& p, Pet& pet) override
            {
                if (k == 2)
                {
                    pet.learnSpell(kGreatStamina);
                }
                HoldOwner(p, k == 1 ? 120000 : 100000, 1.0f);
            }

            void Read(uint32 k, Player& /*p*/, Pet& pet) override
            {
                m_health[k] = int64(ReadPet(pet).maxHealth);
                m_rec.Note("pet maximum health " + std::to_string(m_health[k]));
            }

            std::string Verdict() const override
            {
                std::string const line = "base=" + std::to_string(m_health[0]) +
                                         ",gain=" + std::to_string(m_health[1] - m_health[0]) +
                                         ",stamina=" + std::to_string(m_health[2]);
                return Judge(line, "base=73434,gain=13397,stamina=82247",
                             "the pet holds 0.637971 of its owner's maximum health, live, and its percents on top");
            }

        private:
            static constexpr uint32 kGreatStamina = 61688;

            int64 m_health[3] = {};
        };

        /**
         * S2652 `hunter-pet-health-moves`: a full pet while its owner goes from 100000 to 120000 maximum health, then
         * one 2000 below full (84831 of 86831) while he goes back. Each change is followed by the call
         * Pet::Update makes, at the step's act, so that no regeneration tick falls between.
         *
         * `moved=<health gained>,full=<0|1>,below=<missing>`. OK at `moved=13397,full=1,below=1692`: the hurt pet
         * keeps its percentage. The old code at `moved=0,full=1,below=2000`.
         */
        class HunterPetHealthMoves : public CatScenario
        {
        public:
            HunterPetHealthMoves() : CatScenario("hunter-pet-health-moves", 2652, "hunterPetHealthMoves") {}

        protected:
            uint32 StepCount() const override { return 1; }

            void Act(uint32 /*k*/, Player& p, Pet& pet) override
            {
                Follow(p, pet, 100000);
                pet.SetHealth(pet.GetMaxHealth());
                int64 const before = int64(pet.GetHealth());
                Follow(p, pet, 120000);
                m_moved = int64(pet.GetHealth()) - before;
                m_full = pet.GetHealth() == pet.GetMaxHealth() ? 1 : 0;
                pet.SetHealth(pet.GetMaxHealth() - 2000);
                Follow(p, pet, 100000);
                m_below = int64(pet.GetMaxHealth()) - int64(pet.GetHealth());
            }

            void Read(uint32 /*k*/, Player& /*p*/, Pet& /*pet*/) override {}

            std::string Verdict() const override
            {
                std::string const line = "moved=" + std::to_string(m_moved) + ",full=" + std::to_string(m_full) +
                                         ",below=" + std::to_string(m_below);
                return Judge(line, "moved=13397,full=1,below=1692",
                             "a full pet stays full and a hurt one keeps its percentage");
            }

        private:
            static void Follow(Player& p, Pet& pet, uint32 ownerHealth)
            {
                HoldOwner(p, ownerHealth, 1.0f);
                pet.UpdateOwnerScaling();
            }

            int64 m_moved = -1;
            int64 m_full = -1;
            int64 m_below = -1;
        };

        /**
         * S2653 `hunter-pet-power`: the owner's ranged attack power held at 10000, then 20000; then his armor raised by
         * 10000 and his nature resistance by 100. Each number is what the pet gained.
         *
         * `ap=<n>,spell=<n>,armor=<n>,nature=<n>`, `spell` the pet's nature spell damage with its bonus damage. OK at
         * `ap=4250,spell=1250,armor=7000,nature=40`; the old code at `ap=2200,spell=1287,armor=3500,nature=40`.
         */
        class HunterPetPower : public CatScenario
        {
        public:
            HunterPetPower() : CatScenario("hunter-pet-power", 2653, "hunterPetPower") {}

        protected:
            uint32 StepCount() const override { return 3; }

            void Act(uint32 k, Player& p, Pet& /*pet*/) override
            {
                if (k < 2)
                {
                    int32 const held = HoldRangedPower(p, k == 0 ? 10000 : 20000);
                    m_rec.Note("owner ranged attack power " + std::to_string(held));
                    return;
                }
                p.HandleStatModifier(UNIT_MOD_ARMOR, TOTAL_VALUE, 10000.0f, true);
                p.HandleStatModifier(UNIT_MOD_RESISTANCE_NATURE, TOTAL_VALUE, 100.0f, true);
            }

            void Read(uint32 k, Player& p, Pet& pet) override
            {
                PetRead const read = ReadPet(pet);
                m_reads[k][0] = read.attackPower;
                m_reads[k][1] = read.spellDamage + pet.GetBonusDamage();
                m_reads[k][2] = read.armor;
                m_reads[k][3] = read.nature;
                m_rec.Note("pet ap=" + std::to_string(m_reads[k][0]) + " spell=" + std::to_string(m_reads[k][1]) +
                           " armor=" + std::to_string(read.armor) + " nature=" + std::to_string(read.nature) +
                           "; owner armor=" + std::to_string(p.GetArmor()) +
                           " nature=" + std::to_string(p.GetResistance(SPELL_SCHOOL_NATURE)));
            }

            std::string Verdict() const override
            {
                std::string const line = "ap=" + std::to_string(m_reads[1][0] - m_reads[0][0]) +
                                         ",spell=" + std::to_string(m_reads[1][1] - m_reads[0][1]) +
                                         ",armor=" + std::to_string(m_reads[2][2] - m_reads[1][2]) +
                                         ",nature=" + std::to_string(m_reads[2][3] - m_reads[1][3]);
                return Judge(line, "ap=4250,spell=1250,armor=7000,nature=40",
                             "42.5% and 12.5% of ranged attack power, 70% of armor, 40% of a resistance");
            }

        private:
            int64 m_reads[3][4] = {};
        };

        /**
         * S2654 `hunter-pet-crit`: the pet's all-crit aura against its owner's ranged crit, and its own hit auras right
         * after it is built and after it has followed him: a pet's rolls take his hit already, so they stay 0. His ranged
         * crit is held at 12%, as he has less than 1% without gear.
         *
         * `crit=<owner|n>,hit=<once|n>`. OK at `crit=owner,hit=once`; the old code at `crit=0,hit=once`.
         */
        class HunterPetCrit : public CatScenario
        {
        public:
            HunterPetCrit() : CatScenario("hunter-pet-crit", 2654, "hunterPetCrit") {}

        protected:
            uint32 StepCount() const override { return 1; }

            void Act(uint32 /*k*/, Player& p, Pet& pet) override
            {
                p.SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 12.0f);
                m_hitBefore = HitAuras(pet);
            }

            void Read(uint32 /*k*/, Player& p, Pet& pet) override
            {
                m_crit = ReadPet(pet).crit;
                m_ownerCrit = int32(p.GetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE));
                m_hitAfter = HitAuras(pet);
                m_rec.Note("pet crit " + std::to_string(m_crit) + ", owner ranged crit " +
                           std::to_string(m_ownerCrit) + ", pet hit auras " + std::to_string(m_hitBefore) + " then " +
                           std::to_string(m_hitAfter));
            }

            std::string Verdict() const override
            {
                bool const owners = m_ownerCrit > 0 && m_crit == m_ownerCrit;
                std::string const line = std::string("crit=") + (owners ? "owner" : std::to_string(m_crit)) +
                                         ",hit=" + (!m_hitBefore && !m_hitAfter ? "once" : std::to_string(m_hitAfter));
                return Judge(line, "crit=owner,hit=once",
                             "the pet crits as often as its owner does, and his hit is not counted twice");
            }

        private:
            static int32 HitAuras(Pet const& pet)
            {
                return pet.Auras().GetTotalAuraModifier(SPELL_AURA_MOD_HIT_CHANCE) +
                       pet.Auras().GetTotalAuraModifier(SPELL_AURA_MOD_SPELL_HIT_CHANCE);
            }

            int32 m_crit = 0;
            int32 m_ownerCrit = 0;
            int32 m_hitBefore = 0;
            int32 m_hitAfter = 0;
        };

        /**
         * S2657 `hunter-pet-others-keep`: a warlock's Felhunter, a death knight's ghoul (26125) and a mage's Water
         * Elemental (510), each beside a friend of its class; every owner's ranged attack power raised by 10000. The
         * nine numbers ReadPet reads of each pet are the same before and after.
         *
         * `felhunter=<same|changed>,ghoul=...,water=...`. A guard, OK on both trees at `same` three times.
         */
        class HunterPetOthersKeep : public StagedHunterPetScenario
        {
        public:
            HunterPetOthersKeep() : StagedHunterPetScenario("hunter-pet-others-keep", 2657, "hunterPetOthersKeep") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override { return HunterPrints(); }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= 2 || !p)
                {
                    return;
                }
                if (!atRead)
                {
                    for (uint32 n = 0; n < kPets; ++n)
                    {
                        if (k == 0)
                        {
                            Build(n);
                        }
                        else if (Player* owner = Owner(n))
                        {
                            HoldRangedPower(*owner, int32(owner->GetTotalAttackPowerValue(RANGED_ATTACK)) + 10000);
                        }
                    }
                    return;
                }
                for (uint32 n = 0; n < kPets; ++n)
                {
                    Player* owner = Owner(n);
                    Pet* pet = owner ? PetOf(*owner) : NULL;
                    if (!pet)
                    {
                        continue;
                    }
                    m_reads[k][n] = Text(ReadPet(*pet));
                    m_rec.Note(std::string(kNames[n]) + " " + m_reads[k][n]);
                    if (k == 1)
                    {
                        EndPet(*owner);
                    }
                }
                if (k == 1)
                {
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                std::string line;
                bool ok = true;
                for (uint32 n = 0; n < kPets; ++n)
                {
                    if (m_reads[0][n].empty() || m_reads[1][n].empty())
                    {
                        return std::string("BUG(no ") + kNames[n] + " was built and read)";
                    }
                    bool const same = m_reads[0][n] == m_reads[1][n];
                    line += (n ? "," : "") + std::string(kNames[n]) + (same ? "=same" : "=changed");
                    ok = ok && same;
                }
                return line + (ok ? "(OK: " : "(BUG: ") + "no other class's pet takes its owner's ranged power)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kPets = 3;
            static constexpr char const* kNames[kPets] = { "felhunter", "ghoul", "water" };

            void Build(uint32 n)
            {
                static uint8 const classes[kPets] = { CLASS_WARLOCK, CLASS_DEATH_KNIGHT, CLASS_MAGE };
                static uint32 const entries[kPets] = { 417, 26125, 510 };
                Player* owner = FriendCaster(classes[n]);
                if (!owner)
                {
                    return;
                }
                m_owners[n] = owner->GetObjectGuid();
                BuildOwnedPet(owner, entries[n], owner->Where().X() + 2.0f, owner->Where().Y(),
                              owner->Where().Facing());
            }

            Player* Owner(uint32 n)
            {
                for (OwnedPlayer const& spawned : SpawnedPlayers())
                {
                    if (spawned.guid == m_owners[n])
                    {
                        return spawned.player;
                    }
                }
                return NULL;
            }

            static std::string Text(PetRead const& read)
            {
                char text[192];
                std::snprintf(text, sizeof(text), "%u/%d/%d/%d/%d/%d/%.4f/%.1f/%u", read.maxHealth, read.attackPower,
                              read.spellDamage, read.armor, read.nature, read.crit, read.castHaste, read.swing,
                              read.scaling);
                return text;
            }

            ObjectGuid m_owners[kPets];
            std::string m_reads[2][kPets];
        };

        /**
         * S2658 `hunter-pet-talent-late`: Bestial Discipline's third rank (82687) learnt and unlearnt with the pet out;
         * the amount of its Tamed Pet Passive 19589, which the talent's modifier fills, before, after and after that.
         *
         * `before=<n>,after=<n>,off=<n>`. OK at `before=0,after=30,off=0`. It is unlearnt without its lower ranks, as a
         * reset of the talents does it.
         */
        class HunterPetTalentLate : public CatScenario
        {
        public:
            HunterPetTalentLate() : CatScenario("hunter-pet-talent-late", 2658, "hunterPetTalentLate") {}

        protected:
            uint32 StepCount() const override { return 3; }

            std::vector<SpellPrint> Extras() const override
            {
                return {
// 82687: 26 fields, fnv a5c752c5
{ 82687, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            std::vector<uint32> SpellsLearnedLater() const override { return { kBestialDiscipline }; }

            void Act(uint32 k, Player& p, Pet& /*pet*/) override
            {
                if (k == 1)
                {
                    p.learnSpell(kBestialDiscipline, false);
                }
                else if (k == 2)
                {
                    p.removeSpell(kBestialDiscipline, false, false);
                }
            }

            void Read(uint32 k, Player& /*p*/, Pet& pet) override
            {
                SpellAuraHolder const* holder = pet.Auras().GetSpellAuraHolder(kTamedPassive);
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                m_amount[k] = aura ? aura->GetModifier()->m_amount : -1;
                m_rec.Note("pet passive amount " + std::to_string(m_amount[k]));
            }

            std::string Verdict() const override
            {
                std::string const line = "before=" + std::to_string(m_amount[0]) +
                                         ",after=" + std::to_string(m_amount[1]) +
                                         ",off=" + std::to_string(m_amount[2]);
                return Judge(line, "before=0,after=30,off=0",
                             "a talent learnt or unlearnt with the pet out reaches its passive");
            }

        private:
            static constexpr uint32 kBestialDiscipline = 82687;
            static constexpr uint32 kTamedPassive = 19589;

            int32 m_amount[3] = {};
        };
    }

    void RegisterHunterPetScalingScenarios(Runner& r)
    {
        r.Register(new HunterPetHealth());
        r.Register(new HunterPetHealthMoves());
        r.Register(new HunterPetPower());
        r.Register(new HunterPetCrit());
        r.Register(new HunterPetOthersKeep());
        r.Register(new HunterPetTalentLate());
    }
}
