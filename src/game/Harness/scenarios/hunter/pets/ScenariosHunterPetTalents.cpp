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

#include "Harness/StagedHunterPet.h"
#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "WorldPacket.h"
#include "combat/ThreatManager.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/PetHandlers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetTalents.cpp
 * @brief Heart of the Phoenix (55709), Carrion Feeder (54044), Guard Dog (53179), Silverback (62765) and Improved
 * Cower (53180, 53181) on a hunter's pet.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the scenarios of the pet's own talents share: the prints, the client's pet action and a percent.
         */
        class HunterPetTalentScenario : public StagedHunterPetScenario
        {
        public:
            HunterPetTalentScenario(char const* name, int order, char const* ownCategory)
                : StagedHunterPetScenario(name, order, ownCategory) {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints();
                AppendPetPrints(prints, FAMILY_CAT);
                std::vector<SpellPrint> const talents =
                {
// 55709: 26 fields, fnv f0d1f6c1
{ 55709, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54114: 49 fields, fnv 8183abd9
{ 54114, { { "eff0.present", 1 }, { "eff0.Effect", 109 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 63 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54044: 26 fields, fnv 1d1c0907
{ 54044, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54045: 26 fields, fnv 1d57ba19
{ 54045, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53179: 26 fields, fnv a9b770bd
{ 53179, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 62765: 26 fields, fnv a22ce0f1
{ 62765, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 62801: 26 fields, fnv c10f662b
{ 62801, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53180: 26 fields, fnv a4d4acd7
{ 53180, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53181: 26 fields, fnv 66f2db61
{ 53181, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), talents.begin(), talents.end());
                return prints;
            }

            /// The press of `spell` on the pet's bar as the 4.3.4 client sends it, with no target.
            void PressPetButton(Player& p, Pet& pet, uint32 spell)
            {
                WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8 + 4 * 3);
                packet << pet.GetObjectGuid();
                packet << uint32(MAKE_UNIT_ACTION_BUTTON(spell, ACT_ENABLED));
                packet << ObjectGuid();
                packet << float(0.0f) << float(0.0f) << float(0.0f);
                PetHandlers::HandlePetAction(*SessionOf(p), packet);
            }

            /// SMSG_SPELL_GO of `spell` by `caster` since packet `from`: the item-or-caster guid and the caster's, both
            /// packed, the cast count and the spell.
            uint32 CastsSince(size_t from, Unit const& caster, uint32 spell) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                uint32 casts = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    std::vector<uint8> const& bytes = packets[i].payload;
                    if (packets[i].opcode != SMSG_SPELL_GO)
                    {
                        continue;
                    }
                    size_t pos = 0;
                    uint64 guids[2] = { 0, 0 };
                    for (uint64& guid : guids)
                    {
                        uint8 const mask = pos < bytes.size() ? bytes[pos++] : 0;
                        for (uint32 bit = 0; bit < 8; ++bit)
                        {
                            if (((mask >> bit) & 1u) && pos < bytes.size())
                            {
                                guid |= uint64(bytes[pos++]) << (bit * 8);
                            }
                        }
                    }
                    ++pos;      // the cast count
                    uint32 id = 0;
                    for (uint32 byte = 0; byte < 4 && pos < bytes.size(); ++byte)
                    {
                        id |= uint32(bytes[pos++]) << (byte * 8);
                    }
                    casts += guids[1] == caster.GetObjectGuid().GetRawValue() && id == spell ? 1u : 0u;
                }
                return casts;
            }

            /// `part` in percent of `whole`, to the nearest.
            static int64 Percent(int64 part, int64 whole)
            {
                return whole > 0 ? (part * 100 + whole / 2) / whole : -1;
            }
        };

        /**
         * S2680 `hunter-pet-phoenix`: a cat with Heart of the Phoenix (55709). Step 0: the Camel kills it. Step 1: the
         * hunter presses the dead pet's button; 1.5 s later the pet's life and health are read.
         *
         * BUG `alive=0,health=0` (a dead pet obeys no button); OK `alive=1,health=100`.
         */
        class HunterPetPhoenix : public HunterPetTalentScenario
        {
        public:
            HunterPetPhoenix() : HunterPetTalentScenario("hunter-pet-phoenix", 2680, "hunterPetPhoenix") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    PetPlan plan;
                    plan.talents = { kPhoenix };
                    if (Pet* pet = BuildHunterPet(*p, plan))
                    {
                        camel->Combat().DealDamage(pet, pet->GetHealth(), NULL, DIRECT_DAMAGE,
                                                   SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                        m_killed = !pet->IsAlive();
                    }
                    return;
                }
                Pet* pet = PetOf(*p);
                if (k != 1 || !pet)
                {
                    return;
                }
                if (!atRead)
                {
                    PressPetButton(*p, *pet, kPhoenix);
                    return;
                }
                m_value = std::string("alive=") + (pet->IsAlive() ? "1" : "0") +
                          ",health=" + std::to_string(Percent(pet->GetHealth(), pet->GetMaxHealth()));
                m_rec.Note(m_value);
                EndSavedPet(*p);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_killed || m_value.empty())
                {
                    return "BUG(no pet was built, killed and read)";
                }
                bool const ok = m_value == "alive=1,health=100";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "the dead pet returns to life with full health)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kPhoenix = 55709;

            bool m_killed = false;
            std::string m_value;
        };

        /**
         * S2681 `hunter-pet-carrion`: a cat with Carrion Feeder (54044), a new one each step. Step 0: its button with
         * no corpse near. Step 1: with the corpse of an elemental beside it. Step 2: at 1% health, out of its own
         * regeneration (spirit 0), with the corpse of a beast beside it; its health is read 11 s later.
         * `refused` when the pet casts nothing.
         *
         * BUG `none=cast,beast=1,elemental=cast`; OK `none=refused,beast=100,elemental=refused`.
         */
        class HunterPetCarrion : public HunterPetTalentScenario
        {
        public:
            HunterPetCarrion() : HunterPetTalentScenario("hunter-pet-carrion", 2681, "hunterPetCarrion") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kActMs), WaitRead(kEatMs + 1000, kEatMs) };
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || k > 2)
                {
                    return;
                }
                if (!atRead)
                {
                    PetPlan plan;
                    plan.talents = { kCarrion };
                    Pet* pet = BuildHunterPet(*p, plan);
                    if (!pet)
                    {
                        return;
                    }
                    pet->SetStat(STAT_SPIRIT, 0.0f);
                    if (k == 2)
                    {
                        pet->SetHealth(pet->GetMaxHealth() / 100);
                    }
                    if (k > 0 && !LayCorpse(*pet, k == 1 ? EntryOfElemental() : EntryOf(FAMILY_CAT)))
                    {
                        return;
                    }
                    size_t const from = m_rec.Packets().size();
                    PressPetButton(*p, *pet, kCarrion);
                    m_cast[k] = CastsSince(from, *pet, kCarrion) ? "cast" : "refused";
                    return;
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                if (k == 2)
                {
                    m_health = Percent(pet->GetHealth(), pet->GetMaxHealth());
                }
                m_rec.Note("step " + U(k) + ": " + m_cast[k]);
                EndPet(*p);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_cast[0].empty() || m_cast[1].empty() || m_cast[2].empty() || m_health < 0)
                {
                    return "BUG(not every step was made and read)";
                }
                std::string const value = "none=" + m_cast[0] + ",beast=" + std::to_string(m_health) +
                                          ",elemental=" + m_cast[1];
                bool const ok = value == "none=refused,beast=100,elemental=refused";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the pet eats only a corpse that is neither elemental nor mechanical and regains its health)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEatMs = 11000;
            static constexpr uint32 kCarrion = 54044;

            /// The lowest creature entry whose type is elemental; 0 when there is none.
            static uint32 EntryOfElemental()
            {
                uint32 const end = sObjectMgr.GetCreatureTemplates().GetMaxEntry();
                for (uint32 entry = 1; entry < end; ++entry)
                {
                    CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(entry);
                    if (info && info->CreatureType == CREATURE_TYPE_ELEMENTAL)
                    {
                        return entry;
                    }
                }
                return 0;
            }

            /// A dead creature of `entry` two yards beside the pet.
            bool LayCorpse(Pet& pet, uint32 entry)
            {
                float const x = pet.Where().X();
                float const y = pet.Where().Y() + 2.0f;
                Creature* corpse = entry ? Spawn(entry, x, y, Ground(x, y, pet.Where().Z()), 0.0f) : NULL;
                if (!corpse)
                {
                    m_rec.Note("no corpse of creature " + U(entry));
                    return false;
                }
                corpse->SetHealth(0);
                corpse->SetDeathState(JUST_DIED);
                return true;
            }

            std::string m_cast[3];
            int64 m_health = -1;
        };

        /**
         * S2682 `hunter-pet-growl`: a cat two yards from the Camel. In one step: Growl (2649) without a talent and with
         * Guard Dog (53179), its threat on the Camel each time; then, at half health with Silverback (62765), Growl
         * again and the health it gains. Every Growl hits (the magic hit roll forced).
         *
         * BUG `threat=100,healed=0`; OK `threat=120,healed=2`.
         */
        class HunterPetGrowl : public HunterPetTalentScenario
        {
        public:
            HunterPetGrowl() : HunterPetTalentScenario("hunter-pet-growl", 2682, "hunterPetGrowl") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    EndPet(*p);
                    return;
                }
                PetPlan plan;
                plan.x = 23.0f;
                Pet* pet = BuildHunterPet(*p, plan);
                if (!pet)
                {
                    return;
                }
                pet->SetStat(STAT_SPIRIT, 0.0f);
                float const plain = Growl(*pet, *camel);
                pet->learnSpell(53179);
                float const guarded = Growl(*pet, *camel);
                pet->learnSpell(62765);
                pet->SetHealth(pet->GetMaxHealth() / 2);
                uint32 const before = pet->GetHealth();
                Growl(*pet, *camel);
                int64 const gained = int64(pet->GetHealth()) - int64(before);
                m_value = "threat=" + std::to_string(Percent(int64(guarded + 0.5f), int64(plain + 0.5f))) +
                          ",healed=" + std::to_string(Percent(gained, pet->GetMaxHealth()));
                m_rec.Note("threat " + std::to_string(plain) + " and " + std::to_string(guarded) + ", " + m_value);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_value.empty())
                {
                    return "BUG(no pet was built)";
                }
                bool const ok = m_value == "threat=120,healed=2";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "Guard Dog adds 20% threat and Silverback heals 2% of the pet's health)";
            }

        private:
            static constexpr uint32 kActMs = 1500;

            /// One Growl of the pet at the Camel; the threat it added.
            float Growl(Pet& pet, Creature& camel)
            {
                float const before = camel.Combat().GetThreatManager().getThreat(&pet);
                DropForced();
                Force(pet, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(pet, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                pet.CastSpell(&camel, 2649, true);
                return camel.Combat().GetThreatManager().getThreat(&pet) - before;
            }

            std::string m_value;
        };

        /**
         * S2683 `hunter-pet-cower`: a cat without Improved Cower, with its first rank (53180) and with its second
         * (53181); each casts Cower (1742) on itself and the slow's amount (effect 1) is read.
         *
         * BUG `-50,-50,-50`; OK `-50,-25,0`.
         */
        class HunterPetCower : public HunterPetTalentScenario
        {
        public:
            HunterPetCower() : HunterPetTalentScenario("hunter-pet-cower", 2683, "hunterPetCower") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs), Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || k > 2)
                {
                    return;
                }
                if (!atRead)
                {
                    PetPlan plan;
                    if (k > 0)
                    {
                        plan.talents = { k == 1 ? 53180u : 53181u };
                    }
                    if (Pet* pet = BuildHunterPet(*p, plan))
                    {
                        pet->CastSpell(pet, 1742, true);
                    }
                    return;
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                SpellAuraHolder const* holder = pet->Auras().GetSpellAuraHolder(1742);
                Aura const* slow = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                m_value[k] = slow ? std::to_string(slow->GetModifier()->m_amount) : "none";
                EndPet(*p);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_value[0].empty() || m_value[1].empty() || m_value[2].empty())
                {
                    return "BUG(not every pet was built and read)";
                }
                std::string const value = m_value[0] + "," + m_value[1] + "," + m_value[2];
                bool const ok = value == "-50,-25,0";
                return value + (ok ? "(OK: " : "(BUG: ") + "Improved Cower takes half or all of the slow off)";
            }

        private:
            static constexpr uint32 kActMs = 1500;

            std::string m_value[3];
        };
    }

    void RegisterHunterPetTalentsScenarios(Runner& r)
    {
        r.Register(new HunterPetPhoenix());
        r.Register(new HunterPetCarrion());
        r.Register(new HunterPetGrowl());
        r.Register(new HunterPetCower());
    }
}
