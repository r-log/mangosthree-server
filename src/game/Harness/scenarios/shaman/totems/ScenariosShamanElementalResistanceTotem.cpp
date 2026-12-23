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
 * @file ScenariosShamanElementalResistanceTotem.cpp
 * @brief Elemental Resistance Totem's scenario (1602): the resistance its aura gives the party.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /**
         * S1602 `shaman-elemental-resistance-totem`: a level 85 dwarf shaman at 3000 spell power and a level 85 human mage,
         * the friend, 25 yards from him in his group. Elemental Resistance Totem is dropped (his triggered cast of 8184); the
         * totem casts Elemental Resistance (8185: an area aura of the raid, Fire, Frost and Nature resistance, 30 yards) at
         * itself. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the totem dropped; the step lasts 7.0 s;
         *  2. at 7.3 s: who holds 8185 and its amount on him, on the friend and on the totem are read; the totem is ended;
         *     he and the friend leave the group; the step lasts 1.5 s.
         *
         * `resist`: `resist=<8185 on him>/<8185 on the friend>,amount=<his amount>/<the friend's>,totem=<the totem's own
         * holder>` (the totem's own holder is read, not judged: a totem is an area aura's caster, and the engine gives the
         * caster the aura as well). OK at `resist=1/1,amount=195/195`: the amount is the level formula of the text of Glyph of
         * Healing Stream Totem (55456), 195 at level 85 (85 + (85 - 70) x 5 + (85 - 80) x 7), for the totem's level, which is
         * its owner's. The master reads the effect's own 30: BUG at `amount=30/30`.
         */
        class ShamanElementalResistanceTotem : public ShamanProofScenario
        {
        public:
            ShamanElementalResistanceTotem() : ShamanProofScenario("shaman-elemental-resistance-totem", 1602, "resist") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kTotemMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsFor({ kElementalResistanceTotemSpell, kElementalResistance });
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
                    DropTotem(*p, kElementalResistanceTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kElementalResistanceTotem ? 1 : 0;
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    return;
                }
                Totem* totem = FirstTotem(*p);
                reads["him"] = Holds(p, kElementalResistance);
                reads["friendHolds"] = Holds(friendPlayer, kElementalResistance);
                reads["himAmount"] = AmountOf(p, kElementalResistance, EFFECT_INDEX_0);
                reads["friendAmount"] = AmountOf(friendPlayer, kElementalResistance, EFFECT_INDEX_0);
                reads["own"] = Holds(totem, kElementalResistance);
                m_rec.Note("8185 on him " + std::to_string(reads["him"]) + " (amount " + std::to_string(reads["himAmount"]) + "), on the friend " +
                           std::to_string(reads["friendHolds"]) + " (amount " + std::to_string(reads["friendAmount"]) + "), on the totem " +
                           std::to_string(reads["own"]));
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
                bool const ok = ran && Kept(st, 1, "him") == 1 && Kept(st, 1, "friendHolds") == 1 && Kept(st, 1, "himAmount") == kResistance &&
                                Kept(st, 1, "friendAmount") == kResistance;
                std::string const value = "resist=" + std::to_string(Kept(st, 1, "him")) + "/" + std::to_string(Kept(st, 1, "friendHolds")) + ",amount=" +
                                          std::to_string(Kept(st, 1, "himAmount")) + "/" + std::to_string(Kept(st, 1, "friendAmount")) + ",totem=" +
                                          std::to_string(Kept(st, 1, "own"));
                std::string const detail =
                    "Elemental Resistance (" + U(kElementalResistance) + ") gives the party the totem's level formula (the text of Glyph of Healing Stream "
                    "Totem, 55456): 195 Fire, Frost and Nature resistance at level 85, in place of the effect's flat 30";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kElementalResistance = 8185;
            static constexpr int64 kResistance = 195;       ///< 85 + (85 - 70) x 5 + (85 - 80) x 7, the formula of the text of 55456
            static constexpr float kFriendYards = 25.0f;
            static constexpr uint32 kTotemMs = 7000;
            static constexpr uint32 kEndMs = 1500;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterShamanElementalResistanceTotemScenarios(Runner& r)
    {
        r.Register(new ShamanElementalResistanceTotem());
    }
}
