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
#include "Opcodes.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockDeathCoil.cpp
 * @brief Death Coil's (6789) heal of three times its damage with its fear. Order 1406.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1406 `warlock-death-coil`: Death Coil (6789: instant; its first effect leeches the target's health, 244 base
         * points, with EffectAmplitude 3, and its second effect is a fear of 3,000 ms; "The caster gains ${100*$e1}% of the
         * damage caused in health") cast by a level 85 Destruction warlock taught it, whose health is set to half of its
         * maximum first, at the Camel six yards ahead, its health set to its maximum. His crit is taken to none by the
         * stage. Steps, each a wait whose act is named:
         *  1. at 0.3 s: his health set to half of his maximum, Death Coil at the Camel; the step lasts 1.0 s: the spell is a
         *     missile that flies at 24 yards a second (250 ms at six yards, from the event queued at +1 ms), so the hit and
         *     the heal land well inside the step;
         *  2. at 1.3 s: the Camel's fear holder read.
         *
         * `deathcoil`: `deathcoil=damage=<the hit>,heal=<the amount of his SMSG_SPELLHEALLOG of 6789>,fear=<the fear's whole
         * duration, ms>`. OK when the hit is dealt (damage 1 or more), the heal logged is 3 times the hit (the engine's
         * EffectHealthLeech takes the effect's EffectAmplitude, 3, of the damage dealt: `SpellEffectHealPower.cpp:449-488`;
         * read from the log, not from his health, which his out-of-combat regeneration of 1.5 percent every 2 s would add
         * to) and the fear lasts 3,000 ms (Glyph of Death Coil's +500 is 1407's). Source: #913's To prove 2 (the heal of three times its
         * damage, from the retail captures it names). The master reads the same rows: the line is the same on both trees.
         */
        class WarlockDeathCoil : public WarlockProofScenario
        {
        public:
            WarlockDeathCoil() : WarlockProofScenario("warlock-death-coil", 1406, "deathcoil") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDeathCoil }; }
            bool TakesDamage() const override { return false; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kHitMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({}), Extra());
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
                if (k == 0)
                {
                    if (!camel)
                    {
                        m_rec.Note("the Camel is not staged");
                        return;
                    }
                    camel->SetHealth(camel->GetMaxHealth());
                    p->SetHealth(p->GetMaxHealth() / 2);
                    reads["before"] = int64(p->GetHealth());
                    reads["cast"] = Cast(p, kDeathCoil, camel, k);
                    m_rec.Note("his health " + std::to_string(reads["before"]) + " of " + U(p->GetMaxHealth()) + "; he casts Death Coil at the Camel: cast " +
                               U(uint32(reads["cast"])));
                    return;
                }
                SpellAuraHolder* fear = camel ? camel->Auras().GetSpellAuraHolder(kDeathCoil, p->GetObjectGuid()) : NULL;
                reads["fear"] = fear ? int64(fear->GetAuraMaxDuration()) : -1;
                m_rec.Note("the Camel's fear: whole " + std::to_string(reads["fear"]) + " ms");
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
                ran = ran && Kept(st, 0, "cast") == int64(kDeathCoil);
                std::vector<HitLog> const hits = HitLogs(0, kDeathCoil);
                int64 const damage = hits.size() == 1 ? int64(hits[0].damage) : -1;
                int64 const gained = HealLogged(0, kDeathCoil);
                int64 const fear = Kept(st, 1, "fear");
                bool const ok = ran && damage >= 1 && gained == damage * kHealMultiplier && fear == kFearMs;
                std::string const value = "deathcoil=damage=" + std::to_string(damage) + ",heal=" + std::to_string(gained) + ",fear=" + std::to_string(fear);
                std::string const detail =
                    "Death Coil (" + U(kDeathCoil) + ") heals him for three times the damage it deals (EffectAmplitude 3) and fears the Camel for 3,000 ms";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The amounts of his SMSG_SPELLHEALLOGs of `spell` about him in step k's windows, summed.
            int64 HealLogged(uint32 k, uint32 spell) const
            {
                int64 sum = 0;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell && log.target == m_rec.Roles().self)
                    {
                        sum += log.heal;
                    }
                }
                return sum;
            }

            static constexpr uint32 kDeathCoil = 6789;
            static constexpr int64 kHealMultiplier = 3;         ///< 6789's first effect's EffectAmplitude (`prints.py 6789`: 1077936128, 3.0)
            static constexpr int64 kFearMs = 3000;              ///< 6789's duration (`spell_info.py 6789`)
            static constexpr uint32 kHitMs = 1000;            ///< the missile's 250 ms and the margin
            static constexpr uint32 kEndMs = 300;
            static constexpr size_t kSteps = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 6789: 49 fields, fnv 0845facb
                    { 6789, { { "eff0.present", 1 }, { "eff0.Effect", 9 }, { "eff0.EffectAmplitude", 1077936128 }, { "eff0.EffectBasePoints", 244 }, { "eff0.EffectBonusCoefficient", 1044415250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1074580685 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 7 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 24 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockDeathCoilScenarios(Runner& r)
    {
        r.Register(new WarlockDeathCoil());
    }
}
