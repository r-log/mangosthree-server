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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinLastWord.cpp
 * @brief The scenario of Last Word (2143): the crit chance Word of Glory gains at a friend at 35 percent health or
 * less, at both ranks.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2143 reaches beyond the Holy prints: both ranks of Last Word (20235,
        /// 20234) and Word of Glory (85673), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& LastWordPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 20235: 26 fields, fnv 5e2df41c
{ 20235, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20234: 26 fields, fnv 987e2205
{ 20234, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85673: 49 fields, fnv f03171dd
{ 85673, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1045824537 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1024363122 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2143 `paladin-last-word`: a level 85 human paladin with the Holy path (HolyPath: Last Word 2/2 among it, the
         * second rank, 20235: 60) and a mage in his group six yards to his left. Two steps, each acting at its start
         * (no wait is needed: the row reads the health the friend holds as the roll is made):
         *  - 0: the second rank on him (by call, after the first is taken off);
         *  - 1: the first rank (20234: 30) on him.
         * Each step makes twenty rolls of the engine's own crit roll for Word of Glory's direct heal at the friend
         * (UnitCombat::IsSpellCrit with the heal's damage type, no forced roll: a forced crit roll returns before the
         * rows run), once with the friend at 40 percent of his health and once at 30. His Holy spell crit sheet is
         * written first: 0 at 40 percent, and at 30 percent the 100 the rank leaves short (40 at the second rank, 70 at
         * the first), so that the roll is never a crit where the talent gives nothing and always a crit where it adds
         * the rank's whole amount.
         *
         * `lastWord`: `at 40 percent: <a> of 20, at 30 percent: <b> of 20; rank 1: <c> of 20, <d> of 20` (one line),
         * the crits of the twenty rolls at 40 and at 30 percent, the second rank, then the first. OK at `at 40 percent:
         * 0 of 20, at 30 percent: 20 of 20; rank 1: 0 of 20, 20 of 20`: the rank's amount (60, 30) is added at 30
         * percent health and not at 40. On a tree without this change Word of Glory has no crit-chance row, so the
         * low-health rolls fall short of 100 (about 8 and 14 of 20 crit): BUG. The heal-over-time tick, which the row
         * leaves alone, is the unit test's (the roll that marks a tick does not exist on that tree). INVALID when the
         * friend or an aura is not as staged or the friend's health is not the step's.
         */
        class PaladinLastWord : public PaladinHolyScenario
        {
        public:
            PaladinLastWord() : PaladinHolyScenario("paladin-last-word", 2143, "lastWord") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyPath()); }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = InjuredFriend(CLASS_MAGE, kFriendYards, kFriendDegrees, kHealthyPercent))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("the friend ") + (m_friend ? "spawned" : "NOT spawned"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override { return LastWordPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* mate = sPlayerRegistry.Find(m_friend);
                SpellEntry const* info = sSpellStore.LookupEntry(kWordOfGlory);
                if (atRead || !p || !mate || !info)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const rank = k == kSecondRankStep ? kRankTwo : kRankOne;
                uint32 const amount = k == kSecondRankStep ? kRankTwoPoints : kRankOnePoints;
                p->Auras().RemoveAurasDueToSpell(kRankOne);
                p->Auras().RemoveAurasDueToSpell(kRankTwo);
                PutAura(p, rank, p);
                reads["held"] = Holds(p, rank);
                DropForced();
                SpellSchoolMask const mask = GetSpellSchoolMask(info);
                uint32 const field = PLAYER_SPELL_CRIT_PERCENTAGE1 + GetFirstSchoolInMask(mask);
                for (uint32 percent : { kHighPercent, kLowPercent })
                {
                    HealthTo(*mate, float(percent));
                    // the staged health is the percent rounded down to a whole point, so the percent read back is rounded
                    reads["health" + U(percent)] = (int64(mate->GetHealth()) * 100 + int64(mate->GetMaxHealth()) / 2) /
                                                   int64(mate->GetMaxHealth());
                    float const sheet = percent == kLowPercent ? float(kFullChance - amount) : 0.0f;
                    p->SetFloatValue(field, sheet);
                    uint32 crits = 0;
                    for (uint32 roll = 0; roll < kRolls; ++roll)
                    {
                        crits += p->Combat().IsSpellCrit(mate, info, mask, BASE_ATTACK, HEAL) ? 1 : 0;
                    }
                    reads["crits" + U(percent)] = int64(crits);
                    reads["sheet" + U(percent)] = int64(p->GetFloatValue(field));
                }
                m_rec.Note("step " + U(k + 1) + ": rank " + U(rank) + ", " + std::to_string(reads["crits40"]) + " of " +
                           U(kRolls) + " crit at 40 percent, " + std::to_string(reads["crits30"]) + " of " + U(kRolls) +
                           " at 30");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "INVALID(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend)
                {
                    return "INVALID(the friend was not staged)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "held") != 1)
                    {
                        return "INVALID(the rank's aura was not on him at step " + U(k + 1) + ")";
                    }
                    if (Kept(st, k, "health40") != int64(kHighPercent) || Kept(st, k, "health30") != int64(kLowPercent))
                    {
                        return "INVALID(the friend's health was not 40 and 30 percent at step " + U(k + 1) + ")";
                    }
                    int64 const amount = k == kSecondRankStep ? kRankTwoPoints : kRankOnePoints;
                    if (Kept(st, k, "sheet40") != 0 || Kept(st, k, "sheet30") != kFullChance - amount)
                    {
                        return "INVALID(his crit sheet did not hold what the step wrote at step " + U(k + 1) + ")";
                    }
                }
                int64 const crits[4] = { Kept(st, kSecondRankStep, "crits40"), Kept(st, kSecondRankStep, "crits30"),
                                         Kept(st, kFirstRankStep, "crits40"), Kept(st, kFirstRankStep, "crits30") };
                std::string const value = "at 40 percent: " + std::to_string(crits[0]) + " of " + U(kRolls) +
                                          ", at 30 percent: " + std::to_string(crits[1]) + " of " + U(kRolls) +
                                          "; rank 1: " + std::to_string(crits[2]) + " of " + U(kRolls) + ", " +
                                          std::to_string(crits[3]) + " of " + U(kRolls);
                bool const ok = crits[0] == 0 && crits[1] == int64(kRolls) && crits[2] == 0 && crits[3] == int64(kRolls);
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Word of Glory's direct heal gains the rank's 60 or 30 points of crit chance at a friend at 35 "
                       "percent health or less and nothing above it, through the engine's own crit roll)";
            }

        private:
            ObjectGuid m_friend;

            static constexpr uint32 kWordOfGlory = 85673;
            static constexpr uint32 kRankOne = 20234;
            static constexpr uint32 kRankTwo = 20235;
            static constexpr int64 kRankOnePoints = 30;
            static constexpr int64 kRankTwoPoints = 60;
            static constexpr int64 kFullChance = 100;
            static constexpr uint32 kHighPercent = 40;
            static constexpr uint32 kLowPercent = 30;
            static constexpr float kHealthyPercent = 100.0f;
            static constexpr float kFriendYards = 6.0f;
            static constexpr float kFriendDegrees = 90.0f;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kSecondRankStep = 0;
            static constexpr uint32 kFirstRankStep = 1;
            static constexpr uint32 kRolls = 20;
            static constexpr uint32 kStepMs = 3000;
        };
    }
    void RegisterPaladinLastWordScenarios(Runner& r)
    {
        r.Register(new PaladinLastWord());
    }
}
