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
#include "data/records/CreatureRecords.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "entities/unit/UnitCombat.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightGargoyle.cpp
 * @brief Summon Gargoyle's scenarios: whom the gargoyle fights and how long it stays (2349) and what its strike does
 * (2350).
 */

namespace Harness
{
    namespace
    {
        /// What the two scenarios share: a level 85 death knight with a two-hander and no presence, and the gargoyle of
        /// 49206 cast triggered at the Camel.
        class DeathKnightGargoyleProof : public DeathKnightProofScenario
        {
        public:
            DeathKnightGargoyleProof(char const* name, int order, char const* ownCategory)
                : DeathKnightProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kSummon = 49206;
            static constexpr uint32 kStrike = 51963;
            static constexpr uint32 kEntry = 27829;
            static constexpr uint32 kCamelHealth = 50000000;

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
            }

            bool TakesDamage() const override { return true; }      // the Camels may strike back

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49206: 72 fields, fnv c0629480
{ 49206, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27829 }, { "eff0.EffectMiscValue_1", 209 }, { "eff0.EffectRadiusIndex_0", 15 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 61777 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 61777: 26 fields, fnv 04fa2fde
{ 61777, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50515 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50514 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50514: 26 fields, fnv d1f0ddcb
{ 50514, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 50515 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50524 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50524: 26 fields, fnv 850d8a29
{ 50524, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 8 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51963: 26 fields, fnv 1f31fe93
{ 51963, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectBonusCoefficient", 1055387550 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77515: 49 fields, fnv c9f3b649
{ 77515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.EffectSpellClassMask.Flags", 432345564227567616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 57933: 26 fields, fnv 5edcf018
{ 57933, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            /// His gargoyle; NULL for none.
            static Pet* Gargoyle(Player& p)
            {
                std::vector<Pet*> const found = GuardiansOf(p, kEntry);
                return found.empty() ? NULL : found.front();
            }

            static void Sturdy(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
            }

            /// 49206 cast at the Camel. Whether the template is the one the world update leaves (it can be fought and
            /// has no melee attack), the gargoyle stands and the Camel holds the summon's aura of his.
            bool Summon(Player& p, Creature& camel)
            {
                Sturdy(camel);
                CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(kEntry);
                bool const row = info && info->UnitFlags == 8 && (info->ExtraFlags & CREATURE_FLAG_EXTRA_NO_MELEE);
                p.CastSpell(&camel, kSummon, true);
                return row && Gargoyle(p) && camel.Auras().GetSpellAuraHolder(kSummon, p.GetObjectGuid());
            }

            /// The damage lines of the strike by the unit `attacker` since packet `from`, in the order sent.
            std::vector<Trace::SpellDamageLog> Strikes(size_t from, uint64 attacker) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                std::vector<Trace::SpellDamageLog> lines;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.attacker == attacker && hit.spell == kStrike)
                    {
                        lines.push_back(hit);
                    }
                }
                return lines;
            }

            bool m_hands = false;
            bool m_summoned = false;
        };

        // --- 2349 --------------------------------------------------------------------------------------------------

        /**
         * S2349 `deathknight-gargoyle`: the gargoyle summoned at the first Camel, a second one 2 yards aside; 5.5 s
         * later he attacks the second, at 13.5 s the first dies, at 19.5 s he stops. `casts`: at least ten strikes
         * landed; `wait`: the second after the summon in which its first cast started; `melee`: its white swings;
         * `keeps`: every strike before the first Camel's death hit that one, though he had turned to the second;
         * `then`: a strike hit the second after it; `stays`: the seconds it stays.
         *
         * OK at `casts=yes,wait=4,melee=0,keeps=yes,then=yes,stays=30`.
         */
        class DeathKnightGargoyle : public DeathKnightGargoyleProof
        {
        public:
            DeathKnightGargoyle()
                : DeathKnightGargoyleProof("deathknight-gargoyle", 2349, "deathknightGargoyle") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 2.0f) };
            }

            /// Half a second, then whole seconds, so that the step's number is the second its read falls in. The steps
            /// after the first Camel's death act on the second.
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps = { WaitRead(500, 400) };
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    Step step = WaitRead(1000, 990);
                    step.target = k > kKill ? 1 : 0;
                    steps.push_back(step);
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p || st.targets.size() < 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                Creature* first = Get(st.targets[0]);
                Creature* second = Get(st.targets[1]);
                if (atRead)
                {
                    ReadStepEnd(st, k, *p);
                }
                else if (k == 0 && first && second)
                {
                    Sturdy(*second);
                    m_from = m_rec.Packets().size();
                    m_summoned = Summon(*p, *first);
                    if (Pet* gargoyle = Gargoyle(*p))
                    {
                        m_guid = gargoyle->GetObjectGuid().GetRawValue();
                        DropForced();
                        for (uint32 n = 0; n < 30; ++n)
                        {
                            Force(*gargoyle, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                        }
                    }
                }
                else if (k == kTurn && second)
                {
                    // his swings land, so that the second Camel keeps him in combat when the first dies
                    for (uint32 n = 0; n < 4; ++n)
                    {
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    }
                    p->Combat().Attack(second, true);
                }
                else if (k == kKill && first)
                {
                    m_killAt = m_rec.Packets().size();
                    first->SetHealth(0);
                    first->SetDeathState(JUST_DIED);
                }
                else if (k == kStop)
                {
                    p->Combat().AttackStop();
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_hands || !m_summoned || st.targets.size() < 2 || !m_killAt)
                {
                    return "INVALID(the template row, the gargoyle or the Camel's aura is missing)";
                }
                uint64 const first = st.targets[0].GetRawValue();
                uint64 const second = st.targets[1].GetRawValue();
                std::vector<Trace::SpellDamageLog> const all = Strikes(m_from, m_guid);
                size_t const after = Strikes(m_killAt, m_guid).size();
                size_t const before = all.size() - std::min(all.size(), after);
                bool keeps = before > 0;
                bool then = false;
                for (size_t i = 0; i < all.size(); ++i)
                {
                    keeps = keeps && (i >= before || all[i].target == first);
                    then = then || (i >= before && all[i].target == second);
                }
                bool const casts = all.size() >= 10;
                std::string const value = std::string("casts=") + Word(casts) + ",wait=" +
                                          (m_wait < 0 ? std::string("none") : std::to_string(m_wait)) +
                                          ",melee=" + std::to_string(m_melee) + ",keeps=" + Word(keeps) + ",then=" +
                                          Word(then) + ",stays=" + std::to_string(m_stays);
                bool const ok = casts && m_wait == 4 && m_melee == 0 && keeps && then && m_stays == 30;
                std::string const detail = "it only casts, keeps to its first target until that dies and stays 30 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSteps = 42;
            static constexpr uint32 kTurn = 6;
            static constexpr uint32 kKill = 14;
            static constexpr uint32 kStop = 20;

            /// The starts of its casts of the strike since the summon; no other unit of the run casts it.
            uint32 CastStarts() const
            {
                std::string const text = "spell=" + std::to_string(kStrike) + " ";
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                uint32 starts = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    std::string fields;
                    if (packets[i].opcode == SMSG_SPELL_START && !packets[i].payload.empty() &&
                        Trace::DecodeSpellCast(false, &packets[i].payload[0], packets[i].payload.size(), m_rec.Roles(),
                                               fields) && fields.find(text) == 0)
                    {
                        ++starts;
                    }
                }
                return starts;
            }

            void ReadStepEnd(St const& /*st*/, uint32 k, Player& p)
            {
                if (m_wait < 0 && m_guid && CastStarts() > 0)
                {
                    m_wait = int32(k);
                }
                if (Pet* gargoyle = Gargoyle(p))
                {
                    m_melee = std::max(m_melee, SwingsSince(m_rec, m_from, *gargoyle));
                }
                else if (!m_stays)
                {
                    m_stays = k;
                }
            }

            size_t m_from = 0;
            size_t m_killAt = 0;
            uint64 m_guid = 0;
            int32 m_wait = -1;
            uint32 m_melee = 0;
            uint32 m_stays = 0;
        };

        // --- 2350 --------------------------------------------------------------------------------------------------

        /**
         * S2350 `deathknight-gargoyle-strike`: the gargoyle summoned at the Camel, then, before its own first cast, the
         * strike cast by it by call, a step each: plain, critical, with Dreadblade 77515 at 8 mastery points and Tricks
         * of the Trade's 57933 (all damage 15 percent up) on him, and with his attack power doubled. `base`: the plain
         * strike less 0.453 of his attack power at the summon is 225 within 1 percent (35 scaled by the gargoyle's
         * level less the strike's spell level 20); `crit`: the critical strike in percent of the plain one; `percents`
         * and `power`: those strikes in percent of the plain one.
         * Each has landed when the next is cast, and what a step puts on him stays until then.
         *
         * OK at `base=yes,crit=200,percents=100,power=100`.
         */
        class DeathKnightGargoyleStrike : public DeathKnightGargoyleProof
        {
        public:
            DeathKnightGargoyleStrike()
                : DeathKnightGargoyleProof("deathknight-gargoyle-strike", 2350, "deathknightGargoyleStrike") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(500, 400), WaitRead(1000, 900), WaitRead(1000, 900), WaitRead(1000, 900),
                         WaitRead(1000, 900) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    if (k > 0)
                    {
                        std::vector<Trace::SpellDamageLog> const lines = Strikes(m_from, m_guid);
                        m_amount[k - 1] = lines.size() == 1 ? int64(lines[0].damage) : 0;
                        m_crit[k - 1] = lines.size() == 1 && (lines[0].hitInfo & SPELL_HIT_TYPE_CRIT) != 0;
                        m_rec.Note("his attack power at the summon " + std::to_string(m_power) + ", strike " +
                                   std::to_string(k) + " dealt " + std::to_string(m_amount[k - 1]));
                    }
                    if (k == 4)
                    {
                        p->HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(m_power), false);
                    }
                    return;
                }
                if (k == 0)
                {
                    m_power = int32(p->GetTotalAttackPowerValue(BASE_ATTACK));
                    m_summoned = Summon(*p, *camel);
                    Pet* gargoyle = Gargoyle(*p);
                    m_guid = gargoyle ? gargoyle->GetObjectGuid().GetRawValue() : 0;
                    return;
                }
                Pet* gargoyle = Gargoyle(*p);
                if (!gargoyle)
                {
                    return;
                }
                if (k == 3)
                {
                    p->SetFloatValue(PLAYER_MASTERY, 8.0f);
                    PutAura(p, kDreadblade, p);
                    PutAura(p, kAllDamage, p);
                    m_dreadblade = AmountOf(*p, kDreadblade, EFFECT_INDEX_0);
                    m_allDamage = AmountOf(*p, kAllDamage, EFFECT_INDEX_0);
                }
                else if (k == 4)
                {
                    p->Auras().RemoveAurasDueToSpell(kDreadblade);
                    p->Auras().RemoveAurasDueToSpell(kAllDamage);
                    p->HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(m_power), true);
                    m_doubled = int32(p->GetTotalAttackPowerValue(BASE_ATTACK));
                }
                m_from = m_rec.Packets().size();
                Strike(*gargoyle, *camel, k == 2);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_hands || !m_summoned || m_power <= 0 || m_dreadblade != 20 || m_allDamage != 15 ||
                    m_doubled < 2 * m_power - 1 || !m_amount[0] || !m_amount[1] || !m_amount[2] || !m_amount[3] ||
                    m_crit[0] || !m_crit[1] || m_crit[2] || m_crit[3])
                {
                    return "INVALID(the gargoyle, a strike, its roll, an aura of his or the attack power did not hold)";
                }
                double const share = std::floor(double(m_power) * double(0.453f));
                bool const base = std::fabs(double(m_amount[0]) - share - 225.0) <= 2.25;
                int64 const crit = Percent(m_amount[1]);
                int64 const percents = Percent(m_amount[2]);
                int64 const power = Percent(m_amount[3]);
                std::string const value = std::string("base=") + Word(base) + ",crit=" + std::to_string(crit) +
                                          ",percents=" + std::to_string(percents) + ",power=" + std::to_string(power);
                bool const ok = base && crit == 200 && percents == 100 && power == 100;
                std::string const detail = "the strike takes his attack power at the summon, doubles on a critical "
                                           "strike and takes none of his percents";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSteps = 5;
            static constexpr uint32 kDreadblade = 77515;
            static constexpr uint32 kAllDamage = 57933;

            /// `amount` in percent of the plain strike, rounded.
            int64 Percent(int64 amount) const
            {
                return int64(std::llround(100.0 * double(amount) / double(m_amount[0])));
            }

            /// The strike cast by the gargoyle at the Camel, triggered: a hit, critical when `crit`, with no resist. A
            /// triggered cast keeps its cast time, so its cast speed is 0 for this one: the strike flies at once.
            static void Strike(Pet& gargoyle, Creature& camel, bool crit)
            {
                Sturdy(camel);
                gargoyle.SetInFront(&camel);
                DropForced();
                Force(gargoyle, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(gargoyle, Combat::ForcedRoll::SpecialCrit,
                      crit ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
                Force(gargoyle, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                float const speed = gargoyle.GetFloatValue(UNIT_MOD_CAST_SPEED);
                gargoyle.SetFloatValue(UNIT_MOD_CAST_SPEED, 0.0f);
                gargoyle.CastSpell(&camel, kStrike, true);
                gargoyle.SetFloatValue(UNIT_MOD_CAST_SPEED, speed);
            }

            size_t m_from = 0;
            uint64 m_guid = 0;
            int32 m_power = 0;
            int32 m_doubled = 0;
            int32 m_dreadblade = -1;
            int32 m_allDamage = -1;
            int64 m_amount[4] = {};
            bool m_crit[4] = {};
        };
    }

    void RegisterDeathKnightGargoyleScenarios(Runner& r)
    {
        r.Register(new DeathKnightGargoyle());
        r.Register(new DeathKnightGargoyleStrike());
    }
}
