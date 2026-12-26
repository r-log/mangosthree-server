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
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidLivingSeed.cpp
 * @brief Living Seed (2563): the seed of a critical heal, and its bloom.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2563 `druid-living-seed`: a level 85 night elf druid with Living Seed rank 3 (48500), Gift of Nature,
         * 10000 spell power and Harmony's direct half at 10 percent puts a forced critical Healing Touch on a druid of
         * his group. With Tree of Life's passive (5420) then on him and on the healed druid, a creature's Fire Blast
         * hits that druid. Then he and a second druid with the talent each plant a seed on him before one Fire Blast,
         * and last a seed of his alone stands while the creature's Corruption ticks.
         *
         * `seed=<the seed's amount>,burst=<the bloom's heal>,two=<blooms of the two seeds after one hit>,
         * tick=<blooms after a damage tick>`. Healing Touch's base is rolled, so the seed is 12369 to 13425. OK when it
         * is 30 percent of the whole critical heal, `burst` is the same number, `two=2` and `tick=1`: the bloom takes no
         * bonus, each druid's seed stands and a damage tick blooms one. BUG when the bloom takes its druid's 15 percent
         * (14224 to 15438).
         */
        class DruidLivingSeed : public DruidProofScenario
        {
        public:
            DruidLivingSeed() : DruidProofScenario("druid-living-seed", 2563, "druidLivingSeed") {}

        protected:
            bool Heals() const override { return true; }
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kLivingSeed3 });
            }

            std::vector<uint32> KitSpells() const override { return { kHealingTouch }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kActMs), Wait(kTickMs), Wait(kActMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 48500: 26 fields, fnv 910e1656
{ 48500, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48504: 26 fields, fnv 8b20c323
{ 48504, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48503: 26 fields, fnv 9f4b84ba
{ 48503, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5185: 26 fields, fnv 75b6df2a
{ 5185, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1062098436 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5420: 49 fields, fnv 96c2f7bc
{ 5420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 136 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 101 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 2136: 26 fields, fnv 30ec504c
{ 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                    m_friend = FriendCaster(CLASS_DRUID);
                    m_second = FriendCaster(CLASS_DRUID);
                }
                if (!m_friend || !m_second)
                {
                    return;
                }

                switch (k)
                {
                    case 0:
                    {
                        m_staged = StageNumbers(*p) && p->Auras().HasAura(kLivingSeed3);
                        m_second->CastSpell(m_second, kLivingSeed3, true);
                        m_friend->SetMaxHealth(kHealth);
                        size_t const from = m_rec.Packets().size();
                        CritTouch(*p);
                        std::vector<int64> const heals = HealsSince(m_rec, from, *p, kHealingTouch);
                        m_heal = heals.size() == 1 ? heals[0] : 0;
                        m_seed = AmountOf(*m_friend, kSeed, EFFECT_INDEX_0, p->GetObjectGuid());
                        p->CastSpell(p, kTreeOfLifePassive, true);
                        m_friend->CastSpell(m_friend, kTreeOfLifePassive, true);
                        m_staged = m_staged && Holds(p, kTreeOfLifePassive) && Holds(m_friend, kTreeOfLifePassive);
                        std::vector<int64> const blooms = Blow(*camel, kFireBlast);
                        m_burst = blooms.size() == 1 ? blooms[0] : 0;
                        p->Auras().RemoveAurasDueToSpell(kTreeOfLifePassive);
                        m_friend->Auras().RemoveAurasDueToSpell(kTreeOfLifePassive);
                        break;
                    }
                    case 1:
                        CritTouch(*p);
                        CritTouch(*m_second);
                        m_two = Blow(*camel, kFireBlast).size();
                        break;
                    case 2:
                        CritTouch(*p);
                        m_from = m_rec.Packets().size();
                        EnemyCastsAt(*camel, *m_friend, kCorruption);
                        m_staged = m_staged && m_friend->Auras().HasAura(kCorruption);
                        break;
                    default:
                        m_tick = Blooms(m_from).size();
                        m_friend->Auras().RemoveAurasDueToSpell(kCorruption);
                        GroupBreak(*p);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || !m_heal || m_seed <= 0 || !m_burst)
                {
                    return "INVALID(the talent, Tree of Life's passive, the heal, the seed or its bloom did not land)";
                }
                std::string const value = "seed=" + std::to_string(m_seed) + ",burst=" + std::to_string(m_burst) +
                                          ",two=" + std::to_string(m_two) + ",tick=" + std::to_string(m_tick);
                bool const ok = m_seed == m_heal * 30 / 100 && m_burst == m_seed && m_two == 2 && m_tick == 1;
                return value + (ok ? "(OK: " : "(BUG: ") + "the seed is 30 percent of the critical heal of " +
                       std::to_string(m_heal) + " and blooms for that amount, once for each druid)";
            }

        private:
            static constexpr uint32 kHealingTouch = 5185;
            static constexpr uint32 kLivingSeed3 = 48500;
            static constexpr uint32 kSeed = 48504;
            static constexpr uint32 kBloom = 48503;
            static constexpr uint32 kTreeOfLifePassive = 5420;
            static constexpr uint32 kFireBlast = 2136;
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kHarmonyMastery = 77495;
            static constexpr int32 kHarmonyDirect = 10;
            static constexpr int32 kSpellPower = 10000;
            static constexpr uint32 kHealth = 1000000;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kTickMs = 5000;         ///< one tick of the Corruption
            static constexpr size_t kSteps = 4;

            Player* m_friend = NULL;
            Player* m_second = NULL;
            size_t m_from = 0;
            int64 m_heal = 0;
            int64 m_seed = 0;
            int64 m_burst = 0;
            size_t m_two = 0;
            size_t m_tick = 0;
            bool m_staged = false;

            /// His spell power to 10000 and Harmony's direct half to 10 percent (8 mastery); true when both hold.
            bool StageNumbers(Player& p)
            {
                bool const power = StageSpellPower(p, kSpellPower);
                Aura* harmony = p.Auras().GetAura(kHarmonyMastery, EFFECT_INDEX_0);
                if (!harmony)
                {
                    return false;
                }
                if (harmony->GetModifier()->m_amount != kHarmonyDirect)
                {
                    harmony->SetModifierValue(float(kHarmonyDirect));
                }
                return power;
            }

            /// `healer`'s Healing Touch on the friend, hurt, forced to a critical strike.
            void CritTouch(Player& healer)
            {
                m_friend->SetHealth(kHealth / 10);
                DropForced();
                Force(healer, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                healer.CastSpell(m_friend, kHealingTouch, true);
                DropForced();
            }

            /// The blooms on the friend since `from`, whoever's cast the log names.
            std::vector<int64> Blooms(size_t from) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                std::vector<int64> amounts;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog heal;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), heal) &&
                        heal.target == m_friend->GetObjectGuid().GetRawValue() && heal.spell == kBloom)
                    {
                        amounts.push_back(int64(heal.heal));
                    }
                }
                return amounts;
            }

            /// The creature's `spell` at the friend, and the blooms it set off.
            std::vector<int64> Blow(Creature& camel, uint32 spell)
            {
                size_t const from = m_rec.Packets().size();
                m_friend->SetHealth(kHealth / 10);
                EnemyCastsAt(camel, *m_friend, spell);
                return Blooms(from);
            }
        };
    }

    void RegisterDruidLivingSeedScenarios(Runner& r)
    {
        r.Register(new DruidLivingSeed());
    }
}
