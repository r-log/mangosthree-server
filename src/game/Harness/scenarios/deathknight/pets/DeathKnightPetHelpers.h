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

#ifndef MANGOS_HARNESS_SCENARIOS_DEATHKNIGHT_PETS_DEATHKNIGHTPETHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_DEATHKNIGHT_PETS_DEATHKNIGHTPETHELPERS_H

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "entities/creature/Pet.h"
#include "entities/player/pets/PlayerPetCache.h"
#include "entities/unit/CharmInfo.h"

#include <string>
#include <vector>

/**
 * @file DeathKnightPetHelpers.h
 * @brief What the death knight's ghoul scenarios share: the fingerprints of the ghoul's spells, the ghouls he has, the
 * damage lines of any attacker and the ghouls' end.
 *
 * It names no spells/classes/deathknight/ header and calls no DeathKnight:: leaf.
 */

namespace Harness
{
    class DeathKnightPetScenario : public DeathKnightProofScenario
    {
    public:
        DeathKnightPetScenario(char const* name, int order, char const* ownCategory)
            : DeathKnightProofScenario(name, order, ownCategory) {}

    protected:
        static constexpr uint32 kRaiseDead = 46584;
        static constexpr uint32 kGuardianSummon = 46585;
        static constexpr uint32 kMasterOfGhouls = 52143;
        static constexpr uint32 kGhoul = 26125;
        static constexpr uint32 kClaw = 47468;
        static constexpr uint32 kClawStrike = 91776;
        static constexpr uint32 kGnaw = 47481;
        static constexpr uint32 kGnawStrike = 91800;
        static constexpr uint32 kLeap = 47482;
        static constexpr uint32 kHuddle = 47484;
        static constexpr uint32 kHuddleCrouch = 91838;
        static constexpr uint32 kDeathPact = 48743;

        std::vector<uint32> KitSpells() const override { return { kRaiseDead }; }
        std::vector<uint32> SpellsLearnedLater() const override { return { kMasterOfGhouls }; }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> const own =
            {
// 46584: 49 fields, fnv 3348cc65
{ 46584, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 46585 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 52150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 46585: 26 fields, fnv f4a25551
{ 46585, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 26125 }, { "eff0.EffectMiscValue_1", 829 }, { "eff0.EffectRadiusIndex_0", 44 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 91 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 52150: 26 fields, fnv 37b3e342
{ 52150, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 26125 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectRadiusIndex_0", 36 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 91 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 52143: 26 fields, fnv 963521e7
{ 52143, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -60000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47468: 26 fields, fnv 486cb2c3
{ 47468, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91776: 26 fields, fnv ae5a10f4
{ 91776, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47481: 26 fields, fnv 486cb2c3
{ 47481, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91800: 49 fields, fnv ffdbd22c
{ 91800, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47482: 26 fields, fnv 406610ee
{ 47482, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91809: 49 fields, fnv a6d8a053
{ 91809, { { "eff0.present", 1 }, { "eff0.Effect", 63 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 42 }, { "eff1.EffectAmplitude", 1077936128 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 16 }, { "eff1.EffectRadiusIndex_1", 16 }, { "eff1.EffectSpellClassMask.Flags", 1142562095622 }, { "eff1.ImplicitTarget_0", 65 }, { "eff1.ImplicitTarget_1", 86 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47484: 26 fields, fnv 1b2f1172
{ 47484, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91838: 26 fields, fnv b5abd8a0
{ 91838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48743: 72 fields, fnv 0a85838c
{ 48743, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 18 }, { "eff1.ImplicitTarget_1", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 10 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return DeathKnightPrints(own);
        }

        /// His living guardian ghouls, the pet not counted.
        static std::vector<Pet*> Guardians(Player& p)
        {
            std::vector<Pet*> found;
            p.CallForAllControlledUnits([&found](Unit* unit)
            {
                Pet* pet = unit->GetEntry() == kGhoul && unit->IsAlive() ? unit->GetMap()->GetPet(unit->GetObjectGuid())
                                                                        : NULL;
                if (pet)
                {
                    found.push_back(pet);
                }
            }, CONTROLLED_GUARDIANS);
            return found;
        }

        /// His living guardian ghoul; NULL for none.
        static Pet* Guardian(Player& p)
        {
            std::vector<Pet*> const found = Guardians(p);
            return found.empty() ? NULL : found.front();
        }

        /// His ghoul pet; NULL for none.
        static Pet* GhoulPet(Player& p)
        {
            Pet* pet = p.GetPet();
            return pet && pet->GetEntry() == kGhoul ? pet : NULL;
        }

        /// Raise Dead cast as the client's handler casts it, its cooldown taken off first.
        void Raise(Player& p, uint32 k)
        {
            ReadyAgain(p, kRaiseDead);
            CastAsHandler(&p, kRaiseDead, &p, uint8(k + 1));
        }

        /// Every ghoul of his ended, the pet with its saved row.
        void EndGhouls(Player& p)
        {
            while (Pet* guardian = p.FindGuardianWithEntry(kGhoul))
            {
                guardian->Unsummon(PET_SAVE_AS_DELETED, &p);
            }
            if (Pet* pet = GhoulPet(p))
            {
                uint32 const number = pet->GetCharmInfo() ? pet->GetCharmInfo()->GetPetNumber() : 0;
                pet->Unsummon(PET_SAVE_AS_DELETED, &p);
                if (number && p.GetPetCache().FindById(number))
                {
                    Pet::DeleteFromDB(number);
                    p.GetPetCache().ErasePet(number);
                    m_rec.Note("the pet's saved row was left and is deleted");
                }
            }
        }

        /// The damage lines of `spell` since `from`, whoever dealt them.
        static uint32 LinesSince(Recorder const& log, size_t from, uint32 spell)
        {
            std::string const text = " spell=" + std::to_string(spell) + " ";
            std::vector<Recorder::Seen> const& packets = log.Packets();
            uint32 found = 0;
            for (size_t i = from; i < packets.size(); ++i)
            {
                std::string fields;
                if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                    Trace::DecodeSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log.Roles(), fields) &&
                    fields.find(text) != std::string::npos)
                {
                    ++found;
                }
            }
            return found;
        }
    };
}

#endif
