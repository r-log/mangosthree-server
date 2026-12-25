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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockFieryApocalypse.cpp
 * @brief Fiery Apocalypse's scenario: its amount at the warlock's eight points of mastery and the Fire damage it raises,
 * with and without the Mastery passive. Order 1382.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1382 `warlock-fiery-apocalypse-mastery`: Fiery Apocalypse (77220: a MOD_DAMAGE_PERCENT_DONE of fire, whose bonus
         * coefficient is 1.35 a point of mastery) on a level 85 Destruction warlock (Bane, which teaches it with Cataclysm) who
         * is taught his Mastery passive (86478: aura 318 MASTERY, 8 points) at the second step, as the Mastery scenarios teach
         * it (the stage teaches none: a mastery holds 0 points until it is learned). His Immolate (348) is cast at the Camel
         * six yards ahead before and after, and the first tick of each read (a tick has no roll: a direct hit's base does). His
         * mana is set to its maximum before each cast, which is the cast handler's (CastAsHandler); the Camel's Immolate is
         * taken off it before the second. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Fiery Apocalypse's amount and his mastery read, then Immolate, a cast of about 1.9 s and a first tick at
         *     about 5.2 s; the step lasts 6.0 s;
         *  2. at 6.3 s: the Camel's Immolate taken off and 86478 learned by call; the step lasts 1.0 s;
         *  3. at 7.3 s: Fiery Apocalypse's amount and his mastery read again, then Immolate; 6.0 s;
         *  4. at 13.3 s: the Camel's Immolate taken off; the step marks the end.
         *
         * `fiery`: `fiery=amount=<before>/<after>,mastery=<before>/<after hundredths of a point>,tick=<first>/<second>/<second
         * over first in whole percent>`. OK at `amount=0/10`, a mastery of 0 before and 800 hundredths after, and a second tick
         * 110.8 percent of the first within 2 points of its amount: with 8 points of mastery Fiery Apocalypse adds
         * 8 x 1.35 = 10.8 percent, shown as 10 and taken with its fraction in the damage, to all Fire damage the
         * warlock deals (the text), which multiplies the tick of the Fire spell beside Cataclysm's 25. Where the
         * fraction is cut the second tick is 110 percent of the first and the line reads BUG.
         */
        class WarlockFieryApocalypseMastery : public WarlockProofScenario
        {
        public:
            WarlockFieryApocalypseMastery() : WarlockProofScenario("warlock-fiery-apocalypse-mastery", 1382, "fiery") {}

        protected:
            std::vector<uint32> Spells() const override { return { kImmolate }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kImmolateMs), Wait(kLearnMs), Wait(kImmolateMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({ kImmolate }), Extra());
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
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
                if (k == 0 || k == 2)
                {
                    Aura const* aura = p->Auras().GetAura(kFieryApocalypse, EFFECT_INDEX_0);
                    reads["amount"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
                    reads["mastery"] = int64(p->GetFloatValue(PLAYER_MASTERY) * 100.0f + 0.5f);
                    m_rec.Note("his Fiery Apocalypse amount " + std::to_string(reads["amount"]) + ", his mastery " + std::to_string(reads["mastery"]) +
                               " hundredths of a point; his 86478: " + HolderOf(p, kMasteryPassive));
                    if (k == 2)
                    {
                        camel->Auras().RemoveAurasDueToSpell(kImmolate);
                    }
                    reads["cast"] = Cast(p, kImmolate, camel, k);
                    m_rec.Note("he casts Immolate at the Camel: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == 1)
                {
                    camel->Auras().RemoveAurasDueToSpell(kImmolate);
                    p->learnSpell(kMasteryPassive, false);
                    reads["learned"] = p->HasSpell(kMasteryPassive) ? 1 : 0;
                    m_rec.Note(std::string("he learns his Mastery passive (") + U(kMasteryPassive) + "): " + (reads["learned"] ? "known" : "unknown") + ", its aura on him: " +
                               HolderOf(p, kMasteryPassive));
                    return;
                }
                camel->Auras().RemoveAurasDueToSpell(kImmolate);
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, 0, "cast") == int64(kImmolate) && Kept(st, 2, "cast") == int64(kImmolate) && Kept(st, 1, "learned") == 1;
                std::vector<uint32> const first = TickAmounts(0, kImmolate);
                std::vector<uint32> const second = TickAmounts(2, kImmolate);
                bool const ticked = !first.empty() && !second.empty() && first.front() > 0;
                int64 const t0 = ticked ? int64(first.front()) : 0;
                int64 const t1 = ticked ? int64(second.front()) : 0;
                int64 const percent = ticked ? (t1 * 100 + t0 / 2) / t0 : 0;
                int64 const before = Kept(st, 0, "amount");
                int64 const after = Kept(st, 2, "amount");
                int64 const masteryBefore = Kept(st, 0, "mastery");
                int64 const masteryAfter = Kept(st, 2, "mastery");
                bool const ok = ran && ticked && before == masteryBefore * 135 / 10000 && after == kAmountAtEightPoints && masteryAfter == masteryBefore + 800 &&
                                Within(t1, t0 * (10000 + kHundredthsAtEightPoints) / 10000, 2);
                std::string const value = "fiery=amount=" + std::to_string(before) + "/" + std::to_string(after) + ",mastery=" + std::to_string(masteryBefore) + "/" +
                                          std::to_string(masteryAfter) + ",tick=" + std::to_string(t0) + "/" + std::to_string(t1) + "/" + std::to_string(percent);
                std::string const detail =
                    "Fiery Apocalypse (" + U(kFieryApocalypse) + ") holds 0 with no Mastery passive and shows 10 " +
                    "(8 points x 1.35 = 10.8) once he has " +
                    "learned it (" + U(kMasteryPassive) + "), and Immolate's tick (" + U(kImmolate) +
                    ") rises by 10.8 percent beside Cataclysm's 25";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMasteryPassive = 86478;    ///< the warlock's Mastery: aura 318 MASTERY, 8 points; the stage teaches none
            static constexpr int64 kAmountAtEightPoints = 10;   ///< the aura shows 8 x 1.35 = 10.8 as a whole percent
            static constexpr int64 kHundredthsAtEightPoints = 1080;     ///< the damage takes 10.8 percent, fraction too
            static constexpr uint32 kImmolateMs = 6000;         ///< a cast of about 1.9 s, the first tick at about 5.2 s
            static constexpr uint32 kLearnMs = 1000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 86478: 26 fields, fnv d7de8265
                    { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockFieryApocalypseScenarios(Runner& r)
    {
        r.Register(new WarlockFieryApocalypseMastery());
    }
}
