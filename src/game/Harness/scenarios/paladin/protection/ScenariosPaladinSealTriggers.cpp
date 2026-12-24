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

#include <array>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinSealTriggers.cpp
 * @brief The scenarios of what sets a seal off: Seal of Righteousness under each attack a paladin has (2181), and
 * Shield of the Righteous under each of the four seals (2182).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what the two scenarios cast or reach beyond the base prints (the seals, the auras and
        /// what they trigger): Judgement (20271) and its hit of Righteousness (20187), Exorcism (879), Hammer of Wrath
        /// (24275), Crusader Strike (35395), Hammer of the Righteous (53595) and its wave (88263), Shield of the
        /// Righteous (53600), Avenger's Shield (31935), and Sanctuary (84629) of the path with the spell it triggers on
        /// a dodge or a block (84627), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& SealTriggerPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20187: 49 fields, fnv 9cdb474d
{ 20187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050924810 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 108 }, { "eff2.EffectBonusCoefficient", 1030590824 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1099956224 }, { "eff2.EffectIndex", 2 } } },
// 879: 49 fields, fnv 828b158c
{ 879, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1067030938 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24275: 26 fields, fnv 3bacb3fd
{ 24275, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 350 }, { "eff0.EffectBonusCoefficient", 1039113650 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 37 }, { "eff0.EffectRealPointsPerLevel", 1075419546 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 53595: 72 fields, fnv 075416f2
{ 53595, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 88263 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 88263: 26 fields, fnv 68916fb6
{ 88263, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53600: 72 fields, fnv bfe94a14
{ 53600, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 31935: 72 fields, fnv ab649bd0
{ 31935, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 439 }, { "eff0.EffectBonusCoefficient", 1045891645 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 97 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 68 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectChainTargets", 3 }, { "eff1.EffectMechanic", 26 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 27 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectChainTargets", 3 }, { "eff2.EffectMechanic", 9 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 84629: 72 fields, fnv 97dcd7e4
{ 84629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84627 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 187 }, { "eff2.EffectBasePoints", -6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84627: 26 fields, fnv ef2c783d
{ 84627, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The yards within which both Camels stand of him, and the health each is given (a maximum no hit of the
        /// scenarios empties).
        constexpr float kReachYards = 8.0f;
        constexpr uint32 kCamelHealth = 3000000;

        /**
         * S2181 `paladin-seal-of-righteousness-triggers`: a level 85 human paladin of the Protection path (ProtPath:
         * Hammer of the Righteous and Shield of the Righteous among its talents), a one-hander and a shield in his
         * hands (Avenger's Shield wants the shield), under Seal of Righteousness (20154), taught Crusader Strike,
         * Judgement, Exorcism, Hammer of Wrath and Avenger's Shield, and two Camels (the first three yards ahead, the
         * second at its side, so that the wave of Hammer of the Righteous has one more Camel to hit). Nine steps 2.5 s
         * apart, each acting at its start; step 0 enters the seal, steps 1 to 7 make one attack each, with every roll
         * of the attack and of what it starts made a plain hit (ArmSealRolls); step 8 only waits, so that what flies
         * (Hammer of Wrath, Avenger's Shield) is counted a step later:
         *  - 1: a white swing; 2: Crusader Strike (35395); 3: Hammer of the Righteous (53595); 4: Judgement (20271,
         *    cast as the cast handler makes it: its judgement hit, 20187, is what the seal sees); 5: Exorcism (879); 6:
         *    Hammer of Wrath (24275, the first Camel held at 15 percent of its health, with the aura state
         *    its spell asks of the target set and cleared for the other attacks); 7: Avenger's Shield (31935).
         * Each step's strikes are the casts of the seal's strike (25742) he made between that step's act and the next
         * one's (CastsSince on the recorded spell-go packets).
         *
         * `sealOfRighteousnessTriggers`: `white=<n>,strike=<n>,hammer=<n>,judge=<n>,exorcism=<n>,wrath=<n>,shield=<n>`,
         * the seal's strikes of each attack. OK at `white=1,strike=1,hammer=1,judge=1,exorcism=1,wrath=1,shield=0` (the
         * seal strikes with a swing and with every attack of the shared list, a judgement's included, and not with the
         * thrown Avenger's Shield; the wave of Hammer of the Righteous and the seal's own strike start none). With the
         * seal's row asking the Physical school alone (database 22.16.050) and the script taking no attack of its own,
         * a Holy attack strikes nothing: `white=1,strike=1,hammer=1,judge=0,exorcism=0,wrath=0,shield=0` (BUG, on that
         * database; on the new row the old script would strike for more attacks). INVALID when the seal did not hold,
         * the pack was not two Camels, or the spellbook refused an attack.
         */
        class PaladinSealOfRighteousnessTriggers : public PaladinSealScenario
        {
        public:
            PaladinSealOfRighteousnessTriggers()
                : PaladinSealScenario("paladin-seal-of-righteousness-triggers", 2181, "sealOfRighteousnessTriggers") {}

        protected:
            /// The attacks his stage teaches beside the path's talents.
            std::vector<uint32> KitSpells() const override
            {
                return { kCrusaderStrike, kJudgement, kExorcism, kHammerOfWrath, kAvengersShield };
            }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(ProtPath()); }

            /// The Camel at the first one's side, within the reach of the wave.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kCamelSide } };
            }

            void AfterStage(Player& p) override
            {
                m_hands = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_hands ? "equipped" : "not equipped"));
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

            std::vector<SpellPrint> Prints() const override { return SealTriggerPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // nothing is dropped here: Exorcism rolls after its cast time, later than this read; each act's
                    // arming drops what the one before left, and Own ends the seams
                    if (p && k > 0)
                    {
                        // the attack of the step before is counted now: what it throws or starts a step later is in
                        std::map<std::string, int64>& before = st.seen[k - 1].reads;
                        int64 const from = Kept(st, k - 1, "from");
                        int64 const to = Kept(st, k, "from");
                        if (from >= 0 && to >= from)
                        {
                            before["strikes"] = int64(CastsSince(m_rec, size_t(from), *p, kStrike)) -
                                                int64(CastsSince(m_rec, size_t(to), *p, kStrike));
                        }
                    }
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["from"] = int64(m_rec.Packets().size());
                if (k == kSetupStep)
                {
                    SealsOff(*p);
                    reads["seal"] = EnterSeal(*p, kSealOfRighteousness) ? 1 : 0;
                    HoldWeaponDamage(*p);
                    return;
                }
                if (k > kLastAttack)
                {
                    return;
                }

                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    Creature* foe = Get(guid);
                    camels.push_back(foe);
                    if (foe)
                    {
                        foe->SetMaxHealth(kCamelHealth);
                    }
                }
                reads["pack"] = int64(CamelPack(*p, camels, kPack, kReachYards));
                camel->Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, false);
                reads["held"] = int64(HoldWeaponDamage(*p));
                uint32 const spell = kAttacks[k - 1].spell;
                if (spell == kHammerOfWrath)
                {
                    // the attack is allowed below 20 percent of the target's health
                    camel->SetHealth(camel->GetMaxHealth() * kLowHealthPercent / 100);
                    camel->Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                }
                ArmPlenty(*p);
                if (spell == 0)
                {
                    reads["cast"] = 1;
                    Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    StrikeAt(*p, camel);
                }
                else
                {
                    ReadyCast(*p, spell);
                    reads["cast"] = CastAsHandler(p, spell, camel, uint8(k + 1)) ? 1 : 0;
                }
                p->Combat().AttackStop();
                m_rec.Note("step " + U(k) + ": " + kAttacks[k - 1].name + ", " + U(uint32(reads["pack"])) +
                           " Camels in the pack, weapon hit held at " + U(uint32(reads["held"])));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || Kept(st, kSetupStep, "seal") != 1)
                {
                    return "INVALID(his one-hander and shield or Seal of Righteousness did not hold; the notes name "
                           "which)";
                }
                std::string value;
                bool ok = true;
                for (uint32 k = 1; k <= kLastAttack; ++k)
                {
                    Attack const& attack = kAttacks[k - 1];
                    if (Kept(st, k, "cast") == 0 || Kept(st, k, "pack") != int64(kPack) ||
                        (attack.spell != 0 && CastFailedResult(k, attack.spell) != -1))
                    {
                        return std::string("INVALID(the attack of step ") + U(k) + " was refused or its pack was not " +
                               U(kPack) + " Camels)";
                    }
                    int64 const strikes = Kept(st, k, "strikes");
                    if (strikes < 0)
                    {
                        return "INVALID(the strikes of step " + U(k) + " were not counted)";
                    }
                    value += std::string(k > 1 ? "," : "") + attack.key + "=" + std::to_string(strikes);
                    ok = ok && strikes == int64(attack.wanted);
                }
                std::string const detail =
                    "Seal of Righteousness strikes with a white swing and with Crusader Strike, Hammer of the "
                    "Righteous, Judgement's hit, Exorcism and Hammer of Wrath, once each, and not with Avenger's "
                    "Shield, which is thrown; the wave of Hammer of the Righteous (88263) cast " +
                    U(uint32(HitAmounts(kWaveStep, kWave).size())) + " hits and started no strike";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            struct Attack
            {
                char const* key;
                char const* name;
                uint32 spell;                       ///< 0 for the white swing
                uint32 wanted;                      ///< the seal's strikes at the head
            };

            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kHammerOfRighteous = 53595;
            static constexpr uint32 kExorcism = 879;
            static constexpr uint32 kHammerOfWrath = 24275;
            static constexpr uint32 kAvengersShield = 31935;
            static constexpr uint32 kWave = 88263;
            /// Seal of Righteousness' strike.
            static constexpr uint32 kStrike = 25742;

            static constexpr Attack kAttacks[7] =
            {
                { "white", "a white swing", 0, 1 },
                { "strike", "Crusader Strike", kCrusaderStrike, 1 },
                { "hammer", "Hammer of the Righteous", kHammerOfRighteous, 1 },
                { "judge", "Judgement", kJudgement, 1 },
                { "exorcism", "Exorcism", kExorcism, 1 },
                { "wrath", "Hammer of Wrath", kHammerOfWrath, 1 },
                { "shield", "Avenger's Shield", kAvengersShield, 0 },
            };

            /// Every roll of the attack and of what it starts made a plain hit: ArmSealRolls' sets and one more of the
            /// melee ones for each Camel the wave and the shield reach.
            static void ArmPlenty(Player& p)
            {
                ArmSealRolls(p);
                for (uint32 set = 0; set < kRollSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            static constexpr uint32 kPack = 2;
            static constexpr uint32 kLowHealthPercent = 15;
            static constexpr float kCamelSide = 2.5f;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kLastAttack = 7;
            static constexpr uint32 kWaveStep = 3;
            static constexpr size_t kSteps = 9;

            bool m_hands = false;
        };

        /**
         * S2182 `paladin-shield-of-the-righteous-fires-seals`: a level 85 human paladin of the Protection path, a
         * one-hander and a shield in his hands, taught Shield of the Righteous (53600, a talent of the path) and one
         * Camel three yards ahead. Five steps 2.5 s apart, each acting at its start; step 0 only readies him, and
         * steps 1 to 4 enter Seal of Truth (31801), of Righteousness (20154), of Justice (20164) and of Insight
         * (20165) in turn (the old seal taken off, the Camel's Censure taken off), set his Holy Power to 1, make every
         * roll of the cast and of what it starts a plain hit (ArmSealRolls) and, for a seal whose proc has a chance or
         * a rate of its own (Justice, Insight), arm that chance to land (ForceProcs), then cast Shield of the
         * Righteous at the Camel.
         * Each step reads what its seal made of the cast: the stacks of Censure (31803) the Camel holds, the casts of
         * Righteousness' strike (25742), of Justice's (20170) and of Insight's proc (20167).
         *
         * `shieldOfTheRighteousFiresSeals`: `truth=<stacks>,right=<casts>,justice=<casts>,insight=<casts>`. OK at
         * `truth=1,right=1,justice=1,insight=1`: the shield strikes with every seal. Without the shield in the list of
         * attacks a seal strikes with, Truth, Righteousness and Justice do not, and Insight does on both builds (its
         * row lets the spell in and its check refuses only the judgements): `truth=0,right=0,justice=0,insight=1`
         * (BUG, on database 22.16.050; on the new row of Righteousness the old script reads `right=1`). INVALID when a
         * seal did not hold, Shield of the Righteous was refused or his Holy Power was not 1 at the act.
         */
        class PaladinShieldOfTheRighteousFiresSeals : public PaladinSealScenario
        {
        public:
            PaladinShieldOfTheRighteousFiresSeals()
                : PaladinSealScenario("paladin-shield-of-the-righteous-fires-seals", 2182,
                                      "shieldOfTheRighteousFiresSeals") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(ProtPath()); }

            /// Seal of Insight's proc heals him.
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_hands = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_hands ? "equipped" : "not equipped"));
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

            std::vector<SpellPrint> Prints() const override { return SealTriggerPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    // every roll of the act was made by its read, 300 ms after it: what is left armed is dropped
                    DropForced();
                    DropForcedProcs();
                    if (p && camel && k >= 1)
                    {
                        int64 const from = Kept(st, k, "from");
                        if (from >= 0)
                        {
                            reads["truth"] = int64(StacksOf(*p, *camel, kCensure));
                            reads["right"] = int64(CastsSince(m_rec, size_t(from), *p, kRighteousnessStrike));
                            reads["justice"] = int64(CastsSince(m_rec, size_t(from), *p, kJusticeStrike));
                            reads["insight"] = int64(CastsSince(m_rec, size_t(from), *p, kInsightProc));
                        }
                    }
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                if (k == kSetupStep)
                {
                    SealsOff(*p);
                    HoldWeaponDamage(*p);
                    return;
                }

                uint32 const seal = kSeals[k - 1];
                SealsOff(*p);
                reads["seal"] = EnterSeal(*p, seal) ? 1 : 0;
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(camel->GetMaxHealth());
                camel->Auras().RemoveAurasDueToSpell(kCensure);
                reads["holy"] = int64(SetHolyPower(*p, 1));
                ReadyCast(*p, kShieldOfTheRighteous);
                ArmSealRolls(*p);
                if (seal == kSealOfJustice || seal == kSealOfInsight)
                {
                    ForceProcs(*p, seal, true);
                }
                reads["from"] = int64(m_rec.Packets().size());
                reads["cast"] = CastAsHandler(p, kShieldOfTheRighteous, camel, uint8(k + 1)) ? 1 : 0;
                p->Combat().AttackStop();
                m_rec.Note("step " + U(k) + ": seal " + U(seal) + ", Holy Power " + U(uint32(reads["holy"])) +
                           " at the cast of Shield of the Righteous");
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
                    return "INVALID(his one-hander and shield did not hold)";
                }
                std::string value;
                bool ok = true;
                char const* const keys[kSeals.size()] = { "truth", "right", "justice", "insight" };
                for (uint32 k = 1; k <= kSeals.size(); ++k)
                {
                    if (Kept(st, k, "seal") != 1 || Kept(st, k, "holy") != 1 || Kept(st, k, "cast") == 0 ||
                        CastFailedResult(k, kShieldOfTheRighteous) != -1)
                    {
                        return "INVALID(the seal of step " + U(k) + " did not hold, or his Holy Power was not 1, or "
                               "Shield of the Righteous was refused)";
                    }
                    int64 const counted = Kept(st, k, keys[k - 1]);
                    value += std::string(k > 1 ? "," : "") + keys[k - 1] + "=" + std::to_string(counted);
                    ok = ok && counted == 1;
                }
                std::string const detail =
                    "Shield of the Righteous sets off every seal: one stack of Censure under Seal of Truth, one "
                    "strike (25742) under Righteousness, one strike (20170) under Justice and one proc (20167) under "
                    "Insight";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The seals of steps 1 to 4, in the order of the line.
            static constexpr std::array<uint32, 4> kSeals =
            {
                kSealOfTruth, kSealOfRighteousness, kSealOfJustice, kSealOfInsight
            };

            static constexpr uint32 kShieldOfTheRighteous = 53600;
            /// What the seals cast: Righteousness' strike, Justice's strike and Insight's proc.
            static constexpr uint32 kRighteousnessStrike = 25742;
            static constexpr uint32 kJusticeStrike = 20170;
            static constexpr uint32 kInsightProc = 20167;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr size_t kSteps = 5;

            bool m_hands = false;
        };
    }

    void RegisterPaladinSealTriggersScenarios(Runner& r)
    {
        r.Register(new PaladinSealOfRighteousnessTriggers());
        r.Register(new PaladinShieldOfTheRighteousFiresSeals());
    }
}
