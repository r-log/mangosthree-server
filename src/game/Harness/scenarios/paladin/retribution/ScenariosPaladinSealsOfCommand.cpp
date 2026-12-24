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

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinSealsOfCommand.cpp
 * @brief The scenario of Seals of Command (2086): the strike (20424) it adds to each strike of Seal of Truth, Seal of
 * Righteousness and Seal of Justice, a judgement's included, none under Seal of Insight, and the strike of Seal of
 * Righteousness that hits every enemy within melee range.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2086 casts, puts on him or reaches beyond the base prints (the seals, the
        /// auras and what they trigger): Seals of Command (85126) and its strike (20424), Seal of Righteousness' area
        /// strike (101423), Crusader Strike (35395), Judgement (20271) and the three it casts (Judgement of Truth
        /// 31804, of Righteousness 20187, of Justice and Insight 54158), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& SealsOfCommandPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 85126: 49 fields, fnv 7662ab4f
{ 85126, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.EffectTriggerSpell", 20424 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20424: 26 fields, fnv 13f257f1
{ 20424, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 101423: 26 fields, fnv 35998e84
{ 101423, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20187: 49 fields, fnv 9cdb474d
{ 20187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050924810 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 108 }, { "eff2.EffectBonusCoefficient", 1030590824 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1099956224 }, { "eff2.EffectIndex", 2 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2086 `paladin-seals-of-command`: a level 85 human paladin with no talents who holds Seals of Command (85126,
         * put on him by call, he its caster: a tier 3 talent, which the stage cannot learn), taught Crusader Strike
         * and Judgement, a two-hander (3.6 s) in his hands held to one damage, and four Camels within 8 yards of
         * him (the first three yards ahead, two at its sides and one six yards behind him, nine from the first).
         * Fourteen steps 2.5 s apart, each acting at its start; step 0 puts the talent on him, steps 1 to 12 go under
         * Seal of Truth, of Righteousness, of Justice and of Insight in turn (the seal entered by its spell at the
         * first step of its three, the old one taken off), a pack of one Camel (the others made unattackable) and
         * every roll of the attack and of what it starts made a plain hit (ArmSealRolls and more sets: the area
         * strike rolls for each Camel), the Camels' Censure taken off before each act:
         *  - the first step of a seal: one white swing; the second: Crusader Strike; the third: Judgement (20271, cast
         *    as the cast handler makes it: its judgement hit, the seal's, is what the seals see);
         *  - step 13: Seal of Righteousness entered again, a pack of four Camels, one white swing.
         * Each strike of Seals of Command is read from its damage log (20424: an amount of 7 percent of his held weapon
         * hit, `int32(CalculateDamage x 0.07)` at the act, one point either side, no crit) and counted for the step.
         * The seals' own strikes are the premise of a step and are counted too: the stacks of Censure the Camel holds
         * after the act (Truth: one for each strike), the damage logs of Seal of Righteousness' strike (25742, or the
         * area strike 101423 for the pack of one) and Seal of Justice's (20170). The step's trigger count is the
         * seal's own strike count: one for a swing and Crusader Strike under Truth, Righteousness and Justice; one for
         * Judgement under Truth (Judgement of Truth 31804) and Justice (54158); none for Judgement under
         * Righteousness (its judgement hit 20187 is a Holy spell and Seal of Righteousness' proc row asks the
         * Physical school alone, SpellMgr::IsSpellProcEventCanTriggeredBy) and none under Insight.
         *
         * `sealsOfCommand`: `strikes=<swing>/<Crusader Strike>/<Judgement>` of each seal, joined by `+` in the order
         * Truth, Righteousness, Justice, Insight, `dmg=<exact, none, or the first amount off and the one wanted>`,
         * `area=<101423 logs>/<20424 logs>/<25742 logs>` of step 13. OK at
         * `strikes=1/1/1+1/1/0+1/1/1+0/0/0,dmg=exact,area=4/4/0` (one line): one strike of the talent for each
         * strike of the seal, a judgement's included, none under Insight, and Seal of Righteousness casts its area
         * strike on each of four Camels and not its single one, each Camel the area strike hits taking one strike of
         * the talent. The fourth Camel is within 8 yards of him and beyond 8
         * of the victim: an area strike centred on the victim would read 3 hits, not 4. At the W3 master (no row on
         * 85126) the talent adds nothing: its first effect, a proc-trigger-spell aura of 20424, has the class mask
         * [8,0,0], which none of the stage's attacks holds (word 0 bit 3 of family 10 is Retribution Aura's alone,
         * beside two placeholders), and a swing (0x4) is outside its proc flags 69968; Seal of Righteousness strikes
         * the one Camel:
         * `strikes=0/0/0+0/0/0+0/0/0+0/0/0,dmg=none,area=0/0/1` (BUG). INVALID when a seal did not strike as the stage
         * needs it, the pack was not as big as the step asks, or the spellbook refused a cast.
         */
        class PaladinSealsOfCommand : public PaladinSealScenario
        {
        public:
            PaladinSealsOfCommand() : PaladinSealScenario("paladin-seals-of-command", 2086, "sealsOfCommand") {}

        protected:
            /// Crusader Strike and Judgement: his stage teaches them. The seal strikes of Insight's heal reach him.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike, kJudgement }; }

            /// Seal of Insight's proc heals him.
            bool Heals() const override { return true; }

            /// The three Camels after the first: two at its sides, and one on his line behind him (kCamelBehind from
            /// the first Camel: six yards behind him and nine from the first, so within 8 yards of him and beyond 8 of
            /// it).
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kCamelSide }, { 0.0f, -kCamelSide }, { -kCamelBehind, 0.0f } };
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

            std::vector<SpellPrint> Prints() const override { return SealsOfCommandPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act (the swing's, the cast's, the seal's own spells' and the talent's) was made
                    // by its read, 300 ms after it: what is left armed is dropped
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kSetupStep)
                {
                    SealsOff(*p);
                    PutAura(p, kSealsOfCommand, p);
                    reads["talent"] = Holds(p, kSealsOfCommand);
                    HoldWeaponDamage(*p);
                    return;
                }

                bool const area = k == kAreaStep;
                uint32 const seal = area ? kSeals[kRighteousnessIndex] : kSeals[(k - 1) / kAttacks];
                uint32 const attack = area ? kSwing : (k - 1) % kAttacks;
                if (attack == kSwing)
                {
                    SealsOff(*p);
                    reads["seal"] = EnterSeal(*p, seal) ? 1 : 0;
                }

                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    Creature* foe = Get(guid);
                    camels.push_back(foe);
                    if (foe)
                    {
                        // a maximum no hit of the scenario empties; no Censure of an earlier step on any Camel
                        foe->SetMaxHealth(kCamelHealth);
                        foe->Auras().RemoveAurasDueToSpell(kCensure);
                    }
                }
                reads["pack"] = int64(CamelPack(*p, camels, area ? kAreaPack : 1, kReachYards));
                // the Camel behind him stands beyond 8 yards of the victim: a centre on the victim would miss it
                reads["away"] = camels.size() > kBehindIndex && camels[kBehindIndex] &&
                                camels[kBehindIndex]->Where().DistanceTo(camel->Where()) > kReachYards ? 1 : 0;
                reads["held"] = int64(HoldWeaponDamage(*p));
                // the strike's damage the effect reckons (Spell::EffectWeaponDmg): the held hit at 7 percent, cut
                reads["want"] = int64(int32(float(p->Combat().CalculateDamage(BASE_ATTACK, false)) *
                                            (float(kStrikePercent) / 100.0f)));
                SetHolyPower(*p, 0);
                ArmPlenty(*p);
                if (attack == kSwing)
                {
                    reads["cast"] = 1;
                    Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    StrikeAt(*p, camel);
                }
                else
                {
                    uint32 const spell = attack == kStrike ? kCrusaderStrike : kJudgement;
                    ReadyCast(*p, spell);
                    reads["cast"] = CastAsHandler(p, spell, camel, uint8(k + 1)) ? 1 : 0;
                }
                p->Combat().AttackStop();
                reads["stacks"] = int64(StacksOf(*p, *camel, kCensure));
                m_rec.Note("step " + U(k) + ": seal " + U(seal) + ", " + AttackName(attack) + ", " +
                           U(uint32(reads["pack"])) + " Camels in the pack, held weapon hit " +
                           U(uint32(reads["held"])) + ", the strike of the talent wanted at " +
                           U(uint32(reads["want"])) + ", Censure stacks after it " + U(uint32(reads["stacks"])));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || Kept(st, kSetupStep, "talent") != 1)
                {
                    return "INVALID(his two-hander or Seals of Command did not hold; the notes name which)";
                }

                std::string strikes;
                std::string dmg = "none";
                bool counts = true;
                bool amounts = true;
                bool landed = false;
                for (uint32 i = 0; i < kSealCount; ++i)
                {
                    strikes += i ? "+" : "";
                    for (uint32 a = 0; a < kAttacks; ++a)
                    {
                        uint32 const k = 1 + i * kAttacks + a;
                        std::string const problem = Premise(st, k, i, a);
                        if (!problem.empty())
                        {
                            return "INVALID(" + problem + ")";
                        }
                        std::vector<HitLog> const logs = HitLogs(k, kStrikeOfTalent);
                        counts = counts && logs.size() == kTriggers[i][a];
                        strikes += (a ? "/" : "") + U(uint32(logs.size()));
                        CheckAmounts(logs, Kept(st, k, "want"), amounts, dmg, landed);
                    }
                }
                std::vector<HitLog> const areaLogs = HitLogs(kAreaStep, kStrikeOfTalent);
                size_t const areaHits = HitAmounts(kAreaStep, kAreaStrike).size();
                size_t const singleHits = HitAmounts(kAreaStep, kSingleStrike).size();
                std::string const problem = AreaPremise(st);
                if (!problem.empty())
                {
                    return "INVALID(" + problem + ")";
                }
                CheckAmounts(areaLogs, Kept(st, kAreaStep, "want"), amounts, dmg, landed);
                std::string const areaText = U(uint32(areaHits)) + "/" + U(uint32(areaLogs.size())) + "/" +
                                             U(uint32(singleHits));
                std::string const value = "strikes=" + strikes + ",dmg=" + (landed && amounts ? "exact" : dmg) +
                                          ",area=" + areaText;
                bool const ok = counts && amounts && landed && areaHits == kAreaPack && areaLogs.size() == kAreaPack &&
                                singleHits == 0;
                std::string const detail =
                    "every strike of Seal of Truth, Seal of Righteousness and Seal of Justice, a judgement's "
                    "included, brings one strike of Seals of Command, 7 percent of his weapon hit as Holy damage, and "
                    "none comes under Seal of Insight; Seal of Righteousness casts its area strike on each of the "
                    "four Camels in melee range, the one behind him included, and not the single one, and each of "
                    "the four takes a strike of Seals of Command";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The attacks of a seal's three steps, in order.
            static constexpr uint32 kSwing = 0;
            static constexpr uint32 kStrike = 1;
            static constexpr uint32 kJudge = 2;
            static constexpr uint32 kAttacks = 3;

            static char const* AttackName(uint32 attack)
            {
                return attack == kSwing ? "a white swing" : attack == kStrike ? "Crusader Strike" : "Judgement";
            }

            /// Every roll of the cast and of what it starts made a plain hit: ArmSealRolls' sets and two more times as
            /// many melee ones (the area strike rolls its hit and its crit for each of four Camels, the talent's
            /// strike for the one).
            static void ArmPlenty(Player& p)
            {
                ArmSealRolls(p);
                for (uint32 set = 0; set < 2 * kRollSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            /// What the stage of step k, under seal index `i` and attack `a`, must have held for the line to mean
            /// anything: the seal entered, the cast taken, the Camels in their pack, the judgement landed and the
            /// seal's own strikes as many as the line expects; empty when it held, else what did not.
            std::string Premise(St const& st, uint32 k, uint32 i, uint32 a) const
            {
                if (a == kSwing && Kept(st, k, "seal") != 1)
                {
                    return "seal " + U(kSeals[i]) + " was not held at step " + U(k);
                }
                if (Kept(st, k, "cast") == 0 || Kept(st, k, "pack") != 1)
                {
                    return "the spellbook refused the attack of step " + U(k) + " or its pack was not one Camel";
                }
                if (a != kSwing)
                {
                    uint32 const spell = a == kStrike ? kCrusaderStrike : kJudgement;
                    if (CastFailedResult(k, spell) != -1)
                    {
                        return "the cast of step " + U(k) + " was refused: " +
                               RefusalName(CastFailedResult(k, spell));
                    }
                }
                if (a == kJudge && HitAmounts(k, kJudgementHits[i]).size() != 1)
                {
                    return "Judgement of step " + U(k) + " cast no judgement hit " + U(kJudgementHits[i]) + " once";
                }
                int64 const own = SealStrikes(st, k, i);
                if (own >= 0 && own != int64(kTriggers[i][a]))
                {
                    return "the seal struck " + std::to_string(own) + " times at step " + U(k) + ", the line needs " +
                           U(kTriggers[i][a]);
                }
                return std::string();
            }

            /// The strikes the seal of index `i` made in step k, read from what they leave: the stacks of Censure
            /// (Truth), the damage logs of its strike or its area strike (Righteousness) and of its strike (Justice);
            /// -1 for Insight, whose proc is no strike.
            int64 SealStrikes(St const& st, uint32 k, uint32 i) const
            {
                switch (i)
                {
                    case kTruthIndex:
                        return Kept(st, k, "stacks");
                    case kRighteousnessIndex:
                        return int64(HitAmounts(k, kSingleStrike).size() + HitAmounts(k, kAreaStrike).size());
                    case kJusticeIndex:
                        return int64(HitAmounts(k, kJusticeStrike).size());
                    default:
                        return -1;
                }
            }

            /// The premise of step 13: Seal of Righteousness entered, the cast taken, the pack of four stood within 8
            /// yards of him and its fourth Camel beyond 8 yards of the victim. The line then tells the area strike's
            /// centre: his place reads 4 hits, the victim's 3. That each Camel was struck is the line's own count.
            std::string AreaPremise(St const& st) const
            {
                if (Kept(st, kAreaStep, "seal") != 1 || Kept(st, kAreaStep, "cast") == 0 ||
                    Kept(st, kAreaStep, "pack") != int64(kAreaPack) || Kept(st, kAreaStep, "away") != 1)
                {
                    return "Seal of Righteousness or the pack of " + U(kAreaPack) + " Camels did not hold at step " +
                           U(kAreaStep) + ": " + std::to_string(Kept(st, kAreaStep, "pack")) + " within reach, the " +
                           "fourth " + (Kept(st, kAreaStep, "away") == 1 ? "beyond" : "within") +
                           " 8 yards of the victim";
                }
                return std::string();
            }

            /// Each log of the talent's strike against the amount wanted: a plain hit within a point of it; `amounts`
            /// falls with the first one that is not, `dmg` then names it and the amount wanted, `landed` holds once a
            /// log was seen.
            static void CheckAmounts(std::vector<HitLog> const& logs, int64 want, bool& amounts, std::string& dmg,
                                     bool& landed)
            {
                for (HitLog const& log : logs)
                {
                    landed = true;
                    bool const fits = !log.crit && !log.absorb && !log.resist &&
                                      std::llabs(int64(log.damage) - want) <= kSlack;
                    if (!fits && amounts)
                    {
                        dmg = U(log.damage) + "of" + std::to_string(want);
                    }
                    amounts = amounts && fits;
                }
            }

            /// Seals of Command (85126) and its strike (20424: a weapon-percent hit, 7 percent).
            static constexpr uint32 kSealsOfCommand = 85126;
            static constexpr uint32 kStrikeOfTalent = 20424;
            static constexpr int32 kStrikePercent = 7;
            /// Seal of Righteousness' strike of the one victim, its area strike with the talent, and Seal of Justice's.
            static constexpr uint32 kSingleStrike = 25742;
            static constexpr uint32 kAreaStrike = 101423;
            static constexpr uint32 kJusticeStrike = 20170;
            static constexpr uint32 kCrusaderStrike = 35395;
            /// The judgement hit each seal's Judgement casts: Truth's, Righteousness', Justice's and Insight's.
            static constexpr uint32 kJudgementHits[4] = { 31804, 20187, 54158, 54158 };
            /// The seals, in the order of the line; the index of each.
            static constexpr uint32 kSealCount = 4;
            static constexpr uint32 kSeals[kSealCount] =
            {
                kSealOfTruth, kSealOfRighteousness, kSealOfJustice, kSealOfInsight
            };
            static constexpr uint32 kTruthIndex = 0;
            static constexpr uint32 kRighteousnessIndex = 1;
            static constexpr uint32 kJusticeIndex = 2;
            /// The strikes of the talent a seal's swing, Crusader Strike and Judgement each give (the line's OK).
            static constexpr size_t kTriggers[kSealCount][kAttacks] =
            {
                { 1, 1, 1 }, { 1, 1, 0 }, { 1, 1, 1 }, { 0, 0, 0 }
            };
            /// The Camels: the places of the three after the first (the sides, and nine yards behind the first), the
            /// reach of the area strike in yards, the pack of step 13 and the health each is given.
            static constexpr float kCamelSide = 2.5f;
            static constexpr float kCamelBehind = 9.0f;
            static constexpr size_t kBehindIndex = 3;
            static constexpr float kReachYards = 8.0f;
            static constexpr uint32 kAreaPack = 4;
            static constexpr uint32 kCamelHealth = 3000000;
            /// The points a strike may be off the engine's own reckoning of it.
            static constexpr int64 kSlack = 1;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kAreaStep = 13;
            static constexpr size_t kSteps = 14;

            bool m_hands = false;
        };
    }

    void RegisterPaladinSealsOfCommandScenarios(Runner& r)
    {
        r.Register(new PaladinSealsOfCommand());
    }
}
