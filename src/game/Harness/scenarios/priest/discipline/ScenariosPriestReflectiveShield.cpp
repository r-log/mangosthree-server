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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "Opcodes.h"
#include "entities/player/PlayerRegistry.h"

#include <cstdio>
#include <string>
#include <vector>

/**
 * @file ScenariosPriestReflectiveShield.cpp
 * @brief The Discipline priest's Reflective Shield scenario, order 1213: Reflective Shield reflects from his own Power
 * Word: Shield on himself and from no shield of his on another player.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1213 `priest-reflective-shield`: Reflective Shield reflects from the priest's own Power Word: Shield (17) on
         * himself and from no shield of his on another player. The priest knows Reflective Shield's second rank (33202,
         * a dummy aura whose 45% of what his shield absorbs comes back at the attacker as 33619), learned as a talent
         * rank; a second harness player, a human warrior, stands kOtherOffset yards to his side. Each shield is his,
         * put by call at kShieldAmount, with no Weakened Soul; each hit is the call the Camel's melee hit makes on its
         * victim (UnitCombat::CalculateDamageAbsorbAndResist with the reflect allowed), kHit physical damage the shield
         * takes whole. Steps:
         *  1. a wait: his shield put on himself, then the Camel's hit on him;
         *  2. a wait: his shield put on the other player, then the Camel's hit on the other player;
         *  3. a wait, for the last read.
         *
         * `reflect`: `self=<33619 when a SPELL_GO of 33619 he cast came in step 1's windows, else none>,other=<33619
         * when a SPELL_GO of 33619 the other player cast came in step 2's windows, else none>`. OK when each hit was
         * absorbed whole, self=33619 and other=none.
         */
        class PriestReflectiveShield : public PriestAbsorbScenario
        {
        public:
            PriestReflectiveShield() : PriestAbsorbScenario("priest-reflective-shield", 1213, "reflect") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<uint32> Spells() const override { return { kReflectiveShieldRank2 }; }

            void AfterStage(Player& /*p*/) override
            {
                m_other = ObjectGuid();
                const float y = P0.y + kOtherOffset;
                if (Player* other = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing()))
                {
                    m_other = other->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSwingEveryMs), Wait(kSwingEveryMs), Wait(kSwingEveryMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 17: 26 fields
                    { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 33202: 26 fields
                    { 33202, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5064 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 33619: 26 fields
                    { 33619, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                Seen& seen = st.seen[k];
                Player* other = m_other ? sPlayerRegistry.Find(m_other) : NULL;
                if (atRead)
                {
                    seen.reads["shieldSelf"] = AmountOf(p, kShield);
                    seen.reads["shieldOther"] = other ? AmountOf(other, kShield) : -1;
                    m_rec.Note("his " + U(kShield) + " " + std::to_string(AmountOf(p, kShield)) +
                               ", the other player's " +
                               (other ? std::to_string(AmountOf(other, kShield)) : std::string("(no other player)")) +
                               " (-1 for none)");
                    return;
                }
                Unit* shielded = k == kSelfStep ? static_cast<Unit*>(p)
                                 : k == kOtherStep ? static_cast<Unit*>(other) : NULL;
                if (!shielded)
                {
                    if (k == kOtherStep)
                    {
                        m_rec.Note("no other player stands beside him; the step does nothing");
                    }
                    return;
                }
                PutWithAmount(shielded, kShield, kAuraMs, kShieldAmount, p);
                uint32 absorb = 0;
                uint32 resist = 0;
                shielded->Combat().CalculateDamageAbsorbAndResist(target, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE, kHit, &absorb,
                                                         &resist, true);
                seen.reads["absorbed"] = absorb;
                m_rec.Note(std::string("his ") + U(kShield) + " put on " +
                           (k == kSelfStep ? "himself" : "the other player") + "; the Camel's hit of " + U(kHit) +
                           " on " + (k == kSelfStep ? "him" : "the other player") + ": absorbed " + U(absorb) +
                           ", resisted " + U(resist));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const std::string self = ReflectCaster(kSelfStep, "self") ? U(kReflect) : std::string("none");
                const std::string other = ReflectCaster(kOtherStep, "other") ? U(kReflect) : std::string("none");
                const int64 absorbedSelf = Kept(st, kSelfStep, "absorbed");
                const int64 absorbedOther = Kept(st, kOtherStep, "absorbed");
                const bool whole = absorbedSelf == int64(kHit) && absorbedOther == int64(kHit);
                const bool ok = whole && self == U(kReflect) && other == "none";
                const std::string value = "self=" + self + ",other=" + other;
                const std::string detail =
                    "the hit of " + U(kHit) + " absorbed " + std::to_string(absorbedSelf) + " on him and " +
                    std::to_string(absorbedOther) + " on the other player (-2 for not run); 33202 sends back " +
                    U(kHit * kReflectPercent / 100) + " of a whole hit; wanted self=" + U(kReflect) + ",other=none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kReflectiveShieldRank2 = 33202;
            static constexpr uint32 kReflectPercent = 45;
            static constexpr uint32 kReflect = 33619;
            static constexpr uint32 kShield = 17;
            static constexpr int32 kShieldAmount = 10000;
            static constexpr uint32 kHit = 2000;
            static constexpr float kOtherOffset = 4.0f;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kSelfStep = 0;
            static constexpr uint32 kOtherStep = 1;

            ObjectGuid m_other;                 ///< the second harness player, spawned after the stage

            /// Whether a SPELL_GO of 33619 whose caster is the recorder's role `role` came in step k's windows.
            bool ReflectCaster(uint32 k, char const* role) const
            {
                const std::string caster = std::string(" caster=") + role;
                std::vector<Recorder::Seen const*> packets = StepPackets(k);
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    std::string text;
                    uint32 spell = 0;
                    if (packets[i]->opcode == SMSG_SPELL_GO && !packets[i]->payload.empty() &&
                        Trace::DecodeSpellCast(true, &packets[i]->payload[0], packets[i]->payload.size(), m_rec.Roles(),
                                               text) &&
                        sscanf(text.c_str(), "spell=%u", &spell) == 1 && spell == kReflect &&
                        text.find(caster + " ") != std::string::npos)
                    {
                        return true;
                    }
                }
                return false;
            }
        };
    }

    void RegisterPriestReflectiveShieldScenarios(Runner& r)
    {
        r.Register(new PriestReflectiveShield());
    }
}
