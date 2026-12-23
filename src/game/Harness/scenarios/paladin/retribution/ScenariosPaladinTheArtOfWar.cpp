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

#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinTheArtOfWar.cpp
 * @brief The scenario of The Art of War (2071): the buff and its hidden companion from a landed auto-attack that is no
 * crit, the Exorcism the buff makes instant, free and twice as strong, and the glyph's damage over time on that hit.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2071 casts, learns or puts on him beyond the base prints: the three ranks
        /// of The Art of War (53486, 53488, 87138), its buff (59578) and the buff's companion (96287), Exorcism (879)
        /// and Glyph of Exorcism (54934, put on him by call), the primary spells the Retribution tree teaches (the
        /// mastery Hand of Light 76672 and its hit 96172, Sheath of Light 53503, Two-Handed Weapon Specialization
        /// 20113, Judgements of the Bold 89901 and its mana 89906) and the ranks of RetPath (Crusade 31868 and its
        /// trigger 94686, Improved Judgement 87175, Guardian's Favor 20175, Rule of Law 87461), as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& TheArtOfWarPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 53486: 26 fields, fnv 80d70b7d
{ 53486, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 59578 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 53488: 26 fields, fnv 80d70b7d
{ 53488, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 59578 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 87138: 26 fields, fnv 80d70b7d
{ 87138, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 59578 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 59578: 72 fields, fnv 7d439965
{ 59578, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8589934592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 8589934592 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 96287: 26 fields, fnv 259f3113
{ 96287, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 879: 49 fields, fnv 828b158c
{ 879, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1067030938 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54934: 26 fields, fnv 4e7132ae
{ 54934, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
            });
            return prints;
        }

        /// `part` over `whole` as a token: `x2` when it is within what two independent hits of Exorcism and the buff's
        /// doubling allow (the hit's variance is 0.11 of its base, so 1.75 to 2.30 of the plain hit), else `x` and the
        /// ratio to one place; `-` for a whole of 0.
        std::string TimesText(int64 part, int64 whole)
        {
            if (whole <= 0)
            {
                return "-";
            }
            int64 const hundredths = (part * 100 + whole / 2) / whole;
            if (hundredths >= 175 && hundredths <= 230)
            {
                return "x2";
            }
            char text[32];
            std::snprintf(text, sizeof(text), "x%lld.%lld", static_cast<long long>(hundredths / 100),
                          static_cast<long long>((hundredths % 100) / 10));
            return text;
        }

        /**
         * S2071 `paladin-the-art-of-war`: a level 85 human paladin who has learned the Retribution path and The Art of
         * War's third rank (87138: RetPath, then the talent, tier 2), taught Exorcism (879), a two-hander (3.6 s) in
         * his hands, his main hand's damage held to one value, and the Camel three yards ahead, its health full before
         * each act. Five steps, each acting at its start, his rolls made certain by the fixture (ArmSealRolls: a hit,
         * no block and no crit for the swing and the cast) and every cast made as the cast handler makes it:
         *  - 0 (2.5 s): Exorcism with no buff on him: the cast is in progress after it (its cost comes at its end,
         *    after the step's read), and its hit is the plain one the later hits are measured against;
         *  - 1 (2.5 s): one white swing at the Camel, a plain hit (no crit), the talent's proc forced to land
         *    (ForceProc: its own chance is 20 percent): whether the buff 59578 and its companion 96287 stand on him;
         *  - 2 (2.5 s): Exorcism: whether the cast is in progress after it (the buff makes it instant), whether it
         *    cost mana, its hit against step 0's, and whether the buff is gone and the companion kept after it;
         *  - 3 (2.5 s): a second swing as in step 1, and Glyph of Exorcism (54934) put on him by call;
         *  - 4 (9.5 s): Exorcism as in step 2 with the glyph: the hit against step 0's and the glyph's three ticks,
         *    each a third of 20 percent of the whole hit (54934's text: "an additional 20% of its damage over 6 sec").
         *
         * `theArtOfWar`: `proc=<buff>/<companion>,exorcism=<instant or cast>/<free or paid>/<times>,spent=<buff after:
         * held or gone>/<companion after: kept or gone>,glyph=<ticks>/<exact or off>/<times>` (one line), the two
         * `proc` tokens the buff 59578 and the companion 96287 after step 1's swing, each on its own. OK at
         * `proc=yes/yes,exorcism=instant/free/x2,spent=gone/kept,glyph=3/exact/x2`: a landed swing that is no crit
         * gives the buff and its companion, the next Exorcism is instant, free and doubled, spends the buff and leaves
         * the companion, and the glyph's ticks are the fifth of the doubled hit between them. The line's world is
         * 22.16.047, whose deletion of the critical-only row 53486 (the ranks' rows come down the talent's chain) is
         * the database's part of the fix: on it the W3 master's generic proc-trigger path casts the buff from a plain
         * swing too, and its Exorcism is instant, free and doubled by the buff's own modifiers; only the companion,
         * which no master code casts, is missing (BUG): `proc=yes/no,exorcism=instant/free/x2,spent=gone/gone,glyph=3/
         * exact/x2`. INVALID when the spellbook refuses a cast, a hit is not one plain log, the glyph did not stand or
         * his two-hander did not hold.
         */
        class PaladinTheArtOfWar : public PaladinSealScenario
        {
        public:
            PaladinTheArtOfWar() : PaladinSealScenario("paladin-the-art-of-war", 2071, "theArtOfWar") {}

        protected:
            /// Exorcism: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kExorcism }; }

            /// The path's ranks, then the talent's rank 3 (tier 2: ten points in the tree before it).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(RetPath(), { kTalentRank }));
            }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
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

            std::vector<SpellPrint> Prints() const override { return TheArtOfWarPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    // the mana spent from the act to the read (300 ms after it), against his full mana at the act:
                    // an instant cast takes its mana at once, so `paid` sees its cost; a cast with a cast time has
                    // not ended by the read and shows none, which the judge never needs, as such a cast already
                    // fails `instant`
                    if (reads.count("manaBefore"))
                    {
                        reads["paid"] = reads["manaBefore"] - int64(p->GetPower(POWER_MANA)) > 0 ? 1 : 0;
                    }
                    return;
                }
                camel->SetHealth(camel->GetMaxHealth());
                HoldWeaponDamage(*p);
                switch (k)
                {
                    case kPlainStep:
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                        p->Auras().RemoveAurasDueToSpell(kCompanion);
                        CastExorcism(k, *p, *camel, reads);
                        break;
                    case kSwingStep:
                    case kGlyphSwingStep:
                        Swing(k, *p, *camel, reads);
                        if (k == kGlyphSwingStep)
                        {
                            PutAura(p, kGlyph, p);
                            reads["glyph"] = Holds(p, kGlyph);
                        }
                        break;
                    default:
                        CastExorcism(k, *p, *camel, reads);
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
                if (!m_hands)
                {
                    return "INVALID(his two-hander did not hold in his hands; the gear notes name what he holds)";
                }
                for (uint32 k : { kPlainStep, kBuffedStep, kGlyphCastStep })
                {
                    if (Kept(st, k, "cast") != 1)
                    {
                        return "INVALID(the spellbook refused Exorcism at step " + U(k + 1) + ")";
                    }
                }
                if (Kept(st, kGlyphSwingStep, "glyph") != 1)
                {
                    return "INVALID(Glyph of Exorcism did not stand on him after it was put on)";
                }

                // the three hits of Exorcism: one plain log each
                int64 hit[kSteps] = { 0, 0, 0, 0, 0 };
                for (uint32 k : { kPlainStep, kBuffedStep, kGlyphCastStep })
                {
                    std::vector<HitLog> const logs = HitLogs(k, kExorcism);
                    if (logs.size() != 1 || logs[0].crit)
                    {
                        return "INVALID(the Exorcism of step " + U(k + 1) + " is not one plain hit: " +
                               U(uint32(logs.size())) + " damage logs)";
                    }
                    hit[k] = int64(logs[0].damage) + int64(logs[0].absorb) + int64(logs[0].resist);
                }

                // the glyph's ticks against a third of a fifth of the whole doubled hit
                std::vector<uint32> const ticks = TickAmounts(kGlyphCastStep, kExorcism);
                int64 const wanted = (hit[kGlyphCastStep] * kGlyphPercent / 100) / kGlyphTicks;
                bool tickExact = !ticks.empty();
                for (uint32 tick : ticks)
                {
                    tickExact = tickExact && int64(tick) == wanted;
                }

                bool const buffSeen = Kept(st, kSwingStep, "buff") == 1;
                bool const companionSeen = Kept(st, kSwingStep, "companion") == 1;
                bool const buff = buffSeen && companionSeen;
                bool const buffAgain = Kept(st, kGlyphSwingStep, "buff") == 1 &&
                                       Kept(st, kGlyphSwingStep, "companion") == 1;
                bool const instant = Kept(st, kBuffedStep, "casting") == 0;
                bool const costsNothing = Kept(st, kBuffedStep, "paid") == 0;
                std::string const times = TimesText(hit[kBuffedStep], hit[kPlainStep]);
                std::string const glyphTimes = TimesText(hit[kGlyphCastStep], hit[kPlainStep]);
                bool const buffGone = Kept(st, kBuffedStep, "buff") == 0;
                bool const companionKept = Kept(st, kBuffedStep, "companion") == 1;

                std::string const value =
                    std::string("proc=") + Word(buffSeen) + "/" + Word(companionSeen) +
                    ",exorcism=" + (instant ? "instant" : "cast") + "/" + (costsNothing ? "free" : "paid") + "/" +
                    times + ",spent=" + (buffGone ? "gone" : "held") + "/" + (companionKept ? "kept" : "gone") +
                    ",glyph=" + U(uint32(ticks.size())) + "/" + (tickExact ? "exact" : "off") + "/" + glyphTimes;
                bool const ok = buff && buffAgain && instant && costsNothing && times == "x2" && buffGone &&
                                companionKept && Kept(st, kGlyphCastStep, "casting") == 0 &&
                                Kept(st, kGlyphCastStep, "paid") == 0 && ticks.size() == kGlyphTicks && tickExact &&
                                glyphTimes == "x2";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a landed auto-attack that is no crit gives the buff and its companion; the next Exorcism is "
                       "instant, free and twice the plain hit (" + std::to_string(hit[kPlainStep]) + " plain, " +
                       std::to_string(hit[kBuffedStep]) + " buffed, " + std::to_string(hit[kGlyphCastStep]) +
                       " with the glyph), spends the buff and leaves the companion; the glyph's ticks (" +
                       std::to_string(wanted) + " wanted) are a fifth of the doubled hit between them)";
            }

        private:
            /// One white swing at the Camel, a plain hit, with the talent's own proc forced to land; what holds of the
            /// buff and its companion after it kept in the step's reads.
            void Swing(uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                DropForcedProcs();
                ForceProc(p, kTalentRank, true);
                WhiteHit(p, camel);
                DropForcedProcs();
                DropForced();
                reads["buff"] = Holds(&p, kBuff);
                reads["companion"] = Holds(&p, kCompanion);
                m_rec.Note("step " + U(k + 1) + ": a plain white hit with the proc forced; the buff " +
                           Word(reads["buff"] == 1) + ", its companion " + Word(reads["companion"] == 1));
            }

            /// Exorcism at the Camel as the cast handler makes it, his mana full and every roll armed: whether the
            /// cast is in progress after the call, his mana before it (the cost is read at the step's read) and what
            /// he holds of the buff and its companion.
            void CastExorcism(uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                camel.Auras().RemoveAurasDueToSpell(kExorcism);
                ReadyCast(p, kExorcism);
                ArmSealRolls(p);
                reads["manaBefore"] = int64(p.GetPower(POWER_MANA));
                reads["cast"] = CastAsHandler(&p, kExorcism, &camel, uint8(k + 1)) ? 1 : 0;
                reads["casting"] = p.Casting().IsNonMeleeSpellCasted(false) ? 1 : 0;
                reads["buff"] = Holds(&p, kBuff);
                reads["companion"] = Holds(&p, kCompanion);
                m_rec.Note("step " + U(k + 1) + ": Exorcism " + (reads["cast"] ? "was taken" : "was refused by the "
                           "spellbook") + ", " + (reads["casting"] ? "in progress" : "instant") + "; the buff " +
                           Word(reads["buff"] == 1) + ", its companion " + Word(reads["companion"] == 1));
            }

            static constexpr uint32 kExorcism = 879;
            static constexpr uint32 kGlyph = 54934;
            static constexpr uint32 kTalentRank = 87138;
            static constexpr uint32 kBuff = 59578;
            static constexpr uint32 kCompanion = 96287;
            /// 54934's text: an additional 20 percent of the hit over 6 s, the three ticks of 2 s.
            static constexpr int64 kGlyphPercent = 20;
            static constexpr size_t kGlyphTicks = 3;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kPlainStep = 0;
            static constexpr uint32 kSwingStep = 1;
            static constexpr uint32 kBuffedStep = 2;
            static constexpr uint32 kGlyphSwingStep = 3;
            static constexpr uint32 kGlyphCastStep = 4;
            /// The time from each step to the next: the glyph's step waits for its three ticks.
            static constexpr uint32 kStepMs[kSteps] = { 2500, 2500, 2500, 2500, 9500 };

            bool m_hands = false;
        };
    }

    void RegisterPaladinTheArtOfWarScenarios(Runner& r)
    {
        r.Register(new PaladinTheArtOfWar());
    }
}
