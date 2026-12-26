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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidBleedArmor.cpp
 * @brief The direct hit of a bleed against armor (2516): Lacerate, Thrash and Rake, with Swipe beside them.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2516 `druid-bleed-armor`: a level 85 druid with no talents, attack power brought to 10000, casts Lacerate,
         * Thrash and Swipe in Bear Form and Rake in Cat Form at the Camel, each twice: once with the Camel's armor
         * taken away, once with it put back. Every cast is triggered, hits and does not crit. A hit is `full` when the
         * second is above what the armor step (UnitCombat::CalcArmorReducedDamage) would leave of the first, else
         * `cut`. Thrash rolls its damage, so its second hit is held against what would be left of its largest roll,
         * 2134 (its smallest is 1914). The measured hits are in the notes.
         *
         * OK at `lacerate=full,thrash=full,rake=full,swipe=cut`: armor takes nothing off the hit of a bleed, and
         * Swipe, no bleed, loses its share.
         * BUG while armor cuts all four: `lacerate=cut,thrash=cut,rake=cut,swipe=cut`.
         */
        class DruidBleedArmor : public DruidProofScenario
        {
        public:
            DruidBleedArmor() : DruidProofScenario("druid-bleed-armor", 2516, "druidBleedArmor") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kBear, kCat, kLacerate, kThrash, kRake, kSwipe };
            }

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
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33745: 49 fields, fnv e0eb6603
{ 33745, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 31 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 31 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77758: 49 fields, fnv a36cd46e
{ 77758, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 15 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1822: 72 fields, fnv 9b1da763
{ 1822, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 779: 26 fields, fnv ba290a88
{ 779, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const armor = camel->GetArmor();
                reads["share"] = 100 - int64(p->Combat().CalcArmorReducedDamage(camel, 100));
                reads["staged"] = 1;
                Judge(*p, *camel, armor, kBear, kLacerate, 0, "lacerate", reads);
                Judge(*p, *camel, armor, kBear, kThrash, kThrashMost, "thrash", reads);
                Judge(*p, *camel, armor, kCat, kRake, 0, "rake", reads);
                Judge(*p, *camel, armor, kBear, kSwipe, 0, "swipe", reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "share") < kLeastShare)
                {
                    return "INVALID(the Camel's armor takes less than 20%)";
                }
                if (Kept(st, 0, "staged") != 1)
                {
                    return "INVALID(a form, the attack power, the armor or a hit did not hold)";
                }
                std::string value;
                for (char const* name : { "lacerate", "thrash", "rake", "swipe" })
                {
                    value += (value.empty() ? "" : ",") + std::string(name) + "=" +
                             (Kept(st, 0, name) == 1 ? "full" : "cut");
                }
                bool const ok = value == "lacerate=full,thrash=full,rake=full,swipe=cut";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "armor takes nothing off the hit of Lacerate, Thrash and Rake, and its share off Swipe)";
            }

        private:
            static constexpr uint32 kLacerate = 33745;
            static constexpr uint32 kThrash = 77758;
            static constexpr uint32 kRake = 1822;
            static constexpr uint32 kSwipe = 779;
            static constexpr int32 kPower = 10000;
            /// Thrash's largest roll with 10000 attack power: its scaled value's top and 0.0982 of the attack power.
            static constexpr uint32 kThrashMost = 2134;
            static constexpr int64 kLeastShare = 20;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 1500;

            /// `spell` cast in `form` at the Camel without armor and with `armor` put back; `reads[name]` is 1 when the
            /// armored hit is above what the armor would leave of `most` (of the bare hit when `most` is 0).
            void Judge(Player& p, Creature& camel, uint32 armor, uint32 form, uint32 spell, uint32 most,
                       char const* name, std::map<std::string, int64>& reads)
            {
                bool const ready = EnterForm(p, form) && StageAttackPower(p, kPower);
                NoArmor(camel);
                int64 const bare = Hit(p, camel, spell);
                camel.SetArmor(armor);
                bool const armored = camel.GetArmor() == armor;
                int64 const worn = Hit(p, camel, spell);
                if (!ready || !armored || bare <= 0 || worn <= 0)
                {
                    reads["staged"] = 0;
                    return;
                }
                uint32 const held = most ? most : uint32(bare);
                int64 const left = int64(p.Combat().CalcArmorReducedDamage(&camel, held));
                reads[name] = worn > left ? 1 : 0;
                m_rec.Note(std::string(name) + " bare " + std::to_string(bare) + " armored " + std::to_string(worn) +
                           " held against " + std::to_string(left));
            }

            /// One hit of `spell` as his own triggered cast, a plain hit armed: its damage, -1 when it dealt no one
            /// damage line.
            int64 Hit(Player& p, Creature& camel, uint32 spell)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                camel.Auras().RemoveAurasDueToSpell(spell);
                ReadyCast(p, spell);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, true);
                DropForced();
                p.Combat().AttackStop();
                std::vector<int64> const hits = DamagesSince(m_rec, from, p, spell);
                return hits.size() == 1 ? hits.front() : -1;
            }
        };
    }

    void RegisterDruidBleedArmorScenarios(Runner& r)
    {
        r.Register(new DruidBleedArmor());
    }
}
