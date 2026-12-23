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
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/PlayerRegistry.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanSpiritLinkTotem.cpp
 * @brief Spirit Link Totem's scenario (1731): the damage the raid around it takes is cut, and its health is shared.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Spirit Link Totem's summon (98008), the totem's two spells (98007 and 98017), the pulse (98020) and
        /// the spell the share is told as (98021), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& SpiritLinkPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 98008: 26 fields, fnv 791196f5
                { 98008, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 53006 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 98007: 26 fields, fnv d17097f1
                { 98007, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 98017: 26 fields, fnv 6d0f1952
                { 98017, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectTriggerSpell", 98020 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 98020: 26 fields, fnv 445b2c0a
                { 98020, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 98021: 49 fields, fnv b109cf72
                { 98021, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1731 `shaman-spirit-link-totem`: the Restoration stage, Spirit Link Totem (98008) learnt, and three friends in his group,
         * all level 85 mages of one maximum health: A 4 yards from him at full health, B 5 yards at 20 percent, C 30 yards at half.
         * He himself stands at 60 percent, so that the three of them within reach of the totem (A, B and he) share 60 percent and the pool
         * is 60 percent whatever his own maximum health is (the average of A's 100 and B's 20). Steps, each a wait whose act is
         * named:
         *  0. (1.5 s) the stage;
         *  1. (1.5 s) the healths set as above and read, and the totem dropped (DropTotem: it casts 98008 at himself, the totem
         *     is set down in front of him and casts 98007 and 98017 at itself; the pulse 98020 runs every second);
         *  2. (5.5 s) at 0.3 s: the first pulse landed on the first update after the drop (98017 starts its period at once) and the second at about 1 s; the healths and the two holders of 98007 are read;
         *  3. (0.5 s) at 0.3 s: 7 s after the drop, the totem (6 s) is gone.
         * The damage log of 98021 on A and the heal log of 98021 on B are read from the windows of steps 1 and 2 (the first of each:
         * the later pulses move a point at most), the logs of 98021 on C counted.
         *
         * `want` is what each member gives or takes to stand at the share of the three, `sum of health / sum of maximum`, read in
         * the act that sets the healths. The first pulse lands on the first update after the drop, so the first logs carry the act's own healths
         * and the amounts are judged to 0.1 percent of the maximum and 2 points (the millionths and the truncation); the equal percent of A, B and
         * him is judged in step 2 to the same.
         *
         * `link`: `link=<A's 98021 damage>/<B's 98021 heal>:<A's damage in percent of A's maximum>pct,shield=<1 when A and B hold
         * 98007>,away=<98021 logs on C>`. OK when A's damage and B's heal are about the want, the three stand within 3 percent of
         * each other afterwards, both hold the damage-taken aura, C has no log and no aura, and the totem is gone after its 6 s.
         * The master (world 036) gives the totem its two spells but no body for the pulse, so only the 10 percent takes effect:
         * BUG at `link=0/0,shield=1,away=0`.
         */
        class ShamanSpiritLinkTotem : public RestorationProofScenario
        {
        public:
            ShamanSpiritLinkTotem() : RestorationProofScenario("shaman-spirit-link-totem", 1731, "link") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kSummon };
            }

            /// A, B and C in his group.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                m_staged = StageFriend(p, kAYards);
                Player* second = m_staged ? StageSecondFriend(kBYards) : NULL;
                Player* third = m_staged ? StageSecondFriend(kCYards) : NULL;
                m_second = second ? second->GetObjectGuid() : ObjectGuid();
                m_third = third ? third->GetObjectGuid() : ObjectGuid();
                m_staged = m_staged && second && third;
                m_rec.Note(std::string("the three friends ") + (m_staged ? "spawned" : "not spawned") + ", 4, 5 and 30 yards from him, in his group");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStageMs), Wait(kDropMs), Wait(kPulseMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), SpiritLinkPrints().begin(), SpiritLinkPrints().end());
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
                    if (k == kSteps - 1)
                    {
                        EndTotems(p);
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                Player* a = Friend();
                Player* b = sPlayerRegistry.Find(m_second);
                Player* c = sPlayerRegistry.Find(m_third);
                bool const here = m_staged && a && b && c && a->GetGroup() == m_group.get() && b->GetGroup() == m_group.get() && c->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("the friends were not staged as wanted");
                    return;
                }
                if (k == 0)
                {
                    return;
                }
                if (k == 1)
                {
                    // A full, B at a fifth, he at 60 percent, C at half; read as set, then the totem
                    a->SetHealth(a->GetMaxHealth());
                    b->SetHealth(b->GetMaxHealth() / 5);
                    p->SetHealth(p->GetMaxHealth() * 6 / 10);
                    c->SetHealth(c->GetMaxHealth() / 2);
                    reads["aHealth"] = int64(a->GetHealth());
                    reads["aMax"] = int64(a->GetMaxHealth());
                    reads["bHealth"] = int64(b->GetHealth());
                    reads["bMax"] = int64(b->GetMaxHealth());
                    reads["sHealth"] = int64(p->GetHealth());
                    reads["sMax"] = int64(p->GetMaxHealth());
                    m_rec.Note("A " + std::to_string(reads["aHealth"]) + " of " + std::to_string(reads["aMax"]) + ", B " + std::to_string(reads["bHealth"]) + " of " +
                               std::to_string(reads["bMax"]) + ", he " + std::to_string(reads["sHealth"]) + " of " + std::to_string(reads["sMax"]));
                    DropTotem(*p, kSummon);
                    Totem* totem = FirstTotem(*p);
                    TotemRead const read = ReadTotem(totem);
                    reads["totem"] = read.present && read.entry == kSpiritLinkTotem ? 1 : 0;
                    m_rec.Note(TotemText(read));
                    return;
                }
                if (k == 2)
                {
                    reads["aAfter"] = int64(a->GetHealth());
                    reads["bAfter"] = int64(b->GetHealth());
                    reads["sAfter"] = int64(p->GetHealth());
                    reads["aShield"] = Holds(a, kShield);
                    reads["bShield"] = Holds(b, kShield);
                    reads["cShield"] = Holds(c, kShield);
                    reads["cHealth"] = int64(c->GetHealth());
                    m_rec.Note("after the first pulse A " + std::to_string(reads["aAfter"]) + ", B " + std::to_string(reads["bAfter"]) + ", he " + std::to_string(reads["sAfter"]) +
                               "; the totem stands: " + std::string(FirstTotem(*p) ? "yes" : "no"));
                    return;
                }
                reads["gone"] = FirstTotem(*p) ? 0 : 1;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 1, "totem") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the friends or the totem were not staged as wanted)";
                }
                int64 const aMax = Kept(st, 1, "aMax");
                int64 const bMax = Kept(st, 1, "bMax");
                int64 const sMax = Kept(st, 1, "sMax");
                int64 const aHealth = Kept(st, 1, "aHealth");
                int64 const bHealth = Kept(st, 1, "bHealth");
                int64 const sHealth = Kept(st, 1, "sHealth");
                double const share = double(aHealth + bHealth + sHealth) / double(aMax + bMax + sMax);
                int64 const wantA = aHealth - int64(std::llround(share * double(aMax)));
                int64 const wantB = int64(std::llround(share * double(bMax))) - bHealth;
                std::vector<uint32> const aHits = Concat(DamageLogsOn(1, kLink, m_friend), DamageLogsOn(2, kLink, m_friend));
                std::vector<HealLog> const bHeals1 = HealLogsOf(1, kLink, m_second);
                std::vector<HealLog> const bHeals2 = HealLogsOf(2, kLink, m_second);
                int64 const aHit = aHits.empty() ? 0 : int64(aHits[0]);
                int64 const bHeal = !bHeals1.empty() ? int64(bHeals1[0].heal) : (!bHeals2.empty() ? int64(bHeals2[0].heal) : 0);
                uint32 const onC = uint32(DamageLogsOn(1, kLink, m_third).size() + DamageLogsOn(2, kLink, m_third).size() + DamageLogsOn(3, kLink, m_third).size() +
                                          HealLogsOf(1, kLink, m_third).size() + HealLogsOf(2, kLink, m_third).size() + HealLogsOf(3, kLink, m_third).size());
                int64 const slack = aMax / 1000 + 2;
                bool const linked = aHit > 0 && bHeal > 0 && std::llabs(aHit - wantA) <= slack && std::llabs(bHeal - wantB) <= slack;
                // each stands at the same percent of his own maximum afterwards, to 3 percent (health regenerates before step 2's read)
                double const aPct = 100.0 * double(Kept(st, 2, "aAfter")) / double(aMax);
                double const bPct = 100.0 * double(Kept(st, 2, "bAfter")) / double(bMax);
                double const sPct = 100.0 * double(Kept(st, 2, "sAfter")) / double(sMax);
                bool const equal = linked && std::fabs(aPct - bPct) <= 3.0 && std::fabs(aPct - sPct) <= 3.0 && std::fabs(aPct - 100.0 * share) <= 3.0;
                bool const shield = Kept(st, 2, "aShield") == 1 && Kept(st, 2, "bShield") == 1;
                bool const distant = Kept(st, 2, "cShield") == 0 && onC == 0;
                bool const gone = Kept(st, 3, "gone") == 1;
                std::string value = "link=" + std::to_string(aHit) + "/" + std::to_string(bHeal);
                if (aHit > 0)
                {
                    value += ":" + std::to_string(std::llround(100.0 * double(aHit) / double(aMax))) + "pct";
                }
                value += std::string(",shield=") + (shield ? "1" : "0") + ",away=" + U(onC);
                bool const ok = linked && equal && shield && distant && gone;
                std::string const detail =
                    "Spirit Link Totem takes 10 percent off the damage the raid around it takes and every second brings each of them to the same percent of his "
                    "maximum health: A (full) took " + std::to_string(aHit) + " for a wanted " + std::to_string(wantA) + ", B (a fifth) gained " + std::to_string(bHeal) +
                    " for a wanted " + std::to_string(wantB) + " (0.1 percent of the maximum and 2 points allowed), they stood at " +
                    std::to_string(std::llround(aPct)) + " / " + std::to_string(std::llround(bPct)) + " / " + std::to_string(std::llround(sPct)) +
                    " percent, the friend 30 yards away was left alone and the totem is gone after 6 s; the master has no body for the pulse";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummon = 98008;
            static constexpr uint32 kShield = 98007;        ///< the totem's raid area aura: 10 percent less damage taken
            static constexpr uint32 kLink = 98021;          ///< the spell the loss and the gain are told as
            static constexpr uint32 kSpiritLinkTotem = 53006;
            static constexpr float kAYards = 4.0f;
            static constexpr float kBYards = 5.0f;
            static constexpr float kCYards = 30.0f;
            static constexpr uint32 kStageMs = 1500;
            static constexpr uint32 kDropMs = 1500;
            static constexpr uint32 kPulseMs = 5500;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;

            bool m_staged = false;
            ObjectGuid m_second;
            ObjectGuid m_third;

            /// `first` then `second`.
            static std::vector<uint32> Concat(std::vector<uint32> first, std::vector<uint32> const& second)
            {
                first.insert(first.end(), second.begin(), second.end());
                return first;
            }

            /// The damage of the SMSG_SPELLNONMELEEDAMAGELOG packets of `spell` that landed on `target` in step k's windows, in order.
            std::vector<uint32> DamageLogsOn(uint32 k, uint32 spell, ObjectGuid const& target) const
            {
                std::vector<uint32> amounts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == spell && log.target == target.GetRawValue())
                    {
                        amounts.push_back(log.damage);
                    }
                }
                return amounts;
            }
        };
    }

    void RegisterShamanSpiritLinkTotemScenarios(Runner& r)
    {
        r.Register(new ShamanSpiritLinkTotem());
    }
}
