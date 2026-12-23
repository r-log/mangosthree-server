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
 * @file ScenariosWarriorIncite.cpp
 * @brief The scenario of Incite: the guaranteed Heroic Strike critical a Heroic Strike critical starts, and that the
 * guaranteed critical starts nothing again (1905).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1905: Mortal Strike (12294), Anger Management (12296), Two-Handed Weapon Specialization
        /// (12712), Strikes of Opportunity (76838) and War Academy rank 3 (84572) the Arms staging puts on him, Incite
        /// rank 3 (50687) and the buff it casts (86627), and Heroic Strike (78), as prints.py writes them from the
        /// client data; the base prints (the stances, Defensive State, Victorious State and
        /// Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& IncitePrints()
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
// 50687: 49 fields, fnv 7fda3f1a
{ 50687, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 86627 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86627: 26 fields, fnv 43f4dfba
{ 86627, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1905 `warrior-incite`: a level 85 human warrior in Battle Stance with a two-hander and a Camel three yards
         * ahead, staged as an Arms warrior (War Academy rank 3 names the tree, Mortal Strike taught) with Incite rank 3
         * (50687, a Protection rank taught by its spell: the passive only, +15 percent critical on Heroic Strike and a
         * 100 percent proc of 86627) and Heroic Strike, he and the Camel held in combat, rage 100, a plain hit forced
         * for each cast (a critical forced only where the step says so):
         *  0. Heroic Strike, a forced critical: Incite's buff (86627: +200 percent critical on Heroic Strike, one
         *     charge, 10000 ms) on him;
         *  1. Heroic Strike, no critical forced: the buff makes it a critical (its charge goes at the cast end, before
         *     the hit, where Incite's row on 86627 stamps the game time into his Incite holder), and the guaranteed
         *     critical, at the stamped time, starts the buff no more;
         *  2. the buff taken off him, Mortal Strike, a forced critical: no buff (Incite answers Heroic Strike's
         *     criticals only: the database row of Rel22_16_039);
         *  3. Heroic Strike, a forced critical again: the buff (the guaranteed critical cleared the stamp, so a natural
         *     one starts it as step 0 did).
         *
         * The client's text of Incite reads "... gives your Heroic Strike criticals a $h% chance to cause the next
         * Heroic Strike to also be a critical strike. These guaranteed criticals cannot re-trigger the Incite effect."
         * The master answers the guaranteed critical's hit with the proc like any other critical, so step 1 casts 86627
         * again and a rank 3 warrior's Heroic Strikes crit for as long as he keeps casting them.
         *
         * `incite`: `first=<buff y/n>/<crit c or h>,second=<crit c or h>/<buff y/n>,mortal=<buff y/n>,again=<buff
         * y/n>`. OK at `incite=first=y/c,second=c/n,mortal=n,again=y`, with step 2's Mortal Strike a
         * critical that landed; the master's step 1 starts the buff again (`second=c/y`: BUG).
         */
        class WarriorIncite : public WarriorStrikeScenario
        {
        public:
            WarriorIncite() : WarriorStrikeScenario("warrior-incite", 1905, "incite") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kInciteRank3, kMortalStrike, kHeroicStrike }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(2200));                // k0: Heroic Strike, a forced critical
                steps.push_back(Wait(2200));                // k1: Heroic Strike with the buff
                steps.push_back(Wait(2200));                // k2: Mortal Strike, a forced critical
                steps.push_back(Wait(2200));                // k3: Heroic Strike, a forced critical
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return IncitePrints(); }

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
                if (atRead)
                {
                    reads["buff"] = Holds(p, kBuff);
                    m_rec.Note(std::string("Incite's buff ") + (reads["buff"] ? "on him" : "not on him"));
                    return;
                }
                // he and the Camel in combat first, then the rage set, the cooldown off and every outcome armed
                camel->Combat().AddThreat(p, 100.0f);
                p->Combat().SetInCombatWith(camel);
                camel->Combat().SetInCombatWith(p);
                DropForced();
                DropForcedProcs();
                uint32 const spell = k == 2 ? kMortalStrike : kHeroicStrike;
                if (k == 2 || k == 3)
                {
                    p->Auras().RemoveAurasDueToSpell(kBuff);
                }
                p->Casting().RemoveSpellCooldown(spell, true);
                SetRage(*p, 1000);
                Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                if (k != 1)
                {
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                }
                reads["held"] = Holds(p, kBuff);
                reads["cast"] = int64(CastAsHandler(p, spell, camel, uint8(k + 1)));
                p->Combat().AttackStop();
                DropForced();
                m_rec.Note("his " + U(spell) + " at the Camel: cast " + std::to_string(reads["cast"]) + ", Incite's buff held before it: " +
                           (reads["held"] ? "yes" : "no"));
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
                auto yes = [](int64 value) { return value == 1 ? "y" : "n"; };
                int64 const first = Kept(st, 0, "buff");
                int64 const second = Kept(st, 1, "buff");
                int64 const mortal = Kept(st, 2, "buff");
                int64 const again = Kept(st, 3, "buff");
                bool const crit0 = CritIn(0, kHeroicStrike);
                bool const crit1 = CritIn(1, kHeroicStrike);
                std::string const value = std::string("first=") + yes(first) + "/" + (crit0 ? "c" : "h") + ",second=" +
                                          (crit1 ? "c" : "h") + "/" + yes(second) + ",mortal=" + yes(mortal) + ",again=" + yes(again);
                bool const ok = first == 1 && crit0 && Kept(st, 1, "held") == 1 && crit1 && second == 0 && mortal == 0 && CritIn(2, kMortalStrike) && again == 1 &&
                                Kept(st, 0, "cast") == int64(kHeroicStrike) && Kept(st, 1, "cast") == int64(kHeroicStrike) &&
                                Kept(st, 2, "cast") == int64(kMortalStrike) && Kept(st, 3, "cast") == int64(kHeroicStrike);
                std::string const detail =
                    "a Heroic Strike critical gives Incite's buff (86627), the next Heroic Strike is a critical and gives no buff, a "
                    "Mortal Strike critical gives none, and the Heroic Strike critical after the guaranteed one gives it again; the "
                    "master's guaranteed critical starts the buff again";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Incite's buff: +200 critical on Heroic Strike, one charge
            static constexpr uint32 kBuff = 86627;
            /// Incite (Protection), rank 3: the proc of 86627
            static constexpr uint32 kInciteRank3 = 50687;
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kHeroicStrike = 78;
            /// War Academy (10134), rank 3: names the Arms tree
            static constexpr uint32 kWarAcademyRank3 = 84572;
            static constexpr size_t kSteps = 4;

            bool m_weapon = false;

            /// Whether the first damage log of `spell` in step k's windows is a critical.
            bool CritIn(uint32 k, uint32 spell) const
            {
                std::vector<std::string> const hits = HitAmounts(k, spell);
                return !hits.empty() && hits[0].back() == 'c';
            }
        };
    }

    void RegisterWarriorInciteScenarios(Runner& r)
    {
        r.Register(new WarriorIncite());
    }
}
