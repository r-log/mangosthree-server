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
#include "combat/DamageInfo.h"
#include "data/dbc/DBCStores.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorForcedOutcomes.cpp
 * @brief The scenario of the forced melee outcomes (1800): the fixture's self-test of the seam, the critical block
 * roll of a blocked swing included.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of the three stances (2457, 71, 2458) and their passives (21156, 7376, 7381), Defensive State
        /// (5301, 5302 is absent), Victorious State (32215) and Victorious (32216), which a level 85 warrior holds or
        /// casts, and Strike (88161), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ForcedPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 88161: 26 fields, fnv 2a838a5b
{ 88161, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1800 `warrior-forced-outcomes`: a level 85 human warrior with a one-hander and a shield, and a Camel three
         * yards ahead of him. The seam of combat/ForcedMeleeOutcome.h answers each roll the scenario armed, once, and the
         * roll after it is drawn as the game draws it. One step acts (the other only reads at its end), at 0.3 s, each swing
         * and roll made by call at the engine's own function, the outcome read from what the engine returned:
         *  - his white swing at the Camel (UnitCombat::CalculateMeleeDamage, whose outcome is UnitCombat::RollMeleeOutcomeAgainst's)
         *    forced miss, dodge, parry, block, crit and hit, in that order;
         *  - the Camel's white swing at him forced block (he holds a shield), dodge and parry;
         *  - Strike (88161) as a special attack of his: UnitCombat::MeleeSpellHitResult forced dodge and parry,
         *    UnitCombat::IsSpellCrit forced crit;
         *  - after each of those thirteen uses, the same roll once more with nothing armed: the log shows the seam asked and
         *    answered none, and nothing is left armed. The Camel's special attack on him forced block (UnitCombat::IsSpellBlocked
         *    at him, which holds a shield) is read the same way and kept in the detail, not in the value;
         *  - the critical block roll of the Camel's blocked swing (the last group, since its arming makes the Camel's
         *    later asks of the kind log): the Camel's damage pinned to 2000 and his armor off, a swing forced to a
         *    block (CamelSwingsAt makes it, so it is dealt: his shield takes 30%, 600, and the rest comes off his
         *    health) with a critical block forced (the blocked amount doubles, 1200) and one with none forced (600),
         *    the blocked amounts read from each swing's own log; each of those two uses is followed by the same swing
         *    with nothing armed, whose roll draws against his critical block chance, 0 here, and tells the seam 0.
         *
         * `forced`: `white=<the six outcomes>,taken=<the three>,special=<the three>,critical=<the blocked amount with a
         * critical block forced>/<with none forced>,cleared=<the uses that were cleared>/<the uses>`. OK at
         * `white=miss/dodge/parry/block/crit/hit,taken=block/dodge/parry,special=dodge/parry/crit,critical=1200/600,
         * cleared=15/15` with the block read as asked: every forced outcome is the engine's outcome, each used once and
         * cleared. On the master nothing sets the seam and the scenario cannot build; on the head both lines read OK.
         * The line is the one the critical block group moves: the group and its count are the new kind's self-test.
         */
        class WarriorForcedOutcomes : public WarriorProofScenario
        {
        public:
            WarriorForcedOutcomes() : WarriorProofScenario("warrior-forced-outcomes", 1800, "forced") {}

        protected:
            bool TakesDamage() const override { return true; }

            /// Block (107), taught at creation and listed so that a stage change cannot lose it: its one effect
            /// (SPELL_EFFECT_BLOCK) sets the ability to block that a blocked swing's 30% reads.
            std::vector<uint32> KitSpells() const override { return { kBlockSpell }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return ForcedPrints(); }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_shield ? "equipped" : "not equipped"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || k != kActStep || !p || !camel)
                {
                    return;
                }
                m_ran = true;

                // his white swings at the Camel
                Combat::ForcedOutcome const whiteForced[] = { Combat::ForcedOutcome::Miss, Combat::ForcedOutcome::Dodge,
                                                              Combat::ForcedOutcome::Parry, Combat::ForcedOutcome::Block,
                                                              Combat::ForcedOutcome::Crit, Combat::ForcedOutcome::Hit };
                for (Combat::ForcedOutcome forced : whiteForced)
                {
                    m_white += (m_white.empty() ? "" : "/") + std::string(Swing(p, camel, forced));
                }
                // the Camel's white swings at him
                Combat::ForcedOutcome const takenForced[] = { Combat::ForcedOutcome::Block, Combat::ForcedOutcome::Dodge,
                                                              Combat::ForcedOutcome::Parry };
                for (Combat::ForcedOutcome forced : takenForced)
                {
                    m_taken += (m_taken.empty() ? "" : "/") + std::string(Swing(camel, p, forced));
                }
                // Strike as his special attack
                SpellEntry const* strike = sSpellStore.LookupEntry(kStrike);
                if (strike)
                {
                    Combat::ForcedOutcome const missForced[] = { Combat::ForcedOutcome::Dodge, Combat::ForcedOutcome::Parry };
                    for (Combat::ForcedOutcome forced : missForced)
                    {
                        m_special += (m_special.empty() ? "" : "/") + std::string(Special(p, camel, strike, forced));
                    }
                    m_special += "/" + std::string(Special(p, camel, strike, Combat::ForcedOutcome::Crit));
                    // the block site: the Camel's special attack on him, which holds a shield
                    m_block = Special(camel, p, strike, Combat::ForcedOutcome::Block);
                }
                // the critical block of a blocked swing: last, since arming it makes the Camel's later asks of the kind
                // log
                CamelDamage(*camel, uint32(kBlowTotal));
                NoArmor(*p);
                int64 const crit = CriticalBlockUse(camel, p, true);
                int64 const plain = CriticalBlockUse(camel, p, false);
                m_critical = std::to_string(crit) + "/" + std::to_string(plain);
                m_rec.Note("white " + m_white + "; taken " + m_taken + "; special " + m_special + "; block site " +
                           m_block + "; critical " + m_critical + "; uses " + std::to_string(m_uses) + ", cleared " +
                           std::to_string(m_cleared));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_shield)
                {
                    return "INVALID(his one-hander and shield did not hold in his hands; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const value = "white=" + m_white + ",taken=" + m_taken + ",special=" + m_special +
                                          ",critical=" + m_critical + ",cleared=" + std::to_string(m_cleared) + "/" +
                                          std::to_string(m_uses);
                bool const ok = m_white == "miss/dodge/parry/block/crit/hit" && m_taken == "block/dodge/parry" &&
                                m_special == "dodge/parry/crit" && m_block == "block" && m_critical == "1200/600" &&
                                m_uses == kUses && m_cleared == kUses;
                std::string const detail =
                    "each forced outcome is the engine's own, used once and cleared by the roll after it; the Camel's special attack "
                    "forced block read " + m_block + "; a blocked swing of " + std::to_string(kBlowTotal) +
                    " blocks 30% (600), and a forced critical block doubles it; his shield " +
                    (m_shield ? "on" : "not on");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A white swing of `attacker` at `victim` with `forced` armed, then one with nothing armed: the first's outcome
            /// as the engine answered it. The log must show the first answered as armed, the second asked and not answered.
            char const* Swing(Unit* attacker, Unit* victim, Combat::ForcedOutcome forced)
            {
                size_t const before = ForcedOutcomes::LogSize();
                Force(*attacker, Combat::ForcedRoll::WhiteSwing, forced);
                CalcDamageInfo first;
                attacker->Combat().CalculateMeleeDamage(victim, &first, BASE_ATTACK);
                CalcDamageInfo second;
                attacker->Combat().CalculateMeleeDamage(victim, &second, BASE_ATTACK);
                Settle(before, forced);
                return SwingName(first.hitOutCome);
            }

            /// A special attack of `attacker` at `victim` with `forced` armed on the roll that decides it (the hit result for
            /// a dodge or parry, the crit roll for a crit, the block roll for a block), then the same roll with nothing
            /// armed: the first's result as the engine answered it, as a word. The log must show the first answered as
            /// armed, the second asked and not answered.
            char const* Special(Unit* attacker, Unit* victim, SpellEntry const* spell, Combat::ForcedOutcome forced)
            {
                size_t const before = ForcedOutcomes::LogSize();
                char const* word = "?";
                if (forced == Combat::ForcedOutcome::Crit)
                {
                    Force(*attacker, Combat::ForcedRoll::SpecialCrit, forced);
                    bool const first = attacker->Combat().IsSpellCrit(victim, spell, SPELL_SCHOOL_MASK_NORMAL, BASE_ATTACK, SPELL_DIRECT_DAMAGE);
                    attacker->Combat().IsSpellCrit(victim, spell, SPELL_SCHOOL_MASK_NORMAL, BASE_ATTACK, SPELL_DIRECT_DAMAGE);
                    word = first ? "crit" : "none";
                }
                else if (forced == Combat::ForcedOutcome::Block)
                {
                    Force(*attacker, Combat::ForcedRoll::SpecialBlock, forced);
                    bool const first = victim->Combat().IsSpellBlocked(attacker, spell, BASE_ATTACK);
                    victim->Combat().IsSpellBlocked(attacker, spell, BASE_ATTACK);
                    word = first ? "block" : "none";
                }
                else
                {
                    Force(*attacker, Combat::ForcedRoll::SpecialHit, forced);
                    SpellMissInfo const first = attacker->Combat().MeleeSpellHitResult(victim, spell);
                    attacker->Combat().MeleeSpellHitResult(victim, spell);
                    word = MissName(first);
                }
                Settle(before, forced);
                return word;
            }

            /// The critical block roll of the Camel's blocked white swing at him, forced to a critical block when
            /// `critical` and to none when not, then the same swing with nothing armed: the blocked amount of the first
            /// swing as its own log shows it (the swings are made and dealt). The log must show the roll asked twice
            /// since the swing: the first answered as armed, the second not answered, each told his critical block
            /// chance (0 here); a use counts as cleared then, both swings blocks of the pinned total, with nothing left
            /// armed.
            int64 CriticalBlockUse(Unit* attacker, Unit* victim, bool critical)
            {
                size_t const before = ForcedOutcomes::LogSize();
                ForceCriticalBlock(*attacker, critical);
                CamelSwing const first = CamelSwingsAt(*attacker, *victim, Combat::ForcedOutcome::Block, m_rec);
                CamelSwing const second = CamelSwingsAt(*attacker, *victim, Combat::ForcedOutcome::Block, m_rec);
                std::vector<ForcedOutcomes::Asked> rolls;
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(before))
                {
                    if (ask.roll == Combat::ForcedRoll::CriticalBlock)
                    {
                        rolls.push_back(ask);
                    }
                }
                ++m_uses;
                Combat::ForcedOutcome const want = critical ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit;
                bool const swings = first.logged && second.logged && first.outcome == MELEE_HIT_BLOCK &&
                                    second.outcome == MELEE_HIT_BLOCK && first.total == kBlowTotal &&
                                    second.total == kBlowTotal;
                if (swings && rolls.size() == 2 && rolls[0].answered && rolls[0].outcome == want &&
                    !rolls[1].answered && rolls[0].chance == 0 && rolls[1].chance == 0 &&
                    ForcedOutcomes::Pending() == 0)
                {
                    ++m_cleared;
                }
                m_rec.Note(std::string("critical block ") + (critical ? "forced" : "not forced") + ": blocked " +
                           std::to_string(first.blocked) + " of " + std::to_string(first.total) +
                           ", the free swing blocked " + std::to_string(second.blocked) + " of " +
                           std::to_string(second.total));
                return first.blocked;
            }

            /// Counts one use, and one cleared use when the two asks since `before` were as the swing or roll wanted.
            void Settle(size_t before, Combat::ForcedOutcome forced)
            {
                std::vector<ForcedOutcomes::Asked> const asks = ForcedOutcomes::LogFrom(before);
                ++m_uses;
                if (asks.size() == 2 && asks[0].answered && asks[0].outcome == forced && !asks[1].answered && ForcedOutcomes::Pending() == 0)
                {
                    ++m_cleared;
                }
            }

            static constexpr uint32 kStrike = 88161;
            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;
            /// six white swings of his, three of the Camel's, three of his specials, one block site, two critical
            /// block uses
            static constexpr uint32 kUses = 15;
            /// the Camel's pinned white damage: its swing's total with his armor off
            static constexpr int64 kBlowTotal = 2000;

            bool m_shield = false;
            bool m_ran = false;
            uint32 m_uses = 0;
            uint32 m_cleared = 0;
            std::string m_white;
            std::string m_taken;
            std::string m_special;
            std::string m_block = "none";
            std::string m_critical = "none";
        };
    }

    void RegisterWarriorForcedOutcomesScenarios(Runner& r)
    {
        r.Register(new WarriorForcedOutcomes());
    }
}
