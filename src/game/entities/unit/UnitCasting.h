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

#ifndef MANGOSSERVER_ENTITIES_UNIT_UNITCASTING_H
#define MANGOSSERVER_ENTITIES_UNIT_UNITCASTING_H

#include "Platform/Define.h"
#include "Utilities/ObjectGuid.h"
#include "data/dbc/DBCEnums.h"
#include "entities/unit/UnitDefines.h"

#include <list>
#include <map>
#include <memory>

class DynamicObject;
class GameObject;
class Spell;
class SpellCooldownMgr;
class Unit;
struct SpellEntry;

class UnitCasting
{
    public:
        explicit UnitCasting(Unit& owner);
        ~UnitCasting();

        /**
         * The first step of the owner's spell update: carries on the auto-repeat spell and lets go of the
         * slots whose spell has finished.
         */
        void UpdateCurrentSpells();
        /**
         * The last step of the owner's spell update: deletes the game objects the unit owns that no longer
         * stand in the world.
         */
        void UpdateSpellObjects();
        /**
         * Lets every current spell be deleted: the owner's destructor calls it first, before the spells
         * still queued are cancelled.
         */
        void ReleaseCurrentSpells();
        /**
         * @return True when the unit owns no game object and no dynamic object; the owner's destructor
         *         asserts it, as RemoveFromWorld has removed them by then
         */
        bool ObjectsEmpty() const { return m_gameObj.empty() && m_dynObjGUIDs.empty(); }

        /**
         * Stop all spells from casting except the one give by except_spellid
         * @param except_spellid This spell id will not be stopped from casting, defaults to 0
         * \see UnitCasting::InterruptSpell
         */
        void CastStop(uint32 except_spellid = 0);

        // `triggeredChannel`: a channel a spell triggered, put into the empty channel slot, breaking nothing
        void SetCurrentCastedSpell(Spell* pSpell, bool triggeredChannel = false);

        /**
         * The manager of the spell cooldowns a player keeps; a unit that is not a player keeps it empty.
         */
        SpellCooldownMgr& GetSpellCooldownMgr() { return *m_spellCooldownMgr; }
        SpellCooldownMgr const& GetSpellCooldownMgr() const { return *m_spellCooldownMgr; }

        /**
         * Starts a spell's cooldown and its category's; a cast, an aura and AddGameObject (for an
         * object whose spell stays disabled while the object stands) call it.
         * A player stores both cooldowns in its manager; a unit that is not a player does nothing.
         */
        void AddSpellAndCategoryCooldowns(SpellEntry const* spellInfo, uint32 itemId, Spell* spell = NULL,
                                          bool infinityCooldown = false);
        /**
         * Starts a spell's cooldown and its category's and reports the cooldown event; an aura and
         * RemoveGameObject (when an object whose spell stayed disabled goes) call it.
         * A player stores both cooldowns and reports the event to the callback its session installed,
         * and the session sends it; a unit that is not a player does nothing.
         */
        void SendCooldownEvent(SpellEntry const* spellInfo, uint32 itemId = 0, Spell* spell = NULL);
        /**
         * Ends a spell's cooldown; procs, spell handlers and a GM command end one.
         * A player removes it from its manager and, with update, tells its client; a unit that is not
         * a player does nothing.
         */
        void RemoveSpellCooldown(uint32 spell_id, bool update = false);
        /**
         * Ends the cooldown of every spell of a category; the Glyph of Ice Block, Sword and Board
         * and Freezing Fog procs end one.
         * A player removes them from its manager and, with update, tells its client; a unit that is
         * not a player does nothing.
         */
        void RemoveSpellCategoryCooldown(uint32 cat, bool update = false);
        /**
         * Starts the cooldown of the potion used in combat; ClearInCombat and a potion's cast call it.
         * A player, out of combat, sends the cooldown event of the last potion it used and forgets the
         * potion; a unit that is not a player does nothing.
         */
        void UpdatePotionCooldown(Spell* spell = NULL);
        /**
         * Remembers the last health or mana potion the player used in combat; a potion's cast sets it.
         */
        void SetLastPotionId(uint32 item_id) { m_lastPotionId = item_id; }
        /**
         * @return The last health or mana potion the player used in combat, 0 for none
         */
        uint32 GetLastPotionId() const { return m_lastPotionId; }

        void InterruptSpell(CurrentSpellTypes spellType, bool withDelayed = true,
                            bool sendAutoRepeatCancelToClient = true);
        void FinishSpell(CurrentSpellTypes spellType, bool ok = true);

        // set withDelayed to true to account delayed spells as casted
        // delayed+channeled spells are always accounted as casted
        // we can skip channeled or delayed checks using flags
        bool IsNonMeleeSpellCasted(bool withDelayed, bool skipChanneled = false, bool skipAutorepeat = false) const;

        // set withDelayed to true to interrupt delayed spells too
        // delayed+channeled spells are always interrupted
        void InterruptNonMeleeSpells(bool withDelayed, uint32 spellid = 0);

        Spell* GetCurrentSpell(CurrentSpellTypes spellType) const { return m_currentSpells[spellType]; }
        Spell* GetCurrentSpell(uint32 spellType) const { return m_currentSpells[spellType]; }
        Spell* FindCurrentSpellBySpellId(uint32 spell_id) const;

        bool CheckAndIncreaseCastCounter();
        void DecreaseCastCounter() { if (m_castCounter) --m_castCounter; }

        /**
         * The game object the unit summoned into one of its object slots.
         * @param slot the slot, below MAX_OBJECT_SLOT
         * @return The object's guid, empty when the slot is free
         */
        ObjectGuid GetObjectSlotGuid(uint8 slot) const { return m_ObjectSlotGuid[slot]; }
        /**
         * Fills an object slot; an empty guid frees it.
         * @param slot the slot, below MAX_OBJECT_SLOT
         */
        void SetObjectSlotGuid(uint8 slot, ObjectGuid guid) { m_ObjectSlotGuid[slot] = guid; }

        /// The priest's standing Lightwell, so that a new one takes it away; empty before his first.
        ObjectGuid GetLightwellGuid() const { return m_lightwellGuid; }
        void SetLightwellGuid(ObjectGuid guid) { m_lightwellGuid = guid; }

        /// The newest of the unit's grounds of `spellId` and `effIndex`; NULL when it has none. With `holder`, the first
        /// that reaches it, NULL when none does, and each one that does not reach it forgets it, so that it can apply
        /// the aura again when the holder comes back.
        DynamicObject* GetDynObject(uint32 spellId, SpellEffectIndex effIndex, Unit* holder = NULL);
        /// The first of the unit's grounds of `spellId`; NULL when it has none. With `forgotten`, every one of them
        /// forgets that unit, so that any of them can apply its aura to it again.
        DynamicObject* GetDynObject(uint32 spellId, Unit* forgotten = NULL);
        void AddDynObject(DynamicObject* dynObj);
        void RemoveDynObject(uint32 spellid);
        void RemoveDynObjectWithGUID(ObjectGuid guid) { m_dynObjGUIDs.remove(guid); }
        void RemoveAllDynObjects();

        GameObject* GetGameObject(uint32 spellId) const;
        void AddGameObject(GameObject* gameObj);
        void AddWildGameObject(GameObject* gameObj);
        void RemoveGameObject(GameObject* gameObj, bool del);
        void RemoveGameObject(uint32 spellid, bool del);
        void RemoveAllGameObjects();

        Unit* SelectMagnetTarget(Unit* victim, Spell* spell = NULL, SpellEffectIndex eff = EFFECT_INDEX_0);

    private:
        void _UpdateAutoRepeatSpell();

        Unit& m_owner;

        std::unique_ptr<SpellCooldownMgr> m_spellCooldownMgr;

        ObjectGuid m_ObjectSlotGuid[MAX_OBJECT_SLOT];
        ObjectGuid m_lightwellGuid;

        GuidList m_dynObjGUIDs;

        typedef std::list<GameObject*> GameObjectList;
        GameObjectList m_gameObj;
        typedef std::map<uint32, ObjectGuid> WildGameObjectMap;
        WildGameObjectMap m_wildGameObjs;

        // The last health or mana potion the player used in combat, which blocks the next until
        // combat ends; 0 for none
        uint32 m_lastPotionId;

        Spell* m_currentSpells[CURRENT_MAX_SPELL];
        // count casts chain of triggered spells for prevent infinity cast crashes
        uint32 m_castCounter;
};

#endif
