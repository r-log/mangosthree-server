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
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightLichbane.cpp
 * @brief Rune of Lichbane against the undead (2355).
 */

namespace Harness
{
    namespace
    {
        // --- 2355 --------------------------------------------------------------------------------------------------

        /**
         * S2355 `deathknight-lichbane`: a two-hander with Rune of Lichbane (enchant 3366), its weapon damage held to
         * one value, one white swing at the Camel and one at an undead creature of his level (Restless Infantry 46823),
         * each swing and the rune's hit 56903 forced to land without a crit or a resist. The rune's hit comes with
         * every landed swing (the enchant's own chance is 100 percent).
         *
         * `casts`: the Fire lines of 56903 the two swings made; `ratio`: the line at the undead in percent of the one
         * at the Camel. OK at `casts=2,ratio=200`: the rune's text doubles the damage to the undead. BUG
         * `casts=2,ratio=100`.
         */
        class DeathKnightLichbane : public DeathKnightProofScenario
        {
        public:
            DeathKnightLichbane() : DeathKnightProofScenario("deathknight-lichbane", 2355, "lichbane") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { 0.0f, kSideYards } }; }

            std::pair<uint32, uint32> ExtraTarget(size_t /*camel*/) const override
            {
                return std::make_pair(kUndead, uint32(85));
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 56903: 26 fields, fnv 91bc09f8
{ 56903, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel || st.targets.size() < 2)
                {
                    return;
                }
                Creature* undead = Get(st.targets[1]);
                if (!undead || !GiveTwoHander(*p) || !Runeforge(*p, kLichbaneForge))
                {
                    return;
                }
                m_staged = undead->GetCreatureType() == CREATURE_TYPE_UNDEAD && HoldWeaponDamage(*p) > 0;
                m_atCamel = Swing(*p, *camel);
                m_atUndead = Swing(*p, *undead);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || m_atCamel <= 0 || m_atUndead <= 0)
                {
                    return "INVALID(the two-hander, its runeforge or the undead did not hold, or a swing made no line "
                           "of 56903)";
                }
                std::string const value = "casts=" + std::to_string(m_casts) + ",ratio=" +
                                          std::to_string((m_atUndead * 100 + m_atCamel / 2) / m_atCamel);
                return value + (value == "casts=2,ratio=200" ? "(OK: " : "(BUG: ") +
                       "Rune of Lichbane's Fire damage is doubled against the undead)";
            }

        private:
            /// One white swing of `p` at `foe`, which brings the rune's hit; the damage of its line of 56903.
            int64 Swing(Player& p, Creature& foe)
            {
                foe.SetMaxHealth(kHealth);
                foe.SetHealth(kHealth);
                ForceCleanHit(p);
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                StrikeAt(p, &foe);
                DropForced();
                std::vector<HitLine> const hits = HitLinesSince(m_rec, from, { kLichbaneHit });
                m_casts += uint32(hits.size());
                int64 amount = 0;
                for (HitLine const& hit : hits)
                {
                    amount += hit.amount;
                    m_rec.Note("56903: " + std::to_string(hit.amount));
                }
                return amount;
            }

            static constexpr uint32 kLichbaneForge = 3366;
            static constexpr uint32 kLichbaneHit = 56903;
            static constexpr uint32 kUndead = 46823;
            static constexpr uint32 kHealth = 1000000;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kSteps = 1;
            static constexpr float kSideYards = 3.0f;

            int64 m_atCamel = 0;
            int64 m_atUndead = 0;
            uint32 m_casts = 0;
            bool m_staged = false;
        };
    }

    void RegisterDeathKnightLichbaneScenarios(Runner& r)
    {
        r.Register(new DeathKnightLichbane());
    }
}
