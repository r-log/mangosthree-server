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

#ifndef MANGOS_HARNESS_STAGEDDRUIDSCENARIO_H
#define MANGOS_HARNESS_STAGEDDRUIDSCENARIO_H

#include "StagedCasterScenario.h"
#include "ForcedSeams.h"
#include "social/groups/Group.h"
#include "data/dbc/DBCStores.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/talents/TalentMgr.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file StagedDruidScenario.h
 * @brief StagedDruidScenario, the base of every druid scenario: a StagedCasterScenario that stages a night elf druid
 * (CLASS_DRUID) at level 85 with the weapon skills taught and a Camel three yards ahead (within melee reach), with
 * the melee outcomes and the proc rolls forced through the seams of ForcedSeams.h. Every ScenariosDruid<Topic>.cpp
 * under Harness/scenarios/druid/ may derive from it (through DruidScenarioHelpers.h); later changes extend it
 * append-only.
 *
 * It names no spells/classes/druid/ header and calls no Druid:: leaf, and reads the Eclipse bar from the raw power
 * field, so that it builds on master as on the head.
 */

namespace Harness
{
    /**
     * What every druid scenario shares: a level 85 night elf druid with no talents and no primary tree, the weapon
     * skills taught and a Camel three yards ahead of him (TargetDistance). As staged he is in caster form and holds no
     * rage, full energy and no combo points (AfterStage; a scenario that overrides it calls this one first). Besides
     * that,
     *  - a form entered alone (EnterForm), cast over the one he wears (SwapForm), taken off as the client does
     *    (CancelForm) and read back (FormOf);
     *  - rage (in tenths), energy, mana, combo points and the Eclipse bar set and read;
     *  - gear: nothing in either hand, a weapon in the main hand, its damage held to one value, leather armour;
     *  - a friend (FriendCaster) in his group and the group ended again (GroupBreak);
     *  - DruidTalents and TreeTalents, the (talent, rank) pairs for Talents().
     * The scenario's own spells go in KitSpells; a cast runs every 2.5 s (CastEveryMs) and is read 1.8 s after it
     * starts (CastReadMs). No pet number or guid reaches a trace or a note.
     */
    class StagedDruidScenario : public StagedCasterScenario, public StagedMeleeServices
    {
    public:
        StagedDruidScenario(char const* name, int order, char const* ownCategory)
            : StagedCasterScenario(name, order, ownCategory, CLASS_DRUID) {}

        /// The seams set and the stores emptied, then the stage.
        void Prepare() override
        {
            ForcedOutcomes::Install();
            ForcedProcs::Install();
            EnemyNatives().clear();
            StagedCasterScenario::Prepare();
            if (Finished())
            {
                EndForced();    // the base stage finished the run: Own is never reached (a later refusal leaves it set)
            }
        }

    protected:
        /// The form spells.
        static constexpr uint32 kCat = 768;
        static constexpr uint32 kBear = 5487;
        static constexpr uint32 kTravel = 783;
        static constexpr uint32 kAquatic = 1066;
        static constexpr uint32 kMoonkin = 24858;
        static constexpr uint32 kTree = 33891;
        static constexpr uint32 kFlight = 33943;
        static constexpr uint32 kSwiftFlight = 40120;
        static constexpr uint32 kForms[] = { 768, 5487, 783, 1066, 24858, 33891, 33943, 40120 };
        /// What the server casts beside a form: each is read by Holds, none is taught.
        static constexpr uint32 kFormCompanions[] = { 3025, 1178, 21178, 5419, 5421, 24905, 24907, 5420, 33948, 34764,
            40121, 40122, 48418, 48420, 48421, 62069, 24932 };

        static constexpr uint32 kBalance = 752;             ///< TalentTab ids
        static constexpr uint32 kFeral = 750;
        static constexpr uint32 kRestoration = 748;

        static constexpr uint32 kWeaponSkills[] = { 198, 199, 200, 227, 1180, 15590 };
        static constexpr uint32 kPolearm = 73456;           ///< agility two-hander, 3.6 s
        static constexpr uint32 kStaff = 73462;             ///< agility two-hander, 2.0 s
        static constexpr uint32 kCasterStaff = 73466;       ///< spell power staff
        static constexpr uint32 kFeralLeather[] = { 65190, 65193, 65192, 65191, 65189, 65122, 65144, 65050 };
        static constexpr uint32 kCasterLeather[] = { 65195, 65198, 65197, 65196, 65194, 65057, 65128, 65021 };

        /// The yards a friend stands to his side, and the yards between two friends.
        static constexpr float kFriendSide = 4.0f;
        static constexpr float kFriendSpacing = 3.0f;

        /// The spells his stage teaches besides the weapon skills: the scenario's own.
        virtual std::vector<uint32> KitSpells() const { return std::vector<uint32>(); }

        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return std::vector<std::pair<uint32, uint32> >();
        }

        std::vector<uint32> Spells() const override
        {
            std::vector<uint32> spells(std::begin(kWeaponSkills), std::end(kWeaponSkills));
            std::vector<uint32> const own = KitSpells();
            for (uint32 spell : own)
            {
                if (std::find(spells.begin(), spells.end(), spell) == spells.end())
                {
                    spells.push_back(spell);
                }
            }
            return spells;
        }

        float TargetDistance() const override { return 3.0f; }
        uint32 CastEveryMs() const override { return 2500; }
        uint32 CastReadMs() const override { return 1800; }

        /// No rage, full energy and no combo points, so that every scenario starts from the same powers.
        void AfterStage(Player& p) override
        {
            SetRage(p, 0);
            SetEnergy(p, p.GetMaxPower(POWER_ENERGY));
            p.ClearComboPoints();
        }

        // --- talents

        /// The (talent id, rank index) pairs of the talent rank spells `rankSpells`, from Talent.dbc, in their order:
        /// the answer of a scenario's Talents(). The first names the primary tree. A spell that is no talent's rank
        /// answers (0, 0), which the stage refuses as an unknown talent.
        static std::vector<std::pair<uint32, uint32> > DruidTalents(std::vector<uint32> const& rankSpells)
        {
            std::vector<std::pair<uint32, uint32> > talents;
            for (uint32 spell : rankSpells)
            {
                TalentSpellPos const* pos = GetTalentSpellPos(spell);
                talents.push_back(std::make_pair(pos ? uint32(pos->talent_id) : 0u, pos ? uint32(pos->rank) : 0u));
            }
            return talents;
        }

        /// The primary tree `tab` chosen by one point that changes no number these scenarios read, then `more` (rank
        /// spells): Balance 16814 Starlight Wrath, Feral 17002 Feral Swiftness, Restoration 16833 Natural
        /// Shapeshifter. An unknown tab answers a pair the stage refuses.
        static std::vector<std::pair<uint32, uint32> > TreeTalents(
            uint32 tab, std::vector<uint32> const& more = std::vector<uint32>())
        {
            uint32 const first = tab == kBalance ? 16814u : tab == kFeral ? 17002u : tab == kRestoration ? 16833u : 0u;
            std::vector<uint32> ranks(1, first);
            ranks.insert(ranks.end(), more.begin(), more.end());
            return DruidTalents(ranks);
        }

        // --- forms (a form rewrites rage and energy: SetRage and SetEnergy come after it)

        /// The form entered alone: any form he wears taken off by RemoveAurasDueToSpell, the cooldown and global
        /// cooldown of `form` cleared, then a triggered self-cast. 0 leaves him in caster form. True when it is worn
        /// afterwards.
        static bool EnterForm(Player& p, uint32 form)
        {
            for (uint32 worn : kForms)
            {
                p.Auras().RemoveAurasDueToSpell(worn);
            }
            if (!form)
            {
                return p.GetShapeshiftForm() == FORM_NONE;
            }
            return SwapForm(p, form);
        }

        /// The form cast over the one he wears, nothing taken off first: the engine's own rule decides. Its cooldown
        /// is cleared first; true when he wears it afterwards.
        static bool SwapForm(Player& p, uint32 form)
        {
            ReadyAgain(p, form);
            p.CastSpell(&p, form, true);
            return p.Auras().HasAura(form);
        }

        /// The form taken off as the client's cancel does (RemoveAurasDueToSpellByCancel).
        static void CancelForm(Player& p)
        {
            for (uint32 form : kForms)
            {
                if (p.Auras().HasAura(form))
                {
                    p.Auras().RemoveAurasDueToSpellByCancel(form);
                }
            }
        }

        /// "caster", "cat", "bear", "travel", "aquatic", "moonkin", "tree", "flight", "swiftflight"; "form<n>" for
        /// any other.
        static std::string FormOf(Unit const& unit)
        {
            switch (unit.GetShapeshiftForm())
            {
                case FORM_NONE:         return "caster";
                case FORM_CAT:          return "cat";
                case FORM_BEAR:         return "bear";
                case FORM_TRAVEL:       return "travel";
                case FORM_AQUA:         return "aquatic";
                case FORM_MOONKIN:      return "moonkin";
                case FORM_TREE:         return "tree";
                case FORM_FLIGHT:       return "flight";
                case FORM_FLIGHT_EPIC:  return "swiftflight";
                default:                return "form" + U(uint32(unit.GetShapeshiftForm()));
            }
        }

        // --- powers

        /// His rage set to `tenths` (1000 = 100 rage), held to his maximum; the value held.
        static uint32 SetRage(Player& p, uint32 tenths)
        {
            p.SetPower(POWER_RAGE, std::min<uint32>(tenths, p.GetMaxPower(POWER_RAGE)));
            return p.GetPower(POWER_RAGE);
        }

        /// His energy set to `points`, held to his maximum; the value held.
        static uint32 SetEnergy(Player& p, uint32 points)
        {
            p.SetPower(POWER_ENERGY, std::min<uint32>(points, p.GetMaxPower(POWER_ENERGY)));
            return p.GetPower(POWER_ENERGY);
        }

        /// His mana set to `percent` of his maximum; the value held.
        static uint32 SetMana(Player& p, uint32 percent)
        {
            uint64 const mana = uint64(p.GetMaxPower(POWER_MANA)) * std::min<uint32>(percent, 100u) / 100u;
            p.SetPower(POWER_MANA, uint32(mana));
            return p.GetPower(POWER_MANA);
        }

        /// Exactly `points` combo points on `target`; 0 clears them. The number he holds.
        static uint32 SetCombo(Player& p, Unit& target, uint8 points)
        {
            p.ClearComboPoints();
            if (points)
            {
                p.AddComboPoints(&target, int8(points));
            }
            return p.GetComboPoints();
        }

        /// The signed word of his Eclipse power field, -100 (Lunar) to 100 (Solar); 0 for a unit with no such field.
        static int32 Eclipse(Unit const& unit)
        {
            uint32 const index = unit.GetPowerIndex(POWER_ECLIPSE);
            return index == INVALID_POWER_INDEX ? 0 : unit.GetInt32Value(UNIT_FIELD_POWER1 + index);
        }

        /// His Eclipse power set to `value` through Unit::SetPower(POWER_ECLIPSE, value), which holds it to the bar's
        /// ends; the value held afterwards. 0 on an engine that has no signed Eclipse power.
        static int32 SetEclipse(Player& p, int32 value)
        {
            p.SetPower(POWER_ECLIPSE, value);
            return Eclipse(p);
        }

        // --- gear

        /// The entry of the item in his equipment slot `slot`; 0 for an empty slot.
        static uint32 HeldIn(Player& p, uint8 slot)
        {
            Item* held = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            return held ? held->GetEntry() : 0;
        }

        /// The item in his equipment slot `slot` destroyed, noted.
        void EmptySlot(Player& p, uint8 slot)
        {
            if (Item* held = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                m_rec.Note("his " + U(held->GetEntry()) + " at equipment slot " + U(uint32(slot)) +
                           " goes, so that the set takes the slot");
                p.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
            }
        }

        /// Both hands emptied (the main hand and the off hand destroyed). The start outfit's weapon holds his main
        /// hand, and no two-hander equips beside an off hand: every set starts here.
        void EmptyHands(Player& p)
        {
            EmptySlot(p, EQUIPMENT_SLOT_MAINHAND);
            EmptySlot(p, EQUIPMENT_SLOT_OFFHAND);
        }

        /// The weapon `entry` in his main hand, both hands emptied first; NULL when refused. In combat an equipped
        /// weapon sets his weapon-change timer, which the stepped clock never runs out, so it is cleared before.
        Item* GiveWeapon(Player& p, uint32 entry)
        {
            EmptyHands(p);
            p.setWeaponChangeTimer(0);
            Item* weapon = GiveItem(&p, entry);
            return weapon && HeldIn(p, EQUIPMENT_SLOT_MAINHAND) == entry ? weapon : NULL;
        }

        /// Nothing in either hand; true when both hands are empty.
        bool GiveUnarmed(Player& p)
        {
            EmptyHands(p);
            return !HeldIn(p, EQUIPMENT_SLOT_MAINHAND) && !HeldIn(p, EQUIPMENT_SLOT_OFFHAND);
        }

        /// The main hand's damage held to one value for every roll, as StagedPaladinScenario::HoldWeaponDamage; an
        /// equip change undoes it. The value held, the main hand's maximum damage field.
        static uint32 HoldWeaponDamage(Player& p)
        {
            p.SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, p.GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE));
            p.UpdateDamagePhysical(BASE_ATTACK);
            return uint32(p.GetFloatValue(UNIT_FIELD_MAXDAMAGE));
        }

        /// The eight armour pieces of `entries` put on, their eight slots emptied first; the number worn. Call it out
        /// of combat: the engine refuses armour in combat.
        uint32 GiveLeather(Player& p, uint32 const (&entries)[8])
        {
            for (uint8 slot : { uint8(EQUIPMENT_SLOT_HEAD), uint8(EQUIPMENT_SLOT_SHOULDERS),
                                uint8(EQUIPMENT_SLOT_CHEST), uint8(EQUIPMENT_SLOT_WAIST), uint8(EQUIPMENT_SLOT_LEGS),
                                uint8(EQUIPMENT_SLOT_FEET), uint8(EQUIPMENT_SLOT_WRISTS),
                                uint8(EQUIPMENT_SLOT_HANDS) })
            {
                EmptySlot(p, slot);
            }
            uint32 worn = 0;
            for (uint32 entry : entries)
            {
                Item* piece = GiveItem(&p, entry);
                worn += piece && piece->IsEquipped() ? 1u : 0u;
            }
            return worn;
        }

        // --- others

        /// The staged druid: the first player the scenario spawned (Prepare spawns him before anyone else); NULL when
        /// none is.
        Player* StagedPlayer()
        {
            std::vector<OwnedPlayer> const& spawned = SpawnedPlayers();
            return spawned.empty() ? NULL : spawned.front().player;
        }

        /// A friend of class `classId` and `level` (a second player of the harness with that level's stats) a few yards
        /// to his side and linked to one in-memory Group with him (no group row and no member row). A second druid is
        /// FriendCaster(CLASS_DRUID). NULL when he is not staged yet or the spawn failed. Taken out of the group again
        /// by GroupBreak before the run ends.
        Player* FriendCaster(uint8 classId, uint32 level = 85)
        {
            Player* him = StagedPlayer();
            if (!him)
            {
                return NULL;
            }
            if (!m_party || him->GetGroup() != m_party.get())
            {
                m_party.reset(new Group());
                him->SetGroup(m_party.get(), 0);
            }
            float const y = P0.y + kFriendSide + kFriendSpacing * float(m_friends.size());
            Player* mate = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), classId);
            if (!mate)
            {
                return NULL;
            }
            mate->SetLevel(level);
            mate->InitStatsForLevel(true);
            mate->SetGroup(m_party.get(), 0);
            m_friends.push_back(mate->GetObjectGuid());
            return mate;
        }

        /// He and each of his friends leave the group, which is deleted; nothing when there is none.
        void GroupBreak(Player& p)
        {
            if (!m_party)
            {
                return;
            }
            if (p.GetGroup() == m_party.get())
            {
                p.SetGroup(NULL);
            }
            for (OwnedPlayer const& spawned : SpawnedPlayers())
            {
                if (std::find(m_friends.begin(), m_friends.end(), spawned.guid) != m_friends.end() && spawned.player &&
                    spawned.player->GetGroup() == m_party.get())
                {
                    spawned.player->SetGroup(NULL);
                }
            }
            m_party.reset();
            m_friends.clear();
            m_rec.Note("he and his friends left the group");
        }

        /// A special attack's or a magic spell's hit result as a trace prints it.
        static char const* MissName(SpellMissInfo result)
        {
            switch (result)
            {
                case SPELL_MISS_NONE:   return "hit";
                case SPELL_MISS_MISS:   return "miss";
                case SPELL_MISS_DODGE:  return "dodge";
                case SPELL_MISS_PARRY:  return "parry";
                default:                return "other";
            }
        }

        /// FriendCaster of another race: the friend is built as a night elf and his race byte set to `race` before
        /// anything is cast, so that what reads his race reads it; his stats and body stay the night elf's.
        Player* FriendCaster(uint8 classId, uint32 level, uint8 race)
        {
            Player* mate = FriendCaster(classId, level);
            if (mate)
            {
                mate->SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
            }
            return mate;
        }

    private:
        std::unique_ptr<Group> m_party;                 ///< the group he and his friends are linked to; never stored
        std::vector<ObjectGuid> m_friends;              ///< the friends FriendCaster spawned, by guid
    };
}

#endif
