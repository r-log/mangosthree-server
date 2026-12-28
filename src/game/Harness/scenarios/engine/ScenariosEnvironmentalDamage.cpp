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
 * @file ScenariosEnvironmentalDamage.cpp
 * @brief The scenario of a spell that deals environmental damage (3200): a ward takes it once and it is logged once.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The warrior's base prints, the campfire's Flames (7897) and Fire Ward (543), from the client data.
        std::vector<SpellPrint> const& EnvironmentalPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 7897: 26 fields, fnv 5665c13b
{ 7897, { { "eff0.present", 1 }, { "eff0.Effect", 7 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 543: 49 fields, fnv 94d386bd
{ 543, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 165 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 84 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAmplitude", 1065353216 }, { "eff1.EffectAura", 74 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S3200 `engine-environmental-fire`: a level 85 human warrior with a Fire Ward of 5000 on him and a Camel within
         * the two yards of the campfire's Flames (7897, environmental damage, its targets the enemies around the caster).
         * At 0.3 s he casts it at himself, triggered, from full health; the Camel is the target that runs the effect, and
         * the damage is the caster's.
         *
         * `environmental`: `lost=<the health he lost>,ward=<what the ward gave up>,log=<environmental damage lines>,
         * absorbed=<the last line's absorbed part>,spellLog=<spell damage lines of the Flames>`. OK at `lost=0`, a ward that
         * gave up what the line says it absorbed, above 0, one line and no spell damage line. While the ward is spent on
         * one path and the damage dealt on another: the health lost is the whole damage and there are two lines (BUG).
         */
        class EngineEnvironmentalFire : public WarriorProofScenario
        {
        public:
            EngineEnvironmentalFire() : WarriorProofScenario("engine-environmental-fire", 3200, "environmental") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return EnvironmentalPrints(); }

            float TargetDistance() const override { return 1.5f; }

            bool TakesDamage() const override { return true; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || k != kActStep || !p || !camel)
                {
                    return;
                }
                PutReadyAura(p, kFireWard, 30000);
                SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kFireWard);
                Aura* ward = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (!ward)
                {
                    return;
                }
                ward->GetModifier()->m_amount = kWard;
                p->SetHealth(p->GetMaxHealth());
                size_t const from = m_rec.Packets().size();
                p->CastSpell(p, kFlames, true);
                m_ran = true;
                m_lost = int64(p->GetMaxHealth()) - int64(p->GetHealth());
                m_spent = int64(kWard) - int64(ward->GetModifier()->m_amount);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    std::vector<uint8> const& data = packets[i].payload;
                    // guid (8), type (1), damage (4), absorbed (4), resisted (4)
                    if (packets[i].opcode == SMSG_ENVIRONMENTALDAMAGELOG && data.size() >= 21)
                    {
                        ++m_lines;
                        m_absorbed = int64(uint32(data[13]) | uint32(data[14]) << 8 | uint32(data[15]) << 16 |
                                           uint32(data[16]) << 24);
                    }
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !data.empty() &&
                        Trace::ReadSpellDamageLog(&data[0], data.size(), hit) && hit.spell == kFlames)
                    {
                        ++m_spellLines;
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or the ward was not held)";
                }
                std::string const value = "lost=" + std::to_string(m_lost) + ",ward=" + std::to_string(m_spent) +
                                          ",log=" + std::to_string(m_lines) + ",absorbed=" + std::to_string(m_absorbed) +
                                          ",spellLog=" + std::to_string(m_spellLines);
                if (m_lines == 0 && m_spellLines == 0)
                {
                    return value + "(INVALID: the Flames' effect did not run)";
                }
                bool const ok = m_lost == 0 && m_lines == 1 && m_spellLines == 0 && m_absorbed > 0 && m_spent == m_absorbed;
                return value + (ok ? "(OK: " : "(BUG: ") + "the ward takes the environmental damage once and one line says so)";
            }

        private:
            static constexpr uint32 kFlames = 7897;
            static constexpr uint32 kFireWard = 543;
            static constexpr int32 kWard = 5000;
            static constexpr uint32 kActMs = 300;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            bool m_ran = false;
            int64 m_lost = -1;
            int64 m_spent = -1;
            int64 m_absorbed = -1;
            uint32 m_lines = 0;
            uint32 m_spellLines = 0;
        };
    }

    void RegisterEnvironmentalDamageScenarios(Runner& r)
    {
        r.Register(new EngineEnvironmentalFire());
    }
}
