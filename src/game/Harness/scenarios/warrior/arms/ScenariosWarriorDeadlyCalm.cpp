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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorDeadlyCalm.cpp
 * @brief The scenario of Deadly Calm: no rage cost for ten seconds, a swing still gives rage (1899).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger
        /// Management 12296, Two-Handed Weapon Specialization 12712, Strikes of Opportunity 76838,
        /// War Academy rank 3 84572), of Deadly Calm (85730) and Inner Rage (1134), of Heroic Strike
        /// (78), Overpower (7384) and its window (60503) and of Rend (772) and its bleed (94009), as
        /// prints.py writes them from the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& DeadlyCalmPrints()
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
// 85730: 26 fields, fnv cd68ceb3
{ 85730, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", -576460752303423489 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1134: 26 fields, fnv bdc55b95
{ 1134, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectMiscValue_1", 2 }, { "eff0.EffectSpellClassMask.Flags", 4194368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7384: 49 fields, fnv 3d0de64e
{ 7384, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1062467535 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60503: 26 fields, fnv c745316f
{ 60503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1899 `warrior-deadly-calm`: a level 85 human warrior in Battle Stance with a two-hander, staged by War
         * Academy rank 3 (the first Arms talent), spells taught as a kit (Deadly Calm 85730, Heroic Strike, Overpower,
         * Rend), and a Camel. He and the Camel are held in combat with each other before each cast (out of combat his
         * rage decays before a cost is taken, Spell::CheckPower's precise regeneration), his rage is set to 1000 (100
         * rage) and a plain hit is armed. The rage a cast spends is 1000 less what he holds right after it. The steps,
         * 1.6 s apart (past the global cooldown):
         *  1. a Mortal Strike (12294) before Deadly Calm: it spends rage (the control);
         *  2. Deadly Calm: its aura (10000 ms) is on him and its cooldown is stored (120 s);
         *  3. inside the ten seconds a Mortal Strike, a Heroic Strike (78), an Overpower (7384, castable through the
         *     window 60503 put on him by call) and a Rend (772, its bleed 94009 read on the Camel in the cast's act):
         *     none spends rage;
         *  4. a white swing inside it, his rage set to 0 first: it gives rage;
         *  5. Inner Rage (1134) put on him by call, Deadly Calm's aura and cooldown taken off: Deadly Calm is refused
         *     with the caster-aurastate error (the spell's own exclusion, its ExcludeCasterAuraSpell 1134: "cannot be
         *     used during Inner Rage").
         *
         * `deadlyCalm`:
         * `control=<rage spent>,aura=<y/n>,cooldown=<y/n>,spent=<MS>/<HS>/<OP>/<Rend>,rend=<y/n>,
         * swing=<rage after>,innerRage=<refusal>`. OK at a control above 0, `aura=y`, `cooldown=y` (120 s stored: at
         * least 119), no rage spent by the four casts (a rage regeneration may only raise it), `rend=y` (the Rend
         * landed, so its `spent` is a Rend that was cast), a swing that left rage, and `innerRage=caster-aurastate`.
         * Both trees read the same line.
         */
        class WarriorDeadlyCalm : public WarriorStrikeScenario
        {
        public:
            WarriorDeadlyCalm() : WarriorStrikeScenario("warrior-deadly-calm", 1899, "deadlyCalm") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kMortalStrike, kDeadlyCalm, kHeroicStrike, kOverpower, kRend }; }

            // instant casts, read before the next step and a global cooldown apart
            uint32 CastEveryMs() const override { return 1600; }
            uint32 CastReadMs() const override { return 500; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                     // k0: its read arms the control
                steps.push_back(Strike(kMortalStrike));         // k1: the control
                Step calm = Strike(kDeadlyCalm);                // k2
                calm.aura = true;
                steps.push_back(calm);
                steps.push_back(Strike(kMortalStrike));         // k3
                steps.push_back(Strike(kHeroicStrike));         // k4
                Step overpower = Strike(kOverpower);            // k5
                overpower.critAllowed = true;
                steps.push_back(overpower);
                Step rend = Strike(kRend);                      // k6
                rend.aura = true;
                steps.push_back(rend);
                steps.push_back(Wait(1600));                    // k7: the white swing, in its act
                Step refused = Strike(kDeadlyCalm);             // k8
                refused.aura = true;
                refused.refusal = true;
                steps.push_back(refused);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return DeadlyCalmPrints(); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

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
                    if (k >= 1 && k <= 6)
                    {
                        reads["spent"] = int64(kRage) - int64(p->GetPower(POWER_RAGE));
                        if (k == 6)
                        {
                            reads["rendLanded"] = BleedView(*camel, p->GetObjectGuid(), kRendBleed).found ? 1 : 0;
                        }
                        m_rec.Note("after the cast: his rage " + U(p->GetPower(POWER_RAGE)) + " of " + U(kRage) + ", spent " + std::to_string(reads["spent"]));
                    }
                    if (k == 2)
                    {
                        reads["aura"] = Holds(p, kDeadlyCalm);
                        reads["cooldown"] = int64(p->GetSpellCooldownDelay(kDeadlyCalm));
                        m_rec.Note("Deadly Calm's aura " + HolderOf(p, kDeadlyCalm) + ", its cooldown " + std::to_string(reads["cooldown"]) + " s");
                    }
                    else if (k == 7)
                    {
                        HoldInCombat(*p, *camel);
                        SetRage(*p, 0);
                        DropForced();
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                        StrikeAt(*p, camel);
                        reads["swing"] = int64(p->GetPower(POWER_RAGE));
                        reads["calmHeld"] = Holds(p, kDeadlyCalm);
                        m_rec.Note("a white swing inside the ten seconds: his rage " + std::to_string(reads["swing"]) + ", Deadly Calm's aura " +
                                   std::to_string(reads["calmHeld"]));
                    }
                    return;
                }
                if (k == 4)
                {
                    // the window of Overpower, put on him by call (castable through it with no dodge)
                    PutAura(p, kWindow, p);
                    m_rec.Note("Overpower's window " + U(kWindow) + " put on him by call: " + HolderOf(p, kWindow));
                }
                else if (k == 7)
                {
                    // Inner Rage on him, Deadly Calm's aura and cooldown off
                    p->Auras().RemoveAurasDueToSpell(kDeadlyCalm);
                    PutAura(p, kInnerRage, p);
                    p->Casting().RemoveSpellCooldown(kDeadlyCalm, true);
                    m_rec.Note("Inner Rage " + HolderOf(p, kInnerRage) + ", Deadly Calm " + HolderOf(p, kDeadlyCalm) + ", its cooldown off");
                }
                if (k + 1 < kSteps && k != 7)
                {
                    HoldInCombat(*p, *camel);
                    SetRage(*p, kRage);
                    // step 6 is Rend, which rolls twice: the cast and its bleed
                    ForceCleanHits(*p, k == 5 ? 2 : 1);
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
                int64 const control = Kept(st, 1, "spent");
                bool const aura = Kept(st, 2, "aura") == 1;
                int64 const cooldown = Kept(st, 2, "cooldown");
                int64 const strike = Kept(st, 3, "spent");
                int64 const heroic = Kept(st, 4, "spent");
                int64 const overpower = Kept(st, 5, "spent");
                int64 const rend = Kept(st, 6, "spent");
                bool const rendLanded = Kept(st, 6, "rendLanded") == 1;
                int64 const swing = Kept(st, 7, "swing");
                int32 const refusal = CastFailedResult(8, kDeadlyCalm);
                std::string const value = "control=" + std::to_string(control) + ",aura=" + (aura ? "y" : "n") + ",cooldown=" +
                                          (cooldown >= 119 ? "y" : "n") + ",spent=" + std::to_string(strike) + "/" + std::to_string(heroic) +
                                          "/" + std::to_string(overpower) + "/" + std::to_string(rend) + ",rend=" + (rendLanded ? "y" : "n") +
                                          ",swing=" + std::to_string(swing) +
                                          ",innerRage=" + RefusalName(refusal);
                bool const ok = control > 0 && aura && cooldown >= 119 && strike <= 0 && heroic <= 0 && overpower <= 0 && rend <= 0 &&
                                rendLanded && swing > 0 && Kept(st, 7, "calmHeld") == 1 && refusal == SPELL_FAILED_CASTER_AURASTATE;
                std::string const detail =
                    "Deadly Calm (85730) makes every rage cost nothing for 10 s: Mortal Strike, Heroic Strike, Overpower and Rend spend "
                    "none while a Mortal Strike before it spent its cost, a white swing still gives rage (the retail 4.3.4 sniff, "
                    "build 15595, 2012-05-28: 0 of 71 rage-cost casts inside its 12 windows spent rage), its cooldown is 120 s, and "
                    "it is refused while Inner Rage (1134) is on him";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kDeadlyCalm = 85730;        ///< cost -100%, 10000 ms, 120 s, not with Inner Rage
            static constexpr uint32 kInnerRage = 1134;
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kOverpower = 7384;
            static constexpr uint32 kWindow = 60503;            ///< aura 262: Overpower castable with no dodge
            static constexpr uint32 kRend = 772;
            static constexpr uint32 kRendBleed = 94009;
            static constexpr uint32 kWarAcademyRank3 = 84572;   ///< War Academy (10134), rank 3: tier 0
            static constexpr uint32 kRage = 1000;               ///< 100 rage in the code's tenths
            static constexpr size_t kSteps = 9;

            /// A cast of `spell`, its cooldown taken off first.
            static Step Strike(uint32 spell)
            {
                Step strike = Cast(spell, false);
                strike.clearCooldown = true;
                return strike;
            }

            /// He and the Camel held in combat with each other, so that his rage does not decay before a cost is taken.
            static void HoldInCombat(Player& p, Creature& camel)
            {
                camel.Combat().AddThreat(&p, 100.0f);
                p.Combat().SetInCombatWith(&camel);
                camel.Combat().SetInCombatWith(&p);
            }

            bool m_weapon = false;
        };
    }

    void RegisterWarriorDeadlyCalmScenarios(Runner& r)
    {
        r.Register(new WarriorDeadlyCalm());
    }
}
