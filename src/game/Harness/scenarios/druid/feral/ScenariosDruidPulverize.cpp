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

#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidPulverize.cpp
 * @brief Pulverize (2512): what each of the bear's own Lacerate applications adds, what it uses up and gives, and the
 * weapon speed its strike takes.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2512 `druid-pulverize`: a level 85 druid with no talents in Bear Form, no weapon, attack power brought to
         * 10000, and a Camel without armor. Every cast is triggered, hits and does not crit. He strikes with Pulverize
         * four times: with no Lacerate on the Camel, with one application of his own, with three, and with three of a
         * second druid's and none of his. `none`, `one`, `three` and the first number of `other` are those strikes;
         * `crit` the critical strike chance 80951 holds after each of the first three; `left` his applications after
         * the second and third; the second number of `other` the other druid's applications after the fourth; `speed`
         * the weapon speed of a normalized blow, in tenths.
         *
         * OK at `none=1072,one=2696,three=5943,crit=0/3/9,left=0/0,other=1072/3,speed=25`: 60% of the bare paw's
         * damage at 2.5 speed, plus 1624 an application, which is used up and gives 3% each.
         */
        class DruidPulverize : public DruidProofScenario
        {
        public:
            DruidPulverize() : DruidProofScenario("druid-pulverize", 2512, "druidPulverize") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBear, kPulverize, kLacerate }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80313: 72 fields, fnv 24a8cb0c
{ 80313, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 120 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 121 }, { "eff2.EffectBasePoints", 786 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 80951: 26 fields, fnv eba489d8
{ 80951, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33745: 49 fields, fnv e0eb6603
{ 33745, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 31 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 31 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* const mate = FriendCaster(CLASS_DRUID);
                reads["mate"] = mate && EnterForm(*mate, kBear) ? 1 : 0;
                if (!mate)
                {
                    return;
                }
                mate->Place().MoveTo(p->Where().X(), p->Where().Y(), p->Where().Z(), p->Where().Facing());
                reads["bear"] = GiveUnarmed(*p) && EnterForm(*p, kBear) && StageAttackPower(*p, kPower) ? 1 : 0;
                HoldWeaponDamage(*p);
                HoldInCombat(*p, *camel);
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                reads["speed"] = int64(p->Combat().GetAPMultiplier(BASE_ATTACK, true) * 10.0f + 0.5f);

                Strike(*p, *camel, reads, "none", "crit0");
                Lacerate(*p, *camel, 1);
                reads["before1"] = Stacks(*camel, *p);
                Strike(*p, *camel, reads, "one", "crit1");
                reads["left1"] = Stacks(*camel, *p);
                Lacerate(*p, *camel, 3);
                reads["before3"] = Stacks(*camel, *p);
                Strike(*p, *camel, reads, "three", "crit3");
                reads["left3"] = Stacks(*camel, *p);
                camel->Auras().RemoveAurasByCasterSpell(kLacerate, p->GetObjectGuid());
                Lacerate(*mate, *camel, 3);
                reads["theirs"] = Stacks(*camel, *mate);
                reads["mine"] = Stacks(*camel, *p);
                Strike(*p, *camel, reads, "other", "critOther");
                reads["theirsLeft"] = Stacks(*camel, *mate);
                camel->Auras().RemoveAurasDueToSpell(kLacerate);
                p->Auras().RemoveAurasDueToSpell(kBuff);
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "bear") != 1 || Kept(st, 0, "mate") != 1)
                {
                    return "INVALID(a druid was not staged in Bear Form)";
                }
                if (Kept(st, 0, "before1") != 1 || Kept(st, 0, "before3") != 3 || Kept(st, 0, "theirs") != 3 ||
                    Kept(st, 0, "mine") != 0)
                {
                    return "INVALID(the Lacerate applications before a strike were not the staged ones)";
                }
                for (char const* strike : { "none", "one", "three", "other" })
                {
                    if (Kept(st, 0, strike) < 0)
                    {
                        return "INVALID(a Pulverize did not land once)";
                    }
                }
                std::string const value = "none=" + std::to_string(Kept(st, 0, "none")) +
                                          ",one=" + std::to_string(Kept(st, 0, "one")) +
                                          ",three=" + std::to_string(Kept(st, 0, "three")) +
                                          ",crit=" + Slashed({ Kept(st, 0, "crit0"), Kept(st, 0, "crit1"),
                                                               Kept(st, 0, "crit3") }) +
                                          ",left=" + Slashed({ Kept(st, 0, "left1"), Kept(st, 0, "left3") }) +
                                          ",other=" + Slashed({ Kept(st, 0, "other"), Kept(st, 0, "theirsLeft") }) +
                                          ",speed=" + std::to_string(Kept(st, 0, "speed"));
                bool const ok = value == "none=1072,one=2696,three=5943,crit=0/3/9,left=0/0,other=1072/3,speed=25";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "his own Lacerate applications are counted and used up, at the form's speed)";
            }

        private:
            static constexpr uint32 kPulverize = 80313;
            static constexpr uint32 kBuff = 80951;
            static constexpr uint32 kLacerate = 33745;
            static constexpr int32 kPower = 10000;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 1500;

            static int64 Stacks(Unit const& target, Unit const& caster)
            {
                SpellAuraHolder const* holder = target.Auras().GetSpellAuraHolder(kLacerate, caster.GetObjectGuid());
                return holder ? int64(holder->GetStackAmount()) : 0;
            }

            /// `count` casts of Lacerate by `caster` at `camel`, each a plain hit.
            void Lacerate(Player& caster, Creature& camel, uint32 count)
            {
                for (uint32 n = 0; n < count; ++n)
                {
                    ReadyCast(caster, kLacerate);
                    ArmStrike(caster, Combat::ForcedOutcome::Hit);
                    caster.CastSpell(&camel, kLacerate, true);
                    DropForced();
                    caster.Combat().AttackStop();
                }
            }

            /// One Pulverize: its damage under `damage` (-1 when it did not land once; the expected number when within
            /// 3 of it, so that a rounding of the weapon's range does not show), what 80951 then holds under `crit`.
            void Strike(Player& p, Creature& camel, std::map<std::string, int64>& reads, char const* damage,
                        char const* crit)
            {
                p.Auras().RemoveAurasDueToSpell(kBuff);
                NoArmor(camel);
                ReadyCast(p, kPulverize);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kPulverize, true);
                DropForced();
                p.Combat().AttackStop();
                std::vector<int64> const hits = DamagesSince(m_rec, from, p, kPulverize);
                int64 struck = hits.size() == 1 ? hits[0] : -1;
                m_rec.Note("Pulverize took " + std::to_string(struck));
                for (int64 expected : { 1072, 2696, 3735, 5943 })
                {
                    if (std::llabs(struck - expected) <= 3)
                    {
                        struck = expected;
                    }
                }
                reads[damage] = struck;
                int32 const amount = AmountOf(p, kBuff, EFFECT_INDEX_0);
                reads[crit] = amount < 0 ? 0 : amount;
            }
        };
    }

    void RegisterDruidPulverizeScenarios(Runner& r)
    {
        r.Register(new DruidPulverize());
    }
}
