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

#ifndef MANGOSSERVER_SPELLS_HOOKS_ONPROCHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_ONPROCHOOK_H

#include "SeamOwner.h"
#include "AuraHandle.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"
#include "Utilities/ObjectGuid.h"
#include <functional>

struct SpellEntry;
class Unit;

class Aura;
class Item;
class SpellCooldownMgr;
struct CooldownModifiedFact;

typedef std::function<void(CooldownModifiedFact const& fact)> CooldownModifiedSink; ///< as in SpellCooldownMgr.h

/**
 * @file OnProcHook.h
 * @brief The OnProc hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// OnProc's context. Value: SpellAuraProcResult.
struct OnProcContext
{
    OnProcContext(Unit& ownerUnit, Unit* victimUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                  AuraHandle const& holder, SpellEntry const* triggeringSpell, uint32 flags, uint32 extraFlags,
                  uint32 eventDamage, int32 auraAmount, ObjectGuid const& itemGuid, uint32 procCooldown,
                  Aura* triggeringAura, SpellCooldownMgr& ownerCooldowns,
                  CooldownModifiedSink const* ownerCutSink = NULL, uint32 eventAbsorbed = 0,
                  uint32 eventHealBeforeTaken = 0)
        : caster(ownerUnit), victim(victimUnit), spell(spellEntry), effIndex(effectIndex), aura(holder),
          procSpell(triggeringSpell), procFlag(flags), procEx(extraFlags), damage(eventDamage),
          absorbed(eventAbsorbed), healBeforeTaken(eventHealBeforeTaken), triggerAmount(auraAmount),
          cooldown(procCooldown), m_castItemGuid(itemGuid),
          m_triggeredByAura(triggeringAura), m_cooldowns(ownerCooldowns), m_cutSink(ownerCutSink)
    {
        AssertSpellSeamOwner(caster);
    }

    /// The item the aura was cast from, looked up in the caster's items when asked; NULL when none.
    Item* CastItem() const;
    /// The caster casts `spellId` at `to`, triggered by this aura effect, from the aura's item, as
    /// `UnitAuras::HandleDummyAuraProc` ends...
    bool CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered by this aura effect, as `from->CastSpell(to, spellId, true, NULL,
    /// aura)` casts: with no item, no cooldown bookkeeping and no check of `to` (the caller's own).
    void CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    void CastTriggeredFor(Unit& from, Unit& to, Unit& giver, uint32 spellId, int32 const* basePoints);
    void CastAfterFinish(Unit& to, uint32 spellId); ///< triggered, once the running cast has spent its points; else now
    bool CastTriggeredAfterHit(uint32 spellId, int32 const* basePoints);    ///< at the holder, once its hit is dealt
    Unit* ComboTarget() const;          ///< the unit the caster's combo points stand on; NULL for none and no player
    bool WaitsForFinish(uint32 spellId) const; ///< whether the running cast already holds `spellId` for its finish
    bool KeepComboPoints(uint32 finisher); ///< the running `finisher` spends no points; false when another runs
    /// Whether the cooldown store of the unit that holds the aura holds `spellId` on cooldown now: a player's spell and
    /// category cooldowns; a unit that is not a player keeps none there.
    bool OnCooldown(uint32 spellId) const;
    /// Takes `ms` milliseconds off the cooldown of `spellId` that runs in the store of the unit that holds the aura
    /// and tells its client the cut. True when it cut; false when no such cooldown runs.
    bool ShortenCooldown(uint32 spellId, uint32 ms);
    /// The aura's holder moves to `to`: `to` takes a holder of the aura's spell for `auraCaster`, with this holder's
    /// auras at their base points, its script words and `charges` charges...
    bool MoveAuraTo(Unit& to, Unit& auraCaster, uint32 charges);
    /// The unit the unit that holds the aura has its single-target aura `spellId` on: the entry of its tracked
    /// single-target list (UnitAuras::GetTrackedAuraTargets) whose spell is `spellId`...
    Unit* TrackedSingleTarget(uint32 spellId) const;
    /// A unit at random of the group of the unit that holds the aura, or of its owner's when it is a pet: of the
    /// members and their pets, one that may take a jumping aura from it (GroupUnitMayTake) within `radius` yards of
    /// it...
    Unit* RandomGroupUnitNear(float radius) const;
    /// Whether a unit may take a jumping aura from its holder: it is not the holder (`self`), it is alive, within reach
    /// of the holder (`inReach`), not invisible, and not hostile to the holder.
    static bool GroupUnitMayTake(bool self, bool alive, bool inReach, bool invisible, bool hostile);

    Unit& caster;                                   ///< the unit that holds the aura
    Unit* victim;                                   ///< the other unit of the event; NULL when there is none
    SpellEntry const& spell;                        ///< the aura's spell
    SpellEffectIndex effIndex;                      ///< the aura's effect that procs
    AuraHandle aura;                                ///< the aura's holder
    SpellEntry const* procSpell;                    ///< the spell of the event; NULL for a melee event
    float takenInHit = 0.0f;                        ///< the damage-taken multiplier a spell's direct damage took; else 0
    uint32 procFlag;                                ///< the event's PROC_FLAG_* mask
    uint32 procEx;                                  ///< the event's PROC_EX_* mask
    uint32 damage;                                  ///< the event's damage or heal
    uint32 absorbed;                                ///< the part of the event's hit the victim's absorbs took
    uint32 healBeforeTaken;                         ///< a direct heal's points after crit, before the healed unit's taken modifiers; 0 for any other event
    int32 triggerAmount;                            ///< the amount of the aura at `effIndex`
    uint32 cooldown;                                ///< the proc's cooldown in milliseconds; 0 when it has none

    private:
        ObjectGuid m_castItemGuid;                  ///< the guid of the item the aura was cast from
        Aura* m_triggeredByAura;                    ///< the aura at `effIndex`, the trigger of CastTriggered
        SpellCooldownMgr& m_cooldowns;              ///< the caster's spell cooldowns
        CooldownModifiedSink const* m_cutSink;      ///< where the caster's cut cooldowns go: his client's callback
};

/// `UnitAuras::ProcDamageAndSpellFor`, before the aura type's proc handler. Return(result) replaces the handler.
struct OnProcHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_ON_PROC;
    typedef SpellAuraProcResult Value;
    typedef OnProcContext Context;
};

#endif
