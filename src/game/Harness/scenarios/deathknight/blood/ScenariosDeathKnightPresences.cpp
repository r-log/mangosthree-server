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
#include "entities/unit/UnitCombat.h"

#include <cstdio>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightPresences.cpp
 * @brief The scenarios of the presences: one at a time and the runic power emptied by a new one (2240), what Improved
 * Blood (2241), Improved Frost (2242) and Improved Unholy Presence (2243) keep in each presence, and the hidden auras
 * through a death (2245). A talent rank is taught as a spell of the stage, so that it is on him before a presence is
 * entered.
 */

namespace Harness
{
    namespace
    {
        /// The prints of the three presences and the hidden auras beside them, and `extras`.
        std::vector<SpellPrint> PresencePrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
        {
            std::vector<SpellPrint> prints =
            {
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
            };
            prints.insert(prints.end(), extras.begin(), extras.end());
            return DeathKnightPrints(prints);
        }

        /// What the presence scenarios share: one wait step whose act reads everything, judged against one line.
        class DeathKnightPresenceScenario : public DeathKnightProofScenario
        {
        public:
            DeathKnightPresenceScenario(char const* name, int order, char const* ownCategory)
                : DeathKnightProofScenario(name, order, ownCategory) {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                Mark(st, k, atRead);
                if (k == 0 && !atRead && p)
                {
                    Act(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                return m_value + (m_value == Wanted() ? "(OK: " : "(BUG: ") + Rule() + ")";
            }

            /// The act: reads kept in m_value.
            virtual void Act(Player& p) = 0;
            virtual std::string Wanted() const = 0;
            virtual std::string Rule() const = 0;

            /// The amount of effect `eff` of the holder of `spell` on him; 0 when he holds none.
            static int32 Amount(Player const& p, uint32 spell, SpellEffectIndex eff)
            {
                return p.Auras().HasAura(spell) ? AmountOf(p, spell, eff) : 0;
            }

            static constexpr uint32 kActMs = 1500;

            std::string m_value;
        };

        /**
         * S2240 `deathknight-one-presence`: Blood Presence entered, 50 runic power, Frost Presence cast over it, 50
         * runic power again, Unholy Presence cast over that, 50 runic power again and Unholy Presence cast again. The
         * presences held and the runic power after each cast; the last is the same presence, which keeps the power.
         *
         * `held=<after Frost>/<after Unholy>,power=<tenths>/<tenths>,again=<tenths>`;
         * OK `held=frost/unholy,power=0/0,again=500`.
         */
        class DeathKnightOnePresence : public DeathKnightPresenceScenario
        {
        public:
            DeathKnightOnePresence()
                : DeathKnightPresenceScenario("deathknight-one-presence", 2240, "onePresence") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return PresencePrints(); }

            void Act(Player& p) override
            {
                EnterPresence(p, kBloodPresence);
                SetRunicPower(p, 500);
                SwapPresence(p, kFrostPresence);
                std::string const frost = PresencesOf(p);
                uint32 const frostPower = RunicPower(p);
                SetRunicPower(p, 500);
                SwapPresence(p, kUnholyPresence);
                std::string const unholy = PresencesOf(p);
                uint32 const unholyPower = RunicPower(p);
                SetRunicPower(p, 500);
                SwapPresence(p, kUnholyPresence);
                m_value = "held=" + frost + "/" + unholy + ",power=" + std::to_string(frostPower) + "/" +
                          std::to_string(unholyPower) + ",again=" + std::to_string(RunicPower(p));
                m_rec.Note(m_value);
            }

            std::string Wanted() const override { return "held=frost/unholy,power=0/0,again=500"; }

            std::string Rule() const override
            {
                return "one presence at a time, a new one empties the runic power and the same one keeps it";
            }
        };

        /**
         * S2241 `deathknight-improved-blood-presence`: Improved Blood Presence (50371) taught, a two-hander; each
         * presence entered alone. The amounts of 61261's two effects and of 63611's first, and the swing time in Blood
         * Presence over the swing time without a presence (63611's two haste effects cancel: only the runes speed up).
         *
         * `blood=<a>/<b>/<c>,frost=..,unholy=..,swing=<ratio>`;
         * OK `blood=-8/-6/20,frost=-4/0/0,unholy=-4/0/0,swing=1.00`.
         * The old presence code looks for the talent by family and icon, which 50365 and 50371 lack:
         * BUG `blood=-8/0/0,frost=0/0/0,unholy=0/0/0,swing=1.00` (the swing is a guard).
         */
        class DeathKnightImprovedBloodPresence : public DeathKnightPresenceScenario
        {
        public:
            DeathKnightImprovedBloodPresence()
                : DeathKnightPresenceScenario("deathknight-improved-blood-presence", 2241, "improvedBloodPresence") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { 50371 }; }

            std::vector<SpellPrint> Prints() const override
            {
                return PresencePrints({
// 50371: 72 fields, fnv e025e9ed
{ 50371, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", -6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void Act(Player& p) override
            {
                GiveTwoHander(p);
                EnterPresence(p, 0);
                float const bare = p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                EnterPresence(p, kBloodPresence);
                std::string const blood = Read(p);
                float const swing = bare > 0.0f ? p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME) / bare : 0.0f;
                EnterPresence(p, kFrostPresence);
                std::string const frost = Read(p);
                EnterPresence(p, kUnholyPresence);
                char ratio[16];
                snprintf(ratio, sizeof(ratio), "%.2f", swing);
                m_value = "blood=" + blood + ",frost=" + frost + ",unholy=" + Read(p) + ",swing=" + ratio;
                m_rec.Note(m_value);
            }

            std::string Wanted() const override
            {
                return "blood=-8/-6/20,frost=-4/0/0,unholy=-4/0/0,swing=1.00";
            }

            std::string Rule() const override
            {
                return "Blood keeps its damage reduction and adds 6% less crit and 20% rune speed; Frost and Unholy "
                       "keep 4% of the reduction";
            }

        private:
            static std::string Read(Player const& p)
            {
                return Slashed({ Amount(p, 61261, EFFECT_INDEX_0), Amount(p, 61261, EFFECT_INDEX_1),
                                 Amount(p, 63611, EFFECT_INDEX_0) });
            }
        };

        /**
         * S2242 `deathknight-improved-frost-presence`: Improved Frost Presence (50385) taught. The first effects of
         * 61261 and 63621 in Blood and Unholy, the damage effect of Frost Presence (48266), then a forced Blood Strike
         * in Unholy Presence from no runic power: what it gained.
         *
         * `blood=<a>/<b>,unholy=<a>/<b>,frost=<percent>,gain=<tenths>`; OK `blood=-8/4,unholy=0/4,frost=15,gain=104`.
         */
        class DeathKnightImprovedFrostPresence : public DeathKnightPresenceScenario
        {
        public:
            DeathKnightImprovedFrostPresence()
                : DeathKnightPresenceScenario("deathknight-improved-frost-presence", 2242, "improvedFrostPresence") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { 50385, kBloodStrike }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs), Cast(kBloodStrike, false) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return PresencePrints({
// 50385: 49 fields, fnv 61475ea1
{ 50385, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void Act(Player& p) override
            {
                EnterPresence(p, kBloodPresence);
                std::string const blood = Read(p);
                EnterPresence(p, kFrostPresence);
                int32 const damage = Amount(p, kFrostPresence, EFFECT_INDEX_0);
                EnterPresence(p, kUnholyPresence);
                m_value = "blood=" + blood + ",unholy=" + Read(p) + ",frost=" + std::to_string(damage);
                GiveTwoHander(p);
                ReadyCast(p, kBloodStrike);
                SetRunicPower(p, 0);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                m_rec.Note(m_value);
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                DeathKnightPresenceScenario::ReadOwn(st, k, atRead, p, camel);
                if (k == 1 && atRead && p)
                {
                    m_gain = RunicPower(*p);
                    m_rec.Note("runic power after the Blood Strike " + std::to_string(m_gain));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = m_value + ",gain=" + std::to_string(m_gain);
                return value + (value == Wanted() ? "(OK: " : "(BUG: ") + Rule() + ")";
            }

            std::string Wanted() const override { return "blood=-8/4,unholy=0/4,frost=15,gain=104"; }

            std::string Rule() const override
            {
                return "Frost deals 15% more, the other presences keep 4% more runic power and take no more damage";
            }

        private:
            static constexpr uint32 kBloodStrike = 45902;

            static std::string Read(Player const& p)
            {
                return Slashed({ Amount(p, 61261, EFFECT_INDEX_0), Amount(p, 63621, EFFECT_INDEX_0) });
            }

            uint32 m_gain = 0;
        };

        /**
         * S2243 `deathknight-improved-unholy-presence`: Improved Unholy Presence (50392) taught; each presence entered
         * alone. 63622's movement speed in each and the haste effect of Unholy Presence.
         *
         * `blood=<p>,frost=<p>,unholy=<p>,haste=<percent>`; OK `blood=15,frost=15,unholy=0,haste=15`.
         */
        class DeathKnightImprovedUnholyPresence : public DeathKnightPresenceScenario
        {
        public:
            DeathKnightImprovedUnholyPresence()
                : DeathKnightPresenceScenario("deathknight-improved-unholy-presence", 2243, "improvedUnholyPresence") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { 50392 }; }

            std::vector<SpellPrint> Prints() const override
            {
                return PresencePrints({
// 50392: 49 fields, fnv cdb36df2
{ 50392, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 65536 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void Act(Player& p) override
            {
                EnterPresence(p, kBloodPresence);
                int32 const blood = Amount(p, 63622, EFFECT_INDEX_0);
                EnterPresence(p, kFrostPresence);
                int32 const frost = Amount(p, 63622, EFFECT_INDEX_0);
                EnterPresence(p, kUnholyPresence);
                m_value = "blood=" + std::to_string(blood) + ",frost=" + std::to_string(frost) + ",unholy=" +
                          std::to_string(Amount(p, 63622, EFFECT_INDEX_0)) + ",haste=" +
                          std::to_string(Amount(p, kUnholyPresence, EFFECT_INDEX_0));
                m_rec.Note(m_value);
            }

            std::string Wanted() const override { return "blood=15,frost=15,unholy=0,haste=15"; }

            std::string Rule() const override
            {
                return "Blood and Frost keep 15% movement speed; Unholy has its own and 15% haste";
            }
        };

        /**
         * S2245 `deathknight-presence-through-death`: Improved Blood Presence (50371) and Improved Frost Presence
         * (50385) taught. Blood Presence entered and 63611's and 63621's first effects read, the Camel deals him all
         * his health, he is put back to life by call and both read again; then the same with Unholy Presence and 63621.
         *
         * `blood=<a>/<b>><a>/<b>,unholy=<b>><b>`, before the death and after the resurrection;
         * OK `blood=20/4>20/4,unholy=4>4`.
         * The old presence code casts neither aura with these talents (63611 is looked for by family, which 50371
         * lacks; 63621 is never cast): BUG `blood=0/0>0/0,unholy=0>0`.
         */
        class DeathKnightPresenceThroughDeath : public DeathKnightPresenceScenario
        {
        public:
            DeathKnightPresenceThroughDeath()
                : DeathKnightPresenceScenario("deathknight-presence-through-death", 2245, "presenceThroughDeath") {}

            /// The plan kills him, so he takes damage.
            bool TakesDamage() const override { return true; }

        protected:
            std::vector<uint32> KitSpells() const override { return { 50371, 50385 }; }

            bool Dies() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kActMs), Wait(kActMs), Wait(kActMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PresencePrints({
// 50371: 72 fields, fnv e025e9ed
{ 50371, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", -6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50385: 49 fields, fnv 61475ea1
{ 50385, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    EnterPresence(*p, kBloodPresence);
                    m_value = "blood=" + Both(*p);
                    Kill(*p, *camel);
                }
                else if (k == 1)
                {
                    Raise(*p);
                    m_value += ">" + Both(*p);
                }
                else if (k == 2)
                {
                    EnterPresence(*p, kUnholyPresence);
                    m_value += ",unholy=" + std::to_string(Amount(*p, 63621, EFFECT_INDEX_0));
                    Kill(*p, *camel);
                }
                else
                {
                    Raise(*p);
                    m_value += ">" + std::to_string(Amount(*p, 63621, EFFECT_INDEX_0));
                }
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 4))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_died || !m_raised)
                {
                    return "BUG(" + m_value + ": he did not die and live again)";
                }
                return m_value + (m_value == Wanted() ? "(OK: " : "(BUG: ") + Rule() + ")";
            }

            void Act(Player& /*p*/) override {}

            std::string Wanted() const override { return "blood=20/4>20/4,unholy=4>4"; }

            std::string Rule() const override
            {
                return "the hidden auras stay with the presence through a death";
            }

        private:
            static std::string Both(Player const& p)
            {
                return Slashed({ Amount(p, 63611, EFFECT_INDEX_0), Amount(p, 63621, EFFECT_INDEX_0) });
            }

            void Kill(Player& p, Creature& camel)
            {
                camel.Combat().DealDamage(&p, p.GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL,
                                          false);
                m_died = m_died && !p.IsAlive();
            }

            void Raise(Player& p)
            {
                if (!p.IsAlive())
                {
                    p.ResurrectPlayer(1.0f);
                }
                m_raised = m_raised && p.IsAlive();
            }

            bool m_died = true;
            bool m_raised = true;
        };
    }

    void RegisterDeathKnightPresencesScenarios(Runner& r)
    {
        r.Register(new DeathKnightOnePresence());
        r.Register(new DeathKnightImprovedBloodPresence());
        r.Register(new DeathKnightImprovedFrostPresence());
        r.Register(new DeathKnightImprovedUnholyPresence());
        r.Register(new DeathKnightPresenceThroughDeath());
    }
}
