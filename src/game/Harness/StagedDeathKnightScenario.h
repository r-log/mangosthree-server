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

#ifndef MANGOS_HARNESS_STAGEDDEATHKNIGHTSCENARIO_H
#define MANGOS_HARNESS_STAGEDDEATHKNIGHTSCENARIO_H

#include "StagedCasterScenario.h"
#include "ForcedSeams.h"
#include "social/groups/Group.h"
#include "data/dbc/DBCStores.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/spells/RuneMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file StagedDeathKnightScenario.h
 * @brief StagedDeathKnightScenario, the base of every death knight scenario: a StagedCasterScenario that stages a human
 * death knight (CLASS_DEATH_KNIGHT) at level 85 with the weapon skills taught (dual wield too) and a Camel three yards
 * ahead (within melee reach), with the melee outcomes and the proc rolls forced through the seams of ForcedSeams.h.
 * Every ScenariosDeathKnight<Topic>.cpp under Harness/scenarios/deathknight/ derives from it (through
 * DeathKnightScenarioHelpers.h); later changes extend it append-only.
 *
 * It names no spells/classes/deathknight/ header and calls no DeathKnight:: leaf, and reads the runes only through
 * Player::GetRuneMgr, so that it builds on master as on the head.
 */

namespace Harness
{
    /**
     * What every death knight scenario shares: a level 85 human death knight with no talents, the weapon skills taught
     * (Dual Wield too) and a Camel three yards ahead of him (TargetDistance). As staged, all six runes are ready at
     * their base types, he holds no runic power and no presence. Besides that,
     *  - a presence entered alone (EnterPresence) or cast over the one he holds (SwapPresence), and the presences read
     *    back (PresencesOf);
     *  - the runes read (ReadRunes, RuneText) and set by call (SetRune, ReadyRunes, SpendRunes): slots 0 and 1 are
     *    blood, 2 and 3 unholy, 4 and 5 frost;
     *  - runic power set and read in tenths (SetRunicPower, RunicPower);
     *  - gear: nothing in either hand, a two-hander (3.6 s), a one-hander in each hand, a weapon's damage held to one
     *    value and a runeforge put on it (Runeforge);
     *  - a friend (FriendCaster) in his group and the group ended again (GroupBreak);
     *  - DeathKnightTalents, the (talent, rank) pairs of rank spells for Talents().
     * The scenario's own spells go in KitSpells; a cast runs every 2.5 s (CastEveryMs) and is read 1.8 s after it
     * starts (CastReadMs). No pet number or guid reaches a trace or a note.
     */
    class StagedDeathKnightScenario : public StagedCasterScenario, public StagedMeleeServices
    {
    public:
        StagedDeathKnightScenario(char const* name, int order, char const* ownCategory)
            : StagedCasterScenario(name, order, ownCategory, CLASS_DEATH_KNIGHT) {}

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
        /// The three presences (Spell.dbc).
        static constexpr uint32 kBloodPresence = 48263;
        static constexpr uint32 kUnholyPresence = 48265;
        static constexpr uint32 kFrostPresence = 48266;
        static constexpr uint32 kPresences[] = { 48263, 48266, 48265 };
        /// The hidden auras beside a presence: damage and crit taken, rune speed, kept runic power, kept movement.
        static constexpr uint32 kPresenceCompanions[] = { 61261, 63611, 63621, 63622 };

        /// The weapon skills a death knight of level 85 knows in play: the one-handed and two-handed axes, maces and
        /// swords, polearms and dual wield.
        static constexpr uint32 kWeaponSkills[] = { 196, 197, 198, 199, 200, 201, 202, 674 };

        static constexpr uint32 kTwoHander = 70224;         ///< mace, 3.6 s
        static constexpr uint32 kTwoHanderSpare = 72814;    ///< axe, 3.6 s
        static constexpr uint32 kOneHander = 70229;         ///< sword, 2.6 s
        static constexpr uint32 kOffHander = 63799;         ///< the off-hander of the warrior's fixture
        static constexpr uint32 kRuneMs = 10000;            ///< a rune's recharge without haste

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

        // --- presences (a change of presence may empty his runic power: SetRunicPower comes after it)

        /// The presence entered alone: every presence and companion taken off by RemoveAurasDueToSpell, its cooldown
        /// cleared, then a triggered self-cast. 0 leaves him in none. True when it (and no other) is held afterwards.
        static bool EnterPresence(Player& p, uint32 presence)
        {
            for (uint32 held : kPresences)
            {
                p.Auras().RemoveAurasDueToSpell(held);
            }
            for (uint32 companion : kPresenceCompanions)
            {
                p.Auras().RemoveAurasDueToSpell(companion);
            }
            if (!presence)
            {
                return PresencesOf(p) == "none";
            }
            ReadyAgain(p, presence);
            p.CastSpell(&p, presence, true);
            return PresencesOf(p) == PresenceName(presence);
        }

        /// The presence cast over the one he holds, nothing taken off first: the engine's own rule decides. Its
        /// cooldown is cleared first; true when he holds it afterwards, whatever else he holds (PresencesOf tells).
        static bool SwapPresence(Player& p, uint32 presence)
        {
            ReadyAgain(p, presence);
            p.CastSpell(&p, presence, true);
            return p.Auras().HasAura(presence);
        }

        /// The presences he holds, in kPresences' order, as "blood", "blood+frost" or "none".
        static std::string PresencesOf(Unit const& unit)
        {
            std::string held;
            for (uint32 presence : kPresences)
            {
                if (unit.Auras().HasAura(presence))
                {
                    held += (held.empty() ? "" : "+") + std::string(PresenceName(presence));
                }
            }
            return held.empty() ? "none" : held;
        }

        // --- runes: slots 0-1 blood, 2-3 unholy, 4-5 frost

        struct RuneRead
        {
            uint8 type[MAX_RUNES] = {};             ///< RuneType of each slot now
            uint32 left[MAX_RUNES] = {};            ///< ms of a 10 s recharge left, 0 when ready
            uint8 ready = 0;                        ///< the mask of ready slots
        };

        static RuneRead ReadRunes(Player const& p)
        {
            RuneMgr const& runes = p.GetRuneMgr();
            RuneRead read;
            for (uint8 i = 0; i < MAX_RUNES; ++i)
            {
                read.type[i] = uint8(runes.GetCurrentRune(i));
                read.left[i] = runes.GetRuneCooldown(i);
            }
            read.ready = runes.GetRunesState();
            return read;
        }

        /// Slot `index` given the type `type` and `leftMs` of a 10 s recharge (0: ready); base type and owner
        /// untouched.
        static void SetRune(Player& p, uint8 index, RuneType type, uint32 leftMs)
        {
            RuneMgr& runes = p.GetRuneMgr();
            runes.SetCurrentRune(index, type);
            runes.SetBaseRuneCooldown(index, uint16(kRuneMs));
            runes.SetRuneCooldown(index, uint16(leftMs));
        }

        /// All six runes ready at their base types, no slot owned by an aura.
        static void ReadyRunes(Player& p)
        {
            for (uint8 i = 0; i < MAX_RUNES; ++i)
            {
                SetRune(p, i, p.GetRuneMgr().GetBaseRune(i), 0);
                p.GetRuneMgr().SetRuneConvertAura(i, NULL);
            }
        }

        /// All six runes spent `leftMs` before ready, types untouched.
        static void SpendRunes(Player& p, uint32 leftMs = kRuneMs)
        {
            for (uint8 i = 0; i < MAX_RUNES; ++i)
            {
                SetRune(p, i, p.GetRuneMgr().GetCurrentRune(i), leftMs);
            }
        }

        /// "BBUUFF" with D for a death rune and a lower-case letter for a rune that is not ready.
        static std::string RuneText(RuneRead const& read)
        {
            static char const ready[NUM_RUNE_TYPES] = { 'B', 'U', 'F', 'D' };
            static char const spent[NUM_RUNE_TYPES] = { 'b', 'u', 'f', 'd' };
            std::string text;
            for (uint8 i = 0; i < MAX_RUNES; ++i)
            {
                char const* letters = (read.ready & (1u << i)) ? ready : spent;
                text += read.type[i] < NUM_RUNE_TYPES ? letters[read.type[i]] : '?';
            }
            return text;
        }

        // --- runic power, in tenths (1000 = 100)

        /// His runic power set to `tenths`, held to his maximum, and read back.
        static uint32 SetRunicPower(Player& p, uint32 tenths)
        {
            p.SetPower(POWER_RUNIC_POWER, std::min<uint32>(tenths, p.GetMaxPower(POWER_RUNIC_POWER)));
            return RunicPower(p);
        }

        static uint32 RunicPower(Unit const& unit) { return unit.GetPower(POWER_RUNIC_POWER); }

        // --- gear and runeforges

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

        /// The swing delay of his main hand, as the set left it (Unit::GetAttackTime), noted.
        uint32 NoteDelays(Player& p, char const* set)
        {
            uint32 const delay = p.GetAttackTime(BASE_ATTACK);
            m_rec.Note(std::string("gear ") + set + ": main hand " + U(HeldIn(p, EQUIPMENT_SLOT_MAINHAND)) +
                       ", off hand " + U(HeldIn(p, EQUIPMENT_SLOT_OFFHAND)) + "; attack time main " + U(delay) + " ms");
            return delay;
        }

        /// A weapon equipped by Player::CanEquipNewItem and EquipNewItem (GiveItem). In combat an equipped weapon sets
        /// his weapon-change timer, which the stepped clock never runs out, so it is cleared before each weapon.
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

        /// A one-hander in each hand, both hands emptied first; true when both were equipped.
        bool GiveDualWield(Player& p)
        {
            EmptyHands(p);
            if (!p.CanDualWield())
            {
                p.SetCanDualWield(true);
                m_rec.Note("dual wield turned on by call (no Dual Wield spell taught)");
            }
            GiveWeapon(p, kOneHander);
            GiveWeapon(p, kOffHander);
            NoteDelays(p, "dual wield");
            return HandsHold(p, kOneHander, kOffHander);
        }

        /// The main hand's damage held to one value, as StagedPaladinScenario::HoldWeaponDamage; `hand` picks the
        /// weapon. The value held, the hand's maximum damage field.
        static uint32 HoldWeaponDamage(Player& p, WeaponAttackType hand = BASE_ATTACK)
        {
            p.SetBaseWeaponDamage(hand, MINDAMAGE, p.GetWeaponDamageRange(hand, MAXDAMAGE));
            p.UpdateDamagePhysical(hand);
            return uint32(p.GetFloatValue(hand == OFF_ATTACK ? UNIT_FIELD_MAXOFFHANDDAMAGE : UNIT_FIELD_MAXDAMAGE));
        }

        /// The runeforge `enchant` (SpellItemEnchantment id: Razorice 3370, Fallen Crusader 3368, Cinderglacier 3369,
        /// Lichbane 3366) put on the weapon of `hand` as its permanent enchantment and applied; true when the weapon
        /// holds it. Not a cast of the forge spell, which needs the forge's focus.
        static bool Runeforge(Player& p, uint32 enchant, WeaponAttackType hand = BASE_ATTACK)
        {
            uint8 const slot = hand == OFF_ATTACK ? uint8(EQUIPMENT_SLOT_OFFHAND) : uint8(EQUIPMENT_SLOT_MAINHAND);
            Item* weapon = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!weapon)
            {
                return false;
            }
            p.ApplyEnchantment(weapon, PERM_ENCHANTMENT_SLOT, false);
            weapon->SetEnchantment(PERM_ENCHANTMENT_SLOT, enchant, 0, 0, p.GetObjectGuid());
            p.ApplyEnchantment(weapon, PERM_ENCHANTMENT_SLOT, true);
            return weapon->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) == enchant;
        }

        // --- others

        /// The staged death knight: the first player the scenario spawned (Prepare spawns him before anyone else);
        /// NULL when none is.
        Player* StagedPlayer()
        {
            std::vector<OwnedPlayer> const& spawned = SpawnedPlayers();
            return spawned.empty() ? NULL : spawned.front().player;
        }

        /// A friend of `classId` and `level` (a second player of the harness with that level's stats) a few yards to
        /// his side and linked to one in-memory Group with him (no group row and no member row). NULL when he is not
        /// staged yet or the spawn failed. Taken out of the group again by GroupBreak before the run ends.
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

        /// The (talent id, rank index) pairs of the talent rank spells `rankSpells`, from Talent.dbc, in their order:
        /// the answer of a scenario's Talents(). The first is a talent of the first tier of the tree the scenario
        /// wants, so that the primary tree is that tree. A spell that is no talent's rank answers (0, 0), which the
        /// stage refuses as an unknown talent.
        static std::vector<std::pair<uint32, uint32> > DeathKnightTalents(std::vector<uint32> const& rankSpells)
        {
            std::vector<std::pair<uint32, uint32> > talents;
            for (uint32 spell : rankSpells)
            {
                TalentSpellPos const* pos = GetTalentSpellPos(spell);
                talents.push_back(std::make_pair(pos ? uint32(pos->talent_id) : 0u, pos ? uint32(pos->rank) : 0u));
            }
            return talents;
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
        /// The word PresencesOf writes for a presence.
        static char const* PresenceName(uint32 presence)
        {
            switch (presence)
            {
                case kBloodPresence:    return "blood";
                case kFrostPresence:    return "frost";
                case kUnholyPresence:   return "unholy";
                default:                return "?";
            }
        }

        std::unique_ptr<Group> m_party;                 ///< the group he and his friends are linked to; never stored
        std::vector<ObjectGuid> m_friends;              ///< the friends FriendCaster spawned, by guid
    };
}

#endif
