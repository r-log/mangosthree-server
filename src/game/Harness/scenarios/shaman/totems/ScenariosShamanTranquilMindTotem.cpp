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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanTranquilMindTotem.cpp
 * @brief Totem of Tranquil Mind's scenario (1603): the aura it gives the party.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /**
         * S1603 `shaman-tranquil-mind-totem`: a level 85 dwarf shaman at 3000 spell power and a level 85 human mage, the
         * friend, 25 yards from him in his group. Totem of Tranquil Mind is dropped (his triggered cast of 87718); the
         * totem (47069) casts Tranquil Mind (87717: an area aura of the raid, 30 percent less casting time lost to damage,
         * 30 yards) at itself, as the world's `creature_template_spells` row of 22.16.031 names it: the totem had no row, so
         * it summoned an inert totem. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the totem dropped; the step lasts 7.0 s;
         *  2. at 7.3 s: who holds 87717 and its amount on him and on the friend are read; the totem is ended; he and the
         *     friend leave the group; the step lasts 1.5 s.
         *
         * `tranquil`: `tranquil=<87717 on him>/<87717 on the friend>,amount=<his amount>/<the friend's>`. OK at
         * `tranquil=1/1`: the row is the whole fix, so the master reads the same line once the world's row is applied (a
         * proof line of the row; the amount is read, not judged).
         */
        class ShamanTranquilMindTotem : public ShamanProofScenario
        {
        public:
            ShamanTranquilMindTotem() : ShamanProofScenario("shaman-tranquil-mind-totem", 1603, "tranquil") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kTotemMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsFor({ kTranquilMindTotemSpell, kTranquilMind });
            }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away");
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
                Player* friendPlayer = Friend();
                if (k == 0)
                {
                    reads["friend"] = friendPlayer ? 1 : 0;
                    DropTotem(*p, kTranquilMindTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kTranquilMindTotem ? 1 : 0;
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    return;
                }
                reads["him"] = Holds(p, kTranquilMind);
                reads["friendHolds"] = Holds(friendPlayer, kTranquilMind);
                reads["himAmount"] = AmountOf(p, kTranquilMind, EFFECT_INDEX_0);
                reads["friendAmount"] = AmountOf(friendPlayer, kTranquilMind, EFFECT_INDEX_0);
                m_rec.Note("87717 on him " + std::to_string(reads["him"]) + " (amount " + std::to_string(reads["himAmount"]) + "), on the friend " +
                           std::to_string(reads["friendHolds"]) + " (amount " + std::to_string(reads["friendAmount"]) + ")");
                EndTotems(p);
                LeaveTheGroup(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const ran = Kept(st, 0, "friend") == 1 && Kept(st, 0, "totem") == 1;
                bool const ok = ran && Kept(st, 1, "him") == 1 && Kept(st, 1, "friendHolds") == 1;
                std::string const value = "tranquil=" + std::to_string(Kept(st, 1, "him")) + "/" + std::to_string(Kept(st, 1, "friendHolds")) + ",amount=" +
                                          std::to_string(Kept(st, 1, "himAmount")) + "/" + std::to_string(Kept(st, 1, "friendAmount"));
                std::string const detail =
                    "Totem of Tranquil Mind (" + U(kTranquilMindTotemSpell) + ") summons a totem that casts Tranquil Mind (" + U(kTranquilMind) +
                    ") at itself, which reaches the party within 30 yards; the totem's `creature_template_spells` row (22.16.031) is the fix";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kTranquilMind = 87717;
            static constexpr float kFriendYards = 25.0f;
            static constexpr uint32 kTotemMs = 7000;
            static constexpr uint32 kEndMs = 1500;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterShamanTranquilMindTotemScenarios(Runner& r)
    {
        r.Register(new ShamanTranquilMindTotem());
    }
}
