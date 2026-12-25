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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightTierThirteen.cpp
 * @brief The tier 13 bonuses: two pieces 105609 (2307) and four pieces 105646 (2308).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenarios stage (Spell.dbc).
        constexpr uint32 kTwoPieces = 105609;
        constexpr uint32 kFourPieces = 105646;
        constexpr uint32 kRunicMastery = 105647;
        constexpr uint32 kRime = 59057;
        constexpr uint32 kFreezingFog = 59052;
        constexpr uint32 kObliterate = 49020;
        constexpr uint32 kHowlingBlast = 49184;
        constexpr uint32 kFrostStrike = 49143;
        constexpr uint32 kRunicEmpowerment = 81229;
        constexpr uint32 kRunicCorruption = 51462;

        // --- 2307 --------------------------------------------------------------------------------------------------

        /**
         * S2307 `deathknight-tier-thirteen-two`: a two-hander, Rime 59057 and the set bonus 105609 put on him by a
         * triggered cast. Each Obliterate hits with Rime's roll forced; the charges of Freezing Fog 59052 are read.
         *  - `landed`: with the set's roll forced to land, the charges after the Obliterate and after each of two
         *    Howling Blasts;
         *  - `failed`: from no Freezing Fog, the set's roll forced to fail;
         *  - `renewed`: a landed proc over the one charge left, then a failed one over the two.
         */
        class DeathKnightTierThirteenTwo : public DeathKnightProofScenario
        {
        public:
            DeathKnightTierThirteenTwo()
                : DeathKnightProofScenario("deathknight-tier-thirteen-two", 2307, "tierThirteenTwo") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kObliterate, kHowlingBlast, kRime }; }

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 105609: 49 fields, fnv 757b1ad1
{ 105609, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 59057: 26 fields, fnv a82c8b1a
{ 59057, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 59052 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59052: 26 fields, fnv 83b9edb3
{ 59052, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934594 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49184: 72 fields, fnv e5f57413
{ 49184, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 197 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 17 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                p->CastSpell(p, kTwoPieces, true);
                m_holds = p->Auras().HasAura(kTwoPieces) && p->Auras().HasAura(kRime);

                p->Auras().RemoveAurasDueToSpell(kFreezingFog);
                int64 const first = Proc(*p, *camel, true);
                int64 const second = Blast(*p, *camel);
                int64 const third = Blast(*p, *camel);
                m_landed = { first, second, third };

                p->Auras().RemoveAurasDueToSpell(kFreezingFog);
                m_failed = Proc(*p, *camel, false);

                int64 const overOne = Proc(*p, *camel, true);
                int64 const overTwo = Proc(*p, *camel, false);
                m_renewed = { overOne, overTwo };
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds)
                {
                    return "INVALID(the two-hander, Rime or the set bonus did not hold)";
                }
                std::string const value = "landed=" + Slashed(m_landed) + ",failed=" + std::to_string(m_failed) +
                                          ",renewed=" + Slashed(m_renewed);
                return value + (value == "landed=2/1/0,failed=1,renewed=2/1" ? "(OK: " : "(BUG: ") +
                       "a new Freezing Fog holds two charges when the set's roll lands, else one, and each cast uses "
                       "one)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            static int64 Charges(Player& p)
            {
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kFreezingFog);
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// One Obliterate that hits, Rime landing and the set's roll `lands`; the charges after it.
            int64 Proc(Player& p, Creature& camel, bool lands)
            {
                ReadyCast(p, kObliterate);
                camel.SetHealth(camel.GetMaxHealth());
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                DropForcedProcs();
                ForceProcs(p, kRime, true);
                ForceProc(p, kTwoPieces, lands);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kObliterate, false);
                return CastsSince(m_rec, from, p, kObliterate) ? Charges(p) : -1;
            }

            /// One Howling Blast that hits; the charges after it.
            int64 Blast(Player& p, Creature& camel)
            {
                ReadyCast(p, kHowlingBlast);
                camel.SetHealth(camel.GetMaxHealth());
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kHowlingBlast, false);
                return CastsSince(m_rec, from, p, kHowlingBlast) ? Charges(p) : -1;
            }

            std::vector<int64> m_landed;
            std::vector<int64> m_renewed;
            int64 m_failed = -2;
            bool m_armed = false;
            bool m_holds = false;
        };

        // --- 2308 --------------------------------------------------------------------------------------------------

        /**
         * S2308 `deathknight-tier-thirteen-four`: a two-hander, Runic Empowerment 81229, the set bonus 105646 put on
         * him by a triggered cast. Three Frost Strikes that hit, Runic Empowerment and the set's roll forced to land;
         * the word says whether Runic Mastery 105647 is held after each:
         *  - `empower`: both frost runes spent, so a rune is readied;
         *  - `none`: one frost rune spent, so no rune waits;
         *  - `corrupt`: with Runic Corruption 51462.
         * `asked` counts the set's rolls of each. The forced-roll seam is not told a roll's chance, so the two chances
         * are pinned by the unit tests.
         */
        class DeathKnightTierThirteenFour : public DeathKnightProofScenario
        {
        public:
            DeathKnightTierThirteenFour()
                : DeathKnightProofScenario("deathknight-tier-thirteen-four", 2308, "tierThirteenFour") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kFrostStrike, kRunicEmpowerment }; }

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 105646: 49 fields, fnv 0aad43f1
{ 105646, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 105647: 26 fields, fnv a378407a
{ 105647, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 189 }, { "eff0.EffectBasePoints", 710 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49143: 49 fields, fnv f6964980
{ 49143, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 87 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51462: 49 fields, fnv bb87cbe0
{ 51462, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51460: 49 fields, fnv 7864d324
{ 51460, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 319 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectMiscValue_1", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                p->CastSpell(p, kFourPieces, true);
                m_holds = p->Auras().HasAura(kFourPieces) && p->Auras().HasAura(kRunicEmpowerment);
                m_empower = Strike(*p, *camel, true);
                m_none = Strike(*p, *camel, false);
                p->CastSpell(p, kRunicCorruption, true);
                m_talent = p->Auras().HasAura(kRunicCorruption);
                m_corrupt = Strike(*p, *camel, true);
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds || !m_talent)
                {
                    return "INVALID(the two-hander or an aura did not hold)";
                }
                std::string const value = "empower=" + m_empower + ",none=" + m_none + ",corrupt=" + m_corrupt +
                                          ",asked=" + Slashed(m_asked);
                return value + (value == "empower=yes,none=no,corrupt=yes,asked=1/0/1" ? "(OK: " : "(BUG: ") +
                       "Runic Mastery is rolled when Runic Empowerment readied a rune or Runic Corruption answered it)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            /// Slot 4 spent, and slot 5 too when `both`, then one Frost Strike that hits; whether he holds Runic
            /// Mastery after it. The set's rolls it asked go to m_asked.
            std::string Strike(Player& p, Creature& camel, bool both)
            {
                p.Auras().RemoveAurasDueToSpell(kRunicMastery);
                ReadyAgain(p, kFrostStrike);
                ReadyRunes(p);
                SetRune(p, 4, RUNE_FROST, kRuneMs);
                SetRune(p, 5, RUNE_FROST, both ? kRuneMs : 0);
                SetRunicPower(p, 1000);
                camel.SetHealth(camel.GetMaxHealth());
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                DropForcedProcs();
                ForceProcs(p, kRunicEmpowerment, true);
                ForceProc(p, kFourPieces, true);
                size_t const logged = ForcedProcs::LogSize();
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kFrostStrike, false);

                int64 asked = 0;
                for (ForcedProcs::Asked const& ask : ForcedProcs::LogFrom(logged))
                {
                    asked += ask.aura == kFourPieces ? 1 : 0;
                }
                m_asked.push_back(asked);
                return CastsSince(m_rec, from, p, kFrostStrike) ? Word(p.Auras().HasAura(kRunicMastery)) : "refused";
            }

            std::vector<int64> m_asked;
            std::string m_empower;
            std::string m_none;
            std::string m_corrupt;
            bool m_armed = false;
            bool m_holds = false;
            bool m_talent = false;
        };
    }

    void RegisterDeathKnightTierThirteenScenarios(Runner& r)
    {
        r.Register(new DeathKnightTierThirteenTwo());
        r.Register(new DeathKnightTierThirteenFour());
    }
}
