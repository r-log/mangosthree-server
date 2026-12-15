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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorTitansGrip.cpp
 * @brief The scenario of Titan's Grip's weapons (1943): the axes, maces and swords in one hand, no penalty, and a
 * polearm or a staff held in neither hand beside another weapon.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1943 `warrior-titans-grip`: a level 85 human warrior in Battle Stance staged as a Fury warrior with Titan's
         * Grip (FuryPath() and 46917: 31 points, the talent 30 points on), the polearm and staff skills (spells 200 and
         * 227) taught so that the skill refuses nothing first. In the stage:
         *  - a two-handed mace (70224) in his main hand, his main-hand damage fields read; then the Titan's Grip set,
         *    the mace (70224) and a two-handed axe (72814) in the off hand (GiveTitanGrip: the engine casts 49152 at
         *    him), the fields read again: Titan's Grip's penalty 49152 holds 0 percent, and the fields are the same.
         * Then, each by its own act, with both hands emptied first:
         *  1. the mace (70224) in the main hand, a two-handed polearm (71361, item level 378, subclass 6) into the off
         *     hand;
         *  2. the same hands, a staff (59474, subclass 10) into the off hand;
         *  3. the set again, the mace taken out, the polearm into the main hand with the axe (72814) in the off hand.
         * Each equip is asked of Player::CanEquipNewItem for the slot, and made when it says it can (EquipNewItem); the
         * third is followed by the call the client's equip handlers make (AutoUnequipOffhandIfNeed).
         *
         * The client's text reads "Allows you to equip two-handed axes, maces and swords in one hand", and Titan's
         * Grip's own weapon mask (46917's equipped item subclass, 41395) holds the subclasses 0, 1, 4, 5, 7, 8, 13 and
         * 15. A polearm and a staff are two-handed weapons the mask does not hold: the head handles them as without
         * Titan's Grip, refused in the off hand (EQUIP_ERR_CANT_DUAL_WIELD, 14) and, in the main hand, taking both
         * hands: the equip is refused (EQUIP_ERR_CANT_EQUIP_WITH_TWOHANDED, 13) while the off hand holds a weapon,
         * since the call that clears the off hand reads Titan's Grip as holding any two-hander. The master lets both
         * in.
         *
         * `titansGrip`: `grip=<49152 held>/<its amount>/<the main-hand fields: same or changed>,
         * polearmOff=<the result>/<held in the off hand>,staffOff=<result>/<held>,polearmMain=<result>/<held in the
         * main hand>/<the off hand's entry, 0 for none>`, a result as the number of its InventoryResult (0 equips, 14
         * EQUIP_ERR_CANT_DUAL_WIELD, 13 EQUIP_ERR_CANT_EQUIP_WITH_TWOHANDED). OK at
         * `grip=1/0/same,polearmOff=14/no,staffOff=14/no,polearmMain=13/no/72814` on the head. The master reads
         * `polearmOff=0/yes,staffOff=0/yes,polearmMain=0/yes/72814` (BUG).
         */
        class WarriorTitansGrip : public WarriorFuryScenario
        {
        public:
            WarriorTitansGrip() : WarriorFuryScenario("warrior-titans-grip", 1943, "titansGrip") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                std::vector<uint32> path = FuryPath();
                path.push_back(kTitansGrip);
                return FuryTalents(path);
            }

            std::vector<uint32> KitSpells() const override { return { kPolearmSkill, kStaffSkill }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_alone = GiveTwoHander(p) != NULL;
                m_before = MainHandFields(p);
                m_set = GiveTitanGrip(p);
                m_after = MainHandFields(p);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                for (uint32 k = kPolearmOff; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return BloodthirstPrints({
// 46917: 49 fields, fnv 473cc8b4
{ 46917, { { "eff0.present", 1 }, { "eff0.Effect", 155 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 49152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 140 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 50483 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49152: 26 fields, fnv ef79b7d4
{ 49152, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 76163433104484 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50483: 26 fields, fnv ff7b3bdd
{ 50483, { { "eff0.present", 1 }, { "eff0.Effect", 155 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 49152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 200: 49 fields, fnv d7a83fa2
{ 200, { { "eff0.present", 1 }, { "eff0.Effect", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 227: 49 fields, fnv d7a83fa2
{ 227, { { "eff0.present", 1 }, { "eff0.Effect", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        reads["talent"] = Holds(p, kTitansGrip);
                        reads["set"] = m_set && HandsHold(*p, kTwoHander, kTitanOffHander) ? 1 : 0;
                        reads["penalty"] = Holds(p, kTitansGripPenalty);
                        reads["amount"] = FirstAmountOf(p, kTitansGripPenalty);
                        reads["skills"] = p->HasSpell(kPolearmSkill) && p->HasSpell(kStaffSkill) ? 1 : 0;
                        m_rec.Note("his main-hand fields with the mace alone: " + m_before + "; with the Titan's Grip set: " + m_after +
                                   "; 49152 held " + std::to_string(reads["penalty"]) + " at amount " + std::to_string(reads["amount"]));
                        break;
                    case kPolearmOff:
                        reads["set"] = MaceAlone(*p) ? 1 : 0;
                        Equip(*p, EQUIPMENT_SLOT_OFFHAND, kPolearm, reads);
                        break;
                    case kStaffOff:
                        reads["set"] = MaceAlone(*p) ? 1 : 0;
                        Equip(*p, EQUIPMENT_SLOT_OFFHAND, kStaff, reads);
                        break;
                    default:
                        reads["set"] = GiveTitanGrip(*p) ? 1 : 0;
                        p->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, true);
                        reads["hole"] = HeldIn(*p, EQUIPMENT_SLOT_MAINHAND) == 0 && HeldIn(*p, EQUIPMENT_SLOT_OFFHAND) == kTitanOffHander ? 1 : 0;
                        Equip(*p, EQUIPMENT_SLOT_MAINHAND, kPolearm, reads);
                        if (reads["code"] == EQUIP_ERR_OK)
                        {
                            // the call the client's equip handlers make after an equip, which clears the off hand
                            // a two-hander takes
                            p->AutoUnequipOffhandIfNeed();
                        }
                        reads["main"] = HeldIn(*p, EQUIPMENT_SLOT_MAINHAND) == kPolearm ? 1 : 0;
                        reads["off"] = HeldIn(*p, EQUIPMENT_SLOT_OFFHAND);
                        m_rec.Note("after the equip: his main hand holds " + U(HeldIn(*p, EQUIPMENT_SLOT_MAINHAND)) + ", his off hand " +
                                   U(uint32(reads["off"])));
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                auto yes = [](int64 flag) { return flag ? "yes" : "no"; };
                std::string const value =
                    std::string("grip=") + std::to_string(read(kStage, "penalty")) + "/" + std::to_string(read(kStage, "amount")) + "/" +
                    (m_before == m_after ? "same" : "changed") + ",polearmOff=" + std::to_string(read(kPolearmOff, "code")) + "/" +
                    yes(read(kPolearmOff, "held")) + ",staffOff=" + std::to_string(read(kStaffOff, "code")) + "/" +
                    yes(read(kStaffOff, "held")) + ",polearmMain=" + std::to_string(read(kPolearmMain, "code")) + "/" +
                    yes(read(kPolearmMain, "main")) + "/" + std::to_string(read(kPolearmMain, "off"));
                // a refusal for another reason (a skill, a level) proves nothing: the code is 0 or the one the engine
                // answers for the rule
                auto known = [&read](uint32 k, int64 refusal) { return read(k, "code") == EQUIP_ERR_OK || read(k, "code") == refusal; };
                bool const staged = m_alone && m_set && read(kStage, "talent") == 1 && read(kStage, "set") == 1 &&
                                    read(kStage, "skills") == 1 && read(kPolearmOff, "set") == 1 && read(kStaffOff, "set") == 1 &&
                                    read(kPolearmMain, "set") == 1 && read(kPolearmMain, "hole") == 1 &&
                                    known(kPolearmOff, EQUIP_ERR_CANT_DUAL_WIELD) && known(kStaffOff, EQUIP_ERR_CANT_DUAL_WIELD) &&
                                    known(kPolearmMain, EQUIP_ERR_CANT_EQUIP_WITH_TWOHANDED);
                if (!staged)
                {
                    return "INVALID(the Titan's Grip set, its talent or the two skills did not hold, or an equip was refused for a reason the "
                           "scenario does not judge; the notes name which: " + value + ")";
                }
                // the polearm into the main hand: refused with the axe left in the off hand, or equipped with the
                // off hand emptied
                bool const mainOk = read(kPolearmMain, "code") != EQUIP_ERR_OK ? (read(kPolearmMain, "main") == 0 && read(kPolearmMain, "off") == kTitanOffHander)
                                                                                : (read(kPolearmMain, "main") == 1 && read(kPolearmMain, "off") == 0);
                bool const ok = read(kStage, "penalty") == 1 && read(kStage, "amount") == 0 && m_before == m_after &&
                                read(kPolearmOff, "code") == EQUIP_ERR_CANT_DUAL_WIELD && read(kPolearmOff, "held") == 0 &&
                                read(kStaffOff, "code") == EQUIP_ERR_CANT_DUAL_WIELD && read(kStaffOff, "held") == 0 && mainOk;
                std::string const detail =
                    "Titan's Grip holds the axes, maces and swords of two hands in one hand with a penalty of 0 percent (49152 at amount 0, "
                    "his damage unchanged) and holds no polearm or staff: neither goes into the off hand (refused as a second two-hander "
                    "is without the talent), and a polearm in the main hand takes both hands; the master lets each of them in";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kPolearmOff, kStaffOff, kPolearmMain,
                kSteps
            };

            /// The waits of a step: a short one that only marks a moment, and one that holds an act and its read.
            static constexpr uint32 kShortMs = 600;
            static constexpr uint32 kStepMs = 2500;

            /// The skills the polearm and the staff ask: Polearms (200) and Staves (227).
            static constexpr uint32 kPolearmSkill = 200;
            static constexpr uint32 kStaffSkill = 227;
            /// A two-handed polearm (item level 378) and a staff.
            static constexpr uint32 kPolearm = 71361;
            static constexpr uint32 kStaff = 59474;

            bool m_alone = false;               ///< the mace alone held at the stage
            bool m_set = false;                 ///< the Titan's Grip set held at the stage
            std::string m_before;               ///< the main-hand damage fields with the mace alone
            std::string m_after;                ///< the same with the Titan's Grip set

            /// His main-hand damage fields as a trace prints them: the least and the most damage in hundredths and the
            /// total percent group of his main-hand damage in thousandths.
            static std::string MainHandFields(Player& p)
            {
                return std::to_string(std::lround(double(p.GetFloatValue(UNIT_FIELD_MINDAMAGE)) * 100.0)) + "/" +
                       std::to_string(std::lround(double(p.GetFloatValue(UNIT_FIELD_MAXDAMAGE)) * 100.0)) + "/" +
                       std::to_string(std::lround(double(p.GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT)) * 1000.0));
            }

            /// The mace (70224) alone in his main hand, the off hand empty: both hands emptied first, the weapon-change
            /// timer cleared; true when it holds.
            bool MaceAlone(Player& p)
            {
                EmptyHands(p);
                GiveWeapon(p, kTwoHander);
                return HandsHold(p, kTwoHander, 0);
            }

            /// `entry` asked of Player::CanEquipNewItem for `slot` and made when it says it can. Kept in `reads`:
            /// `code` (the InventoryResult as a number) and `held` (the entry holds the slot afterwards).
            void Equip(Player& p, uint8 slot, uint32 entry, std::map<std::string, int64>& reads)
            {
                p.setWeaponChangeTimer(0);
                uint16 dest = 0;
                InventoryResult const result = p.CanEquipNewItem(slot, dest, entry, false);
                if (result == EQUIP_ERR_OK)
                {
                    p.EquipNewItem(dest, entry, true);
                }
                reads["code"] = int64(result);
                reads["held"] = HeldIn(p, slot) == entry ? 1 : 0;
                m_rec.Note("his " + U(entry) + " asked of the equip check for slot " + U(uint32(slot)) + ": result " + std::to_string(reads["code"]) +
                           (result == EQUIP_ERR_OK ? ", equipped" : ", not equipped"));
            }
        };
    }

    void RegisterWarriorTitansGripScenarios(Runner& r)
    {
        r.Register(new WarriorTitansGrip());
    }
}
