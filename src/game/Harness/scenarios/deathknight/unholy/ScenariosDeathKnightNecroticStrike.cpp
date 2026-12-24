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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightNecroticStrike.cpp
 * @brief The scenarios of Necrotic Strike: its heal absorb (2275) and the absorbs of two knights on one target (2276).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kNecroticStrike = 73975;

        /// The points the heal absorbs of `unit` still hold, all of them.
        int64 HealAbsorbLeft(Unit const& unit)
        {
            int64 left = 0;
            for (Aura const* aura : unit.Auras().GetAurasByType(SPELL_AURA_HEAL_ABSORB))
            {
                left += aura->GetModifier()->m_amount;
            }
            return left;
        }

        /// What a heal of `heal` on `unit` gives past its heal absorbs, which it spends.
        uint32 HealPast(Unit& unit, uint32 heal)
        {
            uint32 absorbed = 0;
            unit.Combat().CalculateHealAbsorb(heal, &absorbed);
            return heal - absorbed;
        }

        /// The cast speed field of `unit` in thousandths: 1000 unslowed, 1300 under one slow of 30 percent.
        int64 CastSpeed(Unit const& unit)
        {
            return int64(unit.GetFloatValue(UNIT_MOD_CAST_SPEED) * 1000.0f + 0.5f);
        }

        /**
         * S2275 `deathknight-necrotic-strike`: a level 85 human death knight with a two-hander and a Camel three yards
         * ahead, his attack power set to 10000 by call. One step (at 0.3 s): a strike 73975 (triggered, its hit
         * forced), a heal of 3000, a second strike, then healing of 20000, each heal put through the heal absorbs by
         * call. The absorb held is read after each of the four. Then a friend with 1583 resilience rating (20.0056
         * percent at level 85: 79.127846 rating a percent in the client data) has the knight's absorb put on him twice
         * by call, the amount read each time.
         *
         * `held=<a>/<b>/<c>/<d>,healed=<what the last heal gave>,resilient=<first>/<second>`. OK at
         * `held=7000/4000/11000/0,healed=9000,resilient=5600/11200`: 70 percent of the attack power, what is left added
         * by the new hit, and on the friend each new share less his resilience (1400 of 7000). The note holds the
         * Camel's cast speed under the strike (1300 for the client's 30 percent slower casting).
         */
        class DeathKnightNecroticStrike : public DeathKnightProofScenario
        {
        public:
            DeathKnightNecroticStrike()
                : DeathKnightProofScenario("deathknight-necrotic-strike", 2275, "necroticStrike") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 73975: 72 fields, fnv 5378e48b
{ 73975, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 301 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                m_armed = GiveTwoHander(*p) != NULL;
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                p->SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
                m_attackPower = uint32(p->GetTotalAttackPowerValue(BASE_ATTACK));

                Strike(*p, *camel);
                m_first = HealAbsorbLeft(*camel);
                m_speed = CastSpeed(*camel);
                HealPast(*camel, 3000);
                m_second = HealAbsorbLeft(*camel);
                Strike(*p, *camel);
                m_third = HealAbsorbLeft(*camel);
                m_healed = HealPast(*camel, 20000);
                m_fourth = HealAbsorbLeft(*camel);

                if (Player* mate = FriendCaster(CLASS_WARRIOR))
                {
                    mate->ApplyRatingMod(CR_RESILIENCE_DAMAGE_TAKEN, kResilience, true);
                    m_resilient = PutOn(*mate, *p);
                    m_resilientAgain = PutOn(*mate, *p);
                    mate->Auras().RemoveAurasDueToSpell(kNecroticStrike);
                    GroupBreak(*p);
                }
                m_rec.Note("on a resilient friend " + std::to_string(m_resilient) + "/" +
                           std::to_string(m_resilientAgain));
                m_rec.Note("attack power " + U(m_attackPower) + ", cast speed under the strike " +
                           std::to_string(m_speed) + " (thousandths), absorb held " + std::to_string(m_first) + "/" +
                           std::to_string(m_second) + "/" + std::to_string(m_third) + "/" + std::to_string(m_fourth) +
                           ", the last heal gave " + U(m_healed));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_armed || m_attackPower != uint32(kAttackPower))
                {
                    return "BUG(the step did not run or the stage did not hold)";
                }
                std::string const value = "held=" + std::to_string(m_first) + "/" + std::to_string(m_second) + "/" +
                                          std::to_string(m_third) + "/" + std::to_string(m_fourth) + ",healed=" +
                                          std::to_string(m_healed) + ",resilient=" + std::to_string(m_resilient) +
                                          "/" + std::to_string(m_resilientAgain);
                bool const ok = m_first == 7000 && m_second == 4000 && m_third == 11000 && m_fourth == 0 &&
                                m_healed == 9000 && m_resilient == 5600 && m_resilientAgain == 11200;
                std::string const detail = "the strike absorbs 70 percent of his attack power, less the target's "
                                           "resilience, and a new hit adds to what is left";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static void Strike(Player& p, Creature& camel)
            {
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kNecroticStrike, true);
                p.Combat().AttackStop();
                DropForced();
            }

            /// `caster`'s 73975 absorb effect put on `target` by call, made with the client's value; the amount it was
            /// given, -1 when the holder is not on it.
            static int32 PutOn(Unit& target, Unit& caster)
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(kNecroticStrike);
                if (!spell)
                {
                    return -1;
                }
                SpellAuraHolder* holder = CreateSpellAuraHolder(spell, &target, &caster, NULL);
                int32 points = 1;
                holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &points, holder, &target, &caster, NULL),
                                EFFECT_INDEX_0);
                if (!target.Auras().AddSpellAuraHolder(holder))
                {
                    return -1;
                }
                return AmountOf(target, kNecroticStrike, EFFECT_INDEX_0, caster.GetObjectGuid());
            }

            static constexpr int32 kResilience = 1583;
            static constexpr int32 kAttackPower = 10000;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            int64 m_first = 0;
            int64 m_second = 0;
            int64 m_third = 0;
            int64 m_fourth = 0;
            int64 m_speed = 0;
            int32 m_resilient = 0;
            int32 m_resilientAgain = 0;
            uint32 m_healed = 0;
            uint32 m_attackPower = 0;
            bool m_armed = false;
        };

        /**
         * S2276 `deathknight-heal-absorb-two-knights`: two level 85 death knights, the staged one and a friend, and the
         * Camel. One step (at 0.3 s): the absorb of each put on the Camel by call with 73975's absorb and slow effects,
         * the staged knight's 1000 first, then the friend's 5000; a heal of 2000; then a heal that spends the rest.
         * Then both are put on again, his first, and the friend's, the second, is taken off by call before his.
         *
         * `left=<points held after the heal of 2000>,slow=<cast speed with both up>/<after that heal>/<after all>,
         * other=<cast speed after the second is taken off>/<after the first too>`. OK at
         * `left=4000,slow=1300/1300/1000,other=1300/1000`: each knight's absorb stands and is spent alone, and the two
         * slow the target once, whichever goes first.
         */
        class DeathKnightHealAbsorbTwoKnights : public DeathKnightProofScenario
        {
        public:
            DeathKnightHealAbsorbTwoKnights()
                : DeathKnightProofScenario("deathknight-heal-absorb-two-knights", 2276, "healAbsorbTwoKnights") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 73975: 72 fields, fnv 5378e48b
{ 73975, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 301 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                Player* mate = FriendCaster(CLASS_DEATH_KNIGHT);
                if (!mate)
                {
                    return;
                }
                m_put = Put(*camel, *p, 1000);
                m_put = Put(*camel, *mate, 5000) && m_put;
                m_both = CastSpeed(*camel);
                HealPast(*camel, 2000);
                m_left = HealAbsorbLeft(*camel);
                m_one = CastSpeed(*camel);
                HealPast(*camel, 10000);
                m_none = CastSpeed(*camel);
                m_put = Put(*camel, *p, 5000) && m_put;
                m_put = Put(*camel, *mate, 1000) && m_put;
                TakeOff(*camel, *mate);
                m_secondGone = CastSpeed(*camel);
                TakeOff(*camel, *p);
                m_bothGone = CastSpeed(*camel);
                m_rec.Note("absorb left " + std::to_string(m_left) + ", cast speed " + std::to_string(m_both) + "/" +
                           std::to_string(m_one) + "/" + std::to_string(m_none) + ", the second taken off first " +
                           std::to_string(m_secondGone) + "/" + std::to_string(m_bothGone) + " (thousandths)");
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_put)
                {
                    return "BUG(the step did not run or an absorb was not put)";
                }
                std::string const value = "left=" + std::to_string(m_left) + ",slow=" + std::to_string(m_both) + "/" +
                                          std::to_string(m_one) + "/" + std::to_string(m_none) + ",other=" +
                                          std::to_string(m_secondGone) + "/" + std::to_string(m_bothGone);
                bool const ok = m_left == 4000 && m_both == 1300 && m_one == 1300 && m_none == 1000 &&
                                m_secondGone == 1300 && m_bothGone == 1000;
                std::string const detail = "each knight's absorb stands and is spent alone; together they slow once";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `caster`'s 73975 put on `target`, its absorb holding `amount` whatever the cast would give it, its slow
            /// the client's 30. True when the holder is on it.
            static bool Put(Unit& target, Unit& caster, int32 amount)
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(kNecroticStrike);
                if (!spell)
                {
                    return false;
                }
                SpellAuraHolder* holder = CreateSpellAuraHolder(spell, &target, &caster, NULL);
                int32 points = amount;
                int32 slow = -30;
                holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &points, holder, &target, &caster, NULL),
                                EFFECT_INDEX_0);
                holder->AddAura(CreateAura(spell, EFFECT_INDEX_2, &slow, holder, &target, &caster, NULL),
                                EFFECT_INDEX_2);
                if (!target.Auras().AddSpellAuraHolder(holder))
                {
                    return false;
                }
                holder->GetAuraByEffectIndex(EFFECT_INDEX_0)->GetModifier()->m_amount = amount;
                return true;
            }

            /// `caster`'s holder of 73975 taken off `target`; nothing when it holds none.
            static void TakeOff(Unit& target, Unit const& caster)
            {
                if (SpellAuraHolder* holder =
                        target.Auras().GetSpellAuraHolder(kNecroticStrike, caster.GetObjectGuid()))
                {
                    target.Auras().RemoveSpellAuraHolder(holder);
                }
            }

            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            int64 m_secondGone = 0;
            int64 m_bothGone = 0;
            int64 m_left = 0;
            int64 m_both = 0;
            int64 m_one = 0;
            int64 m_none = 0;
            bool m_put = false;
        };
    }

    void RegisterDeathKnightNecroticStrikeScenarios(Runner& r)
    {
        r.Register(new DeathKnightNecroticStrike());
        r.Register(new DeathKnightHealAbsorbTwoKnights());
    }
}
