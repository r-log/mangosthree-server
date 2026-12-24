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

#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinHolyFixture.cpp
 * @brief The scenario of the Holy fixture (2095): a guard for the helpers the Holy scenarios share. It fixes nothing:
 * it reads the same on a tree with the Holy fixes and on one without them, and reads BUG only when a helper is broken.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /**
         * S2095 `paladin-holy-fixture`: a level 85 human paladin with the Holy path (HolyPath) and the mastery passive
         * (HolyMasteryKit), his spell crit taken to none (NoCrit), three friends of his group 10 yards from him at 0,
         * 60 and 180 degrees of his facing, each at 50 percent of its health (InjuredFriend), and a stranger in no
         * group at 20 degrees (InjuredStranger). Four steps, each acting at its start with his mana full and the cast
         * made as the cast handler makes it (CastAsHandler):
         *  - 0: what the staging made is read: the spells he holds, the members of his group, the stranger's group,
         *    the angle of each friend off the way he faces;
         *  - 1: a Holy Shock at the first friend, his crit off;
         *  - 2: another, the next heal made a crit (NextHealCrits);
         *  - 3: another with the first friend taking 10 percent more healing (HealingTaken), and an absorb of 86273
         *    cast on the second friend, read back by ShieldOf and ShieldsOn.
         *
         * `holyFixture`: `spells=<yes|no>,party=<members>,stranger=<in|out>,angles=<a>/<b>/<c>,heal=<heals of the
         * first friend in step 1>/<2>/<3>,crit=<yes|no>/<yes|no>/<yes|no>,shield=<yes|no>,taken=<healing taken in
         * percent of the first friend in step 3>`. OK at `spells=yes,party=4,stranger=out,angles=0/60/180,
         * heal=1/1/1,crit=no/yes/no,shield=yes,taken=110`: the same on the base and on the head.
         */
        class PaladinHolyFixture : public PaladinHolyScenario
        {
        public:
            PaladinHolyFixture() : PaladinHolyScenario("paladin-holy-fixture", 2095, "holyFixture") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyPath()); }

            std::vector<uint32> KitSpells() const override { return HolyMasteryKit(); }

            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_mates.clear();
                m_stranger = ObjectGuid();
                for (float degrees : kAngles)
                {
                    if (Player* mate = InjuredFriend(CLASS_MAGE, kYards, degrees, kStagedPercent))
                    {
                        m_mates.push_back(mate->GetObjectGuid());
                    }
                }
                if (Player* stranger = InjuredStranger(CLASS_MAGE, kYards, kStrangerDegrees, kStagedPercent))
                {
                    m_stranger = stranger->GetObjectGuid();
                }
                m_rec.Note(U(uint32(m_mates.size())) + " of " + U(kMates) + " friends spawned, the stranger " +
                           (m_stranger ? "spawned" : "not spawned"));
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

            std::vector<SpellPrint> Prints() const override { return HolyPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || m_mates.size() != kMates)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* first = sPlayerRegistry.Find(m_mates[0]);
                if (!first)
                {
                    return;
                }
                DropForced();
                if (k == 0)
                {
                    ReadStaging(*p, reads);
                    return;
                }
                HealthTo(*first, kStagedPercent);
                if (k == 2)
                {
                    NextHealCrits(*p);
                }
                if (k == 3)
                {
                    reads["gain"] = HealingTaken(*first, 10) ? 1 : 0;
                    reads["taken"] = TakenPercent(*first);
                    ShieldOnSecond(*p, reads);
                }
                ReadyAgain(*p, kHolyShockSpell);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kHolyShockSpell, first, uint8(k + 1)));
                m_rec.Note("step " + U(k) + ": Holy Shock at his first friend: cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (m_mates.size() != kMates || !m_stranger)
                {
                    return "INVALID(the three friends or the stranger were not staged)";
                }
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kHolyShockSpell))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook)";
                    }
                }
                uint32 heals[kSteps] = {};
                bool crits[kSteps] = {};
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    HealSum const sum = HealsBy(k, st.player, m_mates[0], kHolyShockHealSpell);
                    heals[k] = sum.count;
                    crits[k] = sum.crit;
                }
                bool const spells = Kept(st, 0, "spells") == 1;
                int64 const party = Kept(st, 0, "party");
                bool const stranger = Kept(st, 0, "strangerIn") == 1;
                int64 const angles[kMates] = { Kept(st, 0, "angle0"), Kept(st, 0, "angle1"), Kept(st, 0, "angle2") };
                bool const shield = Kept(st, 3, "shield") == 1;
                int64 const taken = Kept(st, 3, "taken");

                std::string const value =
                    std::string("spells=") + Word(spells) + ",party=" + std::to_string(party) +
                    ",stranger=" + (stranger ? "in" : "out") +
                    ",angles=" + Slashed({ angles[0], angles[1], angles[2] }) +
                    ",heal=" + U(heals[1]) + "/" + U(heals[2]) + "/" + U(heals[3]) + ",crit=" + Word(crits[1]) + "/" +
                    Word(crits[2]) + "/" + Word(crits[3]) + ",shield=" + Word(shield) + ",taken=" +
                    std::to_string(taken);
                bool const ok = spells && party == 4 && !stranger && angles[0] == 0 && angles[1] == 60 &&
                                angles[2] == 180 && heals[1] == 1 && heals[2] == 1 && heals[3] == 1 && !crits[1] &&
                                crits[2] && !crits[3] && shield && taken == 110;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the helpers staged what they say: three friends in his group at 0, 60 and 180 degrees and a "
                       "stranger out of it, a Holy Shock heals once each time, crits only when the next heal is made "
                       "a crit, the healing taken helper makes 110 percent and the absorb of 86273 is held)";
            }

        private:
            static constexpr uint32 kMates = 3;
            static constexpr float kAngles[kMates] = { 0.0f, 60.0f, 180.0f };
            static constexpr float kStrangerDegrees = 20.0f;
            static constexpr float kYards = 10.0f;
            static constexpr float kStagedPercent = 50.0f;
            static constexpr int32 kShieldAmount = 1000;
            static constexpr uint32 kStepMs = 4000;
            static constexpr uint32 kSteps = 4;

            std::vector<ObjectGuid> m_mates;
            ObjectGuid m_stranger;

            /// The angle of `unit` off the way `p` faces, in whole degrees from 0 to 359 (90 to his left).
            static int64 AngleOf(Player const& p, Player const& unit)
            {
                double degrees = double(p.Where().RelativeBearingTo(unit.Where())) * 180.0 / 3.14159265358979;
                int64 whole = int64(std::llround(degrees));
                whole = ((whole % 360) + 360) % 360;
                return whole;
            }

            /// What step 0 reads of the staging: the spells, the group and the angles.
            void ReadStaging(Player& p, std::map<std::string, int64>& reads)
            {
                reads["spells"] = p.HasSpell(kHolyShockSpell) && p.HasSpell(85102) && p.HasSpell(76669) ? 1 : 0;
                reads["party"] = int64(PartyMembers(p));
                Player* stranger = sPlayerRegistry.Find(m_stranger);
                reads["strangerIn"] = stranger && stranger->GetGroup() && stranger->GetGroup() == p.GetGroup() ? 1 : 0;
                reads["strangerFriendly"] = stranger && p.IsFriendlyTo(stranger) ? 1 : 0;
                for (uint32 i = 0; i < kMates; ++i)
                {
                    Player* mate = sPlayerRegistry.Find(m_mates[i]);
                    reads["angle" + U(i)] = mate ? AngleOf(p, *mate) : -1;
                    if (mate)
                    {
                        HealthTo(*mate, kStagedPercent);
                    }
                }
                m_rec.Note("step 0: he holds Holy Shock, Walk in the Light and the mastery: " +
                           std::string(Word(reads["spells"] == 1)) + "; " + std::to_string(reads["party"]) +
                           " members in his group");
            }

            /// The healing `unit` takes, in percent: the product of its healing-taken auras (aura 118).
            static int64 TakenPercent(Unit const& unit)
            {
                double percent = 100.0;
                UnitAuras::AuraList const& taken = unit.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_PCT);
                for (UnitAuras::AuraList::const_iterator i = taken.begin(); i != taken.end(); ++i)
                {
                    percent *= (100.0 + double((*i)->GetModifier()->m_amount)) / 100.0;
                }
                return int64(std::llround(percent));
            }

            /// The absorb 86273 of his on the second friend, put there by a triggered cast with its base points set,
            /// and read back: whether it is his, holds at least those points (the caster's healing power may add to
            /// them) and is the only one on the friend.
            void ShieldOnSecond(Player& p, std::map<std::string, int64>& reads)
            {
                Player* second = sPlayerRegistry.Find(m_mates[1]);
                if (!second)
                {
                    return;
                }
                int32 points = kShieldAmount;
                p.CastCustomSpell(second, kIlluminatedShieldSpell, &points, NULL, NULL, true);
                ShieldRead const read = ShieldOf(*second, p.GetObjectGuid());
                reads["shield"] = read.present && read.amount >= kShieldAmount && ShieldsOn(*second) == 1 ? 1 : 0;
                m_rec.Note("his absorb on the second friend: " + std::string(Word(read.present)) + ", " +
                           std::to_string(read.amount) + " points, " + std::to_string(read.msLeft) + " ms left");
            }
        };
    }

    void RegisterPaladinHolyFixtureScenarios(Runner& r)
    {
        r.Register(new PaladinHolyFixture());
    }
}
