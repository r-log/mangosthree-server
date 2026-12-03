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

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosShamanChainHeal.cpp
 * @brief Chain Heal (1670): the jumps go to the most injured nearby members of his group, which the first target is in.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Chain Heal (1064) and Glyph of Chain Heal (55437), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ChainHealPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 1064: 26 fields, fnv 49ad2047
                { 1064, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 319 }, { "eff0.EffectBonusCoefficient", 1051931443 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 4 }, { "eff0.EffectDieSides", 49 }, { "eff0.EffectRealPointsPerLevel", 1075838976 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55437: 49 fields, fnv 3438e5aa
                { 55437, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 20 }, { "eff1.EffectSpellClassMask.Flags", 256 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1670 `shaman-chain-heal-jumps`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Chain
         * Heal (1064), in a group (an in-memory Group, linked by Player::SetGroup) with four level 85 human mage friends: A
         * (the first target, 15 yards ahead of him, at 50 percent), B (5 yards from A, at 90 percent), C (8 yards from A on
         * another side, so that B and C are 9.4 yards apart, at 40 percent) and D (full health, 14 yards from A), and a
         * fifth mage X outside the group, 6.3 yards from A (11.2 from B and 11.7 from C) at 20 percent. Two steps of 5 s, each setting the healths, taking
         * Chain Heal's cooldown off him by call and casting it at A, triggered, at the step's start, and reading the heal
         * logs of 1064 in its windows (no health is judged: the order of the logs is the order of the targets):
         *  1. the group as it stands;
         *  2. the group again with C in the group's subgroup 1 (the group's raid flag is not staged; the rule reads the
         *     group, not the subgroup).
         *
         * `chainHealJumps`: `chainHealJumps=group=<targets in the order of their logs>,subgroup=<the same>,outsider=<heals X took
         * in both steps>`, each target named by its letter. OK when both steps read `A>C>B` and X took none: the first jump
         * takes the lowest health percent of the group within 10 yards of A (C at 40 percent; X at 20 percent is outside the
         * group and B at 90 percent is the nearer), the second jumps on from C to B. The master takes the nearest injured one
         * (B first, then C): BUG at `A>B>C`. If a spawn fails or the group does not hold the five the line reads BUG (staging).
         */
        class ShamanChainHealJumps : public ShamanProofScenario
        {
        public:
            ShamanChainHealJumps() : ShamanProofScenario("shaman-chain-heal-jumps", 1670, "chainHealJumps") {}

        protected:
            std::vector<uint32> Spells() const override { return { kChainHeal }; }
            bool Heals() const override { return true; }

            /// A is the base's friend (in the group); B, C and D join the group and X stays out of it.
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const first = StageFriend(p, kAheadYards);
                m_rest.clear();
                m_outsider = ObjectGuid();
                bool all = first;
                for (size_t i = 0; i < kOthers; ++i)
                {
                    float const x = P0.x + Spot(i).first;
                    float const y = P0.y + kAheadYards + Spot(i).second;
                    Load(x, y);
                    Player* mage = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE);
                    if (!mage)
                    {
                        all = false;
                        continue;
                    }
                    mage->SetLevel(kFriendLevel);
                    mage->InitStatsForLevel(true);
                    if (i == kOutsider)
                    {
                        m_outsider = mage->GetObjectGuid();
                    }
                    else
                    {
                        mage->SetGroup(m_group.get(), 0);
                        m_rest.push_back(mage->GetObjectGuid());
                    }
                }
                m_staged = all && m_rest.size() == kOthers - 1 && bool(m_outsider);
                m_rec.Note(std::string("A, B, C, D and X ") + (m_staged ? "spawned" : "not all spawned") +
                           "; A, B, C and D in his group, X outside it");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ChainHealPrints().begin(), ChainHealPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kSteps - 1)
                    {
                        Leave(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                Player* a = Friend();
                Player* b = At(0);
                Player* c = At(1);
                Player* d = At(2);
                Player* x = m_outsider ? sPlayerRegistry.Find(m_outsider) : NULL;
                bool const here = m_staged && a && b && c && d && x;
                Group const* group = m_group.get();
                bool const grouped = here && group && p->GetGroup() == group && a->GetGroup() == group && b->GetGroup() == group &&
                                     c->GetGroup() == group && d->GetGroup() == group && !x->GetGroup();
                reads["staged"] = grouped ? 1 : 0;
                if (!grouped)
                {
                    m_rec.Note("the five were not staged as wanted");
                    return;
                }
                if (k == 1)
                {
                    c->SetGroup(NULL);
                    c->SetGroup(m_group.get(), 1);
                    reads["subgroup"] = c->GetGroup() == group && c->GetSubGroup() == 1 ? 1 : 0;
                    m_rec.Note(std::string("C moved to the group's subgroup 1: ") + (reads["subgroup"] ? "held" : "not held"));
                }
                SetPercent(a, 50);
                SetPercent(b, 90);
                SetPercent(c, 40);
                SetPercent(d, 100);
                SetPercent(x, 20);
                m_rec.Note("healths set: A 50, B 90, C 40, D 100, X 20 percent");
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->RemoveSpellCooldown(kChainHeal, true);
                m_rec.Note("he casts Chain Heal at A, triggered");
                p->CastSpell(a, kChainHeal, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 1, "staged") != 1 || Kept(st, 1, "subgroup") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the group did not hold the five as wanted)";
                }
                std::string const group = Order(0);
                std::string const subgroup = Order(1);
                uint32 const outsider = Took(0, 'X') + Took(1, 'X');
                bool const ok = group == "A>C>B" && subgroup == "A>C>B" && outsider == 0;
                std::string const line = "group=" + group + ",subgroup=" + subgroup + ",outsider=" + U(outsider);
                std::string const detail =
                    "Chain Heal (1064) cast at A, who is at 50 percent in a group with B (90 percent, 5 yards from A), C (40 percent, 8 yards from A) "
                    "and D (full health), while X (20 percent, 6.3 yards from A) is outside the group, heals A, then the lowest percent of the group "
                    "within 10 yards of A (C, not the nearer B), then B, and never X (" + std::string(ok ? "so it did" : "it did not") +
                    "); the same with C in the group's subgroup 1";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kChainHeal = 1064;
            static constexpr uint32 kStepMs = 5000;
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kAheadYards = 15.0f;        ///< A's distance ahead of him, in his +y direction
            static constexpr size_t kOthers = 4;               ///< B, C, D (in the group) and X (outside it)
            static constexpr size_t kOutsider = 3;

            /// Where B, C, D and X stand, in yards from A (east, north).
            static std::pair<float, float> Spot(size_t i)
            {
                static float const spots[kOthers][2] = { { 5.0f, 0.0f }, { 0.0f, 8.0f }, { 8.0f, -12.0f }, { -6.0f, -2.0f } };
                return std::make_pair(spots[i][0], spots[i][1]);
            }

            bool m_staged = false;
            ObjectGuid m_outsider;
            std::vector<ObjectGuid> m_rest;     ///< B, C and D, the ones of the group besides A

            Player* At(size_t i) const
            {
                return i < m_rest.size() ? sPlayerRegistry.Find(m_rest[i]) : NULL;
            }

            static void SetPercent(Player* player, uint32 percent)
            {
                player->SetHealth(player->GetMaxHealth() * percent / 100);
            }

            /// The group left, so that no player holds a link to the deleted group.
            void Leave(Player* p)
            {
                for (size_t i = 0; i < m_rest.size(); ++i)
                {
                    if (Player* member = At(i))
                    {
                        member->SetGroup(NULL);
                    }
                }
                LeaveTheGroup(p);
            }

            /// The letter of a unit's guid: A, B, C, D or X; ? for another.
            char LetterOf(uint64 raw) const
            {
                if (Friend() && Friend()->GetObjectGuid().GetRawValue() == raw)
                {
                    return 'A';
                }
                for (size_t i = 0; i < m_rest.size(); ++i)
                {
                    if (m_rest[i].GetRawValue() == raw)
                    {
                        return char('B' + i);
                    }
                }
                return m_outsider && m_outsider.GetRawValue() == raw ? 'X' : '?';
            }

            /// The targets of the heal logs of Chain Heal in step k's windows, in order, joined by `>`.
            std::string Order(uint32 k) const
            {
                std::string out;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == kChainHeal)
                    {
                        out += (out.empty() ? "" : ">") + std::string(1, LetterOf(log.target));
                    }
                }
                return out.empty() ? std::string("none") : out;
            }

            /// How many heal logs of Chain Heal in step k's windows name the unit `letter`.
            uint32 Took(uint32 k, char letter) const
            {
                std::string const order = Order(k);
                return uint32(std::count(order.begin(), order.end(), letter));
            }
        };
    }

    void RegisterShamanChainHealScenarios(Runner& r)
    {
        r.Register(new ShamanChainHealJumps());
    }
}
