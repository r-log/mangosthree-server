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
#include "social/groups/Group.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockSoulstone.cpp
 * @brief Soulstone's scenarios: Soulstone Resurrection (20707) cast at a dead friend in the warlock's group, and Create
 * Soulstone's (693) item. Orders 1353 and 1403.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1353 `warlock-soulstone-dead-ally`: Soulstone Resurrection (20707, the one spell of the Soulstone item, learned
         * as a spell and cast with no item) cast by a level 85 human warlock at a friend, a level 85 mage 4 yards to his
         * side in his group, whom the Camel has struck dead. The cast takes 3,000 ms (the client's data; the time
         * SMSG_SPELL_START tells is read from the trace). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Camel deals the friend all his health as plain damage (UnitCombat::DealDamage);
         *  2. at 1.5 s: the warlock's Soulstone Resurrection at the dead friend; the step lasts 3.6 s;
         *  3. at 5.1 s, 0.6 s after the cast ended: whether the friend has a resurrection request
         *     (Player::isRessurectRequested) and, when he has one, he accepts it
         *     (Player::ResurectUsingRequestData, by call: the client's accept); his health is read as thousandths of his
         *     maximum, and whether he is alive;
         *  4. at 6.3 s: the warlock's Soulstone Resurrection at himself, a live target; the step lasts 3.6 s;
         *  5. at 9.9 s: what he holds of the stone, and how long.
         * His mana is not set: the spell costs none. The cast is the cast handler's (CastAsHandler).
         *
         * `soulstone`: `soulstone=cast=<the cast time SMSG_SPELL_START told in step 2>/<the spell of its SMSG_SPELL_GO>,
         * request=<1 when the friend had a request>,health=<his health in thousandths of his maximum after he accepted>/<1
         * when he is alive>,stone=<1 when the warlock holds 20707>/<its full duration in ms>`. OK at `cast=3000/20707,
         * request=1,health=300/1,stone=1/900000ms`: the cast of the stone resurrects its dead target as the item's text
         * says ("If cast on a dead target, they are instantly resurrected. Targets resurrect with 30% health and 30%
         * mana."): the request is sent when the cast ends, and the health the friend takes at his accept is 30 percent of
         * his maximum; the stone on a live target (the warlock himself, 900,000 ms, 15 minutes) is the engine's, which the
         * row of the stone leaves alone. The master sends no request, and the friend stays dead: `cast=3000/20707,
         * request=0,health=0/0,stone=1/900000ms` (BUG). The stone on the live target is a proof line: it reads the same
         * on both.
         */
        class WarlockSoulstoneDeadAlly : public WarlockSoulstoneRebirthScenario
        {
        public:
            WarlockSoulstoneDeadAlly() : WarlockSoulstoneRebirthScenario("warlock-soulstone-dead-ally", 1353, "soulstone") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSoulstoneResurrection }; }

            void AfterStage(Player& p) override
            {
                WarlockSoulstoneRebirthScenario::AfterStage(p);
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
                m_rec.Note("the friend, a level " + U(kFriendLevel) + " mage, " + (m_friend ? "spawned" : "was not spawned") + " in his group");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastAtMs - kStrikeAtMs), Wait(kJudgeAtMs - kCastAtMs), Wait(kOwnAtMs - kJudgeAtMs),
                         Wait(kReadAtMs - kOwnAtMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kSoulstoneResurrection, kSoulstone, kResurrection });
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* friendPlayer = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kRead)
                    {
                        LeaveTheGroup(p, friendPlayer);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (!friendPlayer)
                {
                    m_rec.Note("the friend was not spawned; nothing is done");
                    return;
                }
                if (k == kStrike)
                {
                    CamelStrikes(camel, friendPlayer);
                    reads["dead"] = friendPlayer->IsAlive() ? 0 : 1;
                    m_rec.Note(std::string("the Camel deals the friend his health as plain damage: ") + (friendPlayer->IsAlive() ? "alive" : "dead"));
                }
                else if (k == kCast)
                {
                    reads["cast"] = int64(CastAsHandler(p, kSoulstoneResurrection, friendPlayer, uint8(k + 1)));
                    m_rec.Note("his Soulstone Resurrection at the dead friend: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kJudge)
                {
                    reads["requested"] = friendPlayer->isRessurectRequested() ? 1 : 0;
                    if (reads["requested"])
                    {
                        friendPlayer->ResurectUsingRequestData();
                    }
                    reads["alive"] = friendPlayer->IsAlive() ? 1 : 0;
                    reads["health"] = int64(friendPlayer->GetHealth());
                    reads["maxHealth"] = int64(friendPlayer->GetMaxHealth());
                    m_rec.Note(std::string("the friend ") + (reads["requested"] ? "has" : "has no") + " resurrection request" +
                               (reads["requested"] ? " and accepts it" : "") + "; he is " + (reads["alive"] ? "alive" : "dead") +
                               " with " + std::to_string(reads["health"]) + " of " + std::to_string(reads["maxHealth"]) + " health");
                }
                else if (k == kOwn)
                {
                    reads["cast"] = int64(CastAsHandler(p, kSoulstoneResurrection, p, uint8(k + 1)));
                    m_rec.Note("his Soulstone Resurrection at himself: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kRead)
                {
                    reads["held"] = Holds(p, kSoulstoneResurrection);
                    reads["ms"] = int64(HolderDuration(p, kSoulstoneResurrection));
                    m_rec.Note("he holds 20707: " + std::to_string(reads["held"]) + ", its full duration " + std::to_string(reads["ms"]) + " ms");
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
                ran = ran && Kept(st, kStrike, "dead") == 1 && Kept(st, kCast, "cast") == int64(kSoulstoneResurrection) &&
                      Kept(st, kOwn, "cast") == int64(kSoulstoneResurrection);
                CastPath const path = CastPathOf(kCast);
                int64 const permille = Permille(Kept(st, kJudge, "health"), Kept(st, kJudge, "maxHealth"));
                std::string const value = "soulstone=cast=" + U(path.castTime) + "/" + U(path.go) + ",request=" + std::to_string(Kept(st, kJudge, "requested")) +
                                          ",health=" + std::to_string(permille) + "/" + std::to_string(Kept(st, kJudge, "alive")) + ",stone=" +
                                          std::to_string(Kept(st, kRead, "held")) + "/" + std::to_string(Kept(st, kRead, "ms")) + "ms";
                bool const ok = ran && path.start == kSoulstoneResurrection && path.castTime == kCastMs && path.go == kSoulstoneResurrection &&
                                Kept(st, kJudge, "requested") == 1 &&
                                permille == int64(kResurrectPermille) && Kept(st, kJudge, "alive") == 1 && Kept(st, kRead, "held") == 1 &&
                                Kept(st, kRead, "ms") == int64(kStoneMs);
                std::string const detail =
                    "Soulstone Resurrection (" + U(kSoulstoneResurrection) + ") cast on a dead friend sends him a resurrection request when its cast of " +
                    U(kCastMs) + " ms ends, with 30 percent of his health (" + U(kResurrection) + "), which he takes at his accept; on a live target "
                    "(himself) it stores the soul as the aura of " + U(kStoneMs) + " ms, as it does today; the master sends the dead friend no request";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulstoneResurrection = 20707; ///< the Soulstone item's spell: 3,000 ms, UNIT_TARGET_RAID, a 900,000 ms aura on a live target
            static constexpr uint32 kSoulstone = 6203;              ///< the spell its second effect triggers: a dummy that does nothing
            static constexpr uint32 kResurrection = 95750;          ///< the resurrection a cast on a dead target makes: RESURRECT, 30 percent
            static constexpr uint32 kCastMs = 3000;                 ///< 20707's cast time, the client's data
            static constexpr uint32 kStoneMs = 900000;              ///< 20707's duration, the client's data: 15 minutes
            static constexpr uint32 kResurrectPermille = 300;       ///< the item's text: "Targets resurrect with 30% health and 30% mana"
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendSide = 4.0f;
            static constexpr uint32 kStrikeAtMs = 300;
            static constexpr uint32 kCastAtMs = 1500;
            static constexpr uint32 kJudgeAtMs = 5100;
            static constexpr uint32 kOwnAtMs = 6300;
            static constexpr uint32 kReadAtMs = 9900;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kStrike = 0;
            static constexpr uint32 kCast = 1;
            static constexpr uint32 kJudge = 2;
            static constexpr uint32 kOwn = 3;
            static constexpr uint32 kRead = 4;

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

        /**
         * S1403 `warlock-create-soulstone`: Create Soulstone (693: a cast of 3,000 ms whose one effect creates the item 5232,
         * a Soulstone) cast by a level 85 Destruction warlock taught it, at himself, with his mana set to its maximum. Steps,
         * each a wait whose act is named:
         *  1. at 0.3 s: the Soulstones in his bags counted, Create Soulstone at himself; the step lasts 3.5 s;
         *  2. at 3.8 s: the Soulstones in his bags counted again; the step lasts 0.3 s.
         *
         * `createsoulstone`: `createsoulstone=stones=<before>/<after>`. OK at `stones=0/1`: the cast makes one Soulstone
         * ("Creates a Soulstone", the spell's text; `spell_info.py 693`: effect CREATE_ITEM, 1 point, item 5232). The 15
         * minute aura of its use is 1353's `stone=1/900000ms`. Source: #913's To prove 1. The master reads the same rows:
         * the line is the same on both trees.
         */
        class WarlockCreateSoulstone : public WarlockProofScenario
        {
        public:
            WarlockCreateSoulstone() : WarlockProofScenario("warlock-create-soulstone", 1403, "createsoulstone") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCreateSoulstone }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({}), Extra());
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
                reads["stones"] = int64(p->GetInventoryMgr().GetItemCount(kStone));
                if (k == 0)
                {
                    reads["cast"] = Cast(p, kCreateSoulstone, p, k);
                }
                m_rec.Note("the Soulstones in his bags: " + std::to_string(reads["stones"]) + (k == 0 ? "; he casts Create Soulstone: cast " + U(uint32(reads["cast"])) : std::string()));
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
                ran = ran && Kept(st, 0, "cast") == int64(kCreateSoulstone);
                int64 const before = Kept(st, 0, "stones");
                int64 const after = Kept(st, 1, "stones");
                bool const ok = ran && before == 0 && after == 1;
                std::string const value = "createsoulstone=stones=" + Num(before) + "/" + Num(after);
                std::string const detail =
                    "Create Soulstone (" + U(kCreateSoulstone) + ") puts one Soulstone (" + U(kStone) + ") in his bags";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCreateSoulstone = 693;
            static constexpr uint32 kStone = 5232;              ///< 693's effect's item (`spell_info.py 693`, EffectItemType)
            static constexpr uint32 kCastMs = 3500;             ///< a cast of 3,000 ms, then the margin
            static constexpr uint32 kEndMs = 300;
            static constexpr size_t kSteps = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 693: 26 fields, fnv 110c81d6
                    { 693, { { "eff0.present", 1 }, { "eff0.Effect", 24 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectItemType", 5232 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * S3022 `warlock-soulstone-glyph`: Glyph of Soulstone (56231, +40) on a level 85 warlock's two resurrections. He holds
         * the glyph (put on him by call as a passive aura). The Camel strikes a friend, a level 85 mage, dead and he casts
         * the resurrection a Soulstone casts on a dead target (95750), triggered; the friend accepts it. Then the Camel strikes
         * him dead and he casts Use Soulstone (3026), triggered, as the client's request to resurrect himself does.
         *
         * `soulstoneglyph`: `soulstoneglyph=ally=<the friend's health>/<mana>,self=<his health>/<mana>`, each in thousandths of
         * the maximum, read right after. OK at `ally=700/300,self=700/300`: the glyph's text names the health alone (30 + 40
         * percent), the mana stays 30 percent. The base raises the mana too: `ally=700/700,self=700/700` (BUG).
         */
        class WarlockSoulstoneGlyph : public WarlockSoulstoneRebirthScenario
        {
        public:
            WarlockSoulstoneGlyph() : WarlockSoulstoneRebirthScenario("warlock-soulstone-glyph", 3022, "soulstoneglyph") {}

        protected:
            bool TakesDamage() const override { return true; }

            void AfterStage(Player& p) override
            {
                WarlockSoulstoneRebirthScenario::AfterStage(p);
                PutAura(&p, kGlyphOfSoulstone);
                m_friend = ObjectGuid();
                float const y = P0.y + kSide;
                if (Player* mage = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                {
                    m_friend = mage->GetObjectGuid();
                    mage->SetLevel(kLevel);
                    mage->InitStatsForLevel(true);
                }
                m_rec.Note(std::string("Glyph of Soulstone put on him by call: ") + (p.Auras().HasAura(kGlyphOfSoulstone) ? "held" : "not held") +
                           "; the friend " + (m_friend ? "spawned" : "was not spawned"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kResurrection });
                prints.insert(prints.end(), more.begin(), more.end());
                // 56231: 26 fields, fnv 8a666e8d
                prints.push_back({ 56231, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                // 3026: 26 fields, fnv d14c164d
                prints.push_back({ 3026, { { "eff0.present", 1 }, { "eff0.Effect", 94 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kGlyphSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                Player* who = k == 0 ? (m_friend ? sPlayerRegistry.Find(m_friend) : NULL) : p;
                if (!who)
                {
                    m_rec.Note("the friend was not spawned; nothing is done");
                    return;
                }
                CamelStrikes(camel, who);
                reads["dead"] = who->IsAlive() ? 0 : 1;
                p->CastSpell(who, k == 0 ? kResurrection : kUseSoulstone, true);
                if (k == 0 && who->isRessurectRequested())
                {
                    who->ResurectUsingRequestData();
                }
                reads["health"] = Permille(int64(who->GetHealth()), int64(who->GetMaxHealth()));
                reads["mana"] = Permille(int64(who->GetPower(POWER_MANA)), int64(who->GetMaxPower(POWER_MANA)));
                m_rec.Note(std::string(k == 0 ? "the friend" : "he") + " was struck dead and resurrected: health " + std::to_string(reads["health"]) +
                           " and mana " + std::to_string(reads["mana"]) + " thousandths");
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kGlyphSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kGlyphSteps)) + " wanted)";
                }
                bool ok = true;
                std::string value = "soulstoneglyph=";
                for (uint32 k = 0; k < kGlyphSteps; ++k)
                {
                    value += std::string(k ? ",self=" : "ally=") + std::to_string(Kept(st, k, "health")) + "/" + std::to_string(Kept(st, k, "mana"));
                    ok = ok && Kept(st, k, "dead") == 1 && Kept(st, k, "health") == kHealth && Kept(st, k, "mana") == kMana;
                }
                std::string const detail = "Glyph of Soulstone (" + U(kGlyphOfSoulstone) + ") raises the health a Soulstone gives to 70 percent and leaves the mana at 30";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kGlyphOfSoulstone = 56231;
            static constexpr uint32 kResurrection = 95750;  ///< RESURRECT, 30 percent: what a Soulstone casts on a dead target
            static constexpr uint32 kUseSoulstone = 3026;   ///< SELF_RESURRECT, 30 percent health, 30 percent mana
            static constexpr int64 kHealth = 700;
            static constexpr int64 kMana = 300;
            static constexpr uint32 kLevel = 85;
            static constexpr float kSide = 4.0f;
            static constexpr uint32 kStepMs = 1500;
            static constexpr size_t kGlyphSteps = 2;

            ObjectGuid m_friend;
        };
    }

    void RegisterWarlockSoulstoneScenarios(Runner& r)
    {
        r.Register(new WarlockSoulstoneDeadAlly());
        r.Register(new WarlockCreateSoulstone());
        r.Register(new WarlockSoulstoneGlyph());
    }
}
