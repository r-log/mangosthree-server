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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"

#include <cstdio>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidTreeOfLife.cpp
 * @brief Tree of Life: the spells it changes (2548), a Lifebloom's stacks between the two Lifeblooms and their one
 * target limit (2549), and Clearcasting with its instant Regrowth (2550).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kRegrowth = 8936;
        constexpr uint32 kRoots = 339;
        constexpr uint32 kWrath = 5176;
        constexpr uint32 kLifebloom = 33763;
        constexpr uint32 kTreeLifebloom = 94447;
        constexpr uint32 kClearcasting = 16870;
        constexpr uint32 kTreePassive = 81097;
        constexpr uint32 kTreeSwap = 81098;

        // --- 2548 --------------------------------------------------------------------------------------------------

        /**
         * S2548 `druid-tree-spells`: in caster form his Wrath strikes the Camel (no critical strike, his spell power
         * raised to 100000 so that the roll of the base does not show in the percent). In Tree of Life he starts
         * Regrowth, Entangling Roots and Wrath as his client does, each cancelled at once, and Wrath strikes again.
         * The form is cancelled and he starts the three again; then he enters it once more and Cat Form ends it.
         *
         * `in=<cast times in Tree>,wrath=<the Tree's Wrath over the caster's, percent>,out=<cast times after>,
         * left=<passives of the form still held after either end>`. OK at
         * `in=0/0/1250,wrath=130,out=1500/1700/2500,left=0`. At the base (BUG)
         * `in=1500/1700/2500,wrath=100,out=1500/1700/2500,left=0`.
         */
        class DruidTreeSpells : public DruidProofScenario
        {
        public:
            DruidTreeSpells() : DruidProofScenario("druid-tree-spells", 2548, "druidTreeOfLife") {}

        protected:
            bool Heals() const override { return true; }
            bool TakesDamage() const override { return true; }      // his casts draw the Camel

            std::vector<uint32> KitSpells() const override { return { kRegrowth, kRoots, kWrath }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kEveryMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 33891: 49 fields, fnv 571e79d4
{ 33891, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5420: 49 fields, fnv 96c2f7bc
{ 5420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 136 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 101 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81097: 72 fields, fnv c1ec17d3
{ 81097, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81098: 49 fields, fnv 4a78d7be
{ 81098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 94447 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 8936: 49 fields, fnv 0844db7c
{ 8936, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050038973 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1072064102 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1022524339 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 339: 26 fields, fnv 73d36d68
{ 339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5176: 49 fields, fnv 271acc0b
{ 5176, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063323173 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 13 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);

                switch (k)
                {
                    case 0:
                        m_staged = StageSpellPower(*p, kSpellPower);
                        StrikeWithWrath(*p, *camel);
                        break;
                    case 1:
                        m_casterHit = WrathHit(*p);
                        m_staged = EnterForm(*p, kTree) && m_staged;
                        m_inTree = CastTimes(*p, *camel);
                        StrikeWithWrath(*p, *camel);
                        break;
                    default:
                        m_treeHit = WrathHit(*p);
                        CancelForm(*p);
                        m_staged = FormOf(*p) == "caster" && m_staged;
                        m_left = Passives(*p);
                        m_after = CastTimes(*p, *camel);
                        m_staged = EnterForm(*p, kTree) && SwapForm(*p, kCat) && m_staged;
                        m_left += Passives(*p);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || m_casterHit <= 0 || m_treeHit <= 0)
                {
                    return "INVALID(a form was not entered or left, or a Wrath did not strike)";
                }
                std::string const value = "in=" + m_inTree + ",wrath=" +
                                          std::to_string((m_treeHit * 100 + m_casterHit / 2) / m_casterHit) +
                                          ",out=" + m_after + ",left=" + std::to_string(m_left);
                bool const ok = value == "in=0/0/1250,wrath=130,out=1500/1700/2500,left=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "in Tree of Life Regrowth and Roots are instant and Wrath is quicker and harder, until it ends)";
            }

        private:
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kEveryMs = 2500;
            static constexpr int32 kSpellPower = 100000;
            static constexpr uint32 kCamelHealth = 50000000;

            /// A triggered Wrath at the Camel that hits, is not resisted and does not crit.
            void StrikeWithWrath(Player& p, Creature& camel)
            {
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                p.CastSpell(&camel, kWrath, true);
            }

            /// The one Wrath that struck since StrikeWithWrath; -1 when there was not exactly one.
            int64 WrathHit(Player& p) const
            {
                std::vector<int64> const hits = DamagesSince(m_rec, m_from, p, kWrath);
                return hits.size() == 1 ? hits[0] : -1;
            }

            /// The cast time the start of `spell`, cast as his client casts it, tells; the cast is cancelled at once.
            int64 CastTime(Player& p, uint32 spell, Unit& target)
            {
                ReadyCast(p, spell);
                SetMana(p, 100);
                size_t const from = m_rec.Packets().size();
                CastAsClient(&p, spell, &target, ++m_count);
                p.Casting().InterruptNonMeleeSpells(false);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    std::string fields;
                    uint32 started = 0;
                    if (packets[i].opcode != SMSG_SPELL_START || packets[i].payload.empty() ||
                        !Trace::DecodeSpellCast(false, &packets[i].payload[0], packets[i].payload.size(),
                                                m_rec.Roles(), fields) ||
                        std::sscanf(fields.c_str(), "spell=%u", &started) != 1 || started != spell)
                    {
                        continue;
                    }
                    size_t const at = fields.find(" casttime=");
                    uint32 ms = 0;
                    if (at != std::string::npos && std::sscanf(fields.c_str() + at, " casttime=%u", &ms) == 1)
                    {
                        return int64(ms);
                    }
                }
                return -1;
            }

            /// The cast times of Regrowth (at himself), Entangling Roots and Wrath (at the Camel).
            std::string CastTimes(Player& p, Creature& camel)
            {
                int64 const regrowth = CastTime(p, kRegrowth, p);
                int64 const roots = CastTime(p, kRoots, camel);
                int64 const wrath = CastTime(p, kWrath, camel);
                return Slashed({ regrowth, roots, wrath });
            }

            static int64 Passives(Player const& p) { return Holds(&p, kTreePassive) + Holds(&p, kTreeSwap); }

            size_t m_from = 0;
            uint8 m_count = 0;
            int64 m_casterHit = -1;
            int64 m_treeHit = -1;
            int64 m_left = 0;
            std::string m_inTree;
            std::string m_after;
            bool m_staged = false;
        };

        // --- 2549 --------------------------------------------------------------------------------------------------

        /**
         * S2549 `druid-tree-lifebloom`: three stacks of Lifebloom on the friend A; in Tree of Life he casts Lifebloom
         * as his client does at A, then at B; the form ends; he casts it at C.
         *
         * `id=<the spell of his Lifebloom on A after the cast in Tree>,stacks=<its stacks>,tree=<friends of A and B
         * holding his>,kept=<the same right after the form ends>,after=<his Lifeblooms of either id on A>/<B>/<C>,
         * answered=<SMSG_CAST_FAILED for 33763 with SPELL_FAILED_DONT_REPORT at the cast at A, in Tree>,outside=<the
         * same at the cast at C, outside it>`. The client waits for the spell it sent and does not know the swap.
         * OK at `id=94447,stacks=3,tree=2,kept=2,after=0/0/1,answered=1,outside=0`. At the base (BUG)
         * `id=33763,stacks=3,tree=2,kept=2,after=0/0/1,answered=0,outside=0`.
         */
        class DruidTreeLifebloom : public DruidProofScenario
        {
        public:
            DruidTreeLifebloom() : DruidProofScenario("druid-tree-lifebloom", 2549, "druidTreeOfLife") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kLifebloom }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kEveryMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94447: 49 fields, fnv de1e3c17
{ 94447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1052099215 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33891: 49 fields, fnv 571e79d4
{ 33891, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5420: 49 fields, fnv 96c2f7bc
{ 5420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 136 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 101 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81097: 72 fields, fnv c1ec17d3
{ 81097, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81098: 49 fields, fnv 4a78d7be
{ 81098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 94447 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    for (Player*& mate : m_friends)
                    {
                        mate = FriendCaster(CLASS_PRIEST);
                    }
                }
                if (!m_friends[0] || !m_friends[1] || !m_friends[2])
                {
                    return;
                }

                switch (k)
                {
                    case 0:
                        for (uint32 n = 0; n < kStacks; ++n)
                        {
                            p->CastSpell(m_friends[0], kLifebloom, true);
                        }
                        m_staged = Stacks(*p, 0, kLifebloom) == kStacks && EnterForm(*p, kTree);
                        m_answered = ClientLifebloom(*p, 0);
                        break;
                    case 1:
                        m_id = Stacks(*p, 0, kTreeLifebloom) ? kTreeLifebloom : kLifebloom;
                        m_stacks = Stacks(*p, 0, m_id);
                        ClientLifebloom(*p, 1);
                        break;
                    case 2:
                        m_inTree = Holding(*p, 0) + Holding(*p, 1);
                        CancelForm(*p);
                        m_staged = FormOf(*p) == "caster" && m_staged;
                        m_kept = Holding(*p, 0) + Holding(*p, 1);
                        m_outside = ClientLifebloom(*p, 2);
                        break;
                    default:
                        m_after = Slashed({ Holding(*p, 0), Holding(*p, 1), Holding(*p, 2) });
                        GroupBreak(*p);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(the three stacks or the form were not as staged)";
                }
                std::string const value = "id=" + std::to_string(m_id) + ",stacks=" + std::to_string(m_stacks) +
                                          ",tree=" + std::to_string(m_inTree) + ",kept=" + std::to_string(m_kept) +
                                          ",after=" + m_after + ",answered=" + std::to_string(m_answered) +
                                          ",outside=" + std::to_string(m_outside);
                bool const ok = value == "id=94447,stacks=3,tree=2,kept=2,after=0/0/1,answered=1,outside=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Tree of Life casts its own Lifebloom with the stacks, on any number until the next one after)";
            }

        private:
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kStacks = 3;
            static constexpr uint32 kEveryMs = 1500;        ///< all four steps within Lifebloom's 10 s

            /// Lifebloom at the friend of index `mate` as his client casts it; the answers that end the cast of 33763
            /// without a report.
            int64 ClientLifebloom(Player& p, uint32 mate)
            {
                ReadyCast(p, kLifebloom);
                SetMana(p, 100);
                size_t const from = m_rec.Packets().size();
                CastAsClient(&p, kLifebloom, m_friends[mate], ++m_count);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 answers = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    std::string fields;
                    uint32 spell = 0;
                    uint32 result = 0;
                    if (packets[i].opcode == SMSG_CAST_FAILED && !packets[i].payload.empty() &&
                        Trace::DecodeCastFailed(&packets[i].payload[0], packets[i].payload.size(), fields) &&
                        std::sscanf(fields.c_str(), "spell=%u result=%u", &spell, &result) == 2 &&
                        spell == kLifebloom && result == uint32(SPELL_FAILED_DONT_REPORT))
                    {
                        ++answers;
                    }
                }
                return answers;
            }

            /// The stacks of his `spell` on the friend of index `mate`; 0 when there is none.
            uint32 Stacks(Player& p, uint32 mate, uint32 spell) const
            {
                SpellAuraHolder const* holder =
                    m_friends[mate]->Auras().GetSpellAuraHolder(spell, p.GetObjectGuid());
                return holder ? holder->GetStackAmount() : 0;
            }

            /// His Lifeblooms of either id on the friend of index `mate`.
            int64 Holding(Player& p, uint32 mate) const
            {
                return (Stacks(p, mate, kLifebloom) ? 1 : 0) + (Stacks(p, mate, kTreeLifebloom) ? 1 : 0);
            }

            Player* m_friends[3] = { NULL, NULL, NULL };
            uint8 m_count = 0;
            uint32 m_id = 0;
            uint32 m_stacks = 0;
            int64 m_inTree = 0;
            int64 m_kept = 0;
            int64 m_answered = 0;
            int64 m_outside = 0;
            std::string m_after;
            bool m_staged = false;
        };

        // --- 2550 --------------------------------------------------------------------------------------------------

        /**
         * S2550 `druid-tree-regrowth`: Clearcasting (16870) on him, then Regrowth at himself in Tree of Life, cast as
         * his client does.
         *
         * `cost=<mana spent>,charge=<1 when Clearcasting is still on him>`. OK at `cost=0,charge=0`: the instant
         * Regrowth is free and spends it. The same at the base, where Regrowth has its cast time.
         */
        class DruidTreeRegrowth : public DruidProofScenario
        {
        public:
            DruidTreeRegrowth() : DruidProofScenario("druid-tree-regrowth", 2550, "druidTreeOfLife") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kRegrowth }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kEveryMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 16870: 26 fields, fnv 0f08cd48
{ 16870, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4512125146085997 }, { "eff0.EffectSpellClassMask.Flags2", 465830912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8936: 49 fields, fnv 0844db7c
{ 8936, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050038973 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1072064102 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1022524339 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33891: 49 fields, fnv 571e79d4
{ 33891, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5420: 49 fields, fnv 96c2f7bc
{ 5420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 136 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 101 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81097: 72 fields, fnv c1ec17d3
{ 81097, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81098: 49 fields, fnv 4a78d7be
{ 81098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 94447 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    m_staged = EnterForm(*p, kTree);
                    SetMana(*p, 100);
                    PutReadyAura(p, kClearcasting, kHeldMs);
                    m_staged = Holds(p, kClearcasting) == 1 && m_staged;
                    ReadyCast(*p, kRegrowth);
                    CastAsClient(p, kRegrowth, p, 1);
                    return;
                }
                m_cost = int64(p->GetMaxPower(POWER_MANA)) - int64(p->GetPower(POWER_MANA));
                m_charge = Holds(p, kClearcasting);
                m_staged = Holds(p, kRegrowth) == 1 && m_staged;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(the form, Clearcasting or Regrowth was not put on him)";
                }
                std::string const value = "cost=" + std::to_string(m_cost) + ",charge=" + std::to_string(m_charge);
                bool const ok = value == "cost=0,charge=0";
                return value + (ok ? "(OK: " : "(BUG: ") + "Clearcasting frees the Tree's instant Regrowth)";
            }

        private:
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kEveryMs = 2500;        ///< past Regrowth's 1.5 s cast time of the base
            static constexpr int32 kHeldMs = 15000;

            int64 m_cost = -1;
            int64 m_charge = -1;
            bool m_staged = false;
        };
    }

    void RegisterDruidTreeOfLifeScenarios(Runner& r)
    {
        r.Register(new DruidTreeSpells());
        r.Register(new DruidTreeLifebloom());
        r.Register(new DruidTreeRegrowth());
    }
}
