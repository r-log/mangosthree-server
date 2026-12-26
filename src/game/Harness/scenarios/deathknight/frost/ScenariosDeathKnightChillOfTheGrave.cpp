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
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightChillOfTheGrave.cpp
 * @brief Chill of the Grave's runic power (2294), and in Frost Presence (2359).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario stages (Spell.dbc).
        constexpr uint32 kChillOfTheGraveRank1 = 49149;
        constexpr uint32 kChillOfTheGraveRank2 = 50115;
        constexpr uint32 kObliterate = 49020;
        constexpr uint32 kHowlingBlast = 49184;
        constexpr uint32 kChainsOfIce = 45524;
        constexpr uint32 kIcyTouch = 45477;
        constexpr uint32 kPlagueStrike = 45462;

        // --- 2294 --------------------------------------------------------------------------------------------------

        /**
         * S2294 `deathknight-chill-of-the-grave`: rank 2 (50115), no presence, a two-hander, three Camels. Each cast
         * starts with no runic power and is read as the runic power held after it, in tenths: the runes' own gain and
         * the talent's. `oblit`, `howling` (on all three Camels), `chains`, `icy`, `plague`; `missed`: an Obliterate
         * that is parried; `rank1`: an Icy Touch with rank 1 (49149) in place of rank 2.
         */
        class DeathKnightChillOfTheGrave : public DeathKnightProofScenario
        {
        public:
            DeathKnightChillOfTheGrave()
                : DeathKnightProofScenario("deathknight-chill-of-the-grave", 2294, "chillOfTheGrave") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kChillOfTheGraveRank2, kObliterate, kHowlingBlast, kChainsOfIce, kIcyTouch, kPlagueStrike };
            }

            /// A Camel on each side of the first, within Howling Blast's reach.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kSideYards }, { 0.0f, -kSideYards } };
            }

            bool TakesDamage() const override { return true; }      // an avoided strike still draws the Camel

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49149: 26 fields, fnv c0f19b59
{ 49149, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.EffectTriggerSpell", 50480 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50115: 26 fields, fnv dc00af51
{ 50115, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.EffectTriggerSpell", 50480 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50480: 26 fields, fnv 3ed98dac
{ 50480, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49184: 72 fields, fnv e5f57413
{ 49184, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 197 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 17 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.EffectIndex", 2 } } },
// 45524: 72 fields, fnv de508580
{ 45524, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45477: 49 fields, fnv 9456ea33
{ 45477, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                for (ObjectGuid const& guid : st.targets)
                {
                    if (Creature* target = Get(guid))
                    {
                        target->SetMaxHealth(kCamelHealth);
                        target->SetHealth(kCamelHealth);
                    }
                }
                m_armed = GiveTwoHander(*p) != NULL;
                m_holds = p->Auras().HasAura(kChillOfTheGraveRank2);
                m_oblit = Melee(*p, *camel, kObliterate, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                m_howling = Magic(*p, *camel, kHowlingBlast);
                m_howled = HitLinesSince(m_rec, from, { kHowlingBlast }).size();
                m_chains = Magic(*p, *camel, kChainsOfIce);
                m_icy = Magic(*p, *camel, kIcyTouch);
                m_plague = Melee(*p, *camel, kPlagueStrike, Combat::ForcedOutcome::Hit);
                m_missed = Melee(*p, *camel, kObliterate, Combat::ForcedOutcome::Parry);
                p->Auras().RemoveAurasDueToSpell(kChillOfTheGraveRank2);
                p->CastSpell(p, kChillOfTheGraveRank1, true);
                m_rank1 = Magic(*p, *camel, kIcyTouch);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds || !m_cast || m_howled != 3)
                {
                    return "INVALID(the two-hander or Chill of the Grave did not hold, a cast was refused, or Howling "
                           "Blast did not hit three Camels)";
                }
                std::string const value = "oblit=" + std::to_string(m_oblit) + ",howling=" +
                                          std::to_string(m_howling) + ",chains=" + std::to_string(m_chains) +
                                          ",icy=" + std::to_string(m_icy) + ",plague=" + std::to_string(m_plague) +
                                          ",missed=" + std::to_string(m_missed) + ",rank1=" + std::to_string(m_rank1);
                bool const ok = value == "oblit=300,howling=200,chains=200,icy=200,plague=100,missed=0,rank1=150";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a landed Obliterate, Howling Blast, Chains of Ice or Icy Touch gives the talent's runic power "
                       "once, Plague Strike and a parried strike none)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr float kSideYards = 4.0f;
            static constexpr uint32 kCamels = 3;

            /// One melee-class `spell` with `hit` from no runic power; the runic power held after it.
            uint32 Melee(Player& p, Creature& camel, uint32 spell, Combat::ForcedOutcome hit)
            {
                ReadyCast(p, spell);
                SetRunicPower(p, 0);
                ArmStrike(p, hit);
                return Cast(p, camel, spell);
            }

            /// One magic-class `spell` that hits, from no runic power; the runic power held after it.
            uint32 Magic(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                SetRunicPower(p, 0);
                DropForced();
                for (uint32 n = 0; n < kCamels; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                }
                return Cast(p, camel, spell);
            }

            uint32 Cast(Player& p, Creature& camel, uint32 spell)
            {
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                DropForced();
                m_cast = m_cast && CastsSince(m_rec, from, p, spell) == 1;
                return RunicPower(p);
            }

            size_t m_howled = 0;
            uint32 m_oblit = 0;
            uint32 m_howling = 0;
            uint32 m_chains = 0;
            uint32 m_icy = 0;
            uint32 m_plague = 0;
            uint32 m_missed = 0;
            uint32 m_rank1 = 0;
            bool m_cast = true;
            bool m_holds = false;
            bool m_armed = false;
        };

        // --- 2359 --------------------------------------------------------------------------------------------------

        /**
         * S2359 `deathknight-chill-of-the-grave-presence`: rank 2 (50115), Frost Presence, a two-hander. The runic
         * power held after an Icy Touch and after an Obliterate, each from none, in tenths. A guard, OK on both: the
         * presence raises the runes' gain (aura 329) and, by its modifier on 50480, the talent's 10 to 11, each by 10
         * percent.
         */
        class DeathKnightChillOfTheGravePresence : public DeathKnightProofScenario
        {
        public:
            DeathKnightChillOfTheGravePresence()
                : DeathKnightProofScenario("deathknight-chill-of-the-grave-presence", 2359, "chillOfTheGravePresence")
            {
            }

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kChillOfTheGraveRank2, kObliterate, kIcyTouch, kFrostPresence };
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 48266: 72 fields, fnv 175894d5
{ 48266, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 329 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 8 }, { "eff2.EffectSpellClassMask.Flags2", 32768 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50115: 26 fields, fnv dc00af51
{ 50115, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.EffectTriggerSpell", 50480 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50480: 26 fields, fnv 3ed98dac
{ 50480, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45477: 49 fields, fnv 9456ea33
{ 45477, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 1 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_staged = GiveTwoHander(*p) != NULL && p->Auras().HasAura(kChillOfTheGraveRank2) &&
                           EnterPresence(*p, kFrostPresence);

                ReadyCast(*p, kIcyTouch);
                SetRunicPower(*p, 0);
                DropForced();
                Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(*p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                m_icy = Cast(*p, *camel, kIcyTouch);

                ReadyCast(*p, kObliterate);
                SetRunicPower(*p, 0);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                m_oblit = Cast(*p, *camel, kObliterate);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || !m_cast)
                {
                    return "INVALID(the two-hander, Chill of the Grave or Frost Presence did not hold, or a cast was "
                           "refused)";
                }
                std::string const value = "icy=" + std::to_string(m_icy) + ",oblit=" + std::to_string(m_oblit);
                return value + (value == "icy=220,oblit=330" ? "(OK: " : "(BUG: ") +
                       "Frost Presence raises the runes' runic power and Chill of the Grave's by 10 percent)";
            }

        private:
            uint32 Cast(Player& p, Creature& camel, uint32 spell)
            {
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                DropForced();
                p.Combat().AttackStop();
                m_cast = m_cast && CastsSince(m_rec, from, p, spell) == 1;
                return RunicPower(p);
            }

            static constexpr uint32 kStepMs = 1500;

            uint32 m_icy = 0;
            uint32 m_oblit = 0;
            bool m_cast = true;
            bool m_staged = false;
        };
    }

    void RegisterDeathKnightChillOfTheGraveScenarios(Runner& r)
    {
        r.Register(new DeathKnightChillOfTheGrave());
        r.Register(new DeathKnightChillOfTheGravePresence());
    }
}
