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
 * @file ScenariosPaladinVindication.cpp
 * @brief The scenario of Vindication's proc (2200): the debuff lands from Crusader Strike and from the strike of
 * Hammer of the Righteous on the target they strike, and from nothing else.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2200 stages beyond the base prints: Crusader Strike (35395), Hammer of the
        /// Righteous (53595) and its wave (88263), Vindication (26016) and the debuff it triggers (26017), Judgement
        /// (20271) and its hit under Seal of Insight (54158), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& VindicationPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 53595: 72 fields, fnv 075416f2
{ 53595, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 88263 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 88263: 26 fields, fnv 68916fb6
{ 88263, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26016: 26 fields, fnv 41375a57
{ 26016, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26017 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26017: 26 fields, fnv 8231c667
{ 26017, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2200 `paladin-vindication`: a level 85 human paladin of the Protection path with Vindication (26016: its
         * proc triggers 26017, which lowers the damage its target does by 10 percent for 30 s), taught Crusader Strike
         * and Judgement, a one-hander and a shield in his hands, and two Camels (the first three yards ahead, the
         * second at its side, inside the 8 yards of the wave of Hammer of the Righteous). Four steps 2.5 s apart,
         * each acting at its start; before each of steps 0 to 2 the debuff 26017 is taken off both Camels and every
         * roll of the attack and of what it starts is made a plain hit (the strike's own, and the wave's for each
         * Camel):
         *  - 0: Crusader Strike (35395) at the first Camel, no seal;
         *  - 1: Hammer of the Righteous (53595) at the first Camel, no seal; its wave (88263) hits the second Camel
         *    too;
         *  - 2: Judgement (20271) at the first Camel under Seal of Insight (20165), so that the judgement hit (54158)
         *    deals the seal's damage and no seal strike muddies the read;
         *  - 3: waits.
         * Each step's read, 1.8 s after its act, is whether each Camel holds 26017.
         *
         * `vindication`: `cs=<1 or 0: the first Camel holds 26017 after step 0>,hotr=<the first after step 1>,
         * side=<the second Camel after step 1>,judge=<the first after step 2>,reach=<1 when the wave hurt the second
         * Camel>`. OK at `cs=1,hotr=1,side=0,judge=0,reach=1`: the world row of 26016 (SpellFamilyMaskB0 294912: word 1
         * of Crusader Strike's mask 32768 and of Hammer of the Righteous' own strike 262144) lets exactly those two
         * spells proc it, on the Camel each strikes; the wave (mask word 2) and the judgement hit (mask word 0) are not
         * in it. BUG on the old code with world 22.16.050, where 26016 has no row: the aura's own proc flags (the
         * client's 69968: a melee spell hit 0x10, a ranged spell hit 0x100, a negative spell hit 0x10000, a
         * ranged auto shot 0x40 and an area spell hit 0x1000) ask no spell family at all, so the proc runs for any
         * of his hits that dealt damage (Aura::CanProcFrom with no class mask: SpellMgr::HitKindAccepted wants a normal
         * or critical hit with damage). Crusader Strike's hit, the strike of the hammer, the wave on the second Camel (a magic-class hit
         * from a triggered cast: Spell::prepareDataForTriggerSystem makes it a negative spell hit that can trigger) and
         * the judgement hit (54158, a melee-class damage spell cast by Judgement, which can trigger) each lay the
         * debuff on the Camel they hit, and Judgement's own cast deals no damage and none of them is refused:
         * `cs=1,hotr=1,side=1,judge=1,reach=1`. Seal of Insight's heal on its proc is allowed (Heals), and no chance
         * is rolled: the aura's chance is 100. INVALID when his one-hander and shield or the talent did not hold, the
         * pack was not two Camels, an attack was refused or its strike roll was not taken, an attack that should hit
         * dealt no damage to the first Camel, or the wave did not hurt the second Camel (side reads nothing then).
         */
        class PaladinVindication : public PaladinSealScenario
        {
        public:
            PaladinVindication() : PaladinSealScenario("paladin-vindication", 2200, "vindication") {}

        protected:
            /// Seal of Insight's proc heals him.
            bool Heals() const override { return true; }

            /// The attacks his stage teaches beside the path's talents.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike, kJudgement }; }

            /// The path's ranks and then Vindication (tier 4: the path holds the twenty points before it).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(ProtPath(), { kVindication }));
            }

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

            std::vector<SpellPrint> Prints() const override { return VindicationPrints(); }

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
                    // every roll of the act was made by its read: what is left armed is dropped
                    DropForced();
                    if (k <= kLastAttack)
                    {
                        Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                        reads["first"] = Holds(camel, kDebuff);
                        reads["second"] = Holds(second, kDebuff);
                        reads["hurtFirst"] = camel && camel->GetHealth() < camel->GetMaxHealth() ? 1 : 0;
                        reads["hurt"] = second && second->GetHealth() < second->GetMaxHealth() ? 1 : 0;
                    }
                    return;
                }
                if (!p || !camel || k > kLastAttack)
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
                        foe->SetHealth(kCamelHealth);
                        foe->Auras().RemoveAurasDueToSpell(kDebuff);
                    }
                }
                reads["pack"] = int64(CamelPack(*p, camels, kPack, kReachYards));
                reads["taught"] = Holds(p, kVindication);
                reads["held"] = int64(HoldWeaponDamage(*p));
                SealsOff(*p);
                if (k == kJudgeStep)
                {
                    reads["sealed"] = EnterSeal(*p, kSealOfInsight) ? 1 : 0;
                }
                uint32 const spell = k == 0 ? kCrusaderStrike : k == 1 ? kHammerOfTheRighteous : kJudgement;
                ArmPlenty(*p);
                ReadyCast(*p, spell);
                size_t const asked = ForcedOutcomes::LogSize();
                reads["cast"] = CastAsHandler(p, spell, camel, uint8(k + 1)) ? 1 : 0;
                p->Combat().AttackStop();
                reads["rolled"] = TookRoll(*p, asked, Combat::ForcedRoll::SpecialHit) ? 1 : 0;
                m_rec.Note("step " + U(k) + ": " + U(spell) + ", " + U(uint32(reads["pack"])) +
                           " Camels in the pack, the strike roll " + (reads["rolled"] ? "was" : "was not") + " taken");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || Kept(st, 0, "taught") != 1 || Kept(st, kJudgeStep, "sealed") != 1)
                {
                    return "INVALID(his one-hander and shield, Vindication or Seal of Insight did not hold; the notes "
                           "name which)";
                }
                uint32 const spells[] = { kCrusaderStrike, kHammerOfTheRighteous, kJudgement };
                for (uint32 k = 0; k <= kLastAttack; ++k)
                {
                    if (Kept(st, k, "cast") != 1 || CastFailedResult(k, spells[k]) != -1 ||
                        Kept(st, k, "pack") != int64(kPack) || Kept(st, k, "rolled") != 1)
                    {
                        return "INVALID(the attack of step " + U(k) + " was refused, its strike roll was not taken or "
                               "its pack was not " + U(kPack) + " Camels)";
                    }
                }
                for (uint32 k = 0; k <= kLastAttack; ++k)
                {
                    if (Kept(st, k, "hurtFirst") != 1)
                    {
                        return "INVALID(the attack of step " + U(k) + " dealt no damage to the first Camel)";
                    }
                }
                if (Kept(st, 1, "hurt") != 1)
                {
                    return "INVALID(the wave of Hammer of the Righteous did not hurt the second Camel: side reads "
                           "nothing)";
                }
                std::string const value = "cs=" + std::to_string(Kept(st, 0, "first")) + ",hotr=" +
                                          std::to_string(Kept(st, 1, "first")) + ",side=" +
                                          std::to_string(Kept(st, 1, "second")) + ",judge=" +
                                          std::to_string(Kept(st, kJudgeStep, "first")) + ",reach=" +
                                          std::to_string(Kept(st, 1, "hurt"));
                bool const ok = value == "cs=1,hotr=1,side=0,judge=0,reach=1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Vindication's debuff (26017) lands from Crusader Strike and from the strike of Hammer of the "
                       "Righteous on the Camel each strikes, and not from the hammer's wave on the second Camel or "
                       "from a judgement)";
            }

        private:
            /// Every roll of the attack and of what it starts made a plain hit: ArmSealRolls' sets and one more of the
            /// melee ones for each Camel the wave reaches.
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

            /// Vindication (Talent.dbc, tab 839, tier 4) and the debuff its proc triggers.
            static constexpr uint32 kVindication = 26016;
            static constexpr uint32 kDebuff = 26017;
            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kHammerOfTheRighteous = 53595;
            static constexpr uint32 kPack = 2;
            static constexpr float kCamelSide = 2.5f;
            static constexpr float kReachYards = 8.0f;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kJudgeStep = 2;
            static constexpr uint32 kLastAttack = 2;
            static constexpr size_t kSteps = 4;

            bool m_hands = false;
        };
    }

    void RegisterPaladinVindicationScenarios(Runner& r)
    {
        r.Register(new PaladinVindication());
    }
}
