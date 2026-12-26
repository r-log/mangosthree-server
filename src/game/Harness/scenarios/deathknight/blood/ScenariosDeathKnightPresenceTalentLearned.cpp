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
#include "entities/player/Player.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightPresenceTalentLearned.cpp
 * @brief The scenario of an Improved Presence talent learned or lost while its presence is worn (2363).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2363 `deathknight-presence-talent-learned`: Frost Presence (48266) entered, 50 runic power; the second rank
         * of Improved Frost Presence (50385) learned and then removed again, the presence not cast anew. `frost`: the
         * percent of the presence's damage effect before, with the rank and without it. `unholy`: the same for the
         * haste of Unholy Presence (48265) with the second rank of Improved Unholy Presence (50392). `power`: whether
         * his 50 runic power stood through all four changes.
         *
         * OK at `frost=10/15/10,unholy=10/15/10,power=yes`: each rank adds its 5 to the presence worn, at once, and
         * takes it back when it goes.
         */
        class DeathKnightPresenceTalentLearned : public DeathKnightProofScenario
        {
        public:
            DeathKnightPresenceTalentLearned()
                : DeathKnightProofScenario("deathknight-presence-talent-learned", 2363, "presenceTalentLearned") {}

        protected:
            std::vector<uint32> SpellsLearnedLater() const override { return { kImprovedFrost, kImprovedUnholy }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 48263: 72 fields, fnv 89982585
{ 48263, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 142 }, { "eff0.EffectBasePoints", 55 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 10 }, { "eff1.EffectBasePoints", 400 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 137 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 2 }, { "eff2.EffectMiscValue_1", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 48265: 72 fields, fnv b524a725
{ 48265, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 5191262752322092671 }, { "eff1.EffectSpellClassMask.Flags2", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 21 }, { "eff2.EffectSpellClassMask.Flags", -573345980087371201 }, { "eff2.EffectSpellClassMask.Flags2", 15136 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 48266: 72 fields, fnv 175894d5
{ 48266, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 329 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 8 }, { "eff2.EffectSpellClassMask.Flags2", 32768 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 61261: 49 fields, fnv f0259837
{ 61261, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 187 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 63611: 49 fields, fnv 30594cec
{ 63611, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 319 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 63621: 49 fields, fnv 50f753f4
{ 63621, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 329 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 63622: 26 fields, fnv 6bc0f1b8
{ 63622, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50385: 49 fields, fnv 61475ea1
{ 50385, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50392: 49 fields, fnv cdb36df2
{ 50392, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 65536 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                Mark(st, k, atRead);
                if (k != 0 || atRead || !p)
                {
                    return;
                }
                m_frost = Learned(*p, kFrostPresence, kImprovedFrost);
                m_unholy = Learned(*p, kUnholyPresence, kImprovedUnholy);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a presence or the runic power did not hold, or a rank was not learned or removed)";
                }
                std::string const value = "frost=" + m_frost + ",unholy=" + m_unholy + ",power=" + Word(m_power);
                bool const ok = value == "frost=10/15/10,unholy=10/15/10,power=yes";
                std::string const detail = "a rank learned or lost changes the presence worn at once and leaves his "
                                           "runic power";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kImprovedFrost = 50385;
            static constexpr uint32 kImprovedUnholy = 50392;
            static constexpr uint32 kRunicPower = 500;         ///< 50, in tenths
            static constexpr uint32 kActMs = 1500;

            /// The first effect of `presence`, worn: before `rank` is learned, with it and after it is removed.
            std::string Learned(Player& p, uint32 presence, uint32 rank)
            {
                m_staged = EnterPresence(p, presence) && SetRunicPower(p, kRunicPower) == kRunicPower && m_staged;
                int32 const before = AmountOf(p, presence, EFFECT_INDEX_0);
                p.learnSpell(rank, false);
                m_staged = p.Auras().HasAura(rank) && m_staged;
                int32 const with = AmountOf(p, presence, EFFECT_INDEX_0);
                m_power = RunicPower(p) == kRunicPower && m_power;
                p.removeSpell(rank, false, false);
                char const* const worn = presence == kFrostPresence ? "frost" : "unholy";
                m_staged = !p.Auras().HasAura(rank) && PresencesOf(p) == worn && m_staged;
                m_power = RunicPower(p) == kRunicPower && m_power;
                return std::to_string(before) + "/" + std::to_string(with) + "/" +
                       std::to_string(AmountOf(p, presence, EFFECT_INDEX_0));
            }

            std::string m_frost;
            std::string m_unholy;
            bool m_staged = true;
            bool m_power = true;
        };
    }

    void RegisterDeathKnightPresenceTalentLearnedScenarios(Runner& r)
    {
        r.Register(new DeathKnightPresenceTalentLearned());
    }
}
