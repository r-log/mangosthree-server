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
#include "spells/SpellModMgr.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorJuggernaut.cpp
 * @brief The scenario of Juggernaut: what Charge casts with it and what spends the critical strike
 * chance it gives (1897).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296,
        /// Two-Handed Weapon Specialization 12712, Strikes of Opportunity 76838, War Academy rank 3 84572), of
        /// Juggernaut's three spells (64976, 96216, 65156), of Charge (100) and what it casts (7922, 109128, 34846), of
        /// Intercept (20252) and its stun (20253), and of Slam (1464) and its hit (50782), as prints.py writes them
        /// from the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& JuggernautPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12712: 26 fields, fnv c15687bd
{ 12712, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76838: 49 fields, fnv d9a90c41
{ 76838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074580685 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 220 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 64976: 72 fields, fnv 977fe999
{ 64976, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 275 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 96216: 26 fields, fnv 542a8aa6
{ 96216, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35651584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 65156: 26 fields, fnv 3efd672e
{ 65156, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 35651584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100: 49 fields, fnv e3496402
{ 100, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 36 }, { "eff1.EffectRadiusIndex_1", 36 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7922: 26 fields, fnv 4fd159da
{ 7922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109128: 49 fields, fnv bf83a848
{ 109128, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34846: 26 fields, fnv 17b30654
{ 34846, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1464: 26 fields, fnv 2c6ccd5e
{ 1464, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50782: 49 fields, fnv 0b46d066
{ 50782, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1064900231 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20252: 49 fields, fnv 473bb6be
{ 20252, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 20253 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20253: 49 fields, fnv 783ac60a
{ 20253, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1897 `warrior-juggernaut`: a level 85 human warrior in Battle Stance with a two-hander, staged by War
         * Academy rank 3 (the first Arms talent), Juggernaut (64976) put on him by call with him its caster, and a
         * Camel 20 yards ahead.
         *  1. Charge (100) at the Camel: Juggernaut's two spells are cast at him, 96216 (the spell whose category 1158
         *     is Intercept's, 15000 ms: Intercept (20252) is on cooldown afterwards) and 65156 (+25 critical strike
         *     chance on a mask that holds Mortal Strike and Slam's two spells, one charge, 10000 ms); the mods his
         *     holder gives Mortal Strike and Slam's hit (50782) are read right after the cast;
         *  2. Slam (1464), a hit forced for it and for its hit: the charge is read at the cast's start (held, with the
         *     bonus on 50782) and when the hit has landed (spent, the hit logged). Slam's cast end (a proc of mask
         *     0x200000) must not spend it before the hit, whose own cast end spends it and keeps it for the hit (a
         *     mid-cast read is not possible: the cast end, the dummy effect and the hit run in one update);
         *  3. 65156 put on him by call again, then a Mortal Strike: spent by it (the retail sniff: 55
         *     of 55 early removals).
         *
         * `juggernaut`: `charge=<65156 y/n>,intercept=<on cooldown y/n>,mods=<Mortal Strike>/<Slam hit>,slam=<hit y/n>/
         * <spent y/n>,mortal=<spent y/n>`. OK at `charge=y,intercept=y,mods=25/25,slam=y/y,mortal=y`. Master: Charge
         * casts neither spell (`charge=n,intercept=n,mods=0/0`, BUG); with the charge put on by call at step 3 master
         * reads the rest as the head does.
         */
        class WarriorJuggernaut : public WarriorStrikeScenario
        {
        public:
            WarriorJuggernaut() : WarriorStrikeScenario("warrior-juggernaut", 1897, "juggernaut") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kCharge, kSlam, kMortalStrike }; }

            float TargetDistance() const override { return kCamelYards; }

            // Slam's cast, its hit and the read after it
            uint32 CastEveryMs() const override { return 3200; }
            uint32 CastReadMs() const override { return 2400; }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                     // k0: Juggernaut put on him; its read arms Charge
                Step charge = Cast(kCharge, false);             // k1
                charge.aura = true;
                charge.clearCooldown = true;
                steps.push_back(charge);
                Step slam = Cast(kSlam, false);                 // k2: the damage log is of 50782
                slam.clearCooldown = true;
                slam.refusal = true;
                steps.push_back(slam);
                Step strike = Cast(kMortalStrike, false);       // k3
                strike.clearCooldown = true;
                steps.push_back(strike);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return JuggernautPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == 0)
                    {
                        PutAura(p, kJuggernaut, p);
                        m_rec.Note("Juggernaut's " + U(kJuggernaut) + " put on him by call, he the caster: " + HolderOf(p, kJuggernaut));
                        PlanExploration(st, camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                    }
                    else if (k == 1)
                    {
                        ReadMods(*p, reads);
                    }
                    else if (k == 2)
                    {
                        // the cast has begun: the charge is on him, with the bonus on the hit and one charge
                        ReadMods(*p, reads);
                        SpellAuraHolder* const charge = p->GetSpellAuraHolder(kCharge65156);
                        reads["charges"] = charge ? int64(charge->GetAuraCharges()) : -1;
                    }
                    else if (k == 3)
                    {
                        ReadMods(*p, reads);
                    }
                    return;
                }
                if (k == 0)
                {
                    DropForced();
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    return;
                }
                reads["charge"] = Holds(p, kCharge65156);
                if (k == 1)
                {
                    reads["intercept"] = p->HasSpellCooldown(kIntercept) ? 1 : 0;
                    reads["cooldown96216"] = p->HasSpellCooldown(kJuggernautCooldown) ? 1 : 0;
                    m_rec.Note(std::string("after Charge: 65156 ") + HolderOf(p, kCharge65156) + ", Intercept " +
                               (reads["intercept"] ? "on cooldown" : "not on cooldown") + ", 96216 " +
                               (reads["cooldown96216"] ? "on cooldown" : "not on cooldown"));
                    // Slam: all the rage, a hit for its cast and one for its hit
                    SetRage(*p, 1000);
                    ForceCleanHits(*p, 2);
                }
                else if (k == 2)
                {
                    reads["hit"] = HitAmounts(2, kSlamHit).empty() ? 0 : 1;
                    m_rec.Note(std::string("after Slam: the hit ") + (reads["hit"] ? "logged" : "not logged") + ", 65156 " +
                               HolderOf(p, kCharge65156));
                    // the charge put on him again by call, and a Mortal Strike armed
                    PutAura(p, kCharge65156, p);
                    reads["putAgain"] = Holds(p, kCharge65156);
                    SetRage(*p, 1000);
                    ForceCleanHit(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const charge = Kept(st, 1, "charge") == 1;
                bool const intercept = Kept(st, 1, "intercept") == 1;
                int64 const mortalMod = Kept(st, 1, "mortalMod");
                int64 const slamMod = Kept(st, 1, "slamHitMod");
                bool const hit = Kept(st, 2, "hit") == 1;
                bool const slamSpent = Kept(st, 2, "charge") == 0;
                bool const mortalSpent = Kept(st, 3, "charge") == 0 && Kept(st, 2, "putAgain") == 1;
                std::string const value = std::string("charge=") + (charge ? "y" : "n") + ",intercept=" + (intercept ? "y" : "n") + ",mods=" +
                                          std::to_string(mortalMod) + "/" + std::to_string(slamMod) + ",slam=" + (hit ? "y" : "n") + "/" +
                                          (slamSpent ? "y" : "n") + ",mortal=" + (mortalSpent ? "y" : "n");
                bool const ok = charge && intercept && mortalMod == kBonus && slamMod == kBonus && Kept(st, 2, "slamHitMod") == kBonus &&
                                Kept(st, 2, "charges") == 1 && hit && slamSpent && mortalSpent;
                std::string const detail =
                    "with Juggernaut Charge casts 96216 (Intercept's category, 15 s: Intercept is on cooldown) and 65156 at him "
                    "(+25 critical strike chance on the next Mortal Strike or Slam, one charge), as every one of 83 Charges of the "
                    "retail 4.3.4 sniff (build 15595, 2012-05-28) does; Slam's cast leaves it for Slam's hit (50782), whose cast end "
                    "spends it, and a Mortal Strike spends it too";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCharge = 100;
            static constexpr uint32 kSlam = 1464;
            static constexpr uint32 kSlamHit = 50782;
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kIntercept = 20252;                 ///< category 1158, 30000 ms
            static constexpr uint32 kJuggernaut = 64976;                ///< the talent
            static constexpr uint32 kJuggernautCooldown = 96216;        ///< category 1158, 15000 ms, a dummy at himself
            static constexpr uint32 kCharge65156 = 65156;               ///< aura 107 op 7 +25 on 0x2200000, one charge, 10000 ms
            static constexpr uint32 kWarAcademyRank3 = 84572;           ///< War Academy (10134), rank 3: tier 0
            static constexpr int64 kBonus = 25;
            static constexpr float kCamelYards = 20.0f;
            static constexpr size_t kSteps = 4;

            /// The critical strike chance his spell modifiers add to Mortal Strike and to Slam's hit, as the engine
            /// applies them (SPELLMOD_CRITICAL_CHANCE), rounded.
            void ReadMods(Player& p, std::map<std::string, int64>& reads)
            {
                float mortal = 0.0f;
                float hit = 0.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(kMortalStrike, SPELLMOD_CRITICAL_CHANCE, mortal);
                    mods->ApplySpellMod(kSlamHit, SPELLMOD_CRITICAL_CHANCE, hit);
                }
                reads["mortalMod"] = int64(mortal + 0.5f);
                reads["slamHitMod"] = int64(hit + 0.5f);
                m_rec.Note("the critical strike chance his modifiers add: Mortal Strike " + std::to_string(reads["mortalMod"]) + ", Slam's hit " +
                           std::to_string(reads["slamHitMod"]));
            }

            bool m_weapon = false;
        };
    }

    void RegisterWarriorJuggernautScenarios(Runner& r)
    {
        r.Register(new WarriorJuggernaut());
    }
}
