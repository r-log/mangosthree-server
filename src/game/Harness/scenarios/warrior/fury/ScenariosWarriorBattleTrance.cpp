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
 * @file ScenariosWarriorBattleTrance.cpp
 * @brief The scenario of Battle Trance: the free special attack a Mortal Strike hit gives, and the Heroic Strike hit
 * that gives none (1904).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1904: Mortal Strike (12294), Anger Management (12296), Two-Handed Weapon Specialization
        /// (12712), Strikes of Opportunity (76838) and War Academy rank 3 (84572) the Arms staging puts on him, Battle
        /// Trance rank 3 (85742) and the buff it casts (12964), Heroic Strike (78) and the two other sources the
        /// 12322 row names (23881 and 23922), as prints.py writes them from the client data; the base prints (the
        /// stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& BattleTrancePrints()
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
// 85742: 26 fields, fnv 8757486b
{ 85742, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12964 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12964: 26 fields, fnv 5fc04b5d
{ 12964, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 5782875239358677218 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23881: 49 fields, fnv 73827e35
{ 23881, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1057451147 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23922: 49 fields, fnv e61c2d66
{ 23922, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 293 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1904 `warrior-battle-trance`: a level 85 human warrior in Battle Stance with a two-hander and a Camel three
         * yards ahead, staged as an Arms warrior (War Academy rank 3 names the tree, Mortal Strike taught) with Battle
         * Trance rank 3 (85742, a Fury rank taught by its spell: the passive only, with 15 percent to proc) and Heroic
         * Strike, he and the Camel held in combat before each act (rage decays only out of combat, and a cast
         * regenerates before its cost is taken). Every roll of the proc is answered by the proc seam (ForceProc), each
         * cast made a plain hit:
         *  0. Mortal Strike (12294), the roll landed: Battle Trance's buff (12964, one charge, 15000 ms) on him;
         *  1. Heroic Strike (78) with the buff, rage 60: the rage left (the buff makes the cast cost nothing and its
         *     one charge goes at the cast end), every roll armed to fail so that nothing starts the buff again;
         *  2. Heroic Strike again, the buff taken off him first, rage 60, the roll armed to land: the rage spent (the
         *     cost, 30 rage: 78's power cost 300) and no buff after the hit.
         *
         * The client's text of Battle Trance reads "Your Bloodthirst, Mortal Strike and Shield Slam hits have a $h%
         * chance to make your next special attack that costs more than 5 Rage consume no Rage": 12964 holds -100% on
         * the cost operation (a class mask word 0x266040e2 that holds Mortal Strike's 0x2000000 and Heroic Strike's
         * 0x40) with one charge. With the database row of Rel22_16_039 (world 22.16.039) the proc starts from those
         * three spells only; on the master's earlier row any melee ability hit started it, so step 2 gave the buff.
         *
         * `battleTrance`: `trance=<y/n after the Mortal Strike>,free=<rage before>/<rage after the free Heroic Strike>,
         * gone=<y/n: the buff gone after it>,hit=<y/n: the buff after a Heroic Strike hit>,paid=<rage the second one
         * took>`. OK at `trance=y,free=600/600,gone=y,hit=n,paid=300` (the rage in tenths: 60 rage before, nothing
         * taken, 30 taken by the second) on both trees on world 22.16.039.
         */
        class WarriorBattleTrance : public WarriorStrikeScenario
        {
        public:
            WarriorBattleTrance() : WarriorStrikeScenario("warrior-battle-trance", 1904, "battleTrance") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kBattleTranceRank3, kMortalStrike, kHeroicStrike }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(2200));                // k0: Mortal Strike, the roll landed
                steps.push_back(Wait(2200));                // k1: Heroic Strike with the buff
                steps.push_back(Wait(2200));                // k2: Heroic Strike without it
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BattleTrancePrints(); }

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
                    reads["trance"] = Holds(p, kBuff);
                    m_rec.Note(std::string("Battle Trance's buff ") + (reads["trance"] ? "on him" : "not on him"));
                    return;
                }
                // he and the Camel in combat first, then the rage set, the cooldown off and every outcome and proc
                // answer armed
                camel->Combat().AddThreat(p, 100.0f);
                p->Combat().SetInCombatWith(camel);
                camel->Combat().SetInCombatWith(p);
                DropForced();
                DropForcedProcs();
                uint32 const spell = k == 0 ? kMortalStrike : kHeroicStrike;
                p->Casting().RemoveSpellCooldown(spell, true);
                if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kBuff);
                }
                SetRage(*p, k == 0 ? 1000 : 600);
                ForceCleanHits(*p, 1);
                ForceProc(*p, kBattleTranceRank3, k != 1);
                ForceProc(*p, kBattleTranceRank3, k != 1);
                reads["before"] = int64(p->GetPower(POWER_RAGE));
                reads["cast"] = int64(CastAsHandler(p, spell, camel, uint8(k + 1)));
                p->Combat().AttackStop();
                reads["after"] = int64(p->GetPower(POWER_RAGE));
                reads["gone"] = Holds(p, kBuff) ? 0 : 1;
                DropForcedProcs();
                m_rec.Note("his " + U(spell) + " at the Camel: cast " + std::to_string(reads["cast"]) + ", rage " +
                           std::to_string(reads["before"]) + " before and " + std::to_string(reads["after"]) + " after");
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
                int64 const trance = Kept(st, 0, "trance");
                int64 const before = Kept(st, 1, "before");
                int64 const after = Kept(st, 1, "after");
                int64 const gone = Kept(st, 1, "gone");
                int64 const hit = Kept(st, 2, "trance");
                int64 const paid = Kept(st, 2, "before") - Kept(st, 2, "after");
                std::string const value = std::string("trance=") + yes(trance) + ",free=" + std::to_string(before) + "/" +
                                          std::to_string(after) + ",gone=" + yes(gone) + ",hit=" + yes(hit) + ",paid=" +
                                          std::to_string(paid);
                bool const ok = trance == 1 && before == 600 && after == before && gone == 1 && hit == 0 && paid == 300 &&
                                Kept(st, 0, "cast") == int64(kMortalStrike) && Kept(st, 1, "cast") == int64(kHeroicStrike) &&
                                Kept(st, 2, "cast") == int64(kHeroicStrike);
                std::string const detail =
                    "a Mortal Strike hit gives Battle Trance's buff (12964), the next Heroic Strike (30 rage) then costs nothing and "
                    "spends the buff's charge, and a Heroic Strike hit gives none (Battle Trance procs from Bloodthirst, Mortal Strike "
                    "and Shield Slam hits only)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Battle Trance's buff: -100% cost, one charge, 15000 ms
            static constexpr uint32 kBuff = 12964;
            /// Battle Trance (Fury), rank 3: the proc of 12964
            static constexpr uint32 kBattleTranceRank3 = 85742;
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kHeroicStrike = 78;
            /// War Academy (10134), rank 3: names the Arms tree
            static constexpr uint32 kWarAcademyRank3 = 84572;
            static constexpr size_t kSteps = 3;

            bool m_weapon = false;
        };
    }

    void RegisterWarriorBattleTranceScenarios(Runner& r)
    {
        r.Register(new WarriorBattleTrance());
    }
}
