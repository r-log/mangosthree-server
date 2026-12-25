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
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightThreatOfThassarian.cpp
 * @brief The scenarios of the off-hand strikes: Threat of Thassarian on the six strikes of two weapons (2290) and the
 * fixed part of an off-hand strike (2291).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenarios stage (Spell.dbc): a strike and its off-hand spell.
        constexpr uint32 kPlagueStrike = 45462;
        constexpr uint32 kBloodStrike = 45902;
        constexpr uint32 kObliterate = 49020;
        constexpr uint32 kFrostStrike = 49143;
        constexpr uint32 kDeathStrike = 49998;
        constexpr uint32 kRuneStrike = 56815;
        constexpr uint32 kPlagueOff = 66216;
        constexpr uint32 kBloodOff = 66215;
        constexpr uint32 kObliterateOff = 66198;
        constexpr uint32 kFrostOff = 66196;
        constexpr uint32 kDeathOff = 66188;
        constexpr uint32 kRuneOff = 66217;
        constexpr uint32 kThassarianRank1 = 65661;
        constexpr uint32 kThassarianRank3 = 66192;
        constexpr uint32 kNervesOfColdSteel = 50138;
        constexpr uint32 kRazorFrost = 50401;
        constexpr uint32 kBloodPlague = 55078;
        constexpr uint32 kFrostFever = 55095;

        /// The prints of both scenarios: the twelve strikes, the talents, Rune of Razorice, the disease Plague Strike
        /// puts and Death Strike's heal.
        std::vector<SpellPrint> OffHandPrints()
        {
            return DeathKnightPrints({
// 45470: 26 fields, fnv a24523ad
{ 45470, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 630 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 66216: 49 fields, fnv 11c0fd78
{ 66216, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 62 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 66215: 72 fields, fnv 1a888652
{ 66215, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 130 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 66198: 72 fields, fnv 051c2b31
{ 66198, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 124 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49143: 49 fields, fnv f6964980
{ 49143, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 87 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 66196: 49 fields, fnv ea6d69d0
{ 66196, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49998: 72 fields, fnv 7d397963
{ 49998, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 112 }, { "eff0.EffectChainAmplitude", 1101004800 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 66188: 72 fields, fnv 3afa5c24
{ 66188, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 56 }, { "eff0.EffectChainAmplitude", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 56815: 72 fields, fnv dfcfcfb5
{ 56815, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 180 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 66217: 72 fields, fnv dfcfcfb5
{ 66217, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 180 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 65661: 26 fields, fnv d8954794
{ 65661, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 66192: 49 fields, fnv 080b3ed2
{ 66192, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50138: 49 fields, fnv 7f5e6d27
{ 50138, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 122 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50401: 26 fields, fnv 91bc09f8
{ 50401, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51714: 26 fields, fnv 31f1d2fc
{ 51714, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.EffectSpellClassMask.Flags", 289497043611681794 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
        }

        // --- 2290 --------------------------------------------------------------------------------------------------

        /**
         * S2290 `deathknight-threat-of-thassarian`: a one-hander in each hand and Threat of Thassarian rank 3. In one
         * act the six strikes, each forced to land with no critical strike; then an Obliterate whose main hand is
         * parried, with Rune of Razorice on the off hand only; a landed Obliterate from no runic power; and, the talent
         * changed for rank 1, an Obliterate with its chance forced to fail and one with it forced to land.
         *
         * `threatOfThassarian`: `six=<strikes that brought one off-hand line>,first=<the hand whose line comes first at
         * Obliterate>,parried=<off-hand lines>,forge=<Razorice lines>,power=<tenths>,rank1=<failed>/<landed>`. OK
         * `six=6,first=off,parried=1,forge=1,power=200,rank1=0/1`. BUG `six=6,first=main,parried=0,forge=0,power=200`
         * where the world still holds the talent's proc row (rank1 is then drawn by a chance no seam forces), and
         * `six=0,first=main,parried=0,forge=0,power=200,rank1=0/0` where the row is gone.
         */
        class DeathKnightThreatOfThassarian : public DeathKnightProofScenario
        {
        public:
            DeathKnightThreatOfThassarian()
                : DeathKnightProofScenario("deathknight-threat-of-thassarian", 2290, "threatOfThassarian") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kThassarianRank3, kObliterate, kFrostStrike, kDeathStrike, kPlagueStrike, kBloodStrike,
                         kRuneStrike };
            }

            /// Death Strike heals him.
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { WaitRead(kEveryMs, kReadMs) }; }

            std::vector<SpellPrint> Prints() const override { return OffHandPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    p->Combat().AttackStop();
                    DropForced();
                    DropForcedProcs();
                    return;
                }
                m_geared = GiveDualWield(*p);
                m_holds = p->Auras().HasAura(kThassarianRank3);
                if (!m_geared || !m_holds)
                {
                    return;
                }
                Six(*p, *camel);
                Parried(*p, *camel);
                PowerOfObliterate(*p, *camel);
                RankOne(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_geared || !m_holds || !m_forged || !m_rankOneHeld)
                {
                    return "INVALID(the two one-handers, a rank of the talent or the runeforge did not hold)";
                }
                if (m_mainLanded != kStrikes || m_parriedMain != 0)
                {
                    return "INVALID(a strike did not land, or the parried one did)";
                }
                std::string const value = "six=" + std::to_string(m_six) + ",first=" + m_first +
                                          ",parried=" + std::to_string(m_parried) +
                                          ",forge=" + std::to_string(m_forge) + ",power=" + std::to_string(m_power) +
                                          ",rank1=" + m_rankOne;
                bool const ok = value == "six=6,first=off,parried=1,forge=1,power=200,rank1=0/1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the off hand strikes with each of the six, first and also when the main hand is parried)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 3000;
            static constexpr uint32 kReadMs = 2500;
            static constexpr uint32 kStrikes = 6;
            static constexpr uint32 kRazoriceForge = 3370;

            /// One `strike` by its own cast, ready, with runic power and the Camel whole, `main` forced on the main
            /// hand; the damage lines of the strike and of `off`, in the order sent.
            std::vector<HitLine> StrikeOnce(Player& p, Creature& camel, uint32 strike, uint32 off,
                                      Combat::ForcedOutcome main = Combat::ForcedOutcome::Hit)
            {
                ReadyCast(p, strike);
                SetRunicPower(p, 1000);
                return CastAsSet(p, camel, strike, off, main);
            }

            std::vector<HitLine> CastAsSet(Player& p, Creature& camel, uint32 strike, uint32 off,
                                           Combat::ForcedOutcome main)
            {
                camel.SetHealth(camel.GetMaxHealth());
                // Rune Strike asks for a dodge or parry of his just before.
                p.Auras().ModifyAuraState(AURA_STATE_DEFENSE, true);
                ArmBothHands(p, main);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, strike, false);
                // the off hand leaves rolls untaken
                DropForced();
                return HitLinesSince(m_rec, from, { strike, off, kRazorFrost });
            }

            static uint32 LinesOf(std::vector<HitLine> const& lines, uint32 spell)
            {
                uint32 found = 0;
                for (HitLine const& line : lines)
                {
                    found += line.spell == spell ? 1u : 0u;
                }
                return found;
            }

            void Six(Player& p, Creature& camel)
            {
                uint32 const strikes[kStrikes][2] =
                {
                    { kObliterate, kObliterateOff }, { kFrostStrike, kFrostOff }, { kDeathStrike, kDeathOff },
                    { kPlagueStrike, kPlagueOff }, { kBloodStrike, kBloodOff }, { kRuneStrike, kRuneOff }
                };
                for (auto const& pair : strikes)
                {
                    std::vector<HitLine> const lines = StrikeOnce(p, camel, pair[0], pair[1]);
                    m_mainLanded += LinesOf(lines, pair[0]) == 1 ? 1u : 0u;
                    m_six += LinesOf(lines, pair[1]) == 1 ? 1u : 0u;
                    if (pair[0] == kObliterate && !lines.empty())
                    {
                        m_first = lines.front().spell == kObliterateOff ? "off" : "main";
                    }
                }
            }

            void Parried(Player& p, Creature& camel)
            {
                m_forged = Runeforge(p, kRazoriceForge, OFF_ATTACK);
                std::vector<HitLine> const lines = StrikeOnce(p, camel, kObliterate, kObliterateOff,
                                                        Combat::ForcedOutcome::Parry);
                m_parriedMain = LinesOf(lines, kObliterate);
                m_parried = LinesOf(lines, kObliterateOff);
                m_forge = LinesOf(lines, kRazorFrost);
            }

            void PowerOfObliterate(Player& p, Creature& camel)
            {
                ReadyCast(p, kObliterate);
                SetRunicPower(p, 0);
                CastAsSet(p, camel, kObliterate, kObliterateOff, Combat::ForcedOutcome::Hit);
                m_power = RunicPower(p);
            }

            void RankOne(Player& p, Creature& camel)
            {
                p.Auras().RemoveAurasDueToSpell(kThassarianRank3);
                PutAura(&p, kThassarianRank1);
                m_rankOneHeld = p.Auras().HasAura(kThassarianRank1);
                std::string text;
                for (bool lands : { false, true })
                {
                    DropForcedProcs();
                    ForceProc(p, kThassarianRank1, lands);
                    uint32 const off = LinesOf(StrikeOnce(p, camel, kObliterate, kObliterateOff), kObliterateOff);
                    text += (text.empty() ? "" : "/") + std::to_string(off);
                }
                DropForcedProcs();
                m_rankOne = text;
            }

            std::string m_first = "none";
            std::string m_rankOne;
            uint32 m_mainLanded = 0;
            uint32 m_six = 0;
            uint32 m_parriedMain = 0;
            uint32 m_parried = 0;
            uint32 m_forge = 0;
            uint32 m_power = 0;
            bool m_geared = false;
            bool m_holds = false;
            bool m_forged = false;
            bool m_rankOneHeld = false;
        };

        // --- 2291 --------------------------------------------------------------------------------------------------

        /**
         * S2291 `deathknight-off-hand-fixed-part`: a one-hander in each hand, Nerves of Cold Steel and no Threat of
         * Thassarian. In one act the base damage of both weapons and his attack power are written to 0 and the Camel's
         * armor taken, so that a strike's damage is its fixed part alone; each strike with a fixed part and its
         * off-hand spell are then cast once, triggered, with no critical strike and no disease on the Camel.
         *
         * `offHandFixedPart`: `death=..,oblit=..,plague=..,frost=..,blood=..`, the off-hand damage in percent of the
         * main hand's, rounded down. The client's off-hand row is half the main hand's and Nerves of Cold Steel adds a
         * quarter: BUG `death=31,oblit=31,plague=31,frost=31,blood=31` (halved a second time), OK
         * `death=62,oblit=62,plague=62,frost=62,blood=62`.
         */
        class DeathKnightOffHandFixedPart : public DeathKnightProofScenario
        {
        public:
            DeathKnightOffHandFixedPart()
                : DeathKnightProofScenario("deathknight-off-hand-fixed-part", 2291, "offHandFixedPart") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kNervesOfColdSteel, kObliterate, kFrostStrike, kDeathStrike, kPlagueStrike, kBloodStrike };
            }

            /// Death Strike heals him.
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { WaitRead(kEveryMs, kReadMs) }; }

            std::vector<SpellPrint> Prints() const override { return OffHandPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    p->Combat().AttackStop();
                    DropForced();
                    return;
                }
                m_geared = GiveDualWield(*p);
                m_holds = p->Auras().HasAura(kNervesOfColdSteel);
                if (!m_geared || !m_holds)
                {
                    return;
                }
                uint32 const strikes[kPairs][2] =
                {
                    { kDeathStrike, kDeathOff }, { kObliterate, kObliterateOff }, { kPlagueStrike, kPlagueOff },
                    { kFrostStrike, kFrostOff }, { kBloodStrike, kBloodOff }
                };
                for (uint32 n = 0; n < kPairs; ++n)
                {
                    int64 const main = PlainDamage(*p, *camel, strikes[n][0]);
                    int64 const off = PlainDamage(*p, *camel, strikes[n][1]);
                    m_percent[n] = main > 0 && off > 0 ? off * 100 / main : -1;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_geared || !m_holds)
                {
                    return "INVALID(the two one-handers or Nerves of Cold Steel did not hold)";
                }
                if (m_weapon != 0)
                {
                    return "INVALID(a weapon part of " + std::to_string(m_weapon) + " stayed)";
                }
                char const* const names[kPairs] = { "death", "oblit", "plague", "frost", "blood" };
                std::string value;
                for (uint32 n = 0; n < kPairs; ++n)
                {
                    if (m_percent[n] < 0)
                    {
                        return "INVALID(a strike did not give one plain damage line)";
                    }
                    value += (value.empty() ? "" : ",") + std::string(names[n]) + "=" + std::to_string(m_percent[n]);
                }
                bool const ok = value == "death=62,oblit=62,plague=62,frost=62,blood=62";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the off hand's fixed damage is halved once, by the client's own row)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 3000;
            static constexpr uint32 kReadMs = 2500;
            static constexpr uint32 kPairs = 5;

            /// The damage of one triggered `spell` with no weapon damage, attack power, armor or disease in it; -1 when
            /// it did not give exactly one line without a critical strike.
            int64 PlainDamage(Player& p, Creature& camel, uint32 spell)
            {
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER, 0);
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                for (WeaponAttackType hand : { BASE_ATTACK, OFF_ATTACK })
                {
                    p.SetBaseWeaponDamage(hand, MINDAMAGE, 0.0f);
                    // a maximum of exactly 0 is read as 5: 0.5 is cut to 0 when the damage is drawn
                    p.SetBaseWeaponDamage(hand, MAXDAMAGE, 0.5f);
                    p.UpdateDamagePhysical(hand);
                    m_weapon += p.Combat().CalculateDamage(hand, true);
                }
                camel.Auras().RemoveAurasDueToSpell(kBloodPlague);
                camel.Auras().RemoveAurasDueToSpell(kFrostFever);
                camel.SetHealth(camel.GetMaxHealth());
                NoArmor(camel);
                ReadyCast(p, spell);                    // a triggered strike pays its runes too
                ForceCleanHit(p);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, true);
                DropForced();
                std::vector<HitLine> const lines = HitLinesSince(m_rec, from, { spell });
                return lines.size() == 1 && !lines.front().crit ? lines.front().amount : -1;
            }

            int64 m_percent[kPairs] = {};
            uint32 m_weapon = 0;
            bool m_geared = false;
            bool m_holds = false;
        };
    }

    void RegisterDeathKnightThreatOfThassarianScenarios(Runner& r)
    {
        r.Register(new DeathKnightThreatOfThassarian());
        r.Register(new DeathKnightOffHandFixedPart());
    }
}
