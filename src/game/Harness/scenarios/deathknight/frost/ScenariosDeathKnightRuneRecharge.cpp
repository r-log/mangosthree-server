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

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightRuneRecharge.cpp
 * @brief The recharge of the staged death knight's runes and what his client is told of it (2221-2224): the speed haste
 * gives, the time one rune of a pair leaves over for the other, the rune bytes of SMSG_SPELL_GO and the runes sent on
 * entering a world.
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenarios below stage (Spell.dbc).
        constexpr uint32 kBloodlust = 2825;
        constexpr uint32 kSated = 57724;
        constexpr uint32 kUnholyFrenzy = 49016;
        constexpr uint32 kIcyTalons = 50887;
        constexpr uint32 kBloodStrike = 45902;
        constexpr uint32 kBloodTap = 45529;
        constexpr uint32 kBloodOfTheNorth = 54637;

        /// The regeneration timer set at an act: a server that steps the runes every 2 s steps them at 2 s and 4 s.
        constexpr uint32 kStepTimerMs = 2000;

        /// `value` with `decimals` digits after the point.
        std::string Fixed(float value, int decimals)
        {
            char text[32];
            std::snprintf(text, sizeof(text), "%.*f", decimals, double(value));
            return text;
        }

        /// `value` taken to the nearest multiple of `grid` when it is within `slack` of it: one update of the server's
        /// loop is all a read can be off by.
        int64 Snapped(int64 value, int64 grid, int64 slack)
        {
            int64 const nearest = (value + grid / 2) / grid * grid;
            return std::llabs(value - nearest) <= slack ? nearest : value;
        }

        // --- 2221 --------------------------------------------------------------------------------------------------

        /**
         * S2221 `deathknight-rune-recharge-haste`: a two-hander, no gear haste. Five steps, each with slot 4 spent for
         * the full 10 s and read 5.0 s later: under no aura, Unholy Presence, Bloodlust 2825, Unholy Frenzy 49016 and
         * Icy Talons 50887 (attack speed only). Speed is the recharged time over 5000 ms, within 0.02; rate is the
         * frost rune's regeneration field.
         */
        class DeathKnightRuneRechargeHaste : public DeathKnightProofScenario
        {
        public:
            DeathKnightRuneRechargeHaste()
                : DeathKnightProofScenario("deathknight-rune-recharge-haste", 2221, "runeRechargeHaste") {}

        protected:
            bool TakesDamage() const override { return true; }     // Unholy Frenzy costs health

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kEveryMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 48265: 72 fields, fnv b524a725
{ 48265, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 5191262752322092671 }, { "eff1.EffectSpellClassMask.Flags2", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 21 }, { "eff2.EffectSpellClassMask.Flags", -573345980087371201 }, { "eff2.EffectSpellClassMask.Flags2", 15136 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 2825: 72 fields, fnv 9585b365
{ 2825, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 61 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
// 57724: 26 fields, fnv f73d524f
{ 57724, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49016: 49 fields, fnv 7bb3eb11
{ 49016, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 89 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50887: 26 fields, fnv 9d24d2e6
{ 50887, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p)
                {
                    return;
                }

                if (atRead)
                {
                    uint32 const left = p->GetRuneMgr().GetRuneCooldown(kSlot);
                    int64 const speed = (int64(kRuneMs) - int64(left)) * 100 / int64(kReadAtMs);
                    m_speed[k] = Fixed(float(Snapped(speed, 5, 2)) / 100.0f, 2);
                    m_rate[k] = Fixed(p->GetFloatValue(PLAYER_RUNE_REGEN_1 + RUNE_FROST), 3);
                    m_rec.Note("slot 4 has " + U(left) + " ms left, frost rate field " + m_rate[k]);
                    Take(*p, k, false);
                    return;
                }

                if (k == 0)
                {
                    m_armed = GiveTwoHander(*p) != NULL;
                }
                Take(*p, k, true);
                ReadyRunes(*p);
                SetRune(*p, kSlot, RUNE_FROST, kRuneMs);
                p->setRegenTimer(kStepTimerMs);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_armed || !m_held)
                {
                    return "INVALID(the two-hander or an aura of a step was not held)";
                }
                static char const* const names[kSteps] = { "none", "unholy", "lust", "frenzy", "talons" };
                std::string value;
                std::string rates;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    value += (k ? "," : "") + std::string(names[k]) + "=" + m_speed[k];
                    rates += (k ? "/" : "") + m_rate[k];
                }
                value += ",rate=" + rates;
                bool const ok = value == "none=1.00,unholy=1.10,lust=1.30,frenzy=1.20,talons=1.00,"
                                         "rate=0.100/0.110/0.130/0.120/0.100";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "runes recharge at his haste, not at attack speed, and his frame is told the rate)";
            }

        private:
            static constexpr size_t kSteps = 5;
            static constexpr uint8 kSlot = 4;
            static constexpr uint32 kReadAtMs = 5000;
            static constexpr uint32 kEveryMs = 5500;

            /// The aura of step k put on him (`on`) or taken off again.
            void Take(Player& p, uint32 k, bool on)
            {
                static uint32 const auras[kSteps] = { 0, 48265, kBloodlust, kUnholyFrenzy, kIcyTalons };
                uint32 const aura = auras[k];
                if (!aura)
                {
                    return;
                }
                if (aura == kUnholyPresence)
                {
                    bool const held = EnterPresence(p, on ? aura : 0);
                    m_held = m_held && (!on || held);
                    return;
                }
                if (!on)
                {
                    p.Auras().RemoveAurasDueToSpell(aura);
                    p.Auras().RemoveAurasDueToSpell(kSated);
                    return;
                }
                p.CastSpell(&p, aura, true);
                m_held = m_held && p.Auras().HasAura(aura);
            }

            std::string m_speed[kSteps];
            std::string m_rate[kSteps];
            bool m_armed = false;
            bool m_held = true;
        };

        // --- 2222 --------------------------------------------------------------------------------------------------

        /**
         * S2222 `deathknight-rune-pair-overflow`: a two-hander, no haste. Slot 4 with 1000 ms left and slot 5 spent for
         * the full 10 s, read 3.0 s later: what slot 4 did not need goes into slot 5, within one update.
         */
        class DeathKnightRunePairOverflow : public DeathKnightProofScenario
        {
        public:
            DeathKnightRunePairOverflow()
                : DeathKnightProofScenario("deathknight-rune-pair-overflow", 2222, "runePairOverflow") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(kEveryMs, kReadAtMs) }; }

            std::vector<SpellPrint> Prints() const override { return DeathKnightPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p)
                {
                    return;
                }

                if (atRead)
                {
                    m_first = p->GetRuneMgr().GetRuneCooldown(4);
                    m_second = p->GetRuneMgr().GetRuneCooldown(5);
                    m_rec.Note("slot 4 has " + U(m_first) + " ms left, slot 5 " + U(m_second));
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                ReadyRunes(*p);
                SetRune(*p, 4, RUNE_FROST, 1000);
                SetRune(*p, 5, RUNE_FROST, kRuneMs);
                p->setRegenTimer(kStepTimerMs);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed)
                {
                    return "INVALID(the two-hander did not hold)";
                }
                std::string const value = "first=" + std::to_string(m_first) + ",second=" +
                                          std::to_string(Snapped(m_second, 500, 150));
                return value + (value == "first=0,second=8000" ? "(OK: " : "(BUG: ") +
                       "the time the first rune of a pair does not need goes into the second)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kReadAtMs = 3000;
            static constexpr uint32 kEveryMs = 3500;

            uint32 m_first = 0;
            uint32 m_second = 0;
            bool m_armed = false;
        };

        // --- 2223 --------------------------------------------------------------------------------------------------

        /**
         * S2223 `deathknight-rune-bytes`: a two-hander. Slot 4 with 5000 ms left, slot 5 spent for the full 10 s, then
         * Blood Strike 45902 cast: the passed share its SMSG_SPELL_GO carries for slots 4 and 5. Then Blood Tap 45529,
         * which costs health beside its rune cost: whether its SMSG_SPELL_GO carries runes at all.
         */
        class DeathKnightRuneBytes : public DeathKnightProofScenario
        {
        public:
            DeathKnightRuneBytes() : DeathKnightProofScenario("deathknight-rune-bytes", 2223, "runeBytes") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBloodStrike, kBloodTap }; }

            std::vector<Step> Steps() const override { return { Wait(kEveryMs), Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 45529: 49 fields, fnv 3db51b8f
{ 45529, { { "eff0.present", 1 }, { "eff0.Effect", 146 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 249 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }

                uint32 const spell = k == 0 ? kBloodStrike : kBloodTap;
                if (atRead)
                {
                    GoRunes const go = GoRunesSince(m_rec, m_from, *p, spell);
                    if (k == 0)
                    {
                        m_half = go.carried ? int32(go.passed[4]) : -1;
                        m_queued = go.carried ? int32(go.passed[5]) : -1;
                    }
                    else
                    {
                        m_tap = go.found;
                        m_tapCarries = go.carried;
                    }
                    m_rec.Note(U(spell) + " went: " + Word(go.found) + ", runes carried: " + Word(go.carried));
                    return;
                }

                if (k == 0)
                {
                    m_armed = GiveTwoHander(*p) != NULL;
                }
                ReadyCast(*p, spell);
                SetRune(*p, 4, RUNE_FROST, kRuneMs / 2);
                SetRune(*p, 5, RUNE_FROST, kRuneMs);
                p->setRegenTimer(kStepTimerMs);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                Unit* const target = k == 0 ? static_cast<Unit*>(camel) : static_cast<Unit*>(p);
                p->CastSpell(target, spell, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_armed || m_half < 0 || !m_tap)
                {
                    return "INVALID(a cast did not go, or Blood Strike carried no runes)";
                }
                std::string const value = "half=" + std::to_string(m_half) + ",queued=" + std::to_string(m_queued) +
                                          ",tapCarries=" + Word(m_tapCarries);
                return value + (value == "half=127,queued=0,tapCarries=no" ? "(OK: " : "(BUG: ") +
                       "the bytes are the share of each recharge passed, and a health cost carries none)";
            }

        private:
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kEveryMs = 2000;

            size_t m_from = 0;
            int32 m_half = -1;
            int32 m_queued = -1;
            bool m_tap = false;
            bool m_tapCarries = false;
            bool m_armed = false;
        };

        // --- 2224 --------------------------------------------------------------------------------------------------

        /**
         * S2224 `deathknight-runes-on-world-entry`: Blood of the North 54637 held (two death runes), all six ready,
         * SendInitialPacketsAfterAddToMap called (what a login and a far teleport send); then once more with slot 4
         * spent. `converts` counts SMSG_CONVERT_RUNE and `resync` SMSG_RESYNC_RUNES, first/second call.
         */
        class DeathKnightRunesOnWorldEntry : public DeathKnightProofScenario
        {
        public:
            DeathKnightRunesOnWorldEntry()
                : DeathKnightProofScenario("deathknight-runes-on-world-entry", 2224, "runesOnWorldEntry") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 54637: 49 fields, fnv 6f476ebc
{ 54637, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 249 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 249 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }

                ReadyRunes(*p);
                p->CastSpell(p, kBloodOfTheNorth, true);
                m_runes = RuneText(ReadRunes(*p));
                Enter(*p, 0);
                SetRune(*p, 4, RUNE_FROST, kRuneMs);
                Enter(*p, 1);
                m_rec.Note("runes with " + U(kBloodOfTheNorth) + " held: " + m_runes);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (m_runes != "DDUUFF")
                {
                    return "INVALID(the two blood runes did not turn into death runes)";
                }
                std::string const value = "converts=" + std::to_string(m_converts[0]) + "/" +
                                          std::to_string(m_converts[1]) + ",resync=" + std::to_string(m_resync[0]) +
                                          "/" + std::to_string(m_resync[1]);
                return value + (value == "converts=2/2,resync=0/1" ? "(OK: " : "(BUG: ") +
                       "a client entering a world is told each converted rune, and a resync only when one recharges)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            /// What entering a world sends him, counted as call `n`.
            void Enter(Player& p, uint32 n)
            {
                size_t const from = m_rec.Packets().size();
                p.SendInitialPacketsAfterAddToMap();
                m_converts[n] = PacketsSince(m_rec, from, SMSG_CONVERT_RUNE);
                m_resync[n] = PacketsSince(m_rec, from, SMSG_RESYNC_RUNES);
            }

            std::string m_runes;
            uint32 m_converts[2] = {};
            uint32 m_resync[2] = {};
        };
    }

    void RegisterDeathKnightRuneRechargeScenarios(Runner& r)
    {
        r.Register(new DeathKnightRuneRechargeHaste());
        r.Register(new DeathKnightRunePairOverflow());
        r.Register(new DeathKnightRuneBytes());
        r.Register(new DeathKnightRunesOnWorldEntry());
    }
}
