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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <cstdlib>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueVendetta.cpp
 * @brief Two rogues' Vendettas on one Camel (2972): each raises the damage of its own rogue.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2972 `rogue-two-vendettas`: two level 85 orc rogues of one group, both with daggers, 20000 attack power and
         * no critical chance, at the Camel. Step 1: a Sinister Strike of each and his Rupture with 5 combo points,
         * whose first tick is read. Step 2: that Rupture off, his Vendetta (79140, cast triggered) with Glyph of
         * Vendetta (63249) on him, then the other's without it, then the same strikes and Rupture.
         *
         * `mine=<thousandths>,friend=<thousandths>,tick=<thousandths>,glyph=<ms>`: each strike and his tick against the
         * same without the mark, and the length of his Vendetta. BUG `mine=1000,friend=1200,tick=1000,glyph=36000` (the
         * second Vendetta takes the first off); OK `mine=1200,friend=1200,tick=1200,glyph=36000`.
         */
        class RogueTwoVendettas : public RogueProofScenario
        {
        public:
            RogueTwoVendettas() : RogueProofScenario("rogue-two-vendettas", 2972, "rogueTwoVendettas") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs) };
            }

            std::vector<uint32> KitSpells() const override { return { kSinisterStrike, kRupture }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 79140: 72 fields, fnv 96a52bed
{ 79140, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1126033369589759 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 343 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 68 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63249: 26 fields, fnv 5a8fb62e
{ 63249, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 72057594037927936 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void AfterStage(Player& p) override
            {
                RogueProofScenario::AfterStage(p);
                Player* mate = FriendCaster(CLASS_ROGUE);
                if (mate)
                {
                    mate->learnSpell(kDaggerSkill, false);
                    m_armed = GiveDaggers(*mate);
                    m_mate = mate->GetObjectGuid();
                }
                PutAura(&p, kGlyphOfVendetta, &p);
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Player* mate = sPlayerRegistry.Find(m_mate);
                if (!Mark(st, k, atRead) || !p || !mate || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    std::vector<int64> const ticks = TicksSince(m_rec, m_from, *p, kRupture);
                    m_tick[k] = ticks.empty() ? 0 : ticks.front();
                    if (k + 1 == kSteps)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                NoArmor(*camel);
                if (k == 0)
                {
                    Ready(*p);
                    Ready(*mate);
                }
                else
                {
                    camel->Auras().RemoveAurasDueToSpell(kRupture);
                    p->CastSpell(camel, kVendetta, true);
                    m_length = LeftOf(*camel, kVendetta);
                    mate->CastSpell(camel, kVendetta, true);
                }
                m_mine[k] = SinisterStrike(*p, *camel);
                m_friend[k] = SinisterStrike(*mate, *camel);
                Rupture(*p, *camel);
                DropForced();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_armed || !m_mine[0] || !m_friend[0] || !m_tick[0])
                {
                    return "INVALID(the other rogue's daggers, a strike or the Rupture tick is missing)";
                }
                std::string const value = "mine=" + std::to_string(Share(m_mine)) +
                                          ",friend=" + std::to_string(Share(m_friend)) +
                                          ",tick=" + std::to_string(Share(m_tick)) +
                                          ",glyph=" + std::to_string(m_length);
                bool const ok = value == "mine=1200,friend=1200,tick=1200,glyph=36000";
                return value + (ok ? "(OK: " : "(BUG: ") + "two rogues' Vendettas stand on one target and each raises "
                       "his own damage)";
            }

        private:
            /// Daggers' damage held to one value, attack power pinned and no critical chance.
            static void Ready(Player& p)
            {
                HoldWeaponDamage(p, BASE_ATTACK);
                HoldWeaponDamage(p, OFF_ATTACK);
                SetAttackPower(p, kAttackPower);
                p.SetFloatValue(PLAYER_CRIT_PERCENTAGE, 0.0f);
                p.SetFloatValue(PLAYER_OFFHAND_CRIT_PERCENTAGE, 0.0f);
                p.SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 0.0f);
            }

            /// The damage of one Sinister Strike of `p` that lands and does not crit.
            int64 SinisterStrike(Player& p, Creature& camel)
            {
                size_t const from = m_rec.Packets().size();
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kSinisterStrike, true);
                std::vector<int64> const amounts = DamagesSince(m_rec, from, p, kSinisterStrike);
                return amounts.empty() ? 0 : amounts.front();
            }

            void Rupture(Player& p, Creature& camel)
            {
                SetCombo(p, camel, 5);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                p.CastSpell(&camel, kRupture, true);
            }

            /// The marked value of `pair` in thousandths of the plain one: 1200 or 1000 when it is within two damage of
            /// it (the engine truncates both), else rounded.
            static int64 Share(int64 const (&pair)[2])
            {
                for (int64 share : { 1200, 1000 })
                {
                    if (std::llabs(pair[1] * 1000 - share * pair[0]) <= 2000)
                    {
                        return share;
                    }
                }
                return (pair[1] * 1000 + pair[0] / 2) / pair[0];
            }

            static constexpr uint32 kSinisterStrike = 1752;
            static constexpr uint32 kRupture = 1943;
            static constexpr uint32 kVendetta = 79140;
            static constexpr uint32 kGlyphOfVendetta = 63249;
            static constexpr uint32 kDaggerSkill = 1180;
            static constexpr int32 kAttackPower = 20000;
            static constexpr uint32 kStepMs = 3000;
            static constexpr uint32 kReadMs = 2500;    ///< past the first tick, 2 s after the Rupture
            static constexpr size_t kSteps = 2;

            ObjectGuid m_mate;
            bool m_armed = false;
            size_t m_from = 0;
            int64 m_mine[2] = { 0, 0 };
            int64 m_friend[2] = { 0, 0 };
            int64 m_tick[2] = { 0, 0 };
            int32 m_length = 0;
        };
    }

    void RegisterRogueVendettaScenarios(Runner& r)
    {
        r.Register(new RogueTwoVendettas());
    }
}
