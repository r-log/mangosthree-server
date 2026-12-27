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

#ifndef MANGOS_HARNESS_STAGEDROGUESCENARIO_H
#define MANGOS_HARNESS_STAGEDROGUESCENARIO_H

#include "StagedCasterScenario.h"
#include "ForcedSeams.h"
#include "Geometry/Placement.h"
#include "social/groups/Group.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Creature.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/talents/TalentMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/auras/SpellAuras.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file StagedRogueScenario.h
 * @brief StagedRogueScenario, the base of every rogue scenario: a StagedCasterScenario that stages an orc rogue
 * (CLASS_ROGUE, StagedRace) at level 85 with the weapon skills taught, a dagger in each hand, a thrown weapon and a
 * Camel three yards ahead, with the melee outcomes and the proc rolls forced through the seams of ForcedSeams.h. Every
 * ScenariosRogue<Topic>.cpp under Harness/scenarios/rogue/ may derive from it (through RogueScenarioHelpers.h); later
 * changes extend it append-only.
 *
 * It names no spells/classes/rogue/ header and calls no Rogue:: leaf, so that it builds on master as on the head.
 */

namespace Harness
{
    /**
     * What every rogue scenario shares: a level 85 orc rogue with no talents and no primary tree, the weapon skills
     * taught, a dagger in each hand and a thrown weapon, no poison on any of them, no armour, 100 energy, no combo
     * points and a Camel three yards ahead of him that faces him (TargetDistance). AfterStage does the gear and the
     * powers; a scenario that overrides it calls this one first. Besides that,
     *  - energy and combo points set and read, his regeneration timer started anew;
     *  - Stealth entered, left and read;
     *  - gear: a weapon in its own slot, both daggers, a poison on a weapon, a weapon's damage held to one value;
     *  - a friend (FriendCaster) in his group and the group ended again (GroupBreak), the Camel moved before or behind;
     *  - RogueTalents and TreeTalents, the (talent, rank) pairs for Talents().
     * The scenario's own spells go in KitSpells; a cast runs every 2.5 s (CastEveryMs) and is read 1.8 s after it
     * starts (CastReadMs). No pet number or guid reaches a trace or a note.
     */
    class StagedRogueScenario : public StagedCasterScenario, public StagedMeleeServices
    {
    public:
        StagedRogueScenario(char const* name, int order, char const* ownCategory)
            : StagedCasterScenario(name, order, ownCategory, CLASS_ROGUE) {}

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
        static constexpr uint32 kAssassination = 182;       ///< TalentTab ids
        static constexpr uint32 kCombat = 181;
        static constexpr uint32 kSubtlety = 183;

        static constexpr uint32 kStealth = 1784;
        static constexpr uint32 kVanish = 1856;
        static constexpr uint32 kVanishHidden = 11327;      ///< the 3 s of better stealth 1856 triggers

        /// Agility, stamina, crit and resilience only: no haste, hit, expertise or equip spell. Item level 372.
        static constexpr uint32 kDagger = 67472;            ///< main hand, 1.8 s
        static constexpr uint32 kOffDagger = 67460;         ///< off hand, 1.4 s
        static constexpr uint32 kSword = 67468;             ///< main hand, 2.6 s
        static constexpr uint32 kThrown = 67466;            ///< 1.9 s

        /// SpellItemEnchantment ids of the five poisons; 0 is none.
        static constexpr uint32 kInstant = 323;             ///< casts 8680
        static constexpr uint32 kDeadly = 7;                ///< casts 2818
        static constexpr uint32 kWound = 703;               ///< casts 13218
        static constexpr uint32 kCrippling = 22;            ///< casts 3409
        static constexpr uint32 kMindNumbing = 35;          ///< casts 5760

        /// Daggers, one-handed swords, thrown, dual wield.
        static constexpr uint32 kWeaponSkills[] = { 1180, 201, 2567, 674 };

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

        /// Every equipment slot emptied (the start outfit), both daggers and the thrown weapon given, 100 energy and no
        /// combo points.
        void AfterStage(Player& p) override
        {
            for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            {
                EmptySlot(p, slot);
            }
            GiveDaggers(p);
            GiveWeapon(p, kThrown);
            SetEnergy(p, 100);
            p.ClearComboPoints();
        }

        // --- talents

        /// The (talent id, rank index) pairs of the talent rank spells `rankSpells`, from Talent.dbc, in their order:
        /// the answer of a scenario's Talents(). The first names the primary tree. A spell that is no talent's rank
        /// answers (0, 0), which the stage refuses as an unknown talent.
        static std::vector<std::pair<uint32, uint32> > RogueTalents(std::vector<uint32> const& rankSpells)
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
        /// spells): Assassination 14168 Improved Expose Armor, Combat 13741 Improved Gouge, Subtlety 31211 Enveloping
        /// Shadows. An unknown tab answers a pair the stage refuses.
        static std::vector<std::pair<uint32, uint32> > TreeTalents(
            uint32 tab, std::vector<uint32> const& more = std::vector<uint32>())
        {
            uint32 const first =
                tab == kAssassination ? 14168u : tab == kCombat ? 13741u : tab == kSubtlety ? 31211u : 0u;
            std::vector<uint32> ranks(1, first);
            ranks.insert(ranks.end(), more.begin(), more.end());
            return RogueTalents(ranks);
        }

        // --- energy and combo points

        /// His energy set to `points`, held to his maximum; the value held.
        static uint32 SetEnergy(Player& p, uint32 points)
        {
            p.SetPower(POWER_ENERGY, std::min<uint32>(points, p.GetMaxPower(POWER_ENERGY)));
            return p.GetPower(POWER_ENERGY);
        }

        /// His regeneration timer started anew, so that the first tick comes 2 s later.
        static void RestartRegen(Player& p)
        {
            p.setRegenTimer(REGEN_TIME_FULL);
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

        /// Whether he holds combo points and they stand on `target`.
        static bool ComboOn(Player const& p, Unit const& target)
        {
            return p.GetComboPoints() && p.GetComboTargetGuid() == target.GetObjectGuid();
        }

        /// His flat energy regeneration modifier times 100, rounded, of the field out of combat; the field in combat
        /// must hold the same, else -9999.
        static int64 EnergyField(Player const& p)
        {
            uint32 const index = p.GetPowerIndex(POWER_ENERGY);
            if (index == INVALID_POWER_INDEX)
            {
                return -9999;
            }
            float const out = p.GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + index);
            float const in = p.GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER + index);
            return out == in ? int64(std::llround(double(out) * 100.0)) : -9999;
        }

        // --- stealth

        /// Stealth 1784 cast by himself, untriggered, his combat ended and its cooldown cleared first; true when it is
        /// on.
        static bool EnterStealth(Player& p)
        {
            p.Combat().CombatStop();
            ReadyAgain(p, kStealth);
            p.CastSpell(&p, kStealth, false);
            return p.Auras().HasAura(kStealth);
        }

        /// Every stealth aura taken off, as his client's cancel does (RemoveAurasDueToSpellByCancel).
        static void LeaveStealth(Player& p)
        {
            std::vector<uint32> worn;
            for (Aura const* aura : p.Auras().GetAurasByType(SPELL_AURA_MOD_STEALTH))
            {
                worn.push_back(aura->GetId());
            }
            for (uint32 spell : worn)
            {
                p.Auras().RemoveAurasDueToSpellByCancel(spell);
            }
        }

        /// Whether he has a stealth aura.
        static bool InStealth(Player const& p)
        {
            return p.Auras().HasAuraType(SPELL_AURA_MOD_STEALTH);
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

        /// The weapon `entry` in its own slot (an off-hand weapon in the off hand, a thrown or ranged weapon in the
        /// ranged slot, any other in the main hand), that slot emptied first and the weapon-change timer cleared (the
        /// stepped clock never runs it out in combat); NULL when refused.
        Item* GiveWeapon(Player& p, uint32 entry)
        {
            ItemPrototype const* proto = ObjectMgr::GetItemPrototype(entry);
            if (!proto)
            {
                m_rec.Note("no item " + U(entry));
                return NULL;
            }
            uint8 slot = EQUIPMENT_SLOT_MAINHAND;
            switch (proto->InventoryType)
            {
                case INVTYPE_WEAPONOFFHAND:
                    slot = EQUIPMENT_SLOT_OFFHAND;
                    break;
                case INVTYPE_THROWN:
                case INVTYPE_RANGED:
                case INVTYPE_RANGEDRIGHT:
                    slot = EQUIPMENT_SLOT_RANGED;
                    break;
                default:
                    break;
            }
            EmptySlot(p, slot);
            p.setWeaponChangeTimer(0);
            Item* weapon = GiveItem(&p, entry);
            return weapon && HeldIn(p, slot) == entry ? weapon : NULL;
        }

        /// kDagger in his main hand and kOffDagger in his off hand; false when a hand holds another item afterwards.
        bool GiveDaggers(Player& p)
        {
            if (!p.CanDualWield())
            {
                p.SetCanDualWield(true);
                m_rec.Note("dual wield turned on by call (no Dual Wield spell taught)");
            }
            EmptyHands(p);
            GiveWeapon(p, kDagger);
            GiveWeapon(p, kOffDagger);
            return HeldIn(p, EQUIPMENT_SLOT_MAINHAND) == kDagger && HeldIn(p, EQUIPMENT_SLOT_OFFHAND) == kOffDagger;
        }

        /// `enchant` as the temporary enchantment of the weapon in `slot`, by the calls Spell::EffectEnchantItemTmp
        /// makes (one hour), the old one taken off first; 0 takes it off. True when the slot then bears it.
        static bool PoisonWeapon(Player& p, uint8 slot, uint32 enchant)
        {
            Item* weapon = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!weapon)
            {
                return false;
            }
            p.ApplyEnchantment(weapon, TEMP_ENCHANTMENT_SLOT, false);
            if (enchant)
            {
                weapon->SetEnchantment(TEMP_ENCHANTMENT_SLOT, enchant, 3600 * IN_MILLISECONDS, 0, p.GetObjectGuid());
                p.ApplyEnchantment(weapon, TEMP_ENCHANTMENT_SLOT, true);
            }
            else
            {
                weapon->ClearEnchantment(TEMP_ENCHANTMENT_SLOT);
            }
            return weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT) == enchant;
        }

        /// The main hand, the off hand and the ranged weapon without a temporary enchantment.
        static void NoPoison(Player& p)
        {
            PoisonWeapon(p, EQUIPMENT_SLOT_MAINHAND, 0);
            PoisonWeapon(p, EQUIPMENT_SLOT_OFFHAND, 0);
            PoisonWeapon(p, EQUIPMENT_SLOT_RANGED, 0);
        }

        /// The damage of `hand`'s weapon held to one value for every roll, as StagedDruidScenario::HoldWeaponDamage;
        /// an equip change undoes it. The value held, that hand's maximum damage field.
        static uint32 HoldWeaponDamage(Player& p, WeaponAttackType hand = BASE_ATTACK)
        {
            p.SetBaseWeaponDamage(hand, MINDAMAGE, p.GetWeaponDamageRange(hand, MAXDAMAGE));
            p.UpdateDamagePhysical(hand);
            uint16 const field = hand == BASE_ATTACK ? uint16(UNIT_FIELD_MAXDAMAGE)
                                 : hand == OFF_ATTACK ? uint16(UNIT_FIELD_MAXOFFHANDDAMAGE)
                                                      : uint16(UNIT_FIELD_MAXRANGEDDAMAGE);
            return uint32(p.GetFloatValue(field));
        }

        // --- attack power (the target's armour is taken off by NoArmor, of StagedMeleeServices)

        /// His melee attack power brought to `total` by a flat modifier, a whole number as the engine stores it, as
        /// StagedHunterScenario::HoldRangedPower does for ranged. The modifier stays for the rest of the scenario; a
        /// later change of his gear or agility moves the total with it.
        static void SetAttackPower(Player& p, int32 total)
        {
            float const by = 1.0f + p.GetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER);
            float const delta = std::floor((float(total) - p.GetTotalAttackPowerValue(BASE_ATTACK)) / by + 0.5f);
            p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, delta, true);
        }

        // --- others

        /// The staged rogue: the first player the scenario spawned (Prepare spawns him before anyone else); NULL when
        /// none is.
        Player* StagedPlayer()
        {
            std::vector<OwnedPlayer> const& spawned = SpawnedPlayers();
            return spawned.empty() ? NULL : spawned.front().player;
        }

        /// A friend of class `classId` and `level` (a second player of the harness with that level's stats) a few yards
        /// to his side and linked to one in-memory Group with him (no group row and no member row). He is put on the
        /// orc's side whatever race StagedRace builds his class as. A second rogue is FriendCaster(CLASS_ROGUE). NULL
        /// when he is not staged yet or the spawn failed. Taken out of the group again by GroupBreak before the run
        /// ends.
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
            Place(p, target, yards, Geometry::Placement::NormalizeOrientation(p.Where().Facing() + 3.14159265f));
        }

        /// The Camel moved to `yards` ahead of him (centre to centre) with its back to him.
        void PlaceBehind(Player& p, Creature& target, float yards)
        {
            Place(p, target, yards, p.Where().Facing());
        }

        /// A special attack's or a magic spell's hit result as a trace prints it.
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
        void Place(Player& p, Creature& target, float yards, float orientation)
        {
            float const facing = p.Where().Facing();
            float const x = p.Where().X() + yards * std::cos(facing);
            float const y = p.Where().Y() + yards * std::sin(facing);
            target.NearTeleportTo(x, y, Ground(x, y, p.Where().Z()), orientation);
        }

        std::unique_ptr<Group> m_party;                 ///< the group he and his friends are linked to; never stored
        std::vector<ObjectGuid> m_friends;              ///< the friends FriendCaster spawned, by guid
    };
}

#endif
