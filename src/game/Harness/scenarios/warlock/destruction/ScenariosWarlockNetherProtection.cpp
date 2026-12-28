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
 * @file ScenariosWarlockNetherProtection.cpp
 * @brief Nether Protection's scenario: the buffs of two schools standing together. Order 1387.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1387 `warlock-nether-protection-two-schools`: Nether Protection's buffs of two schools on one warlock at once. The
         * warlock has Nether Protection's second rank (30301) as 1367 has it. The claim is about stacking (all six buffs share
         * SpellIconID 1985), not about the proc rate (1367 proves the proc path for Frost), so the two buffs are cast by call
         * exactly as the talent's proc casts them (`NetherProtectionProc`: the buff at himself, triggered, with the talent's
         * amount, -30, as its first effect), with no roll. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Frost's buff (54372), then Fire's (54371), each cast at himself with -30 as its first amount; the
         *     step's read finds the holders of both;
         *  2. at 1.1 s: the step marks the end.
         *
         * `twoschools`: `twoschools=frost=<1 if the Frost buff stands>/<the Fire buff>,amounts=<the Frost buff's amount>/<the Fire
         * buff's>/<their whole duration in ms>`. OK at `twoschools=frost=1/1,amounts=-30/-30/12000`: the two buffs stand
         * together at the second rank's -30 each and 12,000 ms although they share one icon (the equal-icon rule of the
         * stacking, `SpellMgr.cpp`, the generic SpellIconID check, #942, must not take one school's buff when the other
         * lands). Deterministic: no proc roll. It reads BUG on this server and on master (the first box read:
         * `frost=0/1`): the generic equal-icon rule takes the Frost buff when the Fire one lands, the clash #942 names; the
         * line stands as that item's proof until the rule learns the pair.
         */
        class WarlockNetherProtectionTwoSchools : public WarlockHavocWardsScenario
        {
        public:
            WarlockNetherProtectionTwoSchools() : WarlockHavocWardsScenario("warlock-nether-protection-two-schools", 1387, "twoschools") {}

        protected:
            std::vector<uint32> Spells() const override { return { kNetherProtection }; }
            std::vector<uint32> PassiveTalents() const override { return { kNetherProtection }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsWith({ kNetherProtection, kProtectionFrost });
                for (SpellPrint const& print : Extra())
                {
                    bool held = false;
                    for (SpellPrint const& have : prints)
                    {
                        held = held || have.spell == print.spell;
                    }
                    if (!held)
                    {
                        prints.push_back(print);
                    }
                }
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                ObjectGuid const own = p->GetObjectGuid();
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kCastStep)
                    {
                        ReadHolder(reads, p, kProtectionFrost, own, "fr");
                        ReadHolder(reads, p, kProtectionFire, own, "fi");
                        m_rec.Note("after both casts: his Frost buff " + HolderOf(p, kProtectionFrost) + ", his Fire buff " + HolderOf(p, kProtectionFire));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kCastStep)
                {
                    int32 const amount = -int32(kProtectionPercent);
                    p->CastCustomSpell(p, kProtectionFrost, &amount, NULL, NULL, true);
                    p->CastCustomSpell(p, kProtectionFire, &amount, NULL, NULL, true);
                    m_rec.Note("he casts the Frost buff (" + U(kProtectionFrost) + ") and the Fire buff (" + U(kProtectionFire) + ") at himself, triggered, at -30 each");
                }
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
                int64 const frost = Kept(st, kCastStep, "fr.held");
                int64 const fire = Kept(st, kCastStep, "fi.held");
                int64 const frostAmount = Kept(st, kCastStep, "fr.amount");
                int64 const fireAmount = Kept(st, kCastStep, "fi.amount");
                int64 const whole = Kept(st, kCastStep, "fr.whole") == Kept(st, kCastStep, "fi.whole") ? Kept(st, kCastStep, "fr.whole") : -1;
                bool const ok = ran && frost == 1 && fire == 1 && frostAmount == -kProtectionPercent && fireAmount == -kProtectionPercent && whole == kProtectionMs;
                std::string const value = "twoschools=frost=" + std::to_string(frost) + "/" + std::to_string(fire) + ",amounts=" + std::to_string(frostAmount) + "/" +
                                          std::to_string(fireAmount) + "/" + std::to_string(whole);
                std::string const detail =
                    "the buffs of two schools of Nether Protection's second rank (" + U(kNetherProtection) + ", Frost " + U(kProtectionFrost) + " and Fire " + U(kProtectionFire) +
                    ", each cast at himself at -30 for 12000 ms) stand together although they share one icon";
                return ok ? value + "(OK: " + detail + ")" : "BUG(" + value + "; " + detail + ")";
            }

        private:
            static constexpr uint32 kProtectionFire = 54371;    ///< Nether Protection's buff of the Fire school: -15 at its own, 12,000 ms
            static constexpr uint32 kCastMs = 800;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kCastStep = 0;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 54371: 26 fields, fnv 840e0ff8
                    { 54371, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 997 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockNetherProtectionScenarios(Runner& r)
    {
        r.Register(new WarlockNetherProtectionTwoSchools());
    }
}
