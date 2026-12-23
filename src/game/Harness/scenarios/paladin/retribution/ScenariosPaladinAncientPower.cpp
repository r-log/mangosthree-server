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
#include "entities/unit/CharmInfo.h"
#include "entities/creature/Pet.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinAncientPower.cpp
 * @brief The scenario of Ancient Power (2081): a stack of 1 percent Strength for each attack of the paladin that deals
 * damage, for each target of an area attack, and for each swing of the Retribution guardian, up to 20 stacks of 30 s.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2081 casts, teaches or puts on him beyond the base prints (the seals, the
        /// auras and what they trigger): Guardian of Ancient Kings (86150) and the Retribution form it casts (86698)
        /// with the spell the form triggers (86760: the client data has no spell of that id, so its entry is `absent`),
        /// the two auras of Ancient Crusader (86701 on him, 86703 on the guardian) and Ancient Power (86700); the
        /// spells he casts (Crusader Strike 35395, Judgement 20271 and Judgement of Truth's hit 31804, Holy Wrath 2812,
        /// Consecration 26573 with the spell that summons its ground 82366 and its tick 81297); the mastery Hand of
        /// Light (76672) with its hit (96172) and the Mastery passive (86474); and what the Retribution tree teaches
        /// with its first talent: Templar's Verdict (85256), Sheath of Light (53503), Two-Handed Weapon
        /// Specialization (20113), Judgements of the Bold (89901, whose mana 89906 each Judgement casts) and
        /// Improved Judgement rank 1 (87174, the talent he learns), as prints.py writes them from the client data.
        /// Every proc-capable one is printed though the scenario learns it by call.
        std::vector<SpellPrint> const& AncientPowerPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 86150: 26 fields, fnv 0eb4e195
{ 86150, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86698: 72 fields, fnv 83203fab
{ 86698, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 46506 }, { "eff0.EffectMiscValue_1", 3158 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 86760 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86760: the client data holds no spell of this id: the Retribution form (86698) names it as the spell its second
// effect triggers.
{ 86760, { { "absent", 1 } } },
// 86701: 26 fields, fnv 9b50fda6
{ 86701, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86703: 26 fields, fnv 9b50fda6
{ 86703, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86700: 26 fields, fnv 6870d2d0
{ 86700, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2812: 49 fields, fnv 68978e38
{ 2812, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 398 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 73 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1070386381 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 26573: 49 fields, fnv cf87320c
{ 26573, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_1", 14 }, { "eff2.EffectTriggerSpell", 82366 }, { "eff2.ImplicitTarget_0", 18 }, { "eff2.EffectIndex", 2 } } },
// 82366: 26 fields, fnv d61bc01c
{ 82366, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 28 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 43499 }, { "eff2.EffectMiscValue_1", 3002 }, { "eff2.EffectRadiusIndex_1", 14 }, { "eff2.ImplicitTarget_0", 18 }, { "eff2.EffectIndex", 2 } } },
// 81297: 26 fields, fnv 7c561fe3
{ 81297, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1021128475 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86474: 26 fields, fnv d7de8265
{ 86474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87174: 26 fields, fnv 371e2cae
{ 87174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2081 `paladin-ancient-power`: a level 85 human paladin who has learned the first talent of the Retribution
         * tree (Improved Judgement rank 1: the tree is his primary one and teaches Templar's Verdict, Crusader Strike's
         * tree and the mastery Hand of Light), taught Guardian of Ancient Kings, Judgement, Holy Wrath, Consecration,
         * Crusader Strike and the Mastery passive, a two-hander in his hands held to one damage, and two Camels: the
         * first three yards ahead, the second at its side (both within 8 yards of him). Ten steps; each acts at its
         * start and reads the stacks of Ancient Power (86700) he holds first, so that the stacks an act left are
         * read at the start of the next step, after the act's own wait (the ticks of an act that need one are in it):
         *  - step 0: Seal of Truth entered, his foes held in combat with him, no victim and nothing selected, Guardian
         *    of Ancient Kings cast as the cast handler makes it (his cooldown, its category's and the global cooldown
         *    off first, his mana full; the form is cast at him, so Spells::SummonsBeforeCaster takes the summon, not
         *    the fallback for a player with no victim and no selection); the form's guardian read (found, Ancient
         *    Crusader 86701 on him, 86703 on the guardian), then ended as a fighter (its stance Passive and its attack
         *    stopped, so that nothing but the steps' swing ever strikes: the stance is the scenario 2080's);
         *  - steps 1 to 8, one attack each: a white swing forced to a plain hit; Crusader Strike; Judgement (the hit of
         *    Judgement of Truth, 31804); Holy Wrath with both Camels in its area; a white swing forced to a dodge;
         *    Seal of Truth's extra hit (42463), cast as the seal's proc casts it (triggered by the seal's aura); the
         *    ground of Consecration (a step of 3.5 s, for its ticks); a swing of the guardian forced to a plain hit;
         *  - step 9: 21 white swings forced to plain hits, and the stacks and the time left of the holder read at the
         *    act.
         * Every roll of an attack is a plain hit (ArmSealRolls: a hit, no block, no crit, and the magic rolls of Holy
         * Wrath and the ticks), so that the line is the count of events: each attack that dealt damage gave a stack,
         * each target of Holy Wrath one, and nothing else: not the swing that was dodged, not Seal of Truth's extra
         * hit (a seal's proc starts no procs), not Hand of Light's hit (the mastery's, the same), not Judgement's own
         * cast (no damage) and not Consecration's tick (81297, which starts procs and which the check-proc row
         * drops). Every hit that must have happened is read from its damage logs, so that a miss reads INVALID.
         *
         * `ancientPower`: `stacks=<after each of the eight attacks>,cap=<the stacks>/<the milliseconds left>` (one
         * line). OK at `stacks=1/2/3/5/5/5/5/6,cap=20/30000` (the white swing 1, Crusader Strike 2, Judgement 3, Holy
         * Wrath's two Camels 5, the dodge, the extra hit, the tick 5, the guardian's swing 6; after 21 more swings the
         * stacks stop at 20 and the holder reads its 30 s: no clock runs between the last cast and the read, so
         * 30000 shows the cap and a holder just cast, not that a stack at the cap renewed the time). At the W3 master
         * the form casts neither Ancient Crusader nor gives a stack (BUG): `stacks=0/0/0/0/0/0/0/0,cap=0/0`. INVALID
         * when the spellbook refuses a cast, a hit that must have landed has no damage log (a miss, or the Camels were
         * not both in the area), the dodge was not forced or the stage did not hold; a stack that stood before the
         * first attack, or no Ancient Crusader on him, moves the line (BUG), it is not invalid.
         */
        class PaladinAncientPower : public PaladinSealScenario
        {
        public:
            PaladinAncientPower() : PaladinSealScenario("paladin-ancient-power", 2081, "ancientPower") {}

        protected:
            /// The spells his stage teaches: the form's, his casts and the Mastery passive (Hand of Light is nothing
            /// without it); Crusader Strike comes with the tree and is listed for the stage that has not taught it.
            std::vector<uint32> KitSpells() const override
            {
                return Appended(RetMasteryKit(), { kGuardian, kCrusaderStrike, kJudgement, kHolyWrath, kConsecration });
            }

            /// Improved Judgement rank 1: the first talent of the tree names Retribution his primary tree.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents({ 87174 }); }

            /// The second Camel, at the first one's side.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kCamelSide } };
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

            std::vector<SpellPrint> Prints() const override { return AncientPowerPrints(); }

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
                std::map<std::string, int64>& reads = st.seen[k].reads;
                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    camels.push_back(Get(guid));
                }
                if (k > kSetupStep)
                {
                    reads["before"] = int64(Stacks(*p));
                }
                DropForced();
                camel->SetHealth(camel->GetMaxHealth());
                HoldWeaponDamage(*p);

                switch (k)
                {
                    case kSetupStep:
                        Setup(reads, *p, camels);
                        break;
                    case kWhiteStep:
                        WhiteHit(*p, *camel);
                        break;
                    case kStrikeStep:
                        reads["cast"] = Cast(*p, kCrusaderStrike, camel, k);
                        break;
                    case kJudgementStep:
                        reads["cast"] = Cast(*p, kJudgement, camel, k);
                        break;
                    case kWrathStep:
                        reads["pack"] = int64(CamelPack(*p, camels, kCamels, kReachYards));
                        reads["cast"] = Cast(*p, kHolyWrath, p, k);
                        break;
                    case kDodgeStep:
                    {
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Dodge);
                        SwingRead const swing = StrikeRead(*p, camel);
                        reads["dodged"] = swing.answered && swing.forced == Combat::ForcedOutcome::Dodge &&
                                          swing.damage == 0 ? 1 : 0;
                        break;
                    }
                    case kExtraHitStep:
                    {
                        SpellAuraHolder* seal = p->Auras().GetSpellAuraHolder(kSealOfTruth);
                        Aura* sealAura = seal ? seal->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                        reads["seal"] = sealAura ? 1 : 0;
                        ArmSealRolls(*p);
                        p->CastSpell(camel, kExtraHit, true, NULL, sealAura);
                        break;
                    }
                    case kGroundStep:
                        reads["pack"] = int64(CamelPack(*p, camels, kCamels, kReachYards));
                        reads["cast"] = Cast(*p, kConsecration, p, k);
                        break;
                    case kGuardianStep:
                        GuardianSwing(reads, *p, *camel);
                        break;
                    case kManyStep:
                        for (uint32 swing = 0; swing < kManySwings; ++swing)
                        {
                            camel->SetHealth(camel->GetMaxHealth());
                            WhiteHit(*p, *camel);
                        }
                        if (SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kAncientPower, p->GetObjectGuid()))
                        {
                            reads["cap"] = int64(holder->GetStackAmount());
                            reads["left"] = int64(holder->GetAuraDuration());
                        }
                        else
                        {
                            reads["cap"] = 0;
                            reads["left"] = 0;
                        }
                        break;
                    default:
                        break;
                }
                DropForced();
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || st.targets.size() < kCamels)
                {
                    return "INVALID(his two-hander did not hold or a Camel was not spawned; the notes name which)";
                }
                std::string const invalid = WhyInvalid(st);
                if (!invalid.empty())
                {
                    return "INVALID(" + invalid + ")";
                }

                std::string stacks;
                for (uint32 attack = 0; attack < kAttacks; ++attack)
                {
                    stacks += (attack ? "/" : "") + std::to_string(Kept(st, kWhiteStep + attack + 1, "before"));
                }
                std::string const value = "stacks=" + stacks + ",cap=" + std::to_string(Kept(st, kManyStep, "cap")) +
                                          "/" + std::to_string(Kept(st, kManyStep, "left"));
                bool const ok = value == kWanted;
                std::string const detail =
                    "each attack of his that dealt damage gave a stack of Ancient Power (the white swing, Crusader "
                    "Strike, Judgement's hit, each Camel Holy Wrath hit), and so did the guardian's swing; the "
                    "dodge, Seal of Truth's extra hit, Consecration's tick and Hand of Light's hit gave none, and 21 "
                    "more swings stopped at 20 stacks, the holder at its 30 s; Ancient Crusader on him: " +
                    std::string(Word(Kept(st, kSetupStep, "aura") == 1)) + ", on the guardian: " +
                    Word(Kept(st, kSetupStep, "gaura") == 1) + ", the guardian's swing dealt " +
                    std::to_string(Kept(st, kGuardianStep, "dealt")) + " to the Camel";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The stacks of his Ancient Power; 0 when he holds none.
            static uint32 Stacks(Player& p) { return StacksOf(p, p, kAncientPower); }

            /// Ready `spell`, arm every roll as a plain hit, cast it as the cast handler makes it at `target`; 1.
            int64 Cast(Player& p, uint32 spell, Unit* target, uint32 k)
            {
                ReadyCast(p, spell);
                ArmSealRolls(p);
                CastAsHandler(&p, spell, target, uint8(k + 1));
                return 1;
            }

            /// Step 0: Seal of Truth, his foes, the form and the guardian read.
            void Setup(std::map<std::string, int64>& reads, Player& p, std::vector<Creature*> const& camels)
            {
                for (Creature* each : camels)
                {
                    if (each)
                    {
                        StagedMeleeServices::NoArmor(*each);
                    }
                }
                CamelPack(p, camels, kCamels, kReachYards);
                SealsOff(p);
                reads["sealed"] = EnterSeal(p, kSealOfTruth) ? 1 : 0;
                p.Combat().AttackStop();
                p.SetSelectionGuid(ObjectGuid());
                reads["victim"] = p.getVictim() ? 1 : 0;
                ReadyAgain(p, kGuardian);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                CastAsHandler(&p, kGuardian, &p, uint8(kSetupStep + 1));
                reads["form"] = Holds(&p, kForm);
                reads["aura"] = Holds(&p, kPaladinAura);
                GuardianRead const guardian = GuardianOf(p, kCreature);
                reads["guardian"] = guardian.guardian ? 1 : 0;
                reads["gaura"] = Holds(guardian.guardian, kGuardianAura);
                if (guardian.guardian)
                {
                    if (CharmInfo* charm = guardian.guardian->GetCharmInfo())
                    {
                        charm->SetReactState(REACT_PASSIVE);
                    }
                    guardian.guardian->Combat().AttackStop();
                }
                m_rec.Note(std::string("seal: ") + Word(reads["sealed"] == 1) + ", the form: " +
                           Word(reads["form"] == 1) + ", Ancient Crusader on him: " + Word(reads["aura"] == 1) +
                           ", the guardian: " + (guardian.guardian ? "found" : "not found") + " with its own aura: " +
                           Word(reads["gaura"] == 1) + ", his victim: " + Word(reads["victim"] == 1));
            }

            /// Step 8: the guardian's swing at the Camel forced to a plain hit; the health the Camel lost to it.
            void GuardianSwing(std::map<std::string, int64>& reads, Player& p, Creature& camel)
            {
                Pet* guardian = GuardianOf(p, kCreature).guardian;
                reads["swung"] = guardian ? 1 : 0;
                reads["dealt"] = 0;
                if (!guardian)
                {
                    m_rec.Note("the guardian was not found: no swing");
                    return;
                }
                StagedMeleeServices::NoArmor(camel);
                Force(*guardian, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                uint32 const before = camel.GetHealth();
                guardian->Combat().AttackerStateUpdate(&camel, BASE_ATTACK);
                guardian->Combat().AttackStop();
                reads["dealt"] = int64(before) - int64(camel.GetHealth());
                m_rec.Note("the guardian's swing: " + std::string(reads["dealt"] > 0 ? "dealt damage" : "dealt none"));
            }

            /// What makes the line meaningless, as the text of an INVALID verdict; empty when the stage held and every
            /// attack the line counts happened. A stack that stood before the first attack, or no guardian or no
            /// Ancient Crusader, is the line's (BUG), not invalid.
            std::string WhyInvalid(St const& st) const
            {
                if (Kept(st, kSetupStep, "sealed") != 1 || Kept(st, kSetupStep, "victim") != 0)
                {
                    return "Seal of Truth did not stand or he had a victim before the form; the notes name which";
                }
                for (std::pair<uint32, uint32> const& cast : { std::make_pair(kSetupStep, kGuardian),
                                                                std::make_pair(kStrikeStep, kCrusaderStrike),
                                                                std::make_pair(kJudgementStep, kJudgement),
                                                                std::make_pair(kWrathStep, kHolyWrath),
                                                                std::make_pair(kGroundStep, kConsecration) })
                {
                    if (CastFailedResult(cast.first, cast.second) != -1)
                    {
                        return "the spellbook refused " + U(cast.second) + " at step " + U(cast.first + 1);
                    }
                }
                if (Kept(st, kStrikeStep, "before") < 0 || Kept(st, kManyStep, "before") < 0)
                {
                    return "a step did not read his stacks";
                }
                if (HitLogs(kStrikeStep, kCrusaderStrike).empty() || HitLogs(kJudgementStep, kJudgementHit).empty())
                {
                    return "Crusader Strike or Judgement of Truth's hit has no damage log (a miss?)";
                }
                if (Kept(st, kWrathStep, "pack") != int64(kCamels) || HitLogs(kWrathStep, kHolyWrath).size() != kCamels)
                {
                    return "Holy Wrath did not strike both Camels: " + std::to_string(Kept(st, kWrathStep, "pack")) +
                           " within reach, " + U(uint32(HitLogs(kWrathStep, kHolyWrath).size())) + " damage logs";
                }
                if (Kept(st, kDodgeStep, "dodged") != 1)
                {
                    return "the white swing of the dodge step was not forced to a dodge, or it dealt damage";
                }
                if (Kept(st, kExtraHitStep, "seal") != 1 || HitLogs(kExtraHitStep, kExtraHit).empty())
                {
                    return "Seal of Truth's extra hit was not cast (no seal aura) or has no damage log";
                }
                if (Kept(st, kGroundStep, "pack") != int64(kCamels) || HitLogs(kGroundStep, kTick).empty())
                {
                    return "Consecration's tick has no damage log: " + std::to_string(Kept(st, kGroundStep, "pack")) +
                           " Camels within reach";
                }
                return std::string();
            }

            /// The spells his stage teaches and casts.
            static constexpr uint32 kGuardian = 86150;
            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kHolyWrath = 2812;
            static constexpr uint32 kConsecration = 26573;
            /// Judgement of Truth's hit (the damage of a Judgement under Seal of Truth), Seal of Truth's extra hit,
            /// Consecration's tick, the form, Ancient Crusader of the paladin and of the guardian, Ancient Power; and
            /// the creature the form summons.
            static constexpr uint32 kJudgementHit = 31804;
            static constexpr uint32 kExtraHit = 42463;
            static constexpr uint32 kTick = 81297;
            static constexpr uint32 kForm = 86698;
            static constexpr uint32 kPaladinAura = 86701;
            static constexpr uint32 kGuardianAura = 86703;
            static constexpr uint32 kAncientPower = 86700;
            static constexpr uint32 kCreature = 46506;
            /// The second Camel's yards to the side of the first, and the yards within which both are in reach of the
            /// area attacks (Holy Wrath's radius is 10, Consecration's 8).
            static constexpr float kCamelSide = 2.5f;
            static constexpr float kReachYards = 8.0f;
            static constexpr size_t kCamels = 2;
            /// The steps: the setup, the eight attacks and the 21 swings.
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kWhiteStep = 1;
            static constexpr uint32 kStrikeStep = 2;
            static constexpr uint32 kJudgementStep = 3;
            static constexpr uint32 kWrathStep = 4;
            static constexpr uint32 kDodgeStep = 5;
            static constexpr uint32 kExtraHitStep = 6;
            static constexpr uint32 kGroundStep = 7;
            static constexpr uint32 kGuardianStep = 8;
            static constexpr uint32 kManyStep = 9;
            static constexpr uint32 kAttacks = 8;
            static constexpr uint32 kManySwings = 21;
            static constexpr size_t kSteps = 10;
            static constexpr uint32 kStepMs[kSteps] = { 2500, 2500, 2500, 2500, 2500, 2500, 2500, 3500, 2500, 2500 };

            /// The line the head reads.
            static constexpr char const* kWanted = "stacks=1/2/3/5/5/5/5/6,cap=20/30000";

            bool m_hands = false;
        };
    }

    void RegisterPaladinAncientPowerScenarios(Runner& r)
    {
        r.Register(new PaladinAncientPower());
    }
}
