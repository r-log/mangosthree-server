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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightDeathsAdvance.cpp
 * @brief The scenario of Death's Advance, the speed floor that lasts only while both Unholy rune places are spent
 * (2352).
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& DeathsAdvancePrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 96269: 26 fields, fnv 055d5244
{ 96269, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 96268 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96270: 26 fields, fnv 18e6cc9a
{ 96270, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 96268 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96268: 49 fields, fnv 4d58f334
{ 96268, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 305 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2352 `deathknight-deaths-advance`: a level 85 human death knight with no talents, a two-hander and Death's
         * Advance's second rank (96270) put on him. The runes are set by hand, then one Plague Strike (45462, forced
         * hit) takes a ready Unholy place; 96268 is taken off before each strike. Five steps:
         *  - `one`: the other Unholy place is still ready;
         *  - `turned`: the other was spent, both places turned into death runes; the strike pays with one (and turns
         *    that place back), and the floor still starts;
         *  - `both`: the other was spent;
         *  - `kept`: 5 s after `both`, no strike since;
         *  - `ends`: 1.5 s after one place is made ready.
         *
         * Each of those fields says whether he holds 96268; `casts` counts the times the strike of `both` put it on.
         * OK at `one=no,both=yes,turned=yes,kept=yes,ends=no,casts=1`; at the base (BUG)
         * `one=yes,both=yes,turned=yes,kept=no,ends=no,casts=37` (the floor's own cast asks for it again, to the
         * cast chain's limit of 20: 19 times after the strike's cast end and 18 after that of the disease it casts).
         */
        class DeathKnightDeathsAdvance : public DeathKnightProofScenario
        {
        public:
            DeathKnightDeathsAdvance()
                : DeathKnightProofScenario("deathknight-deaths-advance", 2352, "deathknightDeathsAdvance") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return DeathsAdvancePrints(); }
            std::vector<uint32> KitSpells() const override { return { kPlagueStrike }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStrikeMs, kReadMs), WaitRead(kStrikeMs, kReadMs),
                         WaitRead(kKeptEveryMs, kReadMs), WaitRead(kStrikeMs, kReadMs),
                         WaitRead(kEndsEveryMs, kEndsReadMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["floor"] = Holds(p, kFloor);
                    m_rec.Note("step " + U(k) + ": runes " + RuneText(ReadRunes(*p)) + ", 96268 " +
                               Word(reads["floor"] == 1));
                    return;
                }
                if (k == kOne)
                {
                    m_armed = GiveTwoHander(*p) != NULL;
                    PutAura(p, kTalent);
                }
                if (k == kKept)
                {
                    return;
                }
                if (k == kEnds)
                {
                    SetRune(*p, kSecondPlace, RUNE_UNHOLY, 0);
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kFloor);
                ReadyCast(*p, kPlagueStrike);
                if (k == kTurned)
                {
                    SetRune(*p, kFirstPlace, RUNE_DEATH, 0);
                    SetRune(*p, kSecondPlace, RUNE_DEATH, kLongMs);
                }
                else if (k == kBoth)
                {
                    SetRune(*p, kSecondPlace, RUNE_UNHOLY, kLongMs);
                }
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p->CastSpell(camel, kPlagueStrike, false);
                reads["went"] = CastsSince(m_rec, from, *p, kPlagueStrike);
                reads["took"] = ReadRunes(*p).left[kFirstPlace] ? 1 : 0;
                reads["casts"] = AurasSince(m_rec, from, kFloor);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (!m_armed)
                {
                    return "INVALID(no two-hander)";
                }
                for (uint32 k : { kOne, kTurned, kBoth })
                {
                    if (Kept(st, k, "went") != 1 || Kept(st, k, "took") != 1)
                    {
                        return "INVALID(the strike of step " + U(k) + " did not take the first Unholy place)";
                    }
                }
                std::string const value =
                    std::string("one=") + Floor(st, kOne) + ",both=" + Floor(st, kBoth) +
                    ",turned=" + Floor(st, kTurned) + ",kept=" + Floor(st, kKept) + ",ends=" + Floor(st, kEnds) +
                    ",casts=" + std::to_string(Kept(st, kBoth, "casts"));
                bool const ok = value == "one=no,both=yes,turned=yes,kept=yes,ends=no,casts=1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the floor holds only while both Unholy rune places are on cooldown, put on once)";
            }

        private:
            static char const* Floor(St const& st, uint32 k) { return Word(Kept(st, k, "floor") == 1); }

            static constexpr uint32 kTalent = 96270;
            static constexpr uint32 kFloor = 96268;
            static constexpr uint32 kPlagueStrike = 45462;
            static constexpr uint8 kFirstPlace = 2;
            static constexpr uint8 kSecondPlace = 3;
            static constexpr uint32 kLongMs = 60000;
            static constexpr uint32 kStrikeMs = 2500;
            static constexpr uint32 kReadMs = 500;
            static constexpr uint32 kKeptEveryMs = 4500;    ///< 4.5 s and the next step's 0.5 s: 5 s after `both`
            static constexpr uint32 kEndsEveryMs = 2500;
            static constexpr uint32 kEndsReadMs = 1500;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kOne = 0;
            static constexpr uint32 kTurned = 1;
            static constexpr uint32 kBoth = 2;
            static constexpr uint32 kKept = 3;
            static constexpr uint32 kEnds = 4;

            bool m_armed = false;       ///< the two-hander held
        };
    }

    void RegisterDeathKnightDeathsAdvanceScenarios(Runner& r)
    {
        r.Register(new DeathKnightDeathsAdvance());
    }
}
