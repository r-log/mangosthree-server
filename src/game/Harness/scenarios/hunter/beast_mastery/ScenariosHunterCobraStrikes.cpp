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

#include "Harness/scenarios/hunter/beast_mastery/HunterBeastHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterCobraStrikes.cpp
 * @brief The scenarios of Cobra Strikes (2840) and Invigoration (2841).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kCobraStrikes = 53260;
        constexpr uint32 kCobraStrikesBuff = 53257;
        constexpr uint32 kInvigoration = 53253;
        constexpr uint32 kBite = 17253;
        constexpr uint32 kWolverineBite = 53508;
        constexpr uint32 kArcaneShot = 3044;
        constexpr uint32 kSteadyShot = 56641;

        /// The hunter proof scenarios' arming of a shot, for a scenario with a pet.
        struct CobraShots : HunterProofScenario
        {
            using HunterProofScenario::ArmShot;
            using HunterProofScenario::ArmShotCrit;
            using HunterProofScenario::ForceProcs;
        };

        /**
         * S2840 `hunter-cobra-strikes`: a Beast Mastery hunter with Cobra Strikes rank 3 (53260) and a wolf whose own
         * critical chance is held at 0, its proc rolls forced to land. `gain` is his stacks of 53257 after an Arcane
         * Shot that hits and does not crit; `bite` the stacks after a Bite, and whether it crit; `dodge` the stacks
         * after a dodged Bite; `again` the stacks after each of two more Arcane Shots; `command` the stacks after a
         * Kill Command; `steady` those after a critical Steady Shot, the buff taken off before it.
         * BUG `gain=0,bite=0:no,dodge=0,again=0/0,command=0,steady=1`;
         * OK `gain=2,bite=1:yes,dodge=0,again=2/2,command=2,steady=0`.
         */
        class HunterCobraStrikes : public BeastScenario
        {
        public:
            HunterCobraStrikes() : BeastScenario("hunter-cobra-strikes", 2840, "hunterCobraStrikes") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return { kCobraStrikes }; }

            std::vector<uint32> KitSpells() const override { return { kArcaneShot, kSteadyShot }; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, {
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            uint32 StepCount() const override { return kSteps; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kShotMs)); }

            void Act(Pet& pet, Creature& camel, uint32 k) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                NoArmor(camel);
                camel.SetHealth(camel.GetMaxHealth());
                SetVictim(pet, &camel);
                ++m_done;
                switch (k)
                {
                    case 1: Shoot(*him, camel, kArcaneShot, false); break;
                    case 2:
                    {
                        m_gain = StacksOf(*him, kCobraStrikesBuff);
                        char const* const crit = Bite(pet, camel, Blow::Hit);
                        m_bite = std::to_string(StacksOf(*him, kCobraStrikesBuff)) + ":" + crit;
                        break;
                    }
                    case 3:
                        Bite(pet, camel, Blow::Dodge);
                        m_dodge = StacksOf(*him, kCobraStrikesBuff);
                        break;
                    case 4: Shoot(*him, camel, kArcaneShot, false); break;
                    case 5:
                        m_again = std::to_string(StacksOf(*him, kCobraStrikesBuff));
                        Shoot(*him, camel, kArcaneShot, false);
                        break;
                    case 6:
                    {
                        m_again += "/" + std::to_string(StacksOf(*him, kCobraStrikesBuff));
                        uint32 spent = 0;
                        SpellCastResult const result = CommandPet(*him, pet, Blow::Hit, 100, spent);
                        m_command = result == SPELL_CAST_OK ? std::to_string(StacksOf(*him, kCobraStrikesBuff))
                                                            : "result" + std::to_string(int32(result));
                        him->Auras().RemoveAurasDueToSpell(kCobraStrikesBuff);
                        Shoot(*him, camel, kSteadyShot, true);
                        break;
                    }
                    default:
                        m_steady = StacksOf(*him, kCobraStrikesBuff);
                        break;
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_done != kSteps - 1)
                {
                    return "BUG(a step did not run)";
                }
                return Judged("gain=" + std::to_string(m_gain) + ",bite=" + m_bite + ",dodge=" +
                                  std::to_string(m_dodge) + ",again=" + m_again + ",command=" + m_command +
                                  ",steady=" + std::to_string(m_steady),
                              "gain=2,bite=1:yes,dodge=0,again=2/2,command=2,steady=0",
                              "an Arcane Shot makes the next two Basic Attacks critical");
            }

        private:
            static constexpr uint32 kSteps = 8;
            static constexpr uint32 kShotMs = 3000;

            /// The cast of `spell` at the Camel, a hit armed, a critical one when `crit`, the talent's roll landing.
            void Shoot(Player& p, Creature& camel, uint32 spell, bool crit)
            {
                StopAutoShot(p);
                HoldInCombat(p, camel);
                DropForcedProcs();
                CobraShots::ForceProcs(p, kCobraStrikes, true);
                crit ? CobraShots::ArmShotCrit(p, Combat::ForcedOutcome::Hit)
                     : CobraShots::ArmShot(p, Combat::ForcedOutcome::Hit);
                ReadyAgain(p, spell);
                SetFocus(p, 100);
                p.CastSpell(&camel, spell, false);
            }

            /// A Bite that hits or is dodged, its critical left to the pet's chance, held at 0; "yes" when the damage
            /// log shows a critical.
            char const* Bite(Pet& pet, Creature& camel, Blow blow)
            {
                HoldPetCrit(pet, camel, 0.0f);
                pet.m_CreatureSpellCooldowns.clear();
                pet.m_CreatureCategoryCooldowns.clear();
                DropForced();
                Force(pet, Combat::ForcedRoll::SpecialHit,
                      blow == Blow::Dodge ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
                Force(pet, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                pet.CastSpell(&camel, kBite, true);
                DropForced();

                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.attacker == pet.GetObjectGuid().GetRawValue() && hit.spell == kBite)
                    {
                        return (hit.hitInfo & SPELL_HIT_TYPE_CRIT) ? "yes" : "no";
                    }
                }
                return "no";
            }

            uint32 m_done = 0;
            uint32 m_gain = 0;
            uint32 m_dodge = 0;
            uint32 m_steady = 0;
            std::string m_bite;
            std::string m_again;
            std::string m_command;
        };

        /**
         * S2841 `hunter-invigoration`: a Beast Mastery hunter with Invigoration rank 2 (53253) and a wolf with
         * Wolverine Bite (53508). The focus he gains from 10, read at once: from a Bite that crits, from a Bite that
         * only hits, and from a Wolverine Bite that crits.
         * BUG `crit=0,hit=0,other=0`; OK `crit=6,hit=0,other=0`.
         */
        class HunterInvigoration : public BeastScenario
        {
        public:
            HunterInvigoration() : BeastScenario("hunter-invigoration", 2841, "hunterInvigoration") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return { kInvigoration }; }

            std::vector<uint32> PetTalents() const override { return { kWolverineBite }; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, std::vector<SpellPrint>());
            }

            uint32 StepCount() const override { return 2; }

            void Act(Pet& pet, Creature& camel, uint32 /*k*/) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                NoArmor(camel);
                SetVictim(pet, &camel);
                std::string const crit = Gain(*him, pet, camel, kBite, true);
                std::string const hit = Gain(*him, pet, camel, kBite, false);
                std::string const other = Gain(*him, pet, camel, kWolverineBite, true);
                m_value = "crit=" + crit + ",hit=" + hit + ",other=" + other;
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_value.empty())
                {
                    return "BUG(the step did not run)";
                }
                return Judged(m_value, "crit=6,hit=0,other=0",
                              "a critical Basic Attack, and no other, gives the hunter focus");
            }

        private:
            /// The focus `p` gains from 10 by the pet's `spell`; "miss" when the Camel took nothing.
            static std::string Gain(Player& p, Pet& pet, Creature& camel, uint32 spell, bool crit)
            {
                pet.m_CreatureSpellCooldowns.clear();
                pet.m_CreatureCategoryCooldowns.clear();
                uint32 const before = SetFocus(p, 10);
                if (!Strike(pet, camel, spell, crit))
                {
                    return "miss";
                }
                return std::to_string(int32(FocusOf(p)) - int32(before));
            }

            std::string m_value;
        };
    }

    void RegisterHunterCobraStrikesScenarios(Runner& r)
    {
        r.Register(new HunterCobraStrikes());
        r.Register(new HunterInvigoration());
    }
}
