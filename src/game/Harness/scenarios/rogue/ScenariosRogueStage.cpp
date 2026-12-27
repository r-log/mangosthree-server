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

#include <string>
#include <vector>

/**
 * @file ScenariosRogueStage.cpp
 * @brief The scenario of the staged rogue (2850): the fixture's self-test of the tree, the powers, the weapons, the
 * poisons and Stealth the stage gives.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2850 `rogue-stage`: a level 85 orc rogue with no talents and a Camel 3 yards ahead. One step: his primary
         * tree, energy, combo points, the weapons in his three slots, their temporary enchantments and Stealth, read as
         * the stage left them; then the three weapons poisoned (Instant, Deadly, Wound) and Stealth entered, read
         * again.
         *
         * `tree=<tab>,energy=<n>,combo=<n>,main=<entry>,off=<entry>,thrown=<entry>,poison=<m>/<o>/<t>,stealth=<yes|no>,
         * poisoned=<m>/<o>/<t>,stealth=<yes|no>`. A guard, OK on both trees.
         */
        class RogueStage : public RogueProofScenario
        {
        public:
            RogueStage() : RogueProofScenario("rogue-stage", 2850, "rogueStage") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<uint32> KitSpells() const override { return { kStealth }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                uint32 const tree = p->GetTalentMgr().PrimaryTree(p->GetTalentMgr().ActiveSpec());
                m_value = "tree=" + std::to_string(tree) + ",energy=" + std::to_string(p->GetPower(POWER_ENERGY)) +
                          ",combo=" + std::to_string(uint32(p->GetComboPoints())) +
                          ",main=" + std::to_string(HeldIn(*p, EQUIPMENT_SLOT_MAINHAND)) +
                          ",off=" + std::to_string(HeldIn(*p, EQUIPMENT_SLOT_OFFHAND)) +
                          ",thrown=" + std::to_string(HeldIn(*p, EQUIPMENT_SLOT_RANGED)) +
                          ",poison=" + Poisons(*p) + ",stealth=" + Word(InStealth(*p));
                PoisonWeapon(*p, EQUIPMENT_SLOT_MAINHAND, kInstant);
                PoisonWeapon(*p, EQUIPMENT_SLOT_OFFHAND, kDeadly);
                PoisonWeapon(*p, EQUIPMENT_SLOT_RANGED, kWound);
                EnterStealth(*p);
                m_value += ",poisoned=" + Poisons(*p) + ",stealth=" + Word(InStealth(*p));
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                bool const ok = m_value == "tree=0,energy=100,combo=0,main=67472,off=67460,thrown=67466,poison=0/0/0,"
                                           "stealth=no,poisoned=323/7/703,stealth=yes";
                std::string const detail = "the stage gives no tree, 100 energy, no combo points, two daggers and a "
                                           "thrown weapon, and takes poisons and Stealth";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The temporary enchantments of the main hand, the off hand and the ranged weapon, `<m>/<o>/<t>`.
            static std::string Poisons(Player& p)
            {
                std::vector<int64> ids;
                for (uint8 slot : { uint8(EQUIPMENT_SLOT_MAINHAND), uint8(EQUIPMENT_SLOT_OFFHAND),
                                    uint8(EQUIPMENT_SLOT_RANGED) })
                {
                    Item* weapon = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
                    ids.push_back(weapon ? int64(weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT)) : -1);
                }
                return Slashed(ids);
            }

            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;
        };
    }

    void RegisterRogueStageScenarios(Runner& r)
    {
        r.Register(new RogueStage());
    }
}
