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

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueFinishers.cpp
 * @brief Eviscerate (2880), and what Rupture and Envenom keep as they are (2881).
 */

namespace Harness
{
    namespace
    {
        /// What both scenarios share: one finisher at the Camel with chosen combo points and a forced outcome.
        class RogueFinisherScenario : public RogueProofScenario
        {
        public:
            RogueFinisherScenario(char const* name, int order, char const* ownCategory)
                : RogueProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kEviscerate = 2098;
            static constexpr uint32 kRupture = 1943;
            static constexpr uint32 kEnvenom = 32645;
            static constexpr uint32 kCamelHealth = 50000000;

            std::vector<uint32> KitSpells() const override { return { kEviscerate, kRupture, kEnvenom }; }

            static void Ready(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
            }

            /// `p`'s attack power set to `total`; whether he holds it after.
            static bool AttackPower(Player& p, int32 total)
            {
                SetAttackPower(p, total);
                return std::fabs(p.GetTotalAttackPowerValue(BASE_ATTACK) - float(total)) < 0.01f;
            }

            /// `spell` cast as his own with `combo` points and `hit` armed, no crit and no partial resist.
            void Finish(Player& p, Creature& camel, uint32 spell, uint8 combo, Combat::ForcedOutcome hit)
            {
                ReadyAgain(p, spell);
                SetCombo(p, camel, combo);
                ArmStrike(p, hit);
                Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                SpellCastResult const result = Strike(p, camel, spell);
                DropForced();
                p.Combat().AttackStop();
                if (result != SPELL_CAST_OK)
                {
                    m_refused = true;
                    m_rec.Note("cast of " + U(spell) + " refused: " + RefusalName(int32(result)));
                }
            }

            /// The damage of one finisher that hit; -1 when it dealt no one damage line.
            int64 Hit(Player& p, Creature& camel, uint32 spell, uint8 combo)
            {
                size_t const from = m_rec.Packets().size();
                Finish(p, camel, spell, combo, Combat::ForcedOutcome::Hit);
                std::vector<int64> const hits = DamagesSince(m_rec, from, p, spell);
                return hits.size() == 1 ? hits.front() : -1;
            }

            bool m_refused = false;
        };

        /**
         * S2880 `rogue-eviscerate`: a level 85 rogue with 100000 attack power casts Eviscerate at an unarmored Camel,
         * with 1 and 5 combo points, then with 5 and a dodge.
         *
         * OK at `one=ok,five=ok,dodge=5`: 535 a point (the client) and 9.1% of attack power a point (the text), half of
         * 366 up or down: 9818 to 10184 with 1 point, 48358 to 48724 with 5; a dodged one keeps its points. BUG at a
         * random 3 to 7% of attack power a point: `one=low,five=low,dodge=5`.
         */
        class RogueEviscerate : public RogueFinisherScenario
        {
        public:
            RogueEviscerate() : RogueFinisherScenario("rogue-eviscerate", 2880, "rogueEviscerate") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Ready(*camel);
                m_power = AttackPower(*p, 100000);
                m_one = Hit(*p, *camel, kEviscerate, 1);
                m_five = Hit(*p, *camel, kEviscerate, 5);
                Finish(*p, *camel, kEviscerate, 5, Combat::ForcedOutcome::Dodge);
                m_kept = int64(p->GetComboPoints());
                m_rec.Note("eviscerate with 1 point " + std::to_string(m_one) + ", with 5 " + std::to_string(m_five));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_power || m_refused || m_one < 0 || m_five < 0)
                {
                    return "INVALID(his attack power did not take the staged value, or a finisher did not hit)";
                }
                std::string const value = std::string("one=") + Range(m_one, 9818, 10184) +
                                          ",five=" + Range(m_five, 48358, 48724) + ",dodge=" + std::to_string(m_kept);
                bool const ok = value == "one=ok,five=ok,dodge=5";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Eviscerate takes 9.1% of attack power for each combo point; a dodge keeps the points)";
            }

        private:
            static constexpr uint32 kActMs = 1500;

            static char const* Range(int64 damage, int64 least, int64 most)
            {
                return damage < least ? "low" : damage > most ? "high" : "ok";
            }

            int64 m_one = -1;
            int64 m_five = -1;
            int64 m_kept = -1;
            bool m_power = false;
        };

        /**
         * S2881 `rogue-finishers-kept`: a level 85 rogue with 10000 attack power and a second rogue. Rupture with 5
         * points (his attack power raised to 20000 a second later), then with 1; then 5 doses of Deadly Poison of each
         * rogue on the Camel and Envenom with 3 points; Envenom with 5 points and the item aura 37169; 5 doses again,
         * Master Poisoner (58410) and Envenom with 5 points.
         *
         * OK and BUG alike (a guard) at `rup5=8:617,rup1=312,env=3420,own=2,other=5,item=2480,keep=5700:5`: Rupture's
         * tick is 142 + 20 a point + its share of attack power, fixed when put on; Envenom 240 and 9% of attack power a
         * dose of his own, 40 a point with the item, and Master Poisoner keeps the doses.
         */
        class RogueFinishersKept : public RogueFinisherScenario
        {
        public:
            RogueFinishersKept() : RogueFinisherScenario("rogue-finishers-kept", 2881, "rogueFinishersKept") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(1000), Wait(17000), Wait(10000), Wait(1500) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32645: 72 fields, fnv 95374dcf
{ 32645, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 118 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 18 }, { "eff2.EffectSpellClassMask.Flags", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37169: 26 fields, fnv 1f1598b2
{ 37169, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 34359869440 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58410: 72 fields, fnv 46e1115a
{ 58410, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff0.EffectTriggerSpell", 93068 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 246 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 93068: 26 fields, fnv de363160
{ 93068, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                    Ready(*camel);
                    Player* mate = FriendCaster(CLASS_ROGUE);
                    m_mate = mate ? mate->GetObjectGuid() : ObjectGuid();
                    m_friend = mate;
                    m_power = AttackPower(*p, 10000);
                    Rupture(*p, *camel, 5, 8);
                }
                else if (k == 1)
                {
                    m_power = AttackPower(*p, 20000) && m_power;
                }
                else if (k == 2)
                {
                    m_five = TicksSince(m_rec, m_from, *p, kRupture);
                    m_power = AttackPower(*p, 10000) && m_power;
                    Rupture(*p, *camel, 1, 4);
                }
                else
                {
                    m_one = TicksSince(m_rec, m_from, *p, kRupture);
                    Envenoms(*p, *camel);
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
                if (!m_power || m_refused || !m_doses || m_env < 0 || m_item < 0 || m_keep < 0)
                {
                    return "INVALID(the attack power, a second rogue, the doses, an aura or a finisher did not hold)";
                }
                std::string const value = "rup5=" + std::to_string(m_five.size()) + ":" + Ticks(m_five) +
                                          ",rup1=" + (m_one.size() == 4 ? Ticks(m_one)
                                                      : std::to_string(m_one.size()) + ":" + Ticks(m_one)) +
                                          ",env=" + std::to_string(m_env) + ",own=" + std::to_string(m_own) +
                                          ",other=" + std::to_string(m_other) + ",item=" + std::to_string(m_item) +
                                          ",keep=" + std::to_string(m_keep) + ":" + std::to_string(m_left);
                bool const ok = value == "rup5=8:617,rup1=312,env=3420,own=2,other=5,item=2480,keep=5700:5";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Rupture keeps its tick, Envenom takes the rogue's own doses and Master Poisoner keeps them)";
            }

        private:
            static constexpr uint32 kDeadlyPoison = 2818;
            static constexpr uint32 kItemAura = 37169;
            static constexpr uint32 kMasterPoisoner = 58410;
            static constexpr uint32 kSteps = 4;

            /// One value when every tick is the same, else the ticks in order.
            static std::string Ticks(std::vector<int64> const& ticks)
            {
                for (int64 tick : ticks)
                {
                    if (tick != ticks.front())
                    {
                        return Slashed(ticks);
                    }
                }
                return ticks.empty() ? "none" : std::to_string(ticks.front());
            }

            /// Rupture with `combo` points; no crit is armed for each of its `ticks`.
            void Rupture(Player& p, Creature& camel, uint8 combo, uint32 ticks)
            {
                m_from = m_rec.Packets().size();
                Finish(p, camel, kRupture, combo, Combat::ForcedOutcome::Hit);
                for (uint32 n = 0; n < ticks; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            /// Five casts of Deadly Poison by `by` at the Camel, each landing; whether he has five doses there.
            static bool FiveDoses(Player& by, Creature& camel)
            {
                for (uint32 n = 0; n < 5; ++n)
                {
                    ArmPoison(by, Combat::ForcedOutcome::Hit);
                    by.CastSpell(&camel, kDeadlyPoison, true);
                    DropForced();
                }
                by.Combat().AttackStop();
                return Doses(camel, kDeadlyPoison, by.GetObjectGuid()) == 5;
            }

            void Envenoms(Player& p, Creature& camel)
            {
                ObjectGuid const rogue = p.GetObjectGuid();
                if (!m_friend)
                {
                    return;
                }
                bool doses = !camel.Auras().HasAura(kRupture) && FiveDoses(p, camel);
                doses = FiveDoses(*m_friend, camel) && doses;
                m_env = Hit(p, camel, kEnvenom, 3);
                m_own = Doses(camel, kDeadlyPoison, rogue);
                m_other = Doses(camel, kDeadlyPoison, m_mate);
                p.CastSpell(&p, kItemAura, true);
                doses = p.Auras().HasAura(kItemAura) && doses;
                m_item = Hit(p, camel, kEnvenom, 5);
                p.Auras().RemoveAurasDueToSpell(kItemAura);
                doses = FiveDoses(p, camel) && doses;
                p.CastSpell(&p, kMasterPoisoner, true);
                doses = p.Auras().HasAura(kMasterPoisoner) && doses;
                m_keep = Hit(p, camel, kEnvenom, 5);
                m_left = Doses(camel, kDeadlyPoison, rogue);
                m_doses = doses;
            }

            Player* m_friend = NULL;
            ObjectGuid m_mate;
            size_t m_from = 0;
            std::vector<int64> m_five;
            std::vector<int64> m_one;
            int64 m_env = -1;
            int64 m_item = -1;
            int64 m_keep = -1;
            uint32 m_own = 0;
            uint32 m_other = 0;
            uint32 m_left = 0;
            bool m_power = false;
            bool m_doses = false;
        };
    }

    void RegisterRogueFinishersScenarios(Runner& r)
    {
        r.Register(new RogueEviscerate());
        r.Register(new RogueFinishersKept());
    }
}
