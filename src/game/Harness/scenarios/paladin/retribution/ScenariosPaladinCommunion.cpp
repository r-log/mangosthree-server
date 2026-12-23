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
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinCommunion.cpp
 * @brief The scenario of the Retribution talent Communion (2069): the Replenishment a Judgement casts on his group, and
 * the damage percents the talent's own auras give him and his group.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2069 casts, learns or puts on him beyond the base prints: Judgement
        /// (20271) and the judgements it casts (Judgement of Truth 31804; 54158 for the seals that name none), the
        /// Retribution tree's primary spells and mastery (Templar's Verdict 85256, Sheath of Light 53503, Two-Handed
        /// Weapon Specialization 20113, Judgements of the Bold 89901 and the mana it gives 89906, Hand of Light 76672
        /// and its hit 96172), the ranks of RetPath (Crusade 31868 and its trigger 94686, Improved Judgement 87175,
        /// Guardian's Favor 20175, Rule of Law 87461) and Communion (31876) with the Replenishment it casts (57669), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& CommunionPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
// 31876: 72 fields, fnv 08b1de6e
{ 31876, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags2", 4096 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 57669: 26 fields, fnv b2f8c526
{ 57669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2069 `paladin-communion`: a level 85 human paladin who has learned the Retribution path (RetPath) and
         * Communion (31876, tier 2: ten points in the tree before it), taught Judgement (20271), Seal of Truth on him
         * (entered at step 0), a friend (a paladin of level 85 in his group, four yards to his side) and a Camel three
         * yards ahead. Four steps:
         *  - 0 (1.5 s): Retribution Aura entered (a triggered self-cast); the paladin case of
         *    SpellAuraHolder::HandleSpellSpecificBoosts casts the placeholder 63531 beside it, as beside every paladin
         *    aura, and both reach the friend through their area updates;
         *  - 1 (2.5 s): the friend's mana set to 1000 and his own to 5000 after the cast; Judgement at the Camel as the
         *    cast handler makes it (its rolls plain hits); right after the cast, in the same act, the holders of
         *    Replenishment (57669) on him and on the friend, the amount of Communion's own damage aura (effect 2 of
         *    31876: 2) on him and of his overflow aura 63531 on the friend under Retribution Aura (effect 1, to which
         *    Communion's effect 1 adds 3: a spell modifier of the second effect of the spells of its mask); the ticks
         *    of 57669 in the step's windows are read from the periodic log;
         *  - 2 (1.5 s): Retribution Aura taken off him (its 63531 with it) and the friend's copy of his 63531 taken
         *    off, then Devotion Aura entered: its own 63531 reaches the friend through its area update;
         *  - 3 (1 s): the friend's 63531 of his read under Devotion Aura (effect 1), a second reading of the 3 percent;
         *    the group is left.
         * Replenishment gives the unit one percent of its maximum mana for each ten seconds of its period, so a tick of
         * its 1000 ms is a thousandth of the maximum, rounded to the nearest mana (the text "Replenishes $s1% of
         * maximum mana per 10 sec"): the line reads each unit's maximum mana at the act and computes the wanted tick
         * from it as a local helper quoting the text.
         *
         * `communion`: `rep=<his holder of 57669>/<the friend's: yes or no>,tick=<exact when the ticks read in the
         * step are each the wanted tick of him or of the friend, and there are at least two; none for no tick; else the
         * amounts joined by +>,own=+<the amount of 31876's effect 2, none>,raid=+<the amount of the friend's 63531
         * effect 1 under Retribution Aura, none>,dev=+<the same under Devotion Aura, none>`. OK at
         * `rep=yes/yes,tick=exact,own=+2,raid=+3,dev=+3`: a Judgement casts Replenishment on him and on his group, his
         * own damage is 2 percent more, and the raid's 3 percent rides on 63531 under either aura. At the W3 master
         * nothing casts 57669, and the engine casts no 63531 beside Retribution Aura (a 3.3.5 rule in
         * HandleSpellSpecificBoosts), so a Retribution Aura paladin's Communion gives his group none of its 3 percent:
         * `rep=no/no,tick=none,own=+2,raid=none,dev=+3` (BUG). INVALID when the stage did not teach Communion, the
         * friend was not staged, Seal of Truth, Retribution Aura or Devotion Aura did not hold on him or did not reach
         * the friend, or the Judgement dealt no Judgement of Truth.
         */
        class PaladinCommunion : public PaladinSealScenario
        {
        public:
            PaladinCommunion() : PaladinSealScenario("paladin-communion", 2069, "communion") {}

        protected:
            /// Judgement: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kJudgement }; }

            /// The path's ranks, then Communion (tier 2: ten points in the tree before it).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(RetPath(), { kCommunion }));
            }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_PALADIN, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kAuraMs));
                steps.push_back(Wait(kJudgeMs));
                steps.push_back(Wait(kAuraMs));
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return CommunionPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act was made by its read: what is left armed is dropped
                    DropForced();
                    if (k == kLastStep && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["friend"] = mate ? 1 : 0;
                switch (k)
                {
                    case kRetributionStep:
                        reads["taught"] = p->HasSpell(kCommunion) ? 1 : 0;
                        reads["sealed"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                        reads["entered"] = EnterAura(*p, kRetributionAura).held ? 1 : 0;
                        break;
                    case kJudgementStep:
                        if (mate)
                        {
                            Judge(*p, *camel, *mate, k, reads);
                        }
                        break;
                    case kDevotionStep:
                        p->Auras().RemoveAurasDueToSpell(kRetributionAura);
                        if (mate)
                        {
                            mate->Auras().RemoveAurasDueToSpell(kOverflow);
                        }
                        reads["entered"] = EnterAura(*p, kDevotionAura).held ? 1 : 0;
                        break;
                    case kLastStep:
                        reads["devFriend"] = mate && mate->Auras().HasAura(kDevotionAura) ? 1 : 0;
                        reads["dev"] = mate ? AmountAt(mate->Auras().GetSpellAuraHolder(kOverflow, p->GetObjectGuid()),
                                                       EFFECT_INDEX_1)
                                            : -1;
                        break;
                    default:
                        break;
                }
                m_rec.Note("step " + U(k + 1) + ": the friend is " + (mate ? "staged" : "NOT staged") +
                           ", his Replenishment " + (p->Auras().HasAura(kReplenishment) ? "holds" : "is not held"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kRetributionStep, "friend") != 1 || Kept(st, kRetributionStep, "taught") != 1)
                {
                    return "INVALID(Communion (" + U(kCommunion) + ") was not learned or the friend was not staged)";
                }
                if (Kept(st, kRetributionStep, "entered") != 1 || Kept(st, kRetributionStep, "sealed") != 1 ||
                    Kept(st, kJudgementStep, "friendAura") != 1)
                {
                    return "INVALID(Retribution Aura or Seal of Truth did not hold, or the aura did not reach the "
                           "friend)";
                }
                if (Kept(st, kDevotionStep, "entered") != 1 || Kept(st, kLastStep, "devFriend") != 1)
                {
                    return "INVALID(Devotion Aura did not hold or did not reach the friend)";
                }
                if (HitAmounts(kJudgementStep, kTruthJudgement).empty())
                {
                    return "INVALID(the Judgement dealt no Judgement of Truth)";
                }

                bool const him = Kept(st, kJudgementStep, "rep.him") == 1;
                bool const mate = Kept(st, kJudgementStep, "rep.friend") == 1;

                // the ticks of Replenishment: each one the wanted tick of him or of the friend
                int64 const wantHim = ReplenishmentTick(Kept(st, kJudgementStep, "mana.him"));
                int64 const wantFriend = ReplenishmentTick(Kept(st, kJudgementStep, "mana.friend"));
                std::vector<uint32> const ticks = TickAmounts(kJudgementStep, kReplenishment);
                bool fits = ticks.size() >= 2;
                std::string amounts;
                for (uint32 tick : ticks)
                {
                    fits = fits && (int64(tick) == wantHim || int64(tick) == wantFriend);
                    amounts += (amounts.empty() ? "" : "+") + U(tick);
                }
                std::string tickText = fits ? "exact" : amounts;
                if (ticks.empty())
                {
                    tickText = "none";
                }

                int64 const own = Kept(st, kJudgementStep, "own");
                int64 const raid = Kept(st, kJudgementStep, "raid");
                int64 const dev = Kept(st, kLastStep, "dev");
                std::string const value = std::string("rep=") + Word(him) + "/" + Word(mate) + ",tick=" + tickText +
                                          ",own=" + Signed(own) + ",raid=" + Signed(raid) + ",dev=" + Signed(dev);
                bool const ok = him && mate && fits && own == kOwnPercent && raid == kRaidPercent &&
                                dev == kRaidPercent;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Judgement casts Replenishment on him and on his group (a thousandth of each one's maximum "
                       "mana a tick), Communion's own damage is 2 percent more, and the raid's 3 percent is "
                       "Communion's 3 on the second effect of the overflow aura 63531, which rides every paladin aura, "
                       "Retribution Aura as Devotion Aura)";
            }

        private:
            /// One Judgement at the Camel as the cast handler makes it, with the friend's mana set to 1000 first:
            /// everything read right after it in the same act (no update runs between).
            void Judge(Player& p, Creature& camel, Player& mate, uint32 k, std::map<std::string, int64>& reads)
            {
                camel.SetHealth(camel.GetMaxHealth());
                HoldInCombat(p, camel);
                mate.SetPower(POWER_MANA, kFriendMana);
                reads["mana.him"] = int64(p.GetMaxPower(POWER_MANA));
                reads["mana.friend"] = int64(mate.GetMaxPower(POWER_MANA));
                reads["friendAura"] = mate.Auras().HasAura(kRetributionAura) ? 1 : 0;
                ReadyCast(p, kJudgement);
                ArmSealRolls(p);
                reads["cast"] = CastAsHandler(&p, kJudgement, &camel, uint8(k + 1)) ? 1 : 0;
                p.Combat().AttackStop();
                SetMana(p, kManaAfter);
                reads["rep.him"] = Holds(&p, kReplenishment);
                reads["rep.friend"] = Holds(&mate, kReplenishment);
                reads["own"] = AmountAt(p.Auras().GetSpellAuraHolder(kCommunion), EFFECT_INDEX_2);
                reads["raid"] = AmountAt(mate.Auras().GetSpellAuraHolder(kOverflow, p.GetObjectGuid()), EFFECT_INDEX_1);
            }

            /// The amount of `holder`'s aura at `eff`; -1 for no holder or no aura there.
            static int64 AmountAt(SpellAuraHolder const* holder, SpellEffectIndex eff)
            {
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(eff) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// The mana one tick of Replenishment gives a unit of `maxMana`: one percent of it for each ten seconds of
            /// the tick's 1000 ms, rounded to the nearest mana (57669's text "Replenishes $s1% of maximum mana per 10
            /// sec": base points 1, period 1000 ms).
            static int64 ReplenishmentTick(int64 maxMana) { return (maxMana + 500) / 1000; }

            /// `+n` for an amount read, `none` for none (-1).
            static std::string Signed(int64 amount)
            {
                return amount < 0 ? std::string("none") : "+" + std::to_string(amount);
            }

            /// Judgement of Truth, the judgement of Seal of Truth.
            static constexpr uint32 kTruthJudgement = 31804;
            /// Communion, Replenishment (the aura its Judgement casts) and the overflow aura beside every aura.
            static constexpr uint32 kCommunion = 31876;
            static constexpr uint32 kReplenishment = 57669;
            static constexpr uint32 kOverflow = 63531;
            /// What the talent's auras give: his own percent (31876's effect 2) and the raid's (its effect 1 on 63531).
            static constexpr int64 kOwnPercent = 2;
            static constexpr int64 kRaidPercent = 3;
            static constexpr uint32 kFriendLevel = 85;
            /// The friend's mana at the cast, and his own after it.
            static constexpr uint32 kFriendMana = 1000;
            static constexpr uint32 kManaAfter = 5000;
            static constexpr uint32 kAuraMs = 1500;
            static constexpr uint32 kJudgeMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kRetributionStep = 0;
            static constexpr uint32 kJudgementStep = 1;
            static constexpr uint32 kDevotionStep = 2;
            static constexpr uint32 kLastStep = 3;
            static constexpr size_t kSteps = 4;

            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinCommunionScenarios(Runner& r)
    {
        r.Register(new PaladinCommunion());
    }
}
