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
 * @file ScenariosWarriorImprovedSlam.cpp
 * @brief The scenario of Improved Slam: Slam's cast time and its hit's damage through the generic
 * spell modifiers (1900).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296,
        /// Two-Handed Weapon Specialization 12712, Strikes of Opportunity 76838, War Academy rank 3 84572), of Improved
        /// Slam's two ranks (86655, 12330) and of Slam (1464) and its hit (50782), as prints.py writes them from the
        /// client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& ImprovedSlamPrints()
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
// 86655: 49 fields, fnv f54ce64a
{ 86655, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2097152 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12330: 49 fields, fnv fc7bf811
{ 12330, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2097152 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1464: 26 fields, fnv 2c6ccd5e
{ 1464, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50782: 49 fields, fnv 0b46d066
{ 50782, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1064900231 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1900 `warrior-improved-slam`: a level 85 human warrior in Battle Stance with a two-hander, staged by War
         * Academy rank 3 (the first Arms talent), spells taught as a kit (Slam 1464), and a Camel. Improved Slam's
         * ranks are put on him by call, he the caster (a deep talent is never taught), one at a time, and in the act of
         * each step the scenario reads what his spell modifiers do to Slam's cast time (SPELLMOD_CASTING_TIME on the
         * data's 1500 ms) and to the damage of Slam's hit 50782 (SPELLMOD_DAMAGE on 100): the two effects of each rank
         * (a cast time of -500 / -1000 ms, +10 / +20% damage) are generic spell modifiers on Slam's mask, which both
         * Slam's spells hold:
         *  1. with no rank;
         *  2. with rank 2 (12330);
         *  3. with rank 1 (86655). The retail 4.3.4 sniff (build 15595, 2012-05-28) shows all 8 Slam casts with a cast
         *     time of 489 or 493 ms: rank 2's 500 with the haste of the character.
         *
         * `improvedSlam`: `none=<ms>/<percent>,rank2=<ms>/<percent>,rank1=<ms>/<percent>`. OK at
         * `none=1500/100,rank2=500/120, rank1=1000/110`, on both trees (the modifiers are generic: no row reads them).
         */
        class WarriorImprovedSlam : public WarriorProofScenario
        {
        public:
            WarriorImprovedSlam() : WarriorProofScenario("warrior-improved-slam", 1900, "improvedSlam") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kSlam }; }

            std::vector<Step> Steps() const override { return { Wait(1000), Wait(1000), Wait(1000) }; }

            std::vector<SpellPrint> Prints() const override { return ImprovedSlamPrints(); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                if (k == 1)
                {
                    PutAura(p, kRank2, p);
                    m_rec.Note("Improved Slam rank 2's " + U(kRank2) + " put on him by call, he the caster: " + HolderOf(p, kRank2));
                }
                else if (k == 2)
                {
                    p->RemoveAurasDueToSpell(kRank2);
                    PutAura(p, kRank1, p);
                    m_rec.Note("rank 2 off him and Improved Slam rank 1's " + U(kRank1) + " put on him by call: " + HolderOf(p, kRank1));
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                SpellEntry const* const slam = sSpellStore.LookupEntry(kSlam);
                int32 castTime = slam ? int32(GetSpellCastTime(slam)) : 0;
                float damage = 100.0f;
                if (SpellModMgr* mods = p->GetSpellMods())
                {
                    mods->ApplySpellMod(kSlam, SPELLMOD_CASTING_TIME, castTime);
                    mods->ApplySpellMod(kSlamHit, SPELLMOD_DAMAGE, damage);
                }
                reads["castTime"] = int64(castTime);
                reads["damage"] = int64(damage + 0.5f);
                m_rec.Note("Slam's cast time " + std::to_string(reads["castTime"]) + " ms, its hit's damage " + std::to_string(reads["damage"]) +
                           " percent of the base");
            }

            std::string Own(St const& st) const override
            {
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const value = "none=" + Pair(st, 0) + ",rank2=" + Pair(st, 1) + ",rank1=" + Pair(st, 2);
                bool const ok = Kept(st, 0, "castTime") == 1500 && Kept(st, 0, "damage") == 100 && Kept(st, 1, "castTime") == 500 &&
                                Kept(st, 1, "damage") == 120 && Kept(st, 2, "castTime") == 1000 && Kept(st, 2, "damage") == 110;
                std::string const detail =
                    "Improved Slam takes 500 ms (rank 2, 12330) or 1000 ms (rank 1, 86655) off Slam's 1500 ms cast and adds 20% or 10% "
                    "to the damage of Slam's hit (50782), as generic spell modifiers on the mask both of Slam's spells hold";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSlam = 1464;
            static constexpr uint32 kSlamHit = 50782;
            static constexpr uint32 kRank1 = 86655;                     ///< -500 ms and +10% on Slam's mask
            static constexpr uint32 kRank2 = 12330;                     ///< -1000 ms and +20% on Slam's mask
            static constexpr uint32 kWarAcademyRank3 = 84572;           ///< War Academy (10134), rank 3: tier 0
            static constexpr size_t kSteps = 3;

            /// Step k's cast time and damage percent as the line prints them.
            static std::string Pair(St const& st, uint32 k)
            {
                return std::to_string(Kept(st, k, "castTime")) + "/" + std::to_string(Kept(st, k, "damage"));
            }

            bool m_weapon = false;
        };
    }

    void RegisterWarriorImprovedSlamScenarios(Runner& r)
    {
        r.Register(new WarriorImprovedSlam());
    }
}
