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

#include "Harness/scenarios/hunter/survival/HunterSurvivalPrints.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterImprovedSting.cpp
 * @brief The hit Improved Serpent Sting adds to a sting that is put on (2777), and what it breaks (3950).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2777 `hunter-improved-serpent-sting`: ranged attack power 10000. Serpent Sting on the Camel with the talent's
         * rank 1 (19464) and rank 2 (82834) cast on him; with rank 2, Noxious Stings 53296: a fresh sting, then a recast
         * over it; Essence of the Viper with his mastery held at 50; a critical hit without and with Toxicology 82833;
         * a Cobra Shot on a sting; a sting on a Camel immune to Nature; last one sting's ticks over its whole life.
         *
         * `ranks=<rank 1>/<rank 2>,noxious=<fresh>/<recast>,mastery=<hit>,crit=<hit>/<with Toxicology>,cobra=<hit>,
         * immune=<hit>,ticks=<n>:<amount>`: the damage of 83077, 0 when none came. A tick is 460 + 800, five of them
         * 6300.
         *
         * BUG `ranks=0/0,noxious=0/0,mastery=0,crit=0/0,cobra=0,immune=0,ticks=5:1260`, OK
         * `ranks=945/1890,noxious=1890/2079,mastery=2835,crit=3780/5670,cobra=0,immune=0,ticks=5:1260`: 15 / 30% of a
         * full sting, Noxious Stings of a standing sting on it, the mastery once, 200% critical and 300% with
         * Toxicology.
         */
        class HunterImprovedSerpentSting : public HunterProofScenario
        {
        public:
            HunterImprovedSerpentSting()
                : HunterProofScenario("hunter-improved-serpent-sting", 2777, "hunterImprovedSerpentSting") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSting, kCobraShot }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, WaitRead(kStepMs, kReadMs));
                steps.back() = WaitRead(kLifeMs + kStepMs, kLifeMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HunterStingPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    Read(k, *p, *camel);
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                p->SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 0.0f);
                Act(k, *p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (m_power != kPower || !m_held)
                {
                    return "INVALID(the attack power, a passive or the mastery did not hold)";
                }
                bool const ok = Value() == "ranks=945/1890,noxious=1890/2079,mastery=2835,crit=3780/5670,cobra=0,"
                                           "immune=0,ticks=5:1260";
                return Value() + (ok ? "(OK: " : "(BUG: ") + "a sting that is put on hits at once for the talent's "
                       "percent of a full sting)";
            }

        private:
            static constexpr uint32 kSting = 1978;
            static constexpr uint32 kCobraShot = 77767;
            static constexpr uint32 kHit = 83077;
            static constexpr uint32 kRank1 = 19464;
            static constexpr uint32 kRank2 = 82834;
            static constexpr uint32 kNoxious = 53296;
            static constexpr uint32 kViper = 76658;
            static constexpr uint32 kToxicology = 82833;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr int32 kPower = 10000;
            static constexpr float kMastery = 50.0f;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kReadMs = 1500;         ///< a shot has landed
            static constexpr uint32 kLifeMs = 17000;        ///< past a sting's 15 s and its flight
            static constexpr uint32 kSteps = 11;

            /// The passive `spell` on him; a failure to hold it reads INVALID.
            void Wear(Player& p, uint32 spell)
            {
                p.CastSpell(&p, spell, true);
                m_held = m_held && p.Auras().HasAura(spell);
            }

            /// `spell` cast triggered at the Camel: the sting's hit and the talent's hit land, the talent's critical
            /// when `crit`; every other critical roll fails.
            void Shot(Player& p, Creature& camel, uint32 spell, bool crit = false)
            {
                DropForced();
                for (uint32 n = 0; n < 3; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                }
                Force(p, Combat::ForcedRoll::SpecialCrit,
                      crit ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
                for (uint32 n = 0; n < kCritRolls; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                ReadyCast(p, spell);
                m_from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, true);
            }

            /// The sting put on a Camel that holds none.
            void FreshSting(Player& p, Creature& camel, bool crit = false)
            {
                camel.Auras().RemoveAurasDueToSpell(kSting);
                Shot(p, camel, kSting, crit);
            }

            void Act(uint32 k, Player& p, Creature& camel)
            {
                switch (k)
                {
                    case 0:
                        m_power = HoldRangedPower(p, kPower);
                        Wear(p, kRank1);
                        FreshSting(p, camel);
                        break;
                    case 1:
                        p.Auras().RemoveAurasDueToSpell(kRank1);
                        Wear(p, kRank2);
                        FreshSting(p, camel);
                        break;
                    case 2:
                        Wear(p, kNoxious);
                        FreshSting(p, camel);
                        break;
                    case 3:
                        Shot(p, camel, kSting);
                        break;
                    case 4:
                        p.Auras().RemoveAurasDueToSpell(kNoxious);
                        p.SetFloatValue(PLAYER_MASTERY, kMastery);
                        Wear(p, kViper);
                        m_held = m_held && AmountOf(p, kViper, EFFECT_INDEX_0) == int32(kMastery);
                        FreshSting(p, camel);
                        break;
                    case 5:
                        p.Auras().RemoveAurasDueToSpell(kViper);
                        FreshSting(p, camel, true);
                        break;
                    case 6:
                        Wear(p, kToxicology);
                        FreshSting(p, camel, true);
                        break;
                    case 7:
                        p.Auras().RemoveAurasDueToSpell(kToxicology);
                        FreshSting(p, camel);
                        break;
                    case 8:
                        Shot(p, camel, kCobraShot);
                        break;
                    case 9:
                        camel.Auras().ApplySpellImmune(0, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_NATURE, true);
                        FreshSting(p, camel);
                        break;
                    default:
                        camel.Auras().ApplySpellImmune(0, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_NATURE, false);
                        FreshSting(p, camel);
                        break;
                }
            }

            void Read(uint32 k, Player const& p, Creature const& camel)
            {
                if (k == kSteps - 1)
                {
                    CountTicks(p, camel);
                    m_rec.Note(Value());
                    return;
                }
                int64 const hit = Hit(p, camel);
                int64* const kept[kSteps - 1] = { &m_rankOne, &m_rankTwo, &m_fresh, &m_recast, &m_viper, &m_critical,
                                                  &m_toxic, NULL, &m_cobra, &m_immune };
                if (kept[k])
                {
                    *kept[k] = hit;
                }
            }

            /// The damage of 83077 on the Camel since the act: 0 for none, -2 for more than one hit.
            int64 Hit(Player const& p, Creature const& camel) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 hit = 0;
                uint32 hits = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode != SMSG_SPELLNONMELEEDAMAGELOG || packets[i].payload.empty() ||
                        !Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.attacker != p.GetObjectGuid().GetRawValue() ||
                        log.target != camel.GetObjectGuid().GetRawValue() || log.spell != kHit)
                    {
                        continue;
                    }
                    hit = int64(log.damage);
                    ++hits;
                }
                return hits > 1 ? -2 : hit;
            }

            /// The sting's ticks since the act, as `<n>:<amounts>`.
            void CountTicks(Player const& p, Creature const& camel)
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                std::vector<int64> amounts;
                uint32 ticks = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog log;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.caster != p.GetObjectGuid().GetRawValue() ||
                        log.target != camel.GetObjectGuid().GetRawValue() || log.spell != kSting)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                    {
                        if (entry.aura != SPELL_AURA_PERIODIC_DAMAGE)
                        {
                            continue;
                        }
                        ++ticks;
                        if (std::find(amounts.begin(), amounts.end(), int64(entry.amount)) == amounts.end())
                        {
                            amounts.push_back(int64(entry.amount));
                        }
                    }
                }
                m_ticks = std::to_string(ticks) + ":" + Slashed(amounts);
            }

            std::string Value() const
            {
                return "ranks=" + Slashed({ m_rankOne, m_rankTwo }) + ",noxious=" + Slashed({ m_fresh, m_recast }) +
                       ",mastery=" + std::to_string(m_viper) + ",crit=" + Slashed({ m_critical, m_toxic }) +
                       ",cobra=" + std::to_string(m_cobra) + ",immune=" + std::to_string(m_immune) + ",ticks=" +
                       m_ticks;
            }

            static constexpr uint32 kCritRolls = 8;         ///< more than a sting's five ticks

            bool m_held = true;
            int32 m_power = 0;
            size_t m_from = 0;
            int64 m_rankOne = -1;
            int64 m_rankTwo = -1;
            int64 m_fresh = -1;
            int64 m_recast = -1;
            int64 m_viper = -1;
            int64 m_critical = -1;
            int64 m_toxic = -1;
            int64 m_cobra = -1;
            int64 m_immune = -1;
            std::string m_ticks = "-";
        };

        /**
         * S3950 `hunter-improved-sting-breaks-sheep`: Improved Serpent Sting's hit (83077) ends a crowd control that
         * damage breaks, as a retail 4.3.4 capture shows; Wild Quiver's shot (76663) leaves it, as the same capture
         * shows. Polymorph (118) is put on the Camel before each step's cast: Serpent Sting without the talent; with its
         * second rank (82834); then Wild Quiver's shot, cast triggered by the mastery (76659) as its proc casts it.
         *
         * `stingSheep`: `plain=<83077 logs>/<sheep held>,improved=<83077 logs>/<held>,quiver=<76663 logs>/<held>`.
         * OK at `plain=0/1,improved=1/0,quiver=1/1`.
         */
        class HunterImprovedStingBreaksSheep : public HunterProofScenario
        {
        public:
            HunterImprovedStingBreaksSheep()
                : HunterProofScenario("hunter-improved-sting-breaks-sheep", 3950, "stingSheep") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSting }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs));
            }

            /// HunterStingPrints with Polymorph, which a step leaves on the Camel and the next one's check reads.
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterStingPrints();
                prints.push_back(
// 118: 49 fields, fnv ffbe2272
{ 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } });
                return prints;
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
                    st.seen[k].reads["sheep"] = Holds(camel, kPolymorph);
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                camel->Auras().RemoveAurasDueToSpell(kSting);
                Aura* mastery = NULL;
                if (k == 1)
                {
                    p->CastSpell(p, kRank2, true);
                }
                else if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kRank2);
                    p->CastSpell(p, kMastery, true);
                    mastery = p->Auras().GetAura(kMastery, EFFECT_INDEX_0);
                    if (!mastery)
                    {
                        return;
                    }
                }
                PutReadyAura(camel, kPolymorph, kLongMs, p);
                uint32 const spell = mastery ? kQuiverShot : kSting;
                DropForced();
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                ReadyCast(*p, spell);
                p->CastSpell(camel, spell, true, NULL, mastery);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                std::string const value = "plain=" + U(uint32(HitAmounts(0, kHit).size())) + "/" + std::to_string(Kept(st, 0, "sheep")) +
                                          ",improved=" + U(uint32(HitAmounts(1, kHit).size())) + "/" + std::to_string(Kept(st, 1, "sheep")) +
                                          ",quiver=" + U(uint32(HitAmounts(2, kQuiverShot).size())) + "/" + std::to_string(Kept(st, 2, "sheep"));
                return value + (value == "plain=0/1,improved=1/0,quiver=1/1" ? "(OK: " : "(BUG: ") +
                       "the talent's hit ends the Polymorph, the sting alone and Wild Quiver's shot leave it)";
            }

        private:
            static constexpr uint32 kSting = 1978;
            static constexpr uint32 kHit = 83077;
            static constexpr uint32 kRank2 = 82834;
            static constexpr uint32 kMastery = 76659;
            static constexpr uint32 kQuiverShot = 76663;
            static constexpr uint32 kPolymorph = 118;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr int32 kLongMs = 50000;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kReadMs = 1500;         ///< a shot has landed, the sting has not ticked
            static constexpr uint32 kSteps = 3;
        };
    }

    void RegisterHunterImprovedStingScenarios(Runner& r)
    {
        r.Register(new HunterImprovedSerpentSting());
        r.Register(new HunterImprovedStingBreaksSheep());
    }
}
