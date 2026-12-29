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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Opcodes.h"

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDamageShield.cpp
 * @brief The scenarios of what a damage shield meets on the attacker it strikes: the part his absorbs take, as the
 * shield's packet says it (3870), and his damage-taken modifiers (3871).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /**
         * S3870 `engine-damage-shield-absorbed`: a level 85 human paladin with Retribution Aura (7294) and 2000 spell
         * power, the Camel three yards ahead. It swings at him twice (forced plain hits, no partial resist): bare,
         * then holding a Power Word: Shield (17) of 30. Each swing reads what the shield took from the Camel and the
         * damage and last field of the SMSG_SPELLDAMAGESHIELD he is sent.
         *
         * `shield`: `bare=<the first hit>,hit=<the second's health lost>,packet=<damage>/<last field>`. OK when the
         * Camel loses the bare hit less 30 and the packet says that damage and 30 absorbed (the client reads the last
         * field as the absorbed part).
         */
        class EngineDamageShieldAbsorbed : public PaladinProofScenario
        {
        public:
            EngineDamageShieldAbsorbed() : PaladinProofScenario("engine-damage-shield-absorbed", 3870, "shield") {}

        protected:
            bool TakesDamage() const override { return true; }

            int32 SpellPower() const override { return 2000; }

            std::vector<Step> Steps() const override { return { Wait(kAuraMs), Wait(kSwingMs), Wait(kSwingMs) }; }

            std::vector<SpellPrint> Prints() const override { return PaladinPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kAuraStep)
                {
                    reads["entered"] = EnterAura(*p, kRetributionAura).held ? 1 : 0;
                    return;
                }
                if (k == kMetStep)
                {
                    PutReadyAura(camel, kShield, 30000);
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kShield);
                    if (Aura* absorb = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL)
                    {
                        absorb->GetModifier()->m_amount = kAbsorb;
                        reads["shielded"] = 1;
                    }
                }
                Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                Force(*p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                int64 const before = int64(camel->GetHealth());
                camel->Combat().AttackerStateUpdate(p);
                reads["hit"] = before - int64(camel->GetHealth());
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    // guid (8), guid (8), spell, damage, overkill, school, absorbed (4 each)
                    if (packets[i].opcode == SMSG_SPELLDAMAGESHIELD && packets[i].payload.size() >= 36)
                    {
                        reads["damage"] = Field(packets[i].payload, 20);
                        reads["absorbed"] = Field(packets[i].payload, 32);
                    }
                }
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, kAuraStep, "entered") != 1 || Kept(st, kMetStep, "shielded") != 1)
                {
                    return "INVALID(the steps did not all run, or the aura or the shield was not staged)";
                }
                int64 const bare = Kept(st, kBareStep, "hit");
                int64 const hit = Kept(st, kMetStep, "hit");
                int64 const damage = Kept(st, kMetStep, "damage");
                int64 const absorbed = Kept(st, kMetStep, "absorbed");
                std::string const value = "bare=" + std::to_string(bare) + ",hit=" + std::to_string(hit) +
                                          ",packet=" + std::to_string(damage) + "/" + std::to_string(absorbed);
                if (bare <= kAbsorb)
                {
                    return value + "(INVALID: the bare hit is not above the absorb)";
                }
                bool const ok = hit == bare - kAbsorb && damage == hit && absorbed == kAbsorb;
                return value + (ok ? "(OK: " : "(BUG: ") + "the shield's packet says the part the attacker's absorb took)";
            }

        private:
            static int64 Field(std::vector<uint8> const& data, size_t at)
            {
                return int64(uint32(data[at]) | uint32(data[at + 1]) << 8 | uint32(data[at + 2]) << 16 |
                             uint32(data[at + 3]) << 24);
            }

            static constexpr uint32 kShield = 17;
            static constexpr int32 kAbsorb = 30;
            static constexpr uint32 kAuraMs = 1500;
            static constexpr uint32 kSwingMs = 1000;
            static constexpr uint32 kAuraStep = 0;
            static constexpr uint32 kBareStep = 1;
            static constexpr uint32 kMetStep = 2;
            static constexpr size_t kSteps = 3;
        };

        /**
         * S3871 `engine-damage-shield-taken`: the paladin and the Camel of 3870. It swings at him twice (forced plain
         * hits, no partial resist): bare, then holding Curse of the Elements (1490: 8% more magic damage taken).
         *
         * `taken`: `bare=<the first hit>,cursed=<the second>`. OK when the second is the first and 8% (one point
         * either side for the order of the whole numbers).
         */
        class EngineDamageShieldTaken : public PaladinProofScenario
        {
        public:
            EngineDamageShieldTaken() : PaladinProofScenario("engine-damage-shield-taken", 3871, "taken") {}

        protected:
            bool TakesDamage() const override { return true; }

            int32 SpellPower() const override { return 2000; }

            std::vector<Step> Steps() const override { return { Wait(1500), Wait(1000), Wait(1000) }; }

            std::vector<SpellPrint> Prints() const override { return PaladinPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 3)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    reads["entered"] = EnterAura(*p, kRetributionAura).held ? 1 : 0;
                    return;
                }
                if (k == 2)
                {
                    PutReadyAura(camel, kCurse, 30000);
                    reads["cursed"] = camel->Auras().HasAura(kCurse) ? 1 : 0;
                }
                Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                Force(*p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                int64 const before = int64(camel->GetHealth());
                camel->Combat().AttackerStateUpdate(p);
                reads["hit"] = before - int64(camel->GetHealth());
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3) || Kept(st, 0, "entered") != 1 || Kept(st, 2, "cursed") != 1)
                {
                    return "INVALID(the steps did not all run, or the aura or the curse was not staged)";
                }
                int64 const bare = Kept(st, 1, "hit");
                int64 const cursed = Kept(st, 2, "hit");
                std::string const value = "bare=" + std::to_string(bare) + ",cursed=" + std::to_string(cursed);
                if (bare < 100)
                {
                    return value + "(INVALID: the bare hit is too small to tell 8%)";
                }
                bool const ok = std::llabs(cursed - int64(double(bare) * 1.08)) <= 1;
                return value + (ok ? "(OK: " : "(BUG: ") + "the shield takes the attacker's damage-taken modifiers)";
            }

        private:
            static constexpr uint32 kCurse = 1490;
        };
    }

    void RegisterDamageShieldScenarios(Runner& r)
    {
        r.Register(new EngineDamageShieldAbsorbed());
        r.Register(new EngineDamageShieldTaken());
    }
}
