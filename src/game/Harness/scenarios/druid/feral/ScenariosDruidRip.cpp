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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDruidRip.cpp
 * @brief Rip (2412) and Glyph of Bloodletting (2413).
 */

namespace Harness
{
    namespace
    {
        /// What both scenarios share: two druids in Cat Form, each with a Rip of his own on the Camel.
        class DruidRipScenario : public DruidProofScenario
        {
        public:
            DruidRipScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kRip = 1079;
            static constexpr uint32 kCamelHealth = 50000000;

            void AfterStage(Player& p) override
            {
                StagedDruidScenario::AfterStage(p);
                m_cat = EnterForm(p, kCat);
            }

            /// The Camel with health for every hit of the scenario.
            static void Sturdy(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
            }

            /// `p`'s Rip with `combo` points, a plain hit armed and no tick of his crit (one roll a tick is armed);
            /// cast as his own, or `triggered` for the second druid. True when his Rip is on the Camel.
            static bool Rip(Player& p, Creature& camel, uint8 combo, bool triggered)
            {
                ReadyCast(p, kRip);
                SetCombo(p, camel, combo);
                p.setRegenTimer(REGEN_TIME_FULL);
                p.SetInFront(&camel);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kRip, triggered);
                DropForced();
                p.Combat().AttackStop();
                for (uint32 n = 0; n < kTickRolls; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                return camel.Auras().GetSpellAuraHolder(kRip, p.GetObjectGuid()) != NULL;
            }

            /// The second druid, in Cat Form and in his group; NULL when the stage failed.
            Player* Second()
            {
                Player* mate = FriendCaster(CLASS_DRUID);
                return mate && EnterForm(*mate, kCat) ? mate : NULL;
            }

            bool m_cat = false;

        private:
            static constexpr uint32 kTickRolls = 16;
        };

        /**
         * S2412 `druid-rip`: a level 85 druid in Cat Form with 10000 attack power rips the Camel at 5 combo points;
         * 1 s later his attack power goes to 20000, and every tick is read. Then he rips again and a second druid with
         * 10000 attack power rips beside him at 1 point, whose first tick is read.
         *
         * OK at `ticks=8,first=1892,last=1892,other=424`: 57 plus 160 a combo point (the client's scaled values) and
         * 0.0207 of the attack power a point (the text), held from the application. BUG at 1% of the attack power a
         * point: `ticks=8,first=1357,last=1357,other=317`.
         */
        class DruidRip : public DruidRipScenario
        {
        public:
            DruidRip() : DruidRipScenario("druid-rip", 2412, "druidRip") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(1000, 500), WaitRead(18000, 500), WaitRead(3000, 2500) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1079: 72 fields, fnv b2ae7100
{ 1079, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1082130432 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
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
                    Sturdy(*camel);
                    m_power = StageAttackPower(*p, 10000);
                    m_from = m_rec.Packets().size();
                    m_ripped = Rip(*p, *camel, 5, false);
                }
                else if (k == 1 && !atRead)
                {
                    m_power = m_power && StageAttackPower(*p, 20000);
                }
                else if (k == 2 && !atRead)
                {
                    m_ticks = TicksSince(m_rec, m_from, *p, kRip);
                    m_power = m_power && StageAttackPower(*p, 10000);
                    Player* mate = Second();
                    m_mate = mate != NULL && StageAttackPower(*mate, 10000);
                    if (!m_mate || !Rip(*p, *camel, 5, false))
                    {
                        return;
                    }
                    m_from = m_rec.Packets().size();
                    m_both = Rip(*mate, *camel, 1, true) &&
                             camel->Auras().GetSpellAuraHolder(kRip, p->GetObjectGuid()) != NULL;
                    m_second = mate;
                }
                else if (k == 2)
                {
                    if (m_second)
                    {
                        std::vector<int64> const ticks = TicksSince(m_rec, m_from, *m_second, kRip);
                        m_other = ticks.empty() ? -1 : ticks.front();
                    }
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_cat || !m_power || !m_ripped || !m_mate || !m_both)
                {
                    return "INVALID(Cat Form, the attack power, a Rip or the second druid did not hold)";
                }
                std::string const value = "ticks=" + std::to_string(m_ticks.size()) + ",first=" +
                                          std::to_string(m_ticks.empty() ? -1 : m_ticks.front()) + ",last=" +
                                          std::to_string(m_ticks.empty() ? -1 : m_ticks.back()) + ",other=" +
                                          std::to_string(m_other);
                bool const ok = value == "ticks=8,first=1892,last=1892,other=424";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "0.0207 of attack power a point and tick, held from the application)";
            }

        private:
            size_t m_from = 0;
            std::vector<int64> m_ticks;
            int64 m_other = -1;
            Player* m_second = NULL;
            bool m_power = false;
            bool m_ripped = false;
            bool m_mate = false;
            bool m_both = false;
        };

        /**
         * S2413 `druid-glyph-of-bloodletting`: druid A with the glyph (54815) and druid B both rip the Camel, which
         * turns its back to A. A strikes Shred, Mangle, Shred, Mangle; then he rips again and strikes one Shred.
         * `own` is the seconds added to A's Rip after each strike, `other` those added to B's, `again` those added to
         * A's new Rip, which starts longer by the time the old one had left to its next tick (at most one tick, 2 s).
         *
         * OK at `own=2/4/6/6,other=0,again=2`: effect 0 adds 2 s a strike, effect 1 holds 6 s at most for one Rip. BUG
         * `own=0/0/0/0,other=0,again=0`.
         */
        class DruidGlyphOfBloodletting : public DruidRipScenario
        {
        public:
            DruidGlyphOfBloodletting()
                : DruidRipScenario("druid-glyph-of-bloodletting", 2413, "druidGlyphOfBloodletting") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1079: 72 fields, fnv b2ae7100
{ 1079, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1082130432 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 5221: 72 fields, fnv 199fab74
{ 5221, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 425 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1079542546 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 54815: 49 fields, fnv 99a1926e
{ 54815, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 4672924418048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Sturdy(*camel);
                PutAura(p, kGlyph, p);
                Player* mate = Second();
                if (!mate || !p->Auras().HasAura(kGlyph) || !Rip(*p, *camel, 5, false) || !Rip(*mate, *camel, 1, true))
                {
                    return;
                }
                uint32 const strikes[] = { kShred, kMangle, kShred, kMangle };
                m_landed = true;
                for (uint32 i = 0; i < 4; ++i)
                {
                    m_landed = Strike(*p, *camel, strikes[i]) && m_landed;
                    m_own[i] = Added(*camel, *p);
                }
                m_other = Added(*camel, *mate);
                m_landed = Rip(*p, *camel, 5, false) && m_landed;
                m_fresh = Added(*camel, *p);
                m_landed = Strike(*p, *camel, kShred) && m_landed;
                m_again = Added(*camel, *p) - m_fresh;
                GroupBreak(*p);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || !m_done)
                {
                    return "BUG(the step did not run, or a druid's Rip or the glyph did not hold)";
                }
                if (!m_cat || !m_landed || m_fresh < 0 || m_fresh > 2)
                {
                    return "INVALID(Cat Form, a strike or the new Rip's own duration did not hold)";
                }
                std::string const value = "own=" + Slashed({ m_own[0], m_own[1], m_own[2], m_own[3] }) + ",other=" +
                                          std::to_string(m_other) + ",again=" + std::to_string(m_again);
                bool const ok = value == "own=2/4/6/6,other=0,again=2";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Shred and Mangle add 2 s to his own Rip, 6 s at most for one Rip)";
            }

        private:
            static constexpr uint32 kShred = 5221;
            static constexpr uint32 kMangle = 33876;
            static constexpr uint32 kGlyph = 54815;
            /// Rip's duration in the client data: 16 s.
            static constexpr int32 kRipMs = 16000;

            /// One strike of `p` at the Camel's back, a plain hit armed; true when it dealt damage.
            bool Strike(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                p.setRegenTimer(REGEN_TIME_FULL);
                camel.Place().Face(p.Where().BearingTo(camel.Where()));
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                DropForced();
                p.Combat().AttackStop();
                return HitsSince(m_rec, from, spell) == 1;
            }

            /// The seconds `caster`'s Rip on the Camel holds beyond the client's duration; -1 when there is none.
            static int64 Added(Creature const& camel, Player const& caster)
            {
                SpellAuraHolder const* rip = camel.Auras().GetSpellAuraHolder(kRip, caster.GetObjectGuid());
                return rip ? int64((rip->GetAuraMaxDuration() - kRipMs) / int32(IN_MILLISECONDS)) : -1;
            }

            int64 m_own[4] = { -1, -1, -1, -1 };
            int64 m_other = -1;
            int64 m_fresh = -1;
            int64 m_again = -1;
            bool m_landed = false;
            bool m_done = false;
        };
    }

    void RegisterDruidRipScenarios(Runner& r)
    {
        r.Register(new DruidRip());
        r.Register(new DruidGlyphOfBloodletting());
    }
}
