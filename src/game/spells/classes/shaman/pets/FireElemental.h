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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_PETS_FIREELEMENTAL_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_PETS_FIREELEMENTAL_H

#include "spells/classes/shaman/Shaman.h"
#include "ai/PetAI.h"

class Pet;
class Unit;

/**
 * @file FireElemental.h
 * @brief The Greater Fire Elemental (creature 15438, the guardian Fire Elemental Totem's summon spell 32982 makes) and
 * the AI base the shaman's guardians share: the leaves of FireElemental.cpp, which EarthElemental.cpp shares.
 *
 * A guardian (DoSummonGuardian) is made by the summon spell with nothing the creature's template holds that PetAI
 * casts (InitPetCreateSpells is never called for it), and its fields come from the creature's class level stats. The
 * AssistGuardianAI below is a PetAI that gives its guardian the numbers of its owner's snapshot once, at its first
 * update while alive (the guardian has no CanModifyStats, so a stat aura on it only stores its amount: the AI writes
 * the fields), attacks its owner's victim (else a unit that attacks him) when it has none, leaves with its owner's
 * totem (the totem of its slot is not its own totem's entry: Pet::Unsummon), and lets a derived AI act before PetAI's
 * update (Act), so that a guardian that casts holds still while it casts. FireElementalAI is registered under the name
 * creature_template 15438 holds (DB-SW1's world update).
 *
 * The numbers and the cadences are rulings, the evidence medium to medium-low (the 4.3.0 patch notes: "Fire Elemental
 * now benefits from 55% of its master's spell power, up from 50%"; a snapshot of the owner's stats at the summon; the
 * health, mana and weapon numbers of the community's 4.3.3 simulation model): the Fire Elemental takes 4,643 health
 * and 8,508 mana and 7.5 and 4.5 for each point of its owner's stamina and intellect, a weapon of 427 to 461 at 2.0 s,
 * and 55 percent of his fire spell power as its bonus damage (Pet::SetBonusDamage, which
 * UnitCombat::SpellDamageBonusDone adds to its spell power); no crit or haste of its owner's. It casts Fire Blast
 * (57984) at its victim within 20 yards every 6 s, Fire Nova (12470, a 2 s cast, 10 yards) every 30 s while an enemy is
 * within 10 yards, and Fire Shield (13376) every 3 s while it is in combat; the client's data holds no cooldown for any
 * of them.
 */

namespace Shaman
{
    /// The creatures: the Greater Fire Elemental the summon makes, and the Fire Elemental Totem it lives with.
    uint32 const FIRE_ELEMENTAL_ENTRY = 15438;
    uint32 const FIRE_ELEMENTAL_TOTEM_ENTRY = 15439;

    /// The Fire Elemental's spells: Fire Blast (20 yards, instant, coefficient 0.429), Fire Nova (a 2 s cast around it,
    /// 10 yards) and Fire Shield (instant, around it, 5 yards, coefficient 0.032).
    uint32 const FIRE_ELEMENTAL_BLAST = 57984;
    uint32 const FIRE_ELEMENTAL_NOVA = 12470;
    uint32 const FIRE_ELEMENTAL_SHIELD = 13376;

    /// The ranges of those spells in yards: Fire Blast's range index (20 yards), Fire Nova's radius index (10 yards).
    float const FIRE_ELEMENTAL_BLAST_RANGE = 20.0f;
    float const FIRE_ELEMENTAL_NOVA_RADIUS = 10.0f;

    /// The milliseconds between two casts of each spell (the ruling; the data holds no cooldown): Fire Blast every 6 s,
    /// Fire Nova every 30 s, Fire Shield every 3 s.
    uint32 const FIRE_ELEMENTAL_BLAST_MS = 6000;
    uint32 const FIRE_ELEMENTAL_NOVA_MS = 30000;
    uint32 const FIRE_ELEMENTAL_SHIELD_MS = 3000;

    /// The milliseconds between two looks of the Fire Elemental at the units around it for Fire Nova (a grid visit).
    uint32 const ELEMENTAL_LOOK_MS = 500;

    /// The Fire Elemental's numbers (the 4.3.3 simulation model's, "approximated from level 83/85 in-game"): its health
    /// is 4,643 and 7.5 for each point of its owner's stamina, its mana 8,508 and 4.5 for each point of his intellect,
    /// its weapon 427 to 461 at 2.0 s.
    uint32 const FIRE_HEALTH_BASE = 4643;
    float const FIRE_HEALTH_PER_STAMINA = 7.5f;
    uint32 const FIRE_MANA_BASE = 8508;
    float const FIRE_MANA_PER_INTELLECT = 4.5f;
    float const FIRE_WEAPON_MIN = 427.0f;
    float const FIRE_WEAPON_MAX = 461.0f;
    uint32 const ELEMENTAL_SWING_MS = 2000;

    /// The share of its owner's fire spell power the Fire Elemental takes as its bonus damage, in percent (patch 4.3.0;
    /// 50 before it).
    int32 const FIRE_SPELL_POWER_PERCENT = 55;

    /// The name FireElementalAI is registered under: creature_template 15438's AIName.
    char const* const FIRE_ELEMENTAL_AI = "FireElementalAI";

    /// The fields a guardian takes of its owner's snapshot (a Pet whose stats nothing modifies is given them directly).
    struct GuardianNumbers
    {
        uint32 health;                                      ///< its maximum health, and its health
        uint32 mana;                                        ///< its maximum mana, and its mana; 0 keeps the mana it was made with
        float weaponMin;                                    ///< the weapon's damage, before the attack power's share of the swing
        float weaponMax;
        uint32 swingMs;                                     ///< the main-hand swing time
        int32 bonusDamage;                                  ///< Pet::SetBonusDamage: the spell power its spells take
        int32 attackPower;                                  ///< UNIT_FIELD_ATTACK_POWER; 0 for a guardian that has none
    };

    /// Registers the Fire Elemental's AI under FIRE_ELEMENTAL_AI in the creature AI registry (once; a second call adds
    /// nothing); answers 0, it registers no handler row.
    uint32 RegisterFireElemental(SpellHandlerRegistry& registry);

    /// What a guardian AI of this file answers to the selector for a creature: PERMIT_BASE_SPECIAL when the creature is a
    /// Pet (`isPet`) of the guardian's entry (`entry` is `guardianEntry`), else PERMIT_BASE_NO. PetAI's constructor needs
    /// a Pet; a wild summon of the entry gets the selector's "does not fit" line and its factory AI.
    int AssistGuardianPermit(bool isPet, uint32 entry, uint32 guardianEntry);

    /// The Fire Elemental's numbers for an owner with `ownerStamina`, `ownerIntellect` and `ownerFireSpellPower` (each as
    /// he has them at the summon; a negative one counts as 0): health 4,643 + 7.5 x stamina, mana 8,508 + 4.5 x
    /// intellect (each truncated), weapon 427 to 461 at 2.0 s, bonus damage 55 percent of his fire spell power
    /// (truncated), no attack power.
    GuardianNumbers FireElementalNumbers(int32 ownerStamina, int32 ownerIntellect, int32 ownerFireSpellPower);

    /// The damage of a main-hand swing at the weapon's `weapon` with `attackPower` and the swing time `swingMs`: the
    /// weapon and a fourteenth of the attack power for each second of the swing (Pet::UpdateDamagePhysical's rule, with
    /// no damage modifier of the guardian's own).
    float SwingDamage(float weapon, int32 attackPower, uint32 swingMs);

    /// Whether a guardian that lives with a totem stays: the totem in its owner's slot (`slotTotemEntry`, 0 for none) is
    /// its own totem's entry (`ownTotemEntry`). It leaves at its first update that this answers false: the totem is
    /// gone, replaced by another of the slot, or never stood; AssistGuardianAI also leaves when the totem of its first
    /// update was replaced by another of the same entry.
    bool ElementalStays(uint32 slotTotemEntry, uint32 ownTotemEntry);

    /// Whether a guardian takes the unit its owner fights: it has no victim of its own (`hasVictim` false) and its owner
    /// attacks a unit that can be attacked, or failing that is attacked by one (`ownerHasTarget`; Unit::getAttackerForHelper),
    /// and the bar of a guardian he commands does not hold it off (`heldByBar`: Passive, Stay, or a Follow not yet ended at
    /// his side).
    bool AssistTakesOwnersVictim(bool hasVictim, bool ownerHasTarget, bool heldByBar = false);

    /// The milliseconds between two casts of a spell of a guardian: the time left to the next, counted down by the
    /// guardian's updates; ready from the start, restarted by a cast.
    class Cadence
    {
        public:
            explicit Cadence(uint32 periodMs) : m_periodMs(periodMs), m_leftMs(0) {}

            /// `diff` milliseconds have passed.
            void Tick(uint32 diff) { m_leftMs = m_leftMs > diff ? m_leftMs - diff : 0; }

            /// Whether the spell may be cast now.
            bool Ready() const { return m_leftMs == 0; }

            /// The spell was cast: the next is a period on.
            void Restart() { m_leftMs = m_periodMs; }

            uint32 PeriodMs() const { return m_periodMs; }
            uint32 LeftMs() const { return m_leftMs; }

        private:
            uint32 m_periodMs;                              ///< the milliseconds between two casts
            uint32 m_leftMs;                                ///< the milliseconds to the next; 0 when it is due
    };

    /// Whether the Fire Elemental starts Fire Blast now: it is casting nothing (`casting` false), has a victim in range
    /// and sight (`victimInRange`), and the spell is due (`ready`).
    bool CastsFireBlast(bool casting, bool victimInRange, bool ready);

    /// Whether it starts Fire Nova now: it is casting nothing, an enemy stands within 10 yards (`enemyInRange`), and the
    /// spell is due.
    bool CastsFireNova(bool casting, bool enemyInRange, bool ready);

    /// Whether it starts Fire Shield now: it is casting nothing, is in combat (`inCombat`), and the spell is due.
    bool CastsFireShield(bool casting, bool inCombat, bool ready);

    /// A PetAI for a guardian of a shaman: see the file comment. The AI acts for a guardian whose owner is a shaman
    /// player; a guardian whose owner is anything else is plain PetAI. A derived AI gives the numbers (TakeSnapshot), the
    /// totem it lives with (LivesWithTotem) and what it casts (Act).
    class AssistGuardianAI : public PetAI
    {
        public:
            explicit AssistGuardianAI(Creature* guardian) : PetAI(guardian), m_started(false) {}

            void UpdateAI(uint32 const diff) override;

        protected:
            /// At the guardian's first update while alive: takes the numbers of `owner`'s snapshot (a shaman player in the
            /// world), writing the guardian's fields. Nothing by default.
            virtual void TakeSnapshot(Unit& /*owner*/, Pet& /*guardian*/) {}

            /// The slot of the owner's totem (TOTEM_SLOT_FIRE .. TOTEM_SLOT_AIR) and the entry of the totem the guardian
            /// lives with: it leaves when the owner's totem of that slot is not of that entry. false (the default) for a
            /// guardian that lives with no totem.
            virtual bool LivesWithTotem(uint32& /*slot*/, uint32& /*entry*/) const { return false; }

            /// What the guardian does with its attack before PetAI's update, so that a guardian that casts holds still
            /// between casts and PetAI's chase of a unit out of melee reach does not start in them. `victim` is the unit it
            /// attacks, NULL for none; `diff` the milliseconds since the last update. Nothing by default.
            virtual void Act(Unit* /*victim*/, uint32 /*diff*/) {}

            /// Writes `numbers` into `guardian`: health and mana full, the weapon, the swing time, the bonus damage and the
            /// attack power.
            static void Apply(Pet& guardian, GuardianNumbers const& numbers);

        private:
            /// The guardian as a Pet: the map's own, found by its guid; NULL when the map does not hold it.
            Pet* Guardian() const;

            /// Takes the unit `owner` attacks, else one that attacks him, when AssistTakesOwnersVictim says so.
            void TakeOwnersVictim(Unit& owner);

            bool m_started;                                 ///< the first update while alive has run
            ObjectGuid m_totem;                             ///< the totem of its slot at its first update
    };
}

#endif
