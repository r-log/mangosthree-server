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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterFocus.cpp
 * @brief The scenarios of a hunter's focus: how fast it comes back and what his client is told (2573), a shot paid with
 * what the client's bar shows (2574), and the focus he has when he is raised or gains a level (2575).
 */

namespace Harness
{
    namespace
    {
        static constexpr uint32 kArcaneShot = 3044;
        static constexpr uint32 kRapidFire = 3045;

        /// HunterPrints with Arcane Shot's print.
        std::vector<SpellPrint> ArcanePrints()
        {
            return HunterPrints({
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
        }

        /// HunterPrints with Rapid Fire's print.
        std::vector<SpellPrint> RapidFirePrints()
        {
            return HunterPrints({
// 3045: 26 fields, fnv c9d22e32
{ 3045, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 140 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53220: 26 fields, fnv 11d11abc
{ 53220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 320 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        /**
         * S2573 `hunter-focus-regen`: a level 85 orc hunter in no combat. Two steps, each with his focus set to 0 and
         * his regeneration timer started anew, read 7 s later (three ticks of 2 s): bare, then under Rapid Fire (3045,
         * aura 140: 40% ranged haste) and Improved Steady Shot (53220, aura 320: 15% attack speed, none of it for focus).
         *
         * `focus=<f>/<f>,field=<h>/<h>,flat=<m>/<m>,interrupted=<m>/<m>`: his focus at each read,
         * PLAYER_FIELD_MOD_HASTE_REGEN times 10000 and the two regeneration fields at focus's index times 1000. OK at
         * `focus=24/33,field=10000/7143,flat=-1000/-1000,interrupted=-1000/-1000`: 5 a second less the fifth of 77442
         * times ranged haste; the client is told the haste and the fifth. The first 100 ms under Rapid Fire still count
         * at the old speed (0.4 + 10.64 + 11.2 + 11.2). BUG on a tree that gives 9 a tick whatever the haste (`27/27`),
         * writes no haste field (`0/0`) and writes a mana number into the regeneration fields.
         */
        class HunterFocusRegen : public HunterProofScenario
        {
        public:
            HunterFocusRegen() : HunterProofScenario("hunter-focus-regen", 2573, "focusRegen") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kEveryMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override { return RapidFirePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p)
                {
                    return;
                }
                if (atRead)
                {
                    Read(st, k, *p);
                    return;
                }
                if (k == 1)
                {
                    p->CastSpell(p, kRapidFire, true);
                    int32 const steady = 15;
                    p->CastCustomSpell(p, kSteadyHaste, &steady, NULL, NULL, true);
                    m_fired = p->Auras().HasAura(kRapidFire) && p->Auras().HasAura(kSteadyHaste);
                }
                SetFocus(*p, 0);
                RestartRegen(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_fired)
                {
                    return "INVALID(a step did not run, or a haste is missing)";
                }
                std::string const value = "focus=" + Both(st, "focus") + ",field=" + Both(st, "field") +
                                          ",flat=" + Both(st, "flat") + ",interrupted=" + Both(st, "interrupted");
                bool const ok = value == "focus=24/33,field=10000/7143,flat=-1000/-1000,interrupted=-1000/-1000";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "focus comes back at 5 a second less the passive's fifth times ranged haste, and the client "
                       "is told both)";
            }

        private:
            static constexpr uint32 kSteadyHaste = 53220;
            static constexpr uint32 kEveryMs = 7200;
            static constexpr uint32 kReadAtMs = 7000;
            static constexpr size_t kSteps = 2;

            bool m_fired = false;

            /// `value` times `scale`, rounded.
            static int64 Scaled(float value, float scale)
            {
                return int64(std::floor(value * scale + 0.5f));
            }

            /// His focus and the three fields his client reads, kept for step k.
            void Read(St& st, uint32 k, Player& p)
            {
                uint32 const index = p.GetPowerIndex(POWER_FOCUS);
                st.seen[k].reads["focus"] = int64(FocusOf(p));
                st.seen[k].reads["field"] = Scaled(p.GetFloatValue(PLAYER_FIELD_MOD_HASTE_REGEN), 10000.0f);
                st.seen[k].reads["flat"] =
                    Scaled(p.GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + index), 1000.0f);
                st.seen[k].reads["interrupted"] =
                    Scaled(p.GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER + index), 1000.0f);
                m_rec.Note("after step " + U(k) + ": focus " + std::to_string(Kept(st, k, "focus")) +
                           ", haste field " + std::to_string(Kept(st, k, "field")) + ", flat " +
                           std::to_string(Kept(st, k, "flat")) + ", interrupted " +
                           std::to_string(Kept(st, k, "interrupted")));
            }

            static std::string Both(St const& st, char const* name)
            {
                return Slashed({ Kept(st, 0, name), Kept(st, 1, name) });
            }
        };

        /**
         * S2574 `hunter-focus-at-cast`: he holds 24 focus with the regeneration timer started anew and casts Arcane
         * Shot (25) at the Camel some 300 ms later, when his client's bar shows 25. Read before the next tick.
         *
         * `cast=<ok|refusal>,left=<focus>`. OK at `cast=ok,left=0`: the time since the tick is paid at the cast
         * (Arcane Shot goes off at once). BUG on a tree that pays no focus before 500 ms have passed
         * (`cast=no-power,left=24`).
         */
        class HunterFocusAtCast : public HunterProofScenario
        {
        public:
            HunterFocusAtCast() : HunterProofScenario("hunter-focus-at-cast", 2574, "focusAtCast") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kArcaneShot }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kCastAfterMs, kFirstReadMs), WaitRead(kActMs, kReadAtMs) };
            }

            std::vector<SpellPrint> Prints() const override { return ArcanePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    if (!atRead)
                    {
                        SetFocus(*p, 24);
                        RestartRegen(*p);
                    }
                    return;
                }
                if (atRead)
                {
                    m_went = CastsSince(m_rec, m_from, *p, kArcaneShot) > 0;
                    m_left = FocusOf(*p);
                    m_rec.Note("Arcane Shot " + U(m_since) + " ms after the tick, focus left " + U(m_left));
                    return;
                }
                m_since = REGEN_TIME_FULL - p->GetRegenTimer();
                ReadyAgain(*p, kArcaneShot);
                m_from = m_rec.Packets().size();
                ArmShot(*p, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kArcaneShot, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || m_since >= REGEN_TIME_PRECISE)
                {
                    return "INVALID(a step did not run, or the cast came 500 ms or more after the tick)";
                }
                int32 const failed = CastFailedResult(1, kArcaneShot);
                std::string const cast = failed >= 0 ? RefusalName(failed) : m_went ? "ok" : "none";
                std::string const value = "cast=" + cast + ",left=" + U(m_left);
                return value + (value == "cast=ok,left=0" ? "(OK: " : "(BUG: ") +
                       "what the client's bar shows can be spent)";
            }

        private:
            static constexpr uint32 kCastAfterMs = 300;
            static constexpr uint32 kFirstReadMs = 200;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kReadAtMs = 1000;       ///< 1300 ms after the tick, before the next one
            static constexpr size_t kSteps = 2;

            size_t m_from = 0;
            uint32 m_since = 0;
            uint32 m_left = 0;
            bool m_went = false;
        };

        /**
         * S2575 `hunter-focus-full`: three steps. He holds 10 focus and the Camel kills him; he is raised with half
         * (ResurrectPlayer(0.5)) and his focus read; then, set to level 84 with 10 focus, he is set to level 85 and his
         * focus read. The level is set as the reset command sets it: a gained one completes an achievement that mails.
         *
         * `raised=<focus>,level=<focus>`. OK at `raised=50,level=100`: focus comes back with life and with a level as
         * energy does. BUG on a tree that leaves it as he died and empties it at a level (`raised=10,level=0`).
         */
        class HunterFocusFull : public HunterProofScenario
        {
        public:
            HunterFocusFull() : HunterProofScenario("hunter-focus-full", 2575, "focusFull") {}

        protected:
            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kActMs)); }

            std::vector<SpellPrint> Prints() const override { return HunterPrints(); }

            bool TakesDamage() const override { return true; }

            bool Dies() const override { return true; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    SetFocus(*p, 10);
                    camel->Combat().DealDamage(p, p->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL,
                                               false);
                    m_died = !p->IsAlive();
                    return;
                }
                if (k == 1)
                {
                    p->ResurrectPlayer(0.5f);
                    m_raised = p->IsAlive();
                    m_afterRaise = FocusOf(*p);
                    m_rec.Note("raised with half: focus " + U(m_afterRaise));
                    return;
                }
                SetLevelAsResetDoes(p, 84);
                SetFocus(*p, 10);
                SetLevelAsResetDoes(p, 85);
                m_afterLevel = FocusOf(*p);
                m_rec.Note("level " + U(p->getLevel()) + " gained: focus " + U(m_afterLevel));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_died || !m_raised)
                {
                    return "INVALID(a step did not run, or he did not die and rise)";
                }
                std::string const value = "raised=" + U(m_afterRaise) + ",level=" + U(m_afterLevel);
                return value + (value == "raised=50,level=100" ? "(OK: " : "(BUG: ") +
                       "a raised hunter has the share of his focus, a new level all of it)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 3;

            uint32 m_afterRaise = 0;
            uint32 m_afterLevel = 0;
            bool m_died = false;
            bool m_raised = false;
        };
    }

    void RegisterHunterFocusScenarios(Runner& r)
    {
        r.Register(new HunterFocusRegen());
        r.Register(new HunterFocusAtCast());
        r.Register(new HunterFocusFull());
    }
}
