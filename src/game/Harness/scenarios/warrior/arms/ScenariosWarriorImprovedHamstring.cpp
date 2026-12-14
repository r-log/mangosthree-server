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
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorImprovedHamstring.cpp
 * @brief The scenarios of Improved Hamstring's root and of the warrior's stacking pairs (1878, 1879).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296,
        /// Two-Handed
        /// Weapon Specialization 12712, Strikes of Opportunity 76838), of the talents that carry Improved Hamstring's
        /// tier (War
        /// Academy rank 3 84572, Field Dressing rank 2 84580, Blitz rank 2 80977, Tactical Mastery rank 2 12676, Drums
        /// of War
        /// rank 2 12963), of Improved Hamstring (12668, 12289) and its root (23694), and of Hamstring (1715), as
        /// prints.py writes
        /// them from the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& HamstringRootPrints()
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
// 84580: 72 fields, fnv 7ce72c5f
{ 84580, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 80977: 49 fields, fnv 9d454427
{ 80977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12676: 26 fields, fnv 02488358
{ 12676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2199023255552 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12963: 26 fields, fnv 8ccb7c48
{ 12963, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 917512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12668: 49 fields, fnv 4a03e08a
{ 12668, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 23694 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12289: 49 fields, fnv 1342bdcb
{ 12289, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 23694 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23694: 26 fields, fnv d54f866c
{ 23694, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12721: 26 fields, fnv bff18737
{ 12721, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89344: 26 fields, fnv cbf3c2ac
{ 89344, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The fingerprints of the pairs 1879 puts together: Hamstring (1715) and its root (23694), Rend's bleed
        /// (94009) and
        /// Deep Wounds' bleed (12721), and the Armor scroll 89344 (Defensive Stance 71 is in the base prints).
        std::vector<SpellPrint> const& StackingPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23694: 26 fields, fnv d54f866c
{ 23694, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12721: 26 fields, fnv bff18737
{ 12721, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89344: 26 fields, fnv cbf3c2ac
{ 89344, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1878 `warrior-improved-hamstring`: a level 85 human warrior in Battle Stance, Improved Hamstring rank 2
         * (12668: a
         * proc cooldown of 30 s, a root of 5 s, effect 0) staged by its talents (War Academy rank 3, Field Dressing
         * rank 2 and
         * Blitz rank 2 are tier 0's seven points, Tactical Mastery rank 2 and Drums of War rank 2 tier 1's four: the
         * ten points
         * tier 2 asks for), and a Camel three yards ahead. Each Hamstring (1715) is cast by call from his own spell
         * list at the
         * Camel (rage full, the cooldown off, a plain hit armed), the Camel's root (23694) taken off it first, so that
         * a root
         * at the read is the root that cast gave; the casts are 12 s apart or less, so that the Camel (15 s of
         * Hamstring)
         * holds the warrior's Hamstring at every re-application but the first. The proc cooldown runs on the stepped
         * clock:
         *  - `first`: no Hamstring on the Camel before: no root;
         *  - `second`: 1.6 s after (a re-application, past the 1 s global cooldown of the rank): the root;
         *  - `third`: 2 s after that, inside the 30 s: no root;
         *  - `after30`: 30 s after the second's root (casts every 10 s in between, each inside the cooldown): the root;
         *  - then rank 1 (12289: 60 s) in place of rank 2, put on him by call, he its caster: `r1first`, 32 s after
         *    `after30` (the cooldown of rank 2 over): the root; `r1after30`, 30 s on: no root; `r1after60`, 62 s after
         *    `r1first`: the root.
         * Retail (the retail 4.3.4 sniff, build 15595, 2012-05-28, packet 34066 among 18 casts of 23694): 17 of 20
         * repeat
         * Hamstrings within 8 s got a root, the 3 without inside 30 s of the last; the patch 4.0.1 cooldowns are 60 and
         * 30 s.
         *
         * `improvedHamstring`:
         * `first=<root>,second=..,third=..,after30=..,r1first=..,r1after30=..,r1after60=..,rootMs=<the
         * second's root length>`, a root as `23694` or `none`. OK at `first=none,second=23694,third=none,after30=23694,
         * r1first=23694,r1after30=none,r1after60=23694,rootMs=5000` on the head. Master reads `23694` at every cast
         * (BUG): the
         * aura's trigger spell goes off on every Hamstring. `r1first` is a key the plan's line does not name: it primes
         * rank 1's 60 s so that the two reads after it are meaningful.
         */
        class WarriorImprovedHamstring : public WarriorStrikeScenario
        {
        public:
            WarriorImprovedHamstring() : WarriorStrikeScenario("warrior-improved-hamstring", 1878, "improvedHamstring") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ArmsTalents({ kWarAcademyRank3, kFieldDressingRank2, kBlitzRank2, kTacticalMasteryRank2, kDrumsOfWarRank2,
                                     kImprovedHamstringRank2 });
            }

            std::vector<uint32> KitSpells() const override { return { kHamstring }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kGaps[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HamstringRootPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    return;
                }
                if (!atRead)
                {
                    camel->RemoveAurasDueToSpell(kRoot);
                    p->RemoveSpellCooldown(kHamstring, true);
                    SetRage(*p, 1000);
                    ForceCleanHit(*p);
                    reads["held"] = Holds(camel, kHamstring);
                    p->CastSpell(camel, kHamstring, false);
                    // the cast landed: the Camel holds his Hamstring at its full duration (nothing runs between the
                    // cast and
                    // this read, so a fresh or just refreshed holder reads equal)
                    SpellAuraHolder* const held = camel->GetSpellAuraHolder(kHamstring, p->GetObjectGuid());
                    reads["landed"] = held && held->GetAuraDuration() == held->GetAuraMaxDuration() ? 1 : 0;
                    return;
                }
                reads["root"] = Holds(camel, kRoot);
                reads["rootMs"] = HolderDuration(camel, kRoot);
                if (k == kAfter30)
                {
                    p->RemoveAurasDueToSpell(kRank2);
                    PutAura(p, kRank1, p);
                    m_rec.Note("rank 2 taken off him and rank 1 put on him by call, he its caster: " + HolderOf(p, kRank2) + ", " +
                               HolderOf(p, kRank1));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                static uint32 const roles[] = { kFirst, kSecond, kThird, kAfter30, kR1First, kR1After30, kR1After60 };
                static char const* const names[] = { "first", "second", "third", "after30", "r1first", "r1after30", "r1after60" };
                static bool const wantRoot[] = { false, true, false, true, true, false, true };
                std::string value;
                std::string landed;
                bool ok = true;
                for (size_t i = 0; i < 7; ++i)
                {
                    int64 const root = Kept(st, roles[i], "root");
                    value += std::string(i ? "," : "") + names[i] + "=" + (root == 1 ? "23694" : root == 0 ? "none" : "unread");
                    ok = ok && root == (wantRoot[i] ? 1 : 0);
                    // every re-application finds the warrior's Hamstring on the Camel; the first finds none
                    ok = ok && Kept(st, roles[i], "held") == (i == 0 ? 0 : 1);
                    // a read of none means a cast that landed and gave no root, not a cast that never landed
                    landed += (i ? "/" : "") + std::to_string(Kept(st, roles[i], "landed"));
                    ok = ok && Kept(st, roles[i], "landed") == 1;
                }
                int64 const rootMs = Kept(st, kSecond, "rootMs");
                value += ",rootMs=" + std::to_string(rootMs);
                ok = ok && rootMs == 5000;
                std::string const detail =
                    "Improved Hamstring roots (23694, 5 s) only a re-applied Hamstring, at most once in 30 s at rank 2 and in 60 s "
                    "at rank 1 (the cooldown runs on the stepped clock); each cast landed (the Camel held his Hamstring at its "
                    "full duration after it), landed=" + landed;
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHamstring = 1715;
            static constexpr uint32 kRoot = 23694;
            static constexpr uint32 kRank1 = 12289;
            static constexpr uint32 kRank2 = 12668;
            static constexpr uint32 kWarAcademyRank3 = 84572;
            static constexpr uint32 kFieldDressingRank2 = 84580;
            static constexpr uint32 kBlitzRank2 = 80977;
            static constexpr uint32 kTacticalMasteryRank2 = 12676;
            static constexpr uint32 kDrumsOfWarRank2 = 12963;
            static constexpr uint32 kImprovedHamstringRank2 = 12668;

            /// The steps and the time each takes to the next: the settle, the three casts of the first 4 s, casts 10 s
            /// apart
            /// to the one 32 s after the second, and the same for rank 1 (32 s after the swap, then 30 s, then 32 s).
            static constexpr uint32 kSteps = 16;
            static constexpr uint32 kFirst = 1;
            static constexpr uint32 kSecond = 2;
            static constexpr uint32 kThird = 3;
            static constexpr uint32 kAfter30 = 6;
            static constexpr uint32 kR1First = 9;
            static constexpr uint32 kR1After30 = 12;
            static constexpr uint32 kR1After60 = 15;
            static constexpr uint32 kGaps[kSteps] = { 600, 1600, 2000, 10000, 10000, 10000, 10000, 10000, 12000, 10000, 10000,
                                                      10000, 10000, 10000, 12000, 2500 };
        };

        /**
         * S1879 `warrior-arms-stacking`: a level 85 human warrior and a Camel. By call, with him the caster, the pairs
         * that
         * stand together at retail are put on one unit in both orders: Hamstring (1715) and its root (23694), Rend's
         * bleed
         * (94009) and Deep Wounds' bleed (12721) on the Camel; Defensive Stance (71, entered by its triggered
         * self-cast)
         * and the Armor scroll 89344 on him. Each aura is taken off before the pair is put on.
         *
         * `armsStacking`: `hamstring=<both held in the first order>/<in the second>,rend=../..,stance=../..`, each
         * `yes` or
         * `no`. OK at `hamstring=yes/yes,rend=yes/yes,stance=yes/yes` on both trees: the master's stacking arms and the
         * head's
         * table (Spells::WarriorSpellsStack) answer the same pairs.
         */
        class WarriorArmsStacking : public WarriorProofScenario
        {
        public:
            WarriorArmsStacking() : WarriorProofScenario("warrior-arms-stacking", 1879, "armsStacking") {}

        protected:
            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override { return { Wait(500), Wait(1000) }; }

            std::vector<SpellPrint> Prints() const override { return StackingPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k != 1 || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["hamstring0"] = Together(camel, p, 1715, 23694, false);
                reads["hamstring1"] = Together(camel, p, 1715, 23694, true);
                reads["rend0"] = Together(camel, p, 94009, 12721, false);
                reads["rend1"] = Together(camel, p, 94009, 12721, true);
                // the scroll on him, then the stance; then the stance, then the scroll
                EnterStance(*p, kBattleStance);
                p->RemoveAurasDueToSpell(kScroll);
                PutAura(p, kScroll, p);
                EnterStance(*p, kDefensiveStance);
                reads["stance0"] = Holds(p, kDefensiveStance) && Holds(p, kScroll) ? 1 : 0;
                EnterStance(*p, kBattleStance);
                p->RemoveAurasDueToSpell(kScroll);
                EnterStance(*p, kDefensiveStance);
                PutAura(p, kScroll, p);
                reads["stance1"] = Holds(p, kDefensiveStance) && Holds(p, kScroll) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                static char const* const keys[] = { "hamstring", "rend", "stance" };
                std::string value;
                bool ok = true;
                for (size_t i = 0; i < 3; ++i)
                {
                    int64 const a = Kept(st, 1, (std::string(keys[i]) + "0").c_str());
                    int64 const b = Kept(st, 1, (std::string(keys[i]) + "1").c_str());
                    value += std::string(i ? "," : "") + keys[i] + "=" + (a == 1 ? "yes" : "no") + "/" + (b == 1 ? "yes" : "no");
                    ok = ok && a == 1 && b == 1;
                }
                std::string const detail =
                    "Hamstring and its root, Rend's bleed and Deep Wounds' bleed, and Defensive Stance and an Armor scroll stand "
                    "together in either order";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kScroll = 89344;
            static constexpr uint32 kSteps = 2;

            /// `first` and `second` put on `camel` by call, he their caster, `second` first when `reversed`; 1 when
            /// both are
            /// held afterwards. Both are taken off first.
            static int64 Together(Unit* camel, Unit* caster, uint32 first, uint32 second, bool reversed)
            {
                camel->RemoveAurasDueToSpell(first);
                camel->RemoveAurasDueToSpell(second);
                PutAura(camel, reversed ? second : first, caster);
                PutAura(camel, reversed ? first : second, caster);
                return Holds(camel, first) && Holds(camel, second) ? 1 : 0;
            }
        };
    }

    void RegisterWarriorImprovedHamstringScenarios(Runner& r)
    {
        r.Register(new WarriorImprovedHamstring());
        r.Register(new WarriorArmsStacking());
    }
}
