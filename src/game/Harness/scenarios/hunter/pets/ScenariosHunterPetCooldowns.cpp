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

#include <chrono>
#include <cmath>
#include <initializer_list>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetCooldowns.cpp
 * @brief The scenarios of the cooldowns of pet abilities (2665 to 2668): Longevity, Mobility, the time the pet's bar
 * shows and, as a guard, the cooldowns that no modifier of the owner touches.
 *
 * Each calls Creature::AddCreatureSpellCooldown and reads the time left in the same act. A stored end is in
 * milliseconds since the epoch, or in seconds where the server keeps whole seconds; both are read.
 */

namespace Harness
{
    namespace
    {
        /// What the four cooldown scenarios share.
        class HunterPetCooldownScenario : public StagedHunterPetScenario
        {
        public:
            HunterPetCooldownScenario(char const* name, int order, char const* ownCategory)
                : StagedHunterPetScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kLongevity = 53264;       ///< Longevity, rank 3: -30%
            static constexpr uint32 kMobility = 53485;        ///< Mobility, rank 2: -16 s on Dash, Dive, Charge, Swoop
            static constexpr uint32 kMonstrousBite = 54680;
            static constexpr uint32 kThunderstomp = 63900;
            static constexpr uint32 kRabid = 53401;
            static constexpr uint32 kGrowl = 2649;
            static constexpr uint32 kGrowlCategory = 82;
            static constexpr uint32 kBite = 17253;
            static constexpr uint32 kDash = 61684;
            static constexpr uint32 kSpellLock = 19647;
            static constexpr uint32 kFreeze = 33395;

            static int64 NowMs()
            {
                return int64(std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count());
            }

            /// The milliseconds left until a stored end: above 10^11 it is in milliseconds, below in seconds.
            static int64 LeftOf(time_t stored)
            {
                int64 const end = int64(stored) > 100000000000LL ? int64(stored) : int64(stored) * 1000;
                return end - NowMs();
            }

            /// `left` as a line prints it: the first of `known` (ascending) that lies at most 1000 ms above it, since
            /// whole seconds cut up to that off; else `left` to the next 100 ms above. 0 when nothing is left.
            static int64 Shown(int64 left, std::initializer_list<int64> known)
            {
                if (left <= 0)
                {
                    return 0;
                }
                for (int64 value : known)
                {
                    if (value >= left && value - left <= 1000)
                    {
                        return value;
                    }
                }
                return (left + 99) / 100 * 100;
            }

            /// `spell`'s cooldown started on `unit` and the time left of its stored end, as a line prints it; -1 when
            /// nothing is stored.
            static int64 Started(Creature& unit, uint32 spell, std::initializer_list<int64> known)
            {
                unit.AddCreatureSpellCooldown(spell);
                auto const end = unit.m_CreatureSpellCooldowns.find(spell);
                return end == unit.m_CreatureSpellCooldowns.end() ? -1 : Shown(LeftOf(end->second), known);
            }

            /// The prints of the hunter, of a cat and of every spell these scenarios name.
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> const named =
                {
// 53264: 26 fields, fnv 3c8cec9e
{ 53264, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 1297036692682702848 }, { "eff0.EffectSpellClassMask.Flags2", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53485: 26 fields, fnv 36514cdd
{ 53485, { { "eff0.present", 1 }, { "eff0.Effect", 119 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -16000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61684: 26 fields, fnv adc6e035
{ 61684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63900: 26 fields, fnv d0a0229c
{ 63900, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1073741824 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53401: 26 fields, fnv 6ea00de2
{ 53401, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 53403 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53403: 26 fields, fnv 3d438869
{ 53403, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 166 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19647: 49 fields, fnv 25af76b6
{ 19647, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 9 }, { "eff1.EffectTriggerSpell", 24259 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24259: 26 fields, fnv 96f1e367
{ 24259, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33395: 49 fields, fnv 3e2383a1
{ 33395, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 73 }, { "eff0.EffectBonusCoefficient", 1022202216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1073741824 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                std::vector<SpellPrint> prints = HunterPrints(named);
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            /// The value of a scenario that reads once per step, with its verdict.
            static std::string Judged(std::string const& value, std::string const& wanted, char const* rule)
            {
                return value + (value == wanted ? "(OK: " : "(BUG: ") + rule + ")";
            }
        };

        /**
         * S2665 `hunter-pet-longevity`: the hunter holds Longevity (53264), his cat is built. One read: the time left
         * of Monstrous Bite, Thunderstomp, Rabid, Growl (a category cooldown) and Bite (a guard: Longevity's mask does
         * not hold it).
         *
         * BUG `monstrous=8000,stomp=10000,rabid=45000,growl=5000,bite=3000`, the client's own times;
         * OK `monstrous=5600,stomp=7000,rabid=31500,growl=3500,bite=3000`.
         */
        class HunterPetLongevity : public HunterPetCooldownScenario
        {
        public:
            HunterPetLongevity() : HunterPetCooldownScenario("hunter-pet-longevity", 2665, "hunterPetLongevity") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k != 0 || !p)
                {
                    return;
                }
                if (!atRead)
                {
                    p->CastSpell(p, kLongevity, true);
                    BuildHunterPet(*p, PetPlan());
                    return;
                }
                if (Pet* pet = PetOf(*p))
                {
                    m_value = "monstrous=" + std::to_string(Started(*pet, kMonstrousBite, { 5600, 8000 }));
                    m_value += ",stomp=" + std::to_string(Started(*pet, kThunderstomp, { 7000, 10000 }));
                    m_value += ",rabid=" + std::to_string(Started(*pet, kRabid, { 31500, 45000 }));
                    m_value += ",growl=" + std::to_string(Started(*pet, kGrowl, { 3500, 5000 }));
                    m_value += ",bite=" + std::to_string(Started(*pet, kBite, { 3000 }));
                    m_rec.Note(m_value);
                    EndPet(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_value.empty())
                {
                    return "BUG(no pet was built and read)";
                }
                return Judged(m_value, "monstrous=5600,stomp=7000,rabid=31500,growl=3500,bite=3000",
                              "Longevity takes 30% off the pet's abilities");
            }

        private:
            std::string m_value;
        };

        /**
         * S2666 `hunter-pet-mobility`: two cats that hold Mobility (53485, an area aura that reaches the owner), the
         * second while the hunter holds Longevity (53264) too. Each reads the time left of Dash (61684), which both
         * masks hold: the flat 16 s come off first, then the percentage.
         *
         * BUG `mobility=32000,both=32000`; OK `mobility=16000,both=11200`.
         */
        class HunterPetMobility : public HunterPetCooldownScenario
        {
        public:
            HunterPetMobility() : HunterPetCooldownScenario("hunter-pet-mobility", 2666, "hunterPetMobility") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 1)
                    {
                        p->CastSpell(p, kLongevity, true);
                    }
                    PetPlan plan;
                    plan.talents.push_back(kMobility);
                    BuildHunterPet(*p, plan);
                    return;
                }
                if (Pet* pet = PetOf(*p))
                {
                    m_values[k] = std::to_string(Started(*pet, kDash, { 11200, 16000, 32000 }));
                    m_rec.Note(std::string(k ? "both=" : "mobility=") + m_values[k]);
                    EndPet(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_values[0].empty() || m_values[1].empty())
                {
                    return "BUG(no pet was built and read)";
                }
                return Judged("mobility=" + m_values[0] + ",both=" + m_values[1], "mobility=16000,both=11200",
                              "Mobility takes 16 s off Dash, Longevity 30% off the rest");
            }

        private:
            static constexpr uint32 kSteps = 2;
            std::string m_values[kSteps];
        };

        /**
         * S2667 `hunter-pet-cooldown-bar`: a cat's Growl is put on cooldown and the pet's bar is sent again
         * (SMSG_PET_SPELLS). One read: the category cooldown of the packet's entry the client takes, Growl's spell id
         * with its category (82).
         *
         * BUG `growl=none` (the category is sent as a spell id, which the client drops); OK `growl=5000`.
         */
        class HunterPetCooldownBar : public HunterPetCooldownScenario
        {
        public:
            HunterPetCooldownBar()
                : HunterPetCooldownScenario("hunter-pet-cooldown-bar", 2667, "hunterPetCooldownBar") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k != 0 || !p)
                {
                    return;
                }
                if (!atRead)
                {
                    BuildHunterPet(*p, PetPlan());
                    return;
                }
                if (Pet* pet = PetOf(*p))
                {
                    pet->AddCreatureSpellCooldown(kGrowl);
                    size_t const from = m_rec.Packets().size();
                    p->PetSpellInitialize();
                    for (size_t i = from; i < m_rec.Packets().size(); ++i)
                    {
                        if (m_rec.Packets()[i].opcode == SMSG_PET_SPELLS)
                        {
                            int64 const left = CategoryEntry(m_rec.Packets()[i].payload, kGrowl, kGrowlCategory);
                            m_value = left < 0 ? "none" : std::to_string(Shown(left, { 5000 }));
                        }
                    }
                    m_rec.Note("growl=" + m_value);
                    EndPet(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_value.empty())
                {
                    return "BUG(no pet bar was sent)";
                }
                return Judged("growl=" + m_value, "growl=5000", "the bar shows the time left of the category");
            }

        private:
            /// The little-endian value of `bytes` bytes of `payload` at `pos`.
            static uint32 ValueAt(std::vector<uint8> const& payload, size_t pos, size_t bytes)
            {
                uint32 value = 0;
                for (size_t i = 0; i < bytes; ++i)
                {
                    value |= uint32(payload[pos + i]) << (8 * i);
                }
                return value;
            }

            /// The category cooldown of the entry of spell `id` and `category` in an SMSG_PET_SPELLS payload: the
            /// pet's guid, its family, two words, ten action buttons, a count of spells of four bytes each, then a count of
            /// cooldowns of fourteen bytes each (id, category, cooldown, category cooldown). -1 when it has no such entry.
            static int64 CategoryEntry(std::vector<uint8> const& payload, uint32 id, uint32 category)
            {
                size_t pos = 8 + 2 + 4 + 4 + 4 * 10;
                if (pos >= payload.size())
                {
                    return -1;
                }
                pos += 1 + 4 * size_t(payload[pos]);
                if (pos >= payload.size())
                {
                    return -1;
                }
                uint32 const entries = payload[pos++];
                for (uint32 n = 0; n < entries && pos + 14 <= payload.size(); ++n, pos += 14)
                {
                    if (ValueAt(payload, pos, 4) == id && ValueAt(payload, pos + 4, 2) == category &&
                        ValueAt(payload, pos + 6, 4) == 0)
                    {
                        return int64(ValueAt(payload, pos + 10, 4));
                    }
                }
                return -1;
            }

            std::string m_value;
        };

        /**
         * S2668 `creature-cooldown-keep`: a guard. Monstrous Bite (54680) started on the wild Camel, then Spell Lock
         * (19647) on a Felhunter (417) and Freeze (33395) on a Water Elemental (510) built as his pets, one after the
         * other; he holds no talent. One read of the three times left, in seconds.
         *
         * OK on both trees at `creature=8,felhunter=24,elemental=25`: the client's own times.
         */
        class CreatureCooldownKeep : public HunterPetCooldownScenario
        {
        public:
            CreatureCooldownKeep()
                : HunterPetCooldownScenario("creature-cooldown-keep", 2668, "creatureCooldownKeep") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !atRead || !p || !camel)
                {
                    return;
                }
                std::string const creature = std::to_string(Started(*camel, kMonstrousBite, { 8000 }) / 1000);
                std::string const felhunter = OnPet(*p, 417, kSpellLock, 24000);
                std::string const elemental = OnPet(*p, 510, kFreeze, 25000);
                m_value = "creature=" + creature + ",felhunter=" + felhunter + ",elemental=" + elemental;
                m_rec.Note(m_value);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_value.empty())
                {
                    return "BUG(the step was not read)";
                }
                return Judged(m_value, "creature=8,felhunter=24,elemental=25",
                              "no modifier of his touches these cooldowns");
            }

        private:
            /// The seconds left of `spell` started on a pet of `entry` built for `p` and taken back; `none` without a
            /// pet.
            std::string OnPet(Player& p, uint32 entry, uint32 spell, int64 known)
            {
                float const facing = p.Where().Facing();
                Pet* pet = BuildOwnedPet(&p, entry, p.Where().X() + 4.0f * std::cos(facing),
                                         p.Where().Y() + 4.0f * std::sin(facing), facing);
                if (!pet)
                {
                    return "none";
                }
                std::string const seconds = std::to_string(Started(*pet, spell, { known }) / 1000);
                EndPet(p);
                return seconds;
            }

            std::string m_value;
        };
    }

    void RegisterHunterPetCooldownsScenarios(Runner& r)
    {
        r.Register(new HunterPetLongevity());
        r.Register(new HunterPetMobility());
        r.Register(new HunterPetCooldownBar());
        r.Register(new CreatureCooldownKeep());
    }
}
