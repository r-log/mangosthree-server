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

#include "Harness/StagedWarlockScenario.h"
#include "entities/creature/Pet.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockDemonMana.cpp
 * @brief The Felhunter's and the Succubus' maximum mana: base plus their share of the warlock's. Order 1392.
 */

namespace Harness
{
    namespace
    {
        /**
         * S1392 `warlock-demon-mana`: a level 85 human warlock with no talents and a Felhunter (417, by PetEntry) built
         * for him. The retail 4.3.4 sniff (build 15595) holds 13 pairs of an owner and a Felhunter or a Succubus whose
         * maximum mana fits `6859 + int(0.5316455 x the owner's)` in all 13, and `6859 + 2126 + int(...)` under the
         * Felhunter's own Fel Intelligence (54424, effect 0, aura 35, 2126 at 85). Steps, each a wait of 1.5 s:
         *  1. read: his maximum mana M1 and the Felhunter's;
         *  2. his Intellect raised by call (a total-value modifier of 3000), no read;
         *  3. read, 1.8 s after: his maximum mana M2 and the Felhunter's (the demon follows him, Pet::UpdateOwnerScaling);
         *  4. Fel Intelligence cast by the Felhunter at itself, triggered, no read;
         *  5. read, 1.8 s after: the same, with the Fel Intelligence amount taken from the demon's holder;
         *  6. the Felhunter ended and a Succubus (1863) built for him, no read;
         *  7. read: the same for the Succubus, which the end of the run ends.
         *
         * `demonmana`: `demonmana=felhunter=<mana>/<wanted>,<mana>/<wanted>,fel=<mana>/<wanted>,succubus=<mana>/<wanted>`,
         * each demon's maximum mana over `6859 + int(0.5316455 x M)` of his maximum mana at the same read, plus the
         * Fel Intelligence amount the demon holds at it (0 when none). OK when each is within 1 of its wanted number and
         * the Intellect raise moved his maximum mana; the master on world 22.16.044 gives `6859 + int(0.5655 M)`, 2 to 4
         * percent high (BUG).
         */
        class WarlockDemonMana : public StagedWarlockScenario
        {
        public:
            WarlockDemonMana() : StagedWarlockScenario("warlock-demon-mana", 1392, "demonmana") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            uint32 PetEntry() const override { return kFelhunterEntry; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 54424: 49 fields, fnv 2e32a092
                    { 54424, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.EffectRealPointsPerLevel", 1008981770 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 85 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } }
                };
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                AppendDemonPrints(prints, DEMON_SUCCUBUS);
                return prints;
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                if (m_reads.size() != kSteps)
                {
                    m_reads.assign(kSteps, Reading());
                }
                if (!atRead)
                {
                    Act(k, p);
                    return;
                }
                if (k == kFirst || k == kRaised || k == kFel || k == kSuccubus)
                {
                    Reading& reading = m_reads[k];
                    reading.read = true;
                    reading.owner = ReadOwner(*p);
                    reading.demon = ReadDemon(p->GetPet());
                    reading.fel = FelIntelligenceAmount(p->GetPet());
                    m_rec.Note(OwnerText(reading.owner));
                    m_rec.Note(DemonText(reading.demon));
                    m_rec.Note("his demon's Fel Intelligence amount: " + std::to_string(reading.fel));
                }
                if (k == kSuccubus)
                {
                    EndDemon(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps || m_reads.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                for (uint32 k : { kFirst, kRaised, kFel, kSuccubus })
                {
                    if (!m_reads[k].read || !m_reads[k].demon.present)
                    {
                        return "BUG(a read or its demon was missing)";
                    }
                }
                bool ok = m_reads[kRaised].owner.maxMana > m_reads[kFirst].owner.maxMana;
                std::string value = "demonmana=felhunter=";
                char const* const joins[4] = { "", ",", ",fel=", ",succubus=" };
                uint32 const order[4] = { kFirst, kRaised, kFel, kSuccubus };
                for (uint32 i = 0; i < 4; ++i)
                {
                    Reading const& reading = m_reads[order[i]];
                    int64 const wanted = Wanted(reading);
                    int64 const mana = int64(reading.demon.maxMana);
                    value += std::string(joins[i]) + std::to_string(mana) + "/" + std::to_string(wanted);
                    ok = ok && mana - wanted >= -1 && mana - wanted <= 1;
                }
                // the read after step 4 is judged only if the demon holds Fel Intelligence then (an amount above 0)
                ok = ok && m_reads[kFel].fel > 0;
                std::string const detail =
                    "each demon's maximum mana within 1 of " + U(kBase) + " plus int(0.5316455 x his maximum mana at the same read) "
                    "plus the Fel Intelligence (" + U(kFelIntelligence) + ") amount it holds; his maximum mana after the Intellect "
                    "raise " + std::to_string(m_reads[kRaised].owner.maxMana) + " over " + std::to_string(m_reads[kFirst].owner.maxMana);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What one read keeps.
            struct Reading
            {
                bool read = false;
                OwnerRead owner;
                DemonRead demon;
                int64 fel = 0;
            };

            /// The act of step `k`.
            void Act(uint32 k, Player* p)
            {
                if (k == kRaise)
                {
                    p->HandleStatModifier(UNIT_MOD_STAT_INTELLECT, TOTAL_VALUE, float(kIntellect), true);
                    m_rec.Note("his Intellect raised by " + std::to_string(kIntellect) + " by call");
                }
                else if (k == kCast)
                {
                    Pet* pet = p->GetPet();
                    if (pet)
                    {
                        pet->CastSpell(pet, kFelIntelligence, true);
                    }
                    m_rec.Note(std::string("Fel Intelligence cast by the Felhunter at itself, triggered: ") + (pet ? "cast" : "no demon"));
                }
                else if (k == kBuild)
                {
                    EndDemon(p);
                    bool const built = BuildOwnedPet(p, kSuccubusEntry, P0.x, P0.y + kPetOffset, 0.0f, PetRunsAI()) != NULL;
                    m_rec.Note(std::string("a Succubus ") + (built ? "built" : "was not built") + " for him");
                }
            }

            /// The amount of effect 0 of the Fel Intelligence `demon` holds; 0 when it holds none.
            static int64 FelIntelligenceAmount(Pet* demon)
            {
                SpellAuraHolder const* holder = demon ? demon->Auras().GetSpellAuraHolder(kFelIntelligence) : NULL;
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }

            /// `6859 + int(0.5316455 x M)` plus the Fel Intelligence amount, M the owner's maximum mana at the read;
            /// typed here so the file also builds on master.
            static int64 Wanted(Reading const& reading)
            {
                return int64(kBase) + int64(0.5316455 * double(reading.owner.maxMana)) + reading.fel;
            }

            static constexpr uint32 kFelIntelligence = 54424;
            static constexpr uint32 kBase = 6859;               ///< the Felhunter's and the Succubus' base maximum mana at 85
            static constexpr int32 kIntellect = 3000;
            static constexpr uint32 kStepMs = 1500;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kFirst = 0;
            static constexpr uint32 kRaise = 1;
            static constexpr uint32 kRaised = 2;
            static constexpr uint32 kCast = 3;
            static constexpr uint32 kFel = 4;
            static constexpr uint32 kBuild = 5;
            static constexpr uint32 kSuccubus = 6;

            std::vector<Reading> m_reads;
        };
    }

    void RegisterWarlockDemonManaScenarios(Runner& r)
    {
        r.Register(new WarlockDemonMana());
    }
}
