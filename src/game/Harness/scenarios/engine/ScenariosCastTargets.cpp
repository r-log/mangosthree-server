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
#include "data/dbc/DBCStores.h"

#include <string>
#include <vector>

/**
 * @file ScenariosCastTargets.cpp
 * @brief The scenario of the targets a player's own cast cannot have (3201): himself for a strike, a dead unit for a
 * spell for the living.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The warrior's base prints and Heroic Strike (78), from the client data.
        std::vector<SpellPrint> const& CastTargetPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S3201 `engine-cast-targets`: a level 85 human warrior and a Camel three yards ahead of him. Nothing is cast: each
         * check is Spell::CheckCast of an untriggered Heroic Strike (78), as a client's packet would be checked, with the
         * unit it names: the warrior himself, the living Camel, and after he has killed it, the dead one.
         *
         * `castTargets`: `self=<the result for himself>,live=<for the living Camel>,dead=<for the dead one>`, each a cast
         * result's name or number. OK at a self answer of bad targets, a dead answer of targets dead and a living answer
         * that is neither. A server that lets him strike himself and the dead reads other results for both (BUG).
         */
        class EngineCastTargets : public WarriorProofScenario
        {
        public:
            EngineCastTargets() : WarriorProofScenario("engine-cast-targets", 3201, "castTargets") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Kill(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return CastTargetPrints(); }

            float TargetDistance() const override { return 3.0f; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    m_self = Check(*p, *p);
                    m_live = Check(*p, *camel);
                }
                else if (k == kLastStep)
                {
                    m_killed = !camel->IsAlive();
                    m_dead = Check(*p, *camel);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || !m_killed)
                {
                    return "BUG(the steps did not all run, or the Camel lived)";
                }
                std::string const value = "self=" + CastResultName(m_self) + ",live=" + CastResultName(m_live) +
                                          ",dead=" + CastResultName(m_dead);
                bool const ok = m_self == SPELL_FAILED_BAD_TARGETS && m_dead == SPELL_FAILED_TARGETS_DEAD &&
                                m_live != SPELL_FAILED_BAD_TARGETS && m_live != SPELL_FAILED_TARGETS_DEAD;
                return value + (ok ? "(OK: " : "(BUG: ") + "a strike takes neither its caster nor the dead)";
            }

        private:
            /// What the server answers an untriggered Heroic Strike of `p` that names `target`.
            static int32 Check(Player& p, Unit& target)
            {
                SpellEntry const* strike = sSpellStore.LookupEntry(kHeroicStrike);
                if (!strike)
                {
                    return -1;
                }
                Spell spell(&p, strike, false);
                spell.m_targets.setUnitTarget(&target);
                return int32(spell.CheckCast(true));
            }

            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kActMs = 300;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kLastStep = 2;
            static constexpr size_t kSteps = 3;

            bool m_killed = false;
            int32 m_self = -1;
            int32 m_live = -1;
            int32 m_dead = -1;
        };
    }

    void RegisterCastTargetsScenarios(Runner& r)
    {
        r.Register(new EngineCastTargets());
    }
}
