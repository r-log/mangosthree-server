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

#ifndef MANGOS_HARNESS_STAGEDPALADINSCENARIO_H
#define MANGOS_HARNESS_STAGEDPALADINSCENARIO_H

#include "StagedCasterScenario.h"
#include "ForcedSeams.h"
#include "social/groups/Group.h"
#include "combat/ForcedMeleeOutcome.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file StagedPaladinScenario.h
 * @brief StagedPaladinScenario, the base of every paladin scenario: a StagedCasterScenario that stages a human paladin
 * (CLASS_PALADIN) at level 85 with the weapon skills taught, a gear set on him, a seal and an aura entered by their
 * spells and his Holy Power set, and a Camel three yards ahead (within melee reach), with the melee outcomes and the
 * proc rolls forced through the seams of ForcedSeams.h. Every ScenariosPaladin<Topic>.cpp under
 * Harness/scenarios/paladin/ derives from it (through PaladinScenarioHelpers.h); later changes extend it append-only.
 *
 * It names no spells/classes/paladin/ header and calls no Paladin:: leaf, so that it builds on master as on the head
 * (the box builds master with the wave's scenario files for the BUG lines).
 *
 * The forced outcomes and procs are the shared services of StagedMeleeServices (Force, ForceCleanHit, DropForced,
 * EndForced, ForceProc, DropForcedProcs, ClearForced, AskedChance, StrikeAt, StrikeRead, CamelDamage, NoArmor,
 * StageMaxHealth, HoldInCombat, ReadyAgain, EnemyCastsAt, EnemyStartsCast, EnemyCastDone), called here as they are
 * called in the warrior's fixture. The seams are set in Prepare and taken off by the scenario's Own (EndForced), or at
 * Prepare when the base stage already finished the run. No scenario swings again until a roll lands, and no aura stands
 * in for a forced roll.
 */

namespace Harness
{
    /**
     * What every paladin scenario shares: a level 85 human paladin with no talents, taught the weapon skills (the
     * one-handed and two-handed axes, maces and swords, polearms and shields: no dual wield) and a Camel three yards
     * ahead of him (TargetDistance), so that his melee casts reach it. Besides that,
     *  - a seal entered by its spell as a triggered self-cast (EnterSeal), and an aura (EnterAura: the aura's amount
     *    and the three overflow casts it makes read back);
     *  - Holy Power set and read (SetHolyPower, HolyPower: power 9, three at most) and mana set (SetMana);
     *  - gear: nothing in either hand, a two-hander (3.6 s), a one-hander (2.6 s) with a shield, each set equipped
     *    through Player::CanEquipNewItem and EquipNewItem (GiveItem) after both hands are emptied and the weapon-change
     *    timer cleared before each weapon, with the swing delays noted; the main hand's damage held to one value
     *    (HoldWeaponDamage);
     *  - the forced outcomes and procs of ForcedSeams.h, set in Prepare and taken off by EndForced;
     *  - a friend (FriendCaster: a second player of any class in his group, with that level's stats) and the group
     *    ended again (GroupBreak);
     *  - PaladinTalents, the (talent, rank) pairs of rank spells for Talents(), for the spec waves.
     * The scenario's own spells go in KitSpells; a cast runs every 2.5 s (CastEveryMs) and is read 1.8 s after it
     * starts (CastReadMs). No pet number or guid reaches a trace or a note.
     */
    class StagedPaladinScenario : public StagedCasterScenario, public StagedMeleeServices
    {
    public:
        StagedPaladinScenario(char const* name, int order, char const* ownCategory)
            : StagedCasterScenario(name, order, ownCategory, CLASS_PALADIN) {}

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
        /// The four seals (Spell.dbc, each its own aura): Truth, Righteousness, Justice and Insight.
        static constexpr uint32 kSealOfTruth = 31801;
        static constexpr uint32 kSealOfRighteousness = 20154;
        static constexpr uint32 kSealOfJustice = 20164;
        static constexpr uint32 kSealOfInsight = 20165;

        /// The five auras: Devotion, Retribution, Concentration, Resistance and Crusader.
        static constexpr uint32 kDevotionAura = 465;
        static constexpr uint32 kRetributionAura = 7294;
        static constexpr uint32 kConcentrationAura = 19746;
        static constexpr uint32 kResistanceAura = 19891;
        static constexpr uint32 kCrusaderAura = 32223;

        /// The spells the engine casts at him beside an aura of his own, as the placeholders of the talents that change
        /// an aura (the paladin case of SpellAuraHolder::HandleSpellSpecificBoosts): 63510, 63514 and 63531 with every
        /// aura.
        static constexpr uint32 kAuraOverflows[] = { 63510, 63514, 63531 };

        /// The weapon skills a paladin of level 85 knows in play: the one-handed and two-handed axes, maces and swords,
        /// polearms and shields (Spell.dbc 196, 197, 198, 199, 200, 201, 202 and 9116; no dual wield, 674).
        static constexpr uint32 kWeaponSkills[] = { 196, 197, 198, 199, 200, 201, 202, 9116 };

        /// The gear, by item entry: a two-handed mace of 3.6 s (a two-handed axe of 3.6 s, kTwoHanderSpare, when the
        /// first is missing), a one-handed sword of 2.6 s and a shield (the weapons' delays are item_template's, the
        /// sniff's visible main-hand entries being transmog appearances).
        static constexpr uint32 kTwoHander = 70224;
        static constexpr uint32 kTwoHanderSpare = 72814;
        static constexpr uint32 kOneHander = 70229;
        static constexpr uint32 kShield = 73446;

        /// The Holy Power bar holds three at most (Unit::GetCreateMaxPowers, POWER_HOLY_POWER_DEFAULT).
        static constexpr uint32 kMaxHolyPower = 3;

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

        /// He enters the seal `seal` (Truth 31801, Righteousness 20154, Justice 20164, Insight 20165) by a triggered
        /// self-cast, his cooldown of it taken off first (it is stored on the wall clock, which the stepped clock never
        /// runs out, and a triggered cast is still refused by it); true when its holder is on him afterwards. A seal he
        /// holds already is not taken off: the engine's own rules (one seal at a time) decide what the new one does to
        /// it, and a scenario that wants a seal alone takes the old one off by RemoveAurasDueToSpell first.
        static bool EnterSeal(Player& p, uint32 seal)
        {
            p.Casting().RemoveSpellCooldown(seal, true);
            p.CastSpell(&p, seal, true);
            return p.Auras().HasAura(seal);
        }

        /// What EnterAura read: whether the aura's holder is on him, the amount of its first aura effect as the holder
        /// holds it (0 when the holder has none), and whether the holders of the three overflow casts (kAuraOverflows)
        /// are on him.
        struct AuraRead
        {
            bool held = false;                          ///< the aura's holder is on him
            int32 amount = 0;                           ///< the amount of the holder's first aura effect
            bool overflow[3] = { false, false, false }; ///< the holders of 63510, 63514 and 63531 are on him
        };

        /// The first aura effect's amount of the holder of `spellId` on `unit`, 0 when it holds none.
        static int32 FirstAmount(Unit const& unit, uint32 spellId)
        {
            SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spellId);
            if (!holder)
            {
                return 0;
            }
            for (uint32 index = 0; index < MAX_EFFECT_INDEX; ++index)
            {
                if (Aura const* aura = holder->GetAuraByEffectIndex(SpellEffectIndex(index)))
                {
                    return aura->GetModifier()->m_amount;
                }
            }
            return 0;
        }

        /// He enters the aura `aura` (Devotion 465, Retribution 7294, Concentration 19746, Resistance 19891, Crusader
        /// 32223) by a triggered self-cast, his cooldown of it taken off first as EnterSeal does; what the holder and
        /// the three overflow casts read afterwards. An aura he holds already is not taken off: the engine's own rule
        /// (one aura for each paladin) decides what the new one does to it.
        static AuraRead EnterAura(Player& p, uint32 aura)
        {
            AuraRead read;
            p.Casting().RemoveSpellCooldown(aura, true);
            p.CastSpell(&p, aura, true);
            read.held = p.Auras().HasAura(aura);
            read.amount = FirstAmount(p, aura);
            for (size_t i = 0; i < 3; ++i)
            {
                read.overflow[i] = p.Auras().HasAura(kAuraOverflows[i]);
            }
            return read;
        }

        /// His Holy Power (power 9) set to `holyPower`, held to the bar's maximum (3), and read back.
        static uint32 SetHolyPower(Player& p, uint32 holyPower)
        {
            p.SetPower(POWER_HOLY_POWER, std::min<uint32>(holyPower, p.GetMaxPower(POWER_HOLY_POWER)));
            return HolyPower(p);
        }

        /// His Holy Power.
        static uint32 HolyPower(Unit const& unit) { return unit.GetPower(POWER_HOLY_POWER); }

        /// His mana set to `value`, held to his maximum.
        static void SetMana(Player& p, uint32 value)
        {
            p.SetPower(POWER_MANA, std::min<uint32>(value, p.GetMaxPower(POWER_MANA)));
        }

        /// The entry of the item in his equipment slot `slot`; 0 for an empty slot.
        static uint32 HeldIn(Player& p, uint8 slot)
        {
            Item* held = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            return held ? held->GetEntry() : 0;
        }

        /// Whether his main hand holds `mainEntry` and his off hand `offEntry` (0 for none).
        static bool HandsHold(Player& p, uint32 mainEntry, uint32 offEntry)
        {
            return HeldIn(p, EQUIPMENT_SLOT_MAINHAND) == mainEntry && HeldIn(p, EQUIPMENT_SLOT_OFFHAND) == offEntry;
        }

        /// Both hands emptied (the main hand and the off hand destroyed). The start outfit's weapon holds his main hand
        /// and so the off hand, and no gear set equips under it: every set starts here.
        void EmptyHands(Player& p)
        {
            for (uint8 slot : { uint8(EQUIPMENT_SLOT_MAINHAND), uint8(EQUIPMENT_SLOT_OFFHAND) })
            {
                if (Item* held = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                {
                    m_rec.Note("his " + U(held->GetEntry()) + " at equipment slot " + U(uint32(slot)) +
                               " goes, so that the set takes the slot");
                    p.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
                }
            }
        }

        /// The swing delay of his main hand, as the set left it (the unhasted base: Unit::GetAttackTime), noted.
        uint32 NoteDelays(Player& p, char const* set)
        {
            uint32 const delay = p.GetAttackTime(BASE_ATTACK);
            m_rec.Note(std::string("gear ") + set + ": main hand " + U(HeldIn(p, EQUIPMENT_SLOT_MAINHAND)) +
                       ", off hand " + U(HeldIn(p, EQUIPMENT_SLOT_OFFHAND)) + "; attack time main " + U(delay) + " ms");
            return delay;
        }

        /// A weapon equipped by Player::CanEquipNewItem and EquipNewItem (GiveItem). In combat an equipped weapon sets
        /// his weapon-change timer to the global cooldown, and while it runs CanEquipItem refuses any other weapon
        /// (inventory result 39, EQUIP_ERR_CANT_DO_RIGHT_NOW); the stepped clock never runs it out, so it is cleared
        /// before each weapon, staging only.
        Item* GiveWeapon(Player& p, uint32 entry)
        {
            p.setWeaponChangeTimer(0);
            return GiveItem(&p, entry);
        }

        /// Nothing in either hand; true when both hands are empty.
        bool GiveUnarmed(Player& p)
        {
            EmptyHands(p);
            NoteDelays(p, "unarmed");
            return HandsHold(p, 0, 0);
        }

        /// A two-hander (3.6 s) in his main hand, both hands emptied first; kTwoHanderSpare (a two-handed axe, also
        /// 3.6 s) when the first is missing. The item, NULL when neither held there.
        Item* GiveTwoHander(Player& p)
        {
            EmptyHands(p);
            Item* weapon = GiveWeapon(p, kTwoHander);
            if (weapon && HandsHold(p, kTwoHander, 0))
            {
                NoteDelays(p, "two-hander");
                return weapon;
            }
            m_rec.Note("his " + U(kTwoHander) + " did not hold; the spare two-hander " + U(kTwoHanderSpare) +
                       " is tried");
            EmptyHands(p);
            weapon = GiveWeapon(p, kTwoHanderSpare);
            NoteDelays(p, "two-hander");
            return weapon && HandsHold(p, kTwoHanderSpare, 0) ? weapon : NULL;
        }

        /// A one-hander (2.6 s) in his main hand and a shield, both hands emptied first; true when both were equipped.
        bool GiveOneHandAndShield(Player& p)
        {
            EmptyHands(p);
            GiveWeapon(p, kOneHander);
            GiveItem(&p, kShield);
            NoteDelays(p, "one-hander and shield");
            return HandsHold(p, kOneHander, kShield);
        }

        /// His main hand's damage held to one value, by call: the minimum of the weapon's range set to its maximum
        /// (Unit::SetBaseWeaponDamage), then the damage fields recomputed from it (Player::UpdateDamagePhysical), so a
        /// white swing, a weapon-percent effect and a normalized-weapon effect of the main hand each carry one value: a
        /// normalized attack reads the range itself (Unit::CalculateMinMaxDamage), every other attack reads
        /// UNIT_FIELD_MINDAMAGE / MAXDAMAGE. A later stat update recomputes the fields from the held range and keeps
        /// the hold; an equip change undoes it. The value held, the main hand's maximum damage field.
        static uint32 HoldWeaponDamage(Player& p)
        {
            p.SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, p.GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE));
            p.UpdateDamagePhysical(BASE_ATTACK);
            return uint32(p.GetFloatValue(UNIT_FIELD_MAXDAMAGE));
        }

        /// The staged paladin: the first player the scenario spawned (Prepare spawns him before anyone else); NULL when
        /// none is.
        Player* StagedPlayer()
        {
            std::vector<OwnedPlayer> const& spawned = SpawnedPlayers();
            return spawned.empty() ? NULL : spawned.front().player;
        }

        /// A friend of `classId` and `level` (a second player of the harness with that level's stats:
        /// InitStatsForLevel) a few yards to his side and linked to one in-memory Group with him by Player::SetGroup
        /// (no group row and no member row: the harness never writes to the character database); the group is made on
        /// the first call. Each friend stands a step further along his side. NULL when he is not staged yet or the
        /// spawn failed. Taken out of the group again by GroupBreak before the run ends.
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

        /// How many members are linked to his group; 0 for none.
        static uint32 PartyMembers(Player& p)
        {
            uint32 members = 0;
            if (Group* group = p.GetGroup())
            {
                for (GroupReference* itr = group->GetFirstMember(); itr != NULL; itr = itr->next())
                {
                    members += itr->getSource() ? 1 : 0;
                }
            }
            return members;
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

        /// The (talent id, rank index) pairs of the talent rank spells `rankSpells`, from Talent.dbc, in their order:
        /// the answer of a scenario's Talents(). The first is a talent of the first tier of the tree the scenario wants
        /// (Holy, Protection or Retribution), so that the primary tree is that tree (Player::LearnTalent teaches the
        /// tree's primary spells and its mastery with the first talent: #1030); a talent of a deeper tier needs five
        /// points in the tree before it, the points of the ranks named before it counting. A spell that is no talent's
        /// rank answers (0, 0), which the stage refuses as an unknown talent.
        static std::vector<std::pair<uint32, uint32> > PaladinTalents(std::vector<uint32> const& rankSpells)
        {
            std::vector<std::pair<uint32, uint32> > talents;
            for (uint32 spell : rankSpells)
            {
                TalentSpellPos const* pos = GetTalentSpellPos(spell);
                talents.push_back(std::make_pair(pos ? uint32(pos->talent_id) : 0u, pos ? uint32(pos->rank) : 0u));
            }
            return talents;
        }

        /// A forced outcome as a trace prints it.
        static char const* ForcedName(Combat::ForcedOutcome outcome)
        {
            switch (outcome)
            {
                case Combat::ForcedOutcome::Hit:    return "hit";
                case Combat::ForcedOutcome::Miss:   return "miss";
                case Combat::ForcedOutcome::Dodge:  return "dodge";
                case Combat::ForcedOutcome::Parry:  return "parry";
                case Combat::ForcedOutcome::Block:  return "block";
                case Combat::ForcedOutcome::Crit:   return "crit";
                case Combat::ForcedOutcome::Resist: return "resist";
            }
            return "?";
        }

        /// A white swing's outcome as a trace prints it.
        static char const* SwingName(MeleeHitOutcome outcome)
        {
            switch (outcome)
            {
                case MELEE_HIT_EVADE:       return "evade";
                case MELEE_HIT_MISS:        return "miss";
                case MELEE_HIT_DODGE:       return "dodge";
                case MELEE_HIT_BLOCK:       return "block";
                case MELEE_HIT_PARRY:       return "parry";
                case MELEE_HIT_GLANCING:    return "glancing";
                case MELEE_HIT_CRIT:        return "crit";
                case MELEE_HIT_CRUSHING:    return "crushing";
                case MELEE_HIT_NORMAL:      return "hit";
            }
            return "?";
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

    private:
        std::unique_ptr<Group> m_party;                 ///< the group he and his friends are linked to; never stored
        std::vector<ObjectGuid> m_friends;              ///< the friends FriendCaster spawned, by guid
    };
}

#endif
