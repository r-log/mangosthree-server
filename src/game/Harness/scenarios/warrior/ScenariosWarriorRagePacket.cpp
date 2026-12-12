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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRagePacket.cpp
 * @brief The scenario of the rage in the warrior's swing packet (1805).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the scenario stages, as prints.py writes them from the client data: Anger Management
        /// (12296), Disarm (676), the Battle stance (2457), Defensive State (5301, whose 5302 is absent), Victorious
        /// State (32215) and Victorious (32216), Power Word: Shield (17) and Divine Shield (642).
        std::vector<SpellPrint> const& RagePacketPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
            // 12296: 49 fields, fnv 619c298e
            { 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            // 676: 72 fields, fnv 73594f3d
            { 676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 278 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            // 2457: 26 fields, fnv 3a66c6fa
            { 2457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            // 5301: 49 fields, fnv de636d32
            { 5301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5302 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            // 32215: 26 fields, fnv 661fa801
            { 32215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 32216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            // 32216: 26 fields, fnv ba87eed9
            { 32216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            // 17: 26 fields, fnv bff13de9
            { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            // 642: 72 fields, fnv 4b59fac0
            { 642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            // 5302: absent from the spell store
            { 5302, { { "absent", 1 } } },
            };
            return prints;
        }

        /**
         * S1805 `warrior-rage-packet`: a level 85 human warrior with a two-hander (70224, 3.6 s) and Anger Management (12296
         * put on him by call, him the caster), and a Camel three yards ahead of him. One step makes three white swings by
         * call at the engine's own function (Unit::AttackerStateUpdate), each a forced outcome: a hit at rage 0, a hit at
         * rage 900 (the most is 1000) and a miss. The swings' SMSG_ATTACKERSTATEUPDATE packets are read from the trace as
         * Unit::SendAttackStateUpdate's packet writes them (the hit info, the two packed guids, the damage, the overkill,
         * the sub damage, the absorb and resist fields the hit info names, the victim state and its two words, the blocked
         * amount under 0x2000, then under 0x00800000 the swing's rage as a uint32): the flag 0x00800000 and the value on each
         * hit, and his rage after each swing.
         *
         * `packet`: `flag=<hit at 0>/<hit at 900>,value=<..>/<..>,rage=<his rage after the swing>/<..>`. OK at
         * `flag=1/1,value=292/292,rage=292/1000`: the flag on each paying swing, the value the rage the swing paid before the
         * cap (the retail 4.3.4 sniff, build 15595, packets 48744, 48757 and 48865 show 292 with rage at the most; the value
         * may read 293, the half unit of the sniff's fit), his rage 1000 at the cap. On the master the packet carries no flag
         * and no value (BUG).
         */
        class WarriorRagePacket : public WarriorProofScenario
        {
        public:
            WarriorRagePacket() : WarriorProofScenario("warrior-rage-packet", 1805, "ragepacket") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return RagePacketPrints(); }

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
                m_ran = true;
                m_gear = GiveTwoHander(*p) != NULL;
                m_player = p->GetObjectGuid().GetRawValue();
                PutAura(p, kAngerManagement, p);
                m_rage[0] = Swing(p, camel, 0, Combat::ForcedOutcome::Hit);
                m_rage[1] = Swing(p, camel, 900, Combat::ForcedOutcome::Hit);
                m_rage[2] = Swing(p, camel, 0, Combat::ForcedOutcome::Miss);
                p->RemoveAurasDueToSpell(kAngerManagement);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<SwingWord> const swings = SwingsRead();
                if (swings.size() != 3)
                {
                    return "BUG(" + U(uint32(swings.size())) + " swing packets of his were read of 3)";
                }
                std::string const value = "flag=" + std::to_string(swings[0].flag) + "/" + std::to_string(swings[1].flag) + ",value=" +
                                          std::to_string(swings[0].rage) + "/" + std::to_string(swings[1].rage) + ",rage=" +
                                          std::to_string(m_rage[0]) + "/" + std::to_string(m_rage[1]);
                bool const ok = m_gear && swings[0].flag == 1 && swings[1].flag == 1 &&
                                (swings[0].rage == 292 || swings[0].rage == 293) && swings[1].rage == swings[0].rage &&
                                m_rage[0] == swings[0].rage && m_rage[1] == 1000;
                std::string const detail =
                    "the packet's flag 0x00800000 and its rage word on the hit at rage 0 and the hit at rage 900; the cap (1000) holds "
                    "the second swing's rage below its value; the miss swing's flag " + std::to_string(swings[2].flag) + ", its value " +
                    std::to_string(swings[2].rage) + ", his rage after it " + std::to_string(m_rage[2]) + "; his two-hander " +
                    (m_gear ? "on" : "not on");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// One swing's packet as the trace holds it: whether it carries the flag 0x00800000, and the word under it.
            struct SwingWord
            {
                uint32 flag = 0;
                uint32 rage = 0;
            };

            /// His rage set to `start`, then a white swing of his main hand at `camel` with `forced` armed; his rage after it.
            uint32 Swing(Player* p, Creature* camel, uint32 start, Combat::ForcedOutcome forced)
            {
                DropForced();
                camel->SetHealth(camel->GetMaxHealth());
                SetRage(*p, start);
                Force(*p, Combat::ForcedRoll::WhiteSwing, forced);
                p->AttackerStateUpdate(camel, BASE_ATTACK);
                uint32 const rage = p->GetPower(POWER_RAGE);
                DropForced();
                return rage;
            }

            /// The u32 at `pos` of `payload` (little endian), `pos` moved past it; false when it does not fit.
            static bool Word(std::vector<uint8> const& payload, size_t& pos, uint32& word)
            {
                if (pos + 4 > payload.size())
                {
                    return false;
                }
                word = uint32(payload[pos]) | uint32(payload[pos + 1]) << 8 | uint32(payload[pos + 2]) << 16 | uint32(payload[pos + 3]) << 24;
                pos += 4;
                return true;
            }

            /// A guid packed at `pos` (a mask byte, then a byte for each bit set), `pos` moved past it.
            static bool Packed(std::vector<uint8> const& payload, size_t& pos, uint64& guid)
            {
                if (pos >= payload.size())
                {
                    return false;
                }
                uint8 const mask = payload[pos++];
                guid = 0;
                for (uint32 bit = 0; bit < 8; ++bit)
                {
                    if ((mask >> bit) & 1u)
                    {
                        if (pos >= payload.size())
                        {
                            return false;
                        }
                        guid |= uint64(payload[pos++]) << (bit * 8);
                    }
                }
                return true;
            }

            /// An SMSG_ATTACKERSTATEUPDATE payload as BuildAttackerStateUpdatePacket writes it: the attacker, the flag and the
            /// word under it. False when the packet is too short for the fields its hit info names.
            static bool Parse(std::vector<uint8> const& payload, uint64& attacker, SwingWord& swing)
            {
                size_t pos = 0;
                uint32 hitInfo = 0;
                uint32 word = 0;
                uint64 target = 0;
                if (!Word(payload, pos, hitInfo) || !Packed(payload, pos, attacker) || !Packed(payload, pos, target) ||
                    !Word(payload, pos, word) || !Word(payload, pos, word) || pos >= payload.size())
                {
                    return false;
                }
                uint32 const count = payload[pos++];
                pos += size_t(count) * 12;
                if (hitInfo & (HITINFO_ABSORB | HITINFO_ABSORB2))
                {
                    pos += size_t(count) * 4;
                }
                if (hitInfo & (HITINFO_RESIST | HITINFO_RESIST2))
                {
                    pos += size_t(count) * 4;
                }
                pos += 1;                       // the victim state
                if (!Word(payload, pos, word) || !Word(payload, pos, word))
                {
                    return false;
                }
                if ((hitInfo & HITINFO_BLOCK) && !Word(payload, pos, word))
                {
                    return false;
                }
                swing.flag = (hitInfo & HITINFO_UNK22) ? 1 : 0;
                swing.rage = 0;
                if (swing.flag && !Word(payload, pos, swing.rage))
                {
                    return false;
                }
                return true;
            }

            /// The swing packets of his in the step's windows, in the order they were sent.
            std::vector<SwingWord> SwingsRead() const
            {
                std::vector<SwingWord> swings;
                for (std::string const& window : StepWindows(kActStep))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_ATTACKERSTATEUPDATE))
                    {
                        uint64 attacker = 0;
                        SwingWord swing;
                        if (Parse(seen->payload, attacker, swing) && attacker == m_player)
                        {
                            swings.push_back(swing);
                        }
                    }
                }
                return swings;
            }

            static constexpr uint32 kAngerManagement = 12296;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            bool m_ran = false;
            bool m_gear = false;
            uint64 m_player = 0;
            uint32 m_rage[3] = { 0, 0, 0 };
        };
    }

    void RegisterWarriorRagePacketScenarios(Runner& r)
    {
        r.Register(new WarriorRagePacket());
    }
}
