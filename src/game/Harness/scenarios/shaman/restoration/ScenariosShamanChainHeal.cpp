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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosShamanChainHeal.cpp
 * @brief Chain Heal: the jumps go to the member of his group missing the most health within 12.5 yards of the one before,
 * the first target's group being the one the jumps stay in (1670); the amounts of a chain's hits (1736).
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
         * Heal (1064), in a group (an in-memory Group, linked by Player::SetGroup) with four level 85 friends: A (the first
         * target, a mage 15 yards ahead of him, at 50 percent), B (a warrior, 5 yards from A, at 45 percent), C (a mage, 8
         * yards from A on another side, so that B and C are 9.4 yards apart, at 40 percent) and D (a mage at 10.5 yards from
         * A, inside Chain Heal's 12.5 yards and outside the engine's 10, 11.6 yards from B and 18.5 from C, at 35 percent),
         * and a fifth mage X outside the group, 6.3 yards from A at 20 percent. B has the greater maximum health, so
         * that the pick by health missing and the pick by percent part: C misses 60 percent of a mage's maximum, D 65 and B
         * 55 percent of a warrior's (the staging read is `pick` below). Two steps of 5 s, each setting the healths,
         * taking Chain Heal's cooldown off him by call and casting it at A, triggered, at the step's start, and reading the
         * heal logs of 1064 in its windows (no health is judged: the order of the logs is the order of the targets):
         *  1. the group as it stands;
         *  2. the group again with C in the group's subgroup 1 (the group's raid flag is not staged; the rule reads the
         *     group, not the subgroup).
         *
         * `chainHealJumps`: `chainHealJumps=group=<targets in the order of their logs>,subgroup=<the same>,outsider=<heals X took
         * in both steps>`, each target named by its letter. OK when both steps read `A>B>D` and X took none: the first jump
         * takes the member missing the most health within 12.5 yards of A (B, the warrior, who misses the most though his
         * percent is above C's and D's), the second goes on from B to D (11.6 yards, missing more than C, who is 9.4
         * yards from B), and D has nobody of the group left within 12.5 yards. The master takes the lowest percent of the
         * group within 10 yards (C at 40 percent, D is out of its reach, then B): BUG at `A>C>B`. If a spawn fails, the
         * group does not hold the five or the healths are not as the pick needs (`pick`), the line reads BUG (staging).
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
                    // B, the one of the greater maximum health, is a warrior; the others are mages
                    Player* mage = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), i == 0 ? CLASS_WARRIOR : CLASS_MAGE);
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
                           "; A, B, C and D in his group, X outside it; B a warrior, the others mages");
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
                SetPercent(b, 45);
                SetPercent(c, 40);
                SetPercent(d, 35);
                SetPercent(x, 20);
                m_rec.Note("healths set: A 50, B 45, C 40, D 35, X 20 percent");
                // the picks by health missing and by percent part when B misses the most (a warrior's 55 percent against
                // a mage's 65 percent for D and 60 for C) while C has the lowest percent among those within 10 yards of A
                int64 const missB = int64(b->GetMaxHealth()) - int64(b->GetHealth());
                int64 const missC = int64(c->GetMaxHealth()) - int64(c->GetHealth());
                int64 const missD = int64(d->GetMaxHealth()) - int64(d->GetHealth());
                reads["pick"] = (missB > missD && missD > missC) ? 1 : 0;
                m_rec.Note(std::string("B misses more than D and D more than C: ") + (reads["pick"] ? "yes" : "no"));
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(kChainHeal, true);
                m_rec.Note("he casts Chain Heal at A, triggered");
                p->CastSpell(a, kChainHeal, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 1, "staged") != 1 || Kept(st, 1, "subgroup") != 1 ||
                    Kept(st, 0, "pick") != 1 || Kept(st, 1, "pick") != 1)
                {
                    return "BUG(staging: the steps did not all run, the group did not hold the five as wanted, or the healths did not part the picks)";
                }
                std::string const group = Order(0);
                std::string const subgroup = Order(1);
                uint32 const outsider = Took(0, 'X') + Took(1, 'X');
                bool const ok = group == "A>B>D" && subgroup == "A>B>D" && outsider == 0;
                std::string const line = "group=" + group + ",subgroup=" + subgroup + ",outsider=" + U(outsider);
                std::string const detail =
                    "Chain Heal (1064) cast at A, who is at 50 percent in a group with B (a warrior at 45 percent, 5 yards from A), C (40 percent, 8 yards "
                    "from A) and D (35 percent, 10.5 yards from A), while X (20 percent, 6.3 yards from A) is outside the group, heals A, then the member "
                    "missing the most health within 12.5 yards of A (B, the warrior of the greater maximum, not C of the lowest percent within 10 "
                    "yards), then D (11.6 yards from B, missing more than C), and never X (" + std::string(ok ? "so it did" : "it did not") +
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
                static float const spots[kOthers][2] = { { 5.0f, 0.0f }, { 0.0f, 8.0f }, { 0.0f, -10.5f }, { -6.0f, -2.0f } };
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

        /// The fingerprints 1736 adds to the stage's: Riptide (61295), Glyph of Riptide (63273) and the other heals whose chain
        /// data the engine reads (Healing Wave 331, Greater Healing Wave 77472, Healing Surge 8004), as prints.py writes them.
        std::vector<SpellPrint> const& ChainHealAmountsPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 61295: 72 fields, fnv 2851010d
                { 61295, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 638 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 53 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectBonusCoefficient", 1038509670 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 63273: 26 fields, fnv 8ca18a44
                { 63273, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77472: 26 fields, fnv 15b43baa
                { 77472, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1064799568 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1736 `shaman-chain-heal-amounts`: the Restoration stage with his healing power raised to 10000 (so that the spell
         * power share of a heal, 0.35 of it, is well above the spread of the base roll) and four level 85 human mage friends
         * A, B, C and D at half health in his group, 13, 21, 29 and 37 yards ahead of him (8 yards apart, each within 12.5
         * yards of the next, all within 40 of him), whose health is set to half again before each cast. The jumps' order is
         * deterministic: the health missing is the same everywhere, the nearer wins, so Chain Heal at A goes A, B, C, D.
         * Eight steps of 3 s, each acting at its start and read at its end, every cast triggered with Chain Heal's and
         * Riptide's cooldowns taken off by call (the stepped clock never runs them out):
         *  1. the stage read;
         *  2. Chain Heal at A;
         *  3. the same with Glyph of Chain Heal (55437, put on him by call) held;
         *  4. the glyph taken off, his spell crit made certain, Chain Heal at A;
         *  5. his crit taken off, Riptide at A;
         *  6. Chain Heal at A, which holds his Riptide;
         *  7. A's Riptide taken off, Riptide at B;
         *  8. Chain Heal at A again, with Riptide on B and none on A (a jump onto B is not the cast's target).
         *
         * A base is rolled for each target of the cast, not once (Spell::CalculateDamage rolls for each target, and a scaled
         * effect's roll is coefficient x scale x variance, halved, either side: UnitCombat::CalculateSpellDamage), so
         * what is judged is the range of each target's heal, taken before each cast from the engine: 2000 samples of
         * the effect's scaled value as a cast takes it, each through UnitCombat::SpellHealingBonusDone for that friend
         * at his half health (his Deep Healing term, his mastery and the done percents included). A heal is in its band
         * when it lies between the band's lowest and highest times the cast's factor for its place in the chain (1,
         * 0.7, 0.49, 0.343; with the glyph, whose effect 1 adds 15 percent to the jump multiplier, 1, 0.805, 0.805
         * squared and cubed; times 2 for a crit, which the jump takes on its own roll after the multiplier, and times
         * 1.25 for a chain that consumed Riptide), with 12 points and 0.5 percent of slack for the sampling's ends. At
         * 10000 healing power the share is 3500 against a base of 3515 rolled 233 either side, so a jump that cuts the
         * base alone (0.7 x base + share) lies above its band by 0.3 x 3500 less the spread, and a chain that does not
         * take Riptide's percent on its jumps or on the whole amount lies outside its band.
         *
         * The glyph's own cut is judged against the percents the engine composes for Chain Heal's done amount (SpellModMgr::ApplySpellMod
         * over his modifiers, read in each act): the glyph lowers that percent and A's highest heal follows the ratio of the two. The
         * record follows the engine's composition of the percents, not a rule of its own.
         *
         * `chainHealAmounts`: `jumps=<a>,glyph=<a>,crit=<a>,riptide=<a>/<gone|here>,other=<a>/<kept|gone>`, where <a> is `ok`
         * when the cast's four heals all landed and all lie in their bands, `off` when all four landed and one does not, and
         * `short<n>` when only n landed (a jump that did not land is a staging fault, not a wrong amount: with 8 yards
         * between friends and 12.5 yards of reach every jump lands, and the detail names the order and each heal). OK at
         * `jumps=ok,glyph=ok,crit=ok,riptide=ok/gone,other=ok/kept`. The master cuts the jump's base alone and leaves the
         * share whole, and adds Riptide's quarter to the first target's base alone: BUG at
         * `jumps=off,glyph=off,crit=off,riptide=off/gone,other=off/kept` (its first heal of each cast is in its band, the
         * jumps lie above it; its Riptide is consumed on the first target as the head's is).
         */
        class ShamanChainHealAmounts : public RestorationProofScenario
        {
        public:
            ShamanChainHealAmounts() : RestorationProofScenario("shaman-chain-heal-amounts", 1736, "chainHealAmounts") {}

        protected:
            std::vector<uint32> Spells() const override { return { kChainHealSpell, kRiptide }; }
            int32 SpellPower() const override { return kHealingPower; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), ChainHealPrints().begin(), ChainHealPrints().end());
                prints.insert(prints.end(), ChainHealAmountsPrints().begin(), ChainHealAmountsPrints().end());
                return prints;
            }

            /// A, 13 yards from him in his group, and B, C and D 8 yards beyond each other, in the group too, at half health.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                bool all = StageFriend(p, kFirstYards);
                m_more.clear();
                for (uint32 i = 1; i < kFriends; ++i)
                {
                    float const x = P0.x;
                    float const y = P0.y + kFirstYards + kApartYards * float(i);
                    Load(x, y);
                    Player* mage = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE);
                    if (!mage)
                    {
                        all = false;
                        continue;
                    }
                    mage->SetLevel(kFriendLevel);
                    mage->InitStatsForLevel(true);
                    mage->SetGroup(m_group.get(), 0);
                    mage->SetHealth(mage->GetMaxHealth() / 2);
                    m_more.push_back(mage->GetObjectGuid());
                }
                m_staged = all && m_more.size() == kFriends - 1;
                m_rec.Note(std::string("A, B, C and D ") + (m_staged ? "spawned" : "not all spawned") + ", 8 yards apart in a line, in his group; his healing power " +
                           std::to_string(p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE)) + " (staged " + std::to_string(kHealingPower) + ")");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* a = Friend();
                Player* b = At(1);
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kRiptideAStep)
                    {
                        reads["onA"] = Holds(a, kRiptide);
                    }
                    else if (k == kOnRiptideStep)
                    {
                        reads["goneA"] = Holds(a, kRiptide) ? 0 : 1;
                    }
                    else if (k == kRiptideBStep)
                    {
                        reads["onB"] = Holds(b, kRiptide);
                    }
                    else if (k == kOtherStep)
                    {
                        reads["keptB"] = Holds(b, kRiptide);
                    }
                    if (k == kSteps - 1)
                    {
                        Leave(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                bool grouped = m_staged && a && p->GetGroup() == m_group.get() && a->GetGroup() == m_group.get();
                for (uint32 i = 1; i < kFriends; ++i)
                {
                    Player* friendPlayer = At(i);
                    grouped = grouped && friendPlayer && friendPlayer->GetGroup() == m_group.get();
                }
                reads["staged"] = grouped ? 1 : 0;
                if (!grouped)
                {
                    m_rec.Note("A, B, C and D were not staged as wanted");
                    return;
                }
                if (k == kStageStep)
                {
                    reads["power"] = p->Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE) >= kHealingPower * 9 / 10 ? 1 : 0;
                    return;
                }
                if (k == kGlyphStep)
                {
                    PutAura(p, kGlyphOfChainHeal, p);
                    reads["glyph"] = Holds(p, kGlyphOfChainHeal);
                    m_rec.Note(std::string("Glyph of Chain Heal put on him by call: ") + (reads["glyph"] ? "held" : "not held"));
                }
                else if (k == kCritStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyphOfChainHeal);
                    SetCrit(*p, true);
                    m_rec.Note("the glyph taken off him, his spell crit made certain");
                }
                else if (k == kRiptideAStep)
                {
                    SetCrit(*p, false);
                    m_rec.Note("his spell crit taken off again");
                }
                else if (k == kRiptideBStep)
                {
                    a->Auras().RemoveAurasByCasterSpell(kRiptide, p->GetObjectGuid());
                    m_rec.Note("A's Riptide taken off");
                }
                if (k == kRiptideAStep || k == kRiptideBStep)
                {
                    PrepareCast(*p, kRiptide, reads, false);
                    p->CastSpell(k == kRiptideAStep ? a : b, kRiptide, true);
                    m_rec.Note(std::string("Riptide cast at ") + (k == kRiptideAStep ? "A" : "B") + ", triggered");
                    return;
                }
                PrepareCast(*p, kChainHealSpell, reads, true);
                p->CastSpell(a, kChainHealSpell, true);
                m_rec.Note("Chain Heal cast at A, triggered");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStageStep, "staged") != 1 || Kept(st, kStageStep, "power") != 1 || Kept(st, kGlyphStep, "glyph") != 1 ||
                    Kept(st, kRiptideAStep, "onA") != 1 || Kept(st, kRiptideBStep, "onB") != 1)
                {
                    return "BUG(staging: the steps did not all run, the four friends, the healing power, the glyph or the two Riptides were not staged as wanted)";
                }
                std::string detail;
                static float const plain[kFriends] = { 1.0f, 0.7f, 0.49f, 0.343f };
                static float const glyphed[kFriends] = { 1.0f, 0.805f, 0.805f * 0.805f, 0.805f * 0.805f * 0.805f };
                std::string const jumps = Judge(st, kPlainStep, plain, 1.0f, false, "plain", detail);
                std::string const glyph = Judge(st, kGlyphStep, glyphed, 1.0f, false, "glyph", detail);
                std::string const crit = Judge(st, kCritStep, plain, 2.0f, true, "crit", detail);
                std::string const riptide = Judge(st, kOnRiptideStep, plain, 1.25f, false, "riptide", detail);
                std::string const other = Judge(st, kOtherStep, plain, 1.0f, false, "other", detail);
                bool const gone = Kept(st, kOnRiptideStep, "goneA") == 1;
                bool const kept = Kept(st, kOtherStep, "keptB") == 1;
                // the glyph's own cut, against the engine's composed percents read in each act: the glyph's -10 is in his sums
                // (the percent falls) and A's highest heal falls by the same ratio
                int64 const hiPlain = Kept(st, kPlainStep, "hi0");
                int64 const hiGlyph = Kept(st, kGlyphStep, "hi0");
                int64 const pctPlain = Kept(st, kPlainStep, "pct");
                int64 const pctGlyph = Kept(st, kGlyphStep, "pct");
                bool const cut = hiPlain > 0 && pctPlain > 0 && pctGlyph > 0 && pctGlyph < pctPlain &&
                                 std::llabs(hiGlyph - hiPlain * pctGlyph / pctPlain) <= Slack(hiPlain);
                detail += "; the glyph lowers his done percent of Chain Heal from " + std::to_string(pctPlain) + " to " + std::to_string(pctGlyph) +
                          " and A's highest heal by that ratio: " + (cut ? "yes" : "no");
                bool const ok = jumps == "ok" && glyph == "ok" && crit == "ok" && riptide == "ok" && other == "ok" && gone && kept && cut;
                std::string const line = "jumps=" + jumps + ",glyph=" + glyph + ",crit=" + crit + ",riptide=" + riptide + "/" + (gone ? "gone" : "here") +
                                         ",other=" + other + "/" + (kept ? "kept" : "gone");
                std::string const text =
                    "each hit of a Chain Heal takes the whole done amount of its place in the chain (0.7 a jump, 0.805 with Glyph of Chain Heal), the spell "
                    "power share included, a jump's crit coming on top; a chain whose first target holds his Riptide consumes it and heals every target 25 "
                    "percent more; a Riptide on a target that is not the first stays: " + detail;
                return line + (ok ? "(OK: " : "(BUG: ") + text + ")";
            }

        private:
            static constexpr int32 kHealingPower = 10000;      ///< the healing power staged, so that the share dwarfs the roll
            static constexpr uint32 kGlyphOfChainHeal = 55437;
            static constexpr uint32 kFriends = 4;
            static constexpr float kFirstYards = 13.0f;        ///< A's distance ahead of him, in his +y direction
            static constexpr float kApartYards = 8.0f;         ///< each next friend's distance beyond the one before
            static constexpr uint32 kSamples = 2000;           ///< base samples taken for each friend's band
            static constexpr uint32 kStepMs = 3000;
            static constexpr uint32 kSteps = 8;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kPlainStep = 1;
            static constexpr uint32 kGlyphStep = 2;
            static constexpr uint32 kCritStep = 3;
            static constexpr uint32 kRiptideAStep = 4;
            static constexpr uint32 kOnRiptideStep = 5;
            static constexpr uint32 kRiptideBStep = 6;
            static constexpr uint32 kOtherStep = 7;

            bool m_staged = false;
            std::vector<ObjectGuid> m_more;     ///< B, C and D

            /// Friend i: A for 0, then B, C and D.
            Player* At(uint32 i) const
            {
                if (i == 0)
                {
                    return Friend();
                }
                return i - 1 < m_more.size() ? sPlayerRegistry.Find(m_more[i - 1]) : NULL;
            }

            /// The friends' groups left, so that no player holds a link to the deleted group.
            void Leave(Player* p)
            {
                for (uint32 i = 1; i < kFriends; ++i)
                {
                    if (Player* friendPlayer = At(i))
                    {
                        friendPlayer->SetGroup(NULL);
                    }
                }
                LeaveTheGroup(p);
            }

            /// The slack, in points, a heal of about `value` is allowed past its band's ends: 12 and half a percent.
            static int64 Slack(int64 value)
            {
                return 12 + value / 200;
            }

            /// Before a cast of `spell`: the friends' health set to half, his mana full and `spell`'s cooldown taken off;
            /// for a chain heal each friend's band (lowest and highest heal of the effect's scaled value through
            /// UnitCombat::SpellHealingBonusDone for that friend, `kSamples` samples) kept in `reads` as lo<i> and
            /// hi<i>.
            void PrepareCast(Player& p, uint32 spell, std::map<std::string, int64>& reads, bool bands)
            {
                for (uint32 i = 0; i < kFriends; ++i)
                {
                    HalveHealth(At(i));
                }
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
                p.Casting().RemoveSpellCooldown(spell, true);
                if (!bands)
                {
                    return;
                }
                reads["pct"] = ModifiedPercent(p, spell, SPELLMOD_DAMAGE);
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellEffectEntry const* effect = info ? info->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                for (uint32 i = 0; i < kFriends; ++i)
                {
                    int64 lo = INT64_MAX;
                    int64 hi = 0;
                    for (uint32 sample = 0; effect && sample < kSamples; ++sample)
                    {
                        int32 points = effect->EffectBasePoints;
                        int32 const base = p.Combat().CalculateSpellDamage(At(i), info, EFFECT_INDEX_0, &points);
                        int64 const healed = int64(p.Combat().SpellHealingBonusDone(At(i), info, base, HEAL));
                        lo = std::min(lo, healed);
                        hi = std::max(hi, healed);
                    }
                    reads["lo" + U(i)] = effect ? lo : 0;
                    reads["hi" + U(i)] = effect ? hi : 0;
                }
                m_rec.Note(std::string("each friend's band for ") + U(spell) + " taken from " + U(kSamples) + " samples");
            }

            /// The targets of step k's Chain Heal logs in order, as indexes of the friends (A 0 ... D 3; 9 for another).
            std::vector<uint32> OrderOf(uint32 k) const
            {
                std::vector<uint32> order;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == kChainHealSpell)
                    {
                        uint32 who = 9;
                        for (uint32 f = 0; f < kFriends; ++f)
                        {
                            Player* friendPlayer = At(f);
                            if (friendPlayer && friendPlayer->GetObjectGuid().GetRawValue() == log.target)
                            {
                                who = f;
                            }
                        }
                        order.push_back(who);
                    }
                }
                return order;
            }

            /// What step k's Chain Heal did against its bands: `ok`, `off` or `short<n>`. `ratios` are the factors of the
            /// places in the chain, `scale` the cast's own factor (2 for a crit, 1.25 for Riptide's quarter); the heal at
            /// place i is judged against the band of the friend it landed on. `detail` gets the order and the amounts.
            std::string Judge(St const& st, uint32 k, float const* ratios, float scale, bool crit, char const* name, std::string& detail) const
            {
                std::vector<uint32> const order = OrderOf(k);
                std::string letters;
                std::string amounts;
                uint32 landed = 0;
                bool inBands = true;
                // every friend's heals of the step in order: the first of each is the chain's hit on him
                for (size_t place = 0; place < order.size() && place < kFriends; ++place)
                {
                    uint32 const who = order[place];
                    letters += who < kFriends ? std::string(1, char('A' + who)) : std::string("?");
                    if (who >= kFriends)
                    {
                        inBands = false;
                        continue;
                    }
                    std::vector<HealLog> const logs = HealLogsOf(k, kChainHealSpell, At(who)->GetObjectGuid());
                    if (logs.empty())
                    {
                        inBands = false;
                        continue;
                    }
                    ++landed;
                    int64 const heal = int64(logs[0].heal);
                    int64 const lo = Kept(st, k, ("lo" + U(who)).c_str());
                    int64 const hi = Kept(st, k, ("hi" + U(who)).c_str());
                    int64 const lowest = int64(double(lo) * double(ratios[place]) * double(scale));
                    int64 const highest = int64(double(hi) * double(ratios[place]) * double(scale));
                    bool const inBand = lo > 0 && heal >= lowest - Slack(lowest) && heal <= highest + Slack(highest) && (!crit || logs[0].crit);
                    inBands = inBands && inBand;
                    amounts += (amounts.empty() ? "" : " ") + std::to_string(heal) + (inBand ? "" : "!") + "[" + std::to_string(lowest) + "-" + std::to_string(highest) + "]";
                }
                detail += std::string(detail.empty() ? "" : "; ") + name + ": the order " + (letters.empty() ? std::string("none") : letters) + ", the heals " +
                          (amounts.empty() ? std::string("none") : amounts) + " (a ! marks one outside its band)";
                if (landed < kFriends)
                {
                    return "short" + U(landed);
                }
                return inBands ? "ok" : "off";
            }
        };
    }

    void RegisterShamanChainHealScenarios(Runner& r)
    {
        r.Register(new ShamanChainHealJumps());
        r.Register(new ShamanChainHealAmounts());
    }
}
