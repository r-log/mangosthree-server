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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "entities/player/inventory/InventoryMgr.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorTitansGrip.cpp
 * @brief The scenario of Titan's Grip's weapons (1943): the axes, maces and swords in one hand, no penalty, and a
 * polearm or a staff that goes into neither hand beside another weapon but takes both hands, as any two-hander does
 * without the talent.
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
         *  - a two-handed mace (70224) in his main hand, his main-hand percent group read; then the Titan's Grip set,
         *    the mace (70224) and a two-handed axe (72814) in the off hand (GiveTitanGrip: the engine casts 49152 at
         *    him), the group read again: Titan's Grip's penalty 49152 holds 0 percent, and the group is the same.
         * Then, each by its own act, with both hands emptied first:
         *  1. the mace (70224) in the main hand, a two-handed polearm (71361, item level 378, subclass 6) into the
         *     off hand;
         *  2. the same hands, a staff (59474, subclass 10) into the off hand;
         *  3. the set again, the mace taken out, the polearm into the main hand with the axe (72814) in the off hand;
         *  4. a one-hander in each hand (70229, 63799), the main-hand one taken out, the polearm into the main hand
         *     with the one-hander (63799) in the off hand;
         *  5. the mace alone, the polearm right-clicked;
         *  6. the polearm alone in the main hand, the one-hander (70229) right-clicked, then the axe (72814).
         * Each equip of 1 to 4 is asked of Player::CanEquipNewItem for the slot, and made when it says it can
         * (EquipNewItem); 3 and 4 are followed by the call the client's equip handlers make
         * (AutoUnequipOffhandIfNeed). A right-click is the client's auto-equip (CMSG_AUTOEQUIP_ITEM): CanEquipItem
         * with no slot and swap on, the free-slot search and then the swap choosing the slot; the harness reaches it
         * through CanEquipNewItem(NULL_SLOT, dest, entry, true), asked and not made, and the slot it chose is read.
         *
         * The client's text reads "Allows you to equip two-handed axes, maces and swords in one hand", and Titan's
         * Grip's own weapon mask (46917's equipped item subclass, 41395) holds the subclasses 0, 1, 4, 5, 7, 8, 13
         * and 15. A polearm and a staff are two-handed weapons the mask does not hold: the head handles them as
         * without Titan's Grip. Refused in the off hand (EQUIP_ERR_CANT_DUAL_WIELD, 14); in the main hand they take
         * both hands, so the off hand, whatever it holds, goes to the bags (AutoUnequipOffhandIfNeed), and the equip
         * is refused only when the bags have no room; and a right-click goes to the main hand beside a weapon, or
         * over a polearm in it, where the free-slot search would take the empty off hand. The master lets both in the
         * off hand, leaves the off hand's item beside the polearm and picks the empty off hand for every right-click.
         *
         * `grip` compares the main hand's total percent group alone (UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT, in
         * thousandths), the mace alone against the set with 49152 held: Titan's Grip's penalty is an aura 79 and
         * lands there, which an unchanged group shows as no penalty. The damage fields (the least and the most
         * damage) are not judged, since the set's axe adds 406 Strength, which raises the attack power and so both
         * fields at once; the note prints them.
         *
         * `titansGrip`: `grip=<49152 held>/<its amount>/<the main-hand percent group: same or changed>,
         * polearmOff=<the result>/<held in the off hand>, staffOff=<result>/<held>, polearmMain=<result>/<held in the
         * main hand>/<the off hand's entry, 0 for none>, overOne=<the same three for the one-hander>,
         * click=<result>/<the slot chosen: main, off or none>, clickOne=<the same>, clickAxe=<the same>`, a result as
         * the number of its InventoryResult (0 equips, 14 EQUIP_ERR_CANT_DUAL_WIELD, 13
         * EQUIP_ERR_CANT_EQUIP_WITH_TWOHANDED). OK on the head (the off hand's item in the bags after 3 and 4) at:
         *   grip=1/0/same,polearmOff=14/no,staffOff=14/no,polearmMain=0/yes/0,overOne=0/yes/0,
         *   click=0/main,clickOne=0/main,clickAxe=0/main
         * The master reads (BUG):
         *   grip=1/0/same,polearmOff=0/yes,staffOff=0/yes,polearmMain=0/yes/72814,overOne=0/yes/63799,
         *   click=0/off,clickOne=0/off,clickAxe=0/off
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
                m_before = MainHandPercent(p);
                m_fieldsBefore = MainHandFields(p);
                m_set = GiveTitanGrip(p);
                m_after = MainHandPercent(p);
                m_fieldsAfter = MainHandFields(p);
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
                        // 46917's effects (155, 140) put no aura on him: the talent is the spell known and its flag on
                        reads["talent"] = p->HasSpell(kTitansGrip) && p->CanTitanGrip() ? 1 : 0;
                        reads["set"] = m_set && HandsHold(*p, kTwoHander, kTitanOffHander) ? 1 : 0;
                        reads["penalty"] = Holds(p, kTitansGripPenalty);
                        reads["amount"] = FirstAmountOf(p, kTitansGripPenalty);
                        reads["skills"] = p->HasSpell(kPolearmSkill) && p->HasSpell(kStaffSkill) ? 1 : 0;
                        m_rec.Note("his main-hand percent group with the mace alone: " + m_before + "; with the Titan's Grip set: " +
                                   m_after + " (thousandths); his main-hand fields (the least damage, the most, the group) with the mace alone: " +
                                   m_fieldsBefore + "; with the set: " + m_fieldsAfter + "; 49152 held " + std::to_string(reads["penalty"]) +
                                   " at amount " + std::to_string(reads["amount"]));
                        break;
                    case kPolearmOff:
                        reads["set"] = MaceAlone(*p) ? 1 : 0;
                        Equip(*p, EQUIPMENT_SLOT_OFFHAND, kPolearm, reads);
                        break;
                    case kStaffOff:
                        reads["set"] = MaceAlone(*p) ? 1 : 0;
                        Equip(*p, EQUIPMENT_SLOT_OFFHAND, kStaff, reads);
                        break;
                    case kPolearmMain:
                        reads["set"] = GiveTitanGrip(*p) ? 1 : 0;
                        PolearmOver(*p, kTitanOffHander, reads);
                        break;
                    case kOverOne:
                        reads["set"] = GiveDualWield(*p) ? 1 : 0;
                        PolearmOver(*p, kOffHander, reads);
                        break;
                    case kClick:
                        reads["set"] = MaceAlone(*p) ? 1 : 0;
                        Click(*p, kPolearm, "click", reads);
                        break;
                    default:
                        EmptyHands(*p);
                        GiveWeapon(*p, kPolearm);
                        reads["set"] = HandsHold(*p, kPolearm, 0) ? 1 : 0;
                        Click(*p, kOneHander, "clickOne", reads);
                        Click(*p, kTitanOffHander, "clickAxe", reads);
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
                auto number = [](int64 value) { return std::to_string(value); };
                auto slotName = [](int64 slot) { return slot == EQUIPMENT_SLOT_MAINHAND ? "main" : slot == EQUIPMENT_SLOT_OFFHAND ? "off" : "none"; };
                std::string const value =
                    std::string("grip=") + number(read(kStage, "penalty")) + "/" + number(read(kStage, "amount")) + "/" +
                    (m_before == m_after ? "same" : "changed") + ",polearmOff=" + number(read(kPolearmOff, "code")) + "/" +
                    yes(read(kPolearmOff, "held")) + ",staffOff=" + number(read(kStaffOff, "code")) + "/" +
                    yes(read(kStaffOff, "held")) + ",polearmMain=" + number(read(kPolearmMain, "code")) + "/" +
                    yes(read(kPolearmMain, "main")) + "/" + number(read(kPolearmMain, "off")) + ",overOne=" +
                    number(read(kOverOne, "code")) + "/" + yes(read(kOverOne, "main")) + "/" + number(read(kOverOne, "off")) +
                    ",click=" + number(read(kClick, "clickCode")) + "/" + slotName(read(kClick, "clickSlot")) + ",clickOne=" +
                    number(read(kClickOver, "clickOneCode")) + "/" + slotName(read(kClickOver, "clickOneSlot")) + ",clickAxe=" +
                    number(read(kClickOver, "clickAxeCode")) + "/" + slotName(read(kClickOver, "clickAxeSlot"));
                // a refusal for another reason (a skill, a level, no room in the bags) proves nothing: the code is 0 or
                // the one a rule of the equip check answers, which reads BUG below
                auto known = [&read](uint32 k, char const* name, int64 refusal)
                {
                    return read(k, name) == EQUIP_ERR_OK || read(k, name) == refusal;
                };
                // each staging term by name, so that an INVALID line names the ones that did not hold
                std::vector<std::pair<char const*, bool> > const terms = {
                    { "alone", m_alone }, { "set", m_set }, { "talent", read(kStage, "talent") == 1 },
                    { "stageSet", read(kStage, "set") == 1 }, { "skills", read(kStage, "skills") == 1 },
                    { "polearmOffSet", read(kPolearmOff, "set") == 1 }, { "staffOffSet", read(kStaffOff, "set") == 1 },
                    { "polearmMainSet", read(kPolearmMain, "set") == 1 },
                    { "polearmMainHole", read(kPolearmMain, "hole") == 1 },
                    { "overOneSet", read(kOverOne, "set") == 1 }, { "overOneHole", read(kOverOne, "hole") == 1 },
                    { "clickSet", read(kClick, "set") == 1 }, { "clickOverSet", read(kClickOver, "set") == 1 },
                    { "polearmOffCode", known(kPolearmOff, "code", EQUIP_ERR_CANT_DUAL_WIELD) },
                    { "staffOffCode", known(kStaffOff, "code", EQUIP_ERR_CANT_DUAL_WIELD) },
                    { "polearmMainCode", known(kPolearmMain, "code", EQUIP_ERR_CANT_EQUIP_WITH_TWOHANDED) },
                    { "overOneCode", known(kOverOne, "code", EQUIP_ERR_CANT_EQUIP_WITH_TWOHANDED) },
                    { "clickCode", known(kClick, "clickCode", EQUIP_ERR_CANT_DUAL_WIELD) },
                    { "clickOneCode", known(kClickOver, "clickOneCode", EQUIP_ERR_CANT_EQUIP_WITH_TWOHANDED) },
                    { "clickAxeCode", known(kClickOver, "clickAxeCode", EQUIP_ERR_CANT_EQUIP_WITH_TWOHANDED) } };
                std::string failed;
                for (std::pair<char const*, bool> const& term : terms)
                {
                    if (!term.second)
                    {
                        failed += failed.empty() ? term.first : std::string("/") + term.first;
                    }
                }
                if (!failed.empty())
                {
                    return "INVALID(the Titan's Grip set, its talent or the two skills did not hold, or an equip was refused for a reason the "
                           "scenario does not judge; failed: " + failed + "; " + value + ")";
                }
                // a polearm into the main hand is equipped and takes both hands: the off hand, whatever it holds, is
                // empty after the equip handlers' call and its item is in the bags
                auto takesBothHands = [&read](uint32 k)
                {
                    return read(k, "code") == EQUIP_ERR_OK && read(k, "main") == 1 && read(k, "off") == 0 && read(k, "bagged") == 1;
                };
                // a right-click goes to the main hand (swapping its weapon out), where the free-slot search would take
                // the empty off hand
                auto clickMain = [&read](uint32 k, char const* code, char const* slot)
                {
                    return read(k, code) == EQUIP_ERR_OK && read(k, slot) == EQUIPMENT_SLOT_MAINHAND;
                };
                bool const ok = read(kStage, "penalty") == 1 && read(kStage, "amount") == 0 && m_before == m_after &&
                                read(kPolearmOff, "code") == EQUIP_ERR_CANT_DUAL_WIELD && read(kPolearmOff, "held") == 0 &&
                                read(kStaffOff, "code") == EQUIP_ERR_CANT_DUAL_WIELD && read(kStaffOff, "held") == 0 &&
                                takesBothHands(kPolearmMain) && takesBothHands(kOverOne) &&
                                clickMain(kClick, "clickCode", "clickSlot") &&
                                clickMain(kClickOver, "clickOneCode", "clickOneSlot") &&
                                clickMain(kClickOver, "clickAxeCode", "clickAxeSlot");
                std::string const detail =
                    "Titan's Grip holds the axes, maces and swords of two hands in one hand with a penalty of 0 percent (49152 at amount 0, "
                    "his main-hand percent group unchanged) and holds no polearm or staff: neither goes into the off hand (refused as a "
                    "second two-hander is without the talent), a polearm in the main hand takes both hands (the off hand's axe or "
                    "one-hander goes to the bags), and a right-click swaps into the main hand as without the talent; the master lets "
                    "each of them into the off hand, keeps the off hand's item beside the polearm and picks the empty off hand";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kPolearmOff, kStaffOff, kPolearmMain, kOverOne, kClick, kClickOver,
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
            std::string m_before;               ///< the main-hand percent group with the mace alone, in thousandths
            std::string m_after;                ///< the same with the Titan's Grip set
            std::string m_fieldsBefore;         ///< the main-hand damage fields with the mace alone (noted, not judged)
            std::string m_fieldsAfter;          ///< the same with the Titan's Grip set

            /// The total percent group of his main-hand damage in thousandths: where Titan's Grip's penalty (aura 79)
            /// would land.
            static std::string MainHandPercent(Player& p)
            {
                return std::to_string(std::lround(double(p.GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT)) * 1000.0));
            }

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

            /// The polearm into the main hand over `offEntry` in his off hand, the hands set by the caller: the main
            /// hand's weapon destroyed first (an equip asks for an empty slot), the polearm asked of the equip check
            /// and made when it says it can, then the call the client's equip handlers make after an equip
            /// (AutoUnequipOffhandIfNeed), which clears the off hand a two-hander takes. Kept in `reads`: `hole` (the
            /// hands as the act expects them), `code` and `held` (see Equip), `main` (the polearm holds the main
            /// hand), `off` (the off hand's entry, 0 for none) and `bagged` (the off hand empty and `offEntry` still
            /// his, so in his bags).
            void PolearmOver(Player& p, uint32 offEntry, std::map<std::string, int64>& reads)
            {
                p.DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, true);
                reads["hole"] = HeldIn(p, EQUIPMENT_SLOT_MAINHAND) == 0 && HeldIn(p, EQUIPMENT_SLOT_OFFHAND) == offEntry ? 1 : 0;
                Equip(p, EQUIPMENT_SLOT_MAINHAND, kPolearm, reads);
                if (reads["code"] == EQUIP_ERR_OK)
                {
                    p.AutoUnequipOffhandIfNeed();
                }
                reads["main"] = HeldIn(p, EQUIPMENT_SLOT_MAINHAND) == kPolearm ? 1 : 0;
                reads["off"] = HeldIn(p, EQUIPMENT_SLOT_OFFHAND);
                reads["bagged"] = reads["off"] == 0 && p.GetInventoryMgr().HasItemCount(offEntry, 1) ? 1 : 0;
                m_rec.Note("after the equip: his main hand holds " + U(HeldIn(p, EQUIPMENT_SLOT_MAINHAND)) + ", his off hand " +
                           U(uint32(reads["off"])) + ", the off hand's " + U(offEntry) + (reads["bagged"] ? " in his bags" : " not in his bags"));
            }

            /// `entry` right-clicked, as the client's auto-equip asks it (CMSG_AUTOEQUIP_ITEM: Player::CanEquipItem
            /// with no slot and swap on): asked of Player::CanEquipNewItem and not made. Kept in `reads` under `name`:
            /// `<name>Code` (the InventoryResult as a number) and `<name>Slot` (the equipment slot the check chose,
            /// NULL_SLOT for none).
            void Click(Player& p, uint32 entry, char const* name, std::map<std::string, int64>& reads)
            {
                p.setWeaponChangeTimer(0);
                uint16 dest = 0;
                InventoryResult const result = p.CanEquipNewItem(NULL_SLOT, dest, entry, true);
                int64 const slot = result == EQUIP_ERR_OK ? int64(dest & 0xFF) : int64(NULL_SLOT);
                reads[std::string(name) + "Code"] = int64(result);
                reads[std::string(name) + "Slot"] = slot;
                m_rec.Note("his " + U(entry) + " right-clicked (the equip check with no slot, swap on): result " + std::to_string(int64(result)) +
                           ", slot " + std::to_string(slot) + " (main hand " + U(uint32(EQUIPMENT_SLOT_MAINHAND)) + ", off hand " +
                           U(uint32(EQUIPMENT_SLOT_OFFHAND)) + ")");
            }
        };
    }

    void RegisterWarriorTitansGripScenarios(Runner& r)
    {
        r.Register(new WarriorTitansGrip());
    }
}
