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
 * @file ScenariosDruidHealerSets.cpp
 * @brief The older sets (2565): tier 3's mana, health and refund, and tier 10's jump. Reads the world's rows.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2565 `druid-healer-sets`: a level 85 night elf druid holds Dreamwalker Raiment's three bonuses (28716,
         * 28719, 28744) and the tier 10 Restoration set's four pieces (70664), the chances of 28716 and 70664 forced to
         * land. His Rejuvenation ticks on a friend; then his Regrowth is cast and ticks; then a critical Healing Touch
         * and a critical Regrowth.
         *
         * `tier3four=<1 when a tick restored the friend's mana>,tier3six=<Blessing of the Claw after the Regrowth>/
         * <after a tick of it>,refund=<percent of the cost the Healing Touch gave back>/<the same of the Regrowth>,
         * jump=<the spell that reached another unit, 0 for none>/<yes when it ticks for what his own does>`. OK at
         * `tier3four=1,tier3six=1/1,refund=30/30,jump=70691/yes`; it needs the world's proc rows of 28716, 28719,
         * 28744 and 70664, and a chance of 100 in the rows of 28716 and 28744,
         * whose client data holds none. At the base on
         * world 062 (BUG) `tier3four=0,tier3six=0/0,refund=0/0,jump=0/no`.
         */
        class DruidHealerSets : public DruidProofScenario
        {
        public:
            DruidHealerSets() : DruidProofScenario("druid-healer-sets", 2565, "druidHealerSets") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kRestoration); }

            std::vector<uint32> KitSpells() const override { return { kRejuvenation, kRegrowth, kHealingTouch }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kTickMs), Wait(kClawMs), Wait(kActMs), Wait(kActMs), Wait(kActMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 28716: 26 fields, fnv b7800ef3
{ 28716, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4533 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 28719: 26 fields, fnv b9f93083
{ 28719, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 28744: 26 fields, fnv 4f766b50
{ 28744, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4537 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70664: 26 fields, fnv a4acba16
{ 70664, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 577023702256844816 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 28722: 26 fields, fnv 3e4dfaba
{ 28722, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 28723: 26 fields, fnv 5fc8cfb1
{ 28723, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 28724: 26 fields, fnv f597752b
{ 28724, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 28742: 26 fields, fnv 183b2e3e
{ 28742, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 28750: 26 fields, fnv 40efa895
{ 28750, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 34 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70691: 26 fields, fnv 244af99c
{ 70691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8936: 49 fields, fnv 0844db7c
{ 8936, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050038973 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1072064102 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1022524339 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5185: 26 fields, fnv 75b6df2a
{ 5185, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1062098436 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                    m_friend = FriendCaster(CLASS_PRIEST);
                    m_other = FriendCaster(CLASS_PRIEST);
                }
                if (!m_friend || !m_other)
                {
                    return;
                }

                switch (k)
                {
                    case 0:
                        for (uint32 bonus : { kManaBonus, kRefundBonus, kHealthBonus, kJumpBonus })
                        {
                            p->CastSpell(p, bonus, true);
                            m_staged = m_staged && p->Auras().HasAura(bonus);
                        }
                        ForceProcs(*p, kManaBonus, true, kForced);
                        ForceProcs(*p, kJumpBonus, true, kForced);
                        m_friend->SetPower(POWER_MANA, kLowMana);
                        Hurt(*m_friend);
                        m_from = m_rec.Packets().size();
                        p->CastSpell(m_friend, kRejuvenation, true);
                        break;
                    case 1:
                    {
                        m_four = EnergizeAmounts(0, kMana).empty() ? 0 : 1;
                        Unit* const others[] = { p, m_other, camel };
                        int32 const own = Tick(*m_friend, kRejuvenation, *p);
                        for (Unit* other : others)
                        {
                            for (uint32 spell : { kRejuvenation, kJumped })
                            {
                                if (other->Auras().GetSpellAuraHolder(spell, p->GetObjectGuid()))
                                {
                                    m_jump = spell;
                                    m_same = Tick(*other, spell, *p) == own;
                                }
                            }
                        }
                        m_staged = m_staged && !TicksSince(m_rec, m_from, *p, kRejuvenation).empty();
                        DropForcedProcs();
                        p->Auras().RemoveAurasDueToSpell(kJumpBonus);
                        for (Unit* other : others)
                        {
                            other->Auras().RemoveAurasDueToSpell(kRejuvenation);
                            other->Auras().RemoveAurasDueToSpell(kJumped);
                        }
                        m_friend->Auras().RemoveAurasDueToSpell(kRejuvenation);
                        Hurt(*m_friend);
                        Heal(*p, kRegrowth, false);
                        m_clawCast = Holds(m_friend, kClaw);
                        m_friend->Auras().RemoveAurasDueToSpell(kClaw);
                        break;
                    }
                    case 2:
                        m_clawTick = Holds(m_friend, kClaw);
                        m_friend->Auras().RemoveAurasDueToSpell(kRegrowth);
                        SetMana(*p, 50);
                        Hurt(*m_friend);
                        Heal(*p, kHealingTouch, true);
                        break;
                    case 3:
                        m_touch = Share(*p, 2, kHealingTouch);
                        SetMana(*p, 50);
                        Hurt(*m_friend);
                        Heal(*p, kRegrowth, true);
                        break;
                    default:
                        m_regrowth = Share(*p, 3, kRegrowth);
                        m_friend->Auras().RemoveAurasDueToSpell(kRegrowth);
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
                if (!m_staged)
                {
                    return "INVALID(a bonus did not hold, or the Rejuvenation did not tick)";
                }
                std::string const value = "tier3four=" + std::to_string(m_four) + ",tier3six=" +
                                          Slashed({ m_clawCast, m_clawTick }) + ",refund=" +
                                          Slashed({ m_touch, m_regrowth }) + ",jump=" +
                                          std::to_string(m_jump) + "/" + Word(m_same);
                bool const ok = value == "tier3four=1,tier3six=1/1,refund=30/30,jump=70691/yes";
                return value + (ok ? "(OK: " : "(BUG: ") + "tier 3's three bonuses and tier 10's jump follow their "
                       "texts)";
            }

        private:
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kJumped = 70691;
            static constexpr uint32 kRegrowth = 8936;
            static constexpr uint32 kHealingTouch = 5185;
            static constexpr uint32 kManaBonus = 28716;
            static constexpr uint32 kRefundBonus = 28719;
            static constexpr uint32 kHealthBonus = 28744;
            static constexpr uint32 kJumpBonus = 70664;
            static constexpr uint32 kMana = 28722;
            static constexpr uint32 kRefund = 28742;
            static constexpr uint32 kClaw = 28750;
            static constexpr uint32 kForced = 4;
            static constexpr uint32 kLowMana = 100;
            static constexpr uint32 kHealth = 1000000;
            static constexpr uint32 kTickMs = 4000;         ///< one tick of Rejuvenation
            static constexpr uint32 kClawMs = 3000;         ///< one tick of Regrowth, within Claw's 4 s
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 5;

            Player* m_friend = NULL;
            Player* m_other = NULL;
            size_t m_from = 0;
            int64 m_four = 0;
            int64 m_clawCast = 0;
            int64 m_clawTick = 0;
            int64 m_touch = 0;
            int64 m_regrowth = 0;
            uint32 m_jump = 0;
            bool m_same = false;
            bool m_staged = true;

            /// The amount a tick of `spell` of his on `unit` heals; 0 when `unit` holds none.
            static int32 Tick(Unit& unit, uint32 spell, Player const& p)
            {
                SpellAuraHolder* holder = unit.Auras().GetSpellAuraHolder(spell, p.GetObjectGuid());
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? aura->GetModifier()->m_amount : 0;
            }

            static void Hurt(Player& player)
            {
                player.SetMaxHealth(kHealth);
                player.SetHealth(kHealth / 10);
            }

            /// His `spell` on the friend, its critical strike forced to `crit`.
            void Heal(Player& p, uint32 spell, bool crit)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialCrit,
                      crit ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
                p.CastSpell(m_friend, spell, true);
                DropForced();
            }

            /// The mana 28742 gave in step k's windows as a percent of what `spell` costs him, rounded.
            int64 Share(Player& p, uint32 k, uint32 spell) const
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                int64 const cost = info ? int64(p.GetCreateMana()) * info->GetManaCostPercentage() / 100 : 0;
                std::string const amounts = EnergizeAmounts(k, kRefund);
                return cost > 0 && !amounts.empty() ? (std::stoll(amounts) * 100 + cost / 2) / cost : 0;
            }
        };
    }

    void RegisterDruidHealerSetsScenarios(Runner& r)
    {
        r.Register(new DruidHealerSets());
    }
}
