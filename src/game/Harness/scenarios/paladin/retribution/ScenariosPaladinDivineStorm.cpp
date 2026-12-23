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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Opcodes.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinDivineStorm.cpp
 * @brief The scenario of Divine Storm (2075): the Holy Power it gives only when it lands on 4 or more enemies, the heal
 * of 25 percent of its damage split among the 3 most injured members of his party, and as many Hand of Light hits as
 * enemies it damaged.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2075 casts, learns or puts on him beyond the base prints: Divine Storm
        /// (53385), the trigger of its heal (54171) and the heal (54172), Crusader Strike (35395) and Templar's
        /// Verdict (85256), which the tree teaches, the mastery Hand of Light (76672) and its hit (96172), the Mastery
        /// passive (86474), the ranks of RetPath (Crusade 31868 and its trigger 94686, Improved Judgement 87175,
        /// Guardian's Favor 20175, Rule of Law 87461) and the primary spells the Retribution tree teaches (Sheath of
        /// Light 53503, Two-Handed Weapon Specialization 20113, Judgements of the Bold 89901 and its mana 89906), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& DivineStormPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 53385: 72 fields, fnv cd0267ed
{ 53385, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 14 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
// 54171: 26 fields, fnv 11bb939b
{ 54171, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54172: 26 fields, fnv 48f02662
{ 54172, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86474: 26 fields, fnv d7de8265
{ 86474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31868: 72 fields, fnv dc3f4837
{ 31868, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff1.EffectSpellClassMask.Flags2", 532480 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", 300 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 94686 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 94686: 26 fields, fnv 14bec0ba
{ 94686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2147483648 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87175: 26 fields, fnv d89d18bb
{ 87175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20175: 49 fields, fnv 84097c7e
{ 20175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -120000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 4000 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87461: 26 fields, fnv fe60eb15
{ 87461, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff0.EffectSpellClassMask.Flags2", 540672 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2075 `paladin-divine-storm`: a level 85 human paladin who has learned the Retribution path (RetPath:
         * Crusade, Improved Judgement, Guardian's Favor, Rule of Law, five points a tier) and Divine Storm, so that the
         * tree names Retribution his primary one and teaches the mastery Hand of Light (76672); taught the Mastery
         * passive (86474: 8 points, 16.8 percent), a two-hander (3.6 s) in his hands, his main hand's damage held to
         * one value, and four Camels within 5 yards of him (the first three yards ahead, the others at its side and
         * behind it, each with its armor off in the act); his group holds three friends (priests of level 85, a Group
         * linked in memory) whom each act puts at 50, 75 and 90 percent of 200000 health, while he stands at his full
         * health. Four steps 2.5 s apart; each of the first three acts at its start: a pack of 1, 3 and 4 Camels made
         * (the others made unattackable, which the area fill takes no unit for; every one of the pack held in combat
         * with him), his Holy Power set to 0, every roll of the cast made a plain hit (ArmSealRolls: a hit, no block,
         * no crit, once for each Camel), Divine Storm made ready, his mana full and the cast made as the cast handler
         * makes it, at himself. Each cast is judged from the logs in its step's windows: its damage logs (one for each
         * Camel of the pack, each with its absorbed part, none here), the heal logs of 54172 he sent, and the damage
         * logs of Hand of Light's hit 96172:
         *  - the Holy Power he holds after the cast: 0 after the casts at 1 and 3 Camels, 1 after the one at 4;
         *  - the heals: each damaged Camel's hit sends 25 percent of its damage (53385's second effect) to the 3 most
         *    injured of his party (the friends at 50, 75 and 90 percent: he stands at 100 and is left out), each a
         *    third of it, whole, so a friend's heals of the cast total the sum over the Camels of ((damage x 25 / 100)
         *    / 3);
         *  - Hand of Light: as many hits of 96172 as Camels damaged (1, 3 and 4), counted (a damage log names no
         *    target, so the logs are not paired by Camel; the engine casts one for each damaged hit, PL10's row).
         *
         * `divineStorm`: `hp=<Holy Power after each cast>,heal=<each cast's heals>,pick=<who was healed in each
         * cast>,hol=<Hand of Light's hits in each cast>`; a heal token is `exact` when each of the three friends
         * received the wanted total and he received none, `none` when nobody was healed, else the first friend that
         * missed it as `<letter>=<heal>of<wanted>` (A at 50 percent, B at 75, C at 90); the picks name the units
         * healed, `P` for him, `x` for any other. OK at `hp=0/0/1,heal=exact/exact/exact,pick=ABC/ABC/ABC,
         * hol=1/3/4` (one line); at the W3 master (Divine Storm energizes on every cast and sends no heal, its
         * Hand of Light once for each damaged Camel as well) it reads `hp=1/1/1,heal=none/none/none,pick=-/-/-,
         * hol=1/3/4` (BUG). INVALID when the spellbook refuses a cast, a group or a Camel was not staged as the line
         * needs it, or a cast's damage logs are not as many as the Camels of its pack.
         */
        class PaladinDivineStorm : public PaladinSealScenario
        {
        public:
            PaladinDivineStorm() : PaladinSealScenario("paladin-divine-storm", 2075, "divineStorm") {}

        protected:
            /// The Mastery passive: his stage teaches it (Hand of Light is nothing without it). Divine Storm comes with
            /// its talent.
            std::vector<uint32> KitSpells() const override { return RetMasteryKit(); }

            /// The path's ranks, then Divine Storm (tier 2: ten points in the tree before it).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(RetPath(), { kDivineStorm }));
            }

            /// Divine Storm heals his party.
            bool Heals() const override { return true; }

            /// The three Camels after the first: the second and the third at the first one's two sides, the fourth
            /// behind it on his line; every one within 5 yards of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kCamelSide }, { 0.0f, -kCamelSide }, { kCamelBehind, 0.0f } };
            }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
                m_mates.clear();
                for (uint32 mate = 0; mate < kMates; ++mate)
                {
                    if (Player* friendPlayer = FriendCaster(CLASS_PRIEST, kFriendLevel))
                    {
                        m_mates.push_back(friendPlayer->GetObjectGuid());
                    }
                }
                m_rec.Note("friends in his group: " + U(uint32(m_mates.size())) + " of " + U(kMates));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return DivineStormPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // the last read: he and his friends leave the group again
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || !camel || k >= kCasts)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    camels.push_back(Get(guid));
                }
                uint32 const pack = kPackSizes[k];
                reads["pack"] = int64(CamelPack(*p, camels, pack, kReachYards));
                reads["members"] = int64(PartyMembers(*p));
                reads["held"] = int64(HoldWeaponDamage(*p));
                // his health full, each friend's at the percent of his own: the most injured are the friends
                p->SetHealth(p->GetMaxHealth());
                for (uint32 mate = 0; mate < m_mates.size() && mate < kMates; ++mate)
                {
                    if (Player* friendPlayer = sPlayerRegistry.Find(m_mates[mate]))
                    {
                        StageMaxHealth(*friendPlayer, kMateHealth);
                        friendPlayer->SetHealth(kMateHealth * kMatePercent[mate] / 100);
                    }
                }
                ReadyCast(*p, kDivineStorm);
                reads["before"] = int64(SetHolyPower(*p, 0));
                ArmSealRolls(*p);
                reads["cast"] = int64(CastAsHandler(p, kDivineStorm, p, uint8(k + 1)));
                DropForced();
                p->Combat().AttackStop();
                reads["after"] = int64(HolyPower(*p));
                m_rec.Note("step " + U(k + 1) + ": " + U(pack) + " Camels in the pack, " + U(uint32(reads["pack"])) +
                           " of them within " + U(uint32(kReachYards)) + " yards, " + U(uint32(reads["members"])) +
                           " in his group, Holy Power " + U(uint32(reads["before"])) + " before and " +
                           U(uint32(reads["after"])) + " after, the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || st.targets.size() < kCamels || m_mates.size() < kMates)
                {
                    return "INVALID(his two-hander did not hold, a Camel was not spawned or a friend was not staged; "
                           "the notes name which)";
                }
                for (uint32 k = 0; k < kCasts; ++k)
                {
                    if (Kept(st, k, "cast") == 0)
                    {
                        return "INVALID(the spellbook refused Divine Storm at step " + U(k + 1) + ")";
                    }
                    if (Kept(st, k, "pack") != int64(kPackSizes[k]) || Kept(st, k, "members") != int64(kMates + 1))
                    {
                        return "INVALID(the pack or the group of step " + U(k + 1) + " is not staged: " +
                               std::to_string(Kept(st, k, "pack")) + " Camels of " + U(kPackSizes[k]) +
                               " within reach, " + std::to_string(Kept(st, k, "members")) + " in his group)";
                    }
                }

                std::string holyPower;
                std::string heals;
                std::string picks;
                std::string hands;
                bool ok = true;
                std::string detail;
                for (uint32 k = 0; k < kCasts; ++k)
                {
                    // the cast's damage logs: as many as the Camels of its pack (a log names no target)
                    std::vector<HitLog> const hits = HitLogs(k, kDivineStorm);
                    if (hits.size() != kPackSizes[k])
                    {
                        return "INVALID(the cast of step " + U(k + 1) + " struck " + U(uint32(hits.size())) +
                               " Camels, not the pack's " + U(kPackSizes[k]) + ")";
                    }
                    // each hit sends 25 percent of what it dealt and lost to an absorb, each of the three a third
                    int64 wanted = 0;
                    int64 damage = 0;
                    for (HitLog const& hit : hits)
                    {
                        int64 const whole = int64(hit.damage) + int64(hit.absorb);
                        damage += whole;
                        wanted += (whole * kHealPercent / 100) / int64(kHealedMembers);
                    }
                    std::map<uint64, int64> const healed = Healed(st, k);
                    std::string const token = HealToken(st, healed, wanted);
                    std::string const who = Who(st, healed);
                    size_t const hand = HitLogs(k, kHandOfLightHit).size();
                    int64 const after = Kept(st, k, "after");

                    holyPower += (k ? "/" : "") + std::to_string(after);
                    heals += (k ? "/" : "") + token;
                    picks += (k ? "/" : "") + who;
                    hands += (k ? "/" : "") + U(uint32(hand));
                    ok = ok && after == int64(kGains[k]) && token == "exact" && who == "ABC" &&
                         hand == kPackSizes[k];
                    detail += "cast " + U(k + 1) + ": " + U(kPackSizes[k]) + " Camels, " + std::to_string(damage) +
                              " damage, each friend wanted " + std::to_string(wanted) + "; ";
                }
                std::string const value = "hp=" + holyPower + ",heal=" + heals + ",pick=" + picks + ",hol=" + hands;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Divine Storm gives a charge of Holy Power only on 4 or more enemies, and heals the 3 most "
                       "injured of his party for 25 percent of its damage, a third of each hit's share to each of "
                       "them; as many Hand of Light hits as Camels it damaged; " + detail + "the friends stood at 50, "
                       "75 and 90 percent of " + U(kMateHealth) + " health and he at his full health)";
            }

        private:
            /// The heal logs of 54172 he sent in step k's windows, summed for each unit healed by its raw guid: the
            /// heal with the part a heal absorb took, overheal included (the log holds the whole heal).
            std::map<uint64, int64> Healed(St const& st, uint32 k) const
            {
                std::map<uint64, int64> healed;
                uint64 const self = st.player.GetRawValue();
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellHealLog log;
                    if (packet.opcode != SMSG_SPELLHEALLOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellHealLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.caster != self || log.spell != kHeal)
                    {
                        continue;
                    }
                    healed[log.target] += int64(log.heal) + int64(log.absorb);
                }
                return healed;
            }

            /// What each friend of the group received against `wanted`: `exact` when each of the three has it and he
            /// has none, `none` when no unit was healed, else the first friend that missed it as `<letter>=<heal>of
            /// <wanted>`.
            std::string HealToken(St const& st, std::map<uint64, int64> const& healed, int64 wanted) const
            {
                int64 total = 0;
                for (std::map<uint64, int64>::const_iterator i = healed.begin(); i != healed.end(); ++i)
                {
                    total += i->second;
                }
                if (total == 0)
                {
                    return "none";
                }
                for (uint32 mate = 0; mate < kMates; ++mate)
                {
                    std::map<uint64, int64>::const_iterator got = healed.find(m_mates[mate].GetRawValue());
                    int64 const heal = got == healed.end() ? 0 : got->second;
                    if (heal != wanted)
                    {
                        return std::string(1, kLetters[mate]) + "=" + std::to_string(heal) + "of" +
                               std::to_string(wanted);
                    }
                }
                std::map<uint64, int64>::const_iterator self = healed.find(st.player.GetRawValue());
                return self == healed.end() || self->second == 0 ? "exact" : "P=" + std::to_string(self->second) +
                                                                                 "of0";
            }

            /// The units healed, as letters: A, B and C for the friends, P for him, x for any other; `-` for none.
            std::string Who(St const& st, std::map<uint64, int64> const& healed) const
            {
                std::string who;
                for (uint32 mate = 0; mate < kMates; ++mate)
                {
                    std::map<uint64, int64>::const_iterator got = healed.find(m_mates[mate].GetRawValue());
                    who += got != healed.end() && got->second > 0 ? std::string(1, kLetters[mate]) : std::string();
                }
                std::map<uint64, int64>::const_iterator self = healed.find(st.player.GetRawValue());
                who += self != healed.end() && self->second > 0 ? "P" : "";
                for (std::map<uint64, int64>::const_iterator i = healed.begin(); i != healed.end(); ++i)
                {
                    bool known = i->first == st.player.GetRawValue();
                    for (ObjectGuid const& mate : m_mates)
                    {
                        known = known || i->first == mate.GetRawValue();
                    }
                    who += !known && i->second > 0 ? "x" : "";
                }
                return who.empty() ? std::string("-") : who;
            }

            static constexpr uint32 kDivineStorm = 53385;
            static constexpr uint32 kHeal = 54172;
            static constexpr uint32 kHandOfLightHit = 96172;
            /// The percent of the damage Divine Storm heals (its second effect's value, in the text: "totaling 25% of
            /// the damage caused") and the members of his party it heals (the text: "up to 3 party or raid members").
            static constexpr int64 kHealPercent = 25;
            static constexpr uint32 kHealedMembers = 3;
            /// The area of Divine Storm's weapon effect, in yards (its third effect's radius index 14).
            static constexpr float kReachYards = 8.0f;
            /// The Camels' places: the second and third Camel's side from the first, the fourth's yards behind it.
            static constexpr float kCamelSide = 2.5f;
            static constexpr float kCamelBehind = 1.5f;
            static constexpr uint32 kCamels = 4;
            /// The friends: three priests of level 85, each at its percent of kMateHealth health; their letters.
            static constexpr uint32 kMates = 3;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kMateHealth = 200000;
            static constexpr uint32 kMatePercent[kMates] = { 50, 75, 90 };
            static constexpr char kLetters[kMates] = { 'A', 'B', 'C' };
            /// The casts: the Camels in each pack and the Holy Power each should give; one step more for the last read.
            static constexpr uint32 kCasts = 3;
            static constexpr uint32 kPackSizes[kCasts] = { 1, 3, 4 };
            static constexpr uint32 kGains[kCasts] = { 0, 0, 1 };
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kStepMs = 2500;

            bool m_hands = false;
            std::vector<ObjectGuid> m_mates;
        };
    }

    void RegisterPaladinDivineStormScenarios(Runner& r)
    {
        r.Register(new PaladinDivineStorm());
    }
}
