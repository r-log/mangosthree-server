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
#include "combat/HitInheritance.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/creature/Pet.h"

#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDemonHit.cpp
 * @brief The demons' spell hit from their warlock. Order 1412.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1412 `warlock-demon-hit`: a demon's spell hit and expertise from its warlock (#913's To prove 1: "The demons' hit
         * and expertise from the warlock"). A level 85 human warlock with Precision (13843: +6 to the hit chance and to the
         * spell hit chance, put on him by call) and his Imp made by Summon Imp, on which no Precision is put. Steps, each a
         * wait whose act is named:
         *  1. at 0.3 s: the step marks the setup;
         *  2. at 0.8 s: the Imp summoned; the step lasts 1.5 s;
         *  3. at 2.3 s: his spell hit field, the Imp's own field and the share the engine rolls the Imp with read; the step lasts 0.3 s;
         *  4. at 2.6 s: the Imp ended.
         *
         * `demonhit`: `demonhit=owner=<his spell hit field>,pet=<the Imp's own field>,share=<spell>/<melee>/<expertise of
         * Combat::OwnerShareOf(Imp)>`; the hit in hundredths of a percent, the expertise in the engine's hundredths of a
         * percent taken off dodge and parry (25 per point of expertise). OK when his field is 600, the Imp's own field is 0
         * and the share's spell hit is `Combat::InheritedHit(6, cap, cap)` (600: 6 is under the 17 percent spell cap) with
         * `Combat::InheritedExpertise(6, cap)` (229). The Imp's scaling passives 03-05 stay 0 on purpose
         * (`PetScaling.cpp:31-33`): the demon takes its owner's hit at each roll, not in its auras
         * (`combat/HitInheritance.cpp:76-90`, `:137-163`; used at `entities/unit/UnitCombat.cpp` for spell hit). This is a pin
         * of the server's model: #913 lists the item under "To prove (the server looks right)", the issue's number is the
         * claim, and no capture gives retail's proportion below the cap. The melee share is printed, not judged.
         */
        class WarlockDemonHit : public WarlockPetProof
        {
        public:
            WarlockDemonHit() : WarlockPetProof("warlock-demon-hit", 1412, "demonhit") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kSummonMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PetBasics();
                AppendDemonPrints(prints, DEMON_IMP);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    Pet* pet = SummonDemon(*p, DEMON_IMP);
                    reads["made"] = pet && pet->GetEntry() == kImpEntry ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the Imp" : "no such demon"));
                }
                else if (k == kReadStep)
                {
                    Pet* pet = p->GetPet();
                    if (!pet)
                    {
                        m_rec.Note("he has no Imp");
                        return;
                    }
                    Combat::OwnerHitShare const share = Combat::OwnerShareOf(*pet);
                    reads["owner"] = int64(std::lround(p->Combat().m_modSpellHitChance * 100.0f));
                    reads["petField"] = int64(std::lround(pet->Combat().m_modSpellHitChance * 100.0f));
                    reads["shareSpell"] = int64(std::lround(share.spell * 100.0f));
                    reads["shareMelee"] = int64(std::lround(share.melee * 100.0f));
                    reads["shareExpertise"] = share.expertise;
                    m_rec.Note("spell hit chance, in hundredths of a percent: his " + std::to_string(reads["owner"]) + ", the Imp's own field " + std::to_string(reads["petField"]) +
                               "; its share of his hit: spell " + std::to_string(reads["shareSpell"]) + ", melee " + std::to_string(reads["shareMelee"]) + ", expertise " +
                               std::to_string(reads["shareExpertise"]));
                }
                else if (k == kEndStep)
                {
                    EndSummonedDemon(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, kSummonStep, "made") == 1;
                int64 const owner = Kept(st, kReadStep, "owner");
                int64 const petField = Kept(st, kReadStep, "petField");
                int64 const shareSpell = Kept(st, kReadStep, "shareSpell");
                int64 const shareMelee = Kept(st, kReadStep, "shareMelee");
                int64 const shareExpertise = Kept(st, kReadStep, "shareExpertise");
                Combat::HitCaps const caps = Combat::BossHitCaps();
                int64 const wantSpell = int64(std::lround(Combat::InheritedHit(float(kPrecisionPoints), caps.spell, caps.spell) * 100.0f));
                int64 const wantExpertise = Combat::InheritedExpertise(float(kPrecisionPoints), caps.spell);
                bool const ok = ran && owner == kPrecisionPoints * 100 && petField == 0 && std::llabs(shareSpell - wantSpell) <= 1 && shareExpertise == wantExpertise;
                std::string const value = "demonhit=owner=" + std::to_string(owner) + ",pet=" + std::to_string(petField) + ",share=" + std::to_string(shareSpell) + "/" +
                                          std::to_string(shareMelee) + "/" + std::to_string(shareExpertise);
                std::string const detail = "his spell hit field is Precision's 6 percent (600), the Imp's own field 0, and the share the engine rolls it with (Combat::OwnerShareOf) is "
                                           "his spell hit in proportion to the caps: spell " + std::to_string(wantSpell) + ", expertise " + std::to_string(wantExpertise);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int64 kPrecisionPoints = 6;        ///< 13843's effects (`prints.py 13843`: base points 6)
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kSummonMs = 1500;
            static constexpr uint32 kReadMs = 300;
            static constexpr uint32 kEndMs = 300;
            static constexpr uint32 kSummonStep = 1;
            static constexpr uint32 kReadStep = 2;
            static constexpr uint32 kEndStep = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockDemonHitScenarios(Runner& r)
    {
        r.Register(new WarlockDemonHit());
    }
}
