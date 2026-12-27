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
#include "combat/ThreatManager.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueVanish.cpp
 * @brief The scenarios of Vanish and Stealth: what follows Vanish (2854), the windows of Master of Subtlety and
 * Overkill (2857) and what a Stealth cast does to whoever still fights him (2858).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2854 `rogue-vanish`: a level 85 orc rogue with no talents and a Camel 3 yards ahead. (a) In combat with the
         * Camel he casts Vanish; read 1 s and 3.5 s later. (b) Out of combat he casts Stealth and Vanish, cancels the
         * better stealth 1 s later and casts Stealth.
         *
         * `early=<stealth auras>,late=<stealth auras>,camel=<lost|held>,broken=<visible|hidden>,ready=<yes|no>`. OK at
         * `early=11327,late=1784,camel=lost,broken=visible,ready=yes`; BUG `late=none,ready=no`.
         */
        class RogueVanish : public RogueProofScenario
        {
        public:
            RogueVanish() : RogueProofScenario("rogue-vanish", 2854, "rogueVanish") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 1000), WaitRead(1500, 1000), WaitRead(2500, 1000) };
            }

            std::vector<uint32> KitSpells() const override { return { kStealth, kVanish }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 1856: 72 fields, fnv 715488a6
{ 1856, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 18461 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 11327 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 18461: not in Spell.dbc
{ 18461, { { "absent", 1 } } },
// 11327: 72 fields, fnv 82124cb3
{ 11327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    HoldInCombat(*p, *camel);
                    ReadyAgain(*p, kVanish);
                    m_cast = Strike(*p, *p, kVanish) == SPELL_CAST_OK;
                }
                else if (k == 0)
                {
                    m_early = Stealths(*p);
                    m_camel = camel->Combat().GetThreatManager().getThreat(p) > 0.0f ? "held" : "lost";
                }
                else if (k == 1 && atRead)
                {
                    m_late = Stealths(*p);
                }
                else if (k == 2 && !atRead)
                {
                    LeaveStealth(*p);
                    bool const entered = EnterStealth(*p);
                    ReadyAgain(*p, kVanish);
                    m_cast = m_cast && entered && Strike(*p, *p, kVanish) == SPELL_CAST_OK;
                }
                else if (k == 2)
                {
                    LeaveStealth(*p);
                    m_broken = InStealth(*p) ? "hidden" : "visible";
                    SpellCastResult const result = Strike(*p, *p, kStealth);
                    m_ready = Word(result == SPELL_CAST_OK && InStealth(*p));
                    m_rec.Note("Stealth after the broken Vanish: " + RefusalName(int32(result)));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_cast)
                {
                    return "INVALID(Vanish or the Stealth before it was refused)";
                }
                std::string const value = "early=" + m_early + ",late=" + m_late + ",camel=" + m_camel +
                                          ",broken=" + m_broken + ",ready=" + m_ready;
                bool const ok = value == "early=11327,late=1784,camel=lost,broken=visible,ready=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Vanish runs out into Stealth; broken early it leaves him visible with Stealth ready)";
            }

        private:
            /// The ids of the stealth auras he holds, joined by `+`; `none` for none.
            static std::string Stealths(Player const& p)
            {
                std::string held;
                for (Aura const* aura : p.Auras().GetAurasByType(SPELL_AURA_MOD_STEALTH))
                {
                    held += (held.empty() ? "" : "+") + std::to_string(aura->GetId());
                }
                return held.empty() ? "none" : held;
            }

            bool m_cast = false;
            std::string m_early;
            std::string m_late;
            std::string m_camel;
            std::string m_broken;
            std::string m_ready;
        };

        /**
         * S2857 `rogue-stealth-windows`: a level 85 orc rogue of the Subtlety tree (Master of Subtlety) who also knows
         * Overkill (58426, taught as a spell). He casts Vanish from the open; the two buffs are read 1 s later, 3.5 s
         * later, and 200 ms after his stealth is cancelled at 4 s.
         *
         * `vanish=<31665>/<58427>,change=<...>,broken=<...>`, each `none`, `endless` or `timed`. OK at
         * `vanish=endless/endless,change=endless/endless,broken=timed/timed`; BUG
         * `change=timed/endless,broken=timed/endless`.
         */
        class RogueStealthWindows : public RogueProofScenario
        {
        public:
            RogueStealthWindows() : RogueProofScenario("rogue-stealth-windows", 2857, "rogueStealthWindows") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kSubtlety); }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 1000), WaitRead(1500, 1000), WaitRead(700, 200) };
            }

            std::vector<uint32> KitSpells() const override { return { kStealth, kVanish, kOverkill }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 31665: 26 fields, fnv 4e01b340
{ 31665, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31666: 26 fields, fnv 722e91fc
{ 31666, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 6000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58426: 26 fields, fnv fb66c962
{ 58426, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58427: 26 fields, fnv 42afb3c5
{ 58427, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 110 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1856: 72 fields, fnv 715488a6
{ 1856, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 18461 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 11327 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 18461: not in Spell.dbc
{ 18461, { { "absent", 1 } } },
// 11327: 72 fields, fnv 82124cb3
{ 11327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p)
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        ReadyAgain(*p, kVanish);
                        m_cast = Strike(*p, *p, kVanish) == SPELL_CAST_OK;
                    }
                    else if (k == 2)
                    {
                        LeaveStealth(*p);
                    }
                    return;
                }
                if (k < 3)
                {
                    m_reads[k] = std::string(Window(LeftOf(*p, kSubtletyBuff))) + "/" +
                                 Window(LeftOf(*p, kOverkillBuff));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_cast)
                {
                    return "INVALID(Vanish was refused)";
                }
                std::string const value = "vanish=" + m_reads[0] + ",change=" + m_reads[1] + ",broken=" + m_reads[2];
                bool const ok = value == "vanish=endless/endless,change=endless/endless,broken=timed/timed";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Master of Subtlety and Overkill run through the change and count once he is out of stealth)";
            }

        private:
            static constexpr uint32 kOverkill = 58426;
            static constexpr uint32 kOverkillBuff = 58427;
            static constexpr uint32 kSubtletyBuff = 31665;

            bool m_cast = false;
            std::string m_reads[3];
        };

        /**
         * S2858 `rogue-stealth-sanctuary`: a level 85 orc rogue with no talents. The Camel holds threat on him, his own
         * combat is ended by call, and he casts Stealth.
         *
         * `stealth=<yes|no>,threat=<yes|no>`, the second whether the Camel still holds threat on him. OK at
         * `stealth=yes,threat=no`; BUG `stealth=yes,threat=yes`.
         */
        class RogueStealthSanctuary : public RogueProofScenario
        {
        public:
            RogueStealthSanctuary() : RogueProofScenario("rogue-stealth-sanctuary", 2858, "rogueStealthSanctuary") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<uint32> KitSpells() const override { return { kStealth }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                HoldInCombat(*p, *camel);
                p->Combat().CombatStop();
                m_staged = camel->Combat().GetThreatManager().getThreat(p) > 0.0f;
                ReadyAgain(*p, kStealth);
                Strike(*p, *p, kStealth);
                m_value = std::string("stealth=") + Word(InStealth(*p)) +
                          ",threat=" + Word(camel->Combat().GetThreatManager().getThreat(p) > 0.0f);
                m_rec.Note(m_value);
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
                    return "INVALID(the Camel held no threat before the cast)";
                }
                bool const ok = m_value == "stealth=yes,threat=no";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "whoever still fights him loses him at Stealth)";
            }

        private:
            static constexpr uint32 kActMs = 1500;

            bool m_staged = false;
            std::string m_value;
        };
    }

    void RegisterRogueVanishScenarios(Runner& r)
    {
        r.Register(new RogueVanish());
        r.Register(new RogueStealthWindows());
        r.Register(new RogueStealthSanctuary());
    }
}
