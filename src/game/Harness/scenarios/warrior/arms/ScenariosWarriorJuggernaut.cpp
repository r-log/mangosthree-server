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
#include "spells/SpellModMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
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
        /// Juggernaut's four spells (64976, 96216, 65156 and Intercept's 96215), of Charge (100) and what it casts
        /// (7922, 109128, 34846), of Intercept (20252) and its stun (20253), of Slam (1464) and its hit (50782), and
        /// of Rend (772), its bleed (94009), Blood Frenzy rank 2 (29859) and what it casts (30070, 46857, 92576), as
        /// prints.py writes them from the client data; the base prints come from WarriorPrints.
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
// 96215: 26 fields, fnv 542a8aa6
{ 96215, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35651584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29859: 72 fields, fnv be0efbdb
{ 29859, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1152921573326323744 }, { "eff0.EffectTriggerSpell", 30070 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 109 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 68719476768 }, { "eff1.EffectTriggerSpell", 46857 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 92576 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 30070: 26 fields, fnv 0e05014a
{ 30070, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46857: 26 fields, fnv 356a9ab8
{ 46857, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92576: 26 fields, fnv f86369fd
{ 92576, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1897 `warrior-juggernaut`: a level 85 human warrior in Battle Stance with a two-hander, staged by War
         * Academy rank 3 (the first Arms talent), Juggernaut (64976) and Blood Frenzy rank 2 (29859) put on him by
         * call with him their caster (a deep talent is never taught), a Camel 20 yards ahead and a second Camel 14
         * yards to its side (Intercept's target). The steps:
         *  1. Charge (100) at the first Camel: Juggernaut's two spells are cast at him, 96216 (the spell whose
         *     category 1158 is Intercept's, 15000 ms: Intercept's stored cooldown is read, 15 s) and 65156 (+25
         *     critical strike chance on a mask that holds Mortal Strike and Slam's two spells, one charge, 10000 ms);
         *     the mods his holder gives Mortal Strike and Slam's hit (50782) are read right after the cast;
         *  2. Rend (772): its finish casts Blood Frenzy's two debuffs 30070 and 46857 at the Camel, spells with no
         *     class options of their own, which a check-proc row that let every cast through would count as casts
         *     that spend the charge: 65156 must still be held with its one charge. Rend's bleed is then taken off;
         *  3. a Mortal Strike (12294): it spends the charge (the retail sniff: 55 of 55 early removals of 65156).
         *     The charge is then put on him again by call;
         *  4. a Slam (1464) whose hit roll is forced to miss (the fixture's melee seam): a missed target gets no
         *     effects, so Slam's hit (50782) is never cast, and the charge read after it shows what Slam's cast end
         *     did to it: it must stay (the cast end of 1464 comes before the hit it would keep the charge for);
         *  5. a Slam with its hit forced: the hit (50782) is logged, its own cast end spends the charge, which its
         *     hit keeps (the +25 on the hit rests on the engine's kept-modifier rule, by code reading: the scenario
         *     reads the bonus at the cast's start, never the chance in the hit);
         *  6. Intercept (20252) in Berserker Stance at the second Camel, with the cooldowns of Charge, of Intercept
         *     and of 96215 (step 1's Charge put its category on it) taken off by call first: Intercept casts 96215 at
         *     him (category 1219, Charge's, 30000 ms less Juggernaut's 2000 ms on Charge's mask: 28 s), read from
         *     Charge's stored cooldown.
         *
         * `juggernaut`: `charge=<65156 y/n>,intercept=<Intercept's cooldown in s>,mods=<Mortal Strike>/<Slam hit>,
         * rend=<charge kept y/n>/<30070 y/n>/<46857 y/n>,mortal=<spent y/n>,slamMiss=<charge kept y/n>/<hit y/n>,
         * slam=<hit y/n>/<spent y/n>,shared=<Charge's cooldown in s>`. OK at `charge=y,intercept=15,mods=25/25,
         * rend=y/y/y,mortal=y,slamMiss=y/n,slam=y/y,shared=28`; a cooldown one second short is read when the wall
         * clock moved between the cast and the read (1815 does the same). Master: Charge casts neither spell, so
         * 65156 is put on by call in the read of step 1 and every later step reads the same charge: `charge=n,
         * intercept=0,mods=0/0,rend=n/y/y` (Blood Frenzy's two casts spend it), `mortal=y`, `slamMiss=n/n` (Slam's
         * cast end spends it before the hit), `slam=y/y` and `shared=0` (BUG).
         */
        class WarriorJuggernaut : public WarriorStrikeScenario
        {
        public:
            WarriorJuggernaut() : WarriorStrikeScenario("warrior-juggernaut", 1897, "juggernaut") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kCharge, kSlam, kMortalStrike, kRend, kIntercept }; }

            float TargetDistance() const override { return kCamelYards; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                // the second Camel, to the side of the first and level with it
                return { std::make_pair(0.0f, -kBesideYards) };
            }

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
                steps.push_back(Wait(600));                     // k0: Juggernaut and Blood Frenzy put on him
                Step charge = Cast(kCharge, false);             // k1
                charge.aura = true;
                charge.clearCooldown = true;
                steps.push_back(charge);
                Step rend = Cast(kRend, false);                 // k2
                rend.aura = true;
                rend.clearCooldown = true;
                steps.push_back(rend);
                Step strike = Cast(kMortalStrike, false);       // k3
                strike.clearCooldown = true;
                steps.push_back(strike);
                steps.push_back(SlamStep());                    // k4: the hit roll forced to miss
                steps.push_back(SlamStep());                    // k5: the damage log is of 50782
                Step intercept = Wait(600);                     // k6: its act is his Intercept at the second Camel
                intercept.target = 1;
                steps.push_back(intercept);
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
                        PutAura(p, kBloodFrenzy, p);
                        m_rec.Note("Juggernaut's " + U(kJuggernaut) + " put on him by call, he the caster: " + HolderOf(p, kJuggernaut) +
                                   "; Blood Frenzy rank 2's " + U(kBloodFrenzy) + ": " + HolderOf(p, kBloodFrenzy));
                        reads["clock"] = int64(WorldClock::NowUnix());
                        PlanExploration(st, camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                    }
                    else if (k == 1 || k == 5)
                    {
                        // the cast has begun (Charge is over): the modifiers his charge holder gives the two spells
                        ReadMods(*p, reads);
                    }
                    else if (k == 6)
                    {
                        // Berserker Stance, rage, and the cooldowns of both charges taken off, then Intercept
                        EnterStance(*p, kBerserkerStance);
                        SetRage(*p, 1000);
                        p->Casting().RemoveSpellCooldown(kIntercept, true);
                        p->Casting().RemoveSpellCooldown(kCharge, true);
                        // step 1's Charge put its category (1219) on 96215 too
                        p->Casting().RemoveSpellCooldown(kInterceptChargeCooldown, true);
                        PlanExploration(st, camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                        reads["clockBefore"] = int64(WorldClock::NowUnix());
                        reads["cast"] = CastAsHandler(p, kIntercept, camel, uint8(k + 1)) ? 1 : 0;
                        reads["sharedCd"] = int64(p->GetSpellCooldownDelay(kCharge));
                        reads["clockAfter"] = int64(WorldClock::NowUnix());
                        m_rec.Note("he is in " + StanceName(p->GetShapeshiftForm()) + " stance; his " + U(kIntercept) +
                                   " at the second Camel; Charge's cooldown in seconds: " + std::to_string(reads["sharedCd"]));
                    }
                    return;
                }
                if (k == 0)
                {
                    DropForced();
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    return;
                }
                if (k == 6)
                {
                    return;
                }
                SpellAuraHolder* const charge = p->Auras().GetSpellAuraHolder(kCharge65156);
                reads["charge"] = charge ? 1 : 0;
                reads["charges"] = charge ? int64(charge->GetAuraCharges()) : -1;
                if (k == 1)
                {
                    reads["clock"] = int64(WorldClock::NowUnix());
                    reads["interceptCd"] = int64(p->GetSpellCooldownDelay(kIntercept));
                    reads["cooldown96216"] = p->HasSpellCooldown(kJuggernautCooldown) ? 1 : 0;
                    m_rec.Note(std::string("after Charge: 65156 ") + HolderOf(p, kCharge65156) + ", Intercept's cooldown " +
                               std::to_string(reads["interceptCd"]) + " s, 96216 " +
                               (reads["cooldown96216"] ? "on cooldown" : "not on cooldown"));
                    if (!charge)
                    {
                        // a tree whose Charge casts no 65156: the charge is put on him by call, so that the steps
                        // after it read what each tree does with the same charge
                        PutAura(p, kCharge65156, p);
                        m_rec.Note("65156 put on him by call (his Charge did not cast it): " + HolderOf(p, kCharge65156));
                    }
                    // Rend rolls twice: the cast and its bleed
                    SetRage(*p, 1000);
                    ForceCleanHits(*p, 2);
                }
                else if (k == 2)
                {
                    reads["frenzy"] = Holds(camel, kDebuff);
                    reads["trauma"] = Holds(camel, kTrauma);
                    m_rec.Note("after Rend: 65156 " + HolderOf(p, kCharge65156) + ", the Camel's 30070 " + std::to_string(reads["frenzy"]) +
                               ", 46857 " + std::to_string(reads["trauma"]) + "; Rend's bleed taken off");
                    camel->Auras().RemoveAurasByCasterSpell(kRendBleed, p->GetObjectGuid());
                    Arm(*p);
                }
                else if (k == 3)
                {
                    m_rec.Note(std::string("after Mortal Strike: 65156 ") + HolderOf(p, kCharge65156));
                    // the charge put on him again by call, and a Slam armed to miss
                    PutAura(p, kCharge65156, p);
                    reads["putAgain"] = Holds(p, kCharge65156);
                    SetRage(*p, 1000);
                    DropForced();
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Miss);
                }
                else if (k == 4)
                {
                    reads["hit"] = HitAmounts(k, kSlamHit).empty() ? 0 : 1;
                    m_rec.Note(std::string("after the Slam that missed: the hit ") + (reads["hit"] ? "logged" : "not logged") + ", 65156 " +
                               HolderOf(p, kCharge65156));
                    // Slam: all the rage, a hit for its cast and one for its hit
                    SetRage(*p, 1000);
                    ForceCleanHits(*p, 2);
                }
                else if (k == 5)
                {
                    reads["hit"] = HitAmounts(k, kSlamHit).empty() ? 0 : 1;
                    m_rec.Note(std::string("after Slam: the hit ") + (reads["hit"] ? "logged" : "not logged") + ", 65156 " +
                               HolderOf(p, kCharge65156));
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
                int64 const intercept = Kept(st, 1, "interceptCd");
                bool const interceptOk = DelayIs(intercept, kInterceptCooldownS, Kept(st, 0, "clock"), Kept(st, 1, "clock"));
                int64 const mortalMod = Kept(st, 1, "mortalMod");
                int64 const slamMod = Kept(st, 1, "slamHitMod");
                bool const rendKept = Kept(st, 2, "charge") == 1 && Kept(st, 2, "charges") == 1;
                bool const frenzy = Kept(st, 2, "frenzy") == 1;
                bool const trauma = Kept(st, 2, "trauma") == 1;
                bool const mortalSpent = Kept(st, 3, "charge") == 0 && Kept(st, 3, "putAgain") == 1;
                bool const missKept = Kept(st, 4, "charge") == 1;
                bool const missHit = Kept(st, 4, "hit") == 1;
                bool const hit = Kept(st, 5, "hit") == 1;
                bool const slamSpent = Kept(st, 5, "charge") == 0;
                int64 const shared = Kept(st, 6, "sharedCd");
                bool const sharedOk = Kept(st, 6, "cast") == 1 &&
                                      DelayIs(shared, kSharedCooldownS, Kept(st, 6, "clockBefore"), Kept(st, 6, "clockAfter"));
                std::string const value = std::string("charge=") + (charge ? "y" : "n") + ",intercept=" + std::to_string(intercept) +
                                          ",mods=" + std::to_string(mortalMod) + "/" + std::to_string(slamMod) + ",rend=" +
                                          (rendKept ? "y" : "n") + "/" + (frenzy ? "y" : "n") + "/" + (trauma ? "y" : "n") + ",mortal=" +
                                          (mortalSpent ? "y" : "n") + ",slamMiss=" + (missKept ? "y" : "n") + "/" + (missHit ? "y" : "n") +
                                          ",slam=" + (hit ? "y" : "n") + "/" + (slamSpent ? "y" : "n") + ",shared=" + std::to_string(shared);
                bool const ok = charge && interceptOk && mortalMod == kBonus && slamMod == kBonus && Kept(st, 5, "slamHitMod") == kBonus &&
                                rendKept && frenzy && trauma && mortalSpent && missKept && !missHit && hit && slamSpent && sharedOk;
                std::string const detail =
                    "with Juggernaut Charge casts 96216 (Intercept's category, 15 s) and 65156 at him (+25 critical strike chance on "
                    "the next Mortal Strike or Slam, one charge), as every one of 83 Charges of the retail 4.3.4 sniff (build 15595, "
                    "2012-05-28) does; only Mortal Strike and Slam's hit spend the charge: a Rend with Blood Frenzy and a Slam whose "
                    "hit missed leave it, a Slam's hit spends it at its cast end, and a Mortal Strike spends it; Intercept casts 96215 "
                    "(Charge's category), so Charge waits 30 s less Juggernaut's 2 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCharge = 100;
            static constexpr uint32 kSlam = 1464;
            static constexpr uint32 kSlamHit = 50782;
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kRend = 772;
            static constexpr uint32 kRendBleed = 94009;
            static constexpr uint32 kIntercept = 20252;         ///< category 1158, 30000 ms
            static constexpr uint32 kJuggernaut = 64976;        ///< the talent
            static constexpr uint32 kJuggernautCooldown = 96216;    ///< category 1158, 15000 ms, a dummy at himself
            static constexpr uint32 kInterceptChargeCooldown = 96215;   ///< category 1219, 30000 ms, a dummy at himself
            static constexpr uint32 kCharge65156 = 65156;       ///< aura 107 op 7 +25 on 0x2200000, one charge, 10 s
            static constexpr uint32 kBloodFrenzy = 29859;       ///< Blood Frenzy rank 2: aura 109 x2 and aura 42
            static constexpr uint32 kDebuff = 30070;            ///< +4% physical damage taken
            static constexpr uint32 kTrauma = 46857;            ///< +30% bleed damage taken, 60000 ms
            static constexpr uint32 kWarAcademyRank3 = 84572;   ///< War Academy (10134), rank 3: tier 0
            static constexpr int64 kBonus = 25;
            static constexpr int64 kInterceptCooldownS = 15;    ///< 96216's category recovery, 15000 ms
            static constexpr int64 kSharedCooldownS = 28;       ///< 96215's 30000 ms less Juggernaut's 2000 ms
            static constexpr float kCamelYards = 20.0f;
            static constexpr float kBesideYards = 14.0f;
            static constexpr size_t kSteps = 7;

            /// A cast of Slam at the Camel. No category of the steps judges it (the damage log is of the hit 50782, and
            /// the first of the two misses it): the scenario's own reads judge the cast.
            static Step SlamStep()
            {
                Step slam = Cast(kSlam, false);
                slam.clearCooldown = true;
                slam.refusal = true;
                return slam;
            }

            /// All the rage and a plain hit for the next cast.
            static void Arm(Player& p)
            {
                SetRage(p, 1000);
                ForceCleanHit(p);
            }

            /// Whether a stored cooldown read as `delay` seconds is `want`: a read taken a second late, which the wall
            /// clock moving between `before` and `after` allows, is `want` less one (the cooldown store and its read
            /// both take WorldClock::NowUnixMs()).
            static bool DelayIs(int64 delay, int64 want, int64 before, int64 after)
            {
                return delay == want || (delay == want - 1 && after > before);
            }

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
                m_rec.Note("the critical strike chance his modifiers add: Mortal Strike " + std::to_string(reads["mortalMod"]) +
                           ", Slam's hit " + std::to_string(reads["slamHitMod"]));
            }

            bool m_weapon = false;
        };
    }

    void RegisterWarriorJuggernautScenarios(Runner& r)
    {
        r.Register(new WarriorJuggernaut());
    }
}
