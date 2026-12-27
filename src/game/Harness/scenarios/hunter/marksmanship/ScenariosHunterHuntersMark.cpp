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


#include "Harness/scenarios/hunter/marksmanship/HunterHostilePlayer.h"
#include "entities/creature/Pet.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterHuntersMark.cpp
 * @brief The scenario of Hunter's Mark's length on a player, a player's pet and a creature (2618).
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& HuntersMarkPrints()
        {
            static std::vector<SpellPrint> const prints = HunterPrints(
            {
// 1130: 49 fields, fnv 356adf57
{ 1130, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 127 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2618 `hunter-mark-length`: a level 85 orc hunter, a hostile player with an Imp (416) built as his pet and the
         * Camel. Steps, each a triggered Hunter's Mark (1130) whose holder's maximum duration is read: at the player, at
         * him again, at his pet, at the Camel; then the pet is ended.
         *
         * `hunterMarkLength`: `player=<s>/<s>,pet=<s>,creature=<s>`. OK at `player=30/30,pet=30,creature=300`: the
         * retail 4.3.4 sniff (build 15595, 2012-05-28) shows 30 s on players, without diminishing returns. A server
         * without the limit reads `player=300/300,pet=300,creature=300`.
         */
        class HunterMarkLength : public HunterHostilePlayerScenario
        {
        public:
            HunterMarkLength() : HunterHostilePlayerScenario("hunter-mark-length", 2618, "hunterMarkLength") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHuntersMark }; }

            void AfterStage(Player& p) override
            {
                HunterHostilePlayerScenario::AfterStage(p);
                m_pet = ObjectGuid();
                if (Player* other = Other())
                {
                    float const x = P0.x + Ahead();
                    float const y = P0.y - kAcross;
                    if (Pet* pet = BuildOwnedPet(other, kImp, x, y, 3.14159f))
                    {
                        m_pet = pet->GetObjectGuid();
                        m_rec.Note(std::string("his pet is the hunter's enemy: ") + Word(p.IsHostileTo(pet)));
                    }
                }
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override { return HuntersMarkPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Player* other = Other();
                if (k >= kSteps || !p || !camel || !other)
                {
                    return;
                }
                Mark(st, k, atRead);
                Pet* pet = other->GetPet();
                if (k == kEndStep)
                {
                    if (!atRead && pet)
                    {
                        pet->SetOwnerGuid(ObjectGuid());
                        other->SetPet(NULL);
                        pet->Unsummon(PET_SAVE_NOT_IN_SLOT);
                    }
                    return;
                }
                Unit* target = other;
                if (k == kPetStep)
                {
                    target = pet;
                }
                else if (k == kCamelStep)
                {
                    target = camel;
                }
                if (!target)
                {
                    return;
                }
                if (!atRead)
                {
                    p->CastSpell(target, kHuntersMark, true);
                    return;
                }
                int32 const ms = HolderDuration(target, kHuntersMark);
                st.seen[k].reads["seconds"] = ms < 0 ? -1 : ms / 1000;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_otherStaged || m_pet.IsEmpty())
                {
                    return "INVALID(the second player did not stage or his pet was not built)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                std::string const value = "player=" + std::to_string(Kept(st, 0, "seconds")) + "/" +
                                          std::to_string(Kept(st, 1, "seconds")) +
                                          ",pet=" + std::to_string(Kept(st, kPetStep, "seconds")) +
                                          ",creature=" + std::to_string(Kept(st, kCamelStep, "seconds"));
                bool const ok = value == "player=30/30,pet=30,creature=300";
                std::string const detail = "Hunter's Mark (1130) holds a player and his pet 30 s, both times, and a "
                                           "creature its 300 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHuntersMark = 1130;
            static constexpr uint32 kImp = 416;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kPetStep = 2;
            static constexpr uint32 kCamelStep = 3;
            static constexpr uint32 kEndStep = 4;
            static constexpr size_t kSteps = 5;

            ObjectGuid m_pet;
        };
    }

    void RegisterHunterHuntersMarkScenarios(Runner& r)
    {
        r.Register(new HunterMarkLength());
    }
}
