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
 * @file ScenariosPaladinRighteousDefense.cpp
 * @brief The scenario of Righteous Defense (2074): the attackers of a friend it taunts, up to three of them, with
 * three, two and four attackers staged.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2074 casts or reaches beyond the base prints: Righteous Defense (31789),
        /// the taunt its effect casts through the trigger spell the client's data lacks (31980, absent: the server
        /// casts 31790 for it at each attacker the spell adds) and the taunt itself (31790), as prints.py writes them
        /// from the client data.
        std::vector<SpellPrint> const& RighteousDefensePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 31789: 49 fields, fnv 04a52c7d
{ 31789, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 31980 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 31980: absent from the client data and the server's spells
{ 31980, { { "absent", 1 } } },
// 31790: 49 fields, fnv cc608df3
{ 31790, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2074 `paladin-righteous-defense`: a level 85 human paladin with no talents, taught Righteous Defense
         * (31789), a friend (a level 85 warrior in his group, four yards to his side) and four Camels (the first three
         * yards ahead of him, the others three yards from it). Three steps 2.5 s apart, each acting at its start: the
         * taunt of the step before taken off the Camels, every Camel's attack stopped, the first N Camels set on the
         * friend (UnitCombat::Attack; threat and combat both ways), the spell's cooldown, its category's and the global
         * cooldown taken off him and his mana full, and the cast made at the friend as the cast handler makes it
         * (CastAsHandler); the Camels that hold the taunt (31790) are then counted:
         *  - 0: three attackers (the fourth Camel stays out of it);
         *  - 1: two attackers;
         *  - 2: four attackers.
         * Righteous Defense's text: "commanding up to 3 enemies attacking the target to attack the Paladin instead".
         * The spell's second effect names its targets from the friend's attackers: every one of three or fewer,
         * three of more (a scenario that stages more than three judges how many were taken, never which).
         *
         * `righteousDefense`: `taunted=<taunted>/<attackers>,<taunted>/<attackers>,<taunted>/<attackers>` (one
         * line), the steps' order. OK at `taunted=3/3,2/2,3/4`. At the W3 master the pick count shrank with the copy
         * of the attackers it took each pick from, so the spell took two of three, one of two and two of four (BUG),
         * but the reached-spell guard refuses 31789 there (its body draws at random): the line reads INVALID at that
         * base, and the dev client's run (`pl-dev-party.json`) holds the before. INVALID when the friend or a Camel
         * did not stage, the friend's attackers are not the staged count, or the cast was refused.
         */
        class PaladinRighteousDefense : public PaladinProofScenario
        {
        public:
            PaladinRighteousDefense() : PaladinProofScenario("paladin-righteous-defense", 2074, "righteousDefense") {}

        protected:
            /// Righteous Defense: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kRighteousDefense }; }

            /// Three Camels more, in a line beside the first.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kCamelSide }, { 0.0f, -kCamelSide }, { kCamelSide, 0.0f } };
            }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_WARRIOR, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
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

            std::vector<SpellPrint> Prints() const override { return RighteousDefensePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    if (Creature* one = Get(guid))
                    {
                        camels.push_back(one);
                    }
                }
                reads["staged"] = mate && camels.size() == kCamels ? 1 : 0;
                if (!reads["staged"])
                {
                    return;
                }

                // the taunt of the step before off, every attack stopped, then the first `wanted` Camels on the friend
                uint32 const wanted = kAttackers[k];
                for (Creature* one : camels)
                {
                    one->Auras().RemoveAurasDueToSpell(kTaunt);
                    one->Combat().AttackStop();
                }
                for (uint32 i = 0; i < wanted; ++i)
                {
                    camels[i]->Combat().SetInCombatWith(mate);
                    mate->Combat().SetInCombatWith(camels[i]);
                    camels[i]->Combat().AddThreat(mate, kThreat);
                    camels[i]->Combat().Attack(mate, false);
                }
                reads["attackers"] = int64(mate->getAttackers().size());

                ReadyAgain(*p, kRighteousDefense);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                reads["cast"] = CastAsHandler(p, kRighteousDefense, mate, uint8(k + 1)) ? 1 : 0;
                int64 taunted = 0;
                for (Creature* one : camels)
                {
                    taunted += Holds(one, kTaunt);
                }
                reads["taunted"] = taunted;
                m_rec.Note("step " + U(k + 1) + ": " + U(wanted) + " Camels attack the friend (" +
                           std::to_string(reads["attackers"]) + " in his attacker set), Righteous Defense at him; " +
                           std::to_string(taunted) + " Camels hold the taunt");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string value = "taunted=";
                bool ok = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "staged") != 1)
                    {
                        return "INVALID(the friend or a Camel was not staged at step " + U(k + 1) + ")";
                    }
                    if (Kept(st, k, "attackers") != int64(kAttackers[k]))
                    {
                        return "INVALID(the friend's attackers at step " + U(k + 1) + " are " +
                               std::to_string(Kept(st, k, "attackers")) + ", not the " + U(kAttackers[k]) +
                               " staged)";
                    }
                    if (Kept(st, k, "cast") != 1 || CastFailedResult(k, kRighteousDefense) != -1)
                    {
                        return "INVALID(the cast of Righteous Defense was refused at step " + U(k + 1) + ": " +
                               RefusalName(CastFailedResult(k, kRighteousDefense)) + ")";
                    }
                    int64 const taunted = Kept(st, k, "taunted");
                    value += (k ? "," : "") + std::to_string(taunted) + "/" + U(kAttackers[k]);
                    ok = ok && taunted == int64(kWanted[k]);
                }
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Righteous Defense taunts every attacker of the friend when there are three or fewer and "
                       "three of them when there are more)";
            }

        private:
            static constexpr uint32 kRighteousDefense = 31789;
            /// The taunt the spell casts at each attacker it takes: 31790 (3 s).
            static constexpr uint32 kTaunt = 31790;
            static constexpr uint32 kFriendLevel = 85;
            /// The yards the Camels stand from the first one, and the threat each holds on the friend it attacks.
            static constexpr float kCamelSide = 3.0f;
            static constexpr float kThreat = 100.0f;
            static constexpr size_t kCamels = 4;
            static constexpr size_t kSteps = 3;
            /// The attackers each step stages, and what the spell takes of them: three or fewer all, more than three
            /// three.
            static constexpr uint32 kAttackers[kSteps] = { 3, 2, 4 };
            static constexpr uint32 kWanted[kSteps] = { 3, 2, 3 };
            static constexpr uint32 kStepMs = 2500;

            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinRighteousDefenseScenarios(Runner& r)
    {
        r.Register(new PaladinRighteousDefense());
    }
}
