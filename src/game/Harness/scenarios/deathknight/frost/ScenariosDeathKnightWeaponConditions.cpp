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

#include "spells/SpellModMgr.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightWeaponConditions.cpp
 * @brief The scenario of the passives that count only with a weapon of their class (2309).
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& WeaponConditionPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 50138: 49 fields, fnv 7f5e6d27
{ 50138, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 122 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81333: 72 fields, fnv 35ef0399
{ 81333, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 81331 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 344 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 2306405976351178769 }, { "eff2.EffectSpellClassMask.Flags2", 8704 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 81331: 26 fields, fnv f47b0063
{ 81331, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2309 `deathknight-weapon-conditions`: a level 85 human death knight with Nerves of Cold Steel (50138, hit
         * chance with a one-handed weapon) and Might of the Frozen Wastes (81333, Obliterate's damage with a two-handed
         * one), read with a two-hander, then with two one-handers, then with the two-hander again. The main hand's
         * one-hander is broken and repaired while he holds the two, and the two-hander after that.
         *
         * `two`, `one`, `back`, `oneBroke`, `oneFixed`, `twoBroke`, `twoFixed`: the melee hit chance his auras add,
         * then Obliterate's damage modifier as what it makes of 100. OK at `two=0/110,one=3/100,back=0/110,
         * oneBroke=0/100,oneFixed=3/100,twoBroke=0/100,twoFixed=0/110`: each passive follows the main hand, a broken
         * weapon counting as none. At the base (BUG) both count with every weapon: `3/110` in every field.
         */
        class DeathKnightWeaponConditions : public DeathKnightProofScenario
        {
        public:
            DeathKnightWeaponConditions()
                : DeathKnightProofScenario("deathknight-weapon-conditions", 2309, "deathknightWeaponConditions") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return WeaponConditionPrints(); }
            std::vector<uint32> KitSpells() const override { return { kNerves, kMight, kObliterate }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= 1)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["held"] = Holds(p, kNerves) + Holds(p, kMight);
                int64 armed = GiveTwoHander(*p) != NULL ? 1 : 0;
                ReadPair(*p, reads, "two");
                armed += GiveDualWield(*p) ? 1 : 0;
                ReadPair(*p, reads, "one");
                int64 broken = BreakAndRepair(*p, reads, "one");
                armed += GiveTwoHander(*p) != NULL ? 1 : 0;
                ReadPair(*p, reads, "back");
                broken += BreakAndRepair(*p, reads, "two");
                reads["armed"] = armed;
                reads["broken"] = broken;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "held") != 2 || Kept(st, 0, "armed") != 3 || Kept(st, 0, "broken") != 2)
                {
                    return "INVALID(his passives or a weapon did not hold)";
                }
                std::string value;
                for (char const* set : { "two", "one", "back", "oneBroke", "oneFixed", "twoBroke", "twoFixed" })
                {
                    std::string const name(set);
                    value += (value.empty() ? "" : ",") + name + "=" +
                             Slashed({ Kept(st, 0, (name + "Hit").c_str()), Kept(st, 0, (name + "Mod").c_str()) });
                }
                char const* const ok = "two=0/110,one=3/100,back=0/110,oneBroke=0/100,oneFixed=3/100,"
                                       "twoBroke=0/100,twoFixed=0/110";
                return value + (value == ok ? "(OK: " : "(BUG: ") + "each passive counts only with its weapon)";
            }

        private:
            /// The main hand's weapon broken and repaired, read after each as `<set>Broke` and `<set>Fixed`; 1 when it
            /// was broken in between and whole again at the end.
            int64 BreakAndRepair(Player& p, std::map<std::string, int64>& reads, std::string const& set)
            {
                Item* weapon = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
                if (!weapon)
                {
                    return 0;
                }
                p.DurabilityPointsLoss(weapon, int32(weapon->GetUInt32Value(ITEM_FIELD_MAXDURABILITY)));
                bool const broke = weapon->IsBroken();
                ReadPair(p, reads, set + "Broke");
                p.DurabilityRepair(uint16((INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_MAINHAND), false, 0.0f, false);
                ReadPair(p, reads, set + "Fixed");
                return broke && !weapon->IsBroken() ? 1 : 0;
            }

            /// The hit chance his auras add (the rating's share taken off) and Obliterate's damage modifier on 100.
            void ReadPair(Player& p, std::map<std::string, int64>& reads, std::string const& set)
            {
                int64 const hit = std::llround(p.Combat().m_modMeleeHitChance - p.GetRatingBonusValue(CR_HIT_MELEE));
                int32 damage = 100;
                p.GetSpellMods()->ApplySpellMod(kObliterate, SPELLMOD_DAMAGE, damage);
                reads[set + "Hit"] = hit;
                reads[set + "Mod"] = damage;
                m_rec.Note(set + ": hit chance added " + std::to_string(hit) + ", Obliterate's damage on 100 " +
                           std::to_string(damage));
            }

            static constexpr uint32 kNerves = 50138;
            static constexpr uint32 kMight = 81333;
            static constexpr uint32 kObliterate = 49020;
            static constexpr uint32 kActMs = 1500;
        };
    }

    void RegisterDeathKnightWeaponConditionsScenarios(Runner& r)
    {
        r.Register(new DeathKnightWeaponConditions());
    }
}
