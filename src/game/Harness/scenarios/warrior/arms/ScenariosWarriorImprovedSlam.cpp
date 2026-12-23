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
#include "spells/pipeline/Spell.h"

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
         * Academy rank 3 (the first Arms talent), spells taught as a kit (Slam 1464), and a Camel three yards ahead.
         * Improved Slam's ranks are put on him by call, he the caster (a deep talent is never taught), one at a time,
         * each in the read of the step before the Slam that needs it. Each step casts a real Slam with its hit rolls
         * forced, and in the act, right after the cast has started, reads
         *  - the cast time the spell itself holds (`Spell::GetCastTime`: the 1500 ms of the data with his
         *    SPELLMOD_CASTING_TIME and haste applied by `GetSpellCastTime(spell, caster)`, the path a real cast takes);
         *  - what his spell modifiers do to the damage of Slam's hit 50782 (SPELLMOD_DAMAGE on 100: the same
         *    `ApplySpellMod` call the hit's damage takes; the hit's own amount has a random weapon range, so a ratio
         *    of two casts cannot be judged exactly).
         * The two effects of each rank (a cast time of -500 / -1000 ms, +10 / +20% damage) are generic spell
         * modifiers on Slam's mask, which both Slam's spells hold:
         *  1. with no rank;
         *  2. with rank 2 (12330);
         *  3. with rank 1 (86655). The retail 4.3.4 sniff (build 15595, 2012-05-28) shows all 8 Slam casts with a cast
         *     time of 489 or 493 ms: rank 2's 500 with the haste of the character, which the staged warrior does not
         *     have.
         *
         * `improvedSlam`: `none=<ms>/<percent>,rank2=<ms>/<percent>,rank1=<ms>/<percent>`. OK at
         * `none=1500/115,rank2=500/135,rank1=1000/125`, on both trees (the 15 is War Academy rank 3's, which the
         * staging puts on Slam's mask, and the percent operations add: the ranks are judged as +20 and +10 on the
         * no-rank read; the modifiers are generic: no row reads them).
         */
        class WarriorImprovedSlam : public WarriorStrikeScenario
        {
        public:
            WarriorImprovedSlam() : WarriorStrikeScenario("warrior-improved-slam", 1900, "improvedSlam") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kSlam }; }

            // a Slam, its cast, its hit and the read after them
            uint32 CastEveryMs() const override { return 3200; }
            uint32 CastReadMs() const override { return 2400; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));         // k0: its read arms the first Slam
                steps.push_back(SlamStep());        // k1: no rank
                steps.push_back(SlamStep());        // k2: rank 2, put on him in the read of k1
                steps.push_back(SlamStep());        // k3: rank 1, put on him in the read of k2
                return steps;
            }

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
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k >= 1)
                    {
                        // the cast has started (it is a cast with a time): the spell holds the cast time it was
                        // given, and his modifiers still give the damage of its hit
                        Spell const* const cast = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                        reads["castTime"] = cast && cast->m_spellInfo->ID == kSlam ? int64(cast->GetCastTime()) : -1;
                        float damage = 100.0f;
                        if (SpellModMgr* mods = p->GetSpellMods())
                        {
                            mods->ApplySpellMod(kSlamHit, SPELLMOD_DAMAGE, damage);
                        }
                        reads["damage"] = int64(damage + 0.5f);
                        m_rec.Note("right after Slam started: its cast time " + std::to_string(reads["castTime"]) +
                                   " ms, its hit's damage " + std::to_string(reads["damage"]) + " percent of the base");
                    }
                    return;
                }
                if (k == 1)
                {
                    PutAura(p, kRank2, p);
                    m_rec.Note("Improved Slam rank 2's " + U(kRank2) + " put on him by call, he the caster: " + HolderOf(p, kRank2));
                }
                else if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kRank2);
                    PutAura(p, kRank1, p);
                    m_rec.Note("rank 2 off him and Improved Slam rank 1's " + U(kRank1) + " put on him by call: " + HolderOf(p, kRank1));
                }
                if (k + 1 < kSteps)
                {
                    // all the rage, and a hit for Slam's cast and one for its hit
                    SetRage(*p, 1000);
                    ForceCleanHits(*p, 2);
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
                std::string const value = "none=" + Pair(st, 1) + ",rank2=" + Pair(st, 2) + ",rank1=" + Pair(st, 3);
                // each rank's percent on top of the no-rank read, which holds War Academy rank 3's +15 on Slam's mask
                // (the percent operations add, SpellModMgr::ApplySpellMod)
                int64 const base = Kept(st, 1, "damage");
                bool const ok = Kept(st, 1, "castTime") == 1500 && Kept(st, 2, "castTime") == 500 && Kept(st, 2, "damage") - base == 20 &&
                                Kept(st, 3, "castTime") == 1000 && Kept(st, 3, "damage") - base == 10;
                std::string const detail =
                    "Improved Slam takes 1000 ms (rank 2, 12330) or 500 ms (rank 1, 86655) off Slam's 1500 ms cast, read from the "
                    "cast itself, and adds 20% or 10% to the damage of Slam's hit (50782), as generic spell modifiers on the mask "
                    "both of Slam's spells hold";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSlam = 1464;
            static constexpr uint32 kSlamHit = 50782;
            static constexpr uint32 kRank1 = 86655;             ///< -500 ms and +10% on Slam's mask
            static constexpr uint32 kRank2 = 12330;             ///< -1000 ms and +20% on Slam's mask
            static constexpr uint32 kWarAcademyRank3 = 84572;   ///< War Academy (10134), rank 3: tier 0
            static constexpr size_t kSteps = 4;

            /// A cast of Slam at the Camel. No category of the steps judges it (the damage log is of the hit 50782,
            /// whose amount has a random weapon range): the scenario's own reads judge the cast.
            static Step SlamStep()
            {
                Step slam = Cast(kSlam, false);
                slam.clearCooldown = true;
                slam.refusal = true;
                return slam;
            }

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
