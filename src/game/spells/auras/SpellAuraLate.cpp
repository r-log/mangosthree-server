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

/**
 * @file SpellAuras.cpp
 * @brief Spell aura implementation
 *
 * This file implements the SpellAura class which handles spell auras:
 * - Aura application and removal
 * - Aura effect processing (stat modifiers, DoTs, HoTs, etc.)
 * - Aura stacking rules
 * - Aura dispelling mechanics
 * - Aura periodic effects
 * - Aura duration management
 * - Aura visual effects
 *
 * Auras are persistent effects applied by spells that modify
 * unit stats, deal damage over time, or provide other benefits.
 *
 * @see SpellAura for the aura class
 * @see Spell for spell casting
 */

#include "Platform/Define.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"
#include "Utilities/Singleton.h"
#include "Utilities/Util.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/records/Language.h"
#include "maps/Map.h"

#define NULL_AURA_SLOT 0xFF

void Aura::HandleAuraModAllCritChance(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    Unit* target = GetTarget();

    Player* targetPlayer = target->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    targetPlayer->HandleBaseModValue(CRIT_PERCENTAGE,         FLAT_MOD, float(m_modifier.m_amount), apply);
    targetPlayer->HandleBaseModValue(OFFHAND_CRIT_PERCENTAGE, FLAT_MOD, float(m_modifier.m_amount), apply);
    targetPlayer->HandleBaseModValue(RANGED_CRIT_PERCENTAGE,  FLAT_MOD, float(m_modifier.m_amount), apply);

    // included in Player::UpdateSpellCritChance calculation
    targetPlayer->UpdateAllSpellCritChances();
}

void Aura::HandleAuraStopNaturalManaRegen(bool apply, bool Real)
{
    if (!Real)
    {
        return;
    }

    GetTarget()->ApplyModFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_REGENERATE_POWER, !apply);
}

void Aura::HandleAuraSetVehicleId(bool apply, bool Real)
{
    if (!Real)
    {
        return;
    }

    GetTarget()->SetVehicleId(apply ? GetMiscValue() : 0, 0);
}

void Aura::HandleAuraMastery(bool /*apply*/, bool /*Real*/)
{
    Unit* target = GetTarget();
    Player* targetPlayer = target->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    targetPlayer->UpdateMasteryAuras();
}

void Aura::HandleAuraModBlockCritChance(bool apply, bool /*Real*/)
{
    if (Player* targetPlayer = GetTarget()->ToPlayer())
    {
        targetPlayer->ApplyModUInt32Value(PLAYER_SHIELD_BLOCK_CRIT_PERCENTAGE, m_modifier.m_amount, apply);
    }
}

void Aura::HandlePreventResurrection(bool apply, bool Real)
{
    if (!Real)
    {
        return;
    }

    Unit* target = GetTarget();
    if (!target || target->GetTypeId() != TYPEID_PLAYER)
    {
        return;
    }

    if (apply)
    {
        target->RemoveByteFlag(PLAYER_FIELD_BYTES, 0, PLAYER_FIELD_BYTE_RELEASE_TIMER);
    }
    else if (!target->GetMap()->Instanceable())
    {
        target->SetByteFlag(PLAYER_FIELD_BYTES, 0, PLAYER_FIELD_BYTE_RELEASE_TIMER);
    }
}

void Aura::HandleFactionOverride(bool apply, bool Real)
{
    if (!Real)
    {
        return;
    }

    Unit* target = GetTarget();
    if (!target || !sFactionTemplateStore.LookupEntry(GetMiscValue()))
    {
        return;
    }

    if (apply)
    {
        target->setFaction(GetMiscValue());
    }
    else
    {
        target->RestoreOriginalFaction();
    }
}


void Aura::HandleTriggerLinkedAura(bool apply, bool Real)
{
    if (!Real)
    {
        return;
    }

    uint32 linkedSpell = m_spellEffect->EffectTriggerSpell;
    SpellEntry const* spellInfo = sSpellStore.LookupEntry(linkedSpell);
    if (!spellInfo)
    {
        sLog.outError("Aura::HandleTriggerLinkedAura for spell %u effect %u triggering unknown spell id %u", GetSpellProto()->ID, m_effIndex, linkedSpell);
        return;
    }

    Unit* target = GetTarget();

    if (apply)
    {
        // ToDo: handle various cases where base points need to be applied!
        target->CastSpell(target, spellInfo, true, NULL, this);
    }
    else
    {
        target->Auras().RemoveAurasByCasterSpell(linkedSpell, GetCasterGuid());
    }
}
