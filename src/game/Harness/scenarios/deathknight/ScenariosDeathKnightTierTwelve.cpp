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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightTierTwelve.cpp
 * @brief The tier 12 bonuses: two pieces 98970 (2305) and four pieces 98996 (2306).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenarios stage (Spell.dbc).
        constexpr uint32 kTwoPieces = 98970;
        constexpr uint32 kSmolderingRune = 98971;
        constexpr uint32 kFourPieces = 98996;
        constexpr uint32 kFlamingTorment = 99000;
        constexpr uint32 kHornOfWinter = 57330;
        constexpr uint32 kObliterate = 49020;
        constexpr uint32 kObliterateOffHand = 66198;
        constexpr uint32 kThreatOfThassarian = 66192;

        // --- 2305 --------------------------------------------------------------------------------------------------

        /**
         * S2305 `deathknight-tier-twelve-two`: the set bonus 98970 put on him by a triggered cast, then Horn of Winter
         * 57330. `aura` is the whole time in seconds of Smoldering Rune 98971 (0: not held); `ticks` the runic power of
         * two of its ticks, made by call from an empty bar, in tenths. `swap` is the time in seconds Smoldering Rune
         * has left after 98970 is taken off and put back at once, as a swap of set pieces does; `kept` whether he holds
         * it at the read, after 98970 was taken off for good.
         */
        class DeathKnightTierTwelveTwo : public DeathKnightProofScenario
        {
        public:
            DeathKnightTierTwelveTwo()
                : DeathKnightProofScenario("deathknight-tier-twelve-two", 2305, "tierTwelveTwo") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHornOfWinter }; }

            std::vector<Step> Steps() const override { return { WaitRead(kEveryMs, kReadMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 98970: 26 fields, fnv 8d7d29cb
{ 98970, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.EffectTriggerSpell", 98971 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98971: 26 fields, fnv 0689ef0f
{ 98971, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 5000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99055: 26 fields, fnv f93bc3b3
{ 99055, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57330: 72 fields, fnv b634bb0d
{ 57330, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 86 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 11 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 86 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectRadiusIndex_0", 11 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 45 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 11 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    m_kept = Word(p->Auras().HasAura(kSmolderingRune));
                    return;
                }

                p->CastSpell(p, kTwoPieces, true);
                m_holds = p->Auras().HasAura(kTwoPieces);
                ReadyAgain(*p, kHornOfWinter);
                size_t const from = m_rec.Packets().size();
                p->CastSpell(p, kHornOfWinter, false);
                m_cast = CastsSince(m_rec, from, *p, kHornOfWinter) != 0;

                SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kSmolderingRune);
                m_seconds = holder ? holder->GetAuraMaxDuration() / 1000 : 0;
                m_ticks = { Tick(*p), Tick(*p) };

                p->Auras().RemoveAurasDueToSpell(kTwoPieces);
                p->CastSpell(p, kTwoPieces, true);
                SpellAuraHolder* swapped = p->Auras().GetSpellAuraHolder(kSmolderingRune);
                m_swap = swapped ? swapped->GetAuraDuration() / 1000 : 0;
                p->Auras().RemoveAurasDueToSpell(kTwoPieces);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_holds || !m_cast)
                {
                    return "INVALID(the set bonus did not hold or Horn of Winter was refused)";
                }
                std::string const value = "aura=" + std::to_string(m_seconds) + ",ticks=" + Slashed(m_ticks) +
                                          ",swap=" + std::to_string(m_swap) + ",kept=" + m_kept;
                return value + (value == "aura=120,ticks=30/30,swap=120,kept=no" ? "(OK: " : "(BUG: ") +
                       "Horn of Winter starts Smoldering Rune, whose ticks give 3 runic power and which goes with the "
                       "set)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;
            static constexpr uint32 kReadMs = 500;      ///< past his next update
            static constexpr uint32 kPeriodMs = 5000;

            /// His bar emptied, then one tick of Smoldering Rune by call; the runic power it left, 0 without the aura.
            static int64 Tick(Player& p)
            {
                SetRunicPower(p, 0);
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kSmolderingRune);
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (aura)
                {
                    aura->UpdateAura(kPeriodMs);
                }
                return RunicPower(p);
            }

            std::vector<int64> m_ticks;
            std::string m_kept;
            int32 m_seconds = 0;
            int32 m_swap = 0;
            bool m_holds = false;
            bool m_cast = false;
        };

        // --- 2306 --------------------------------------------------------------------------------------------------

        /**
         * S2306 `deathknight-tier-twelve-four`: a one-hander in each hand, Threat of Thassarian 66192 and the set bonus
         * 98996 put on him by a triggered cast. One Obliterate whose critical rolls fail, then one whose critical rolls
         * succeed. `share` is the Fire damage of Flaming Torment 99000 in hundredths of a percent of the hit that made
         * it: the first Obliterate, its off hand 66198, the critical Obliterate; a share within one point of damage of
         * the 6 percent reads 600. `crit` says whether any Fire line was critical.
         */
        class DeathKnightTierTwelveFour : public DeathKnightProofScenario
        {
        public:
            DeathKnightTierTwelveFour()
                : DeathKnightProofScenario("deathknight-tier-twelve-four", 2306, "tierTwelveFour") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kObliterate, kThreatOfThassarian }; }

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 98996: 26 fields, fnv 2139e292
{ 98996, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99000: 26 fields, fnv 3284c579
{ 99000, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 66198: 72 fields, fnv 051c2b31
{ 66198, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 124 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 66192: 49 fields, fnv 080b3ed2
{ 66192, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_armed = GiveDualWield(*p);
                p->CastSpell(p, kFourPieces, true);
                m_holds = p->Auras().HasAura(kFourPieces) && p->Auras().HasAura(kThreatOfThassarian);
                Shares const plain = Strike(*p, *camel, Combat::ForcedOutcome::Hit);
                Shares const critical = Strike(*p, *camel, Combat::ForcedOutcome::Crit);
                m_share = { plain.main, plain.off, critical.main };
                m_critical = critical.mainCrit;
                m_fireCrit = plain.fireCrit || critical.fireCrit;
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds || !m_critical)
                {
                    return "INVALID(the weapons, the auras or the forced critical strike did not hold)";
                }
                std::string const value = "share=" + Slashed(m_share) + ",crit=" + Word(m_fireCrit);
                return value + (value == "share=600/600/600,crit=no" ? "(OK: " : "(BUG: ") +
                       "6 percent of each landed hand's damage again as Fire that is never critical)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;
            static constexpr int64 kPercent = 6;        ///< 98996, effect 0

            struct Shares
            {
                int64 main = 0;
                int64 off = 0;
                bool mainCrit = false;
                bool fireCrit = false;
            };

            /// One Obliterate that hits with both hands, every critical roll `crit`; the Fire that follows each hand's
            /// damage line, as a share of it.
            Shares Strike(Player& p, Creature& camel, Combat::ForcedOutcome crit)
            {
                ReadyCast(p, kObliterate);
                camel.SetHealth(camel.GetMaxHealth());
                ArmBothHands(p, Combat::ForcedOutcome::Hit, crit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kObliterate, false);
                // the off hand leaves rolls armed (it asks for no block): nothing later may take them
                DropForced();

                Shares shares;
                HitLine hit = { 0, 0, false, 0 };
                for (HitLine const& line :
                     HitLinesSince(m_rec, from, { kObliterate, kObliterateOffHand, kFlamingTorment }))
                {
                    if (line.spell != kFlamingTorment)
                    {
                        hit = line;
                        shares.mainCrit = shares.mainCrit || (line.spell == kObliterate && line.crit);
                        continue;
                    }
                    shares.fireCrit = shares.fireCrit || line.crit;
                    if (hit.amount <= 0)
                    {
                        continue;
                    }
                    int64 const off = line.amount - hit.amount * kPercent / 100;
                    int64 const share = off >= -1 && off <= 1 ? kPercent * 100 : line.amount * 10000 / hit.amount;
                    (hit.spell == kObliterate ? shares.main : shares.off) += share;
                }
                return shares;
            }

            std::vector<int64> m_share;
            bool m_armed = false;
            bool m_holds = false;
            bool m_critical = false;
            bool m_fireCrit = false;
        };
    }

    void RegisterDeathKnightTierTwelveScenarios(Runner& r)
    {
        r.Register(new DeathKnightTierTwelveTwo());
        r.Register(new DeathKnightTierTwelveFour());
    }
}
