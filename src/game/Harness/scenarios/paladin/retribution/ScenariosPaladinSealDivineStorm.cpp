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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinSealDivineStorm.cpp
 * @brief The scenario of Seal of Righteousness under Divine Storm (2164): the seal strikes and the strikes of Seals of
 * Command that a Divine Storm and a Crusader Strike bring on three enemies within melee range.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2164 casts, learns or puts on him beyond the base prints: Divine Storm
        /// (53385) and what scenario 2075 stages with it, Seals of Command (85126) and its strike (20424), Seal of
        /// Righteousness' area strike (101423), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& SealDivineStormPrints()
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
// 85126: 49 fields, fnv 7662ab4f
{ 85126, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.EffectTriggerSpell", 20424 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20424: 26 fields, fnv 13f257f1
{ 20424, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 101423: 26 fields, fnv 35998e84
{ 101423, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2164 `paladin-seal-divine-storm`: a level 85 human paladin who has learned the Retribution path (RetPath)
         * and Divine Storm, a two-hander (3.6 s) in his hands held to one damage, Seal of Righteousness on him, and
         * three Camels within 8 yards of him (the first three yards ahead, the others at its two sides). Four steps
         * 2.5 s apart, each of the first three acting at its start: every roll of the act made a plain hit (the rolls
         * of the strikes the seal makes for each Camel too), his own attack stopped after it so that no white swing
         * stands in the step's windows, and
         *  - step 0: Seals of Command (85126, put on him by call) held, Divine Storm cast as the cast handler makes it;
         *  - step 1: Seals of Command held, Crusader Strike cast at the first Camel;
         *  - step 2: Seals of Command taken off him, Divine Storm cast again.
         * Each step is counted from its damage logs, over all three Camels: the strikes of the seal (25742 and the area
         * strike 101423) and the strikes of Seals of Command (20424). The attack's own hits are the premise of the
         * step: Divine Storm must have hit all three, Crusader Strike the one.
         *
         * `sealDivineStorm`: `storm=<seal strikes>/<20424>,strike=<seal strikes>/<20424>,plain=<seal strikes>/<20424>`
         * of the three steps. OK at `storm=3/3,strike=3/3,plain=3/0` (one line): each enemy Divine Storm hits takes the
         * seal's strike of the one victim once, with the talent or without, and one strike of the talent; Crusader
         * Strike, the attack of one victim, brings one area strike that hits each of the three Camels and one strike of
         * the talent for each. At the master that holds the area strike for each Divine Storm hit it reads
         * `storm=9/3,strike=3/1,plain=3/0` (BUG). INVALID when a seal or the talent was not held as the step needs it,
         * the pack was not three Camels in reach, the spellbook refused a cast or the attack did not hit as many as
         * the step expects.
         */
        class PaladinSealDivineStorm : public PaladinSealScenario
        {
        public:
            PaladinSealDivineStorm() : PaladinSealScenario("paladin-seal-divine-storm", 2164, "sealDivineStorm") {}

        protected:
            /// Crusader Strike: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike }; }

            /// The path's ranks, then Divine Storm (tier 2: ten points in the tree before it).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(RetPath(), { kDivineStorm }));
            }

            /// Divine Storm heals him too, for a share of its damage.
            bool Heals() const override { return true; }

            /// The two Camels after the first, at its two sides.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kCamelSide }, { 0.0f, -kCamelSide } };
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

            std::vector<SpellPrint> Prints() const override { return SealDivineStormPrints(); }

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
                    Creature* foe = Get(guid);
                    camels.push_back(foe);
                    if (foe)
                    {
                        // a maximum no hit of the scenario empties
                        foe->SetMaxHealth(kCamelHealth);
                    }
                }
                SealsOff(*p);
                reads["seal"] = EnterSeal(*p, kSealOfRighteousness) ? 1 : 0;
                p->Auras().RemoveAurasDueToSpell(kSealsOfCommand);
                if (kTalented[k])
                {
                    PutAura(p, kSealsOfCommand, p);
                }
                reads["talent"] = Holds(p, kSealsOfCommand);
                reads["pack"] = int64(CamelPack(*p, camels, kPack, kReachYards));
                reads["held"] = int64(HoldWeaponDamage(*p));
                SetHolyPower(*p, 0);
                ArmPlenty(*p);
                uint32 const spell = kSpells[k];
                ReadyCast(*p, spell);
                Unit* target = camel;
                if (spell == kDivineStorm)
                {
                    target = p;
                }
                reads["cast"] = CastAsHandler(p, spell, target, uint8(k + 1)) ? 1 : 0;
                DropForced();
                p->Combat().AttackStop();
                m_rec.Note("step " + U(k) + ": spell " + U(spell) + ", the talent " + (kTalented[k] ? "held" : "off") +
                           ", " + U(uint32(reads["pack"])) + " Camels within " + U(uint32(kReachYards)) +
                           " yards, the cast " + (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || st.targets.size() < kPack)
                {
                    return "INVALID(his two-hander did not hold or a Camel was not spawned; the notes name which)";
                }

                std::string line;
                bool ok = true;
                for (uint32 k = 0; k < kCasts; ++k)
                {
                    if (Kept(st, k, "seal") != 1 || Kept(st, k, "talent") != (kTalented[k] ? 1 : 0) ||
                        Kept(st, k, "pack") != int64(kPack) || Kept(st, k, "cast") == 0)
                    {
                        return "INVALID(the seal, the talent, the pack of " + U(kPack) + " Camels or the cast did not "
                               "hold at step " + U(k) + ")";
                    }
                    size_t const hits = HitLogs(k, kSpells[k]).size();
                    if (hits != kHits[k])
                    {
                        return "INVALID(the attack of step " + U(k) + " hit " + U(uint32(hits)) + " Camels, not " +
                               U(uint32(kHits[k])) + ")";
                    }
                    size_t const strikes = HitLogs(k, kSingleStrike).size() + HitLogs(k, kAreaStrike).size();
                    size_t const talent = HitLogs(k, kTalentStrike).size();
                    line += std::string(k ? "," : "") + kNames[k] + "=" + U(uint32(strikes)) + "/" + U(uint32(talent));
                    ok = ok && strikes == kWantStrikes[k] && talent == kWantTalent[k];
                }
                std::string const detail =
                    "each enemy Divine Storm hits takes one strike of Seal of Righteousness, with Seals of Command "
                    "or without it, and one strike of the talent; Crusader Strike brings one area strike on each of "
                    "the three Camels in melee range and one strike of the talent for each";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Every roll of the act and of what it starts made a plain hit: ArmSealRolls' sets and two more times as
            /// many melee ones (the strikes of three events of three Camels each, and the strikes of the talent).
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

            /// Divine Storm, Crusader Strike, Seals of Command (85126) and its strike (20424), Seal of Righteousness'
            /// strike of the one victim (25742) and its area strike with the talent (101423).
            static constexpr uint32 kDivineStorm = 53385;
            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kSealsOfCommand = 85126;
            static constexpr uint32 kTalentStrike = 20424;
            static constexpr uint32 kSingleStrike = 25742;
            static constexpr uint32 kAreaStrike = 101423;
            /// The acts of the three steps: the spell, whether the talent is held, the name of the line's token, the
            /// Camels the attack hits and the seal strikes and strikes of the talent the line wants.
            static constexpr uint32 kCasts = 3;
            static constexpr uint32 kSpells[kCasts] = { kDivineStorm, kCrusaderStrike, kDivineStorm };
            static constexpr bool kTalented[kCasts] = { true, true, false };
            static constexpr size_t kHits[kCasts] = { 3, 1, 3 };
            static constexpr size_t kWantStrikes[kCasts] = { 3, 3, 3 };
            static constexpr size_t kWantTalent[kCasts] = { 3, 3, 0 };
            static constexpr char const* kNames[kCasts] = { "storm", "strike", "plain" };
            /// The Camels: the side of the two after the first, the reach of the area strike in yards, the pack and
            /// the health each is given.
            static constexpr float kCamelSide = 2.5f;
            static constexpr float kReachYards = 8.0f;
            static constexpr uint32 kPack = 3;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kStepMs = 2500;
            static constexpr size_t kSteps = 4;

            bool m_hands = false;
        };
    }

    void RegisterPaladinSealDivineStormScenarios(Runner& r)
    {
        r.Register(new PaladinSealDivineStorm());
    }
}
