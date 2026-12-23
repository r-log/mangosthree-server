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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorArmsGlyphKit.cpp
 * @brief The scenario of two Arms glyphs: Glyph of Mortal Strike's damage and Glyph of Sweeping Strikes' rage (1908).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1908: Mortal Strike (12294), Anger Management (12296), Two-Handed Weapon Specialization
        /// (12712), Strikes of Opportunity (76838) and War Academy rank 3 (84572) the Arms staging puts on him, Glyph
        /// of Mortal Strike (58368), Glyph of Sweeping Strikes (58384), Sweeping Strikes (12328) and the two copies it
        /// casts (12723, 26654), as prints.py writes them from the client data; the base prints (the stances, Defensive
        /// State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& ArmsGlyphKitPrints()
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
// 58368: 26 fields, fnv 18d6b9b6
{ 58368, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58384: 49 fields, fnv 46089ab2
{ 58384, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12328: 26 fields, fnv ba87eed9
{ 12328, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12723: 26 fields, fnv 96468cad
{ 12723, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26654: 26 fields, fnv 56bff75c
{ 26654, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1908 `warrior-arms-glyph-kit`: a level 85 human warrior in Battle Stance with a two-hander and a Camel three
         * yards ahead, staged as an Arms warrior (War Academy rank 3 names the tree) with Mortal Strike and Sweeping
         * Strikes (12328, taught by its spell), he and the Camel held in combat before each cast (rage decays only out
         * of combat, and a cast regenerates before its cost is taken), a plain hit forced for Mortal Strike, rage 60:
         *  0. Mortal Strike (12294) as he is: its damage log, and what his spell modifiers do to a base of 1000 on it;
         *  1. Glyph of Mortal Strike (58368, +10 percent on the damage operation, Mortal Strike's class mask) put on
         *     him by call, he its caster: the same read and a second cast;
         *  2. Sweeping Strikes (12328) as he is: the rage it takes (its power cost 300: 30 rage);
         *  3. Glyph of Sweeping Strikes (58384, -100 percent on the cost operation, its class mask) put on him by call,
         *     the aura and the cooldown taken off him: the rage it takes.
         *
         * The modifier read is the engine's own (SpellModMgr::ApplySpellMod, the operation a hit's done
         * damage applies): the percent operations add, so the glyph raises the base 1000 by exactly 100 beside whatever
         * the staged talents give (War Academy's own +15 percent on Mortal Strike). A hit's damage varies with the
         * weapon's range, so the two casts' amounts are judged only as landed, not against each other.
         *
         * `glyphKit`: `ms=<the modifier on a base of 1000 without>/<with the glyph>,hits=<y/n: both Mortal Strikes
         * landed>, ss=<rage taken by Sweeping Strikes, tenths>/<with the glyph>`. OK at `ms=1150/1250,hits=y,ss=300/0`
         * (the 150 is War Academy's, the 100 the glyph's) on both trees, and the cast of step 3 leaves Sweeping Strikes
         * on him (a free cast that never happened would read the same): the glyphs are data (spell modifiers on the
         * cost and damage operations).
         */
        class WarriorArmsGlyphKit : public WarriorStrikeScenario
        {
        public:
            WarriorArmsGlyphKit() : WarriorStrikeScenario("warrior-arms-glyph-kit", 1908, "armsGlyphKit") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kMortalStrike, kSweepingStrikes }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(2200));                // k0: Mortal Strike as he is
                steps.push_back(Wait(2200));                // k1: Mortal Strike with the glyph
                steps.push_back(Wait(2200));                // k2: Sweeping Strikes as he is
                steps.push_back(Wait(2200));                // k3: Sweeping Strikes with the glyph
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ArmsGlyphKitPrints(); }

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
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                // he and the Camel in combat first, then the rage set, the cooldown off and every outcome armed
                camel->Combat().AddThreat(p, 100.0f);
                p->Combat().SetInCombatWith(camel);
                camel->Combat().SetInCombatWith(p);
                DropForced();
                DropForcedProcs();
                if (k == 1)
                {
                    PutAura(p, kGlyphOfMortalStrike, p);
                    m_rec.Note("Glyph of Mortal Strike put on him by call, he its caster: " + HolderOf(p, kGlyphOfMortalStrike));
                }
                else if (k == 3)
                {
                    PutAura(p, kGlyphOfSweepingStrikes, p);
                    p->Auras().RemoveAurasDueToSpell(kSweepingStrikes);
                    m_rec.Note("Glyph of Sweeping Strikes put on him by call, he its caster: " + HolderOf(p, kGlyphOfSweepingStrikes));
                }
                uint32 const spell = k < 2 ? kMortalStrike : kSweepingStrikes;
                p->Casting().RemoveSpellCooldown(spell, true);
                SetRage(*p, 600);
                if (k < 2)
                {
                    ForceCleanHits(*p, 1);
                    int32 base = 1000;
                    if (SpellModMgr* mods = p->GetSpellMods())
                    {
                        mods->ApplySpellMod(kMortalStrike, SPELLMOD_DAMAGE, base);
                    }
                    reads["mod"] = int64(base);
                }
                uint32 const before = p->GetPower(POWER_RAGE);
                reads["cast"] = int64(CastAsHandler(p, spell, camel, uint8(k + 1)));
                p->Combat().AttackStop();
                reads["cost"] = int64(before) - int64(p->GetPower(POWER_RAGE));
                reads["held"] = Holds(p, kSweepingStrikes);         // what a cast of Sweeping Strikes leaves on him
                DropForced();
                m_rec.Note("his " + U(spell) + ": cast " + std::to_string(reads["cast"]) + ", rage taken " + std::to_string(reads["cost"]) +
                           (k < 2 ? ", the modifier on a base of 1000: " + std::to_string(reads["mod"]) : std::string()));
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
                std::vector<int64> const without = AmountsIn(0, kMortalStrike);
                std::vector<int64> const with = AmountsIn(1, kMortalStrike);
                bool const landed = !without.empty() && without[0] > 0 && !with.empty() && with[0] > 0;
                int64 const modWithout = Kept(st, 0, "mod");
                int64 const modWith = Kept(st, 1, "mod");
                int64 const ss = Kept(st, 2, "cost");
                int64 const ssGlyph = Kept(st, 3, "cost");
                std::string const value = "ms=" + std::to_string(modWithout) + "/" + std::to_string(modWith) + ",hits=" +
                                          (landed ? "y" : "n") + ",ss=" + std::to_string(ss) + "/" + std::to_string(ssGlyph);
                bool const ok = Kept(st, 0, "cast") == int64(kMortalStrike) && Kept(st, 1, "cast") == int64(kMortalStrike) &&
                                Kept(st, 2, "cast") == int64(kSweepingStrikes) && Kept(st, 3, "cast") == int64(kSweepingStrikes) &&
                                modWith - modWithout == 100 && landed && ss == 300 && ssGlyph == 0 && Kept(st, 3, "held") == 1;
                std::string const detail =
                    "Glyph of Mortal Strike (58368) adds 10 percent to Mortal Strike's damage modifier (1000 becomes 100 more than "
                    "without it) and Glyph of Sweeping Strikes (58384) takes Sweeping Strikes' 30 rage to nothing, the cast that took none leaving the aura on him";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kSweepingStrikes = 12328;           ///< 30 rage, 10000 ms, 60 s cooldown
            /// +10 percent on the damage operation, Mortal Strike's mask
            static constexpr uint32 kGlyphOfMortalStrike = 58368;
            /// -100 percent on the cost operation, its mask
            static constexpr uint32 kGlyphOfSweepingStrikes = 58384;
            /// War Academy (10134), rank 3: names the Arms tree
            static constexpr uint32 kWarAcademyRank3 = 84572;
            static constexpr size_t kSteps = 4;

            bool m_weapon = false;
        };
    }

    void RegisterWarriorArmsGlyphKitScenarios(Runner& r)
    {
        r.Register(new WarriorArmsGlyphKit());
    }
}
