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
 * @file ScenariosShamanHealingStreamTotem.cpp
 * @brief Healing Stream Totem's scenarios: the heal of its tick, with and without Soothing Rains (1600), and the
 * resistance of Glyph of Healing Stream Totem (1601).
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /**
         * What the two scenarios share: the totem's own 5672 aura holds 28 at level 85 (the client text's $5672m1: the
         * aura's scaling coefficient 0.028 of the level 85 scaling value 1004.49), the base the heal of a tick starts from.
         */
        constexpr int64 kTickBase = 28;

        /**
         * S1600 `shaman-healing-stream-tick`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100, which a
         * heal of no damage class cannot cross anyway) and a level 85 human mage, the friend, 25 yards from him in his
         * group at half health. Healing Stream Totem is dropped (his triggered cast of 5394); its aura (5672) ticks every
         * 2 s, each tick hitting the party members within 30 yards of the totem (52041's dummy effect) with the heal 52042.
         * Then Soothing Rains (16205, +50 percent, put on him by call as his own aura) is put on him and the totem ticks
         * three times more. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the friend at half health; the totem dropped; its own 5672 amount read; the step lasts 7.0 s (ticks
         *     at about 2.1, 4.1 and 6.1 s after the drop);
         *  2. at 7.3 s: the three heals of 52042 the friend took are read, the tick the engine reckons for the base 28
         *     (his healing bonus for 5672, UnitCombat::SpellHealingBonusDone), then Soothing Rains put on him; the step
         *     lasts 6.5 s (ticks at about 8.1, 10.1 and 12.1 s);
         *  3. at 13.8 s: the three heals of this step are read; the totem is ended and Soothing Rains taken off him; he
         *     and the friend leave the group.
         *
         * `tick`: `tick=<the three heals before Soothing Rains>/<the three after it>,want=<the tick for base 28>/<the same
         * raised by Soothing Rains' amount>,own=<the totem's own 5672 amount>,power=<his healing power>` (the amounts in
         * points, joined by `+`). OK at `tick=<w>+<w>+<w>/<s>+<s>+<s>,want=<w>/<s>,own=28`, w the bonus heal of the base 28
         * (28 + 0.0827 of his healing power, rounded down as the engine does) and s w x 150 / 100 rounded down: the base is
         * the totem's own aura's, the bonus is his as for 5672, Soothing Rains raises the whole tick by its 50 (the text of
         * 16187: "Increases the amount healed by your Healing Stream Totem by $s1%"). The master's arm reads 52041's own
         * base 6 and reckons no Soothing Rains share: BUG at 6 + the same bonus, three equal heals both times.
         */
        class ShamanHealingStreamTick : public ShamanProofScenario
        {
        public:
            ShamanHealingStreamTick() : ShamanProofScenario("shaman-healing-stream-tick", 1600, "tick") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kFirstMs), Wait(kSecondMs), Wait(kEndMs) };
            }

            bool Heals() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsFor({ kHealingStreamTotemSpell, kHealingStream, 52041, kHealingStreamHeal, kSoothingRainsRankTwo });
            }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away, at half health");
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
                    reads["power"] = int64(p->Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE));
                    DropTotem(*p, kHealingStreamTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem ? 1 : 0;
                    reads["own"] = AmountOf(totem, kHealingStream, EFFECT_INDEX_0);
                    m_rec.Note(TotemText(ReadTotem(totem)) + "; its own 5672 amount " + std::to_string(reads["own"]));
                    return;
                }
                KeepTicks(reads, k - 1, friendPlayer);
                if (k == 1)
                {
                    reads["want"] = TickWith(*p, friendPlayer, int32(kTickBase));
                    PutAura(p, kSoothingRainsRankTwo, p);
                    reads["rains"] = AmountOf(p, kSoothingRainsRankTwo, EFFECT_INDEX_0);
                    m_rec.Note("the tick the engine reckons for base " + std::to_string(kTickBase) + " " + std::to_string(reads["want"]) +
                               "; Soothing Rains (" + U(kSoothingRainsRankTwo) + ") put on him, amount " + std::to_string(reads["rains"]));
                }
                else
                {
                    EndTotems(p);
                    p->Auras().RemoveAurasDueToSpell(kSoothingRainsRankTwo);
                    LeaveTheGroup(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const want = Kept(st, 1, "want");
                int64 const rains = Kept(st, 1, "rains");
                int64 const wantRaised = want * (100 + rains) / 100;
                bool const ran = Kept(st, 0, "friend") == 1 && Kept(st, 0, "totem") == 1 && want > kTickBase && rains == kRainsPercent;
                bool const ok = ran && AllTicks(st, 1, want) && AllTicks(st, 2, wantRaised) && Kept(st, 0, "own") == kTickBase;
                std::string const value = "tick=" + TicksText(st, 1) + "/" + TicksText(st, 2) + ",want=" + std::to_string(want) + "/" +
                                          std::to_string(wantRaised) + ",own=" + std::to_string(Kept(st, 0, "own")) +
                                          ",power=" + std::to_string(Kept(st, 0, "power"));
                std::string const detail =
                    "each tick of Healing Stream Totem is the base " + std::to_string(kTickBase) + " of the totem's own 5672 aura (28 at level 85, the text's $5672m1) with his "
                    "healing bonus for 5672 (0.0827 of his healing power), and Soothing Rains (16205: +50 percent) raises the whole tick";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int64 kRainsPercent = 50;     ///< 16205's effect 0: the percent it adds to the totem's heal
            static constexpr float kFriendYards = 25.0f;
            static constexpr uint32 kFirstMs = 7000;
            static constexpr uint32 kSecondMs = 6500;
            static constexpr uint32 kEndMs = 1500;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kTicks = 3;

            /// The heals of 52042 the friend took in step `window`'s windows, kept under `t1`... and `n` of step k's reads.
            void KeepTicks(std::map<std::string, int64>& reads, uint32 window, Player* friendPlayer)
            {
                std::vector<uint32> const ticks = friendPlayer ? HealsOn(window, kHealingStreamHeal, friendPlayer->GetObjectGuid()) : std::vector<uint32>();
                reads["n"] = int64(ticks.size());
                for (uint32 i = 0; i < kTicks && i < ticks.size(); ++i)
                {
                    reads[std::string("t") + char('1' + i)] = int64(ticks[i]);
                }
                m_rec.Note("the heals of " + U(kHealingStreamHeal) + " the friend took in step " + U(window + 1) + ": " + Joined(ticks));
            }

            /// Whether step k kept exactly three ticks, each `amount`.
            static bool AllTicks(St const& st, uint32 k, int64 amount)
            {
                return Kept(st, k, "n") == int64(kTicks) && Kept(st, k, "t1") == amount && Kept(st, k, "t2") == amount && Kept(st, k, "t3") == amount;
            }

            /// The ticks step k kept, joined by `+`; `none` for none.
            static std::string TicksText(St const& st, uint32 k)
            {
                std::string out;
                for (uint32 i = 0; i < kTicks; ++i)
                {
                    int64 const tick = Kept(st, k, (std::string("t") + char('1' + i)).c_str());
                    if (tick != -2)
                    {
                        out += (out.empty() ? "" : "+") + std::to_string(tick);
                    }
                }
                int64 const n = Kept(st, k, "n");
                return (out.empty() ? std::string("none") : out) + (n > int64(kTicks) ? "(" + std::to_string(n) + " ticks)" : std::string());
            }
        };

        /**
         * S1601 `shaman-healing-stream-glyph`: the same shaman and friend (25 yards away), Healing Stream Totem dropped
         * with no glyph, read, ended; then Glyph of Healing Stream Totem (55456, put on him by call as his own aura), the
         * totem dropped again, read, ended. The totem casts Elemental Resistance (8185) as its second spell, which the
         * glyph's owner alone gets (a check-cast row refuses the cast of a totem whose owner holds none); each read counts
         * who holds 8185 and its amount, and the heals the friend took. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the totem dropped with no glyph; the step lasts 7.0 s;
         *  2. at 7.3 s: 8185 on him and on the friend and the heals of the step read; the totem ended; the step lasts 1.5 s;
         *  3. at 8.8 s: the glyph put on him by call; the totem dropped; the step lasts 7.0 s;
         *  4. at 15.8 s: 8185 on him and on the friend, its amount, and the heals read; the totem ended, the glyph taken off him;
         *     he and the friend leave the group.
         *
         * `glyph`: `glyph=without=<8185 on him>/<8185 on the friend>,with=<on him>/<on the friend>,amount=<his 8185 amount>/<the
         * friend's>,tick=<the heals without the glyph>/<the heals with it>,want=<the tick for base 28>`. OK at
         * `glyph=without=0/0,with=1/1,amount=195/195,tick=<w>+<w>+<w>/<w>+<w>+<w>,want=<w>`: the glyph gives the party the
         * resistance (the text of 55456: "also increases the Fire, Frost, and Nature resistance of party and raid members
         * within 30 yards by [the level formula]", 195 at level 85) and no longer raises the heal (patch 4.0.1 removed
         * that; the 4.3.4 text is the resistance only). The master casts no second spell and its arm reads the glyph's
         * dummy 20: BUG at no 8185 either time and a glyphed tick 20 percent over the other.
         */
        class ShamanHealingStreamGlyph : public ShamanProofScenario
        {
        public:
            ShamanHealingStreamGlyph() : ShamanProofScenario("shaman-healing-stream-glyph", 1601, "glyph") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kTotemMs), Wait(kCleanupMs), Wait(kTotemMs), Wait(kEndMs) };
            }

            bool Heals() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsFor({ kHealingStreamTotemSpell, kHealingStream, 52041, kHealingStreamHeal, kElementalResistance, kGlyph });
            }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away, at half health");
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
                if (k == kFirstDrop || k == kSecondDrop)
                {
                    reads["friend"] = friendPlayer ? 1 : 0;
                    if (k == kSecondDrop)
                    {
                        PutAura(p, kGlyph, p);
                        reads["glyph"] = Holds(p, kGlyph);
                        m_rec.Note("Glyph of Healing Stream Totem (" + U(kGlyph) + ") put on him by call: " + (reads["glyph"] ? "held" : "not held"));
                    }
                    DropTotem(*p, kHealingStreamTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem ? 1 : 0;
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    return;
                }
                uint32 const window = k - 1;
                std::vector<uint32> const ticks = friendPlayer ? HealsOn(window, kHealingStreamHeal, friendPlayer->GetObjectGuid()) : std::vector<uint32>();
                reads["n"] = int64(ticks.size());
                for (uint32 i = 0; i < kTicks && i < ticks.size(); ++i)
                {
                    reads[std::string("t") + char('1' + i)] = int64(ticks[i]);
                }
                reads["him"] = Holds(p, kElementalResistance);
                reads["friendHolds"] = Holds(friendPlayer, kElementalResistance);
                reads["himAmount"] = AmountOf(p, kElementalResistance, EFFECT_INDEX_0);
                reads["friendAmount"] = AmountOf(friendPlayer, kElementalResistance, EFFECT_INDEX_0);
                reads["want"] = TickWith(*p, friendPlayer, int32(kTickBase));
                m_rec.Note("8185 on him " + std::to_string(reads["him"]) + " (amount " + std::to_string(reads["himAmount"]) + "), on the friend " +
                           std::to_string(reads["friendHolds"]) + " (amount " + std::to_string(reads["friendAmount"]) + "); the heals of " +
                           U(kHealingStreamHeal) + " the friend took: " + Joined(ticks));
                EndTotems(p);
                if (k == kSecondRead)
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                    LeaveTheGroup(p);
                }
                else
                {
                    HalveFriend();
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const want = Kept(st, kSecondRead, "want");
                bool const ran = Kept(st, kFirstDrop, "friend") == 1 && Kept(st, kFirstDrop, "totem") == 1 && Kept(st, kSecondDrop, "totem") == 1 &&
                                 Kept(st, kSecondDrop, "glyph") == 1 && want > kTickBase;
                bool const without = Kept(st, kFirstRead, "him") == 0 && Kept(st, kFirstRead, "friendHolds") == 0;
                bool const with = Kept(st, kSecondRead, "him") == 1 && Kept(st, kSecondRead, "friendHolds") == 1;
                bool const amounts = Kept(st, kSecondRead, "himAmount") == kResistance && Kept(st, kSecondRead, "friendAmount") == kResistance;
                bool const ticks = AllTicks(st, kFirstRead, want) && AllTicks(st, kSecondRead, want);
                std::string const value = "glyph=without=" + std::to_string(Kept(st, kFirstRead, "him")) + "/" + std::to_string(Kept(st, kFirstRead, "friendHolds")) +
                                          ",with=" + std::to_string(Kept(st, kSecondRead, "him")) + "/" + std::to_string(Kept(st, kSecondRead, "friendHolds")) +
                                          ",amount=" + std::to_string(Kept(st, kSecondRead, "himAmount")) + "/" + std::to_string(Kept(st, kSecondRead, "friendAmount")) +
                                          ",tick=" + TicksText(st, kFirstRead) + "/" + TicksText(st, kSecondRead) + ",want=" + std::to_string(want);
                std::string const detail =
                    "Glyph of Healing Stream Totem gives the party the Fire, Frost and Nature resistance of Elemental Resistance (" + U(kElementalResistance) +
                    ": 195 at level 85, the text of 55456) through the totem's second spell and no longer raises the heal (patch 4.0.1; the 4.3.4 text is the "
                    "resistance only); without the glyph the totem casts none";
                return value + (ran && without && with && amounts && ticks ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kElementalResistance = 8185;
            static constexpr uint32 kGlyph = 55456;
            static constexpr int64 kResistance = 195;       ///< the text of 55456 at level 85: 85 + (85 - 70) x 5 + (85 - 80) x 7
            static constexpr float kFriendYards = 25.0f;
            static constexpr uint32 kTotemMs = 7000;
            static constexpr uint32 kCleanupMs = 1500;
            static constexpr uint32 kEndMs = 1500;
            static constexpr uint32 kFirstDrop = 0;         ///< the step that drops the totem with no glyph
            static constexpr uint32 kFirstRead = 1;         ///< the step that reads it
            static constexpr uint32 kSecondDrop = 2;        ///< the step that puts the glyph on him and drops the totem again
            static constexpr uint32 kSecondRead = 3;        ///< the step that reads it
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kTicks = 3;

            static bool AllTicks(St const& st, uint32 k, int64 amount)
            {
                return Kept(st, k, "n") == int64(kTicks) && Kept(st, k, "t1") == amount && Kept(st, k, "t2") == amount && Kept(st, k, "t3") == amount;
            }

            static std::string TicksText(St const& st, uint32 k)
            {
                std::string out;
                for (uint32 i = 0; i < kTicks; ++i)
                {
                    int64 const tick = Kept(st, k, (std::string("t") + char('1' + i)).c_str());
                    if (tick != -2)
                    {
                        out += (out.empty() ? "" : "+") + std::to_string(tick);
                    }
                }
                int64 const n = Kept(st, k, "n");
                return (out.empty() ? std::string("none") : out) + (n > int64(kTicks) ? "(" + std::to_string(n) + " ticks)" : std::string());
            }
        };
    }

    namespace
    {
        /**
         * S3735 `shaman-idle-totem-unseen`: Healing Stream Totem (5394) dropped and moved 25 yards behind him, then a
         * hostile Camel with the AI of its template 10 yards beyond the totem, 35 yards from him.
         *
         * `sight=<staged>/<victim>`: whether the Camel would attack on sight (it may initiate, is hostile to the totem and
         * sees it), and its victim 2 s after it stands there. OK at `sight=1/none`: a totem that shoots nothing draws no
         * idle creature. BUG where the Camel attacks it: `sight=1/totem`.
         */
        class ShamanIdleTotemUnseen : public ShamanProofScenario
        {
        public:
            ShamanIdleTotemUnseen() : ShamanProofScenario("shaman-idle-totem-unseen", 3735, "sight") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsFor({ kHealingStreamTotemSpell, kHealingStream, 52041, kHealingStreamHeal });
            }

            std::vector<Step> Steps() const override { return { Wait(1500), Wait(3000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= 2 || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    reads["ran"] = 1;
                    if (k == 0)
                    {
                        DropTotem(*p, kHealingStreamTotemSpell);
                        return;
                    }
                    Totem* totem = FirstTotem(*p);
                    if (!totem)
                    {
                        return;
                    }
                    totem->SetMaxHealth(1000000);
                    totem->SetHealth(1000000);
                    float const x = P0.x - kBehindYards;
                    p->GetMap()->CreatureRelocation(totem, x, P0.y, Ground(x, P0.y, P0.z), PlayerFacing());
                    float const mobX = x - kMobYards;
                    Creature* mob = SpawnTarget(kCamel, 85, mobX, P0.y, Ground(mobX, P0.y, P0.z), PlayerFacing());
                    if (mob)
                    {
                        mob->setFaction(14);
                        mob->AIM_Initialize();
                        m_mob = mob->GetObjectGuid();
                    }
                    return;
                }
                reads["read"] = 1;
                if (k == 0)
                {
                    return;
                }
                Creature* mob = p->GetMap()->GetCreature(m_mob);
                Totem* totem = FirstTotem(*p);
                if (mob && totem)
                {
                    m_staged = mob->CanInitiateAttack() && mob->IsHostileTo(totem) && mob->AI()->IsVisible(totem);
                    Unit const* victim = mob->getVictim();
                    m_victim = !victim ? "none" : victim == totem ? "totem" : "other";
                }
                EndTotems(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(the steps did not all run)";
                }
                std::string const value = "sight=" + std::to_string(m_staged ? 1 : 0) + "/" + m_victim;
                bool const ok = value == "sight=1/none";
                return value + (ok ? "(OK: " : "(BUG: ") + "a totem that shoots nothing draws no idle creature)";
            }

        private:
            static constexpr float kBehindYards = 25.0f;
            static constexpr float kMobYards = 10.0f;

            ObjectGuid m_mob;
            bool m_staged = false;
            std::string m_victim = "unread";
        };
    }

    void RegisterShamanHealingStreamTotemScenarios(Runner& r)
    {
        r.Register(new ShamanHealingStreamTick());
        r.Register(new ShamanHealingStreamGlyph());
        r.Register(new ShamanIdleTotemUnseen());
    }
}
