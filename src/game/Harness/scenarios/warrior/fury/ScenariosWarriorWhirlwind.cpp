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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorWhirlwind.cpp
 * @brief The scenario of Whirlwind's cooldown cut at four targets and its hits of 65 percent of each hand (1848).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Whirlwind (1680) and its off-hand hit (44949), as prints.py writes them from the client data;
        /// the base prints (the stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& WhirlwindPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 1680: 72 fields, fnv a49cb74a
{ 1680, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 44949 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.EffectIndex", 2 } } },
// 44949: 49 fields, fnv cde1b4d1
{ 44949, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1848 `warrior-whirlwind`: a level 85 human warrior in Berserker Stance with a dual wield set (a one-hander in
         * each hand) and four Camels around him, each within eight yards: A three yards ahead, B and C four yards to the
         * two sides of A and D two yards behind him. He casts Whirlwind (1680) twice, each cast with a plain hit forced for
         * each hand and each Camel, rage at its maximum and the cooldown taken off him by call first:
         *  1. with all four Camels his enemies;
         *  2. with D made friendly (his faction put on it by call), so that three enemies stand in its reach.
         * The cooldown is read in each cast's own act, right after the cast (Player::GetSpellCooldownDelay, whole seconds),
         * and the main-hand and off-hand damage logs of each cast are counted at the step's read.
         *
         * The client's text reads "causes $m2% weapon damage from both melee weapons to each enemy. If Whirlwind deals damage
         * to 4 or more targets with the main-hand weapon, its cooldown will be reduced by $m3 sec": the second effect of
         * Whirlwind and of its off-hand hit (44949), the third (6) of Whirlwind. Its own cooldown is 10 s. The second effect
         * holds the base points 46 with 0.432 a level from level 36 to 80, which the engine scales at every cast to 65 at level
         * 85 (46 + int(44 x 0.432) = 65), as the client's tooltip and patch 4.1.0's 65 percent say; it is read here as the
         * engine's own value at his level (Unit::CalculateSpellDamage), not as the raw points. The engine adds 1 to an effect
         * whose die sides are 0 (`case 0: case 1: basePoints += 1;`, the 3.3.5 convention), so it reads 66 where the client data
         * gives 65 (#941): the class code applies the engine's value, this scenario judges that (any value above 0, the same for
         * both hands) and prints the client's 65 beside it; the engine PR will move these lines to the client value.
         *
         * `whirlwind`: `whirlwind=pct=<1680's second effect at his level>/<44949's>,hits=<main hand>/<off hand> of the first cast,<the
         * same of the second>,cooldown=<seconds left after the first cast>/<after the second>`. OK at `pct=<engine value>/<same>(client 65),hits=4/4,3/3`
         * with a cooldown of 4 s after the first cast (10 s less the 6 s cut) and 10 s after the second. The master cuts
         * nothing: 10 s both times (BUG).
         */
        class WarriorWhirlwind : public WarriorStrikeScenario
        {
        public:
            WarriorWhirlwind() : WarriorStrikeScenario("warrior-whirlwind", 1848, "whirlwind") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kWhirlwind }; }

            /// B and C four yards to each side of A, D two yards behind the warrior (A stands three yards ahead of him).
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 4.0f), std::make_pair(0.0f, -4.0f), std::make_pair(-5.0f, 0.0f) };
            }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBerserkerStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                for (uint32 cast = 0; cast < 2; ++cast)
                {
                    Step whirl = Cast(kWhirlwind, false);
                    whirl.clearCooldown = true;
                    whirl.critAllowed = true;
                    steps.push_back(whirl);
                }
                steps.push_back(Wait(600));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return WhirlwindPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p || st.targets.size() < kCamels)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == 0)
                    {
                        bool const dual = GiveDualWield(*p);
                        m_rec.Note(std::string("a one-hander in each hand: ") + (dual ? "held" : "not held"));
                        reads["dual"] = dual ? 1 : 0;
                    }
                    if (k == 1 || k == 2)
                    {
                        // the cooldown as the cast's own act left it: the cut has run, no wall second has passed
                        reads["cooldown"] = int64(p->GetSpellCooldownDelay(kWhirlwind));
                        m_rec.Note("after cast " + std::to_string(k) + ": Whirlwind's cooldown " + std::to_string(reads["cooldown"]) + " s");
                    }
                    return;
                }
                if (k == 0)
                {
                    SpellEntry const* whirl = sSpellStore.LookupEntry(kWhirlwind);
                    SpellEntry const* offHand = sSpellStore.LookupEntry(kOffHandHit);
                    Unit const* aim = Get(st.targets[0]);
                    reads["main"] = whirl ? int64(p->CalculateSpellDamage(aim, whirl, EFFECT_INDEX_1)) : -1;
                    reads["off"] = offHand ? int64(p->CalculateSpellDamage(aim, offHand, EFFECT_INDEX_1)) : -1;
                    m_rec.Note("the second effect of Whirlwind at his level " + std::to_string(reads["main"]) + ", of its off-hand hit " +
                               std::to_string(reads["off"]) + ", its third effect's cut " +
                               std::to_string(whirl ? int64(whirl->CalculateSimpleValue(EFFECT_INDEX_2)) : -1) + " s");
                    ArmCast(*p, kCamels);
                }
                else if (k == 1 || k == 2)
                {
                    reads["main"] = int64(AmountsIn(k, kWhirlwind).size());
                    reads["off"] = int64(AmountsIn(k, kOffHandHit).size());
                    m_rec.Note("after cast " + std::to_string(k) + ": main-hand hits " + std::to_string(reads["main"]) + ", off-hand hits " + std::to_string(reads["off"]));
                    if (k == 1)
                    {
                        // the fourth Camel his friend: three enemies stand in the reach of the second cast
                        if (Creature* fourth = Get(st.targets[kCamels - 1]))
                        {
                            // the first cast made it fight back, and Unit::IsFriendlyTo is false for a unit whose victim is
                            // the warrior (and for the warrior's victim): its combat, victim and threat are cleared first
                            bool const fought = fourth->getVictim() == p;
                            fourth->setFaction(p->getFaction());
                            fourth->AttackStop();
                            fourth->CombatStop(true);
                            fourth->DeleteThreatList();
                            m_rec.Note(std::string("the fourth Camel had him as its victim: ") + (fought ? "yes" : "no") + ", his victim is it: " +
                                       (p->getVictim() == fourth ? "yes" : "no"));
                            m_rec.Note(std::string("the fourth Camel given his faction by call: ") + (p->IsFriendlyTo(fourth) ? "his friend" : "not his friend"));
                        }
                        ArmCast(*p, kCamels - 1);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const cooldownFour = Kept(st, 1, "cooldown");
                int64 const cooldownThree = Kept(st, 2, "cooldown");
                std::string const value = "pct=" + std::to_string(Kept(st, 0, "main")) + "/" + std::to_string(Kept(st, 0, "off")) + "(client 65),hits=" +
                                          std::to_string(Kept(st, 1, "main")) + "/" + std::to_string(Kept(st, 1, "off")) + "," +
                                          std::to_string(Kept(st, 2, "main")) + "/" + std::to_string(Kept(st, 2, "off")) + ",cooldown=" +
                                          std::to_string(cooldownFour) + "/" + std::to_string(cooldownThree);
                bool const ok = Kept(st, 0, "dual") == 1 && Kept(st, 0, "main") > 0 && Kept(st, 0, "off") == Kept(st, 0, "main") &&
                                Kept(st, 1, "main") == 4 && Kept(st, 1, "off") == 4 && Kept(st, 2, "main") == 3 && Kept(st, 2, "off") == 3 &&
                                cooldownFour == 4 && cooldownThree == 10;
                std::string const detail =
                    "Whirlwind (1680) hits each enemy within eight yards for 65 percent of each hand (level 85) (its second effect and its "
                    "off-hand hit's) and, when its main hand damages four or more of them, cuts its 10 s cooldown by the six seconds "
                    "of its third effect; with three it keeps all ten; the master cuts nothing";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kWhirlwind = 1680;
            static constexpr uint32 kOffHandHit = 44949;
            static constexpr uint32 kCamels = 4;
            static constexpr uint32 kSteps = 4;

            /// Rage to its maximum and a plain hit forced for each hand and each of `camels` Camels, for the next cast.
            static void ArmCast(Player& p, uint32 camels)
            {
                SetRage(p, 1000);
                ForceCleanHits(p, camels * 2);
            }
        };
    }

    void RegisterWarriorWhirlwindScenarios(Runner& r)
    {
        r.Register(new WarriorWhirlwind());
    }
}
