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

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightBloodSetBonuses.cpp
 * @brief The Blood set bonuses of tiers 8, 12 and 13 (2328 to 2332).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenarios below stage (Spell.dbc).
        constexpr uint32 kAntiMagicShell = 48707;
        constexpr uint32 kTierEightFour = 64745;
        constexpr uint32 kTierEightGuard = 64748;
        constexpr uint32 kTierTwelveTwo = 98956;
        constexpr uint32 kBurningBlood = 98957;
        constexpr uint32 kTierTwelveFour = 98966;
        constexpr uint32 kFlamingRuneWeapon = 101162;
        constexpr uint32 kRuneWeaponParry = 81256;
        constexpr uint32 kTierThirteenTwo = 105552;
        constexpr uint32 kKissOfDeath = 105582;
        constexpr uint32 kTierThirteenFour = 105587;
        constexpr uint32 kVampiricBrood = 105588;
        constexpr uint32 kVampiricBlood = 55233;
        constexpr uint32 kVampiricBloodGlyph = 58676;
        constexpr uint32 kHeartStrike = 55050;
        constexpr uint32 kDeathStrike = 49998;
        constexpr uint32 kRuneStrike = 56815;
        constexpr uint32 kBloodBoil = 48721;

        // --- 2328 --------------------------------------------------------------------------------------------------

        /**
         * S2328 `deathknight-tier8-shell`: Anti-Magic Shell cast `without` the four piece bonus 64745 and `with` it;
         * the amount and the seconds of 64748 after each cast.
         */
        class DeathKnightTierEightShell : public DeathKnightProofScenario
        {
        public:
            DeathKnightTierEightShell()
                : DeathKnightProofScenario("deathknight-tier8-shell", 2328, "deathknightTierEightShell") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kAntiMagicShell }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 48707: 49 fields, fnv 52cb22f8
{ 48707, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 267 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 64745: 26 fields, fnv 901d8bf1
{ 64745, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.EffectTriggerSpell", 64748 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 64748: 49 fields, fnv 46bb109b
{ 64748, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", -10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 16777829 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_without = Shell(*p);
                p->CastSpell(p, kTierEightFour, true);
                m_holds = p->Auras().HasAura(kTierEightFour);
                m_with = Shell(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_holds || !m_shelled)
                {
                    return "INVALID(the set bonus or the shell did not hold)";
                }
                std::string const value = "without=" + m_without + ",with=" + m_with;
                return value + (value == "without=none,with=-10/5" ? "(OK: " : "(BUG: ") +
                       "with the four pieces the shell also takes 10% off physical damage for 5 s)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kActMs = 1500;

            /// One Anti-Magic Shell; what 64748 reads after it. Both auras are taken off again.
            std::string Shell(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kTierEightGuard);
                ReadyAgain(p, kAntiMagicShell);
                p.CastSpell(&p, kAntiMagicShell, true);
                m_shelled = m_shelled && p.Auras().HasAura(kAntiMagicShell);
                std::string const read = AmountAndLeft(p, kTierEightGuard, EFFECT_INDEX_0);
                p.Auras().RemoveAurasDueToSpell(kAntiMagicShell);
                p.Auras().RemoveAurasDueToSpell(kTierEightGuard);
                return read;
            }

            std::string m_without;
            std::string m_with;
            bool m_shelled = true;
            bool m_holds = false;
        };

        // --- 2329 --------------------------------------------------------------------------------------------------

        /**
         * S2329 `deathknight-burning-blood`: a two-hander and the two piece bonus 98956; Burning Blood 98957 is taken
         * off the Camel before each read.
         *  - `starts`: whether it is on the Camel after a white swing, a Death Strike, a Heart Strike and a Rune
         *    Strike that hit;
         *  - `heart`: Heart Strike on a Camel with Burning Blood and none, one and two diseases of his own, in percent
         *    of one on a clean Camel;
         *  - `boil`: whether Blood Boil has its disease bonus with Burning Blood alone (eight casts against eight, his
         *    attack power staged to 10000, where the bonus is 445);
         *  - `trauma`: whether an arms warrior's Trauma 46857 stays on the Camel when Burning Blood lands.
         */
        class DeathKnightBurningBlood : public DeathKnightProofScenario
        {
        public:
            DeathKnightBurningBlood()
                : DeathKnightProofScenario("deathknight-burning-blood", 2329, "deathknightBurningBlood") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kHeartStrike, kDeathStrike, kRuneStrike, kBloodBoil };
            }

            bool Heals() const override { return true; }            // Death Strike

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 98956: 26 fields, fnv 1fdcdd95
{ 98956, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.EffectTriggerSpell", 98957 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46857: 26 fields, fnv 356a9ab8
{ 46857, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98957: 26 fields, fnv 77dd8a55
{ 98957, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49998: 72 fields, fnv 7d397963
{ 49998, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 112 }, { "eff0.EffectChainAmplitude", 1101004800 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45470: 26 fields, fnv a24523ad
{ 45470, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 630 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55050: 72 fields, fnv 700d6d62
{ 55050, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1061158912 }, { "eff0.EffectChainTargets", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 175 }, { "eff1.EffectChainAmplitude", 1061158912 }, { "eff1.EffectChainTargets", 3 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 56815: 72 fields, fnv dfcfcfb5
{ 56815, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 180 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 48721: 26 fields, fnv 81296252
{ 48721, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                p->CastSpell(p, kTierTwelveTwo, true);
                m_holds = p->Auras().HasAura(kTierTwelveTwo);

                m_starts = Swing(*p, *camel);
                for (uint32 spell : { kDeathStrike, kHeartStrike, kRuneStrike })
                {
                    m_starts += "/" + Started(*p, *camel, spell);
                }

                int64 const clean = Heart(*p, *camel, false, 0);
                std::vector<int64> heart;
                for (uint32 diseases = 0; diseases < 3; ++diseases)
                {
                    int64 const damage = Heart(*p, *camel, true, diseases);
                    heart.push_back(clean > 0 ? (damage * 100 + clean / 2) / clean : -1);
                    m_rec.Note("Heart Strike with Burning Blood and " + U(diseases) + " diseases: " +
                               std::to_string(damage) + ", clean " + std::to_string(clean));
                }
                m_heart = Slashed(heart);

                p->HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE,
                                      float(kAttackPower) - p->GetTotalAttackPowerValue(BASE_ATTACK), true);
                int64 plain = 0;
                int64 burning = 0;
                for (uint32 n = 0; n < kBoils; ++n)
                {
                    plain += Boil(*p, *camel, false);
                }
                for (uint32 n = 0; n < kBoils; ++n)
                {
                    burning += Boil(*p, *camel, true);
                }
                int64 const extra = (burning - plain) / int64(kBoils);
                m_rec.Note("Blood Boil gains " + std::to_string(extra) + " with Burning Blood alone");
                m_boil = Word(extra >= kBoilBonusSeen);
                Clean(*camel);

                DropForced();
                Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kTrauma, true);
                m_put = m_put && camel->Auras().HasAura(kTrauma);
                Burn(*p, *camel);
                m_trauma = Word(camel->Auras().HasAura(kTrauma));
                camel->Auras().RemoveAurasDueToSpell(kTrauma);
                Clean(*camel);
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_hands || !m_holds || !m_put)
                {
                    return "INVALID(the two-hander, the set bonus, Burning Blood or Trauma did not hold)";
                }
                std::string const value = "starts=" + m_starts + ",heart=" + m_heart + ",boil=" + m_boil +
                                          ",trauma=" + m_trauma;
                bool const ok = value == "starts=yes/yes/yes/yes,heart=130/130/130,boil=no,trauma=yes";
                return value + (ok ? "(OK: " : "(BUG: ") + "every landed melee attack burns, and the burn counts as "
                       "two diseases for his strikes, not for Blood Boil, and leaves Trauma)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kTrauma = 46857;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kAttackPower = 10000;
            static constexpr uint32 kBoils = 8;
            static constexpr int64 kBoilBonusSeen = 220;    ///< half of 95 + 0.035 attack power

            static void Clean(Creature& camel)
            {
                for (uint32 spell : { kBurningBlood, kBloodPlague, kFrostFever })
                {
                    camel.Auras().RemoveAurasDueToSpell(spell);
                }
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
            }

            /// A white swing that hits, the roll of the burn's own hit armed too.
            std::string Swing(Player& p, Creature& camel)
            {
                Clean(camel);
                DropForced();
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                StrikeAt(p, &camel);
                DropForced();
                return Word(camel.Auras().HasAura(kBurningBlood));
            }

            /// One strike `spell` that hits, cast as his client casts it, so that it procs.
            std::string Started(Player& p, Creature& camel, uint32 spell)
            {
                Clean(camel);
                ReadyCast(p, spell);
                SetRunicPower(p, 1000);
                p.Auras().ModifyAuraState(AURA_STATE_DEFENSE, true);    // Rune Strike asks for it
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);     // the burn's own
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                DropForced();
                p.Combat().AttackStop();
                return CastsSince(m_rec, from, p, spell) ? Word(camel.Auras().HasAura(kBurningBlood)) : "refused";
            }

            /// What a Heart Strike takes from the Camel holding Burning Blood or not and `diseases` of his own.
            int64 Heart(Player& p, Creature& camel, bool burning, uint32 diseases)
            {
                Clean(camel);
                if (diseases == 1)
                {
                    DropForced();
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&camel, kBloodPlague, true);
                }
                else if (diseases == 2)
                {
                    PutDiseases(p, camel);
                }
                if (burning)
                {
                    Burn(p, camel);
                }
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
                HoldWeaponDamage(p);
                ReadyCast(p, kHeartStrike);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kHeartStrike, true);
                DropForced();
                p.Combat().AttackStop();
                return int64(kCamelHealth) - int64(camel.GetHealth());
            }

            void Burn(Player& p, Creature& camel)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kBurningBlood, true);
                DropForced();
                m_put = m_put && camel.Auras().GetSpellAuraHolder(kBurningBlood, p.GetObjectGuid()) != NULL;
            }

            /// One Blood Boil with no crit and no resist: what the Camel lost.
            int64 Boil(Player& p, Creature& camel, bool burning)
            {
                Clean(camel);
                if (burning)
                {
                    Burn(p, camel);
                }
                camel.SetHealth(kCamelHealth);
                ReadyCast(p, kBloodBoil);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                p.CastSpell(&p, kBloodBoil, true);
                DropForced();
                p.Combat().AttackStop();
                return int64(kCamelHealth) - int64(camel.GetHealth());
            }

            std::string m_starts;
            std::string m_heart;
            std::string m_boil;
            std::string m_trauma;
            bool m_hands = false;
            bool m_holds = false;
            bool m_put = true;
        };

        // --- 2330 --------------------------------------------------------------------------------------------------

        /**
         * S2330 `deathknight-flaming-rune-weapon`: Dancing Rune Weapon's parry 81256 put on him by a triggered cast,
         * and Flaming Rune Weapon 101162's amount after it ends: `without` the four piece bonus 98966 when it runs
         * out, then with the bonus `end` when it runs out and `cancel` when it is cancelled.
         */
        class DeathKnightFlamingRuneWeapon : public DeathKnightProofScenario
        {
        public:
            DeathKnightFlamingRuneWeapon()
                : DeathKnightProofScenario("deathknight-flaming-rune-weapon", 2330, "deathknightFlamingRuneWeapon") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kRunMs, kReadMs), WaitRead(kRunMs, kReadMs), Wait(kActMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 81256: 49 fields, fnv 2ead2985
{ 81256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 47 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 98966: 26 fields, fnv 7328cc68
{ 98966, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags2", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 101162: 26 fields, fnv eba11ea0
{ 101162, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 47 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectRadiusIndex_0", 11 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k < 2)
                    {
                        m_ran = m_ran && !p->Auras().HasAura(kRuneWeaponParry);
                        m_read[k] = Flaming(*p);
                    }
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kFlamingRuneWeapon);
                if (k == 1)
                {
                    p->CastSpell(p, kTierTwelveFour, true);
                    m_holds = p->Auras().HasAura(kTierTwelveFour);
                }
                p->CastSpell(p, kRuneWeaponParry, true);
                m_parry = m_parry && p->Auras().HasAura(kRuneWeaponParry);
                if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpellByCancel(kRuneWeaponParry);
                    m_read[k] = Flaming(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_holds || !m_parry || !m_ran)
                {
                    return "INVALID(the set bonus or the parry did not hold, or the parry did not run out)";
                }
                std::string const value = "without=" + m_read[0] + ",end=" + m_read[1] + ",cancel=" + m_read[2];
                return value + (value == "without=none,end=15,cancel=15" ? "(OK: " : "(BUG: ") +
                       "with the four pieces the end of Dancing Rune Weapon gives 15% parry)";
            }

        private:
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kReadMs = 13000;    ///< after the 12 s of the parry
            static constexpr uint32 kRunMs = 14000;

            static std::string Flaming(Player& p)
            {
                return p.Auras().HasAura(kFlamingRuneWeapon)
                           ? std::to_string(AmountOf(p, kFlamingRuneWeapon, EFFECT_INDEX_0))
                           : "none";
            }

            std::string m_read[kSteps];
            bool m_holds = false;
            bool m_parry = true;
            bool m_ran = true;
        };

        // --- 2331 --------------------------------------------------------------------------------------------------

        /**
         * S2331 `deathknight-kiss-of-death`: the two piece bonus 105552 and a maximum health of 100000; before each
         * step Kiss of Death 105582 is off and all runes are spent, then the Camel swings at him. The ready death
         * runes after the swing: `high` from 100000 health, `cross` from 35000, `again` from 35000, 10 s later.
         */
        class DeathKnightKissOfDeath : public DeathKnightProofScenario
        {
        public:
            DeathKnightKissOfDeath()
                : DeathKnightProofScenario("deathknight-kiss-of-death", 2331, "deathknightKissOfDeath") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kLaterMs), Wait(kActMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 105552: 49 fields, fnv 0c0ad4e8
{ 105552, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.EffectTriggerSpell", 105582 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 45 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 105582: 49 fields, fnv 3db51b8f
{ 105582, { { "eff0.present", 1 }, { "eff0.Effect", 146 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 249 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    p->CastSpell(p, kTierThirteenTwo, true);
                    m_holds = p->Auras().HasAura(kTierThirteenTwo);
                }
                p->Auras().RemoveAurasDueToSpell(kKissOfDeath);
                ReadyRunes(*p);
                SpendRunes(*p);
                p->SetMaxHealth(kMaxHealth);
                uint32 const from = k == 0 ? kMaxHealth : kLineHealth;
                CamelDamage(*camel, kBlow);
                StagedWarriorScenario::CamelSwing const swing = SwingFrom(*camel, *p, from, m_rec);
                m_swung = m_swung && swing.healthAfter < int64(from) && swing.healthAfter > 0;

                RuneRead const runes = ReadRunes(*p);
                int64 ready = 0;
                for (uint8 i = 0; i < MAX_RUNES; ++i)
                {
                    ready += runes.type[i] == RUNE_DEATH && (runes.ready & (1u << i)) ? 1 : 0;
                }
                m_ready[k] = ready;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_holds || !m_swung)
                {
                    return "INVALID(the set bonus did not hold or a swing did not take health)";
                }
                std::string const value = "high=" + std::to_string(m_ready[0]) + ",cross=" +
                                          std::to_string(m_ready[1]) + ",again=" + std::to_string(m_ready[2]);
                return value + (value == "high=0,cross=1,again=0" ? "(OK: " : "(BUG: ") +
                       "a death rune only when a hit takes him below 35% health, once in 45 s)";
            }

        private:
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kLaterMs = 10000;
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kLineHealth = 35000;
            static constexpr uint32 kBlow = 5000;

            int64 m_ready[kSteps] = { -1, -1, -1 };
            bool m_holds = false;
            bool m_swung = true;
        };

        // --- 2332 --------------------------------------------------------------------------------------------------

        /**
         * S2332 `deathknight-vampiric-brood`: the four piece bonus 105587 and a friend in his party. Vampiric Blood
         * 55233 is cast, the friend's health staged at half.
         *  - `friend`: the healing taken 105588 gives him, what his maximum health gained and what his health gained,
         *    both in percent of his maximum before;
         *  - `self`: whether the knight holds 105588;
         *  - `glyph`: the friend's with the glyph 58676 on the knight;
         *  - `twice`: whether Vampiric Blood 50 s later, its own cooldown taken off, reaches the friend again;
         *  - `again`: whether one more at once, the friend still under 105588, gives him the same points of health.
         */
        class DeathKnightVampiricBrood : public DeathKnightProofScenario
        {
        public:
            DeathKnightVampiricBrood()
                : DeathKnightProofScenario("deathknight-vampiric-brood", 2332, "deathknightVampiricBrood") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kVampiricBlood }; }

            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kLaterMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 55233: 49 fields, fnv b4ba733b
{ 55233, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 34 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58676: 49 fields, fnv 7887b3f2
{ 58676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 34359738368 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 105587: 49 fields, fnv 6b2635be
{ 105587, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 45 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 105588: 49 fields, fnv 731a6bee
{ 105588, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 34 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    m_friend = FriendCaster(CLASS_WARRIOR);
                    if (!m_friend)
                    {
                        return;
                    }
                    p->CastSpell(p, kTierThirteenFour, true);
                    m_holds = p->Auras().HasAura(kTierThirteenFour);
                    m_plain = Brood(*p, *m_friend);
                    m_self = Word(p->Auras().HasAura(kVampiricBrood));
                    PutAura(p, kVampiricBloodGlyph, p);
                    m_glyphed = p->Auras().HasAura(kVampiricBloodGlyph);
                    m_glyph = Brood(*p, *m_friend);
                    p->Auras().RemoveAurasDueToSpell(kVampiricBloodGlyph);
                    return;
                }
                if (m_friend)
                {
                    Brood(*p, *m_friend);
                    m_twice = Word(m_friend->Auras().HasAura(kVampiricBrood));
                    int64 const points = AmountOf(*m_friend, kVampiricBrood, EFFECT_INDEX_1);
                    p->Auras().RemoveAurasDueToSpell(kVampiricBlood);
                    ReadyAgain(*p, kVampiricBlood);
                    p->CastSpell(p, kVampiricBlood, true);
                    m_cast = m_cast && p->Auras().HasAura(kVampiricBlood);
                    int64 const next = AmountOf(*m_friend, kVampiricBrood, EFFECT_INDEX_1);
                    m_again = Word(points > 0 && next == points);
                    m_rec.Note("the friend's points of health: " + std::to_string(points) + ", then " +
                               std::to_string(next));
                    m_friend->Auras().RemoveAurasDueToSpell(kVampiricBrood);
                    p->Auras().RemoveAurasDueToSpell(kVampiricBlood);
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_friend || !m_holds || !m_glyphed || !m_cast)
                {
                    return "INVALID(the friend, the set bonus, the glyph or Vampiric Blood did not hold)";
                }
                std::string const value = "friend=" + m_plain + ",self=" + m_self + ",glyph=" + m_glyph +
                                          ",twice=" + m_twice + ",again=" + m_again;
                bool const ok = value == "friend=12/7/7,self=no,glyph=20/0/0,twice=yes,again=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Vampiric Blood gives his party half of what it gives him)";
            }

        private:
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kLaterMs = 50000;

            /// Vampiric Blood cast with neither aura held before; what Vampiric Brood gave the friend, or "none".
            std::string Brood(Player& p, Player& mate)
            {
                mate.Auras().RemoveAurasDueToSpell(kVampiricBrood);
                p.Auras().RemoveAurasDueToSpell(kVampiricBlood);
                int64 const maximum = int64(mate.GetMaxHealth());
                mate.SetHealth(uint32(maximum / 2));
                int64 const health = int64(mate.GetHealth());
                ReadyAgain(p, kVampiricBlood);
                p.CastSpell(&p, kVampiricBlood, true);
                m_cast = m_cast && p.Auras().HasAura(kVampiricBlood);
                if (!mate.Auras().HasAura(kVampiricBrood) || maximum <= 0)
                {
                    return "none";
                }
                auto const share = [maximum](int64 value) { return (value * 100 + maximum / 2) / maximum; };
                return Slashed({ int64(AmountOf(mate, kVampiricBrood, EFFECT_INDEX_0)),
                                 share(int64(mate.GetMaxHealth()) - maximum),
                                 share(int64(mate.GetHealth()) - health) });
            }

            Player* m_friend = NULL;
            std::string m_plain = "none";
            std::string m_self = "no";
            std::string m_glyph = "none";
            std::string m_twice = "no";
            std::string m_again = "no";
            bool m_holds = false;
            bool m_glyphed = false;
            bool m_cast = true;
        };
    }

    void RegisterDeathKnightBloodSetBonusesScenarios(Runner& r)
    {
        r.Register(new DeathKnightTierEightShell());
        r.Register(new DeathKnightBurningBlood());
        r.Register(new DeathKnightFlamingRuneWeapon());
        r.Register(new DeathKnightKissOfDeath());
        r.Register(new DeathKnightVampiricBrood());
    }
}
