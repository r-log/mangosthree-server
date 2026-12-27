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

#ifndef MANGOS_HARNESS_STAGEDHUNTERSCENARIO_H
#define MANGOS_HARNESS_STAGEDHUNTERSCENARIO_H

#include "StagedCasterScenario.h"
#include "ForcedSeams.h"
#include "Geometry/Placement.h"
#include "social/groups/Group.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/talents/TalentMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file StagedHunterScenario.h
 * @brief StagedHunterScenario, the base of every hunter scenario: a StagedCasterScenario that stages an orc hunter
 * (CLASS_HUNTER, StagedRace) at level 85 with the weapon skills taught, a bow in the ranged slot and a Camel 25 yards
 * ahead, with the ranged outcomes and the proc rolls forced through the seams of ForcedSeams.h. Every
 * ScenariosHunter<Topic>.cpp under Harness/scenarios/hunter/ may derive from it (through HunterScenarioHelpers.h);
 * later changes extend it append-only.
 *
 * It names no spells/classes/hunter/ header and calls no Hunter:: leaf, so that it builds on master as on the head.
 */

namespace Harness
{
    /**
     * What every hunter scenario shares: a level 85 orc hunter with no talents, no primary tree and no pet, the weapon
     * skills taught, the bow kBow in the ranged slot, hands and armour empty, no aspect, 100 focus and a Camel 25 yards
     * ahead of him (TargetDistance). AfterStage does the gear and the focus; a scenario that overrides it calls this
     * one first. Besides that,
     *  - focus set and read, and his regeneration timer started anew;
     *  - Auto Shot armed, stopped and read;
     *  - an aspect worn alone;
     *  - gear: a ranged weapon or a melee weapon, the ranged weapon's damage and his ranged attack power held to one
     *    value, agility mail;
     *  - a friend (FriendCaster) in his group and the group ended again (GroupBreak), the Camel moved;
     *  - HunterTalents and TreeTalents, the (talent, rank) pairs for Talents().
     * The scenario's own spells go in KitSpells; a cast runs every 2.5 s (CastEveryMs) and is read 1.8 s after it
     * starts (CastReadMs). No pet number or guid reaches a trace or a note.
     */
    class StagedHunterScenario : public StagedCasterScenario, public StagedMeleeServices
    {
    public:
        StagedHunterScenario(char const* name, int order, char const* ownCategory)
            : StagedCasterScenario(name, order, ownCategory, CLASS_HUNTER) {}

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
        static constexpr uint32 kBeastMastery = 811;        ///< TalentTab ids
        static constexpr uint32 kMarksmanship = 807;
        static constexpr uint32 kSurvival = 809;

        static constexpr uint32 kAutoShot = 75;
        static constexpr uint32 kFocusPassive = 77442;
        /// 34082, 77442, 87324, 87816: what every hunter holds.
        static constexpr uint32 kPassives[] = { 34082, 77442, 87324, 87816 };

        static constexpr uint32 kAspectHawk = 13165;
        static constexpr uint32 kAspectCheetah = 5118;
        static constexpr uint32 kAspectPack = 13159;
        static constexpr uint32 kAspectWild = 20043;
        static constexpr uint32 kAspectFox = 82661;
        static constexpr uint32 kAspects[] = { 13165, 5118, 13159, 20043, 82661 };

        /// Bows, guns, crossbows, thrown, polearms, staves, mail.
        static constexpr uint32 kWeaponSkills[] = { 264, 266, 5011, 2567, 200, 227, 8737 };
        static constexpr uint32 kBow = 67461;               ///< ilvl 372, 3.0 s, agility, crit, resilience, no haste
        static constexpr uint32 kCrossbow = 67462;          ///< the same numbers
        static constexpr uint32 kGun = 67463;               ///< the same numbers
        static constexpr uint32 kPolearm = 73456;           ///< agility two-hander, 3.6 s
        /// Agility mail of item level 378, no set and no equip spell, head to hands. 72870 (202) and 71255 (193) carry
        /// haste rating: a scenario that reads a cast time, a swing or focus wears none of it.
        static constexpr uint32 kMail[] = { 71018, 72870, 71005, 71255, 70736, 69949, 71264, 69939 };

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

        float TargetDistance() const override { return 25.0f; }
        uint32 CastEveryMs() const override { return 2500; }
        uint32 CastReadMs() const override { return 1800; }

        /// Every equipment slot emptied (the start outfit), the bow given and 100 focus.
        void AfterStage(Player& p) override
        {
            for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            {
                EmptySlot(p, slot);
            }
            GiveRanged(p, kBow);
            SetFocus(p, 100);
        }

        // --- talents

        /// The (talent id, rank index) pairs of the talent rank spells `rankSpells`, from Talent.dbc, in their order:
        /// the answer of a scenario's Talents(). The first names the primary tree. A spell that is no talent's rank
        /// answers (0, 0), which the stage refuses as an unknown talent.
        static std::vector<std::pair<uint32, uint32> > HunterTalents(std::vector<uint32> const& rankSpells)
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
        /// spells): Beast Mastery 35029 Improved Kill Command, Marksmanship 34948 Rapid Killing, Survival 19464
        /// Improved Serpent Sting. An unknown tab answers a pair the stage refuses.
        static std::vector<std::pair<uint32, uint32> > TreeTalents(
            uint32 tab, std::vector<uint32> const& more = std::vector<uint32>())
        {
            uint32 const first =
                tab == kBeastMastery ? 35029u : tab == kMarksmanship ? 34948u : tab == kSurvival ? 19464u : 0u;
            std::vector<uint32> ranks(1, first);
            ranks.insert(ranks.end(), more.begin(), more.end());
            return HunterTalents(ranks);
        }

        // --- focus

        /// His focus set to `points`, held to his maximum; the value held.
        static uint32 SetFocus(Player& p, uint32 points)
        {
            p.SetPower(POWER_FOCUS, std::min<uint32>(points, p.GetMaxPower(POWER_FOCUS)));
            return FocusOf(p);
        }

        /// The focus he holds.
        static uint32 FocusOf(Player const& p)
        {
            return p.GetPower(POWER_FOCUS);
        }

        /// His regeneration timer started anew, so that the first tick comes 2 s later.
        static void RestartRegen(Player& p)
        {
            p.setRegenTimer(REGEN_TIME_FULL);
        }

        // --- Auto Shot

        /// Auto Shot armed at `target` as his client does it (an untriggered cast), the ranged timer ready. True when
        /// the autorepeat slot holds it.
        static bool StartAutoShot(Player& p, Unit& target)
        {
            p.Combat().setAttackTimer(RANGED_ATTACK, 0);
            p.CastSpell(&target, kAutoShot, false);
            return AutoShotOn(p);
        }

        /// Auto Shot taken out of the autorepeat slot, as the client's cancel does.
        static void StopAutoShot(Player& p)
        {
            p.Casting().InterruptSpell(CURRENT_AUTOREPEAT_SPELL, true, false);
        }

        /// Whether the autorepeat slot holds Auto Shot.
        static bool AutoShotOn(Player const& p)
        {
            Spell const* spell = p.Casting().GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL);
            return spell && spell->m_spellInfo->ID == kAutoShot;
        }

        // --- aspects

        /// The aspect worn alone: any other taken off by RemoveAurasDueToSpell, its cooldowns cleared, a triggered
        /// self-cast. 0 leaves him without one. True when that is what he wears afterwards.
        static bool WearAspect(Player& p, uint32 aspect)
        {
            for (uint32 worn : kAspects)
            {
                p.Auras().RemoveAurasDueToSpell(worn);
            }
            if (!aspect)
            {
                return std::none_of(std::begin(kAspects), std::end(kAspects),
                                    [&p](uint32 worn) { return p.Auras().HasAura(worn); });
            }
            ReadyAgain(p, aspect);
            p.CastSpell(&p, aspect, true);
            return p.Auras().HasAura(aspect);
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

        /// Both hands emptied (the main hand and the off hand destroyed).
        void EmptyHands(Player& p)
        {
            EmptySlot(p, EQUIPMENT_SLOT_MAINHAND);
            EmptySlot(p, EQUIPMENT_SLOT_OFFHAND);
        }

        /// Nothing in the ranged slot.
        void EmptyRanged(Player& p)
        {
            EmptySlot(p, EQUIPMENT_SLOT_RANGED);
        }

        /// The ranged weapon `entry` in the ranged slot, the slot emptied first and the weapon-change timer cleared
        /// (the stepped clock never runs it out in combat); NULL when refused.
        Item* GiveRanged(Player& p, uint32 entry)
        {
            EmptyRanged(p);
            p.setWeaponChangeTimer(0);
            Item* weapon = GiveItem(&p, entry);
            return weapon && HeldIn(p, EQUIPMENT_SLOT_RANGED) == entry ? weapon : NULL;
        }

        /// The weapon `entry` in his main hand, both hands emptied first and the weapon-change timer cleared; NULL when
        /// refused.
        Item* GiveMelee(Player& p, uint32 entry)
        {
            EmptyHands(p);
            p.setWeaponChangeTimer(0);
            Item* weapon = GiveItem(&p, entry);
            return weapon && HeldIn(p, EQUIPMENT_SLOT_MAINHAND) == entry ? weapon : NULL;
        }

        /// The ranged weapon's minimum and maximum damage held to `damage`, so that every roll is that value; an equip
        /// change undoes it, and the engine reads a maximum of 0 as 5. The weapon's maximum held, without attack power.
        static uint32 HoldRangedWeapon(Player& p, uint32 damage)
        {
            p.SetBaseWeaponDamage(RANGED_ATTACK, MINDAMAGE, float(damage));
            p.SetBaseWeaponDamage(RANGED_ATTACK, MAXDAMAGE, float(damage));
            p.UpdateDamagePhysical(RANGED_ATTACK);
            return uint32(p.GetWeaponDamageRange(RANGED_ATTACK, MAXDAMAGE));
        }

        /// His ranged attack power brought to `total` by a flat modifier, a whole number as the engine stores it; the
        /// total he then has.
        static int32 HoldRangedPower(Player& p, int32 total)
        {
            float const by = 1.0f + p.GetFloatValue(UNIT_FIELD_RANGED_ATTACK_POWER_MULTIPLIER);
            float const delta = std::floor((float(total) - p.GetTotalAttackPowerValue(RANGED_ATTACK)) / by + 0.5f);
            p.HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_VALUE, delta, true);
            return int32(p.GetTotalAttackPowerValue(RANGED_ATTACK) + 0.5f);
        }

        /// kMail put on, its eight slots emptied first; the number worn. Call it out of combat: the engine refuses
        /// armour in combat.
        uint32 GiveMail(Player& p)
        {
            for (uint8 slot : { uint8(EQUIPMENT_SLOT_HEAD), uint8(EQUIPMENT_SLOT_SHOULDERS),
                                uint8(EQUIPMENT_SLOT_CHEST), uint8(EQUIPMENT_SLOT_WAIST), uint8(EQUIPMENT_SLOT_LEGS),
                                uint8(EQUIPMENT_SLOT_FEET), uint8(EQUIPMENT_SLOT_WRISTS),
                                uint8(EQUIPMENT_SLOT_HANDS) })
            {
                EmptySlot(p, slot);
            }
            uint32 worn = 0;
            for (uint32 entry : kMail)
            {
                Item* piece = GiveItem(&p, entry);
                worn += piece && piece->IsEquipped() ? 1u : 0u;
            }
            return worn;
        }

        // --- others

        /// The staged hunter: the first player the scenario spawned (Prepare spawns him before anyone else); NULL when
        /// none is.
        Player* StagedPlayer()
        {
            std::vector<OwnedPlayer> const& spawned = SpawnedPlayers();
            return spawned.empty() ? NULL : spawned.front().player;
        }

        /// A friend of class `classId` and `level` (a second player of the harness with that level's stats) a few yards
        /// to his side and linked to one in-memory Group with him (no group row and no member row). He is put on the
        /// orc's side whatever race StagedRace builds his class as. A second hunter is FriendCaster(CLASS_HUNTER).
        /// NULL when the hunter is not staged yet or the spawn failed. Taken out of the group again by GroupBreak
        /// before the run ends.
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
            mate->setFactionForRace(RACE_ORC);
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

        /// The Camel moved to `yards` ahead of him (centre to centre), facing him.
        void PlaceTarget(Player& p, Creature& target, float yards)
        {
            float const facing = p.Where().Facing();
            float const x = p.Where().X() + yards * std::cos(facing);
            float const y = p.Where().Y() + yards * std::sin(facing);
            float const back = Geometry::Placement::NormalizeOrientation(facing + 3.14159265f);
            target.NearTeleportTo(x, y, Ground(x, y, p.Where().Z()), back);
        }

        /// A shot's or a trap spell's hit result as a trace prints it.
        static char const* MissName(SpellMissInfo result)
        {
            switch (result)
            {
                case SPELL_MISS_NONE:    return "hit";
                case SPELL_MISS_MISS:    return "miss";
                case SPELL_MISS_RESIST:  return "resist";
                case SPELL_MISS_DODGE:   return "dodge";
                case SPELL_MISS_PARRY:   return "parry";
                case SPELL_MISS_IMMUNE:  return "immune";
                case SPELL_MISS_DEFLECT: return "deflect";
                default:                 return "other";
            }
        }

    private:
        std::unique_ptr<Group> m_party;                 ///< the group he and his friends are linked to; never stored
        std::vector<ObjectGuid> m_friends;              ///< the friends FriendCaster spawned, by guid
    };
}

#endif
