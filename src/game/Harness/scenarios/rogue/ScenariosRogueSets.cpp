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

#include <string>
#include <vector>

/**
 * @file ScenariosRogueSets.cpp
 * @brief The rogue's set bonuses (2895: tier 10's four pieces, tier 12's two, Clean Escape) and Sprint's glyph (2896).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2895 `rogue-sets`: a level 85 orc rogue holding Mayhem (70803, tier 10, four pieces), tier 12's two pieces
         * (99174) and Clean Escape (23582), 20000 attack power, on a Camel without armor. Mayhem's roll is forced to
         * land, and a dose of his Deadly Poison (2818) is on the Camel before Envenom, which asks for one. The combo
         * points after Eviscerate, Rupture, Envenom and Slice and Dice from five points and after a
         * Sinister Strike from none; the ticks of Burning Wounds (99173) after a critical white swing and after a plain
         * one, in thousandths of the swing's damage (100 when they are within 2 damage a tick of a tenth); the health
         * Vanish gives.
         *
         * OK at `evis=3,rupture=3,envenom=3,slice=0,strike=1,burn=2:100,plain=none,escape=500` (Clean Escape needs its
         * row's chance of 100, Mayhem its row's class mask). BUG
         * `evis=3,rupture=3,envenom=3,slice=0,strike=4,burn=none,plain=none,escape=0`.
         */
        class RogueSets : public RogueProofScenario
        {
        public:
            RogueSets() : RogueProofScenario("rogue-sets", 2895, "rogueSets") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(2500), Wait(2500), Wait(2500), Wait(2500), Wait(2500), WaitRead(6000, 5500),
                         WaitRead(6000, 5500), Wait(1500) };
            }

            std::vector<uint32> KitSpells() const override
            {
                return { kEviscerate, kRupture, kEnvenom, kSlice, kSinister, kVanish };
            }

            bool Heals() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32645: 72 fields, fnv 95374dcf
{ 32645, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 118 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 18 }, { "eff2.EffectSpellClassMask.Flags", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 5171: 26 fields, fnv 59188506
{ 5171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1856: 72 fields, fnv 715488a6
{ 1856, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 18461 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 11327 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 11327: 72 fields, fnv 82124cb3
{ 11327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 18461: 3 fields, fnv ca03f015
{ 18461, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70803: 26 fields, fnv fad540e4
{ 70803, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 70802 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70802: 26 fields, fnv e569b11b
{ 70802, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99174: 26 fields, fnv d4a9f659
{ 99174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99173: 26 fields, fnv f385cfff
{ 99173, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23582: 26 fields, fnv bdf81076
{ 23582, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23583: 26 fields, fnv 20a59b0b
{ 23583, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                    DropForcedProcs();
                    if (k < kBurnStep)
                    {
                        m_points[k] = int64(p->GetComboPoints());
                        if (k == 2)
                        {
                            m_rec.Note("Envenom: rolls of Mayhem " + std::to_string(Asks(*p)));
                        }
                    }
                    else if (k == kBurnStep)
                    {
                        m_burn = Burned(*p);
                        camel->Auras().RemoveAurasDueToSpell(kBurning);
                    }
                    else if (k == kPlainStep)
                    {
                        m_plain = Burned(*p);
                    }
                    return;
                }
                if (k == 0)
                {
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                    NoArmor(*camel);
                    p->CastSpell(p, kMayhem, true);
                    p->CastSpell(p, kTier12, true);
                    p->CastSpell(p, kCleanEscape, true);
                    SetAttackPower(*p, 20000);
                }
                if (k < kBurnStep)
                {
                    Act(*p, *camel, k);
                }
                else if (k == kBurnStep || k == kPlainStep)
                {
                    DropForced();
                    m_from = m_rec.Packets().size();
                    Force(*p, Combat::ForcedRoll::WhiteSwing,
                          k == kBurnStep ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
                    SwingRead const swing = StrikeRead(*p, camel);
                    m_dealt = swing.damage;
                    m_swung = m_swung && swing.answered && swing.damage > 0;
                }
                else
                {
                    ReadyAgain(*p, kVanish);
                    uint32 const half = p->GetMaxHealth() / 2;
                    p->SetHealth(half);
                    m_vanish = Strike(*p, *p, kVanish);
                    m_escape = int64(p->GetHealth()) - int64(half);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_refused.empty())
                {
                    return "INVALID(" + m_refused + ")";
                }
                if (!m_swung || m_vanish != SPELL_CAST_OK)
                {
                    return "INVALID(a swing or Vanish did not happen: Vanish " + RefusalName(m_vanish) + ")";
                }
                std::string const value = "evis=" + std::to_string(m_points[0]) +
                                          ",rupture=" + std::to_string(m_points[1]) +
                                          ",envenom=" + std::to_string(m_points[2]) +
                                          ",slice=" + std::to_string(m_points[3]) +
                                          ",strike=" + std::to_string(m_points[4]) + ",burn=" + m_burn +
                                          ",plain=" + m_plain + ",escape=" + std::to_string(m_escape);
                bool const ok = value == "evis=3,rupture=3,envenom=3,slice=0,strike=1,burn=2:100,plain=none,escape=500";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Mayhem comes from melee finishing moves, a critical swing burns a tenth of itself and Vanish "
                       "heals 500)";
            }

        private:
            static constexpr uint32 kEviscerate = 2098;
            static constexpr uint32 kRupture = 1943;
            static constexpr uint32 kEnvenom = 32645;
            static constexpr uint32 kDeadlyPoison = 2818;
            static constexpr uint32 kSlice = 5171;
            static constexpr uint32 kSinister = 1752;
            static constexpr uint32 kMayhem = 70803;
            static constexpr uint32 kTier12 = 99174;
            static constexpr uint32 kBurning = 99173;
            static constexpr uint32 kCleanEscape = 23582;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr uint32 kBurnStep = 5;
            static constexpr uint32 kPlainStep = 6;
            static constexpr size_t kSteps = 8;

            /// The finisher or builder of step k, from five combo points (the builder from none), with its roll of
            /// Mayhem forced to land.
            void Act(Player& p, Creature& camel, uint32 k)
            {
                static uint32 const SPELLS[] = { kEviscerate, kRupture, kEnvenom, kSlice, kSinister };
                uint32 const spell = SPELLS[k];
                ReadyAgain(p, spell);
                if (spell == kSinister)
                {
                    p.ClearComboPoints();
                }
                else
                {
                    if (spell == kEnvenom)
                    {
                        Poison(p, camel);
                    }
                    SetCombo(p, camel, 5);
                }
                DropForcedProcs();
                m_asked = ForcedProcs::LogSize();
                ForceProcs(p, kMayhem, true);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                SpellCastResult const result = Strike(p, spell == kSlice ? static_cast<Unit&>(p) : camel, spell);
                DropForced();
                if (result != SPELL_CAST_OK)
                {
                    m_refused = "cast " + std::to_string(spell) + " was refused: " + RefusalName(result);
                }
            }

            /// One dose of his Deadly Poison on the Camel, its hit forced.
            void Poison(Player& p, Creature& camel)
            {
                DropForced();
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kDeadlyPoison, true);
                if (Doses(camel, kDeadlyPoison, p.GetObjectGuid()) != 1)
                {
                    m_refused = "Deadly Poison did not land";
                }
            }

            /// The rolls Mayhem has asked since the last act.
            uint32 Asks(Player const& p) const
            {
                uint32 asks = 0;
                for (ForcedProcs::Asked const& ask : ForcedProcs::LogFrom(m_asked))
                {
                    asks += ask.owner == p.GetObjectGuid().GetRawValue() && ask.aura == kMayhem ? 1u : 0u;
                }
                return asks;
            }

            /// Burning Wounds' ticks since the swing, `<ticks>:<thousandths of the swing>`; `none` without one.
            std::string Burned(Player const& p)
            {
                std::vector<int64> const ticks = TicksSince(m_rec, m_from, p, kBurning);
                if (ticks.empty() || m_dealt <= 0)
                {
                    return "none";
                }
                int64 sum = 0;
                for (int64 tick : ticks)
                {
                    sum += tick;
                }
                m_rec.Note("burned " + std::to_string(sum) + " of " + std::to_string(m_dealt) + " dealt");
                int64 const off = sum * 10 - m_dealt;
                int64 const allowed = int64(ticks.size()) * 20;
                int64 const share = off <= allowed && off >= -allowed ? 100 : (sum * 1000 + m_dealt / 2) / m_dealt;
                return std::to_string(ticks.size()) + ":" + std::to_string(share);
            }

            int64 m_points[5] = { -1, -1, -1, -1, -1 };
            std::string m_refused;
            std::string m_burn = "unread";
            std::string m_plain = "unread";
            int64 m_escape = -1;
            int64 m_dealt = -1;
            size_t m_from = 0;
            size_t m_asked = 0;
            SpellCastResult m_vanish = SPELL_FAILED_UNKNOWN;
            bool m_swung = true;
        };

        /**
         * S2896 `rogue-sprint-water`: Sprint (2983) with Glyph of Blurred Speed (58039) walks on water (61922, beside
         * Sprint); Sprint taken off ends it; Sprint without the glyph gives none.
         *
         * OK at `glyph=on,ends=off,bare=off`. A guard, OK on both trees.
         */
        class RogueSprintWater : public RogueProofScenario
        {
        public:
            RogueSprintWater() : RogueProofScenario("rogue-sprint-water", 2896, "rogueSprintWater") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1500), Wait(1500), Wait(1500) }; }

            std::vector<uint32> KitSpells() const override { return { kSprint }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 2983: 26 fields, fnv 017eb7d4
{ 2983, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58039: 26 fields, fnv cc28b492
{ 58039, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61922: 26 fields, fnv 10e17e50
{ 61922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 104 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                    bool const walks = p->Auras().HasAura(kWaterWalk);
                    m_walks[k] = k != 0 ? walks : walks && p->Auras().HasAura(kSprint);
                    return;
                }
                if (k == 1)
                {
                    p->Auras().RemoveAurasDueToSpell(kSprint);
                    return;
                }
                if (k == 0)
                {
                    p->CastSpell(p, kGlyph, true);
                }
                else
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                }
                ReadyAgain(*p, kSprint);
                m_cast[k] = Strike(*p, *p, kSprint);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (m_cast[0] != SPELL_CAST_OK || m_cast[2] != SPELL_CAST_OK)
                {
                    return "INVALID(Sprint was refused: " + RefusalName(m_cast[0]) + "/" + RefusalName(m_cast[2]) + ")";
                }
                std::string const value = std::string("glyph=") + (m_walks[0] ? "on" : "off") +
                                          ",ends=" + (m_walks[1] ? "on" : "off") +
                                          ",bare=" + (m_walks[2] ? "on" : "off");
                bool const ok = value == "glyph=on,ends=off,bare=off";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the glyph gives Sprint its water walking, and only while Sprint runs)";
            }

        private:
            static constexpr uint32 kSprint = 2983;
            static constexpr uint32 kGlyph = 58039;
            static constexpr uint32 kWaterWalk = 61922;
            static constexpr size_t kSteps = 3;

            bool m_walks[kSteps] = { false, false, false };
            SpellCastResult m_cast[kSteps] = { SPELL_FAILED_UNKNOWN, SPELL_FAILED_UNKNOWN, SPELL_FAILED_UNKNOWN };
        };
    }

    void RegisterRogueSetsScenarios(Runner& r)
    {
        r.Register(new RogueSets());
        r.Register(new RogueSprintWater());
    }
}
