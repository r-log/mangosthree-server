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
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitCombat.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightRuneStrikeWindow.cpp
 * @brief The scenario of when Rune Strike may be cast: in Blood Presence, and after a dodge (2362).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2362 `deathknight-rune-strike-window`: a two-hander and Rune Strike (56815) cast at the Camel as from the
         * spellbook, 100 runic power and no cooldown before each cast. The defense aura state is never set by hand: a
         * dodge is the Camel's white swing at him forced to a dodge. Each value is the cast check's answer: `yes` (no
         * refusal and the strike's damage line), or the refusal. `blood` in Blood Presence without a dodge; `kept` in
         * Blood Presence 11 s after a dodge; `frost` in Frost Presence; `dodge` right after a dodge in Frost Presence;
         * `later` 9 s after it; `ended` 10.5 s after it; `swap` in Frost Presence, cast over Blood Presence 2 s after
         * a dodge in it.
         *
         * OK at `blood=yes,kept=yes,frost=caster-aurastate,dodge=yes,later=yes,ended=caster-aurastate,swap=yes`: Blood
         * Presence gives the state Rune Strike asks for as long as it stands, and in another presence a dodge gives it
         * for 10 s, which a change of presence does not cut short.
         */
        class DeathKnightRuneStrikeWindow : public DeathKnightProofScenario
        {
        public:
            DeathKnightRuneStrikeWindow()
                : DeathKnightProofScenario("deathknight-rune-strike-window", 2362, "runeStrikeWindow") {}

        protected:
            bool TakesDamage() const override { return true; }
            std::vector<uint32> KitSpells() const override { return { kRuneStrike }; }

            void AfterStage(Player& p) override
            {
                m_armed = GiveTwoHander(p) != NULL;
            }

            /// Waits of 1 s, but for the one that makes the time from the dodge in Frost Presence to `ended` 10.5 s.
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    uint32 const ms = k == kBeforeEnded ? 500 : 1000;
                    steps.push_back(WaitRead(ms, ms / 2));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 56815: 72 fields, fnv dfcfcfb5
{ 56815, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 180 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 66217: 72 fields, fnv dfcfcfb5
{ 66217, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 180 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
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
                });
            }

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
                switch (k)
                {
                    case 0:
                        m_presences = EnterPresence(*p, kBloodPresence);
                        m_blood = Strike(k, *p, *camel);
                        Dodge(*p, *camel);
                        break;
                    case kKept:
                        m_kept = Strike(k, *p, *camel);
                        break;
                    case kFrost:
                        m_presences = SwapPresence(*p, kFrostPresence) && PresencesOf(*p) == "frost" && m_presences;
                        m_frost = Strike(k, *p, *camel);
                        break;
                    case kDodge:
                        Dodge(*p, *camel);
                        m_dodge = Strike(k, *p, *camel);
                        break;
                    case kLater:
                        m_later = Strike(k, *p, *camel);
                        break;
                    case kEnded:
                        m_ended = Strike(k, *p, *camel);
                        break;
                    case kBloodDodge:
                        m_presences = SwapPresence(*p, kBloodPresence) && PresencesOf(*p) == "blood" && m_presences;
                        Dodge(*p, *camel);
                        break;
                    case kSwap:
                        m_presences = SwapPresence(*p, kFrostPresence) && PresencesOf(*p) == "frost" && m_presences;
                        m_swap = Strike(k, *p, *camel);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (!m_armed || !m_presences || m_dodges != kDodges)
                {
                    return "INVALID(his two-hander, a presence or a forced dodge did not hold)";
                }
                std::string const value = "blood=" + m_blood + ",kept=" + m_kept + ",frost=" + m_frost + ",dodge=" +
                                          m_dodge + ",later=" + m_later + ",ended=" + m_ended + ",swap=" + m_swap;
                bool const ok = value == "blood=yes,kept=yes,frost=caster-aurastate,dodge=yes,later=yes,"
                                         "ended=caster-aurastate,swap=yes";
                std::string const detail = "Rune Strike is usable in Blood Presence, and for 10 s after a dodge in "
                                           "another presence";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRuneStrike = 56815;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kRunicPower = 1000;        ///< 100, in tenths
            /// The steps with an act, each 1 s after the one before it, step kBeforeEnded's 0.5 s apart.
            static constexpr uint32 kKept = 11;                ///< 11 s after the dodge in Blood Presence
            static constexpr uint32 kFrost = 12;
            static constexpr uint32 kDodge = 13;               ///< the dodge in Frost Presence
            static constexpr uint32 kLater = kDodge + 9;       ///< 9 s after it
            static constexpr uint32 kBeforeEnded = kLater + 1;
            static constexpr uint32 kEnded = kLater + 2;       ///< 10.5 s after it
            static constexpr uint32 kBloodDodge = kEnded + 1;  ///< the dodge in Blood Presence
            static constexpr uint32 kSwap = kBloodDodge + 2;   ///< 2 s after it
            static constexpr uint32 kSteps = kSwap + 1;
            static constexpr uint32 kDodges = 3;

            /// The Camel's white swing at him forced to a dodge; counted when the roll took it.
            void Dodge(Player& p, Creature& camel)
            {
                DropForced();
                Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Dodge);
                camel.Combat().AttackerStateUpdate(&p);
                m_dodges += ForcedOutcomes::Pending() == 0 ? 1 : 0;
                DropForced();
            }

            /// Rune Strike cast in step k: `yes` when the cast was taken and hit, else the refusal.
            std::string Strike(uint32 k, Player& p, Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                ReadyCast(p, kRuneStrike);
                SetRunicPower(p, kRunicPower);
                size_t const from = m_rec.Packets().size();
                ForceCleanHit(p);
                uint32 const cast = CastAsHandler(&p, kRuneStrike, &camel, uint8(k + 1));
                DropForced();
                p.Combat().AttackStop();
                std::string answer = "uncast";
                if (cast)
                {
                    int32 const result = CastFailedResult(k, kRuneStrike);
                    answer = result >= 0 ? RefusalName(result)
                                         : HitsSince(m_rec, from, kRuneStrike) ? "yes" : "unlanded";
                }
                m_rec.Note("Rune Strike: " + answer);
                return answer;
            }

            std::string m_blood, m_kept, m_frost, m_dodge, m_later, m_ended, m_swap;
            uint32 m_dodges = 0;
            bool m_armed = false;
            bool m_presences = false;
        };
    }

    void RegisterDeathKnightRuneStrikeWindowScenarios(Runner& r)
    {
        r.Register(new DeathKnightRuneStrikeWindow());
    }
}
