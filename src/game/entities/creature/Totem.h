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

#ifndef MANGOSSERVER_TOTEM_H
#define MANGOSSERVER_TOTEM_H

#include "Creature.h"

enum TotemType
{
    TOTEM_PASSIVE    = 0,
    TOTEM_ACTIVE     = 1,
    TOTEM_STATUE     = 2
};

class Totem : public Creature
{
    public:
        explicit Totem();
        virtual ~Totem() {};
        bool Create(uint32 guidlow, CreatureCreatePos& cPos, CreatureInfo const* cinfo, Unit* owner);
        void Update(uint32 update_diff, uint32 time) override;
        void Summon(Unit* owner);
        void UnSummon();
        uint32 GetSpell() const { return m_spells[0]; }
        /// The template's second spell (creature_template_spells, spell 2); 0 when it has none.
        uint32 GetSecondSpell() const { return m_spells[1]; }
        /// Whether a totem casts its second spell at itself when it is summoned: the template has one and its owner is
        /// a player. A totem of any other owner keeps its second spell as data: the six NPC totems that carry one hold
        /// a difficulty copy or a script's spell there.
        static bool CastsSecondSpell(uint32 secondSpell, bool ownerIsPlayer) { return secondSpell != 0 && ownerIsPlayer; }
        uint32 GetTotemDuration() const { return m_duration; }
        /// The mana the cast that summoned this totem took: Spell::m_powerCost as the cast reckoned it, its modifiers
        /// (Totemic Focus) applied; 0 for a totem a script summoned, and for one a triggered cast summoned, except those Call of the Elements puts
        /// down, which carry the cost it took. Totemic
        /// Recall gives back a share of it.
        uint32 SummonCost() const { return m_summonCost; }
        void SetSummonCost(uint32 cost) { m_summonCost = cost; }
        /// The mana Totemic Recall gives back for totems whose summons cost `summonCost` in all: `sharePercent` percent of
        /// it, the division rounded to the nearest point (half up: 163.75 gives 164, as the retail log's Mana Spring does);
        /// 0 for a share of 0 or less.
        static uint32 RecallRefund(uint32 summonCost, int32 sharePercent)
        {
            return sharePercent > 0 ? uint32((uint64(summonCost) * uint64(sharePercent) + 50) / 100) : 0;
        }
        /// Whether Call of the Elements pays for a totem of mana cost `cost` out of the `mana` the caster holds: he holds at
        /// least the cost. A totem that costs nothing is always paid for.
        static bool CallOfTheElementsCharge(uint32 mana, uint32 cost) { return mana >= cost; }
        Unit* GetOwner();
        TotemType GetTotemType() const { return m_type; }
        bool CreditsHealToOwner() const override { return GetTotemType() != TOTEM_STATUE; }
        void SetTypeBySummonSpell(SpellEntry const* spellProto);
        void SetDuration(uint32 dur) { m_duration = dur; }
        void SetOwner(Unit* owner);

        bool UpdateStats(Stats /*stat*/) override { return true; }
        bool UpdateAllStats() override { return true; }
        void UpdateResistances(uint32 /*school*/) override {}
        void UpdateArmor() override {}
        void UpdateMaxHealth() override {}
        void UpdateMaxPower(Powers /*power*/) override {}
        void UpdateAttackPowerAndDamage(bool /*ranged*/) override {}
        void UpdateDamagePhysical(WeaponAttackType /*attType*/) override {}

        bool IsImmuneToSpellEffect(SpellEntry const* spellInfo, SpellEffectIndex index, bool castOnSelf) const override;

    protected:
        TotemType m_type;
        uint32 m_duration;
        uint32 m_summonCost;                                ///< the mana the summoning cast took (SummonCost)
};
#endif
