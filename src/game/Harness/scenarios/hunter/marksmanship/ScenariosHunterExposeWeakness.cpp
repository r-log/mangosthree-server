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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "entities/unit/UnitAuras.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterExposeWeakness.cpp
 * @brief Expose Weakness (4101) beside the hunters' marks.
 */

namespace Harness
{
    namespace
    {
        /**
         * S4101 `hunter-expose-weakness`: a Marksmanship hunter and a Camel 25 yards ahead. In one act the damage a ranged
         * hit of 1000 is done with (UnitCombat::MeleeDamageBonusDone) is read on the Camel with no aura, with his
         * Hunter's Mark (1130), with Expose Weakness (23577), with both, and with Marked for Death (88691) beside both.
         *
         * `expose`: `both=<1 when both auras are held and the gain with both is the sum of each one's, 2 points of
         * rounding aside>,marks=<1 when the second mark adds nothing>`. OK at `both=1,marks=1`; a server that counts
         * only the highest aura reads `both=0`.
         */
        class HunterExposeWeaknessScenario : public HunterProofScenario
        {
        public:
            HunterExposeWeaknessScenario()
                : HunterProofScenario("hunter-expose-weakness", 4101, "hunterExposeWeakness") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<uint32> KitSpells() const override { return { kHuntersMark }; }

            void AfterStage(Player& p) override
            {
                HunterProofScenario::AfterStage(p);
                HoldRangedWeapon(p, kWeaponDamage);
            }

            std::vector<Step> Steps() const override { return { WaitRead(kStepMs, kReadAtMs) }; }

            std::vector<SpellPrint> Prints() const override { return HunterPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                uint32 const marks[] = { kHuntersMark, kExpose, kMarkOfDeath };
                for (uint32 spell : marks)
                {
                    camel->Auras().RemoveAurasDueToSpell(spell);
                }
                st.seen[k].reads["none"] = Done(*p, *camel);
                PutAura(camel, kHuntersMark, p);
                st.seen[k].reads["mark"] = Done(*p, *camel);
                camel->Auras().RemoveAurasDueToSpell(kHuntersMark);
                PutAura(camel, kExpose, p);
                st.seen[k].reads["exposed"] = Done(*p, *camel);
                PutAura(camel, kHuntersMark, p);
                st.seen[k].reads["both"] = Done(*p, *camel);
                st.seen[k].reads["held"] = Holds(camel, kHuntersMark) == 1 && Holds(camel, kExpose) == 1 ? 1 : 0;
                PutAura(camel, kMarkOfDeath, p);
                st.seen[k].reads["three"] = Done(*p, *camel);
                for (uint32 spell : marks)
                {
                    camel->Auras().RemoveAurasDueToSpell(spell);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(a step did not run)";
                }
                int64 const none = Kept(st, 0, "none");
                int64 const mark = Kept(st, 0, "mark") - none;
                int64 const exposed = Kept(st, 0, "exposed") - none;
                int64 const gain = Kept(st, 0, "both") - none;
                if (mark <= 0 || exposed <= 0)
                {
                    return "INVALID(a mark or Expose Weakness alone added nothing)";
                }
                bool const stacks = Kept(st, 0, "held") == 1 && gain >= mark + exposed - 2 && gain <= mark + exposed + 2;
                bool const once = Kept(st, 0, "three") == Kept(st, 0, "both");
                std::string const value = std::string("both=") + (stacks ? "1" : "0") + ",marks=" + (once ? "1" : "0");
                return value + (stacks && once ? "(OK: " : "(BUG: ") + "mark +" + std::to_string(mark) + ", Expose Weakness +" +
                       std::to_string(exposed) + ", both +" + std::to_string(gain) + ")";
            }

        private:
            static constexpr uint32 kHuntersMark = 1130;
            static constexpr uint32 kExpose = 23577;
            static constexpr uint32 kMarkOfDeath = 88691;
            static constexpr uint32 kWeaponDamage = 1000;
            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kReadAtMs = 500;

            static int64 Done(Player& p, Creature& camel)
            {
                return int64(p.Combat().MeleeDamageBonusDone(&camel, kWeaponDamage, RANGED_ATTACK));
            }
        };
    }

    void RegisterHunterExposeWeaknessScenarios(Runner& r)
    {
        r.Register(new HunterExposeWeaknessScenario());
    }
}
