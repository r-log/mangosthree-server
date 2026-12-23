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

#ifndef MANGOSSERVER_SPELLS_HANDLERS_SPELLHANDLERSITE_H
#define MANGOSSERVER_SPELLS_HANDLERS_SPELLHANDLERSITE_H

/**
 * @file SpellHandlerSite.h
 * @brief The sites the spell handler registry knows (see SpellHandlerRegistry.h).
 *
 * Only the files that register or dispatch at a site include this header; SpellHandlerRegistry.h does not,
 * because the registry reads a site's key as a plain uint32.
 */

/**
 * The sites the game registers. One value per site, never reused. To retire a site, remove its value here and
 * add its number to design/spell-handler-sites.md, which lists every retired number; check that list before
 * giving a new site a number.
 */
enum SpellHandlerSite
{
    /// `Aura::HandleAuraDummy`, AT APPLY & REMOVE, SPELLFAMILY_DRUID's `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_DUMMY_DRUID = 3,
    /// `Aura::HandleAuraDummy`, AT REMOVE: the family-independent `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_DUMMY_REMOVE = 5,
    /// `Aura::HandleAuraDummy`, AT REMOVE, the hunter quest-tame block: its `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_DUMMY_QUEST_TAME = 6,
    /// `Aura::HandleAuraDummy`, AT APPLY & REMOVE, SPELLFAMILY_GENERIC's `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_DUMMY_APPLY_REMOVE_GENERIC = 7,
    /// `Aura::HandleAuraTransform`, AT APPLY with no creature entry: its `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_TRANSFORM = 8,
    /// `Aura::HandleModThreat`, at a real apply or remove on a living target: its `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_THREAT = 9,
    /// `Spell::EffectTransmitted`, before the game object entry is looked up: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_TRANSMITTED = 10,
    /// `Aura::HandleAuraProcTriggerSpell`, at a real apply or remove: its `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_PROC_TRIGGER = 11,
    /// `Aura::HandlePeriodicTriggerSpell`, at remove: its `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_PERIODIC_TRIGGER = 12,
    /// `Aura::HandlePeriodicEnergize`, at an apply that is not a load: its `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_PERIODIC_ENERGIZE = 13,
    /// `Aura::HandleAuraPeriodicDummy`, SPELLFAMILY_ROGUE's `switch(GetSpellProto()->ID)`.
    SPELL_HANDLER_SITE_AURA_PERIODIC_DUMMY_ROGUE = 14,
    /// `Aura::HandleAuraModIncreaseHealth`: its `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_INCREASE_HEALTH = 15,
    /// `Spell::EffectEnergize`, before the amount is shrunk by level: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_ENERGIZE = 16,
    /// `Spell::EffectActivateObject`, the custom-use misc value: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_ACTIVATE_OBJECT = 17,
    /// `Spell::EffectResurrect`, before the request is sent: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_RESURRECT = 18,
    /// `Spell::SetTargetMap`, TARGET_ALL_ENEMY_IN_AREA, after the area is filled: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_TARGET_ALL_ENEMY_IN_AREA = 19,
    /// `Spell::SetTargetMap`, TARGET_EFFECT_SELECT, SPELL_EFFECT_DUMMY: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_TARGET_EFFECT_DUMMY = 20,
    /// `Spell::CheckCast`, an effect that applies SPELL_AURA_DUMMY: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_CHECK_CAST_AURA_DUMMY = 21,
    /// `Spell::CheckTarget`, after the player-only attribute check: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_CHECK_TARGET = 22,
    /// `Spell::EffectWeaponDmg`, SPELLFAMILY_GENERIC: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_WEAPON_DAMAGE = 23,
    /// `Spell::EffectSchoolDMG`, SPELLFAMILY_GENERIC: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_SCHOOL_DAMAGE = 24,
    /// `Spell::EffectTriggerSpell`, before the triggered spell is looked up: its `switch (triggered_spell_id)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_TRIGGER_SPELL = 25,
    /// `Spell::EffectTeleportUnits`, before the target type is read: its first `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_TELEPORT_RECALL = 26,
    /// `Spell::EffectTeleportUnits`, after a table-coordinates teleport: its second `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_TELEPORT_POST = 27,
    /// `Spell::EffectDummy`, SPELLFAMILY_ROGUE: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_DUMMY_ROGUE = 30,
    /// `Spell::EffectDummy`, SPELLFAMILY_HUNTER: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_DUMMY_HUNTER = 31,
    /// `Spell::EffectDummy`, SPELLFAMILY_PALADIN: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_DUMMY_PALADIN = 32,
    /// `Spell::EffectDummy`, SPELLFAMILY_GENERIC: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_DUMMY_GENERIC = 33,
    /// `Aura::HandleAuraDummy`, AT APPLY, SPELLFAMILY_GENERIC's `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_DUMMY_APPLY_GENERIC = 34,
    /// `Aura::HandleAuraDummy`, AT APPLY & REMOVE, SPELLFAMILY_ROGUE's `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_DUMMY_ROGUE = 35,
    /// `Aura::HandleAuraDummy`, AT APPLY & REMOVE, SPELLFAMILY_HUNTER's `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_DUMMY_HUNTER = 36,
    /// `Aura::TriggerSpell`, no trigger spell in the effect, SPELLFAMILY_GENERIC's `switch (auraId)`.
    SPELL_HANDLER_SITE_AURA_TRIGGER_SPELL_GENERIC = 37,
    /// `Aura::TriggerSpell`, no trigger spell in the effect, SPELLFAMILY_HUNTER's `switch (auraId)`.
    SPELL_HANDLER_SITE_AURA_TRIGGER_SPELL_HUNTER = 39,
    /// `Aura::TriggerSpell`, no trigger spell in the effect, SPELLFAMILY_DRUID's `switch (auraId)`.
    SPELL_HANDLER_SITE_AURA_TRIGGER_SPELL_DRUID = 40,
    /// `Aura::TriggerSpell`, a trigger spell that needs custom code: its `switch (auraId)`.
    SPELL_HANDLER_SITE_AURA_TRIGGER_SPELL_CUSTOM = 42,
    /// `Aura::PeriodicTick`, a periodic damage tick, the health-level removals: its `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_PERIODIC_DAMAGE_TICK = 43,
    /// `Aura::PeriodicTick`, a mana-leech tick, its special cases: its `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_PERIODIC_MANA_LEECH_TICK = 44,
    /// `Aura::PeriodicDummyTick`, SPELLFAMILY_GENERIC's `switch (spell->ID)`.
    SPELL_HANDLER_SITE_AURA_PERIODIC_DUMMY_TICK_GENERIC = 45,
    /// `Aura::PeriodicDummyTick`, SPELLFAMILY_DRUID's `switch (spell->ID)`.
    SPELL_HANDLER_SITE_AURA_PERIODIC_DUMMY_TICK_DRUID = 47,
    /// `Aura::PeriodicDummyTick`, SPELLFAMILY_HUNTER's `switch (spell->ID)`.
    SPELL_HANDLER_SITE_AURA_PERIODIC_DUMMY_TICK_HUNTER = 48,
    /// `SpellAuraHolder::HandleSpellSpecificBoosts`, SPELLFAMILY_GENERIC's `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_BOOST_GENERIC = 49,
    /// `SpellAuraHolder::HandleSpellSpecificBoosts`, SPELLFAMILY_HUNTER's `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_BOOST_HUNTER = 52,
    /// `SpellAuraHolder::HandleSpellSpecificBoosts`, SPELLFAMILY_DEATHKNIGHT's `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_BOOST_DEATH_KNIGHT = 53,
    /// `Spell::EffectScriptEffect`, SPELLFAMILY_HUNTER's `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_SCRIPT_HUNTER = 56,
    /// `Spell::EffectScriptEffect`, SPELLFAMILY_POTION's `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_SCRIPT_POTION = 57,
    /// `Spell::EffectScriptEffect`, SPELLFAMILY_DEATHKNIGHT's `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_SCRIPT_DEATH_KNIGHT = 58,
    /// `Spell::EffectScriptEffect`, SPELLFAMILY_GENERIC's `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_SCRIPT_GENERIC = 59,
    /// `GetSpellAllowedInLocationError`, after the battleground checks: its `switch (spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_ALLOWED_IN_LOCATION = 60,
    /// `UnitCombat::SpellDamageBonusTaken`, the loop over the dummy auras: its `switch ((*i)->GetId())`.
    SPELL_HANDLER_SITE_UNIT_SPELL_DAMAGE_TAKEN = 61,
    /// `UnitCombat::SpellHealingBonusDone`, Lifebloom, the loop over the owner's dummy auras: its
    /// `switch ((*i)->GetId())`.
    SPELL_HANDLER_SITE_UNIT_SPELL_HEALING_DONE = 62,
    /// `UnitCombat::MeleeDamageBonusTaken`, the loop over the dummy auras: its `switch ((*i)->GetId())`.
    SPELL_HANDLER_SITE_UNIT_MELEE_DAMAGE_TAKEN = 63,
    /// `UnitAuras::HandleDummyAuraProc`, SPELLFAMILY_GENERIC's `switch (dummySpell->ID)`.
    SPELL_HANDLER_SITE_UNIT_DUMMY_AURA_PROC_GENERIC = 64,
    /// `UnitAuras::HandleDummyAuraProc`, SPELLFAMILY_DRUID's `switch (dummySpell->ID)`.
    SPELL_HANDLER_SITE_UNIT_DUMMY_AURA_PROC_DRUID = 68,
    /// `UnitAuras::HandleDummyAuraProc`, SPELLFAMILY_ROGUE's `switch (dummySpell->ID)`.
    SPELL_HANDLER_SITE_UNIT_DUMMY_AURA_PROC_ROGUE = 69,
    /// `UnitAuras::HandleDummyAuraProc`, SPELLFAMILY_PALADIN's `switch (dummySpell->ID)`.
    SPELL_HANDLER_SITE_UNIT_DUMMY_AURA_PROC_PALADIN = 70,
    /// `UnitAuras::HandleHasteAuraProc`, SPELLFAMILY_ROGUE's `switch (hasteSpell->ID)`.
    SPELL_HANDLER_SITE_UNIT_HASTE_AURA_PROC_ROGUE = 72,
    /// `UnitAuras::HandleProcTriggerSpellAuraProc`, SPELLFAMILY_GENERIC's `switch (auraSpellInfo->ID)`.
    SPELL_HANDLER_SITE_UNIT_PROC_TRIGGER_SPELL_AURA_PROC_GENERIC = 74,
    /// `UnitAuras::HandleProcTriggerSpellAuraProc`'s `switch (trigger_spell_id)`.
    SPELL_HANDLER_SITE_UNIT_PROC_TRIGGER_SPELL_AURA_PROC_TRIGGERED = 75,
    /// `Aura::HandleAuraDummy`, AT APPLY, SPELLFAMILY_HUNTER's `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_DUMMY_APPLY_HUNTER = 76,
    /// `Aura::HandleAuraDummy`, AT APPLY & REMOVE, SPELLFAMILY_PALADIN's `switch (GetId())`.
    SPELL_HANDLER_SITE_AURA_DUMMY_PALADIN = 78,
    /// `Aura::PeriodicDummyTick`, SPELLFAMILY_ROGUE's `switch (spell->ID)`.
    SPELL_HANDLER_SITE_AURA_PERIODIC_DUMMY_TICK_ROGUE = 79,
    /// `Spell::GetSpellRangeAndRadius`, the custom target amounts, SPELLFAMILY_GENERIC's `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_MAX_TARGETS_GENERIC = 80,
    /// `Spell::GetSpellRangeAndRadius`, the custom radius cases, SPELLFAMILY_GENERIC's `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_RADIUS_GENERIC = 81,
    /// `Spell::SetTargetMap`, TARGET_ALL_FRIENDLY_UNITS_AROUND_CASTER: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_TARGET_ALL_FRIENDLY_UNITS_AROUND_CASTER = 82,
    /// `Spell::EffectQuestComplete`'s `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_QUEST_COMPLETE = 83,
    /// `Spell::EffectDummy`, SPELLFAMILY_DRUID: its `switch (m_spellInfo->ID)`.
    SPELL_HANDLER_SITE_SPELL_EFFECT_DUMMY_DRUID = 85
};

#endif
