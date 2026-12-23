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
#include "combat/ThreatManager.h"
#include "entities/player/PlayerRegistry.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosCombatThreatSwitch.cpp
 * @brief The scenario of the creature's threat list re-sorting when threat changes (917): the pick of a creature that
 * holds two units on its list, the one it holds and the one that gains threat past the margin the pick reads.
 *
 * The rule is no paladin's: it is every creature's, and the scenario stages a paladin only because his base stages a
 * friend, a group and a Camel (ScenariosResistanceBuffs.cpp does the same). It casts no spell and calls no
 * Paladin:: leaf.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /**
         * S917 `combat-threat-switch`: a level 85 human paladin with no talents, a friend (a mage of level 85 in his
         * group, four yards to his side) and two Camels ahead of him on his line: the first two yards from him (both
         * units within its melee reach), the second twelve yards from him (both beyond it). Each Camel is made to
         * attack the friend by call (UnitCombat::Attack, which sets where its combat began: a creature's pick keeps
         * only the units within the threat radius of that point, Creature::IsOutOfThreatArea, and a Camel that never
         * attacked holds the origin, far from the stage), the friend's threat put on it first (1,000) and the
         * paladin's second, by call (UnitCombat::AddThreat, no school and no spell: the number written is the number
         * held). The Camel picks its victim as it does when it swings (ThreatManager::getHostileTarget, the list
         * sorted first when it is marked for it) after each of five changes, and the five picks of each Camel are the
         * line. The rule of the pick (`ThreatContainer::selectNextVictim`, ThreatManager.cpp): a unit on the list
         * takes the victim only over 110% of the victim's threat when the Camel is within melee reach of it (`:595`)
         * and over 130% of it at any range (`:594`); at or under 110% (`:587`) the victim stays. The pick walks the
         * list from its front, so it reads the unit of most threat first only when the list is in order of threat;
         * the list is put in order by `ThreatContainer::update` (`:498`) when it is dirty, and a threat change marks
         * it dirty when it is a rise of a unit that is not the victim or a fall of the victim
         * (`ThreatManager::processThreatEvent`, `:892-896`), reading the float the change event carries
         * (`combat/UnitEvents.h`).
         *
         * Five changes, one pick after each, the threats in points and the percent of the victim's the challenger
         * holds in brackets (the victim is the unit the Camel picked last):
         *  - near (the first Camel, the 110% rule): the friend 1,000, a pick: the friend, alone; the paladin 1,050
         *    (105%): the friend stays; the paladin 1,150 (115%): the paladin; the friend 1,260 (109.6% of his): the
         *    paladin stays; the friend 1,270 (110.4%): the friend;
         *  - far (the second Camel, the 130% rule): the friend 1,000, a pick: the friend; the paladin 1,250 (125%, over
         *    110% and beyond reach): the friend stays; the paladin 1,350 (135%): the paladin; the friend 1,750 (129.6%
         *    of his): the paladin stays; the friend 1,760 (130.4%): the friend.
         * The pick is each time the list's own after the threat is added, the margins five points from the edge
         * (1.1f and 1.3f of the victim's threat in float), and no roll, no cast and no tick decides any.
         *
         * `threatSwitch`: `near=<five picks>,far=<five picks>` (one line), each pick `f` for the friend, `p` for the
         * paladin and `-` for none, joined by `/`. OK at `near=f/f/p/p/f,far=f/f/p/p/f`: the list is in order of
         * threat at each pick, so the unit over the margin takes the Camel and the unit under it does not. At the W4
         * head without the fix the list keeps its join order (the change event writes its float and then zeroes it,
         * so the container is never marked for sorting), the friend joined first and the pick finds him at the front
         * each time: `near=f/f/f/f/f,far=f/f/f/f/f` (BUG). INVALID when the friend was not staged, a Camel's attack
         * at the friend was refused or did not set its combat anchor, a Camel held threat before the staging, the
         * units are not within its melee reach (near) or are within it (far), a unit is out of its threat area, a
         * threat was not the number written, or a pick named neither unit; the first pick of each Camel must be the
         * friend (the notes give each pick's list in its order, the Camel's threat victim, and the staging's reads).
         */
        class CombatThreatSwitch : public PaladinProofScenario
        {
        public:
            CombatThreatSwitch() : PaladinProofScenario("combat-threat-switch", 917, "threatSwitch") {}

        protected:
            /// The first Camel stands two yards from him: with his friend four yards to his side, both within its
            /// melee reach (never under five yards), whatever its combat reach.
            float TargetDistance() const override { return kNearYards; }

            /// The second Camel, beyond the melee reach of both.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { kFarYards - kNearYards, 0.0f } };
            }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_MAGE, kPlayerLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("his friend ") + (m_friend ? "staged" : "NOT staged"));
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return PaladinPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                reads["staged"] = p && mate && camel && second && camel != second ? 1 : 0;
                if (!reads["staged"])
                {
                    return;
                }
                reads["gapNear"] = int64(std::lround(camel->Where().DistanceTo(p->Where())));
                reads["gapFar"] = int64(std::lround(second->Where().DistanceTo(p->Where())));
                StageAndPick("near", kNear, *camel, *p, *mate, reads);
                StageAndPick("far", kFar, *second, *p, *mate, reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + std::to_string(st.steps.size()) + " steps came of " +
                           std::to_string(kSteps) + ")";
                }
                if (Kept(st, kStep, "staged") != 1)
                {
                    return "INVALID(his friend or a Camel was not staged, or the two Camels are one)";
                }
                for (char const* half : { "near", "far" })
                {
                    std::string const name = half;
                    if (Kept(st, kStep, (name + "Clean").c_str()) != 1)
                    {
                        return "INVALID(the " + name + " Camel held threat before the staging)";
                    }
                    if (Kept(st, kStep, (name + "Attack").c_str()) != 1 ||
                        Kept(st, kStep, (name + "Anchored").c_str()) != 1)
                    {
                        return "INVALID(the " + name + " Camel's attack at the friend was refused or did not set its "
                               "combat anchor, which its pick needs to find any unit)";
                    }
                    bool const isNear = name == "near";
                    if (Kept(st, kStep, (name + "ReachPaladin").c_str()) != (isNear ? 1 : 0) ||
                        Kept(st, kStep, (name + "ReachFriend").c_str()) != (isNear ? 1 : 0))
                    {
                        return "INVALID(the " + name + " Camel is " + (isNear ? "not " : "") + "within melee reach of "
                               "the paladin and of the friend, as the rule it judges needs: the notes give each)";
                    }
                    if (Kept(st, kStep, (name + "InArea").c_str()) != 1)
                    {
                        return "INVALID(a unit is out of the " + name + " Camel's threat area, so its pick would "
                               "find none: the notes give the tests)";
                    }
                    if (Kept(st, kStep, (name + "Exact").c_str()) != 1)
                    {
                        return "INVALID(a threat held on the " + name + " Camel is not the number written: the notes "
                               "give each list)";
                    }
                    if (Kept(st, kStep, (name + std::to_string(0)).c_str()) != kPickedFriend)
                    {
                        return "INVALID(the " + name + " Camel's first pick, the friend alone on its list, was not "
                               "the friend: the notes give its list and its victim)";
                    }
                    for (size_t i = 0; i < kPicks; ++i)
                    {
                        if (Kept(st, kStep, (name + std::to_string(i)).c_str()) == kPickedNone)
                        {
                            return "INVALID(the " + name + " Camel's pick " + std::to_string(i + 1) + " named neither "
                                   "unit: the notes give its list and its victim)";
                        }
                    }
                }
                std::string const nearPicks = Picks(st, "near");
                std::string const farPicks = Picks(st, "far");
                std::string const value = "near=" + nearPicks + ",far=" + farPicks;
                bool const ok = nearPicks == kWanted && farPicks == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Camel's threat list is in order of threat at each pick: a unit with more than 110% of "
                       "its victim's threat takes a Camel within melee reach of it, one with more than 130% takes "
                       "any Camel, and one with less does not; the Camels that held the friend and the paladin "
                       "picked " + nearPicks + " (the first, " + std::to_string(Kept(st, kStep, "gapNear")) +
                       " yards from the paladin) and " + farPicks + " (the second, " +
                       std::to_string(Kept(st, kStep, "gapFar")) + " yards from him))";
            }

        private:
            /// One change of a list: the unit whose threat rises (the paladin or the friend) and the threat it holds
            /// after, in points.
            struct Climb
            {
                bool paladin;
                float to;
            };

            static constexpr uint32 kPlayerLevel = 85;
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kStep = 0;
            static constexpr uint32 kStepMs = 1000;
            static constexpr size_t kPicks = 5;
            /// The yards from the paladin of the first Camel and of the second.
            static constexpr float kNearYards = 2.0f;
            static constexpr float kFarYards = 12.0f;
            /// The yards the Camel's combat anchor may stand from the Camel after its attack began (it is its place).
            static constexpr float kAnchorYards = 1.0f;
            /// What a pick reads as: no one, the friend, the paladin.
            static constexpr int64 kPickedNone = 0;
            static constexpr int64 kPickedFriend = 1;
            static constexpr int64 kPickedPaladin = 2;

            /// The five changes of the first Camel's list (the 110% rule) and of the second's (the 130% rule): the
            /// friend joins first with 1,000, then the paladin 1,050 and 1,150, then the friend 1,260 and 1,270; the
            /// second Camel's margins are 1,250 and 1,350 for the paladin and 1,750 and 1,760 for the friend.
            static constexpr Climb kNear[kPicks] = { { false, 1000.0f }, { true, 1050.0f }, { true, 1150.0f },
                                                    { false, 1260.0f }, { false, 1270.0f } };
            static constexpr Climb kFar[kPicks] = { { false, 1000.0f }, { true, 1250.0f }, { true, 1350.0f },
                                                   { false, 1750.0f }, { false, 1760.0f } };

            /// The picks the line wants of each Camel, joined by `/`.
            static constexpr char const* kWanted = "f/f/p/p/f";

            ObjectGuid m_friend;

            /// One Camel's staging and its five picks, kept in `reads` under `half` (`near` or `far`): the Camel
            /// attacks the friend (its combat anchor), the reads of the staging (a list that was empty, the anchor
            /// set, both units within its threat area, each within its melee reach or not), then each change made by
            /// call and the pick after it, each pick noted with the list in its order and the Camel's threat victim.
            void StageAndPick(char const* half, Climb const (&moves)[kPicks], Creature& camel, Player& p, Player& mate,
                     std::map<std::string, int64>& reads)
            {
                std::string const name = half;
                reads[name + "Clean"] = camel.Combat().GetThreatManager().isThreatListEmpty() ? 1 : 0;
                reads[name + "Attack"] = camel.Combat().Attack(&mate, false) ? 1 : 0;
                reads[name + "Anchored"] = camel.Where().WithinDist(camel.CombatAnchor(), kAnchorYards) ? 1 : 0;
                p.Combat().SetInCombatWith(&camel);
                mate.Combat().SetInCombatWith(&camel);
                camel.Combat().SetInCombatWith(&p);
                camel.Combat().SetInCombatWith(&mate);
                reads[name + "ReachPaladin"] = InMeleeReach(camel, p) ? 1 : 0;
                reads[name + "ReachFriend"] = InMeleeReach(camel, mate) ? 1 : 0;
                reads[name + "InArea"] = !camel.IsOutOfThreatArea(&p) && !camel.IsOutOfThreatArea(&mate) ? 1 : 0;
                m_rec.Note("the " + name + " Camel, " + std::to_string(reads[name == "near" ? "gapNear" : "gapFar"]) +
                           " yards from the paladin: its list was " + (reads[name + "Clean"] ? "empty" : "NOT empty") +
                           ", it attacks the friend (" + (reads[name + "Attack"] ? "yes" : "NO") + ", anchored " +
                           (reads[name + "Anchored"] ? "yes" : "NO") + "); within its melee reach: the paladin " +
                           (reads[name + "ReachPaladin"] ? "yes" : "no") + ", the friend " +
                           (reads[name + "ReachFriend"] ? "yes" : "no") + "; both in its threat area: " +
                           (reads[name + "InArea"] ? "yes" : "NO"));
                reads[name + "Exact"] = 1;
                for (size_t i = 0; i < kPicks; ++i)
                {
                    Player& rising = moves[i].paladin ? p : mate;
                    float const before = camel.Combat().GetThreatManager().getThreat(&rising);
                    camel.Combat().AddThreat(&rising, moves[i].to - before);
                    float const held = camel.Combat().GetThreatManager().getThreat(&rising);
                    if (held != moves[i].to)
                    {
                        reads[name + "Exact"] = 0;
                    }
                    int64 const picked = Pick(camel, p, mate);
                    reads[name + std::to_string(i)] = picked;
                    m_rec.Note("the " + name + " Camel, change " + std::to_string(i + 1) + ": the " +
                               (moves[i].paladin ? "paladin" : "friend") + " to " +
                               std::to_string(int64(std::lround(held))) + " of the " +
                               std::to_string(int64(std::lround(moves[i].to))) + " written; its pick: " +
                               PickName(picked) + "; " + AtThePick(camel, p, mate));
                }
            }

            /// The unit the Camel's threat picks as its victim: the friend, the paladin or none (the list sorted
            /// first when a change marked it, as the Camel's swing does).
            static int64 Pick(Creature& camel, Player& p, Player& mate)
            {
                Unit* picked = camel.Combat().GetThreatManager().getHostileTarget();
                return picked == &mate ? kPickedFriend : (picked == &p ? kPickedPaladin : kPickedNone);
            }

            static char const* PickName(int64 picked)
            {
                return picked == kPickedFriend ? "the friend" : (picked == kPickedPaladin ? "the paladin" : "no one");
            }

            /// The one-letter name of a pick in the line.
            static char PickLetter(int64 picked)
            {
                return picked == kPickedFriend ? 'f' : (picked == kPickedPaladin ? 'p' : '-');
            }

            /// The five picks `half` kept, one letter each, joined by `/`.
            static std::string Picks(St const& st, char const* half)
            {
                std::string text;
                for (size_t i = 0; i < kPicks; ++i)
                {
                    text += std::string(i ? "/" : "") +
                            PickLetter(Kept(st, kStep, (std::string(half) + std::to_string(i)).c_str()));
                }
                return text;
            }

            /// The Camel's threat victim and its list in its order with each threat, for the notes.
            static std::string AtThePick(Creature& camel, Player& p, Player& mate)
            {
                auto who = [&p, &mate](Unit const* unit) -> char const*
                {
                    return unit == &p ? "paladin" : (unit == &mate ? "friend" : (unit ? "someone else" : "no one"));
                };
                HostileReference* victim = camel.Combat().GetThreatManager().getCurrentVictim();
                std::string text = std::string("its threat victim ") + who(victim ? victim->getTarget() : NULL) +
                                   ", its list [";
                bool first = true;
                for (HostileReference* ref : camel.Combat().GetThreatManager().getThreatList())
                {
                    text += std::string(first ? "" : ", ") + who(ref->getTarget()) + " " +
                            std::to_string(int64(std::lround(ref->getThreat())));
                    first = false;
                }
                return text + "]";
            }
        };
    }

    void RegisterCombatThreatSwitchScenarios(Runner& r)
    {
        r.Register(new CombatThreatSwitch());
    }
}
