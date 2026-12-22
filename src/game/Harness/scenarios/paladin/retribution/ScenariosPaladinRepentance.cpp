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

#include "scenarios/paladin/PaladinScenarioHelpers.h"
#include "data/GameConfig.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinRepentance.cpp
 * @brief The scenario of Repentance (2091): the stun a damage tick of Censure or of a disease leaves on and any other
 * hit ends, its 6 seconds on a player, and the creature that turns from a player held by it.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2091 casts or puts on units beyond the base prints (the seals, the auras
        /// and what they trigger, Censure among them): Repentance (20066) and the disease put on the humanoid foe,
        /// Creeping Mold (6278), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& RepentancePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20066: 26 fields, fnv 67da24d9
{ 20066, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6278: 26 fields, fnv d1add945
{ 6278, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 5000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2091 `paladin-repentance`: a level 85 human paladin with no talents, taught Repentance (20066, a tier 4
         * talent whose one spell the stage teaches), a two-hander in his hands, a friend (a mage of level 85 in his
         * group), a hostile player (a mage of level 85, his enemy by free-for-all PvP while Repentance is cast at him),
         * the Camel three yards ahead and the humanoid foe (Sand Pygmy 45190, a level 85 creature of the humanoid type
         * with no script, whose AI the harness silences, so that the two spells its template lists, Shockwave 86699 and
         * Whirlwind 86695, are never cast: kHumanoidFoeEntry) two yards from him. The foe takes the
         * paladin as its victim at the first step (a creature held with no victim evades what lands next). Six steps,
         * each acting at its start with his mana full and Repentance ready, the rolls of every cast and swing made a
         * plain hit (ArmSealRolls), and the time to the next step in brackets:
         *  - 0 (1.5 s): Repentance at the foe: the holder's whole duration, 60 s;
         *  - 1 (3.6 s): Censure (31803) put on the foe by call with him as its caster; its first tick, 3 s after, falls
         *    in the wait;
         *  - 2 (5.6 s): whether Repentance stands after that tick (it is cast again where it does not, so that the
         *    steps after stand on their own); Censure taken off and a disease, Creeping Mold (6278), put on the foe by
         *    call; its first tick, 5 s after, falls in the wait;
         *  - 3 (1.5 s): whether Repentance stands after that tick (cast again where it does not), the disease taken
         *    off, then one white swing of his main hand at the foe, forced to a plain hit: whether Repentance stands
         *    after it;
         *  - 4 (1.5 s): Repentance at the hostile player: the holder's whole duration, which a player's 6 s limit
         *    cuts from 60 s;
         *  - 5 (1.5 s): the Camel attacks the friend (Unit::Attack: he is its victim, and it sets where its combat
         *    began: a creature's pick keeps only the units within the threat radius of that point,
         *    Creature::IsOutOfThreatArea, and a Camel that never attacked holds the origin, 3100 yards from the
         *    stage, so every unit of its list is out of its area and the pick finds none), holds his threat (200) and
         *    picks its victim as it does when it swings (ThreatManager::getHostileTarget): the friend, alone on its
         *    list; then the threat of the paladin (100) joins his and it picks again: the friend, its victim, whom a
         *    pick keeps over a unit of less threat; Repentance put on the friend by call with the paladin as its
         *    caster; the pick again. The friend joins the list first and holds the most threat, so the pick reads
         *    the same list sorted or not (the threat-change event of this tree carries its float in a union its
         *    constructor then zeroes, so a threat added never marks the list for sorting and the list stays in the
         *    order its units joined it).
         *
         * `repentance`: `pve=<ms>,censure=<kept or woke>,disease=<kept or woke>,hit=<woke or kept>,pvp=<ms>,
         * turn=<paladin, friend or none>` (one line). OK at `pve=60000,censure=kept,disease=kept,hit=woke,pvp=6000,
         * turn=paladin`: the stun lasts 60 s on a creature and 6 s on a player, a tick of Censure and of a disease
         * leave it on, a white swing ends it, and a creature turns from the friend it holds to the paladin. At the
         * W3 master (world 22.16.048) the first damage of any kind spends its one charge, the ticks included, and the
         * creature's pick keeps the friend (its aura carries no damage interrupt flag the pick reads):
         * `pve=60000,censure=woke,disease=woke,hit=woke,pvp=6000,turn=friend` (BUG). INVALID when the foe is not the
         * humanoid foe of the paladin, a cast was refused, a tick or the swing dealt nothing, the hostile player or the
         * friend was not staged, the Camel's combat anchor was not set, or its pick was not the friend before
         * Repentance (the notes give the friend's verdicts and tests at each pick).
         */
        class PaladinRepentance : public PaladinSealScenario
        {
        public:
            PaladinRepentance() : PaladinSealScenario("paladin-repentance", 2091, "repentance") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kRepentance }; }

            /// The humanoid foe: an extra target two yards from him, at his front.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { -1.0f, 1.0f } };
            }

            std::pair<uint32, uint32> ExtraTarget(size_t /*camel*/) const override
            {
                return std::make_pair(kHumanoidFoeEntry, uint32(85));
            }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                HoldWeaponDamage(p);
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_MAGE, kPlayerLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_helper = ObjectGuid();
                float const x = P0.x + kHelperAhead;
                float const y = P0.y - kHelperSide;
                if (Player* other = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                {
                    other->SetLevel(kPlayerLevel);
                    other->InitStatsForLevel(true);
                    m_helper = other->GetObjectGuid();
                }
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped") + "; his friend " +
                           (m_friend ? "staged" : "NOT staged") + "; the player he is hostile to " +
                           (m_helper ? "staged" : "NOT staged"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return RepentancePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* helper = m_helper ? sPlayerRegistry.Find(m_helper) : NULL;
                if (atRead)
                {
                    if (k == kSteps - 1)
                    {
                        if (p)
                        {
                            p->SetFFAPvP(false);
                            GroupBreak(*p);
                        }
                        if (helper)
                        {
                            helper->SetFFAPvP(false);
                        }
                    }
                    return;
                }
                Creature* foe = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !camel || !foe)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kCastStep:
                        reads["foe"] = HumanoidFoe(*p, *foe) ? 1 : 0;
                        NoArmor(*foe);
                        foe->RemoveAurasDueToSpell(kRepentance);
                        foe->Attack(p, false);
                        CastRepentance(k, *p, *foe);
                        reads["held"] = Holds(foe, kRepentance);
                        reads["ms"] = int64(HolderDuration(foe, kRepentance));
                        m_rec.Note("Repentance at the foe: " + HolderOf(foe, kRepentance));
                        break;
                    case kCensureStep:
                        reads["heldBefore"] = Holds(foe, kRepentance);
                        PutAura(foe, kCensure, p);
                        reads["onFoe"] = Holds(foe, kCensure);
                        ArmSealRolls(*p);
                        m_rec.Note(std::string("Censure put on the foe: ") + (reads["onFoe"] ? "held" : "NOT held"));
                        break;
                    case kDiseaseStep:
                        reads["after"] = Holds(foe, kRepentance);
                        StandAgain(k, *p, *foe, reads);
                        foe->RemoveAurasDueToSpell(kCensure);
                        PutAura(foe, kDisease, p);
                        reads["onFoe"] = Holds(foe, kDisease);
                        ArmSealRolls(*p);
                        m_rec.Note(std::string("the disease put on the foe: ") +
                                   (reads["onFoe"] ? "held" : "NOT held") + "; Repentance after Censure's tick " +
                                   (reads["after"] ? "stands" : "is gone"));
                        break;
                    case kHitStep:
                    {
                        reads["after"] = Holds(foe, kRepentance);
                        StandAgain(k, *p, *foe, reads);
                        foe->RemoveAurasDueToSpell(kDisease);
                        NoArmor(*foe);
                        p->SetInFront(foe);
                        reads["heldBefore"] = Holds(foe, kRepentance);
                        ArmSealRolls(*p);
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                        SwingRead const swing = StrikeRead(*p, foe);
                        reads["swing"] = swing.damage;
                        reads["answered"] = swing.answered ? 1 : 0;
                        reads["afterHit"] = Holds(foe, kRepentance);
                        DropForced();
                        m_rec.Note(std::string("Repentance after the disease's tick ") +
                                   (reads["after"] ? "stands" : "is gone") + "; the swing took " +
                                   std::to_string(swing.damage) + " health off the foe, Repentance " +
                                   (reads["afterHit"] ? "stands" : "is gone") + " after it");
                        break;
                    }
                    case kPlayerStep:
                        if (helper)
                        {
                            p->SetFFAPvP(true);
                            helper->SetFFAPvP(true);
                            reads["hostile"] = p->IsHostileTo(helper) ? 1 : 0;
                            helper->RemoveAurasDueToSpell(kRepentance);
                            CastRepentance(k, *p, *helper);
                            reads["held"] = Holds(helper, kRepentance);
                            reads["ms"] = int64(HolderDuration(helper, kRepentance));
                            m_rec.Note("Repentance at the hostile player: " + HolderOf(helper, kRepentance));
                            helper->RemoveAurasDueToSpell(kRepentance);
                            p->SetFFAPvP(false);
                            helper->SetFFAPvP(false);
                        }
                        break;
                    case kTurnStep:
                        if (mate)
                        {
                            // the Camel attacks the friend: he is its victim, and the pick reads each unit's distance
                            // from where its combat began, which only an attack sets (Unit::Attack, AnchorCombat):
                            // until then it is the origin
                            reads["attack"] = camel->Attack(mate, false) ? 1 : 0;
                            reads["anchored"] = camel->Where().WithinDist(camel->CombatAnchor(), kAnchorYards) ? 1 : 0;
                            HoldInCombat(*mate, *camel);
                            camel->AddThreat(mate, kExtraThreat);
                            reads["first"] = Pick(*camel, *p, *mate);
                            m_rec.Note(std::string("the Camel's pick, the friend alone on its list: ") +
                                       PickName(reads["first"]) + "; " + AtThePick(*camel, *p, *mate));
                            HoldInCombat(*p, *camel);
                            reads["before"] = Pick(*camel, *p, *mate);
                            m_rec.Note(std::string("the paladin's threat beside his: ") + PickName(reads["before"]) +
                                       "; " + AtThePick(*camel, *p, *mate));
                            PutAura(mate, kRepentance, p);
                            reads["heldFriend"] = Holds(mate, kRepentance);
                            reads["then"] = Pick(*camel, *p, *mate);
                            m_rec.Note(std::string("Repentance on the friend (") +
                                       (reads["heldFriend"] ? "held" : "NOT held") + "): " + PickName(reads["then"]) +
                                       "; " + AtThePick(*camel, *p, *mate));
                            mate->RemoveAurasDueToSpell(kRepentance);
                        }
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || !m_friend || !m_helper)
                {
                    return "INVALID(his two-hander, his friend or the hostile player was not staged; the notes name "
                           "which)";
                }
                if (Kept(st, kCastStep, "foe") != 1)
                {
                    return "INVALID(the extra target was not the humanoid foe of the paladin: a living creature of "
                           "level 85 and of the humanoid type that he is hostile to)";
                }
                if (CastFailedResult(kCastStep, kRepentance) != -1 || Kept(st, kCastStep, "held") != 1)
                {
                    return "INVALID(Repentance was refused at the foe or is not on it)";
                }
                if (Kept(st, kCensureStep, "heldBefore") != 1 || Kept(st, kCensureStep, "onFoe") != 1 ||
                    FirstTick(kCensureStep, kCensure) <= 0)
                {
                    return "INVALID(Censure was not put on the foe under Repentance, or its tick dealt nothing)";
                }
                if (Kept(st, kDiseaseStep, "onFoe") != 1 || FirstTick(kDiseaseStep, kDisease) <= 0)
                {
                    return "INVALID(the disease was not put on the foe, or its tick dealt nothing)";
                }
                if (Kept(st, kHitStep, "heldBefore") != 1 || Kept(st, kHitStep, "answered") != 1 ||
                    Kept(st, kHitStep, "swing") <= 0)
                {
                    return "INVALID(Repentance did not stand before the swing, or the swing was not a hit that took "
                           "health: the notes name which)";
                }
                if (CastFailedResult(kPlayerStep, kRepentance) != -1 || Kept(st, kPlayerStep, "hostile") != 1 ||
                    Kept(st, kPlayerStep, "held") != 1)
                {
                    return "INVALID(Repentance was refused at the hostile player, or he was not hostile to him)";
                }
                if (Kept(st, kTurnStep, "attack") != 1 || Kept(st, kTurnStep, "anchored") != 1)
                {
                    return "INVALID(the Camel's attack at the friend was refused or did not set its combat anchor, "
                           "which its pick needs to find any unit)";
                }
                if (Kept(st, kTurnStep, "first") != kPickedFriend || Kept(st, kTurnStep, "before") != kPickedFriend)
                {
                    return "INVALID(the Camel's pick was not the friend before Repentance, with him alone on its list "
                           "or with the paladin's threat beside his: the notes give the verdicts and tests of the pick "
                           "on him)";
                }
                if (Kept(st, kTurnStep, "heldFriend") != 1 || Kept(st, kTurnStep, "then") == kPickedNone)
                {
                    return "INVALID(Repentance was not put on the friend, or the Camel picked no one with him held: "
                           "the notes give the verdicts and tests of the pick on him)";
                }
                bool const censure = Kept(st, kDiseaseStep, "after") == 1;
                bool const disease = Kept(st, kHitStep, "after") == 1;
                bool const woke = Kept(st, kHitStep, "afterHit") == 0;
                std::string const value = "pve=" + std::to_string(Kept(st, kCastStep, "ms")) + ",censure=" +
                                          (censure ? "kept" : "woke") + ",disease=" + (disease ? "kept" : "woke") +
                                          ",hit=" + (woke ? "woke" : "kept") + ",pvp=" +
                                          std::to_string(Kept(st, kPlayerStep, "ms")) + ",turn=" +
                                          PickName(Kept(st, kTurnStep, "then"));
                bool const ok = value == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Repentance holds a creature for 60 s and a player for 6 s; a tick of Censure (" +
                       std::to_string(FirstTick(kCensureStep, kCensure)) + ") and of a disease (" +
                       std::to_string(FirstTick(kDiseaseStep, kDisease)) + ") leave it on, the white swing that took " +
                       std::to_string(Kept(st, kHitStep, "swing")) + " ends it; the Camel that held the friend " +
                       "and the paladin picks " + PickName(Kept(st, kTurnStep, "then")) + " once Repentance holds the "
                       "friend)";
            }

        private:
            static constexpr uint32 kRepentance = 20066;
            static constexpr uint32 kDisease = 6278;
            static constexpr uint32 kPlayerLevel = 85;
            static constexpr float kHelperAhead = 4.0f;
            static constexpr float kHelperSide = 4.0f;
            /// The threat the Camel holds of the paladin and the friend beside (100 each), and the friend's extra.
            static constexpr float kExtraThreat = 100.0f;
            /// The yards the Camel's combat anchor may stand from the Camel after its attack began (it is its place).
            static constexpr float kAnchorYards = 1.0f;
            static constexpr size_t kSteps = 6;
            /// The time from each step to the next: the cast; Censure's first tick (3 s) and a margin; the disease's
            /// (5 s) and a margin; then the swing, the player and the pick.
            static constexpr uint32 kStepMs[kSteps] = { 1500, 3600, 5600, 1500, 1500, 1500 };
            static constexpr uint32 kCastStep = 0;
            static constexpr uint32 kCensureStep = 1;
            static constexpr uint32 kDiseaseStep = 2;
            static constexpr uint32 kHitStep = 3;
            static constexpr uint32 kPlayerStep = 4;
            static constexpr uint32 kTurnStep = 5;
            /// What a pick reads as: the paladin, the friend, no one.
            static constexpr int64 kPickedNone = 0;
            static constexpr int64 kPickedFriend = 1;
            static constexpr int64 kPickedPaladin = 2;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "pve=60000,censure=kept,disease=kept,hit=woke,pvp=6000,turn=paladin";

            bool m_hands = false;
            ObjectGuid m_friend;
            ObjectGuid m_helper;

            /// Repentance cast at `at` as the cast handler makes it: his mana full, the spell's cooldowns off, the
            /// rolls of the cast a plain hit, and him turned to the target (a stun needs it in front).
            void CastRepentance(uint32 k, Player& p, Unit& at)
            {
                ReadyCast(p, kRepentance);
                ArmSealRolls(p);
                p.SetInFront(&at);
                CastAsHandler(&p, kRepentance, &at, uint8(k + 1));
                DropForced();
            }

            /// Repentance on the foe again where it is gone, noted in `reads` as `recast`: the steps after a break
            /// stand on their own.
            void StandAgain(uint32 k, Player& p, Creature& foe, std::map<std::string, int64>& reads)
            {
                reads["recast"] = 0;
                if (!Holds(&foe, kRepentance))
                {
                    foe.Attack(&p, false);
                    CastRepentance(k, p, foe);
                    reads["recast"] = Holds(&foe, kRepentance);
                }
            }

            /// The unit the Camel's threat picks as its victim: the friend, the paladin or none.
            static int64 Pick(Creature& camel, Player& p, Player& mate)
            {
                Unit* picked = camel.GetThreatManager().getHostileTarget();
                return picked == &mate ? kPickedFriend : (picked == &p ? kPickedPaladin : kPickedNone);
            }

            static char const* PickName(int64 picked)
            {
                return picked == kPickedFriend ? "friend" : (picked == kPickedPaladin ? "paladin" : "none");
            }

            /// What the Camel's pick reads of the friend, for the notes. The two verdicts it asks of him
            /// (Creature::IsSecondChoiceTarget, whose threat-area clause the pick leaves to the next verdict, and
            /// Creature::IsOutOfThreatArea), the tests the second runs in its order (his frame, that he is
            /// attackable, that the Camel can reach his place, that he is visible to it, then his distance from where
            /// its combat began against the larger of the threat radius and its aggro distance for him), then the
            /// Camel's attack victim, its victim on the threat list and the list in its order with each threat.
            static std::string AtThePick(Creature& camel, Player& p, Player& mate)
            {
                auto yes = [](bool on) -> char const* { return on ? "yes" : "no"; };
                auto who = [&p, &mate](Unit const* unit) -> char const*
                {
                    return unit == &p ? "paladin" : (unit == &mate ? "friend" : (unit ? "someone else" : "no one"));
                };
                float const radius =
                    std::max(sGameConfig.getConfig(CONFIG_FLOAT_THREAT_RADIUS), camel.GetAttackDistance(&mate));
                char gap[96];
                std::snprintf(gap, sizeof(gap), "%.2f yards from its anchor, held to %.2f",
                              mate.Where().DistanceTo(camel.CombatAnchor()), radius);
                std::string text = std::string("the friend: second choice ") +
                                   yes(camel.IsSecondChoiceTarget(&mate, false)) + ", out of its area " +
                                   yes(camel.IsOutOfThreatArea(&mate)) + " (same frame " +
                                   yes(mate.Where().ShareFrame(camel.Where())) + ", attackable " +
                                   yes(mate.IsTargetableForAttack()) + ", reachable " +
                                   yes(mate.isInAccessablePlaceFor(&camel)) + ", visible " +
                                   yes(mate.IsVisibleForOrDetect(&camel, &camel, false)) + ", " + gap +
                                   "); the Camel's attack victim " + who(camel.getVictim()) + ", its threat victim ";
                HostileReference* victim = camel.GetThreatManager().getCurrentVictim();
                text += std::string(who(victim ? victim->getTarget() : NULL)) + ", its list [";
                bool first = true;
                for (HostileReference* ref : camel.GetThreatManager().getThreatList())
                {
                    text += std::string(first ? "" : ", ") + who(ref->getTarget()) + " " +
                            std::to_string(int64(ref->getThreat()));
                    first = false;
                }
                return text + "]";
            }

            /// The first tick of `spell` in the windows of step `k`: 0 when none came or the tick read 0.
            int64 FirstTick(uint32 k, uint32 spell) const
            {
                std::vector<uint32> const ticks = TickAmounts(k, spell);
                return ticks.empty() ? 0 : int64(ticks[0]);
            }
        };
    }

    void RegisterPaladinRepentanceScenarios(Runner& r)
    {
        r.Register(new PaladinRepentance());
    }
}
