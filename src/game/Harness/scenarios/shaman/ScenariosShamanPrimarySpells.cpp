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

#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include "session/handlers/entities/SkillHandlers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosShamanPrimarySpells.cpp
 * @brief The shaman's primary spells and masteries (1751): the first point put in each of the three trees teaches the tree's primary
 * spells and its mastery, and a talent reset takes them away with the tree, as the client's reset does; and the client's spec choice
 * (1752), its packets 0x4524 and 0x2415 handed to their handlers.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of what the three trees teach and of the three first talents, as prints.py writes them from the client data:
        /// the Elemental tree's Thunderstorm (51490), Elemental Fury (60188), Shamanism (62099), the mastery Elemental Overload (77222)
        /// and Acuity rank 1 (17485); the Enhancement tree's Lava Lash (60103), Mental Quickness (30814), Dual Wield (86629), Primal
        /// Wisdom (51522) with the spell it casts (63375), the mastery Enhanced Elements (77223) and Focused Strikes rank 1 (77536); the
        /// Restoration tree's Earth Shield (974) with its heal (379), Purification (16213), Meditation (95862), the mastery Deep Healing
        /// (77226) and Tidal Focus rank 1 (16179). Every proc-capable one is printed though the scenario learns it by call.
        std::vector<SpellPrint> const& PrimarySpellPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51490: 72 fields, fnv d19018f1
                { 51490, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 550 }, { "eff0.EffectBonusCoefficient", 1058155790 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 79 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 137 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 98 }, { "eff2.EffectBasePoints", 60 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 300 }, { "eff2.EffectRadiusIndex_0", 13 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
                // 60188: 49 fields, fnv 480072b3
                { 60188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 1178679974560771 }, { "eff0.EffectSpellClassMask.Flags2", 2654208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 62099: 72 fields, fnv 6ebbb652
                { 62099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 17592186044419 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 17592186044419 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 17485: 26 fields, fnv 5b6ed4d9
                { 17485, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 60103: 49 fields, fnv 3b044c7a
                { 60103, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 30814: 49 fields, fnv f26ec279
                { 30814, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 366 }, { "eff0.EffectBasePoints", 55 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -75 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 14 }, { "eff2.EffectSpellClassMask.Flags", 290583400158232 }, { "eff2.EffectSpellClassMask.Flags2", 536871936 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 86629: 72 fields, fnv f3622fae
                { 86629, { { "eff0.present", 1 }, { "eff0.Effect", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 54 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 22 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectDieSides", 6 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 51522: 49 fields, fnv af37ad53
                { 51522, { { "eff0.present", 1 }, { "eff0.Effect", 22 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.EffectTriggerSpell", 63375 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 63375: 26 fields, fnv a564a475
                { 63375, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77223: 49 fields, fnv 82c5248e
                { 77223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10652 }, { "eff0.EffectSpellClassMask.Flags", 1125918966286 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77536: 26 fields, fnv fb8cacc2
                { 77536, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 135168 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 974: 49 fields, fnv cc4e5d79
                { 974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 149 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 15 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 379: 26 fields, fnv 9f4b84ba
                { 379, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16213: 72 fields, fnv 9f786ec5
                { 16213, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 448 }, { "eff0.EffectSpellClassMask.Flags2", 8716304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff1.EffectSpellClassMask.Flags2", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 64 }, { "eff2.EffectSpellClassMask.Flags2", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 95862: 26 fields, fnv 09f03e36
                { 95862, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77226: 49 fields, fnv 31d354c9
                { 77226, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 354 }, { "eff0.EffectBonusCoefficient", 1077936128 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 2251799813824960 }, { "eff0.EffectSpellClassMask.Flags2", 2156200016 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 300 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16179: 26 fields, fnv 3ee8bded
                { 16179, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4398046511552 }, { "eff0.EffectSpellClassMask.Flags2", 1114128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// One tree of the shaman: its first talent (a talent id, rank index 0) and that talent's rank 1 spell, the tab, the primary
        /// spells the tree teaches with its first point and its mastery.
        struct Tree
        {
            char const* name;
            uint32 talent;
            uint32 rankOne;
            uint32 tab;
            std::vector<uint32> primary;
            uint32 mastery;
        };

        /// The three trees, in the order the scenario's steps take them.
        std::vector<Tree> const& Trees()
        {
            static std::vector<Tree> const trees =
            {
                { "elemental", 11218, 17485, 261, { 51490, 60188, 62099 }, 77222 },
                { "enhancement", 5560, 77536, 263, { 60103, 30814, 86629, 51522 }, 77223 },
                { "restoration", 593, 16179, 262, { 974, 16213, 95862 }, 77226 },
            };
            return trees;
        }

        /// How many of the spells of the three trees (the first talents' rank spells, the primary spells and the masteries) he knows;
        /// with `except` given, the spells of the other two trees alone.
        uint32 HeldIn(Player& p, Tree const* except)
        {
            uint32 held = 0;
            for (Tree const& tree : Trees())
            {
                if (except && except->tab == tree.tab)
                {
                    continue;
                }
                held += p.HasSpell(tree.rankOne) ? 1 : 0;
                held += p.HasSpell(tree.mastery) ? 1 : 0;
                for (uint32 spell : tree.primary)
                {
                    held += p.HasSpell(spell) ? 1 : 0;
                }
            }
            return held;
        }

        /**
         * S1751 `shaman-primary-spells`: the plain stage (no talent, no spell staged: a level 85 shaman at 3000 spell power with the crit
         * aura) and four wait steps whose acts do the work, one for each tree and a last read:
         *  0. Acuity (11218) learned as the Elemental tree's first point: Thunderstorm, Elemental Fury, Shamanism and the mastery
         *     Elemental Overload are known and the tree is his primary one; the talents reset at no cost: all four are unknown, the tree
         *     is none and the free points are the stage's again;
         *  1. Focused Strikes (5560) as the Enhancement tree's first point: Lava Lash, Mental Quickness, Dual Wield, Primal Wisdom and the
         *     mastery Enhanced Elements known, then the reset;
         *  2. Tidal Focus (593) as the Restoration tree's first point: Earth Shield, Purification, Meditation and the mastery Deep Healing
         *     known, then the reset;
         *  3. the last read: none of the sixteen spells known, no primary tree.
         * Each act reads what it did in the same act, so that no state is read after a step's wait. The talents are put by the call that
         * learns them (Player::LearnTalent: the first point in a tree names it his primary one and teaches its primary spells and mastery,
         * PlayerTalent.cpp:193-210), and taken away by Player::resetTalents, which removes every tree's primary and mastery spells and sets
         * the primary tree to none (PlayerSpell.cpp:889-904).
         *
         * Line: `primary=<tree>=<primary spells known>+<mastery known>/<spells of the tree known after the reset>` for the three trees, in
         * the order above: `primary=elemental=3+1/0,enhancement=4+1/0,restoration=3+1/0`, OK when every tree teaches its spells with its
         * first point, none of another tree's, names the tree his primary one, and the reset leaves nothing of it, no primary tree and
         * every free point back.
         */
        class ShamanPrimarySpells : public ShamanProofScenario
        {
        public:
            ShamanPrimarySpells() : ShamanProofScenario("shaman-primary-spells", 1751, "primary") {}

        protected:
            /// The sixteen spells the acts learn, so that the plan knows them.
            std::vector<uint32> SpellsLearnedLater() const override
            {
                std::vector<uint32> spells;
                for (Tree const& tree : Trees())
                {
                    spells.push_back(tree.rankOne);
                    spells.push_back(tree.mastery);
                    spells.insert(spells.end(), tree.primary.begin(), tree.primary.end());
                }
                return spells;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), PrimarySpellPrints().begin(), PrimarySpellPrints().end());
                return prints;
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < Trees().size() + 1; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= Trees().size() + 1)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                auto& talents = p->GetTalentMgr();
                uint8 const spec = talents.ActiveSpec();
                reads["free"] = int64(talents.FreePoints());
                if (k >= Trees().size())
                {
                    reads["held"] = int64(HeldIn(*p, NULL));
                    reads["tree"] = int64(talents.PrimaryTree(spec));
                    m_rec.Note("the last read: spells of the three trees known " + std::to_string(reads["held"]) + ", his primary tree " + std::to_string(reads["tree"]));
                    return;
                }
                Tree const& tree = Trees()[k];
                reads["before"] = int64(HeldIn(*p, NULL));
                reads["learned"] = p->LearnTalent(tree.talent, 0) ? 1 : 0;
                reads["primary"] = 0;
                for (uint32 spell : tree.primary)
                {
                    reads["primary"] += p->HasSpell(spell) ? 1 : 0;
                }
                reads["mastery"] = p->HasSpell(tree.mastery) ? 1 : 0;
                reads["rank"] = p->HasSpell(tree.rankOne) ? 1 : 0;
                reads["named"] = talents.PrimaryTree(spec) == tree.tab ? 1 : 0;
                reads["others"] = int64(HeldIn(*p, &tree));
                reads["freeAfterLearn"] = int64(talents.FreePoints());
                reads["reset"] = p->resetTalents(true) ? 1 : 0;
                reads["after"] = int64(HeldIn(*p, NULL));
                reads["treeAfter"] = int64(talents.PrimaryTree(spec));
                reads["freeAfterReset"] = int64(talents.FreePoints());
                m_rec.Note(std::string(tree.name) + ": the first talent " + (reads["learned"] ? "learned" : "REFUSED") + ", primary spells known " + std::to_string(reads["primary"]) + " of " +
                           U(uint32(tree.primary.size())) + ", the mastery " + (reads["mastery"] ? "known" : "unknown") + ", the talent's rank spell " + (reads["rank"] ? "known" : "unknown") +
                           ", the tree named his primary one " + (reads["named"] ? "yes" : "no") + ", points free " + std::to_string(reads["free"]) + " then " +
                           std::to_string(reads["freeAfterLearn"]) + "; after the reset: spells of the three trees known " + std::to_string(reads["after"]) + ", his primary tree " +
                           std::to_string(reads["treeAfter"]) + ", points free " + std::to_string(reads["freeAfterReset"]));
            }

            std::string Own(St const& st) const override
            {
                size_t const steps = Trees().size() + 1;
                if (!AllStepsRan(st, steps) || !st.staged)
                {
                    return "BUG(staging: the steps did not all run, or he was not staged)";
                }
                bool ok = true;
                std::string line;
                std::string detail;
                for (uint32 k = 0; k < Trees().size(); ++k)
                {
                    Tree const& tree = Trees()[k];
                    int64 const primary = Kept(st, k, "primary");
                    int64 const mastery = Kept(st, k, "mastery");
                    int64 const after = Kept(st, k, "after");
                    bool const treeOk = Kept(st, k, "learned") == 1 && Kept(st, k, "before") == 0 && primary == int64(tree.primary.size()) && mastery == 1 && Kept(st, k, "rank") == 1 &&
                                        Kept(st, k, "named") == 1 && Kept(st, k, "others") == 0 && Kept(st, k, "reset") == 1 && after == 0 && Kept(st, k, "treeAfter") == 0 &&
                                        Kept(st, k, "freeAfterLearn") == Kept(st, k, "free") - 1 && Kept(st, k, "freeAfterReset") == Kept(st, k, "free");
                    ok = ok && treeOk;
                    line += std::string(k ? "," : "") + tree.name + "=" + std::to_string(primary) + "+" + std::to_string(mastery) + "/" + std::to_string(after);
                    detail += std::string(detail.empty() ? "" : "; ") + tree.name + (treeOk ? " teaches its spells with its first point and loses them with the reset" : " does not read as wanted") +
                              " (other trees' spells held " + std::to_string(Kept(st, k, "others")) + ", points free " + std::to_string(Kept(st, k, "free")) + " to " +
                              std::to_string(Kept(st, k, "freeAfterLearn")) + " to " + std::to_string(Kept(st, k, "freeAfterReset")) + ")";
                }
                bool const last = Kept(st, Trees().size(), "held") == 0 && Kept(st, Trees().size(), "tree") == 0;
                ok = ok && last;
                return "primary=" + line + (ok ? "(OK: " : "(BUG: ") + detail + "; at the last read none of the sixteen spells is known and no tree is his primary one: " + (last ? "yes" : "no") + ")";
            }

        private:
            static constexpr uint32 kStepMs = 1000;
        };

        /**
         * S1752 `shaman-primary-tree-choice`: the client's choice of a spec, applied by the server. The plain stage of 1751 and five wait
         * steps whose acts do the work, each with the packets as the 4.3.4 client writes them (Wow.exe 15595: SetPrimaryTalentTree
         * 0x99A670 sends 0x4524 with the uint32 n - 1, the tree's OrderIndex; LearnPreviewTalents 0x99D080 sends 0x2415 with the int32
         * tabPage, the uint32 count and count pairs of talent and rank), handed to the handlers themselves:
         *  0. 0x4524 with 1: tree 263 (Enhancement), its four primary spells and the mastery 77223 known, no other tree's spell, the free
         *     points unchanged; then 0x4524 with 2: refused, the tree stays 263 and no Restoration spell is known; then the talents reset:
         *     no tree, nothing held;
         *  1. 0x2415 with tabPage 2 and no talent: tree 262 (Restoration), its three and the mastery 77226 known, the free points unchanged;
         *     then the reset;
         *  2. 0x2415 with tabPage 0 and Acuity (11218, rank 0): tree 261 (Elemental), Acuity's rank spell 17485, its three primary spells
         *     and the mastery 77222 known, one free point fewer; then 0x2415 with tabPage 1 and no talent: refused by the cheat check, the tree
         *     stays 261 and no Enhancement spell is known; then the reset;
         *  3. with no tree: 0x4524 with 3 is refused (no such tree); with the free points put to 0, 0x4524 with 0 is refused (the client's own
         *     gate); the free points are put back in the same act; no tree, nothing held;
         *  4. the last read: nothing held, no tree, the stage's free points.
         * The recorder counts the SMSG_TALENT_UPDATE packets he is sent in each act: one for each accepted choice, none for a refusal.
         *
         * Line: `primarychoice=a0:<tree after 1>/<after 2>/<after the reset>,a1:<tree after the group>/<after the reset>,a2:<tree after
         * the group>/<after the refused group>/<after the reset>,a3:<tree after 3>/<after 0 without points>,a4:<tree at the last read>`,
         * then the talent updates of each act's packets in the same order: `primarychoice=a0:263/263/0,a1:262/0,a2:261/261/0,a3:0/0,a4:0
         * updates=a0:1/0,a1:1,a2:1/0,a3:0/0`, OK when every act holds.
         */
        class ShamanPrimaryTreeChoice : public ShamanProofScenario
        {
        public:
            ShamanPrimaryTreeChoice() : ShamanProofScenario("shaman-primary-tree-choice", 1752, "primarychoice") {}

        protected:
            /// The sixteen spells of the three trees, so that the plan knows them.
            std::vector<uint32> SpellsLearnedLater() const override
            {
                std::vector<uint32> spells;
                for (Tree const& tree : Trees())
                {
                    spells.push_back(tree.rankOne);
                    spells.push_back(tree.mastery);
                    spells.insert(spells.end(), tree.primary.begin(), tree.primary.end());
                }
                return spells;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), PrimarySpellPrints().begin(), PrimarySpellPrints().end());
                return prints;
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kActs; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kActs)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                auto& talents = p->GetTalentMgr();
                reads["free0"] = int64(talents.FreePoints());
                switch (k)
                {
                    case 0:
                        reads["c1.updates"] = ChooseAsClient(p, 1);
                        Sample(reads, "c1.", *p, &Trees()[1]);
                        reads["c2.updates"] = ChooseAsClient(p, 2);
                        Sample(reads, "c2.", *p, &Trees()[1]);
                        Reset(reads, *p);
                        break;
                    case 1:
                        reads["g.updates"] = PreviewAsClient(p, 2, {});
                        Sample(reads, "g.", *p, &Trees()[2]);
                        Reset(reads, *p);
                        break;
                    case 2:
                        reads["g.updates"] = PreviewAsClient(p, 0, { { Trees()[0].talent, 0 } });
                        Sample(reads, "g.", *p, &Trees()[0]);
                        reads["g.rank"] = p->HasSpell(Trees()[0].rankOne) ? 1 : 0;
                        reads["h.updates"] = PreviewAsClient(p, 1, {});
                        Sample(reads, "h.", *p, &Trees()[0]);
                        Reset(reads, *p);
                        break;
                    case 3:
                    {
                        reads["c3.updates"] = ChooseAsClient(p, 3);
                        Sample(reads, "c3.", *p, NULL);
                        uint32 const points = talents.FreePoints();
                        talents.SetFreePoints(0);
                        reads["c0.updates"] = ChooseAsClient(p, 0);
                        Sample(reads, "c0.", *p, NULL);
                        talents.SetFreePoints(points);
                        reads["back"] = int64(talents.FreePoints());
                        break;
                    }
                    default:
                        Sample(reads, "last.", *p, NULL);
                        break;
                }
                m_rec.Note("act " + U(k) + ": " + Describe(reads));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kActs) || !st.staged)
                {
                    return "BUG(staging: the steps did not all run, or he was not staged)";
                }
                int64 const free0 = Kept(st, 0, "free0");
                Tree const& elemental = Trees()[0];
                Tree const& enhancement = Trees()[1];
                Tree const& restoration = Trees()[2];
                int64 const elementalSpells = int64(elemental.primary.size()) + 1;
                int64 const enhancementSpells = int64(enhancement.primary.size()) + 1;
                int64 const restorationSpells = int64(restoration.primary.size()) + 1;

                bool const a0 = free0 > 0 &&
                                Kept(st, 0, "c1.tree") == enhancement.tab && Kept(st, 0, "c1.own") == enhancementSpells && Kept(st, 0, "c1.others") == 0 &&
                                Kept(st, 0, "c1.free") == free0 && Kept(st, 0, "c1.updates") == 1 &&
                                Kept(st, 0, "c2.tree") == enhancement.tab && Kept(st, 0, "c2.own") == enhancementSpells && Kept(st, 0, "c2.others") == 0 &&
                                Kept(st, 0, "c2.free") == free0 && Kept(st, 0, "c2.updates") == 0 && ResetHolds(st, 0, free0);
                bool const a1 = Kept(st, 1, "g.tree") == restoration.tab && Kept(st, 1, "g.own") == restorationSpells && Kept(st, 1, "g.others") == 0 &&
                                Kept(st, 1, "g.free") == free0 && Kept(st, 1, "g.updates") == 1 && ResetHolds(st, 1, free0);
                bool const a2 = Kept(st, 2, "g.tree") == elemental.tab && Kept(st, 2, "g.own") == elementalSpells && Kept(st, 2, "g.rank") == 1 && Kept(st, 2, "g.others") == 0 &&
                                Kept(st, 2, "g.free") == free0 - 1 && Kept(st, 2, "g.updates") == 1 &&
                                Kept(st, 2, "h.tree") == elemental.tab && Kept(st, 2, "h.own") == elementalSpells && Kept(st, 2, "h.others") == 0 &&
                                Kept(st, 2, "h.updates") == 0 && ResetHolds(st, 2, free0);
                bool const a3 = Kept(st, 3, "c3.tree") == 0 && Kept(st, 3, "c3.others") == 0 && Kept(st, 3, "c3.free") == free0 && Kept(st, 3, "c3.updates") == 0 &&
                                Kept(st, 3, "c0.tree") == 0 && Kept(st, 3, "c0.others") == 0 && Kept(st, 3, "c0.free") == 0 && Kept(st, 3, "c0.updates") == 0 &&
                                Kept(st, 3, "back") == free0;
                bool const a4 = Kept(st, 4, "last.tree") == 0 && Kept(st, 4, "last.others") == 0 && Kept(st, 4, "last.free") == free0;
                bool const ok = a0 && a1 && a2 && a3 && a4;

                std::string line = "primarychoice=a0:" + std::to_string(Kept(st, 0, "c1.tree")) + "/" + std::to_string(Kept(st, 0, "c2.tree")) + "/" + std::to_string(Kept(st, 0, "r.tree")) +
                                   ",a1:" + std::to_string(Kept(st, 1, "g.tree")) + "/" + std::to_string(Kept(st, 1, "r.tree")) +
                                   ",a2:" + std::to_string(Kept(st, 2, "g.tree")) + "/" + std::to_string(Kept(st, 2, "h.tree")) + "/" + std::to_string(Kept(st, 2, "r.tree")) +
                                   ",a3:" + std::to_string(Kept(st, 3, "c3.tree")) + "/" + std::to_string(Kept(st, 3, "c0.tree")) +
                                   ",a4:" + std::to_string(Kept(st, 4, "last.tree")) +
                                   " updates=a0:" + std::to_string(Kept(st, 0, "c1.updates")) + "/" + std::to_string(Kept(st, 0, "c2.updates")) +
                                   ",a1:" + std::to_string(Kept(st, 1, "g.updates")) +
                                   ",a2:" + std::to_string(Kept(st, 2, "g.updates")) + "/" + std::to_string(Kept(st, 2, "h.updates")) +
                                   ",a3:" + std::to_string(Kept(st, 3, "c3.updates")) + "/" + std::to_string(Kept(st, 3, "c0.updates"));
                return line + (ok ? "(OK: " : "(BUG: ") +
                       "0x4524 with 1 names Enhancement with its spells and mastery and no point spent, a second one is refused, the reset takes the tree: " + (a0 ? "yes" : "no") +
                       "; 0x2415 with tabPage 2 and no talent names Restoration: " + (a1 ? "yes" : "no") +
                       "; 0x2415 with tabPage 0 and Acuity names Elemental with one point spent, and a group for tabPage 1 is refused: " + (a2 ? "yes" : "no") +
                       "; 0x4524 with 3, and with 0 and no free point, are refused: " + (a3 ? "yes" : "no") +
                       "; the last read holds nothing, no tree and the stage's free points: " + (a4 ? "yes" : "no") + ")";
            }

        private:
            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kActs = 5;

            /// The SMSG_TALENT_UPDATE packets recorded so far.
            int64 TalentUpdates() const
            {
                int64 count = 0;
                for (Recorder::Seen const& seen : m_rec.Packets())
                {
                    count += seen.opcode == SMSG_TALENT_UPDATE ? 1 : 0;
                }
                return count;
            }

            /// 0x4524 as SetPrimaryTalentTree writes it (one uint32, n - 1), handed to the handler; returns the talent updates it sent.
            int64 ChooseAsClient(Player* p, uint32 orderIndex)
            {
                WorldPacket packet(CMSG_SET_PRIMARY_TALENT_TREE, 4);
                packet << uint32(orderIndex);
                m_rec.Note("the client's 0x4524: tree index " + U(orderIndex) + "; handed to the set-primary-tree handler");
                int64 const before = TalentUpdates();
                SkillHandlers::HandleSetPrimaryTalentTree(*SessionOf(*p), packet);
                return TalentUpdates() - before;
            }

            /// 0x2415 as LearnPreviewTalents writes it (the int32 tab page, the uint32 count, the pairs of talent and rank), handed to the
            /// handler; returns the talent updates it sent.
            int64 PreviewAsClient(Player* p, int32 tabPage, std::vector<std::pair<uint32, uint32> > const& talents)
            {
                WorldPacket packet(CMSG_LEARN_TALENT_GROUP, 8 + talents.size() * 8);
                packet << int32(tabPage);
                packet << uint32(talents.size());
                for (std::pair<uint32, uint32> const& talent : talents)
                {
                    packet << uint32(talent.first) << uint32(talent.second);
                }
                m_rec.Note("the client's 0x2415: tab page " + std::to_string(tabPage) + ", " + U(uint32(talents.size())) + " talents; handed to the learn-group handler");
                int64 const before = TalentUpdates();
                SkillHandlers::HandleLearnPreviewTalents(*SessionOf(*p), packet);
                return TalentUpdates() - before;
            }

            /// What he holds under `prefix`: the primary tree, the spells of `own`'s tree he knows (its primary spells and mastery), the spells
            /// of the other trees (all of them with `own` NULL) and the free points.
            static void Sample(std::map<std::string, int64>& reads, std::string const& prefix, Player& p, Tree const* own)
            {
                auto& talents = p.GetTalentMgr();
                reads[prefix + "tree"] = int64(talents.PrimaryTree(talents.ActiveSpec()));
                int64 held = 0;
                if (own)
                {
                    held += p.HasSpell(own->mastery) ? 1 : 0;
                    for (uint32 spell : own->primary)
                    {
                        held += p.HasSpell(spell) ? 1 : 0;
                    }
                }
                reads[prefix + "own"] = held;
                reads[prefix + "others"] = int64(HeldIn(p, own));
                reads[prefix + "free"] = int64(talents.FreePoints());
            }

            /// The talents reset at no cost, then what he holds under `r.`.
            static void Reset(std::map<std::string, int64>& reads, Player& p)
            {
                reads["r.reset"] = p.resetTalents(true) ? 1 : 0;
                Sample(reads, "r.", p, NULL);
            }

            /// Whether act k's reset worked: done, no tree, nothing of the three trees held, the free points `free0` again.
            static bool ResetHolds(St const& st, uint32 k, int64 free0)
            {
                return Kept(st, k, "r.reset") == 1 && Kept(st, k, "r.tree") == 0 && Kept(st, k, "r.others") == 0 && Kept(st, k, "r.free") == free0;
            }

            static std::string Describe(std::map<std::string, int64> const& reads)
            {
                std::string text;
                for (std::map<std::string, int64>::const_iterator i = reads.begin(); i != reads.end(); ++i)
                {
                    text += std::string(text.empty() ? "" : ", ") + i->first + " " + std::to_string(i->second);
                }
                return text;
            }
        };
    }

    void RegisterShamanPrimarySpellsScenarios(Runner& r)
    {
        r.Register(new ShamanPrimarySpells());
        r.Register(new ShamanPrimaryTreeChoice());
    }
}
