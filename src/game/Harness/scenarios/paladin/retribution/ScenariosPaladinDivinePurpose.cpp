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
#include "spells/data/tables/StackingTables.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinDivinePurpose.cpp
 * @brief The scenario of Divine Purpose (2083): the aura (90174) each of the seven attacks the talent names gives at
 * its cast's end, none from an avoided attack, the three spenders that use it up, Zealotry that leaves it standing and
 * the aura beside an aura of its icon.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2083 casts, puts on him or reaches beyond the base prints: Divine Purpose
        /// rank 2 (86172) and its aura (90174), Judgement (20271) and Judgement of Truth (31804), Exorcism (879), Holy
        /// Wrath (2812), Hammer of Wrath (24275), Templar's Verdict (85256), Divine Storm (53385) with its heal
        /// (54171, 54172), Inquisition (84963), Word of Glory (85673), Zealotry (85696) and Great Fortitude (92172, an
        /// aura of the icon 502 the aura shares), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& DivinePurposePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 86172: 26 fields, fnv 182bd503
{ 86172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90174: 26 fields, fnv f71915b3
{ 90174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.EffectSpellClassMask.Flags2", 2154496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 879: 49 fields, fnv 828b158c
{ 879, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1067030938 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2812: 49 fields, fnv 68978e38
{ 2812, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 398 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 73 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1070386381 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24275: 26 fields, fnv 3bacb3fd
{ 24275, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 350 }, { "eff0.EffectBonusCoefficient", 1039113650 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 37 }, { "eff0.EffectRealPointsPerLevel", 1075419546 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53385: 72 fields, fnv cd0267ed
{ 53385, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 14 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
// 54171: 26 fields, fnv 11bb939b
{ 54171, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54172: 26 fields, fnv 48f02662
{ 54172, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84963: 26 fields, fnv 7eb9b96a
{ 84963, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85673: 49 fields, fnv f03171dd
{ 85673, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1045824537 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1024363122 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85696: 26 fields, fnv 6ba34f06
{ 85696, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92172: 26 fields, fnv e1ed8c76
{ 92172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 250 }, { "eff0.EffectBasePoints", 6985 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// `part` over `whole` in hundredths as a decimal with two places (`0.30`); `-` for a whole of 0.
        std::string RatioText(int64 part, int64 whole)
        {
            if (whole <= 0)
            {
                return "-";
            }
            int64 const hundredths = (part * 100 + whole / 2) / whole;
            char text[32];
            std::snprintf(text, sizeof(text), "%lld.%02lld", static_cast<long long>(hundredths / 100),
                          static_cast<long long>(hundredths % 100));
            return text;
        }

        /**
         * S2083 `paladin-divine-purpose`: a level 85 human paladin with no talents who holds Divine Purpose's second
         * rank (86172: its chance is the amount of its one dummy effect, 15) as a deep talent is staged, by call with
         * him as the caster, taught the nine spells below, Seal of Truth on him, a two-hander (3.6 s) in his hands,
         * and three Camels within 5 yards of him (the first three yards ahead, the others a yard beyond it at its
         * two sides). Sixteen steps 2.5 s apart, each acting at its start: the aftermath of the step before is read
         * first (the aura 90174, his Holy Power and the asks of the rank's chance since the step before began), then
         * his stage is made (every aura of the steps before taken off him, his proc answers dropped, a pack of the
         * Camels made his foes, the first at full health with its armor off, his main hand held to one damage),
         * then one cast with every roll of it a plain hit (ArmSealRolls) and, for the seven attacks, the roll of
         * Divine Purpose forced to land (ForceProc on 86172: the roll takes the answer once and then draws, so an
         * attack that rolled for each of three Camels would show as asks):
         *  - 1 to 7: Judgement, Exorcism, Holy Wrath (the three Camels), Hammer of Wrath (the first Camel at a tenth
         *    of its health and its under-20-percent state set by call), Templar's Verdict (his Holy Power 1), Divine
         *    Storm (the three Camels) and Inquisition (his Holy Power 1; no enemy is hit);
         *  - 8: Judgement with a miss forced for its hit roll (it can no longer be dodged): no judgement is cast and
         *    no aura comes;
         *  - 9: 90174 put on him, Holy Power 1, Templar's Verdict with the roll forced to fail: 235 percent of the
         *    weapon hit, his Holy Power kept, 90174 gone;
         *  - 10: the same with the roll forced to land: the aura the cast rolled stands, the one before it spent;
         *  - 11: 90174 put on him, Holy Power 1, Inquisition (the roll forced to fail): 4 s for each of the 3 Holy
         *    Power it counts, his Holy Power kept, 90174 gone;
         *  - 12: 90174 put on him, Holy Power 1, Word of Glory at himself: his Holy Power kept, 90174 gone (the heal
         *    of three charges is scenario 2040's);
         *  - 13: 90174 put on him, Holy Power 1, Zealotry (which costs 3 and consumes none): cast, his Holy Power
         *    kept, 90174 standing;
         *  - 14: 90174 and Great Fortitude (92172: the same icon 502, no class row) put on him, 90174 first: both
         *    stand; then taken off and put on the other way round (90174 landing on a holder of 92172, as a roll of the
         *    talent lands it on a unit that holds such an aura): staged only where the paladin's stacking table names
         *    the pair (Spells::PaladinSpellsStack), see below.
         *
         * `divinePurpose`: `rank=<its chance>,dp=<the aura after each of the seven attacks>,wrath=<asks of the
         * chance by Holy Wrath>,dodge=<what an avoided Judgement gave>,tv=<the hit over the weapon hit>/<the Holy
         * Power after>/<the aura after>,again=<the aura a rolled one leaves>,inq=<the duration in ms>/<the Holy
         * Power after>/<the aura after>,glory=<the Holy Power after>/<the aura after>,zealotry=<the cast held>/<the
         * Holy Power after>/<the aura after>,icon=<the orders in which both stand>/<the orders staged>`. OK at
         * `rank=15,dp=1/1/1/1/1/1/1,wrath=1,dodge=none,tv=2.35/1/gone,again=stands,inq=12000/1/gone,glory=1/gone,
         * zealotry=1/1/stands,icon=2/2` (one line): each attack rolls the talent once for its cast at the rank's
         * chance (Holy Wrath once for three Camels, an avoided Judgement not at all, Inquisition with no enemy hit),
         * the three spenders use the aura up at their launch (the cost taken free as 3 Holy Power: 235 percent of the
         * weapon hit at 1 Holy Power, three times the 4 s, the bar kept), one rolled by the cast that spent the other
         * stands, Zealotry leaves it, and an aura of its icon stands beside it. At the W3 master nothing rolls the
         * talent and nothing uses 90174 up: `rank=15,dp=0/0/0/0/0/0/0,wrath=0,dodge=none,tv=2.35/1/stays,
         * again=stands,inq=12000/1/stays,glory=1/stays,zealotry=1/1/stands,icon=1/1` (BUG). The second order of the
         * icon step kills the server on a tree whose paladin table lacks the pair: with 90174 as the aura that lands,
         * SpellMgr::IsNoStackSpellDueToSpell reaches its paladin case and reads `classOptions2->SpellClassSet`
         * (SpellMgr.cpp:2412, behind the test of 90174's own icon alone) of the aura it stands beside; an aura with no
         * class row (92172, and any flask, food or trinket aura) gives a null row. The table's pair
         * (Spells::PaladinSpellsStack, asked before the family switch) answers first, so the head stages both orders
         * (`icon=2/2`) and a tree without the pair stages the first alone (`icon=1/1`, BUG); the first order stands on
         * both trees (the legacy rule of the Sanctity Aura's visual 969, which 92172 holds, answers it). INVALID when
         * the stage did not hold the rank, the seal or the two-hander, an attack did nothing (no damage log, no holder
         * or heal), or the pack, the dodge or the three hits of an area attack were not as said.
         */
        class PaladinDivinePurpose : public PaladinSealScenario
        {
        public:
            PaladinDivinePurpose() : PaladinSealScenario("paladin-divine-purpose", 2083, "divinePurpose") {}

        protected:
            /// The nine spells he casts: his stage teaches them (Divine Storm and Zealotry are talents of the tree; the
            /// stage teaches the spells themselves).
            std::vector<uint32> KitSpells() const override
            {
                return { kJudgement, kExorcism, kHolyWrath, kHammerOfWrath, kTemplarsVerdict, kDivineStorm,
                         kInquisition, kWordOfGlory, kZealotry };
            }

            /// Word of Glory and Divine Storm heal.
            bool Heals() const override { return true; }

            /// The two Camels after the first: a yard beyond it, at its two sides; all within 5 yards of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 1.0f, kCamelSide }, { 1.0f, -kCamelSide } };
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
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return DivinePurposePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || st.targets.size() < kCamels)
                {
                    return;
                }
                if (k > kJudgementStep)
                {
                    Aftermath(st, k - 1, *p);
                }
                if (k == kLastStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kSetupStep)
                {
                    SealsOff(*p);
                    reads["seal"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                    PutAura(p, kRankTwo, p);
                    reads["rank"] = Holds(p, kRankTwo);
                    reads["amount"] = int64(FirstAmount(*p, kRankTwo));
                    reads["held"] = int64(HoldWeaponDamage(*p));
                    m_rec.Note("his seal and his rank of Divine Purpose: " + std::string(Word(reads["seal"] != 0)) +
                               ", " + Word(reads["rank"] != 0) + "; its chance " + U(uint32(reads["amount"])));
                    return;
                }
                Act(st, k, *p, *camel, reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || st.targets.size() < kCamels || Kept(st, kSetupStep, "seal") != 1 ||
                    Kept(st, kSetupStep, "rank") != 1)
                {
                    return "INVALID(his two-hander, Seal of Truth, the rank of Divine Purpose or a Camel did not hold; "
                           "the notes name which)";
                }
                std::string const invalid = Unproven(st);
                if (!invalid.empty())
                {
                    return "INVALID(" + invalid + ")";
                }

                // the seven attacks: the aura after each, and Holy Wrath's asks of the chance
                std::string dp;
                bool rolled = true;
                for (uint32 k = kJudgementStep; k <= kInquisitionStep; ++k)
                {
                    dp += (k > kJudgementStep ? "/" : "") + std::to_string(Kept(st, k, "dp"));
                    rolled = rolled && Kept(st, k, "dp") == 1 && Kept(st, k, "asks") == 1;
                }
                int64 const wrath = Kept(st, kWrathStep, "asks");
                // an avoided Judgement: no judgement was cast, no aura came
                bool const missed = Kept(st, kDodgeStep, "missed") == 1;
                std::string const dodge = Kept(st, kDodgeStep, "dp") == 0 && Kept(st, kDodgeStep, "asks") == 0
                                              ? "none" : "aura";

                // Templar's Verdict spending the aura: 235 percent of the weapon hit
                std::vector<HitLog> const spent = HitLogs(kSpentVerdictStep, kTemplarsVerdict);
                int64 const held = Kept(st, kSpentVerdictStep, "held");
                int64 const seen = int64(spent[0].damage);
                bool const fits = std::llabs(seen - Kept(st, kSpentVerdictStep, "want")) <= kSlack;
                std::string const ratio = fits ? RatioText(kPercentThree, 100) : RatioText(seen, held);
                std::string const tv = ratio + "/" + std::to_string(Kept(st, kSpentVerdictStep, "left")) + "/" +
                                       Gone(Kept(st, kSpentVerdictStep, "dp"));
                std::string const again = Kept(st, kRolledVerdictStep, "dp") == 1 ? "stands" : "gone";
                std::string const inq = std::to_string(Kept(st, kSpentInquisitionStep, "dur")) + "/" +
                                        std::to_string(Kept(st, kSpentInquisitionStep, "left")) + "/" +
                                        Gone(Kept(st, kSpentInquisitionStep, "dp"));
                std::string const glory = std::to_string(Kept(st, kGloryStep, "left")) + "/" +
                                          Gone(Kept(st, kGloryStep, "dp"));
                std::string const zealotry = std::to_string(Kept(st, kZealotryStep, "zeal")) + "/" +
                                             std::to_string(Kept(st, kZealotryStep, "left")) + "/" +
                                             (Kept(st, kZealotryStep, "dp") == 1 ? "stands" : "gone");
                int64 const both = Kept(st, kIconStep, "first") + Kept(st, kIconStep, "second");
                std::string const icon = std::to_string(both) + "/" + std::to_string(Kept(st, kIconStep, "orders"));

                std::string const value = "rank=" + std::to_string(Kept(st, kSetupStep, "amount")) + ",dp=" + dp +
                                          ",wrath=" + std::to_string(wrath) + ",dodge=" + dodge + ",tv=" + tv +
                                          ",again=" + again + ",inq=" + inq + ",glory=" + glory + ",zealotry=" +
                                          zealotry + ",icon=" + icon;
                bool const ok = Kept(st, kSetupStep, "amount") == kChance && rolled && wrath == 1 && missed &&
                                dodge == "none" && fits && tv == "2.35/1/gone" && again == "stands" &&
                                inq == "12000/1/gone" && glory == "1/gone" && zealotry == "1/1/stands" &&
                                icon == "2/2";
                std::string const detail =
                    "each of Judgement, Exorcism, Holy Wrath, Hammer of Wrath, Templar's Verdict, Divine Storm and "
                    "Inquisition rolled the talent's chance once at its cast's end and the roll landed (" +
                    std::string(rolled ? "all did" : "not all did") + "; Holy Wrath struck " +
                    U(uint32(HitLogs(kWrathStep, kHolyWrath).size())) + " Camels and Divine Storm " +
                    U(uint32(HitLogs(kStormStep, kDivineStorm).size())) + "); the dodged Judgement rolled none; "
                    "Templar's Verdict's hit was " + std::to_string(seen) + " of the held " + std::to_string(held) +
                    " (235 percent wanted " + std::to_string(Kept(st, kSpentVerdictStep, "want")) + "); Templar's "
                    "Verdict, Inquisition and Word of Glory spent the aura and Zealotry did not; the aura and Great "
                    "Fortitude stood together in " + std::to_string(both) + " of the " +
                    std::to_string(Kept(st, kIconStep, "orders")) + " orders staged";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The aura word of a read: `gone` when the aura did not stand after the cast, else `stays`.
            static char const* Gone(int64 held) { return held ? "stays" : "gone"; }

            /// Whether the cast of the step `k` was proven to have acted, by what it leaves: the empty text when every
            /// one was, else what was not.
            std::string Unproven(St const& st) const
            {
                if (HitAmounts(kJudgementStep, kTruthJudgement).empty())
                {
                    return "Judgement dealt no judgement";
                }
                if (HitAmounts(kExorcismStep, kExorcism).empty())
                {
                    return "Exorcism dealt no damage";
                }
                if (HitLogs(kWrathStep, kHolyWrath).size() != kCamels || Kept(st, kWrathStep, "pack") != int64(kCamels))
                {
                    return "Holy Wrath did not strike the three Camels of its pack";
                }
                if (HitAmounts(kHammerStep, kHammerOfWrath).empty())
                {
                    return "Hammer of Wrath dealt no damage";
                }
                if (HitLogs(kVerdictStep, kTemplarsVerdict).size() != 1)
                {
                    return "Templar's Verdict of step " + U(kVerdictStep + 1) + " was not one hit";
                }
                if (HitLogs(kStormStep, kDivineStorm).size() != kCamels ||
                    Kept(st, kStormStep, "pack") != int64(kCamels))
                {
                    return "Divine Storm did not strike the three Camels of its pack";
                }
                if (Kept(st, kInquisitionStep, "inq") != 1)
                {
                    return "Inquisition left no holder";
                }
                if (Kept(st, kDodgeStep, "missed") != 1 || !HitAmounts(kDodgeStep, kTruthJudgement).empty())
                {
                    return "the forced miss was not taken by the Judgement's roll, or a judgement was dealt";
                }
                for (uint32 k : { kSpentVerdictStep, kRolledVerdictStep })
                {
                    if (HitLogs(k, kTemplarsVerdict).size() != 1 || Kept(st, k, "put") != 1)
                    {
                        return "Templar's Verdict of step " + U(k + 1) + " was not one hit, or the aura was not put on";
                    }
                    if (HitLogs(k, kTemplarsVerdict)[0].crit || HitLogs(k, kTemplarsVerdict)[0].absorb ||
                        HitLogs(k, kTemplarsVerdict)[0].resist)
                    {
                        return "Templar's Verdict of step " + U(k + 1) + " is not a plain hit";
                    }
                }
                if (Kept(st, kSpentInquisitionStep, "inq") != 1 || Kept(st, kSpentInquisitionStep, "put") != 1)
                {
                    return "Inquisition under Divine Purpose left no holder, or the aura was not put on";
                }
                if (HealsOf(kGloryStep, st.player.GetRawValue()) == 0 || Kept(st, kGloryStep, "put") != 1)
                {
                    return "Word of Glory healed nothing, or the aura was not put on";
                }
                if (Kept(st, kZealotryStep, "zeal") != 1 || Kept(st, kZealotryStep, "put") != 1)
                {
                    return "Zealotry left no holder, or the aura was not put on";
                }
                return std::string();
            }

            /// What the cast of step j left, read at the next act before anything changes it: 90174 on him, his Holy
            /// Power, Zealotry's holder, and the asks of the rank's chance made since the act of step j began.
            void Aftermath(St& st, uint32 j, Player& p)
            {
                std::map<std::string, int64>& reads = st.seen[j].reads;
                reads["dp"] = Holds(&p, kPurpose);
                reads["left"] = int64(HolyPower(p));
                reads["zeal"] = Holds(&p, kZealotry);
                int64 asks = 0;
                int64 answered = 0;
                uint64 const mine = p.GetObjectGuid().GetRawValue();
                for (ForcedProcs::Asked const& ask : ForcedProcs::LogFrom(size_t(std::max<int64>(reads["mark"], 0))))
                {
                    if (ask.owner == mine && ask.aura == kRankTwo)
                    {
                        ++asks;
                        answered += ask.answered ? 1 : 0;
                    }
                }
                reads["asks"] = asks;
                reads["answered"] = answered;
                m_rec.Note("step " + U(j + 1) + ": 90174 " + (reads["dp"] ? "stands" : "is not on him") +
                           ", Holy Power " + U(uint32(reads["left"])) + ", " + U(uint32(asks)) +
                           " ask(s) of the talent's chance");
            }

            /// The act of the cast step k: his stage, then the cast.
            void Act(St& st, uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                // nothing of the steps before stands on him, and no proc answer is left armed
                for (uint32 spell : { kPurpose, kInquisition, kZealotry, kGreatFortitude })
                {
                    p.Auras().RemoveAurasDueToSpell(spell);
                }
                DropForcedProcs();
                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    camels.push_back(Get(guid));
                }
                uint32 const pack = (k == kWrathStep || k == kStormStep) ? kCamels : 1;
                reads["pack"] = int64(CamelPack(p, camels, pack, kReachYards));
                camel.SetHealth(camel.GetMaxHealth());
                camel.Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, false);
                NoArmor(camel);
                reads["held"] = int64(HoldWeaponDamage(p));
                reads["want"] = int64(int32(float(p.Combat().CalculateDamage(BASE_ATTACK, false)) *
                                            (float(kPercentThree) / 100.0f)));
                reads["mark"] = int64(ForcedProcs::LogSize());
                switch (k)
                {
                    case kJudgementStep:
                        Cast(p, k, kJudgement, &camel, kProcLands, reads);
                        break;
                    case kExorcismStep:
                        Cast(p, k, kExorcism, &camel, kProcLands, reads);
                        break;
                    case kWrathStep:
                        Cast(p, k, kHolyWrath, &p, kProcLands, reads);
                        break;
                    case kHammerStep:
                        camel.SetHealth(camel.GetMaxHealth() / 10);
                        camel.Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                        Cast(p, k, kHammerOfWrath, &camel, kProcLands, reads);
                        break;
                    case kVerdictStep:
                        reads["before"] = int64(SetHolyPower(p, 1));
                        Cast(p, k, kTemplarsVerdict, &camel, kProcLands, reads);
                        break;
                    case kStormStep:
                        reads["before"] = int64(SetHolyPower(p, 0));
                        Cast(p, k, kDivineStorm, &p, kProcLands, reads);
                        break;
                    case kInquisitionStep:
                        reads["before"] = int64(SetHolyPower(p, 1));
                        Cast(p, k, kInquisition, &p, kProcLands, reads);
                        reads["inq"] = Holds(&p, kInquisition);
                        break;
                    case kDodgeStep:
                        Miss(p, k, camel, reads);
                        break;
                    case kSpentVerdictStep:
                    case kRolledVerdictStep:
                        PutPurpose(p, reads);
                        reads["before"] = int64(SetHolyPower(p, 1));
                        Cast(p, k, kTemplarsVerdict, &camel, k == kSpentVerdictStep ? kProcFails : kProcLands, reads);
                        break;
                    case kSpentInquisitionStep:
                        PutPurpose(p, reads);
                        reads["before"] = int64(SetHolyPower(p, 1));
                        Cast(p, k, kInquisition, &p, kProcFails, reads);
                        {
                            SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kInquisition);
                            reads["inq"] = holder ? 1 : 0;
                            reads["dur"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                        }
                        break;
                    case kGloryStep:
                        // hurt, so that the heal is a heal in full (the log holds it whole before the overheal)
                        p.SetHealth(p.GetMaxHealth() / 2);
                        PutPurpose(p, reads);
                        reads["before"] = int64(SetHolyPower(p, 1));
                        Cast(p, k, kWordOfGlory, &p, kNoProc, reads);
                        break;
                    case kZealotryStep:
                        PutPurpose(p, reads);
                        reads["before"] = int64(SetHolyPower(p, 1));
                        Cast(p, k, kZealotry, &p, kNoProc, reads);
                        break;
                    case kIconStep:
                        // the aura and Great Fortitude, which share an icon, put on him: 90174 first, which every tree
                        // answers (the legacy rule of the Sanctity Aura's visual); then the other way round, 90174
                        // landing on a holder of 92172, which a tree whose paladin table lacks the pair answers by
                        // reading the null class row of 92172 (SpellMgr.cpp:2412) and dying: staged only where the
                        // table names the pair
                        PutAura(&p, kPurpose, &p);
                        PutAura(&p, kGreatFortitude, &p);
                        reads["first"] = Holds(&p, kPurpose) && Holds(&p, kGreatFortitude) ? 1 : 0;
                        reads["orders"] = 1;
                        reads["second"] = 0;
                        if (Spells::PaladinSpellsStack(kPurpose, kGreatFortitude))
                        {
                            p.Auras().RemoveAurasDueToSpell(kPurpose);
                            p.Auras().RemoveAurasDueToSpell(kGreatFortitude);
                            PutAura(&p, kGreatFortitude, &p);
                            PutAura(&p, kPurpose, &p);
                            reads["second"] = Holds(&p, kPurpose) && Holds(&p, kGreatFortitude) ? 1 : 0;
                            reads["orders"] = 2;
                        }
                        m_rec.Note("step " + U(k + 1) + ": 90174 and 92172 stand together in " +
                                   U(uint32(reads["first"] + reads["second"])) + " of " + U(uint32(reads["orders"])) +
                                   " orders staged");
                        break;
                    default:
                        break;
                }
            }

            /// 90174 put on him by call, as the roll's cast puts it, with him as the caster; noted in `reads`.
            void PutPurpose(Player& p, std::map<std::string, int64>& reads)
            {
                PutAura(&p, kPurpose, &p);
                reads["put"] = Holds(&p, kPurpose);
            }

            /// `spell` cast at `at` as the cast handler makes it: it and its category made ready, his mana full, every
            /// roll of it a plain hit (ArmSealRolls) and, but for `kNoProc`, the answer of the talent's roll armed
            /// (it lands for `kProcLands`, fails for `kProcFails`); his own attack stopped after it. What an attack
            /// with a cast time or a flight (Exorcism, Hammer of Wrath, Holy Wrath) still has to roll stays armed.
            void Cast(Player& p, uint32 k, uint32 spell, Unit* at, int proc, std::map<std::string, int64>& reads)
            {
                ReadyCast(p, spell);
                ArmSealRolls(p);
                if (proc != kNoProc)
                {
                    ForceProc(p, kRankTwo, proc == kProcLands);
                }
                reads["cast"] = CastAsHandler(&p, spell, at, uint8(k + 1)) ? 1 : 0;
                p.Combat().AttackStop();
                m_rec.Note("step " + U(k + 1) + ": " + U(spell) + " cast, Holy Power " + U(HolyPower(p)) +
                           " right after");
            }

            /// Judgement with a miss forced for its roll (it can no longer be dodged): the answer armed alone, the
            /// answer of the talent's chance armed too (an attack that rolled would land it); whether the cast's roll
            /// took the miss is read.
            void Miss(Player& p, uint32 k, Creature& camel, std::map<std::string, int64>& reads)
            {
                ReadyCast(p, kJudgement);
                DropForced();
                size_t const asked = ForcedOutcomes::LogSize();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Miss);
                ForceProc(p, kRankTwo, true);
                reads["cast"] = CastAsHandler(&p, kJudgement, &camel, uint8(k + 1)) ? 1 : 0;
                reads["missed"] = TookMiss(p, asked) ? 1 : 0;
                DropForced();
                p.Combat().AttackStop();
            }

            /// Whether the cast's roll took the miss armed for it: an ask of his special-hit roll since the log held
            /// `from` asks that the seam answered with a miss.
            static bool TookMiss(Player const& p, size_t from)
            {
                uint64 const mine = p.GetObjectGuid().GetRawValue();
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(from))
                {
                    if (ask.attacker == mine && ask.roll == Combat::ForcedRoll::SpecialHit && ask.answered &&
                        ask.outcome == Combat::ForcedOutcome::Miss)
                    {
                        return true;
                    }
                }
                return false;
            }

            /// The heal logs of Word of Glory by `self` in step k's windows.
            uint32 HealsOf(uint32 k, uint64 self) const
            {
                uint32 count = 0;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == kWordOfGlory && log.caster == self)
                    {
                        ++count;
                    }
                }
                return count;
            }

            /// The spells of the scenario (Spell.dbc). Judgement's own id is the base's kJudgement.
            static constexpr uint32 kTruthJudgement = 31804;
            static constexpr uint32 kExorcism = 879;
            static constexpr uint32 kHolyWrath = 2812;
            static constexpr uint32 kHammerOfWrath = 24275;
            static constexpr uint32 kTemplarsVerdict = 85256;
            static constexpr uint32 kDivineStorm = 53385;
            static constexpr uint32 kInquisition = 84963;
            static constexpr uint32 kWordOfGlory = 85673;
            static constexpr uint32 kZealotry = 85696;
            static constexpr uint32 kRankTwo = 86172;
            static constexpr uint32 kPurpose = 90174;
            static constexpr uint32 kGreatFortitude = 92172;
            /// 86172's chance, the amount of its one dummy effect.
            static constexpr int64 kChance = 15;
            /// The weapon percent of a spend of 3 Holy Power (the 4.3.4 tooltip) and the points a hit may be off the
            /// engine's own reckoning of it.
            static constexpr int32 kPercentThree = 235;
            static constexpr int64 kSlack = 1;
            /// The answers the talent's roll is armed with.
            static constexpr int kNoProc = -1;
            static constexpr int kProcFails = 0;
            static constexpr int kProcLands = 1;
            /// The Camels (the first and its two neighbours), their side offset and the yards the pack is judged to be
            /// within (Divine Storm's 8, the smaller of the two area attacks).
            static constexpr uint32 kCamels = 3;
            static constexpr float kCamelSide = 3.0f;
            static constexpr float kReachYards = 8.0f;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kJudgementStep = 1;
            static constexpr uint32 kExorcismStep = 2;
            static constexpr uint32 kWrathStep = 3;
            static constexpr uint32 kHammerStep = 4;
            static constexpr uint32 kVerdictStep = 5;
            static constexpr uint32 kStormStep = 6;
            static constexpr uint32 kInquisitionStep = 7;
            static constexpr uint32 kDodgeStep = 8;
            static constexpr uint32 kSpentVerdictStep = 9;
            static constexpr uint32 kRolledVerdictStep = 10;
            static constexpr uint32 kSpentInquisitionStep = 11;
            static constexpr uint32 kGloryStep = 12;
            static constexpr uint32 kZealotryStep = 13;
            static constexpr uint32 kIconStep = 14;
            static constexpr uint32 kLastStep = 15;
            static constexpr size_t kSteps = 16;

            bool m_hands = false;
        };
    }

    void RegisterPaladinDivinePurposeScenarios(Runner& r)
    {
        r.Register(new PaladinDivinePurpose());
    }
}
