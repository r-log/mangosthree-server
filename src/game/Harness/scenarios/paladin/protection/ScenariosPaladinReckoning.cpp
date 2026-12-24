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

#include "Harness/StagedWarriorScenario.h"
#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Harness/scenarios/paladin/protection/ProtectionPathPrints.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinReckoning.cpp
 * @brief The scenarios of Reckoning (2184: it starts only from a blocked attack, and its extra attacks come at once)
 * and of an extra attack in general (2185: the swing that earns one is followed by it, the next swing is its own).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenarios 2184 and 2185 put on him beyond the prints of the Protection path:
        /// Reckoning (20179), the buff it casts (20178) and its extra attack (32746), Hand of Justice (15600) and its
        /// extra attack (15601), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ReckoningPrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPathPrints(
            {
// 20179: 26 fields, fnv d4471381
{ 20179, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 20178 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20178: 26 fields, fnv 75fb8f1f
{ 20178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 32746 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32746: 26 fields, fnv 5fc40f4e
{ 32746, { { "eff0.present", 1 }, { "eff0.Effect", 19 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 15600: 26 fields, fnv fe30b7c3
{ 15600, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 15601 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 15601: 26 fields, fnv 5fc40f4e
{ 15601, { { "eff0.present", 1 }, { "eff0.Effect", 19 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The Camel's health in these scenarios: a number no swing of his empties.
        constexpr uint32 kCamelHealth = 3000000;

        /**
         * S2184 `paladin-reckoning`: a level 85 human paladin with the Protection path and Reckoning (20179, its second
         * rank: 20 percent), a one-hander (2.6 s) and a shield in his hands, no seal, and the Camel three yards ahead
         * (3,000,000 health), in one act:
         *  - the Camel's white swing at him forced to a plain hit, the chance rolls of Reckoning armed to land: the
         *    buff 20178 on him afterwards is read (`hit`) and taken off;
         *  - the Camel's white swing at him forced to a block (his shield, the critical block forced off), the same
         *    chance rolls armed: the buff on him afterwards is read (`block`), and left on;
         *  - five white swings of his at the Camel, each forced to a plain hit (two armed when an extra attack is due),
         *    the swings each made as the packets his client was sent count them (`swings`, one number for each).
         * The text: "You have a 20% chance after blocking an attack for your next 4 weapon swings within 8 sec to
         * generate an additional attack." Reckoning's buff 20178 has 4 charges and lasts 8 s; each white hit under it
         * casts 32746, one extra attack, which comes at once after the swing that earned it (the extra swing earns
         * none: a count stands until it is over).
         *
         * `reckoning`: `hit=<0 or 1>,block=<0 or 1>,swings=<n>/<n>/<n>/<n>/<n>`. OK at
         * `hit=0,block=1,swings=2/2/2/2/1`: a plain hit starts nothing, a block starts the buff, and its four charges
         * give an extra attack at each of the first four swings, the fifth swings alone. At the base (BUG) any hit he
         * takes starts the buff and an extra attack waits for the next swing, which cannot earn its own:
         * `hit=1,block=1,swings=1/2/1/2/1`. INVALID when the shield or Reckoning did not hold, or either of the
         * Camel's swings was not the outcome it was forced to (the notes name which).
         */
        class PaladinReckoning : public PaladinSealScenario
        {
        public:
            PaladinReckoning() : PaladinSealScenario("paladin-reckoning", 2184, "reckoning") {}

        protected:
            /// The blows the Camel lands on him are damage he takes.
            bool TakesDamage() const override { return true; }

            /// The Protection tab's path, then Reckoning: ten points in the tree stand before its tier.
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(ProtPath(), { kReckoning }));
            }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_shield ? "held" : "not both held"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return ReckoningPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    ClearForced();
                    return;
                }
                if (k != kActStep || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                SealsOff(*p);
                p->Auras().RemoveAurasDueToSpell(kBuff);
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(camel->GetMaxHealth());
                reads["taught"] = p->HasSpell(kReckoning) ? 1 : 0;
                reads["shield"] = m_shield && p->CanBlock() ? 1 : 0;

                // a plain hit taken: the buff is not his
                StagedWarriorScenario::CamelSwing const plain = Taken(*p, *camel, Combat::ForcedOutcome::Hit);
                reads["hitSwing"] = plain.answered && plain.logged && plain.outcome != MELEE_HIT_BLOCK ? 1 : 0;
                reads["hit"] = Holds(p, kBuff);
                p->Auras().RemoveAurasDueToSpell(kBuff);

                // a block: the buff is his, and stays for the swings
                StagedWarriorScenario::CamelSwing const blocked = Taken(*p, *camel, Combat::ForcedOutcome::Block);
                reads["blockSwing"] = blocked.answered && blocked.logged && blocked.outcome == MELEE_HIT_BLOCK ? 1 : 0;
                reads["block"] = Holds(p, kBuff);
                m_rec.Note("the buff after a plain hit: " + U(uint32(reads["hit"])) + ", after a block: " +
                           U(uint32(reads["block"])));

                std::vector<int64> swings;
                for (uint32 swing = 0; swing < kSwings; ++swing)
                {
                    size_t const from = m_rec.Packets().size();
                    DropForced();
                    for (uint32 hit = 0; hit < (swing + 1 < kSwings ? 2u : 1u); ++hit)
                    {
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    }
                    StrikeAt(*p, camel);
                    swings.push_back(SwingsSince(m_rec, from, *p));
                }
                DropForced();
                reads["swings"] = 1;
                m_swings = Slashed(swings);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kActStep, "taught") != 1 || Kept(st, kActStep, "shield") != 1)
                {
                    return "INVALID(Reckoning (" + U(kReckoning) + ") was not learned, or his shield did not hold or "
                           "he cannot block)";
                }
                if (Kept(st, kActStep, "hitSwing") != 1 || Kept(st, kActStep, "blockSwing") != 1)
                {
                    return "INVALID(the Camel's swing was not the plain hit or the block it was forced to: the swing "
                           "the seam answered and his log shows)";
                }
                std::string const value = "hit=" + U(uint32(Kept(st, kActStep, "hit"))) + ",block=" +
                                          U(uint32(Kept(st, kActStep, "block"))) + ",swings=" + m_swings;
                bool const ok = value == kWanted;
                std::string const detail =
                    "a plain hit taken starts no Reckoning, a block does; its buff of four charges gives an extra "
                    "attack at once after each of the first four white swings and the fifth swings alone";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A white swing of the Camel at him, his health full, forced to `outcome`, the chance rolls of Reckoning
            /// armed to land (events a script refuses roll too, so several are armed; what is left is dropped), his
            /// critical block forced off.
            StagedWarriorScenario::CamelSwing Taken(Player& p, Creature& camel, Combat::ForcedOutcome outcome)
            {
                p.SetHealth(p.GetMaxHealth());
                DropForcedProcs();
                ForceProcs(p, kReckoning, true);
                StagedWarriorScenario::ForceCriticalBlock(camel, false);
                StagedWarriorScenario::CamelSwing const swing =
                    StagedWarriorScenario::CamelSwingsAt(camel, p, outcome, m_rec);
                DropForcedProcs();
                return swing;
            }

            static constexpr uint32 kReckoning = 20179;
            static constexpr uint32 kBuff = 20178;
            static constexpr uint32 kSwings = 5;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "hit=0,block=1,swings=2/2/2/2/1";

            bool m_shield = false;
            std::string m_swings;
        };

        /**
         * S2185 `paladin-extra-attack-same-swing`: a level 85 human paladin with Hand of Justice (15600) put on him by
         * call, a one-hander (2.6 s) and a shield in his hands, no seal, and the Camel three yards ahead (3,000,000
         * health), in one act: three white swings at the Camel, each forced to a plain hit (two armed, for the extra
         * one), the first with the chance roll of Hand of Justice armed to land and the second and third armed not to,
         * each counted as the packets his client was sent count it. The Hand's extra attack (15601) belongs to the
         * swing that earned it: it comes at once after it. The extra swing rolls the Hand too; its grant is refused
         * whatever the roll says (an extra attack is pending), so nothing is armed for it and what is left is dropped
         * before the next swing.
         *
         * `extraAttackSameSwing`: `swings=<n>/<n>/<n>`. OK at `swings=2/1/1`: the swing that earned the extra attack
         * and the extra one, then two swings alone. At the base (BUG) the extra attack waits for the next swing, which
         * cannot earn one of its own: `swings=1/2/1`. INVALID when the Hand did not hold on him.
         */
        class PaladinExtraAttackSameSwing : public PaladinSealScenario
        {
        public:
            PaladinExtraAttackSameSwing()
                : PaladinSealScenario("paladin-extra-attack-same-swing", 2185, "extraAttackSameSwing") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_shield ? "held" : "not both held"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return ReckoningPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    ClearForced();
                    return;
                }
                if (k != kActStep || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                SealsOff(*p);
                PutAura(p, kHand, p);
                reads["held"] = Holds(p, kHand);
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(camel->GetMaxHealth());

                std::vector<int64> swings;
                for (uint32 swing = 0; swing < kSwings; ++swing)
                {
                    size_t const from = m_rec.Packets().size();
                    DropForced();
                    DropForcedProcs();
                    Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    ForceProc(*p, kHand, swing == 0);
                    StrikeAt(*p, camel);
                    swings.push_back(SwingsSince(m_rec, from, *p));
                }
                DropForced();
                DropForcedProcs();
                m_swings = Slashed(swings);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kActStep, "held") != 1 || !m_shield)
                {
                    return "INVALID(Hand of Justice (" + U(kHand) + ") did not hold on him, or his shield did not)";
                }
                std::string const value = "swings=" + m_swings;
                bool const ok = value == kWanted;
                std::string const detail =
                    "the swing that earns an extra attack is followed by it at once; the swings after it swing alone";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHand = 15600;
            static constexpr uint32 kSwings = 3;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "swings=2/1/1";

            bool m_shield = false;
            std::string m_swings;
        };
    }

    void RegisterPaladinReckoningScenarios(Runner& r)
    {
        r.Register(new PaladinReckoning());
        r.Register(new PaladinExtraAttackSameSwing());
    }
}
