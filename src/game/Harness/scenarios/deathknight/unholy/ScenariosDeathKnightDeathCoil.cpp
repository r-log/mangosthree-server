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
 * @file ScenariosDeathKnightDeathCoil.cpp
 * @brief The scenario of Death Coil's heal (2268): its size against the damage, and the T8 relic's bonus to the damage.
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& DeathCoilPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 47541: 26 fields, fnv 00dd029a
{ 47541, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47632: 26 fields, fnv 111117a2
{ 47632, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47633: 26 fields, fnv fc72450d
{ 47633, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 900 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 64962: 72 fields, fnv 182a64a0
{ 64962, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 205 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 17179869184 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 113 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S2268 `deathknight-death-coil-heal`: a level 85 human death knight with no presence, his attack power set to
         * 0 before each cast, a friend of his made undead (the form 25 "Undead") and a Camel three yards ahead. Every
         * roll is forced: no miss, no resist, no crit. Three Death Coils (47541):
         *  - (a) at the friend, at 10000 of 100000 health: the health he gains;
         *  - (b) at the Camel: the health it loses;
         *  - (c) the same with the T8 relic (64962) on the knight.
         *
         * `ratio`: a over b in tenths, `relic`: c less b. OK at `ratio=35,relic=380`, the client's heal text against
         * its damage. At the base (BUG) the heal is 1.5 times the damage: `ratio=15,relic=380`.
         */
        class DeathKnightDeathCoilHeal : public DeathKnightProofScenario
        {
        public:
            DeathKnightDeathCoilHeal()
                : DeathKnightProofScenario("deathknight-death-coil-heal", 2268, "deathknightDeathCoilHeal") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return DeathCoilPrints(); }
            std::vector<uint32> KitSpells() const override { return { kDeathCoil }; }
            bool Heals() const override { return true; }

            /// Read late enough for the missile (47633, or 47632 at the Camel) to have landed.
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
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
                    if (k == 0 && m_friend)
                    {
                        reads["amount"] = int64(m_friend->GetHealth()) - reads["before"];
                        m_rec.Note("Death Coil gives the undead friend " + std::to_string(reads["amount"]));
                    }
                    else if (k > 0)
                    {
                        reads["amount"] = reads["before"] - int64(camel->GetHealth());
                        m_rec.Note("Death Coil " + U(k) + " takes " + std::to_string(reads["amount"]));
                    }
                    return;
                }
                if (k == 0)
                {
                    m_friend = FriendCaster(CLASS_WARRIOR);
                    if (!m_friend)
                    {
                        return;
                    }
                    m_friend->SetShapeshiftForm(ShapeshiftForm(kUndeadForm));
                }
                if (k == 2)
                {
                    PutAura(p, kRelic, p);
                    reads["relic"] = Holds(p, kRelic);
                }
                Unit* target = camel;
                if (k == 0)
                {
                    target = m_friend;
                    reads["undead"] = m_friend->GetCreatureType() == CREATURE_TYPE_UNDEAD ? 1 : 0;
                    StageMaxHealth(*m_friend, kMaxHealth);
                    m_friend->SetHealth(kFriendHealth);
                    HoldInCombat(*m_friend, *camel);
                }
                else
                {
                    camel->SetHealth(camel->GetMaxHealth());
                }
                reads["before"] = int64(target->GetHealth());
                ReadyCast(*p, kDeathCoil);
                SetRunicPower(*p, kPower);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, 0);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_NEG, 0);
                DropForced();
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                size_t const from = m_rec.Packets().size();
                p->CastSpell(target, kDeathCoil, false);
                reads["went"] = CastsSince(m_rec, from, *p, kDeathCoil);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, 0, "undead") != 1 || Kept(st, 2, "relic") != 1)
                {
                    return "INVALID(the friend was not undead or the relic did not hold)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "went") != 1)
                    {
                        return "INVALID(Death Coil of step " + U(k) + " did not go off)";
                    }
                }
                int64 const heal = Kept(st, 0, "amount");
                int64 const damage = Kept(st, 1, "amount");
                if (damage <= 0)
                {
                    return "INVALID(Death Coil took nothing from the Camel)";
                }
                std::string const value = "ratio=" + std::to_string((heal * 10 + damage / 2) / damage) +
                                          ",relic=" + std::to_string(Kept(st, 2, "amount") - damage);
                bool const ok = value == "ratio=35,relic=380";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the heal is 3.5 times the damage with no attack power, and the relic adds 380 to the damage)";
            }

        private:
            static constexpr uint32 kDeathCoil = 47541;
            static constexpr uint32 kRelic = 64962;
            static constexpr uint32 kUndeadForm = 25;
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kFriendHealth = 10000;
            static constexpr uint32 kPower = 1000;
            static constexpr uint32 kActMs = 2500;
            static constexpr uint32 kReadAtMs = 1000;
            static constexpr size_t kSteps = 3;

            Player* m_friend = NULL;
        };
    }

    void RegisterDeathKnightDeathCoilScenarios(Runner& r)
    {
        r.Register(new DeathKnightDeathCoilHeal());
    }
}
