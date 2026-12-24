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

#include "Harness/scenarios/paladin/protection/ShieldStrikePrints.h"

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinShieldOfTheRighteous.cpp
 * @brief The scenarios of Shield of the Righteous (53600): its damage for the Holy Power it spends (2170) and the
 * free cast Divine Purpose makes of it (2173).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// `part` over `whole` in hundredths as a decimal with two places (`3.00`); `-` for a whole of 0.
        std::string RatioText(int64 part, int64 whole)
        {
            if (whole <= 0)
            {
                return "-";
            }
            int64 const hundredths = (part * 100 + whole / 2) / whole;
            char text[32];
            std::snprintf(text, sizeof(text), "%lld.%02lld", static_cast<long long>(hundredths / 100),
                          static_cast<long long>(hundredths % 100));
            return text;
        }

        /**
         * What the two scenarios share: a level 85 human paladin on the Protection path (ProtPath: Shield of the
         * Righteous is a talent of it) with a one-hander and a shield, a Camel three yards ahead whose armor is taken
         * off in each act, and one cast of Shield of the Righteous at it for each Holy Power staged, made as the cast
         * handler makes it with every roll a plain hit (a hit, no block, no crit).
         */
        class ShieldOfTheRighteousBase : public PaladinSealScenario
        {
        public:
            ShieldOfTheRighteousBase(char const* name, int order, char const* ownCategory)
                : PaladinSealScenario(name, order, ownCategory) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(ProtPath()); }

            void AfterStage(Player& p) override
            {
                m_hands = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<SpellPrint> Prints() const override { return ShieldStrikePrints(); }

            /// One cast of Shield of the Righteous at `camel` with `holyPower` staged (and Divine Purpose put on him
            /// first when `purpose`), the reads of step k kept: the power before and after, the attack power, whether
            /// the spellbook took the cast and whether Divine Purpose stands after it.
            void Strike(St& st, uint32 k, Player& p, Creature& camel, uint32 holyPower, bool purpose)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                camel.SetHealth(camel.GetMaxHealth());
                NoArmor(camel);
                HoldInCombat(p, camel);
                ReadyCast(p, kShieldOfTheRighteous);
                p.Auras().RemoveAurasDueToSpell(kDivinePurpose);
                if (purpose)
                {
                    PutAura(&p, kDivinePurpose, &p);
                }
                reads["before"] = int64(SetHolyPower(p, holyPower));
                reads["ap"] = int64(p.GetTotalAttackPowerValue(BASE_ATTACK));
                ForceCleanHit(p);
                reads["cast"] = int64(CastAsHandler(&p, kShieldOfTheRighteous, &camel, uint8(k + 1)));
                DropForced();
                p.Combat().AttackStop();
                reads["after"] = int64(HolyPower(p));
                reads["purpose"] = Holds(&p, kDivinePurpose);
                p.Auras().RemoveAurasDueToSpell(kDivinePurpose);
                m_rec.Note("step " + U(k + 1) + ": Holy Power " + U(uint32(reads["before"])) + " before and " +
                           U(uint32(reads["after"])) + " after, attack power " + U(uint32(reads["ap"])) +
                           ", the cast " + (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            /// The damage of the one plain hit step k's cast dealt; -1 when the step's log is not one plain hit.
            int64 PlainHit(uint32 k) const
            {
                std::vector<HitLog> const logs = HitLogs(k, kShieldOfTheRighteous);
                if (logs.size() != 1 || logs[0].crit || logs[0].absorb || logs[0].resist)
                {
                    return -1;
                }
                return int64(logs[0].damage);
            }

            static constexpr uint32 kShieldOfTheRighteous = 53600;
            static constexpr uint32 kDivinePurpose = 90174;
            static constexpr uint32 kStepMs = 2500;

            bool m_hands = false;
        };

        /**
         * S2170 `paladin-shield-of-the-righteous-power`: the Protection paladin of the base, Shield of the Righteous
         * cast at the Camel at 1, 2 and 3 Holy Power (steps 0 to 2, each acting at its start, 2.5 s apart; step 3 is
         * the read of the last): each damage log is one plain hit. The spell's text gives its damage as `$m1-1` for
         * 1 Holy Power, `$m1*3-3` for 2 and `$m1*6-6` for 3, the attack-power share of the hit riding on the same
         * factor.
         *
         * `shieldOfTheRighteousPower`: `dmg=<first>/<second>/<third>,left=<Holy Power after each>`, each damage the
         * ratio over the first cast's in hundredths (RatioText rounds it to the hundredth, and the line is compared
         * as text). OK at `dmg=1.00/3.00/6.00,left=0/0/0`; at the old master every cast deals the damage of 1
         * (BUG: `dmg=1.00/1.00/1.00,left=0/0/0`). INVALID when the
         * spellbook refuses a cast, a log is not one plain hit, the first hit is 0 or his attack power is 0 (the
         * attack-power share would not be tested).
         */
        class PaladinShieldOfTheRighteousPower : public ShieldOfTheRighteousBase
        {
        public:
            PaladinShieldOfTheRighteousPower()
                : ShieldOfTheRighteousBase("paladin-shield-of-the-righteous-power", 2170, "shieldOfTheRighteousPower")
            {
            }

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || k == kLastStep)
                {
                    return;
                }
                Strike(st, k, *p, *camel, k + 1, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands)
                {
                    return "INVALID(his one-hander and shield did not hold; the gear notes name what he holds)";
                }
                int64 dealt[kCasts];
                for (uint32 k = 0; k < kCasts; ++k)
                {
                    if (Kept(st, k, "cast") == 0)
                    {
                        return "INVALID(the spellbook refused a cast at step " + U(k + 1) + ")";
                    }
                    dealt[k] = PlainHit(k);
                    if (dealt[k] < 0)
                    {
                        return "INVALID(the cast of step " + U(k + 1) + " is not one plain hit)";
                    }
                    if (Kept(st, k, "ap") <= 0)
                    {
                        return "INVALID(his attack power is 0 at step " + U(k + 1) + ")";
                    }
                }
                if (dealt[0] == 0)
                {
                    return "INVALID(the first hit is 0: the attack-power share would not be tested)";
                }

                std::string const value = "dmg=" + RatioText(dealt[0], dealt[0]) + "/" +
                                          RatioText(dealt[1], dealt[0]) + "/" + RatioText(dealt[2], dealt[0]) +
                                          ",left=" + std::to_string(Kept(st, 0, "after")) + "/" +
                                          std::to_string(Kept(st, 1, "after")) + "/" +
                                          std::to_string(Kept(st, 2, "after"));
                bool const ok = value == "dmg=1.00/3.00/6.00,left=0/0/0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Shield of the Righteous deals its damage once for 1 Holy Power spent, three times for 2 and "
                       "six times for 3, the attack-power share included, and spends all of it (the hits " +
                       std::to_string(dealt[0]) + ", " + std::to_string(dealt[1]) + " and " +
                       std::to_string(dealt[2]) + " at attack power " + std::to_string(Kept(st, 0, "ap")) + ")";
            }

        private:
            static constexpr uint32 kCasts = 3;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kLastStep = 3;
        };

        /**
         * S2173 `paladin-shield-of-the-righteous-free-cast`: the base's paladin, Shield of the Righteous at the Camel
         * at 1 Holy Power (step 0, the reference), then Divine Purpose (90174) put on him by call at 1 Holy Power and
         * the cast again (step 1; step 2 is the read). Divine Purpose's mask leaves Shield of the Righteous out, so the
         * cast still needs its one charge; the aura counts it as 3 Holy Power spent and takes none, and the cast uses
         * the buff up.
         *
         * `shieldOfTheRighteousFreeCast`: `cast=<ok or refused>,dmg=<the free cast's damage over the reference's>,
         * left=<Holy Power after>,purpose=<gone or stays>`. OK at `cast=ok,dmg=6.00,left=1,purpose=gone`; at the old
         * master the damage is the reference's and the buff stays (BUG: `cast=ok,dmg=1.00,left=1,purpose=stays`).
         * With Divine Purpose the cost is taken as a count of 3 and none is spent, so `left` is the 1 staged on both.
         * INVALID when the reference cast is
         * refused or is not one plain hit, its hit is 0 or the free cast is not one plain hit.
         */
        class PaladinShieldOfTheRighteousFreeCast : public ShieldOfTheRighteousBase
        {
        public:
            PaladinShieldOfTheRighteousFreeCast()
                : ShieldOfTheRighteousBase("paladin-shield-of-the-righteous-free-cast", 2173,
                                           "shieldOfTheRighteousFreeCast")
            {
            }

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || k == kLastStep)
                {
                    return;
                }
                Strike(st, k, *p, *camel, 1, k == kFreeStep);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands)
                {
                    return "INVALID(his one-hander and shield did not hold; the gear notes name what he holds)";
                }
                if (Kept(st, kReferenceStep, "cast") == 0)
                {
                    return "INVALID(the spellbook refused the reference cast)";
                }
                int64 const reference = PlainHit(kReferenceStep);
                if (reference <= 0)
                {
                    return "INVALID(the reference cast is not one plain hit, or it is 0)";
                }
                bool const taken = Kept(st, kFreeStep, "cast") != 0;
                int64 const freeHit = taken ? PlainHit(kFreeStep) : -1;
                if (taken && freeHit < 0)
                {
                    return "INVALID(the free cast is not one plain hit)";
                }

                std::string const value = std::string("cast=") + (taken ? "ok" : "refused") + ",dmg=" +
                                          (taken ? RatioText(freeHit, reference) : std::string("-")) + ",left=" +
                                          std::to_string(Kept(st, kFreeStep, "after")) + ",purpose=" +
                                          (Kept(st, kFreeStep, "purpose") == 1 ? "stays" : "gone");
                bool const ok = value == "cast=ok,dmg=6.00,left=1,purpose=gone";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Shield of the Righteous under Divine Purpose counts 3 Holy Power, takes none of the 1 "
                       "staged, deals six times its damage and uses the buff up (the reference hit " +
                       std::to_string(reference) + ")";
            }

        private:
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kReferenceStep = 0;
            static constexpr uint32 kFreeStep = 1;
            static constexpr uint32 kLastStep = 2;
        };
    }

    void RegisterPaladinShieldOfTheRighteousScenarios(Runner& r)
    {
        r.Register(new PaladinShieldOfTheRighteousPower());
        r.Register(new PaladinShieldOfTheRighteousFreeCast());
    }
}
