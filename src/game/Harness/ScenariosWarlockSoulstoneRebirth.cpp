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
#include "Creature.h"
#include "Group.h"
#include "Pet.h"
#include "Player.h"
#include "entities/player/pets/PlayerPetCache.h"
#include "spells/auras/SpellAuras.h"

#include <algorithm>
#include <cstdio>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockSoulstoneRebirth.cpp
 * @brief The warlock's Soulstone on a dead ally and Demonic Rebirth, orders 1353 and 1354. The file includes no class
 * header and calls no leaf of the class files, so it builds on master too: the 3,000 ms, the 300 thousandths, the cut of
 * -100, the 6,000 ms of a summon and the 10 s and 120 s of the two auras are typed below, each with its source. No
 * number either scenario judges follows a demon's damage multiplier (a request's health, a cast time and an aura's
 * amount are the warlock's), so Master Demonologist's mastery (86478) is taught by neither.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock whose first talent is Demonic Embrace (18697), which
         * names the Demonology tree as his primary one (so the tree teaches Master Demonologist, Demonic Knowledge and
         * Summon Felguard, as in 1340), with Precision (13843, put on him by call, so that no hit can miss) and the reads
         * of what a step's act kept. Each scenario's steps are waits whose acts are in ReadOwn. A death in either is the
         * Camel's blow, dealt by the plain damage call a blow makes (Unit::DealDamage), at a unit that is not the warlock,
         * so the scenario declares that something dies (Dies).
         */
        class WarlockSoulstoneRebirthScenario : public StagedWarlockScenario
        {
        public:
            WarlockSoulstoneRebirthScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDemonicEmbraceTalent = 10994; ///< Talent.dbc id of Demonic Embrace (spell 18697 at rank index 0), the first talent of the Demonology tree
            static constexpr uint32 kPrecision = 13843;            ///< +6% hit, put on a unit by call so that no hit can miss

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDemonicEmbraceTalent, 0 } };
            }

            bool Dies() const override { return true; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.HasAura(kPrecision) ? "held" : "not held"));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }

            /// The amount of `unit`'s aura of `spell` at effect `eff`; 0 when it holds none.
            static int64 AmountOf(Unit* unit, uint32 spell, SpellEffectIndex eff)
            {
                Aura const* aura = unit ? unit->GetAura(spell, eff) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }

            /// The charges of `unit`'s holder of `spell`; 0 when it holds none.
            static int64 ChargesOf(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// `amount` in thousandths of `whole`, to the nearest; -1 for no whole.
            static int64 Permille(int64 amount, int64 whole)
            {
                return whole > 0 ? (amount * 1000 + whole / 2) / whole : -1;
            }

            /// The Camel deals `victim` all its health as plain damage (Unit::DealDamage, no spell: the call the blow of a
            /// step makes after its absorb and resist), and the victim's death follows from it.
            static void CamelStrikes(Creature* camel, Unit* victim)
            {
                camel->DealDamage(victim, victim->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
            }

            /// The fingerprints of the ids `ids`, in the table's own order.
            static std::vector<SpellPrint> Pick(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> picked;
                for (SpellPrint const& print : AllPrints())
                {
                    if (std::find(ids.begin(), ids.end(), print.spell) != ids.end())
                    {
                        picked.push_back(print);
                    }
                }
                return picked;
            }

            /// The fingerprints of the staging set: Demonic Embrace, Master Demonologist, the Demonology passive and Summon
            /// Felguard, which his tree teaches, and Precision.
            static std::vector<SpellPrint> StagingPrints()
            {
                return Pick({ 18697, 77219, 84740, 30146, kPrecision });
            }

        private:
            /// The fingerprints this file's scenarios print, each as prints.py writes it from the client data (the demons'
            /// are the fixture's).
            static std::vector<SpellPrint> const& AllPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                    // 18697: 26 fields, fnv 0281c27e
                    { 18697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77219: 72 fields, fnv 92134683
                    { 77219, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBonusCoefficient", 1075000115 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBonusCoefficient", 1075000115 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 230 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 84740: 26 fields, fnv d34ef956
                    { 84740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 36 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30146: 26 fields, fnv 3fecf82e
                    { 30146, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17252 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 688: 26 fields, fnv 58613417
                    { 688, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 416 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 88447: 26 fields, fnv 985bcbc0
                    { 88447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 88448: 26 fields, fnv f1b5d25e
                    { 88448, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 89140: 26 fields, fnv 5a90d8ae
                    { 89140, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 20707: 49 fields, fnv e4d51258
                    { 20707, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 6203 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 6203: 26 fields, fnv ece5df3e
                    { 6203, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 95750: 26 fields, fnv fe0d5280
                    { 95750, { { "eff0.present", 1 }, { "eff0.Effect", 18 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 121 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                return prints;
            }
        };

        /**
         * S1353 `warlock-soulstone-dead-ally`: Soulstone Resurrection (20707, the one spell of the Soulstone item, learned
         * as a spell and cast with no item) cast by a level 85 human warlock at a friend, a level 85 mage 4 yards to his
         * side in his group, whom the Camel has struck dead. The cast takes 3,000 ms (the client's data; the time
         * SMSG_SPELL_START tells is read from the trace). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Camel deals the friend all his health as plain damage (Unit::DealDamage);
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
         * S1354 `warlock-demonic-rebirth`: Demonic Rebirth's second rank (88447, put on him by call as the passive aura of
         * its rank spell; its first effect is the 100 percent) for a level 85 human warlock whose Imp, made by his
         * Summon Imp (688, the spell's own effect: a triggered cast at himself), the Camel strikes dead. A summoned demon
         * that dies leaves a row of `character_pet` as it is unsummoned; the scenario takes it away again (Pet::DeleteFromDB,
         * the owner's cached rows with it) so that the run leaves none, and so that his next summon makes a new demon
         * instead of loading that one. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Summon Imp, triggered; the demon's created-by spell is read;
         *  2. at 1.5 s: the Camel deals the Imp all its health as plain damage; the row it left is deleted;
         *  3. at 2.7 s, 1.2 s after the death, Demonic Rebirth's buff (88448) and marker (89140) are read: whether he
         *     holds each, the buff's amount, charges and full duration, the marker's full duration;
         *  4. at 3.3 s: his Summon Imp as the client casts it (the cast handler's calls: CastAsHandler), his mana at its
         *     maximum first; right after the cast call whether he still holds the buff; the step lasts 6.6 s, which a
         *     cast of 6 s fits;
         *  5. at 9.9 s: the Imp that cast made is struck dead as the first was, and its row deleted;
         *  6. at 11.1 s: whether he holds the buff and the marker again.
         * The cast time is the one SMSG_SPELL_START tells in step 4.
         *
         * `rebirth`: `rebirth=made=<the created-by spell of the first Imp>,death=<1 when he held the buff>x<its
         * amount>/<its charges>/<its full duration in ms>ms,marker=<1 when he held 89140>/<its full duration in ms>ms,
         * summon=<the cast time SMSG_SPELL_START told in step 4>/<1 when he held the buff right after the cast
         * call>,again=<1 when he held the buff>/<1 when he held the marker after the second Imp died>`. OK at
         * `made=688,death=1x-100/1/10000ms,marker=1/120000ms,summon=0/0,again=0/1`: the Imp's death gives the buff 88448
         * with the rank's 100 percent cut (the first rank's own value is 50, the talent's own 50 and 100), one charge, 10
         * s, and the marker 89140, 120 s; his next Summon Imp is cut by the whole 6,000 ms (an instant cast: the base
         * cast time of 688 less 100 percent) and the cast took the buff's one charge; the second Imp's death, the
         * marker held, gives no buff. The master gives neither aura and casts the summon in 6,000 ms: `made=688,
         * death=0x0/0/0ms,marker=0/0ms,summon=6000/0,again=0/0` (BUG).
         */
        class WarlockDemonicRebirth : public WarlockSoulstoneRebirthScenario
        {
        public:
            WarlockDemonicRebirth() : WarlockSoulstoneRebirthScenario("warlock-demonic-rebirth", 1354, "rebirth") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSummonImp }; }

            void AfterStage(Player& p) override
            {
                WarlockSoulstoneRebirthScenario::AfterStage(p);
                PutAura(&p, kRebirthRank2);
                m_rec.Note("Demonic Rebirth rank 2 (" + U(kRebirthRank2) + ") put on him by call: " + (p.HasAura(kRebirthRank2) ? "held" : "not held"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStrikeAtMs - kSummonAtMs), Wait(kReadAtMs - kStrikeAtMs), Wait(kCastAtMs - kReadAtMs),
                         Wait(kSecondAtMs - kCastAtMs), Wait(kAgainAtMs - kSecondAtMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kSummonImp, kRebirthRank2, kRebirthBuff, kRebirthMarker });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_IMP);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kEnd)
                    {
                        EndSummonedDemon(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummon)
                {
                    Pet* imp = SummonDemon(*p, DEMON_IMP);
                    reads["made"] = imp ? int64(imp->GetUInt32Value(UNIT_CREATED_BY_SPELL)) : 0;
                    m_rec.Note(std::string("his Summon Imp, triggered: ") + (imp ? "an Imp made by spell " + U(uint32(reads["made"])) : std::string("no demon")));
                }
                else if (k == kStrike || k == kSecondStrike)
                {
                    StrikeHisDemon(p, camel);
                }
                else if (k == kRead || k == kEnd)
                {
                    ReadAuras(reads, p);
                }
                else if (k == kCast)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSummonImp, p, uint8(k + 1)));
                    reads["buffAfter"] = Holds(p, kRebirthBuff);
                    m_rec.Note("his Summon Imp: cast " + U(uint32(reads["cast"])) + "; he holds the buff right after the cast call: " +
                               std::to_string(reads["buffAfter"]));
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
                ran = ran && Kept(st, kSummon, "made") == int64(kSummonImp) && Kept(st, kCast, "cast") == int64(kSummonImp);
                CastPath const path = CastPathOf(kCast);
                int64 const buff = Kept(st, kRead, "buff");
                int64 const marker = Kept(st, kRead, "marker");
                uint32 const wantedCast = kSummonMs * (100 - kRank2Percent) / 100;
                std::string const value = "rebirth=made=" + std::to_string(Kept(st, kSummon, "made")) + ",death=" + std::to_string(buff) + "x" +
                                          std::to_string(Kept(st, kRead, "amount")) + "/" + std::to_string(Kept(st, kRead, "charges")) + "/" +
                                          std::to_string(Kept(st, kRead, "ms")) + "ms,marker=" + std::to_string(marker) + "/" +
                                          std::to_string(Kept(st, kRead, "markerMs")) + "ms,summon=" + U(path.castTime) + "/" +
                                          std::to_string(Kept(st, kCast, "buffAfter")) + ",again=" + std::to_string(Kept(st, kEnd, "buff")) + "/" +
                                          std::to_string(Kept(st, kEnd, "marker"));
                bool const ok = ran && buff == 1 && Kept(st, kRead, "amount") == -int64(kRank2Percent) && Kept(st, kRead, "charges") == 1 &&
                                Kept(st, kRead, "ms") == int64(kBuffMs) && marker == 1 && Kept(st, kRead, "markerMs") == int64(kMarkerMs) &&
                                path.start == kSummonImp && path.castTime == wantedCast && Kept(st, kCast, "buffAfter") == 0 && Kept(st, kEnd, "buff") == 0 &&
                                Kept(st, kEnd, "marker") == 1;
                std::string const detail =
                    "the death of his Imp gives him Demonic Rebirth's buff (" + U(kRebirthBuff) + ", the rank's " + U(kRank2Percent) + " percent cut of "
                    "a cast time, one charge, " + U(kBuffMs / 1000) + " s) and its marker (" + U(kRebirthMarker) + ", " + U(kMarkerMs / 1000) +
                    " s); his next Summon Imp (" + U(kSummonImp) + ", " + U(kSummonMs) + " ms) is cut to " + U(wantedCast) + " ms and uses the buff's one charge up "
                    "with the cast; the second Imp's death, with the marker held, gives no buff; the master gives neither aura and casts the summon in " +
                    U(kSummonMs) + " ms";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonImp = 688;               ///< Summon Imp: a summon pet effect, 6,000 ms (the client's data)
            static constexpr uint32 kRebirthRank2 = 88447;          ///< Demonic Rebirth, rank 2: a dummy aura, its first effect the 100 percent
            static constexpr uint32 kRebirthBuff = 88448;           ///< the buff: a casting-time modifier of the summons, one charge, 10 s
            static constexpr uint32 kRebirthMarker = 89140;         ///< the marker: 120 s
            static constexpr uint32 kSummonMs = 6000;               ///< 688's cast time, the client's data
            static constexpr uint32 kRank2Percent = 100;            ///< 88447's first effect, the client's data
            static constexpr uint32 kBuffMs = 10000;                ///< 88448's duration, the client's data
            static constexpr uint32 kMarkerMs = 120000;             ///< 89140's duration, the client's data
            static constexpr uint32 kSummonAtMs = 300;
            static constexpr uint32 kStrikeAtMs = 1500;
            static constexpr uint32 kReadAtMs = 2700;
            static constexpr uint32 kCastAtMs = 3300;
            static constexpr uint32 kSecondAtMs = 9900;
            static constexpr uint32 kAgainAtMs = 11100;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kSummon = 0;
            static constexpr uint32 kStrike = 1;
            static constexpr uint32 kRead = 2;
            static constexpr uint32 kCast = 3;
            static constexpr uint32 kSecondStrike = 4;
            static constexpr uint32 kEnd = 5;

            /// The Camel strikes his demon dead, as a death leaves it: the number of its pet row is read first, and the row
            /// the unsummon at its death saved (Pet::SavePetToDB at PET_SAVE_NOT_IN_SLOT) is deleted, with the owner's
            /// cached rows of it, as Pet::SavePetToDB's delete mode deletes it. Nothing for a warlock with no demon.
            void StrikeHisDemon(Player* p, Creature* camel)
            {
                Pet* demon = p->GetPet();
                if (!demon || !demon->GetCharmInfo())
                {
                    m_rec.Note("he has no demon; nothing is struck");
                    return;
                }
                uint32 const number = demon->GetCharmInfo()->GetPetNumber();
                CamelStrikes(camel, demon);
                if (number)
                {
                    Pet::DeleteFromDB(number);
                    p->GetPetCache().ErasePet(number);
                }
                m_rec.Note(std::string("the Camel deals his demon its health as plain damage: ") + (p->GetPet() ? "he still has a demon" : "he has no demon") +
                           "; the row it left is deleted");
            }

            /// What he holds of the two auras, kept under their names: the buff, its amount, charges and full duration, and
            /// the marker and its full duration.
            void ReadAuras(std::map<std::string, int64>& reads, Player* p)
            {
                reads["buff"] = Holds(p, kRebirthBuff);
                reads["amount"] = AmountOf(p, kRebirthBuff, EFFECT_INDEX_0);
                reads["charges"] = ChargesOf(p, kRebirthBuff);
                reads["ms"] = reads["buff"] ? int64(HolderDuration(p, kRebirthBuff)) : 0;
                reads["marker"] = Holds(p, kRebirthMarker);
                reads["markerMs"] = reads["marker"] ? int64(HolderDuration(p, kRebirthMarker)) : 0;
                m_rec.Note("he holds the buff " + std::to_string(reads["buff"]) + " (amount " + std::to_string(reads["amount"]) + ", " +
                           std::to_string(reads["charges"]) + " charge(s), " + std::to_string(reads["ms"]) + " ms) and the marker " +
                           std::to_string(reads["marker"]) + " (" + std::to_string(reads["markerMs"]) + " ms)");
            }
        };
    }

    void RegisterWarlockSoulstoneRebirthScenarios(Runner& r)
    {
        r.Register(new WarlockSoulstoneDeadAlly());
        r.Register(new WarlockDemonicRebirth());
    }
}
