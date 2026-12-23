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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanRockbiterWeapon.cpp
 * @brief Rockbiter Weapon's enchantment (1642): the weapon holds enchantment 3021 and he holds its equip spell 36494
 * (threat +30 percent, damage taken -5 percent).
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Rockbiter Weapon (8017: the enchantment at effect 0) and its equip spell (36494: the threat
        /// and the damage taken), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& RockbiterPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8017: 26 fields, fnv d703d6b4
                { 8017, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3021 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 36494: 49 fields, fnv 2375e9e4
                { 36494, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1642 `shaman-rockbiter-weapon`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) with the
         * one-hand mace of his start outfit in his main hand. Rockbiter Weapon (8017) is cast at the weapon (a triggered
         * cast with the item as its target), the cast path of the enchantment effect. Steps:
         *  1. at 0.3 s: the weapon's temporary enchantment and what he holds read before the cast; the cast;
         *  2. at 1.3 s: the same read after it.
         *
         * `rockbiter`: `rockbiter=enchant=<before>/<after>,holds=<before>/<after>,threat=<36494 effect 0>,taken=<36494 effect 1>`. OK when the weapon has no temporary enchantment before and enchantment 3021 after, and
         * he holds 36494 after the cast and not before it, at +30 (threat) and -5 (damage taken). The master's 3.3.5 branch
         * of the enchant effect looks the effect's value (1800 here) up among the ranks of the old spell, finds none, logs
         * it and applies nothing: BUG at `enchant=0/0,holds=0/0`.
         */
        class ShamanRockbiterWeapon : public ShamanProofScenario
        {
        public:
            ShamanRockbiterWeapon() : ShamanProofScenario("shaman-rockbiter-weapon", 1642, "rockbiter") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), RockbiterPrints().begin(), RockbiterPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                Item* weapon = MainHandWeapon(*p);
                reads["weapon"] = weapon ? 1 : 0;
                if (k == kCastStep)
                {
                    reads["enchant"] = TemporaryEnchantOf(weapon);
                    reads["holds"] = Holds(p, kRockbiterEquip);
                    reads["cast"] = Imbue(*p, weapon, kRockbiterWeapon) ? 1 : 0;
                    m_rec.Note("his main-hand weapon " + std::string(weapon ? U(weapon->GetEntry()) : std::string("none")) + ": enchantment " +
                               std::to_string(reads["enchant"]) + " before the cast of " + U(kRockbiterWeapon) + ", he " +
                               (reads["holds"] ? "holds " : "does not hold ") + U(kRockbiterEquip));
                    return;
                }
                reads["enchant"] = TemporaryEnchantOf(weapon);
                reads["holds"] = Holds(p, kRockbiterEquip);
                reads["threat"] = AmountOf(p, kRockbiterEquip, EFFECT_INDEX_0);
                reads["taken"] = AmountOf(p, kRockbiterEquip, EFFECT_INDEX_1);
                m_rec.Note("after the cast: enchantment " + std::to_string(reads["enchant"]) + ", he " + (reads["holds"] ? "holds " : "does not hold ") +
                           U(kRockbiterEquip) + " (amounts " + std::to_string(reads["threat"]) + " and " + std::to_string(reads["taken"]) + ")");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kCastStep, "weapon") == 1 && Kept(st, kCastStep, "cast") == 1;
                bool const ok = staged && Kept(st, kCastStep, "enchant") == 0 && Kept(st, kCastStep, "holds") == 0 &&
                                Kept(st, kReadStep, "enchant") == kRockbiterEnchantment && Kept(st, kReadStep, "holds") == 1 &&
                                Kept(st, kReadStep, "threat") == kThreat && Kept(st, kReadStep, "taken") == kTaken;
                std::string const value = "rockbiter=enchant=" + std::to_string(Kept(st, kCastStep, "enchant")) + "/" + std::to_string(Kept(st, kReadStep, "enchant")) +
                                          ",holds=" + std::to_string(Kept(st, kCastStep, "holds")) + "/" + std::to_string(Kept(st, kReadStep, "holds")) +
                                          ",threat=" + std::to_string(Kept(st, kReadStep, "threat")) + ",taken=" + std::to_string(Kept(st, kReadStep, "taken"));
                std::string const detail =
                    std::string("Rockbiter Weapon (") + U(kRockbiterWeapon) + ") enchants the weapon with enchantment 3021 and puts its equip spell " + U(kRockbiterEquip) +
                    " on him, threat +30 percent and damage taken -5 percent, by the enchant effect's generic path; the master's 3.3.5 rank branch applies nothing" +
                    (staged ? std::string() : std::string("; the staging did not hold (the weapon or the cast)"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRockbiterWeapon = 8017;
            static constexpr uint32 kRockbiterEquip = 36494;
            static constexpr int64 kRockbiterEnchantment = 3021;   ///< 8017 effect 0's enchantment
            static constexpr int64 kThreat = 30;                   ///< 36494 effect 0 (MOD_THREAT)
            static constexpr int64 kTaken = -5;                    ///< 36494 effect 1 (MOD_DAMAGE_PERCENT_TAKEN)
            static constexpr uint32 kCastMs = 1000;
            static constexpr uint32 kReadMs = 1000;
            static constexpr uint32 kCastStep = 0;
            static constexpr uint32 kReadStep = 1;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterShamanRockbiterWeaponScenarios(Runner& r)
    {
        r.Register(new ShamanRockbiterWeapon());
    }
}
