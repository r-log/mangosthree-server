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

#include "StagedWarlockScenario.h"
#include "Group.h"
#include "scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDemonicPact.cpp
 * @brief Demonic Pact's scenario: the talent (47236) and the aura (53646) it gives every demon of the warlock, for a
 * friend in his group. Order 1352.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1352 `warlock-demonic-pact`: Demonic Pact (47236, put on him by call as a passive aura: a dummy aura whose pet
         * aura, 53646, the world's `spell_pet_auras` row of 22.16.027 gives every demon of his) with a level 85 human mage,
         * the friend, 4 yards to his side and in his group (linked to an in-memory Group by Player::SetGroup), the Camel ten
         * yards ahead and Precision (13843, by call). The Voidwalker is made by its summon spell (the fixture's SummonDemon)
         * and given the pet aura as a demon is given it; 53646 is an area aura of its owner's raid (MOD_SPELL_POWER_PCT, 10, 100
         * yards). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Voidwalker summoned; the step lasts 3.0 s;
         *  2. at 3.3 s: who holds 53646 is read, and the friend's aura (its type and amount); the Voidwalker is ended as a
         *     dismissed demon is (EndSummonedDemon); the step lasts 1.5 s;
         *  3. at 4.8 s: who holds 53646 is read; he and the friend leave the group; the step lasts 1.0 s.
         *
         * `pact`: `pact=held=<1 when the Voidwalker held 53646>/<he>/<the friend>,friend=<the aura type of the friend's
         * 53646>/<its amount>,after=<1 when the Voidwalker still held it>/<he>/<the friend>` (the demon read after it is
         * gone: 0). OK at `held=1/1/1,friend=317/10,after=0/0/0` (the text: "your summoned demon grants the Demonic Pact
         * effect to all nearby friendly party and raid members. The Demonic Pact effect increases spell power by $53646s1%",
         * 10; the area aura of a pet reads its owner's group, and the holders of the owner and the friend end with the
         * demon). The master at the same world agrees: a proof line of the world's row.
         */
        class WarlockDemonicPact : public WarlockKeeperScenario
        {
        public:
            WarlockDemonicPact() : WarlockKeeperScenario("warlock-demonic-pact", 1352, "pact") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kDismissMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kDemonicPact, kDemonicPactAura });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_VOIDWALKER);
                return prints;
            }

            void AfterStage(Player& p) override
            {
                WarlockKeeperScenario::AfterStage(p);
                PutAura(&p, kDemonicPact);
                m_friend = ObjectGuid();
                m_group.reset(new Group());
                p.SetGroup(m_group.get(), 0);
                float const y = P0.y + kFriendSide;
                if (Player* friendPlayer = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                {
                    m_friend = friendPlayer->GetObjectGuid();
                    friendPlayer->SetLevel(kFriendLevel);
                    friendPlayer->InitStatsForLevel(true);
                    friendPlayer->SetGroup(m_group.get(), 0);
                }
                m_rec.Note("Demonic Pact (" + U(kDemonicPact) + ") put on him by call: " + (p.HasAura(kDemonicPact) ? "held" : "not held") +
                           "; the friend, a level " + U(kFriendLevel) + " mage, " + (m_friend ? "spawned" : "was not spawned") + " in his group");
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
                Player* friendPlayer = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (k == kSummon)
                {
                    reads["friend"] = friendPlayer ? 1 : 0;
                    reads["talent"] = Holds(p, kDemonicPact);
                    Pet* demon = SummonDemon(*p, DEMON_VOIDWALKER);
                    reads["made"] = demon && demon->GetEntry() == kVoidwalkerEntry ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the Voidwalker" : "no such demon"));
                    return;
                }
                Pet* demon = p->GetPet();
                reads["onDemon"] = Holds(demon, kDemonicPactAura);
                reads["onHim"] = Holds(p, kDemonicPactAura);
                reads["onFriend"] = Holds(friendPlayer, kDemonicPactAura);
                Aura const* aura = friendPlayer ? friendPlayer->GetAura(kDemonicPactAura, EFFECT_INDEX_0) : NULL;
                reads["friendType"] = aura ? int64(aura->GetModifier()->m_auraname) : 0;
                reads["friendAmount"] = aura ? int64(aura->GetModifier()->m_amount) : 0;
                m_rec.Note("53646 held by the Voidwalker " + std::to_string(reads["onDemon"]) + ", by him " + std::to_string(reads["onHim"]) +
                           ", by the friend " + std::to_string(reads["onFriend"]) + "; the friend's aura type " + std::to_string(reads["friendType"]) +
                           ", amount " + std::to_string(reads["friendAmount"]));
                if (k == kDismiss)
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Voidwalker ended as a dismissed demon is");
                }
                else if (k == kEnd)
                {
                    LeaveTheGroup(p, friendPlayer);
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
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kSummon, "friend") == 1 && Kept(st, kSummon, "talent") == 1 && Kept(st, kSummon, "made") == 1;
                std::string const value = "pact=held=" + std::to_string(Kept(st, kDismiss, "onDemon")) + "/" + std::to_string(Kept(st, kDismiss, "onHim")) + "/" +
                                          std::to_string(Kept(st, kDismiss, "onFriend")) + ",friend=" + std::to_string(Kept(st, kDismiss, "friendType")) + "/" +
                                          std::to_string(Kept(st, kDismiss, "friendAmount")) + ",after=" + std::to_string(Kept(st, kEnd, "onDemon")) + "/" +
                                          std::to_string(Kept(st, kEnd, "onHim")) + "/" + std::to_string(Kept(st, kEnd, "onFriend"));
                bool const ok = ran && Kept(st, kDismiss, "onDemon") == 1 && Kept(st, kDismiss, "onHim") == 1 && Kept(st, kDismiss, "onFriend") == 1 &&
                                Kept(st, kDismiss, "friendType") == kAuraType && Kept(st, kDismiss, "friendAmount") == kPercent &&
                                Kept(st, kEnd, "onDemon") == 0 && Kept(st, kEnd, "onHim") == 0 && Kept(st, kEnd, "onFriend") == 0;
                std::string const detail =
                    "Demonic Pact (" + U(kDemonicPact) + ") gives the Voidwalker " + U(kDemonicPactAura) + " (the world's pet aura row), which the demon spreads "
                    "to his group as +10 percent spell power (aura type 317, the text \"your summoned demon grants the Demonic Pact effect to all nearby "
                    "friendly party and raid members\"), and which leaves all three with the demon";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDemonicPact = 47236;
            static constexpr uint32 kDemonicPactAura = 53646;
            static constexpr int64 kAuraType = 317;             ///< SPELL_AURA_MOD_SPELL_POWER_PCT: the aura of 53646's first effect
            static constexpr int64 kPercent = 10;               ///< its amount: the spell power the Demonic Pact effect gives (the text "increases spell power by $53646s1%")
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendSide = 4.0f;
            static constexpr uint32 kSummonMs = 3000;
            static constexpr uint32 kDismissMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kSummon = 0;
            static constexpr uint32 kDismiss = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;

            /// He and the friend leave the group, which is deleted.
            void LeaveTheGroup(Player* p, Player* friendPlayer)
            {
                if (!m_group)
                {
                    return;
                }
                if (p->GetGroup() == m_group.get())
                {
                    p->SetGroup(NULL);
                }
                if (friendPlayer && friendPlayer->GetGroup() == m_group.get())
                {
                    friendPlayer->SetGroup(NULL);
                }
                m_group.reset();
                m_rec.Note("he and the friend left the group");
            }

            ObjectGuid m_friend;
            std::unique_ptr<Group> m_group;     ///< the group he and the friend are linked to; never stored
        };
    }

    void RegisterWarlockDemonicPactScenarios(Runner& r)
    {
        r.Register(new WarlockDemonicPact());
    }
}
