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

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightTierEight.cpp
 * @brief The scenario of the tier 8 four pieces bonus on the strikes that count his diseases (2298).
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& TierEightPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 66215: 72 fields, fnv 1a888652
{ 66215, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 130 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 66198: 72 fields, fnv 051c2b31
{ 66198, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 124 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55050: 72 fields, fnv 700d6d62
{ 55050, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1061158912 }, { "eff0.EffectChainTargets", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 175 }, { "eff1.EffectChainAmplitude", 1061158912 }, { "eff1.EffectChainTargets", 3 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55090: 72 fields, fnv e49e10dc
{ 55090, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 340 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 18 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 70890: 26 fields, fnv 35fff313
{ 70890, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50463: 49 fields, fnv 5edfbcc1
{ 50463, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 58 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 64736: 26 fields, fnv a2d1c9fe
{ 64736, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17179869184 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The bonus part `raised` in percent of `plain`, rounded; a value one point from 100 or 120 reads as that
        /// number.
        int64 TierEightPercent(int64 raised, int64 plain)
        {
            if (plain <= 0 || raised <= 0)
            {
                return -1;
            }
            int64 const percent = (raised * 100 + plain / 2) / plain;
            for (int64 expected : { int64(100), int64(120) })
            {
                if (std::llabs(percent - expected) <= 1)
                {
                    return expected;
                }
            }
            return percent;
        }

        /**
         * S2298 `deathknight-tier-eight-diseases`: two one-handers. Blood Strike, Heart Strike, Obliterate, Scourge
         * Strike, then by call Blood-Caked Strike and the off hands of Blood Strike and Obliterate, normal hits forced:
         * at a clean Camel, then with his two diseases on it without and with the set bonus 64736.
         *
         * `bonus`: what the diseases add with the set in percent of what they add without it, in that order; for
         * Scourge Strike the Shadow part (70890). OK at `bonus=120/120/120/120/100/120/120`; at the base (BUG) all 100.
         */
        class DeathKnightTierEightDiseases : public DeathKnightProofScenario
        {
        public:
            DeathKnightTierEightDiseases()
                : DeathKnightProofScenario("deathknight-tier-eight-diseases", 2298, "deathknightTierEight") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return TierEightPrints(); }
            std::vector<uint32> KitSpells() const override
            {
                return { kBloodStrike, kHeartStrike, kObliterate, kScourgeStrike };
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 1)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["armed"] = GiveDualWield(*p) ? 1 : 0;
                HoldWeaponDamage(*p, BASE_ATTACK);
                HoldWeaponDamage(*p, OFF_ATTACK);
                uint32 const strikes[kStrikes] = { kBloodStrike, kHeartStrike, kObliterate, kScourgeStrike,
                                                   kBloodCakedStrike, kBloodStrikeOffHand, kObliterateOffHand };
                int64 clean[kStrikes] = {};
                camel->Auras().RemoveAurasDueToSpell(55078);
                camel->Auras().RemoveAurasDueToSpell(55095);
                p->Auras().RemoveAurasDueToSpell(kSetBonus);
                for (uint32 i = 0; i < kStrikes; ++i)
                {
                    // Scourge Strike's Shadow part is all bonus
                    clean[i] = strikes[i] == kScourgeStrike ? 0 : Strike(*p, *camel, strikes[i]);
                }
                reads["put"] = PutDiseases(*p, *camel);
                int64 plain[kStrikes] = {};
                for (uint32 i = 0; i < kStrikes; ++i)
                {
                    plain[i] = Strike(*p, *camel, strikes[i]);
                }
                p->CastSpell(p, kSetBonus, true);
                reads["held"] = Holds(p, kSetBonus);
                for (uint32 i = 0; i < kStrikes; ++i)
                {
                    int64 const raised = Strike(*p, *camel, strikes[i]);
                    reads["bonus" + std::to_string(i)] = TierEightPercent(raised - clean[i], plain[i] - clean[i]);
                }
                p->Auras().RemoveAurasDueToSpell(kSetBonus);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "armed") != 1 || Kept(st, 0, "put") != 2 || Kept(st, 0, "held") != 1)
                {
                    return "INVALID(the weapon, the diseases or the set bonus did not hold)";
                }
                std::vector<int64> bonus;
                for (uint32 i = 0; i < kStrikes; ++i)
                {
                    bonus.push_back(Kept(st, 0, ("bonus" + std::to_string(i)).c_str()));
                    if (bonus.back() < 0)
                    {
                        return "INVALID(a strike made no damage line or its diseases added nothing)";
                    }
                }
                std::string const value = "bonus=" + Slashed(bonus);
                return value + (value == "bonus=120/120/120/120/100/120/120" ? "(OK: " : "(BUG: ") +
                       "the set raises each disease's share by a fifth, not Blood-Caked Strike's)";
            }

        private:
            static constexpr uint32 kBloodStrike = 45902;
            static constexpr uint32 kHeartStrike = 55050;
            static constexpr uint32 kObliterate = 49020;
            static constexpr uint32 kScourgeStrike = 55090;
            static constexpr uint32 kScourgeStrikeShadow = 70890;
            static constexpr uint32 kBloodCakedStrike = 50463;
            static constexpr uint32 kSetBonus = 64736;
            static constexpr uint32 kBloodStrikeOffHand = 66215;
            static constexpr uint32 kObliterateOffHand = 66198;
            static constexpr uint32 kStrikes = 7;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 1500;

            /// One strike at the Camel; the damage of its line, of the Shadow part for Scourge Strike; -1 when there is
            /// not exactly one.
            int64 Strike(Player& p, Creature& camel, uint32 spell)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                ReadyCast(p, spell);
                DropForced();
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
                size_t const from = m_rec.Packets().size();
                bool const byCall = spell == kBloodCakedStrike || spell == kBloodStrikeOffHand ||
                                    spell == kObliterateOffHand;
                p.CastSpell(&camel, spell, byCall);
                DropForced();
                uint32 const line = spell == kScourgeStrike ? kScourgeStrikeShadow : spell;
                std::vector<HitLine> const hits = HitLinesSince(m_rec, from, { line });
                int64 const amount = hits.size() == 1 ? hits.front().amount : -1;
                m_rec.Note("strike " + std::to_string(spell) + " line " + std::to_string(line) + ": " +
                           std::to_string(amount));
                return amount;
            }
        };
    }

    void RegisterDeathKnightTierEightScenarios(Runner& r)
    {
        r.Register(new DeathKnightTierEightDiseases());
    }
}
