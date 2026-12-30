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

#ifndef MANGOSSERVER_SPELLS_HOOKS_DUMMYEFFECTHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_DUMMYEFFECTHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"
#include "Utilities/ObjectGuid.h"

struct SpellEntry;
class Unit;

class Item;
class GameObject;
class Spell;

/**
 * @file DummyEffectHook.h
 * @brief The DummyEffect hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// DummyEffect's context. Value: void.
struct DummyEffectContext
{
    /// `cast` is the cast the effect belongs to (Spell::EffectDummy and Spell::EffectScriptEffect pass theirs); a
    /// context built outside a cast has none, and CreateItem makes nothing.
    DummyEffectContext(Unit& casterUnit, Unit* targetUnit, Item* item, GameObject* gameObject,
                       SpellEntry const& spellEntry, SpellEffectIndex effectIndex, int32& effectValue,
                       ObjectGuid originalCasterGuid, Unit* castTargetUnit, int32& scriptWord, Spell* cast = NULL)
        : caster(casterUnit), target(targetUnit), castItem(item), gameObjectTarget(gameObject), spell(spellEntry),
          effIndex(effectIndex), value(effectValue), originalCaster(originalCasterGuid), castTarget(castTargetUnit),
          word(scriptWord), m_cast(cast)
    {
        AssertSpellSeamOwner(caster);
    }

    /// The caster casts `spellId` at `to`, triggered by this spell.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    void CastTriggeredKeepingCooldowns(Unit& to, uint32 spellId);
    void CastTriggeredFromAt(Unit& from, float x, float y, float z, uint32 spellId);
    void CastTriggeredAtKeepingCooldowns(float x, float y, float z, uint32 spellId);
    /// The effect's unit target, when a player, is given the item `itemId` as the cast's own item effect gives one
    /// (Spell::DoCreateItem for this effect): the stack the effect's value makes, held to the item's stack size...
    void CreateItem(uint32 itemId);
    /// The caster casts the dispel `spellId` at `to` as CastTriggered casts it, and answers the stacks of `to`'s auras
    /// the cast took off (DispelWatch), of the dispel types its SPELL_EFFECT_DISPEL effects name in the client's
    /// data...
    uint32 CastTriggeredDispel(Unit& to, uint32 spellId);
    /// Removes every aura of `spellId` from `from`.
    void RemoveAura(Unit& from, uint32 spellId);
    /// Ends the cooldown, and tells the caster's client of it, of every spell on the cooldown map of the caster, when
    /// he is a player, for which `picks` answers true; nothing for a caster that is no player.
    void EndCooldownsWhere(bool (*picks)(SpellEntry const& spell));
    /// Whether the caster is a player who may use a recharge spell: he holds no item of the limit category
    /// `limitCategory` with its charges full (one with fewer charges, or none at all, is the recharge's to find).
    bool CasterMayRecharge(uint32 limitCategory) const;
    /// Ends the cast the effect belongs to as a successful one (Spell::finish(true)), so that no interrupt message
    /// follows when the body then casts a spell in its place (Penance's heal or hurt).
    void FinishCast();
    /// The temporary enchantment on the caster's equipped, usable weapon in `hand`: its enchantment id; 0 for none, for
    /// a caster that is no player and for a broken weapon.
    uint32 TemporaryEnchantOf(WeaponAttackType hand) const;

    /// Whether the cast the effect belongs to was triggered, so that no CastStart hook ran for it; true outside a
    /// cast.
    bool CastIsTriggered() const;

    Unit& caster;                                   ///< the caster
    Unit* target;                                   ///< the effect's unit target; NULL when it has none
    Item* castItem;                                 ///< the item the spell is cast from; NULL when none
    GameObject* gameObjectTarget;                   ///< the effect's game object target; NULL when it has none
    SpellEntry const& spell;                        ///< the spell cast
    SpellEffectIndex effIndex;                      ///< the effect handled
    int32& value;                                   ///< the effect's value for this target, which a body may change
    ObjectGuid originalCaster;                      ///< the spell's original caster
    Unit* castTarget;                               ///< the cast's explicit unit target; NULL when it has none
    int32& word;                                    ///< the cast's script word: zero when the cast starts

private:
    Spell* m_cast;                                  ///< the cast the effect belongs to; NULL outside a cast
};

/// `Spell::EffectDummy` and `Spell::EffectScriptEffect`, before their family switches. Return() ends the effect.
struct DummyEffectHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_DUMMY_EFFECT;
    typedef void Value;
    typedef DummyEffectContext Context;
};

#endif
