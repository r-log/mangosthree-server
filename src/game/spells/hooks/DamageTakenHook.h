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

#ifndef MANGOSSERVER_SPELLS_HOOKS_DAMAGETAKENHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_DAMAGETAKENHOOK_H

#include "SeamOwner.h"
#include "AuraHandle.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"

#include <vector>

struct SpellEntry;
class Unit;
class Aura;

class SpellHandlerRegistry;

/**
 * @file DamageTakenHook.h
 * @brief The DamageTaken hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// DamageTaken's context: a hit on the victim that left damage or an absorbed part, after armor and block, for one
/// holder of the spell the row is keyed by. Value: void.
struct DamageTakenContext
{
    DamageTakenContext(Unit& hitUnit, Unit& attackerUnit, SpellEntry const& heldSpell, AuraHandle const& holder,
                       uint32 damageTaken, uint32 absorbedPart)
        : victim(hitUnit), attacker(attackerUnit), spell(heldSpell), aura(holder), damage(damageTaken),
          absorbed(absorbedPart)
    {
        AssertSpellSeamOwner(victim);
    }

    /// `from` casts `spellId` at `to`, triggered, with no trigger spell and no triggering aura...
    void CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    uint32 HealthBeforeHit() const;                 // his health, less the hit that started the proc dealing this one

    Unit& victim;                                   ///< the unit hit, which holds the aura
    Unit& attacker;                                 ///< the unit that hit him
    SpellEntry const& spell;                        ///< the spell of the aura the row is keyed by
    AuraHandle aura;                                ///< the victim's holder of that spell
    uint32 damage;                                  ///< what the hit leaves for the victim's health
    uint32 absorbed;                                ///< what the victim's absorbs took of it
};

/// `UnitCombat::DealDamageMods`, at its end, for a hit that left damage or an absorbed part: once for each holder of a
/// spell with a row that the victim holds. The outcome is not read: Return() is the same as Continue().
struct DamageTakenHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_DAMAGE_TAKEN;
    typedef void Value;
    typedef DamageTakenContext Context;
};

namespace Spells
{
    class PendingHit                                // a reckoned hit held, not yet off the health, while its procs deal damage
    {
        public:
            PendingHit(Unit const& victim, uint32 damage);
            ~PendingHit();

            static uint32 On(Unit const& victim);   // what is pending on `victim`, over every hit being held
    };

    class AfterDamageCasts      ///< around a hit: what a proc holds here is cast when it ends, if the victim lives
    {
        public:
            explicit AfterDamageCasts(Unit& victim);
            ~AfterDamageCasts();
            AfterDamageCasts(AfterDamageCasts const&) = delete;
            AfterDamageCasts& operator=(AfterDamageCasts const&) = delete;

            static bool Hold(Unit& victim, Aura& aura, uint32 spellId, int32 const* basePoints);    ///< false: cast now

        private:
            struct Cast
            {
                Aura* aura;
                uint32 spellId;
                int32 basePoints[MAX_EFFECT_INDEX];
            };

            Unit& m_victim;
            std::vector<Cast> m_casts;
            AfterDamageCasts* m_outer;
    };

    /// The spell ids that hold a DamageTaken row in `registry`, ascending.
    std::vector<uint32> DamageTakenSpells(SpellHandlerRegistry const& registry);

    /// The DamageTaken rows of `registry` for a hit on `victim` by `attacker` that left `damage` and an absorbed part
    /// `absorbed`...
    void DispatchDamageTaken(SpellHandlerRegistry const& registry, std::vector<uint32> const& spellIds, Unit& victim,
                             Unit& attacker, uint32 damage, uint32 absorbed);

    /// The game's DamageTaken rows for a hit on `victim` by `attacker` (the dispatch above over the game's registry):
    /// the spell ids that hold a row are read once, from the game's table...
    void DispatchDamageTaken(Unit& victim, Unit& attacker, uint32 damage, uint32 absorbed);
}

#endif
