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

#include "Platform/Define.h"
#include "Utilities/MathDefines.h"
#include <algorithm>
#include <ctime>
#include <list>
#include <vector>
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "spells/data/SpellMgr.h"
#include "combat/SpellBonus.h"
#include "combat/ForcedProcRoll.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "social/groups/Group.h"
#include "Utilities/Util.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/data/tables/ClassSpellTables.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/HealTables.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/ClientCallbacks.h"
#include "spells/SpellCooldownMgr.h"
#include "combat/DamageInfo.h"
#include "UnitCombat.h"
#include "entities/unit/UnitCasting.h"

pAuraProcHandler AuraProcHandler[TOTAL_AURAS] =
{
    &UnitAuras::HandleNULLProc,                                  //  0 SPELL_AURA_NONE
    &UnitAuras::HandleNULLProc,                                  //  1 SPELL_AURA_BIND_SIGHT
    &UnitAuras::HandleNULLProc,                                  //  2 SPELL_AURA_MOD_POSSESS
    &UnitAuras::HandleNULLProc,                                  //  3 SPELL_AURA_PERIODIC_DAMAGE
    &UnitAuras::HandleDummyAuraProc,                             //  4 SPELL_AURA_DUMMY
    &UnitAuras::HandleRemoveByDamageProc,                        //  5 SPELL_AURA_MOD_CONFUSE
    &UnitAuras::HandleNULLProc,                                  //  6 SPELL_AURA_MOD_CHARM
    &UnitAuras::HandleRemoveByDamageProc,                        //  7 SPELL_AURA_MOD_FEAR
    &UnitAuras::HandleNULLProc,                                  //  8 SPELL_AURA_PERIODIC_HEAL
    &UnitAuras::HandleNULLProc,                                  //  9 SPELL_AURA_MOD_ATTACKSPEED
    &UnitAuras::HandleNULLProc,                                  // 10 SPELL_AURA_MOD_THREAT
    &UnitAuras::HandleNULLProc,                                  // 11 SPELL_AURA_MOD_TAUNT
    &UnitAuras::HandleRemoveByDamageProc,                        // 12 SPELL_AURA_MOD_STUN
    &UnitAuras::HandleNULLProc,                                  // 13 SPELL_AURA_MOD_DAMAGE_DONE
    &UnitAuras::HandleNULLProc,                                  // 14 SPELL_AURA_MOD_DAMAGE_TAKEN
    &UnitAuras::HandleNULLProc,                                  // 15 SPELL_AURA_DAMAGE_SHIELD
    &UnitAuras::HandleNULLProc,                                  // 16 SPELL_AURA_MOD_STEALTH
    &UnitAuras::HandleNULLProc,                                  // 17 SPELL_AURA_MOD_STEALTH_DETECT
    &UnitAuras::HandleInvisibilityAuraProc,                      // 18 SPELL_AURA_MOD_INVISIBILITY
    &UnitAuras::HandleNULLProc,                                  // 19 SPELL_AURA_MOD_INVISIBILITY_DETECTION
    &UnitAuras::HandleNULLProc,                                  // 20 SPELL_AURA_OBS_MOD_HEALTH
    &UnitAuras::HandleNULLProc,                                  // 21 SPELL_AURA_OBS_MOD_MANA
    &UnitAuras::HandleModResistanceAuraProc,                     // 22 SPELL_AURA_MOD_RESISTANCE
    &UnitAuras::HandleNULLProc,                                  // 23 SPELL_AURA_PERIODIC_TRIGGER_SPELL
    &UnitAuras::HandleNULLProc,                                  // 24 SPELL_AURA_PERIODIC_ENERGIZE
    &UnitAuras::HandleNULLProc,                                  // 25 SPELL_AURA_MOD_PACIFY
    &UnitAuras::HandleRemoveByDamageProc,                        // 26 SPELL_AURA_MOD_ROOT
    &UnitAuras::HandleNULLProc,                                  // 27 SPELL_AURA_MOD_SILENCE
    &UnitAuras::HandleNULLProc,                                  // 28 SPELL_AURA_REFLECT_SPELLS
    &UnitAuras::HandleNULLProc,                                  // 29 SPELL_AURA_MOD_STAT
    &UnitAuras::HandleNULLProc,                                  // 30 SPELL_AURA_MOD_SKILL
    &UnitAuras::HandleNULLProc,                                  // 31 SPELL_AURA_MOD_INCREASE_SPEED
    &UnitAuras::HandleNULLProc,                                  // 32 SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED
    &UnitAuras::HandleNULLProc,                                  // 33 SPELL_AURA_MOD_DECREASE_SPEED
    &UnitAuras::HandleNULLProc,                                  // 34 SPELL_AURA_MOD_INCREASE_HEALTH
    &UnitAuras::HandleNULLProc,                                  // 35 SPELL_AURA_MOD_INCREASE_ENERGY
    &UnitAuras::HandleNULLProc,                                  // 36 SPELL_AURA_MOD_SHAPESHIFT
    &UnitAuras::HandleNULLProc,                                  // 37 SPELL_AURA_EFFECT_IMMUNITY
    &UnitAuras::HandleNULLProc,                                  // 38 SPELL_AURA_STATE_IMMUNITY
    &UnitAuras::HandleNULLProc,                                  // 39 SPELL_AURA_SCHOOL_IMMUNITY
    &UnitAuras::HandleNULLProc,                                  // 40 SPELL_AURA_DAMAGE_IMMUNITY
    &UnitAuras::HandleNULLProc,                                  // 41 SPELL_AURA_DISPEL_IMMUNITY
    &UnitAuras::HandleProcTriggerSpellAuraProc,                  // 42 SPELL_AURA_PROC_TRIGGER_SPELL
    &UnitAuras::HandleProcTriggerDamageAuraProc,                 // 43 SPELL_AURA_PROC_TRIGGER_DAMAGE
    &UnitAuras::HandleNULLProc,                                  // 44 SPELL_AURA_TRACK_CREATURES
    &UnitAuras::HandleNULLProc,                                  // 45 SPELL_AURA_TRACK_RESOURCES
    &UnitAuras::HandleNULLProc,                                  // 46 SPELL_AURA_46 4 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  // 47 SPELL_AURA_MOD_PARRY_PERCENT
    &UnitAuras::HandleNULLProc,                                  // 48 SPELL_AURA_PERIODIC_TRIGGER_BY_CLIENT
    &UnitAuras::HandleNULLProc,                                  // 49 SPELL_AURA_MOD_DODGE_PERCENT
    &UnitAuras::HandleNULLProc,                                  // 50 SPELL_AURA_MOD_CRITICAL_HEALING_AMOUNT
    &UnitAuras::HandleNULLProc,                                  // 51 SPELL_AURA_MOD_BLOCK_CHANCE_PERCENT
    &UnitAuras::HandleNULLProc,                                  // 52 SPELL_AURA_MOD_CRIT_PERCENT
    &UnitAuras::HandleNULLProc,                                  // 53 SPELL_AURA_PERIODIC_LEECH
    &UnitAuras::HandleNULLProc,                                  // 54 SPELL_AURA_MOD_HIT_CHANCE
    &UnitAuras::HandleNULLProc,                                  // 55 SPELL_AURA_MOD_SPELL_HIT_CHANCE
    &UnitAuras::HandleNULLProc,                                  // 56 SPELL_AURA_TRANSFORM
    &UnitAuras::HandleSpellCritChanceAuraProc,                   // 57 SPELL_AURA_MOD_SPELL_CRIT_CHANCE
    &UnitAuras::HandleNULLProc,                                  // 58 SPELL_AURA_MOD_INCREASE_SWIM_SPEED
    &UnitAuras::HandleNULLProc,                                  // 59 SPELL_AURA_MOD_DAMAGE_DONE_CREATURE
    &UnitAuras::HandleRemoveByDamageProc,                        // 60 SPELL_AURA_MOD_PACIFY_SILENCE
    &UnitAuras::HandleNULLProc,                                  // 61 SPELL_AURA_MOD_SCALE
    &UnitAuras::HandleNULLProc,                                  // 62 SPELL_AURA_PERIODIC_HEALTH_FUNNEL
    &UnitAuras::HandleNULLProc,                                  // 63 unused (3.0.8a-4.3.4) old SPELL_AURA_PERIODIC_MANA_FUNNEL
    &UnitAuras::HandleNULLProc,                                  // 64 SPELL_AURA_PERIODIC_MANA_LEECH
    &UnitAuras::HandleModCastingSpeedNotStackAuraProc,           // 65 SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK
    &UnitAuras::HandleNULLProc,                                  // 66 SPELL_AURA_FEIGN_DEATH
    &UnitAuras::HandleNULLProc,                                  // 67 SPELL_AURA_MOD_DISARM
    &UnitAuras::HandleNULLProc,                                  // 68 SPELL_AURA_MOD_STALKED
    &UnitAuras::HandleNULLProc,                                  // 69 SPELL_AURA_SCHOOL_ABSORB
    &UnitAuras::HandleNULLProc,                                  // 70 SPELL_AURA_EXTRA_ATTACKS      Useless, used by only one spell 41560 that has only visual effect (3.2.2a)
    &UnitAuras::HandleNULLProc,                                  // 71 SPELL_AURA_MOD_SPELL_CRIT_CHANCE_SCHOOL
    &UnitAuras::HandleModPowerCostSchoolAuraProc,                // 72 SPELL_AURA_MOD_POWER_COST_SCHOOL_PCT
    &UnitAuras::HandleModPowerCostSchoolAuraProc,                // 73 SPELL_AURA_MOD_POWER_COST_SCHOOL
    &UnitAuras::HandleReflectSpellsSchoolAuraProc,               // 74 SPELL_AURA_REFLECT_SPELLS_SCHOOL
    &UnitAuras::HandleNULLProc,                                  // 75 SPELL_AURA_MOD_LANGUAGE
    &UnitAuras::HandleNULLProc,                                  // 76 SPELL_AURA_FAR_SIGHT
    &UnitAuras::HandleMechanicImmuneResistanceAuraProc,          // 77 SPELL_AURA_MECHANIC_IMMUNITY
    &UnitAuras::HandleNULLProc,                                  // 78 SPELL_AURA_MOUNTED
    &UnitAuras::HandleModDamagePercentDoneAuraProc,              // 79 SPELL_AURA_MOD_DAMAGE_PERCENT_DONE
    &UnitAuras::HandleNULLProc,                                  // 80 SPELL_AURA_MOD_PERCENT_STAT
    &UnitAuras::HandleNULLProc,                                  // 81 SPELL_AURA_SPLIT_DAMAGE_PCT
    &UnitAuras::HandleNULLProc,                                  // 82 SPELL_AURA_WATER_BREATHING
    &UnitAuras::HandleNULLProc,                                  // 83 SPELL_AURA_MOD_BASE_RESISTANCE
    &UnitAuras::HandleNULLProc,                                  // 84 SPELL_AURA_MOD_REGEN
    &UnitAuras::HandleCantTrigger,                               // 85 SPELL_AURA_MOD_POWER_REGEN
    &UnitAuras::HandleNULLProc,                                  // 86 SPELL_AURA_CHANNEL_DEATH_ITEM
    &UnitAuras::HandleNULLProc,                                  // 87 SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN
    &UnitAuras::HandleNULLProc,                                  // 88 SPELL_AURA_MOD_HEALTH_REGEN_PERCENT
    &UnitAuras::HandleNULLProc,                                  // 89 SPELL_AURA_PERIODIC_DAMAGE_PERCENT
    &UnitAuras::HandleNULLProc,                                  // 90 unused (3.0.8a-4.3.4) old SPELL_AURA_MOD_RESIST_CHANCE
    &UnitAuras::HandleNULLProc,                                  // 91 SPELL_AURA_MOD_DETECT_RANGE
    &UnitAuras::HandleNULLProc,                                  // 92 SPELL_AURA_PREVENTS_FLEEING
    &UnitAuras::HandleNULLProc,                                  // 93 SPELL_AURA_MOD_UNATTACKABLE
    &UnitAuras::HandleNULLProc,                                  // 94 SPELL_AURA_INTERRUPT_REGEN
    &UnitAuras::HandleNULLProc,                                  // 95 SPELL_AURA_GHOST
    &UnitAuras::HandleSpellMagnetAuraProc,                       // 96 SPELL_AURA_SPELL_MAGNET
    &UnitAuras::HandleNULLProc,                                  // 97 SPELL_AURA_MANA_SHIELD
    &UnitAuras::HandleNULLProc,                                  // 98 SPELL_AURA_MOD_SKILL_TALENT
    &UnitAuras::HandleNULLProc,                                  // 99 SPELL_AURA_MOD_ATTACK_POWER
    &UnitAuras::HandleNULLProc,                                  //100 SPELL_AURA_AURAS_VISIBLE obsolete 3.x? all player can see all auras now, but still have 2 spells including GM-spell (1852,2855)
    &UnitAuras::HandleNULLProc,                                  //101 SPELL_AURA_MOD_RESISTANCE_PCT
    &UnitAuras::HandleNULLProc,                                  //102 SPELL_AURA_MOD_MELEE_ATTACK_POWER_VERSUS
    &UnitAuras::HandleNULLProc,                                  //103 SPELL_AURA_MOD_TOTAL_THREAT
    &UnitAuras::HandleNULLProc,                                  //104 SPELL_AURA_WATER_WALK
    &UnitAuras::HandleNULLProc,                                  //105 SPELL_AURA_FEATHER_FALL
    &UnitAuras::HandleNULLProc,                                  //106 SPELL_AURA_HOVER
    &UnitAuras::HandleAddFlatModifierAuraProc,                   //107 SPELL_AURA_ADD_FLAT_MODIFIER
    &UnitAuras::HandleAddPctModifierAuraProc,                    //108 SPELL_AURA_ADD_PCT_MODIFIER
    &UnitAuras::HandleNULLProc,                                  //109 SPELL_AURA_ADD_TARGET_TRIGGER
    &UnitAuras::HandleNULLProc,                                  //110 SPELL_AURA_MOD_POWER_REGEN_PERCENT
    &UnitAuras::HandleNULLProc,                                  //111 SPELL_AURA_ADD_CASTER_HIT_TRIGGER
    &UnitAuras::HandleOverrideClassScriptAuraProc,               //112 SPELL_AURA_OVERRIDE_CLASS_SCRIPTS
    &UnitAuras::HandleNULLProc,                                  //113 SPELL_AURA_MOD_RANGED_DAMAGE_TAKEN
    &UnitAuras::HandleNULLProc,                                  //114 SPELL_AURA_MOD_RANGED_DAMAGE_TAKEN_PCT
    &UnitAuras::HandleNULLProc,                                  //115 SPELL_AURA_MOD_HEALING
    &UnitAuras::HandleNULLProc,                                  //116 SPELL_AURA_MOD_REGEN_DURING_COMBAT
    &UnitAuras::HandleMechanicImmuneResistanceAuraProc,          //117 SPELL_AURA_MOD_MECHANIC_RESISTANCE
    &UnitAuras::HandleNULLProc,                                  //118 SPELL_AURA_MOD_HEALING_PCT
    &UnitAuras::HandleNULLProc,                                  //119 unused (3.0.8a-4.3.4) old SPELL_AURA_SHARE_PET_TRACKING
    &UnitAuras::HandleNULLProc,                                  //120 SPELL_AURA_UNTRACKABLE
    &UnitAuras::HandleNULLProc,                                  //121 SPELL_AURA_EMPATHY
    &UnitAuras::HandleNULLProc,                                  //122 SPELL_AURA_MOD_OFFHAND_DAMAGE_PCT
    &UnitAuras::HandleNULLProc,                                  //123 SPELL_AURA_MOD_TARGET_RESISTANCE
    &UnitAuras::HandleNULLProc,                                  //124 SPELL_AURA_MOD_RANGED_ATTACK_POWER
    &UnitAuras::HandleNULLProc,                                  //125 SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN
    &UnitAuras::HandleNULLProc,                                  //126 SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN_PCT
    &UnitAuras::HandleNULLProc,                                  //127 SPELL_AURA_RANGED_ATTACK_POWER_ATTACKER_BONUS
    &UnitAuras::HandleNULLProc,                                  //128 SPELL_AURA_MOD_POSSESS_PET
    &UnitAuras::HandleNULLProc,                                  //129 SPELL_AURA_MOD_SPEED_ALWAYS
    &UnitAuras::HandleNULLProc,                                  //130 SPELL_AURA_MOD_MOUNTED_SPEED_ALWAYS
    &UnitAuras::HandleNULLProc,                                  //131 SPELL_AURA_MOD_RANGED_ATTACK_POWER_VERSUS
    &UnitAuras::HandleNULLProc,                                  //132 SPELL_AURA_MOD_INCREASE_ENERGY_PERCENT
    &UnitAuras::HandleNULLProc,                                  //133 SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT
    &UnitAuras::HandleNULLProc,                                  //134 SPELL_AURA_MOD_MANA_REGEN_INTERRUPT
    &UnitAuras::HandleNULLProc,                                  //135 SPELL_AURA_MOD_HEALING_DONE
    &UnitAuras::HandleNULLProc,                                  //136 SPELL_AURA_MOD_HEALING_DONE_PERCENT
    &UnitAuras::HandleNULLProc,                                  //137 SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE
    &UnitAuras::HandleHasteAuraProc,                             //138 SPELL_AURA_MOD_MELEE_HASTE
    &UnitAuras::HandleNULLProc,                                  //139 SPELL_AURA_FORCE_REACTION
    &UnitAuras::HandleNULLProc,                                  //140 SPELL_AURA_MOD_RANGED_HASTE
    &UnitAuras::HandleNULLProc,                                  //141 SPELL_AURA_MOD_RANGED_AMMO_HASTE
    &UnitAuras::HandleNULLProc,                                  //142 SPELL_AURA_MOD_BASE_RESISTANCE_PCT
    &UnitAuras::HandleNULLProc,                                  //143 SPELL_AURA_MOD_RESISTANCE_EXCLUSIVE
    &UnitAuras::HandleNULLProc,                                  //144 SPELL_AURA_SAFE_FALL
    &UnitAuras::HandleNULLProc,                                  //145 SPELL_AURA_MOD_PET_TALENT_POINTS
    &UnitAuras::HandleNULLProc,                                  //146 SPELL_AURA_ALLOW_TAME_PET_TYPE
    &UnitAuras::HandleNULLProc,                                  //147 SPELL_AURA_MECHANIC_IMMUNITY_MASK
    &UnitAuras::HandleNULLProc,                                  //148 SPELL_AURA_RETAIN_COMBO_POINTS
    &UnitAuras::HandleCantTrigger,                               //149 SPELL_AURA_REDUCE_PUSHBACK
    &UnitAuras::HandleNULLProc,                                  //150 SPELL_AURA_MOD_SHIELD_BLOCKDAMAGE
    &UnitAuras::HandleNULLProc,                                  //151 SPELL_AURA_TRACK_STEALTHED
    &UnitAuras::HandleNULLProc,                                  //152 SPELL_AURA_MOD_DETECTED_RANGE
    &UnitAuras::HandleNULLProc,                                  //153 old SPELL_AURA_SPLIT_DAMAGE_FLAT
    &UnitAuras::HandleNULLProc,                                  //154 SPELL_AURA_MOD_STEALTH_LEVEL
    &UnitAuras::HandleNULLProc,                                  //155 SPELL_AURA_MOD_WATER_BREATHING
    &UnitAuras::HandleNULLProc,                                  //156 SPELL_AURA_MOD_REPUTATION_GAIN
    &UnitAuras::HandleNULLProc,                                  //157 SPELL_AURA_PET_DAMAGE_MULTI (single test like spell 20782, also single for 214 aura)
    &UnitAuras::HandleNULLProc,                                  //158 SPELL_AURA_MOD_SHIELD_BLOCKVALUE
    &UnitAuras::HandleNULLProc,                                  //159 SPELL_AURA_NO_PVP_CREDIT
    &UnitAuras::HandleNULLProc,                                  //160 old SPELL_AURA_MOD_AOE_AVOIDANCE
    &UnitAuras::HandleNULLProc,                                  //161 SPELL_AURA_MOD_HEALTH_REGEN_IN_COMBAT
    &UnitAuras::HandleNULLProc,                                  //162 SPELL_AURA_POWER_BURN_MANA
    &UnitAuras::HandleNULLProc,                                  //163 SPELL_AURA_MOD_CRIT_DAMAGE_BONUS
    &UnitAuras::HandleNULLProc,                                  //164 2 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //165 SPELL_AURA_MELEE_ATTACK_POWER_ATTACKER_BONUS
    &UnitAuras::HandleNULLProc,                                  //166 SPELL_AURA_MOD_ATTACK_POWER_PCT
    &UnitAuras::HandleNULLProc,                                  //167 SPELL_AURA_MOD_RANGED_ATTACK_POWER_PCT
    &UnitAuras::HandleNULLProc,                                  //168 SPELL_AURA_MOD_DAMAGE_DONE_VERSUS
    &UnitAuras::HandleNULLProc,                                  //169 old SPELL_AURA_MOD_CRIT_PERCENT_VERSUS
    &UnitAuras::HandleNULLProc,                                  //170 SPELL_AURA_DETECT_AMORE       different spells that ignore transformation effects
    &UnitAuras::HandleNULLProc,                                  //171 SPELL_AURA_MOD_SPEED_NOT_STACK
    &UnitAuras::HandleNULLProc,                                  //172 SPELL_AURA_MOD_MOUNTED_SPEED_NOT_STACK
    &UnitAuras::HandleNULLProc,                                  //173 unused (3.0.8a-4.3.4) no spells, old SPELL_AURA_ALLOW_CHAMPION_SPELLS  only for Proclaim Champion spell
    &UnitAuras::HandleNULLProc,                                  //174 SPELL_AURA_MOD_SPELL_DAMAGE_OF_STAT_PERCENT
    &UnitAuras::HandleNULLProc,                                  //175 SPELL_AURA_MOD_SPELL_HEALING_OF_STAT_PERCENT
    &UnitAuras::HandleNULLProc,                                  //176 SPELL_AURA_SPIRIT_OF_REDEMPTION   only for Spirit of Redemption spell, die at aura end
    &UnitAuras::HandleNULLProc,                                  //177 SPELL_AURA_AOE_CHARM (22 spells)
    &UnitAuras::HandleNULLProc,                                  //178 old SPELL_AURA_MOD_DEBUFF_RESISTANCE
    &UnitAuras::HandleNULLProc,                                  //179 SPELL_AURA_MOD_ATTACKER_SPELL_CRIT_CHANCE
    &UnitAuras::HandleNULLProc,                                  //180 SPELL_AURA_MOD_FLAT_SPELL_DAMAGE_VERSUS
    &UnitAuras::HandleNULLProc,                                  //181 unused (3.0.8a-4.3.4) old SPELL_AURA_MOD_FLAT_SPELL_CRIT_DAMAGE_VERSUS
    &UnitAuras::HandleNULLProc,                                  //182 SPELL_AURA_MOD_RESISTANCE_OF_STAT_PERCENT
    &UnitAuras::HandleNULLProc,                                  //183 SPELL_AURA_MOD_CRITICAL_THREAT only used in 28746
    &UnitAuras::HandleNULLProc,                                  //184 SPELL_AURA_MOD_ATTACKER_MELEE_HIT_CHANCE
    &UnitAuras::HandleNULLProc,                                  //185 SPELL_AURA_MOD_ATTACKER_RANGED_HIT_CHANCE
    &UnitAuras::HandleNULLProc,                                  //186 SPELL_AURA_MOD_ATTACKER_SPELL_HIT_CHANCE
    &UnitAuras::HandleNULLProc,                                  //187 SPELL_AURA_MOD_ATTACKER_MELEE_CRIT_CHANCE
    &UnitAuras::HandleNULLProc,                                  //188 SPELL_AURA_MOD_ATTACKER_RANGED_CRIT_CHANCE
    &UnitAuras::HandleModRating,                                 //189 SPELL_AURA_MOD_RATING
    &UnitAuras::HandleNULLProc,                                  //190 SPELL_AURA_MOD_FACTION_REPUTATION_GAIN
    &UnitAuras::HandleNULLProc,                                  //191 SPELL_AURA_USE_NORMAL_MOVEMENT_SPEED
    &UnitAuras::HandleNULLProc,                                  //192 SPELL_AURA_HASTE_MELEE
    &UnitAuras::HandleNULLProc,                                  //193 SPELL_AURA_HASTE_ALL (in fact combat (any type attack) speed pct)
    &UnitAuras::HandleNULLProc,                                  //194 SPELL_AURA_MOD_IGNORE_ABSORB_SCHOOL
    &UnitAuras::HandleNULLProc,                                  //195 SPELL_AURA_MOD_IGNORE_ABSORB_FOR_SPELL
    &UnitAuras::HandleNULLProc,                                  //196 SPELL_AURA_MOD_COOLDOWN (single spell 24818 in 3.2.2a)
    &UnitAuras::HandleNULLProc,                                  //197 SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCEe
    &UnitAuras::HandleNULLProc,                                  //198 unused (3.0.8a-4.3.4) old SPELL_AURA_MOD_ALL_WEAPON_SKILLS
    &UnitAuras::HandleNULLProc,                                  //199 old SPELL_AURA_MOD_INCREASES_SPELL_PCT_TO_HIT
    &UnitAuras::HandleNULLProc,                                  //200 SPELL_AURA_MOD_KILL_XP_PCT
    &UnitAuras::HandleNULLProc,                                  //201 SPELL_AURA_FLY                             this aura enable flight mode...
    &UnitAuras::HandleNULLProc,                                  //202 SPELL_AURA_CANNOT_BE_DODGED
    &UnitAuras::HandleNULLProc,                                  //203 SPELL_AURA_MOD_ATTACKER_MELEE_CRIT_DAMAGE
    &UnitAuras::HandleNULLProc,                                  //204 SPELL_AURA_MOD_ATTACKER_RANGED_CRIT_DAMAGE
    &UnitAuras::HandleNULLProc,                                  //205 SPELL_AURA_MOD_ATTACKER_SPELL_CRIT_DAMAGE
    &UnitAuras::HandleNULLProc,                                  //206 SPELL_AURA_MOD_FLIGHT_SPEED
    &UnitAuras::HandleNULLProc,                                  //207 SPELL_AURA_MOD_FLIGHT_SPEED_MOUNTED
    &UnitAuras::HandleNULLProc,                                  //208 SPELL_AURA_MOD_FLIGHT_SPEED_STACKING
    &UnitAuras::HandleNULLProc,                                  //209 SPELL_AURA_MOD_FLIGHT_SPEED_MOUNTED_STACKING
    &UnitAuras::HandleNULLProc,                                  //210 SPELL_AURA_MOD_FLIGHT_SPEED_NOT_STACKING
    &UnitAuras::HandleNULLProc,                                  //211 SPELL_AURA_MOD_FLIGHT_SPEED_MOUNTED_NOT_STACKING
    &UnitAuras::HandleNULLProc,                                  //212 old SPELL_AURA_MOD_RANGED_ATTACK_POWER_OF_STAT_PERCENT
    &UnitAuras::HandleNULLProc,                                  //213 SPELL_AURA_MOD_RAGE_FROM_DAMAGE_DEALT implemented in Player::RewardRage
    &UnitAuras::HandleNULLProc,                                  //214 Tamed Pet Passive (single test like spell 20782, also single for 157 aura)
    &UnitAuras::HandleNULLProc,                                  //215 SPELL_AURA_ARENA_PREPARATION
    &UnitAuras::HandleNULLProc,                                  //216 SPELL_AURA_HASTE_SPELLS
    &UnitAuras::HandleNULLProc,                                  //217 8 spells in 4.3.4 melee haste related
    &UnitAuras::HandleNULLProc,                                  //218 SPELL_AURA_HASTE_RANGED
    &UnitAuras::HandleNULLProc,                                  //219 SPELL_AURA_MOD_MANA_REGEN_FROM_STAT
    &UnitAuras::HandleNULLProc,                                  //220 SPELL_AURA_MOD_RATING_FROM_STAT
    &UnitAuras::HandleNULLProc,                                  //221 SPELL_AURA_IGNORED 5 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //222 2 spells in 4.3.4 Prayer of Mending
    &UnitAuras::HandleNULLProc,                                  //223 dummy code (cast damage spell to attacker) and another dummy (jump to another nearby raid member)
    &UnitAuras::HandleNULLProc,                                  //224 unused (3.0.8a-4.3.4)
    &UnitAuras::HandleNULLProc,                                  //225 SPELL_AURA_PRAYER_OF_MENDING, 41635's on-proc row in priest/holy/PrayerOfMending.cpp
    &UnitAuras::HandleNULLProc,                                  //226 SPELL_AURA_PERIODIC_DUMMY
    &UnitAuras::HandleNULLProc,                                  //227 SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE
    &UnitAuras::HandleNULLProc,                                  //228 SPELL_AURA_DETECT_STEALTH
    &UnitAuras::HandleNULLProc,                                  //229 SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE
    &UnitAuras::HandleNULLProc,                                  //230 Commanding Shout
    &UnitAuras::HandleProcTriggerSpellAuraProc,                  //231 SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE
    &UnitAuras::HandleNULLProc,                                  //232 SPELL_AURA_MECHANIC_DURATION_MOD
    &UnitAuras::HandleNULLProc,                                  //233 set model id to the one of the creature with id m_modifier.m_miscvalue
    &UnitAuras::HandleNULLProc,                                  //234 SPELL_AURA_MECHANIC_DURATION_MOD_NOT_STACK
    &UnitAuras::HandleNULLProc,                                  //235 SPELL_AURA_MOD_DISPEL_RESIST
    &UnitAuras::HandleNULLProc,                                  //236 SPELL_AURA_CONTROL_VEHICLE
    &UnitAuras::HandleNULLProc,                                  //237 SPELL_AURA_MOD_SPELL_DAMAGE_OF_ATTACK_POWER
    &UnitAuras::HandleNULLProc,                                  //238 SPELL_AURA_MOD_SPELL_HEALING_OF_ATTACK_POWER
    &UnitAuras::HandleNULLProc,                                  //239 SPELL_AURA_MOD_SCALE_2 only in Noggenfogger Elixir (16595) before 2.3.0 aura 61
    &UnitAuras::HandleNULLProc,                                  //240 SPELL_AURA_MOD_EXPERTISE
    &UnitAuras::HandleNULLProc,                                  //241 Forces the player to move forward
    &UnitAuras::HandleNULLProc,                                  //242 SPELL_AURA_MOD_SPELL_DAMAGE_FROM_HEALING (only 2 test spels in 3.2.2a)
    &UnitAuras::HandleNULLProc,                                  //243 faction reaction override spells
    &UnitAuras::HandleNULLProc,                                  //244 SPELL_AURA_COMPREHEND_LANGUAGE
    &UnitAuras::HandleNULLProc,                                  //245 SPELL_AURA_MOD_DURATION_OF_MAGIC_EFFECTS
    &UnitAuras::HandleNULLProc,                                  //246 SPELL_AURA_MOD_DURATION_OF_EFFECTS_BY_DISPEL
    &UnitAuras::HandleNULLProc,                                  //247 target to become a clone of the caster
    &UnitAuras::HandleNULLProc,                                  //248 SPELL_AURA_MOD_COMBAT_RESULT_CHANCE
    &UnitAuras::HandleNULLProc,                                  //249 SPELL_AURA_CONVERT_RUNE
    &UnitAuras::HandleNULLProc,                                  //250 SPELL_AURA_MOD_INCREASE_HEALTH_2
    &UnitAuras::HandleNULLProc,                                  //251 SPELL_AURA_MOD_ENEMY_DODGE
    &UnitAuras::HandleNULLProc,                                  //252 SPELL_AURA_SLOW_ALL
    &UnitAuras::HandleNULLProc,                                  //253 SPELL_AURA_MOD_BLOCK_CRIT_CHANCE
    &UnitAuras::HandleNULLProc,                                  //254 SPELL_AURA_MOD_DISARM_SHIELD disarm Shield
    &UnitAuras::HandleNULLProc,                                  //255 SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT
    &UnitAuras::HandleNULLProc,                                  //256 SPELL_AURA_NO_REAGENT_USE Use SpellClassMask for spell select
    &UnitAuras::HandleNULLProc,                                  //257 SPELL_AURA_MOD_TARGET_RESIST_BY_SPELL_CLASS Use SpellClassMask for spell select
    &UnitAuras::HandleNULLProc,                                  //258 SPELL_AURA_MOD_SPELL_VISUAL
    &UnitAuras::HandleNULLProc,                                  //259 old SPELL_AURA_MOD_PERIODIC_HEAL
    &UnitAuras::HandleNULLProc,                                  //260 SPELL_AURA_SCREEN_EFFECT (miscvalue = id in ScreenEffect.dbc) not required any code
    &UnitAuras::HandleNULLProc,                                  //261 SPELL_AURA_PHASE undetectable invisibility?
    &UnitAuras::HandleNULLProc,                                  //262 SPELL_AURA_IGNORE_UNIT_STATE
    &UnitAuras::HandleNULLProc,                                  //263 SPELL_AURA_ALLOW_ONLY_ABILITY player can use only abilities set in SpellClassMask
    &UnitAuras::HandleNULLProc,                                  //264 1 spell in 4.3.4 Deterrence
    &UnitAuras::HandleNULLProc,                                  //265 unused (3.0.8a-4.3.4)
    &UnitAuras::HandleNULLProc,                                  //266 unused (3.0.8a-4.3.4)
    &UnitAuras::HandleNULLProc,                                  //267 SPELL_AURA_MOD_IMMUNE_AURA_APPLY_SCHOOL
    &UnitAuras::HandleNULLProc,                                  //268 old SPELL_AURA_MOD_ATTACK_POWER_OF_STAT_PERCENT
    &UnitAuras::HandleNULLProc,                                  //269 SPELL_AURA_MOD_IGNORE_DAMAGE_REDUCTION_SCHOOL
    &UnitAuras::HandleNULLProc,                                  //270 old SPELL_AURA_MOD_IGNORE_TARGET_RESIST (unused in 3.2.2a)
    &UnitAuras::HandleModDamageFromCasterAuraProc,               //271 SPELL_AURA_MOD_DAMAGE_FROM_CASTER
    &UnitAuras::HandleNULLProc,                                  //272 SPELL_AURA_MAELSTROM_WEAPON (unclear use for aura, it used in (3.2.2a...3.3.0) in single spell 53817 that spellmode stacked and charged spell expected to be drop as stack
    &UnitAuras::HandleNULLProc,                                  //273 SPELL_AURA_X_RAY (client side implementation)
    &UnitAuras::HandleNULLProc,                                  //274 proc free shot?
    &UnitAuras::HandleNULLProc,                                  //275 SPELL_AURA_MOD_IGNORE_SHAPESHIFT Use SpellClassMask for spell select
    &UnitAuras::HandleNULLProc,                                  //276 SPELL_AURA_MOD_DAMAGE_DONE_BY_MECHANIC
    &UnitAuras::HandleNULLProc,                                  //277 old SPELL_AURA_MOD_MAX_AFFECTED_TARGETS
    &UnitAuras::HandleNULLProc,                                  //278 SPELL_AURA_MOD_DISARM_RANGED disarm ranged weapon
    &UnitAuras::HandleNULLProc,                                  //279 SPELL_AURA_INITIALIZE_IMAGES 9 spells in 4.3.4 visual effects?
    &UnitAuras::HandleNULLProc,                                  //280 SPELL_AURA_MOD_TARGET_ARMOR_PCT
    &UnitAuras::HandleNULLProc,                                  //281 SPELL_AURA_MOD_HONOR_GAIN
    &UnitAuras::HandleNULLProc,                                  //282 SPELL_AURA_INCREASE_BASE_HEALTH_PERCENT
    &UnitAuras::HandleNULLProc,                                  //283 SPELL_AURA_MOD_HEALING_RECEIVED
    &UnitAuras::HandleNULLProc,                                  //284 146 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //285 SPELL_AURA_MOD_ATTACK_POWER_OF_ARMOR
    &UnitAuras::HandleNULLProc,                                  //286 SPELL_AURA_ABILITY_PERIODIC_CRIT
    &UnitAuras::HandleNULLProc,                                  //287 SPELL_AURA_DEFLECT_SPELLS
    &UnitAuras::HandleNULLProc,                                  //288 increase parry/deflect, prevent attack (single spell used 67801)
    &UnitAuras::HandleNULLProc,                                  //289 1 spell in 4.3.4 Mortality
    &UnitAuras::HandleNULLProc,                                  //290 SPELL_AURA_MOD_ALL_CRIT_CHANCE
    &UnitAuras::HandleNULLProc,                                  //291 SPELL_AURA_MOD_QUEST_XP_PCT
    &UnitAuras::HandleNULLProc,                                  //292 call stabled pet
    &UnitAuras::HandleNULLProc,                                  //293 3 spells
    &UnitAuras::HandleNULLProc,                                  //294 2 spells, possible prevent mana regen
    &UnitAuras::HandleNULLProc,                                  //295 unused (4.3.4)
    &UnitAuras::HandleNULLProc,                                  //296 62 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //297 14 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //298 6 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //299 unused (3.2.2a-4.3.4)
    &UnitAuras::HandleNULLProc,                                  //300 21 spells (share damage?)
    &UnitAuras::HandleNULLProc,                                  //301 SPELL_AURA_HEAL_ABSORB 31 spells
    &UnitAuras::HandleNULLProc,                                  //302 unused (3.2.2a-4.3.4)
    &UnitAuras::HandleNULLProc,                                  //303 35 spells increases damage done vs. creature type
    &UnitAuras::HandleNULLProc,                                  //304 SPELL_AURA_FAKE_INEBRIATE
    &UnitAuras::HandleNULLProc,                                  //305 SPELL_AURA_MOD_MINIMUM_SPEED
    &UnitAuras::HandleNULLProc,                                  //306 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //307 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //308 new aura for hunter traps
    &UnitAuras::HandleNULLProc,                                  //309 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //310 SPELL_AURA_MOD_PET_AOE_DAMAGE_AVOIDANCE
    &UnitAuras::HandleNULLProc,                                  //311 2 spells in 4.3.4 some kind of stun effect
    &UnitAuras::HandleNULLProc,                                  //312 37 spells in 4.3.4 some cosmetic auras
    &UnitAuras::HandleNULLProc,                                  //313  0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //314  SPELL_AURA_PREVENT_RESURRECTION 2 spells int 4.3.4 prevents ressurection ?
    &UnitAuras::HandleNULLProc,                                  //315 SPELL_AURA_UNDERWATER_WALKING 4 spells in 4.3.4 underwater walking
    &UnitAuras::HandleNULLProc,                                  //316 old SPELL_AURA_MOD_PERIODIC_HASTE 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //317 SPELL_AURA_MOD_INCREASE_SPELL_POWER_PCT 13 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //318 SPELL_AURA_MASTERY 12 spells in 4.3
    &UnitAuras::HandleNULLProc,                                  //319 SPELL_AURA_MOD_MELEE_ATTACK_SPEED 47 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //320 SPELL_AURA_MOD_RANGED_ATTACK_SPEED 5 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //321 1 spells in 4.3 Hex
    &UnitAuras::HandleNULLProc,                                  //322 SPELL_AURA_INTERFERE_TARGETING 6 spells in 4.3
    &UnitAuras::HandleNULLProc,                                  //323 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //324 2 spells in 4.3.4 test spells
    &UnitAuras::HandleNULLProc,                                  //325 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //326 SPELL_AURA_PHASE_2 24 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //327 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //328 SPELL_AURA_PROC_ON_POWER_AMOUNT 3 spells in 4.3.4 Eclipse Mastery Driver Passive
    &UnitAuras::HandleNULLProc,                                  //329 SPELL_AURA_MOD_RUNIC_POWER_REGEN 3 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //330 SPELL_AURA_ALLOW_CAST_WHILE_MOVING 16 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //331 SPELL_AURA_MOD_WEATHER 10 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //332 SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS 16 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //333 SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS_2 10 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //334 SPELL_AURA_BLIND_SIGHT 2 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //335 SPELL_AURA_SEE_WHILE_INVISIBLE invisibility-related 5 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //336 SPELL_AURA_FLIGHT_RESTRICTIONS 8 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //337 SPELL_AURA_MOD_VENDOR_PRICE 1 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //338 SPELL_AURA_MOD_DURABILITY_LOSS 3 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //339 SPELL_AURA_MOD_SKILLCHANCE 1 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //340 SPELL_AURA_MOD_RESSURECTED_HEALTH_PCT 1 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //341 SPELL_AURA_MOD_SPELL_CATEGORY_COOLDOWN 2 spells in 4.3.4 modifies cooldown of hearthstone and cast time of archaeology mining
    &UnitAuras::HandleNULLProc,                                  //342 SPELL_AURA_MOD_ATTACKSPEED_2 17 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //343 SPELL_AURA_MOD_ALL_DAMAGE_FROM_CASTER 2 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //344 SPELL_AURA_MOD_AUTOATTACK_DAMAGE 6 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //345 SPELL_AURA_MOD_IGNORE_ARMOR_PCT 3 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //346 SPELL_AURA_ALT_POWER_INDICATOR 32 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //347 SPELL_AURA_MOD_CD_FROM_HASTE 2 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //348 SPELL_AURA_MOD_MONEY_TO_GUILD_BANK 2 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //349 SPELL_AURA_MOD_CURRENCY_GAIN 16 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //350 SPELL_AURA_MOD_ITEM_LOOT 1 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //351 SPELL_AURA_MOD_CURRENCY_LOOT 8 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //352 SPELL_AURA_ALLOW_WORGEN_TRANSFORM 1 spells in 4.3.4 enables worgen<>human form switches
    &UnitAuras::HandleNULLProc,                                  //353 SPELL_AURA_MOD_CAMOUFLAGE 3 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //354 SPELL_AURA_MOD_HEALING_DONE_FROM_PCT_HEALTH 2 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //355 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //356 SPELL_AURA_MOD_DAMAGE_DONE_FROM_PCT_POWER 2 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //357 1 spells in 4.3.4 Enable Tower Assault Unit Frame
    &UnitAuras::HandleNULLProc,                                  //358 SPELL_AURA_WORGEN_TRANSFORM 5 spells in 4.3.4 forces client-side transformation to worgen form
    &UnitAuras::HandleNULLProc,                                  //359 1 spells in 4.3.4 healing done vs aurastate?
    &UnitAuras::HandleNULLProc,                                  //360 SPELL_AURA_PROC_DUPLICATE_SPELLS 2 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //361 SPELL_AURA_PROC_TRIGGER_SPELL_2 4 spells in 4.3.4 some damage spells
    &UnitAuras::HandleNULLProc,                                  //362 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //363 1 spells in 4.3.4 Throw Totem
    &UnitAuras::HandleNULLProc,                                  //364 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //365 1 spells in 4.3.4 Max Far Clip Plane
    &UnitAuras::HandleNULLProc,                                  //366 SPELL_AURA_OVERRIDE_SPELL_POWER_BY_AP_PCT 1 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //367 2 spells in 4.3.4 test spells
    &UnitAuras::HandleNULLProc,                                  //368 0 spells in 4.3.4
    &UnitAuras::HandleNULLProc,                                  //369 5 spells in 4.3.4 darkmoon faire related
    &UnitAuras::HandleNULLProc                                   //370 1 spells in 4.3.4 Fair Far Clip
};

namespace
{
    bool BreaksOnDamage(SpellAuraHolder const& holder)
    {
        if (holder.IsPositive())
        {
            return false;
        }

        if (holder.GetSpellProto()->GetAuraInterruptFlags() & (AURA_INTERRUPT_FLAG_DAMAGE | AURA_INTERRUPT_FLAG_DAMAGE2))
        {
            return true;
        }

        for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            Aura const* aura = holder.GetAuraByEffectIndex(SpellEffectIndex(i));
            if (!aura)
            {
                continue;
            }

            // a confuse, a stun or a pacify breaks on damage through its charges or its interrupt flags; any other
            // aura through the handler that removes it on damage
            AuraType const type = aura->GetModifier()->m_auraname;
            bool const crowdControl =
                type == SPELL_AURA_MOD_CONFUSE || type == SPELL_AURA_MOD_STUN || type == SPELL_AURA_MOD_PACIFY;
            if (crowdControl ? holder.GetAuraCharges() > 0 : AuraProcHandler[type] == &UnitAuras::HandleRemoveByDamageProc)
            {
                return true;
            }
        }

        return false;
    }

    /// Which auras of a damage-taken type apply to a hit: any of them, those whose misc value is a school of the hit,
    /// or those whose misc value is a mechanic of the hit.
    enum class TakenMatch
    {
        Any,
        School,
        Mechanic
    };

    /// The product of (100 + amount) / 100 over the auras of `auras` with an amount below 0 that apply to a hit of
    /// school mask or mechanic mask `mask`, matched as UnitAuras::GetTotalAuraMultiplierByMiscMask (School) and
    /// UnitAuras::GetTotalAuraMultiplierByMiscValueForMask (Mechanic) match them; 1.0 when none does.
    float ReductionsOf(UnitAuras::AuraList const& auras, uint32 mask, TakenMatch match)
    {
        float multiplier = 1.0f;
        for (UnitAuras::AuraList::const_iterator i = auras.begin(); i != auras.end(); ++i)
        {
            Modifier const* mod = (*i)->GetModifier();
            if (mod->m_amount >= 0)
            {
                continue;
            }

            bool applies = true;
            if (match == TakenMatch::School)
            {
                applies = (mod->m_miscvalue & mask) != 0;
            }
            else if (match == TakenMatch::Mechanic)
            {
                applies = mod->m_miscvalue > 0 && (mask & (1 << (mod->m_miscvalue - 1))) != 0;
            }

            if (applies)
            {
                multiplier *= (100.0f + mod->m_amount) / 100.0f;
            }
        }
        return multiplier;
    }

    /**
     * The product of the damage-reduction effects on `victim` that the damage-taken code puts on a hit of `procSpell`,
     * or of a melee swing with attack type `attType` when it is NULL, whose school mask is `schoolMask`: the percent
     * damage-taken auras with an amount below 0 for that school; for a spell, the mechanic ones for its mechanics and,
     * for an area spell, the area-of-effect ones (and a pet's own); for a swing or a spell of the melee or ranged
     * damage class, the melee or ranged ones. 1.0 when the victim has none.
     */
    float ReductionEffectsMultiplier(Unit const& victim, SpellEntry const* procSpell, WeaponAttackType attType,
                                     uint32 schoolMask)
    {
        float multiplier = ReductionsOf(victim.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN), schoolMask,
                                        TakenMatch::School);

        bool weaponHit = true;
        if (procSpell)
        {
            multiplier *= ReductionsOf(victim.Auras().GetAurasByType(SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT),
                                       GetAllSpellMechanicMask(procSpell), TakenMatch::Mechanic);
            if (IsAreaOfEffectSpell(procSpell))
            {
                multiplier *= ReductionsOf(victim.Auras().GetAurasByType(SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE), schoolMask,
                                           TakenMatch::School);
                if (victim.IsPet())
                {
                    multiplier *= ReductionsOf(victim.Auras().GetAurasByType(SPELL_AURA_MOD_PET_AOE_DAMAGE_AVOIDANCE),
                                               schoolMask, TakenMatch::School);
                }
            }

            uint32 const damageClass = procSpell->GetDmgClass();
            weaponHit = damageClass == SPELL_DAMAGE_CLASS_MELEE || damageClass == SPELL_DAMAGE_CLASS_RANGED;
            attType = GetWeaponAttackType(procSpell);
        }

        if (weaponHit)
        {
            AuraType const weaponTaken = attType == RANGED_ATTACK ? SPELL_AURA_MOD_RANGED_DAMAGE_TAKEN_PCT
                                                                  : SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN_PCT;
            multiplier *= ReductionsOf(victim.Auras().GetAurasByType(weaponTaken), 0, TakenMatch::Any);
        }
        return multiplier;
    }
}

/**
 * @brief Checks whether a proc aura may trigger for the current spell event context.
 *
 * @param pVictim The proc victim.
 * @param holder The aura holder being evaluated.
 * @param procSpell The spell that caused the proc event.
 * @param procFlag The proc flags for the event.
 * @param procExtra Additional proc context flags.
 * @param attType The triggering attack type.
 * @param isVictim True if the current unit is the victim side of the event.
 * @param spellProcEvent Receives the resolved proc event entry.
 * @return true if the aura should trigger; otherwise false.
 */
bool UnitAuras::IsTriggeredAtSpellProcEvent(Unit* pVictim, SpellAuraHolder* holder, SpellEntry const* procSpell, uint32 procFlag, uint32 procExtra, WeaponAttackType attType, bool isVictim, SpellProcEventEntry const*& spellProcEvent)
{
    SpellEntry const* spellProto = holder->GetSpellProto();

    // Get proc Event Entry
    spellProcEvent = sSpellMgr.GetSpellProcEvent(spellProto->ID);

    // Get EventProcFlag
    uint32 EventProcFlag;
    if (spellProcEvent && spellProcEvent->procFlags)        // if exist get custom spellProcEvent->procFlags
    {
        EventProcFlag = spellProcEvent->procFlags;
    }
    else
    {
        EventProcFlag = spellProto->GetProcFlags();         // else get from spell proto
    }
    // Continue if no trigger exist
    if (!EventProcFlag)
    {
        return false;
    }

    // Check spellProcEvent data requirements
    if (!SpellMgr::IsSpellProcEventCanTriggeredBy(spellProcEvent, EventProcFlag, procSpell, procFlag, procExtra))
    {
        return false;
    }

    // In most cases req get honor or XP from kill
    if (EventProcFlag & PROC_FLAG_KILL && m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        bool allow = m_owner.isHonorOrXPTarget(pVictim);
        // Shadow Word: Death - can trigger from every kill
        if (holder->GetId() == 32409)
        {
            allow = true;
        }
        if (!allow)
        {
            return false;
        }
    }
    // Aura added by spell can`t trigger from self (prevent drop charges/do triggers)
    // But except periodic triggers (can triggered from self)
    if (procSpell && procSpell->ID == spellProto->ID && !(EventProcFlag & PROC_FLAG_ON_TAKE_PERIODIC))
    {
        return false;
    }

    // Check if current equipment allows aura to proc
    if (!isVictim && m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        SpellEquippedItemsEntry const* eqItems = spellProto->GetSpellEquippedItems();

        if (eqItems && eqItems->EquippedItemClass == ITEM_CLASS_WEAPON)
        {
            Item* item = NULL;
            if (attType == BASE_ATTACK)
            {
                item = m_owner.GetEquippedItem(EQUIPMENT_SLOT_MAINHAND);
            }
            else if (attType == OFF_ATTACK)
            {
                item = m_owner.GetEquippedItem(EQUIPMENT_SLOT_OFFHAND);
            }
            else
            {
                item = m_owner.GetEquippedItem(EQUIPMENT_SLOT_RANGED);
            }

            if (!item || item->IsBroken() || item->GetProto()->Class != ITEM_CLASS_WEAPON || !((1<<item->GetProto()->SubClass) & eqItems->EquippedItemSubclass))
            {
                return false;
            }
        }
        else if (eqItems && eqItems->EquippedItemClass == ITEM_CLASS_ARMOR)
        {
            // Check if player is wearing shield
            Item *item = m_owner.GetEquippedItem(EQUIPMENT_SLOT_OFFHAND);
            if (!item || item->IsBroken() || !m_owner.Combat().CanUseEquippedWeapon(OFF_ATTACK) || item->GetProto()->Class != ITEM_CLASS_ARMOR || !((1<<item->GetProto()->SubClass) & eqItems->EquippedItemSubclass))
            {
                return false;
            }
        }
    }
    // Get chance from spell
    float chance = (float)spellProto->GetProcChance();
    // If in spellProcEvent exist custom chance, chance = spellProcEvent->customChance;
    if (spellProcEvent && spellProcEvent->customChance)
    {
        chance = spellProcEvent->customChance;
    }
    // If PPM exist calculate chance from PPM
    if (!isVictim && spellProcEvent && spellProcEvent->ppmRate != 0)
    {
        uint32 WeaponSpeed = m_owner.GetAttackTime(attType);
        chance = GetPPMProcChance(WeaponSpeed, spellProcEvent->ppmRate);
    }
    // Apply chance modifier aura
    if (SpellModMgr* modOwner = m_owner.GetSpellMods())
    {
        modOwner->ApplySpellMod(spellProto->ID, SPELLMOD_CHANCE_OF_SUCCESS, chance);
        modOwner->ApplySpellMod(spellProto->ID, SPELLMOD_FREQUENCY_OF_SUCCESS, chance);
    }

    return Combat::ProcChanceLands(m_owner.GetObjectGuid(), spellProto->ID, chance);
}

/**
 * @brief Handles haste-style aura procs that trigger follow-up effects.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleHasteAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 cooldown)
{
    SpellEntry const* hasteSpell = triggeredByAura->GetSpellProto();

    Item* castItem = triggeredByAura->GetCastItemGuid() ? m_owner.GetItemByGuid(triggeredByAura->GetCastItemGuid()) : NULL;

    uint32 triggered_spell_id = 0;
    Unit* target = pVictim;
    int32 basepoints0 = 0;

    switch(hasteSpell->GetSpellFamilyName())
    {
        case SPELLFAMILY_ROGUE:
        {
            HasteAuraProcContext ctx(&m_owner, pVictim, damage, triggered_spell_id, target, basepoints0);
            SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<HasteAuraProcRogueSite>(hasteSpell->ID, ctx);
            if (outcome.IsReturn())
            {
                return outcome.GetValue();
            }
            break;
        }
        default:
            break;
    }

    // processed charge only counting case
    if (!triggered_spell_id)
    {
        return SPELL_AURA_PROC_OK;
    }

    SpellEntry const* triggerEntry = sSpellStore.LookupEntry(triggered_spell_id);

    if (!triggerEntry)
    {
        sLog.outError("UnitAuras::HandleHasteAuraProc: Spell %u have nonexistent triggered spell %u", hasteSpell->ID, triggered_spell_id);
        return SPELL_AURA_PROC_FAILED;
    }

    // default case
    if (!target || (target != &m_owner && !target->IsAlive()))
    {
        return SPELL_AURA_PROC_FAILED;
    }

    if (cooldown && m_owner.GetTypeId() == TYPEID_PLAYER && (m_owner.Casting().GetSpellCooldownMgr().HasSpellCooldown(triggered_spell_id, time(NULL)) || m_owner.Casting().GetSpellCooldownMgr().HasProcCooldown(triggered_spell_id, getMSTime())))
    {
        return SPELL_AURA_PROC_FAILED;
    }

    if (basepoints0)
    {
        m_owner.CastCustomSpell(target, triggered_spell_id, &basepoints0, NULL, NULL, true, castItem, triggeredByAura);
    }
    else
    {
        m_owner.CastSpell(target, triggered_spell_id, true, castItem, triggeredByAura);
    }

    if (cooldown && m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        m_owner.Casting().GetSpellCooldownMgr().AddProcCooldown(triggered_spell_id, getMSTime(), cooldown);
    }

    return SPELL_AURA_PROC_OK;
}

SpellAuraProcResult UnitAuras::HandleSpellCritChanceAuraProc(Unit* /*pVictim*/, uint32 /*damage*/, Aura* /*triggeredByAura*/, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    if (!procSpell)
    {
        return SPELL_AURA_PROC_FAILED;
    }

    // processed charge only counting case
    return SPELL_AURA_PROC_OK;
}

/**
 * @brief Handles dummy aura procs with spell-family-specific custom logic.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleDummyAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown)
{
    SpellEntry const *dummySpell = triggeredByAura->GetSpellProto();
    SpellEffectIndex effIndex = triggeredByAura->GetEffIndex();
    SpellEffectEntry const* dummySpellEffect = dummySpell->GetSpellEffect(effIndex);
    SpellClassOptionsEntry const* dummyClassOptions = dummySpell->GetSpellClassOptions();
    SpellClassOptionsEntry const* procClassOptions = procSpell ? procSpell->GetSpellClassOptions() : NULL;
    int32  triggerAmount = triggeredByAura->GetModifier()->m_amount;

    Item* castItem = triggeredByAura->GetCastItemGuid() ? m_owner.GetItemByGuid(triggeredByAura->GetCastItemGuid()) : NULL;

    // some dummy spells have trigger spell in spell data already (from 3.0.3)
    uint32 triggered_spell_id = dummySpellEffect->EffectAura == SPELL_AURA_DUMMY ? dummySpellEffect->EffectTriggerSpell : 0;
    Unit* target = pVictim;
    int32  basepoints[MAX_EFFECT_INDEX] = {0, 0, 0};

    switch(dummySpell->GetSpellFamilyName())
    {
        case SPELLFAMILY_GENERIC:
        {
            DummyAuraProcContext ctx(&m_owner, m_owner.Casting().GetSpellCooldownMgr(), pVictim, damage, triggeredByAura, procSpell, procFlag,
                                     cooldown, dummySpell, effIndex, procClassOptions, triggerAmount, castItem,
                                     triggered_spell_id, target, basepoints);
            SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<DummyAuraProcGenericSite>(dummySpell->ID, ctx);
            if (outcome.IsReturn())
            {
                return outcome.GetValue();
            }
            break;
        }
        case SPELLFAMILY_DRUID:
        {
            DummyAuraProcContext ctx(&m_owner, m_owner.Casting().GetSpellCooldownMgr(), pVictim, damage, triggeredByAura, procSpell, procFlag,
                                     cooldown, dummySpell, effIndex, procClassOptions, triggerAmount, castItem,
                                     triggered_spell_id, target, basepoints);
            SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<DummyAuraProcDruidSite>(dummySpell->ID, ctx);
            if (outcome.IsReturn())
            {
                return outcome.GetValue();
            }
            // King of the Jungle
            if (dummySpell->SpellIconID == 2850)
            {
                switch (effIndex)
                {
                    case EFFECT_INDEX_0:    // Enrage (bear)
                    {
                        // note : aura removal is done in SpellAuraHolder::HandleSpellSpecificBoosts
                        basepoints[0] = triggerAmount;
                        triggered_spell_id = 51185;
                        break;
                    }
                    case EFFECT_INDEX_1:    // Tiger's Fury (cat)
                    {
                        basepoints[0] = triggerAmount;
                        triggered_spell_id = 51178;
                        break;
                    }
                    default:
                        return SPELL_AURA_PROC_FAILED;
                }
            }
            // Eclipse
            if (dummySpell->SpellIconID == 2856)
            {
                if (!procSpell)
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                // Wrath crit
                if (procClassOptions && procClassOptions->SpellClassMask & UI64LIT(0x0000000000000001))
                {
                    if (HasAura(48517))
                    {
                        return SPELL_AURA_PROC_FAILED;
                    }
                    if (!roll_chance_i(60))
                    {
                        return SPELL_AURA_PROC_FAILED;
                    }
                    triggered_spell_id = 48518;
                    target = &m_owner;
                    break;
                }
                // Starfire crit
                if (procClassOptions && procClassOptions->SpellClassMask & UI64LIT(0x0000000000000004))
                {
                    if (HasAura(48518))
                    {
                        return SPELL_AURA_PROC_FAILED;
                    }
                    triggered_spell_id = 48517;
                    target = &m_owner;
                    break;
                }
                return SPELL_AURA_PROC_FAILED;
            }
            // Living Seed
            else if (dummySpell->SpellIconID == 2860)
            {
                triggered_spell_id = 48504;
                basepoints[0] = triggerAmount * damage / 100;
                break;
            }
            break;
        }
        case SPELLFAMILY_ROGUE:
        {
            DummyAuraProcContext ctx(&m_owner, m_owner.Casting().GetSpellCooldownMgr(), pVictim, damage, triggeredByAura, procSpell, procFlag,
                                     cooldown, dummySpell, effIndex, procClassOptions, triggerAmount, castItem,
                                     triggered_spell_id, target, basepoints);
            SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<DummyAuraProcRogueSite>(dummySpell->ID, ctx);
            if (outcome.IsReturn())
            {
                return outcome.GetValue();
            }
            // Cut to the Chase
            if (dummySpell->SpellIconID == 2909)
            {
                // "refresh your Slice and Dice duration to its 5 combo point maximum"
                // lookup Slice and Dice
                AuraList const& sd = GetAurasByType(SPELL_AURA_MOD_MELEE_HASTE);
                for (AuraList::const_iterator itr = sd.begin(); itr != sd.end(); ++itr)
                {
                    SpellEntry const *spellProto = (*itr)->GetSpellProto();
                    SpellClassOptionsEntry const* itrClassOptions = spellProto->GetSpellClassOptions();
                    if (itrClassOptions && itrClassOptions->SpellClassSet == SPELLFAMILY_ROGUE &&
                        (itrClassOptions->SpellClassMask & UI64LIT(0x0000000000040000)))
                    {
                        (*itr)->GetHolder()->RefreshHolder();
                        return SPELL_AURA_PROC_OK;
                    }
                }
                return SPELL_AURA_PROC_FAILED;
            }
            // Deadly Brew
            if (dummySpell->SpellIconID == 2963)
            {
                triggered_spell_id = 44289;
                break;
            }
            // Quick Recovery
            if (dummySpell->SpellIconID == 2116)
            {
                if (!procSpell)
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                // energy cost save
                basepoints[0] = procSpell->GetManaCost() * triggerAmount/100;
                if (basepoints[0] <= 0)
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                target = &m_owner;
                triggered_spell_id = 31663;
                break;
            }
            break;
        }
        case SPELLFAMILY_HUNTER:
        {
            // Thrill of the Hunt
            if (dummySpell->SpellIconID == 2236)
            {
                if (!procSpell)
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                // mana cost save
                int32 mana = procSpell->GetManaCost() + procSpell->GetManaCostPercentage() * m_owner.GetCreateMana() / 100;
                basepoints[0] = mana * 40/100;
                if (basepoints[0] <= 0)
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                target = &m_owner;
                triggered_spell_id = 34720;
                break;
            }
            // Hunting Party
            if (dummySpell->SpellIconID == 3406)
            {
                triggered_spell_id = 57669;
                target = &m_owner;
                break;
            }
            // Lock and Load
            if (dummySpell->SpellIconID == 3579)
            {
                // Proc only from periodic (from trap activation proc another aura of this spell)
                if (!(procFlag & PROC_FLAG_ON_DO_PERIODIC) || !roll_chance_i(triggerAmount))
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                triggered_spell_id = 56453;
                target = &m_owner;
                break;
            }
            // Rapid Recuperation
            if (dummySpell->SpellIconID == 3560)
            {
                // This effect only from Rapid Killing (mana regen)
                if (!(procClassOptions && procClassOptions->SpellClassMask & UI64LIT(0x0100000000000000)))
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                target = &m_owner;

                if (uint32 rapidRecuperation = GetRapidRecuperationProcSpell(dummySpell->ID))
                {
                    triggered_spell_id = rapidRecuperation;
                }
                break;
            }
            // Glyph of Mend Pet
            if (dummySpell->ID == 57870)
            {
                pVictim->CastSpell(pVictim, 57894, true, NULL, NULL, m_owner.GetObjectGuid());
                return SPELL_AURA_PROC_OK;
            }
            // Misdirection
            else if (dummySpell->ID == 34477)
            {
                triggered_spell_id = 35079;                 // 4 sec buff on self
                target = &m_owner;
                break;
            }
            // Wild Quiver (Marksmanship Hunter mastery — spell 76659).
            // Procs from auto-shot (PROC_FLAG_SUCCESSFUL_RANGED_HIT
            // carried on the auto-repeat spell's DBC) and triggers
            // 76663 for an extra ranged hit with its own weapon-damage
            // formula. Proc chance is the mastery-scaled aura amount
            // written by Player::UpdateMasteryAuras
            // on EFFECT_0, matching TC-Preservation's spell_hun_wild_-
            // quiver at scripts/Spells/spell_hunter.cpp:893 which hooks
            // EFFECT_0 only. EFFECT_INDEX_0 gate prevents double-firing
            // if the DBC carries additional SPELL_AURA_DUMMY effects
            // (Main Gauche pattern). A CanProcFrom bypass for 76659 is
            // added in UnitAuras::ProcDamageAndSpellFor because auto-shot
            // passes procSpell=m_spellInfo (non-NULL), so the upstream
            // mask check would otherwise drop the proc.
            if (dummySpell->ID == 76659)
            {
                if (effIndex != EFFECT_INDEX_0)
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                if (!roll_chance_i(triggerAmount))
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                triggered_spell_id = 76663;
                target = pVictim;
                break;
            }
            break;
        }
        case SPELLFAMILY_PALADIN:
        {
            DummyAuraProcContext ctx(&m_owner, m_owner.Casting().GetSpellCooldownMgr(), pVictim, damage, triggeredByAura, procSpell, procFlag,
                                     cooldown, dummySpell, effIndex, procClassOptions, triggerAmount, castItem,
                                     triggered_spell_id, target, basepoints);
            SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<DummyAuraProcPaladinSite>(dummySpell->ID, ctx);
            if (outcome.IsReturn())
            {
                return outcome.GetValue();
            }
            break;
        }
        case SPELLFAMILY_DEATHKNIGHT:
        {
            // Butchery
            if (dummySpell->SpellIconID == 2664)
            {
                basepoints[0] = triggerAmount;
                triggered_spell_id = 50163;
                target = &m_owner;
                break;
            }
            // Dancing Rune Weapon
            if (dummySpell->ID == 49028)
            {
                // 1 dummy aura for dismiss rune blade
                if (effIndex != EFFECT_INDEX_2)
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                // TODO: wite script for this "fights on its own, doing the same attacks"
                // NOTE: Trigger here on every attack and spell cast
                return SPELL_AURA_PROC_FAILED;
            }
            // Mark of Blood
            if (dummySpell->ID == 49005)
            {
                // TODO: need more info (cooldowns/PPM)
                triggered_spell_id = 61607;
                break;
            }
            // Vendetta
            if (dummyClassOptions && dummyClassOptions->SpellClassMask & UI64LIT(0x0000000000010000))
            {
                basepoints[0] = triggerAmount * m_owner.GetMaxHealth() / 100;
                triggered_spell_id = 50181;
                target = &m_owner;
                break;
            }
            // Necrosis
            if (dummySpell->SpellIconID == 2709)
            {
                // only melee auto attack affected and Rune Strike
                if (procSpell && procSpell->ID != 56815)
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                basepoints[0] = triggerAmount * damage / 100;
                triggered_spell_id = 51460;
                break;
            }
            // Threat of Thassarian
            if (dummySpell->SpellIconID == 2023)
            {
                // Must Dual Wield
                if (!procSpell || !m_owner.Combat().haveOffhandWeapon())
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                // Chance as basepoints for dummy aura
                if (!roll_chance_i(triggerAmount))
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                uint32 offHand = GetThreatOfThassarianOffHandSpell(procSpell->ID);
                if (!offHand)
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                triggered_spell_id = offHand;
                break;
            }
            // Runic Power Back on Snare/Root
            if (dummySpell->ID == 61257)
            {
                // only for spells and hit/crit (trigger start always) and not start from self casted spells
                if (procSpell == 0 || !(procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) || &m_owner == pVictim)
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                // Need snare or root mechanic
                if (!(GetAllSpellMechanicMask(procSpell) & IMMUNE_TO_ROOT_AND_SNARE_MASK))
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                triggered_spell_id = 61258;
                target = &m_owner;
                break;
            }
            // Wandering Plague
            if (dummySpell->SpellIconID == 1614)
            {
                if (!roll_chance_f(m_owner.Combat().GetUnitCriticalChance(BASE_ATTACK, pVictim)))
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                basepoints[0] = triggerAmount * damage / 100;
                triggered_spell_id = 50526;
                break;
            }
            // Blood-Caked Blade
            if (dummySpell->SpellIconID == 138)
            {
                // only main hand melee auto attack affected and Rune Strike
                if ((procFlag & PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) || (procSpell && procSpell->ID != 56815))
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                // triggered_spell_id in spell data
                break;
            }
            break;
        }
        default:
            break;
    }

    // processed charge only counting case
    if (!triggered_spell_id)
    {
        return SPELL_AURA_PROC_OK;
    }

    SpellEntry const* triggerEntry = sSpellStore.LookupEntry(triggered_spell_id);

    if (!triggerEntry)
    {
        sLog.outError("UnitAuras::HandleDummyAuraProc: Spell %u have nonexistent triggered spell %u", dummySpell->ID, triggered_spell_id);
        return SPELL_AURA_PROC_FAILED;
    }

    // default case
    if (!target || (target != &m_owner && !target->IsAlive()))
    {
        return SPELL_AURA_PROC_FAILED;
    }

    if (cooldown && m_owner.GetTypeId() == TYPEID_PLAYER && (m_owner.Casting().GetSpellCooldownMgr().HasSpellCooldown(triggered_spell_id, time(NULL)) || m_owner.Casting().GetSpellCooldownMgr().HasProcCooldown(triggered_spell_id, getMSTime())))
    {
        return SPELL_AURA_PROC_FAILED;
    }

    if (basepoints[EFFECT_INDEX_0] || basepoints[EFFECT_INDEX_1] || basepoints[EFFECT_INDEX_2])
        m_owner.CastCustomSpell(target, triggered_spell_id,
                        basepoints[EFFECT_INDEX_0] ? &basepoints[EFFECT_INDEX_0] : NULL,
                        basepoints[EFFECT_INDEX_1] ? &basepoints[EFFECT_INDEX_1] : NULL,
                        basepoints[EFFECT_INDEX_2] ? &basepoints[EFFECT_INDEX_2] : NULL,
                        true, castItem, triggeredByAura);
    else
    {
        m_owner.CastSpell(target, triggered_spell_id, true, castItem, triggeredByAura);
    }

    if (cooldown && m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        m_owner.Casting().GetSpellCooldownMgr().AddProcCooldown(triggered_spell_id, getMSTime(), cooldown);
    }

    return SPELL_AURA_PROC_OK;
}

/**
 * @brief Handles proc-trigger-spell auras and resolves their triggered casts.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleProcTriggerSpellAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlags, uint32 procEx, uint32 cooldown)
{
    // Get triggered aura spell info
    SpellEntry const* auraSpellInfo = triggeredByAura->GetSpellProto();
    SpellClassOptionsEntry const* procClassOptions = procSpell ? procSpell->GetSpellClassOptions() : NULL;

    // Basepoints of trigger aura
    int32 triggerAmount = triggeredByAura->GetModifier()->m_amount;

    // Set trigger spell id, target, custom basepoints
    SpellEffectEntry const* spellEffect = auraSpellInfo->GetSpellEffect(triggeredByAura->GetEffIndex());
    uint32 trigger_spell_id = spellEffect ? spellEffect->EffectTriggerSpell : 0;
    Unit*  target = NULL;
    int32  basepoints[MAX_EFFECT_INDEX] = {0, 0, 0};

    if (triggeredByAura->GetModifier()->m_auraname == SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE)
    {
        basepoints[0] = triggerAmount;
    }

    Item* castItem = triggeredByAura->GetCastItemGuid() ? m_owner.GetItemByGuid(triggeredByAura->GetCastItemGuid()) : NULL;

    // Try handle unknown trigger spells
    // Custom requirements (not listed in procEx) Warning! damage dealing after this
    // Custom triggered spells
    switch (auraSpellInfo->GetSpellFamilyName())
    {
        case SPELLFAMILY_GENERIC:
        {
            ProcTriggerSpellAuraProcContext ctx(&m_owner, pVictim, damage, triggeredByAura, procSpell, procFlags, procEx,
                                                auraSpellInfo, procClassOptions, triggerAmount, trigger_spell_id,
                                                target, basepoints, castItem);
            SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<ProcTriggerSpellAuraProcGenericSite>(auraSpellInfo->ID, ctx);
            if (outcome.IsReturn())
            {
                return outcome.GetValue();
            }
            break;
        }
        case SPELLFAMILY_DRUID:
        {
            // Druid Forms Trinket
            if (auraSpellInfo->ID == 37336)
            {
                switch (m_owner.GetShapeshiftForm())
                {
                    case FORM_NONE:     trigger_spell_id = 37344; break;
                    case FORM_CAT:      trigger_spell_id = 37341; break;
                    case FORM_BEAR:     trigger_spell_id = 37340; break;
                    case FORM_TREE:     trigger_spell_id = 37342; break;
                    case FORM_MOONKIN:  trigger_spell_id = 37343; break;
                    default:
                        return SPELL_AURA_PROC_FAILED;
                }
            }
            // Druid T9 Feral Relic (Lacerate, Swipe, Mangle, and Shred)
            else if (auraSpellInfo->ID == 67353)
            {
                switch (m_owner.GetShapeshiftForm())
                {
                    case FORM_CAT:      trigger_spell_id = 67355; break;
                    case FORM_BEAR:     trigger_spell_id = 67354; break;
                    default:
                        return SPELL_AURA_PROC_FAILED;
                }
            }
            break;
        }
        case SPELLFAMILY_ROGUE:
        {
            if (auraSpellInfo->SpellIconID == 2260)         // Combat Potency
            {
                if (!(procFlags & PROC_FLAG_SUCCESSFUL_OFFHAND_HIT))
                {
                    return SPELL_AURA_PROC_FAILED;
                }
            }

            break;
        }
        case SPELLFAMILY_HUNTER:
        {
            // Piercing Shots
            if (auraSpellInfo->SpellIconID == 3247 && auraSpellInfo->SpellVisualID[0] == 0)
            {
                basepoints[0] = damage * triggerAmount / 100 / 8;
                trigger_spell_id = 63468;
                target = pVictim;
            }
            // Rapid Recuperation
            else if (auraSpellInfo->ID == 53228 || auraSpellInfo->ID == 53232)
            {
                // This effect only from Rapid Fire (ability cast)
                if (!(procClassOptions && procClassOptions->SpellClassMask & UI64LIT(0x0000000000000020)))
                {
                    return SPELL_AURA_PROC_FAILED;
                }
            }
            // Lock and Load
            else if (auraSpellInfo->SpellIconID == 3579)
            {
                // Check for Lock and Load Marker
                if (HasAura(67544))
                {
                    return SPELL_AURA_PROC_FAILED;
                }
            }
            // Item - Hunter T9 4P Bonus
            else if (auraSpellInfo->ID == 67151)
            {
                trigger_spell_id = 68130;
                break;
            }
            break;
        }
        case SPELLFAMILY_PALADIN:
        {
            /*
            // Blessed Life
            if (auraSpellInfo->SpellIconID == 2137)
            {
                switch (auraSpellInfo->Id)
                {
                    case 31828:                         // Rank 1
                    case 31829:                         // Rank 2
                    case 31830:                         // Rank 3
                        break;
                    default:
                        sLog.outError("UnitAuras::HandleProcTriggerSpellAuraProc: Spell %u miss posibly Blessed Life", auraSpellInfo->Id);
                        return SPELL_AURA_PROC_FAILED;
                }
            }
            */
            // Healing Discount
            if (auraSpellInfo->ID == 37705)
            {
                trigger_spell_id = 37706;
                target = &m_owner;
            }
            // Soul Preserver
            if (auraSpellInfo->ID == 60510)
            {
                trigger_spell_id = 60515;
                target = &m_owner;
            }
            // Illumination
            else if (auraSpellInfo->SpellIconID == 241)
            {
                if (!procSpell)
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                // procspell is triggered spell but we need mana cost of original casted spell
                uint32 originalSpellId = procSpell->ID;
                // Holy Shock heal
                if (procClassOptions && procClassOptions->SpellClassMask & UI64LIT(0x0001000000000000))
                {
                    uint32 holyShock = GetHolyShockOfHeal(procSpell->ID);
                    if (!holyShock)
                    {
                        sLog.outError("UnitAuras::HandleProcTriggerSpellAuraProc: Spell %u not handled in HShock", procSpell->ID);
                        return SPELL_AURA_PROC_FAILED;
                    }
                    originalSpellId = holyShock;
                }
                SpellEntry const* originalSpell = sSpellStore.LookupEntry(originalSpellId);
                if (!originalSpell)
                {
                    sLog.outError("UnitAuras::HandleProcTriggerSpellAuraProc: Spell %u unknown but selected as original in Illu", originalSpellId);
                    return SPELL_AURA_PROC_FAILED;
                }
                // percent stored in effect 1 (class scripts) base points
                int32 cost = originalSpell->GetManaCost() + originalSpell->GetManaCostPercentage() * m_owner.GetCreateMana() / 100;
                basepoints[0] = cost*auraSpellInfo->CalculateSimpleValue(EFFECT_INDEX_1)/100;
                trigger_spell_id = 20272;
                target = &m_owner;
            }
            // Lightning Capacitor
            else if (auraSpellInfo->ID == 37657)
            {
                if (!pVictim || !pVictim->IsAlive())
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                // stacking
                m_owner.CastSpell(&m_owner, 37658, true, NULL, triggeredByAura);

                Aura* dummy = GetDummyAura(37658);
                // release at 3 aura in stack (cont contain in basepoint of trigger aura)
                if (!dummy || dummy->GetStackAmount() < uint32(triggerAmount))
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                RemoveAurasDueToSpell(37658);
                trigger_spell_id = 37661;
                target = pVictim;
            }
            // Bonus Healing (Crystal Spire of Karabor mace)
            else if (auraSpellInfo->ID == 40971)
            {
                // If your target is below $s1% health
                if (pVictim->GetHealth() > pVictim->GetMaxHealth() * triggerAmount / 100)
                {
                    return SPELL_AURA_PROC_FAILED;
                }
            }
            // Thunder Capacitor
            else if (auraSpellInfo->ID == 54841)
            {
                if (!pVictim || !pVictim->IsAlive())
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                // stacking
                m_owner.CastSpell(&m_owner, 54842, true, NULL, triggeredByAura);

                // counting
                Aura* dummy = GetDummyAura(54842);
                // release at 3 aura in stack (cont contain in basepoint of trigger aura)
                if (!dummy || dummy->GetStackAmount() < uint32(triggerAmount))
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                RemoveAurasDueToSpell(54842);
                trigger_spell_id = 54843;
                target = pVictim;
            }
            // Item - Coliseum 25 Normal and Heroic Caster Trinket
            else if (auraSpellInfo->ID == 67712 || auraSpellInfo->ID == 67758)
            {
                if (!pVictim || !pVictim->IsAlive())
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                uint32 castSpell = auraSpellInfo->ID == 67758 ? 67759 : 67713;

                // stacking
                m_owner.CastSpell(&m_owner, castSpell, true, NULL, triggeredByAura);

                // counting
                Aura* dummy = GetDummyAura(castSpell);

                // release at 3 aura in stack (count contained in basepoint of trigger aura)
                if (!dummy || dummy->GetStackAmount() < uint32(triggerAmount))
                {
                    return SPELL_AURA_PROC_FAILED;
                }

                RemoveAurasDueToSpell(castSpell);
                trigger_spell_id = castSpell + 1;
                target = pVictim;
                break;
            }
            break;
        }
        case SPELLFAMILY_DEATHKNIGHT:
        {
            // Acclimation
            if (auraSpellInfo->SpellIconID == 1930)
            {
                if (!procSpell)
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                switch (GetFirstSchoolInMask(GetSpellSchoolMask(procSpell)))
                {
                    case SPELL_SCHOOL_NORMAL:
                        return SPELL_AURA_PROC_FAILED;      // ignore
                    case SPELL_SCHOOL_HOLY:   trigger_spell_id = 50490; break;
                    case SPELL_SCHOOL_FIRE:   trigger_spell_id = 50362; break;
                    case SPELL_SCHOOL_NATURE: trigger_spell_id = 50488; break;
                    case SPELL_SCHOOL_FROST:  trigger_spell_id = 50485; break;
                    case SPELL_SCHOOL_SHADOW: trigger_spell_id = 50489; break;
                    case SPELL_SCHOOL_ARCANE: trigger_spell_id = 50486; break;
                    default:
                        return SPELL_AURA_PROC_FAILED;
                }
            }
            // Blade Barrier
            else if (auraSpellInfo->SpellIconID == 85)
            {
                if (m_owner.GetTypeId() != TYPEID_PLAYER || m_owner.getClass() != CLASS_DEATH_KNIGHT ||
                        !m_owner.IsBaseRuneSlotsOnCooldown(RUNE_BLOOD))
                    return SPELL_AURA_PROC_FAILED;
            }
            // Improved Blood Presence
            else if (auraSpellInfo->ID == 63611)
            {
                if (m_owner.GetTypeId() != TYPEID_PLAYER || !m_owner.isHonorOrXPTarget(pVictim) || !damage)
                {
                    return SPELL_AURA_PROC_FAILED;
                }
                basepoints[0] = triggerAmount * damage / 100;
                trigger_spell_id = 50475;
            }
            break;
        }
        default:
            break;
    }

    // All ok. Check current trigger spell
    SpellEntry const* triggerEntry = sSpellStore.LookupEntry(trigger_spell_id);
    if (!triggerEntry)
    {
        // Not cast unknown spell
        // sLog.outError("UnitAuras::HandleProcTriggerSpellAuraProc: Spell %u have 0 in EffectTriggered[%d], not handled custom case?",auraSpellInfo->Id,triggeredByAura->GetEffIndex());
        return SPELL_AURA_PROC_FAILED;
    }

    // not allow proc extra attack spell at extra attack
    if (m_owner.Combat().m_extraAttacks && IsSpellHaveEffect(triggerEntry, SPELL_EFFECT_ADD_EXTRA_ATTACKS))
    {
        return SPELL_AURA_PROC_FAILED;
    }

    // Custom basepoints/target for exist spell
    // dummy basepoints or other customs
    ProcTriggerSpellAuraProcContext ctx(&m_owner, pVictim, damage, triggeredByAura, procSpell, procFlags, procEx,
                                        auraSpellInfo, procClassOptions, triggerAmount, trigger_spell_id, target,
                                        basepoints, castItem);
    SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<ProcTriggerSpellAuraProcTriggeredSite>(trigger_spell_id, ctx);
    if (outcome.IsReturn())
    {
        return outcome.GetValue();
    }

    if (cooldown && m_owner.GetTypeId() == TYPEID_PLAYER && (m_owner.Casting().GetSpellCooldownMgr().HasSpellCooldown(trigger_spell_id, time(NULL)) || m_owner.Casting().GetSpellCooldownMgr().HasProcCooldown(trigger_spell_id, getMSTime())))
    {
        return SPELL_AURA_PROC_FAILED;
    }

    // try detect target manually if not set
    if (target == NULL)
    {
        target = !(procFlags & PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL) && IsPositiveSpell(trigger_spell_id) ? &m_owner : pVictim;
    }

    // default case
    if (!target || (target != &m_owner && !target->IsAlive()))
    {
        return SPELL_AURA_PROC_FAILED;
    }

    if (basepoints[EFFECT_INDEX_0] || basepoints[EFFECT_INDEX_1] || basepoints[EFFECT_INDEX_2])
        m_owner.CastCustomSpell(target, trigger_spell_id,
                        basepoints[EFFECT_INDEX_0] ? &basepoints[EFFECT_INDEX_0] : NULL,
                        basepoints[EFFECT_INDEX_1] ? &basepoints[EFFECT_INDEX_1] : NULL,
                        basepoints[EFFECT_INDEX_2] ? &basepoints[EFFECT_INDEX_2] : NULL,
                        true, castItem, triggeredByAura);
    else
    {
        m_owner.CastSpell(target, trigger_spell_id, true, castItem, triggeredByAura);
    }

    if (cooldown && m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        m_owner.Casting().GetSpellCooldownMgr().AddProcCooldown(trigger_spell_id, getMSTime(), cooldown);
    }

    return SPELL_AURA_PROC_OK;
}

/**
 * @brief Handles damage-trigger proc auras that deal direct spell damage.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleProcTriggerDamageAuraProc(Unit* pVictim, uint32 /*damage*/, Aura* triggeredByAura, SpellEntry const* /*procSpell*/, uint32 /*procFlags*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    SpellEntry const* spellInfo = triggeredByAura->GetSpellProto();
    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "ProcDamageAndSpell: doing %u damage from spell id %u (triggered by auratype %u of spell %u)",
                     triggeredByAura->GetModifier()->m_amount, spellInfo->ID, triggeredByAura->GetModifier()->m_auraname, triggeredByAura->GetId());
    SpellNonMeleeDamage damageInfo(&m_owner, pVictim, spellInfo->ID, SpellSchoolMask(spellInfo->SchoolMask));
    m_owner.Combat().CalculateSpellDamage(&damageInfo, triggeredByAura->GetModifier()->m_amount, spellInfo);
    damageInfo.target->Combat().CalculateAbsorbResistBlock(&m_owner, &damageInfo, spellInfo);
    m_owner.Combat().DealDamageMods(damageInfo.target, damageInfo.damage, &damageInfo.absorb);
    m_owner.Combat().SendSpellNonMeleeDamageLog(&damageInfo);
    m_owner.Combat().DealSpellDamage(&damageInfo, true);
    return SPELL_AURA_PROC_OK;
}

/**
 * @brief Handles override-class-script aura procs with script-id-specific behavior.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleOverrideClassScriptAuraProc(Unit* pVictim, uint32 /*damage*/, Aura* triggeredByAura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/ , uint32 cooldown)
{
    int32 scriptId = triggeredByAura->GetModifier()->m_miscvalue;

    if (!pVictim || !pVictim->IsAlive())
    {
        return SPELL_AURA_PROC_FAILED;
    }

    Item* castItem = triggeredByAura->GetCastItemGuid() ? m_owner.GetItemByGuid(triggeredByAura->GetCastItemGuid()) : NULL;

    // Basepoints of trigger aura
    int32 triggerAmount = triggeredByAura->GetModifier()->m_amount;

    uint32 triggered_spell_id = 0;

    switch (scriptId)
    {
        case 4086:                                          // Improved Mend Pet (Rank 1)
        case 4087:                                          // Improved Mend Pet (Rank 2)
        {
            if (!roll_chance_i(triggerAmount))
            {
                return SPELL_AURA_PROC_FAILED;
            }

            triggered_spell_id = 24406;
            break;
        }
        case 4533:                                          // Dreamwalker Raiment 2 pieces bonus
        {
            // Chance 50%
            if (!roll_chance_i(50))
            {
                return SPELL_AURA_PROC_FAILED;
            }

            switch (pVictim->GetPowerType())
            {
                case POWER_MANA:   triggered_spell_id = 28722; break;
                case POWER_RAGE:   triggered_spell_id = 28723; break;
                case POWER_ENERGY: triggered_spell_id = 28724; break;
                default:
                    return SPELL_AURA_PROC_FAILED;
            }
            break;
        }
        case 4537:                                          // Dreamwalker Raiment 6 pieces bonus
            triggered_spell_id = 28750;                     // Blessing of the Claw
            break;
        case 5497:                                          // Improved Mana Gems (Serpent-Coil Braid)
            triggered_spell_id = 37445;                     // Mana Surge
            break;
        case 7010:                                          // Revitalize (rank 1)
        case 7011:                                          // Revitalize (rank 2)
        case 7012:                                          // Revitalize (rank 3)
        {
            if (!roll_chance_i(triggerAmount))
            {
                return SPELL_AURA_PROC_FAILED;
            }

            switch (pVictim->GetPowerType())
            {
                case POWER_MANA:        triggered_spell_id = 48542; break;
                case POWER_RAGE:        triggered_spell_id = 48541; break;
                case POWER_ENERGY:      triggered_spell_id = 48540; break;
                case POWER_RUNIC_POWER: triggered_spell_id = 48543; break;
                default: return SPELL_AURA_PROC_FAILED;
            }
            break;
        }
    }

    // not processed
    if (!triggered_spell_id)
    {
        return SPELL_AURA_PROC_FAILED;
    }

    // standard non-dummy case
    SpellEntry const* triggerEntry = sSpellStore.LookupEntry(triggered_spell_id);

    if (!triggerEntry)
    {
        sLog.outError("UnitAuras::HandleOverrideClassScriptAuraProc: Spell %u triggering for class script id %u", triggered_spell_id, scriptId);
        return SPELL_AURA_PROC_FAILED;
    }

    if (cooldown && m_owner.GetTypeId() == TYPEID_PLAYER && (m_owner.Casting().GetSpellCooldownMgr().HasSpellCooldown(triggered_spell_id, time(NULL)) || m_owner.Casting().GetSpellCooldownMgr().HasProcCooldown(triggered_spell_id, getMSTime())))
    {
        return SPELL_AURA_PROC_FAILED;
    }

    m_owner.CastSpell(pVictim, triggered_spell_id, true, castItem, triggeredByAura);

    if (cooldown && m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        m_owner.Casting().GetSpellCooldownMgr().AddProcCooldown(triggered_spell_id, getMSTime(), cooldown);
    }

    return SPELL_AURA_PROC_OK;
}

/**
 * @brief Handles casting-speed proc auras that require a non-instant trigger spell.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleModCastingSpeedNotStackAuraProc(Unit* /*pVictim*/, uint32 /*damage*/, Aura* /*triggeredByAura*/, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    // Skip melee hits or instant cast spells
    return !(procSpell == NULL || GetSpellCastTime(procSpell) == 0) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;
}

/**
 * @brief Handles school-reflect proc auras when the trigger spell matches the reflected school.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleReflectSpellsSchoolAuraProc(Unit* /*pVictim*/, uint32 /*damage*/, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    // Skip Melee hits and spells ws wrong school
    return !(procSpell == NULL || (triggeredByAura->GetModifier()->m_miscvalue & procSpell->SchoolMask) == 0) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;
}

/**
 * @brief Handles power-cost proc auras when the trigger spell has matching school and cost.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleModPowerCostSchoolAuraProc(Unit* /*pVictim*/, uint32 /*damage*/, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    // Skip melee hits and spells ws wrong school or zero cost
    return !(procSpell == NULL ||
            (procSpell->GetManaCost() == 0 && procSpell->GetManaCostPercentage() == 0) || // Cost check
            (triggeredByAura->GetModifier()->m_miscvalue & procSpell->SchoolMask) == 0) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;  // School check
}

/**
 * @brief Handles mechanic-immunity resistance procs for matching spell mechanics.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleMechanicImmuneResistanceAuraProc(Unit* /*pVictim*/, uint32 /*damage*/, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    // Compare mechanic
   return !(procSpell==NULL || int32(procSpell->GetMechanic()) != triggeredByAura->GetModifier()->m_miscvalue)
       ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;
}

SpellAuraProcResult UnitAuras::HandleModDamageFromCasterAuraProc(Unit* pVictim, uint32 /*damage*/, Aura* triggeredByAura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    // Compare casters
    return triggeredByAura->GetCasterGuid() == pVictim->GetObjectGuid() ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;
}

SpellAuraProcResult UnitAuras::HandleAddFlatModifierAuraProc(Unit* pVictim, uint32 /*damage*/, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    SpellEntry const* spellInfo = triggeredByAura->GetSpellProto();

    if (spellInfo->ID == 53695 || spellInfo->ID == 53696)   // Judgements of the Just
    {
        if (!procSpell)
        {
            return SPELL_AURA_PROC_FAILED;
        }

        if (GetSpellSpecific(procSpell->ID) != SPELL_JUDGEMENT)
        {
            return SPELL_AURA_PROC_FAILED;
        }

        // 68055's slow is 0 in the data: the talent's own flat modifier on it (effect 0) gives the -10 or -20; a
        // custom amount of the talent's would count it twice
        m_owner.CastSpell(pVictim, 68055, true, NULL, triggeredByAura);
    }

    return SPELL_AURA_PROC_OK;
}

SpellAuraProcResult UnitAuras::HandleAddPctModifierAuraProc(Unit* /*pVictim*/, uint32 /*damage*/, Aura* /*triggeredByAura*/, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    return SPELL_AURA_PROC_OK;
}

SpellAuraProcResult UnitAuras::HandleModDamagePercentDoneAuraProc(Unit* /*pVictim*/, uint32 /*damage*/, Aura* triggeredByAura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 cooldown)
{
    SpellEntry const* spellInfo = triggeredByAura->GetSpellProto();
    Item* castItem = triggeredByAura->GetCastItemGuid() ? m_owner.GetItemByGuid(triggeredByAura->GetCastItemGuid()) : NULL;

    // Aspect of the Viper
    SpellClassOptionsEntry const* classOptions = spellInfo->GetSpellClassOptions();
    if (classOptions && classOptions->SpellClassSet == SPELLFAMILY_HUNTER && classOptions->SpellClassMask & UI64LIT(0x4000000000000))
    {
        uint32 maxmana = m_owner.GetMaxPower(POWER_MANA);
        int32 bp = int32(maxmana * m_owner.GetAttackTime(RANGED_ATTACK) / 1000.0f / 100.0f);

        if (cooldown && m_owner.GetTypeId() == TYPEID_PLAYER && (m_owner.Casting().GetSpellCooldownMgr().HasSpellCooldown(34075, time(NULL)) || m_owner.Casting().GetSpellCooldownMgr().HasProcCooldown(34075, getMSTime())))
        {
            return SPELL_AURA_PROC_FAILED;
        }

        m_owner.CastCustomSpell(&m_owner, 34075, &bp, NULL, NULL, true, castItem, triggeredByAura);
    }

    return SPELL_AURA_PROC_OK;
}

SpellAuraProcResult UnitAuras::HandleModRating(Unit* /*pVictim*/, uint32 /*damage*/, Aura* triggeredByAura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    SpellEntry const* spellInfo = triggeredByAura->GetSpellProto();

    if (spellInfo->ID == 71564)                             // Deadly Precision
    {
        // Remove only single aura from stack
        if (triggeredByAura->GetStackAmount() > 1 && !triggeredByAura->GetHolder()->ModStackAmount(-1))
        {
            return SPELL_AURA_PROC_CANT_TRIGGER;
        }
    }

    return SPELL_AURA_PROC_OK;
}

SpellAuraProcResult UnitAuras::HandleSpellMagnetAuraProc(Unit* /*pVictim*/, uint32 damage, Aura* triggeredByAura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    if (triggeredByAura->GetId() == 8178)                   // Grounding Totem Effect
    {
        // for spells that doesn't do damage but need to destroy totem anyway
        if ((!damage || damage < m_owner.GetHealth()) && m_owner.IsTotem())
        {
            m_owner.Combat().DealDamage(&m_owner, m_owner.GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
            return SPELL_AURA_PROC_OK;
        }
    }
    return SPELL_AURA_PROC_OK;
}

/**
 * @brief Handles resistance-related proc auras with spell-specific damage checks.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleModResistanceAuraProc(Unit* /*pVictim*/, uint32 damage, Aura* triggeredByAura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    SpellEntry const* spellInfo = triggeredByAura->GetSpellProto();

    // Inner Fire
    if (spellInfo->IsFitToFamily(SPELLFAMILY_PRIEST, UI64LIT(0x0000000000002)))
    {
        // only at real damage
        if (!damage)
        {
            return SPELL_AURA_PROC_FAILED;
        }
    }

    return SPELL_AURA_PROC_OK;
}

/**
 * @brief Handles procs that remove an aura on incoming damage. A fear, a root, a pacify-silence and a stun that
 *        CountsPreventedDamage selects (Ring of Frost's freeze) are removed by a chance that grows with `damage`,
 *        which for them is the ThresholdDamage the proc loop counts (BreakOnDamageChance: the damage over 8% of the
 *        holder's maximum health, none in the first 0.5 s); any other confuse or stun by each hit
 *        BreaksOnDamageProc accepts (Polymorph, Wyvern Sting). The holder is removed in AURA_REMOVE_BY_DAMAGE.
 *
 * @return SpellAuraProcResult The proc handling result. A confuse or a stun that stays without a roll answers OK, as an
 *         aura type with no proc handler does, so a holder with charges still spends one.
 */
SpellAuraProcResult UnitAuras::HandleRemoveByDamageProc(Unit* /*pVictim*/, uint32 damage, Aura* triggeredByAura,
                                                   SpellEntry const* procSpell, uint32 procFlag, uint32 /*procEx*/,
                                                   uint32 /*cooldown*/)
{
    AuraType const type = triggeredByAura->GetModifier()->m_auraname;
    SpellEntry const* spellInfo = triggeredByAura->GetSpellProto();
    uint32 const charges = triggeredByAura->GetHolder()->GetAuraCharges();
    if (CountsPreventedDamage(type, spellInfo->GetAuraInterruptFlags(), charges))
    {
        // the chance to remove the aura: the hit's counted damage over 8% of the holder's maximum health, and none
        // in the first half second after the aura landed (the retail 4.3.4 sniff, build 15595); a permanent holder is
        // past it
        int32 const maxDuration = triggeredByAura->GetAuraMaxDuration();
        int32 const age = maxDuration > 0 ? maxDuration - triggeredByAura->GetAuraDuration() : kBreakWindowMs;
        float const chance = BreakOnDamageChance(damage, m_owner.GetMaxHealth(), age);
        if (!Combat::ProcChanceLands(m_owner.GetObjectGuid(), spellInfo->ID, chance))
        {
            return SPELL_AURA_PROC_FAILED;
        }
    }
    else if (!BreaksOnDamageProc(damage, (procFlag & PROC_FLAG_TAKEN_ANY_DAMAGE) != 0, charges,
                                 procSpell && procSpell->ID == spellInfo->ID, procSpell ? procSpell->AttributesExD : 0,
                                 spellInfo->GetAuraInterruptFlags(), type))
    {
        return SPELL_AURA_PROC_OK;
    }

    triggeredByAura->SetInUse(true);
    RemoveSpellAuraHolder(triggeredByAura->GetHolder(), AURA_REMOVE_BY_DAMAGE);
    triggeredByAura->SetInUse(false);
    return SPELL_AURA_PROC_OK;
}

/**
 * @brief Handles invisibility-related procs that break invisibility auras.
 *
 * @return SpellAuraProcResult The proc handling result.
 */
SpellAuraProcResult UnitAuras::HandleInvisibilityAuraProc(Unit* /*pVictim*/, uint32 /*damage*/, Aura* triggeredByAura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
{
    if (triggeredByAura->GetSpellProto()->HasAttribute(SPELL_ATTR_PASSIVE) || triggeredByAura->GetSpellProto()->HasAttribute(SPELL_ATTR_NEGATIVE))
    {
        return SPELL_AURA_PROC_FAILED;
    }

    RemoveAurasDueToSpell(triggeredByAura->GetId());
    return SPELL_AURA_PROC_OK;
}

/**
 * @brief Triggers proc handlers for attacker and victim damage events.
 *
 * @param pVictim The victim involved in the event.
 * @param procAttacker The attacker proc flag mask.
 * @param procVictim The victim proc flag mask.
 * @param procExtra Extra proc flags.
 * @param amount The event amount.
 * @param attType The attack type.
 * @param procSpell The spell responsible for the event, if any.
 * @param absorb The part of the hit's damage the victim's absorbs took.
 * @param healBeforeTaken A direct heal's points after crit, before the healed unit's taken modifiers.
 */
void UnitAuras::ProcDamageAndSpell(Unit* pVictim, uint32 procAttacker, uint32 procVictim, uint32 procExtra, uint32 amount,
                              WeaponAttackType attType, SpellEntry const* procSpell, uint32 absorb, uint32 healBeforeTaken)
{
    // Not much to do if no flags are set.
    if (procAttacker)
    {
        ProcDamageAndSpellFor(false, pVictim, procAttacker, procExtra, attType, procSpell, amount, absorb, healBeforeTaken);
    }
    // Now go on with a victim's events'n'auras
    // Not much to do if no flags are set or there is no victim
    if (pVictim && pVictim->IsAlive() && procVictim)
    {
        pVictim->Auras().ProcDamageAndSpellFor(true, &m_owner, procVictim, procExtra, attType, procSpell, amount, absorb, healBeforeTaken);
    }
}

/**
 * @brief Gets the normalized proc chance for the currently ready weapon swing.
 *
 * @return The proc chance percentage.
 */
float UnitAuras::GetWeaponProcChance() const
{
    // normalized proc chance for weapon attack speed
    // (odd formula...)
    if (m_owner.Combat().isAttackReady(BASE_ATTACK))
    {
        return (m_owner.GetAttackTime(BASE_ATTACK) * 1.8f / 1000.0f);
    }
    else if (m_owner.Combat().haveOffhandWeapon() && m_owner.Combat().isAttackReady(OFF_ATTACK))
    {
        return (m_owner.GetAttackTime(OFF_ATTACK) * 1.6f / 1000.0f);
    }

    return 0.0f;
}

/**
 * @brief Converts a proc-per-minute value into a percent chance for a weapon speed.
 *
 * @param WeaponSpeed The weapon speed in milliseconds.
 * @param PPM The desired procs per minute.
 * @return The proc chance percentage.
 */
float UnitAuras::GetPPMProcChance(uint32 WeaponSpeed, float PPM) const
{
    // proc per minute chance calculation
    if (PPM <= 0.0f)
    {
        return 0.0f;
    }
    return WeaponSpeed * PPM / 600.0f;                      // result is chance in percents (probability = Speed_in_sec * (PPM / 60))
}

struct ProcTriggeredData
{
    ProcTriggeredData(SpellProcEventEntry const* _spellProcEvent, SpellAuraHolder* _triggeredByHolder,
                      bool _scriptAccepted)
        : spellProcEvent(_spellProcEvent), triggeredByHolder(_triggeredByHolder), scriptAccepted(_scriptAccepted)
    {}
    SpellProcEventEntry const* spellProcEvent;
    SpellAuraHolder* triggeredByHolder;
    bool scriptAccepted;                                    // its check-proc script answered true for the event
};

typedef std::list< ProcTriggeredData > ProcTriggeredList;
typedef std::list< uint32> RemoveSpellList;

/**
 * @brief Builds an extended proc result mask from spell damage or miss data.
 *
 * @param damageInfo The spell damage information.
 * @param missCondition The spell miss result.
 * @return The extended proc mask.
 */
uint32 createProcExtendMask(SpellNonMeleeDamage* damageInfo, SpellMissInfo missCondition)
{
    uint32 procEx = PROC_EX_NONE;
    // Check victim state
    if (missCondition != SPELL_MISS_NONE)
        switch (missCondition)
        {
            case SPELL_MISS_MISS:    procEx |= PROC_EX_MISS;   break;
            case SPELL_MISS_RESIST:  procEx |= PROC_EX_RESIST; break;
            case SPELL_MISS_DODGE:   procEx |= PROC_EX_DODGE;  break;
            case SPELL_MISS_PARRY:   procEx |= PROC_EX_PARRY;  break;
            case SPELL_MISS_BLOCK:   procEx |= PROC_EX_BLOCK;  break;
            case SPELL_MISS_EVADE:   procEx |= PROC_EX_EVADE;  break;
            case SPELL_MISS_IMMUNE:  procEx |= PROC_EX_IMMUNE; break;
            case SPELL_MISS_IMMUNE2: procEx |= PROC_EX_IMMUNE; break;
            case SPELL_MISS_DEFLECT: procEx |= PROC_EX_DEFLECT; break;
            case SPELL_MISS_ABSORB:  procEx |= PROC_EX_ABSORB; break;
            case SPELL_MISS_REFLECT: procEx |= PROC_EX_REFLECT; break;
            default:
                break;
        }
    else
    {
        // On block
        if (damageInfo->blocked)
        {
            procEx |= PROC_EX_BLOCK;
        }
        // On absorb
        if (damageInfo->absorb)
        {
            procEx |= PROC_EX_ABSORB;
        }
        // On crit
        if (damageInfo->HitInfo & SPELL_HIT_TYPE_CRIT)
        {
            procEx |= PROC_EX_CRITICAL_HIT;
        }
        else
        {
            procEx |= PROC_EX_NORMAL_HIT;
        }
    }
    return procEx;
}

/**
 * @brief Processes proc auras for either the attacker or victim side of an event.
 *
 * @param isVictim True when processing victim-side procs.
 * @param pTarget The opposite unit involved in the event.
 * @param procFlag The proc flag mask.
 * @param procExtra Extra proc flags.
 * @param attType The attack type.
 * @param procSpell The spell responsible for the event, if any.
 * @param damage The event damage amount.
 * @param absorb The part of the hit's damage the absorbs took.
 * @param healBeforeTaken A direct heal's points after crit, before the healed unit's taken modifiers.
 */
void UnitAuras::ProcDamageAndSpellFor(bool isVictim, Unit* pTarget, uint32 procFlag, uint32 procExtra,
                                 WeaponAttackType attType, SpellEntry const* procSpell, uint32 damage, uint32 absorb,
                                 uint32 healBeforeTaken)
{
    // For melee/ranged based attack need update skills and set some Aura states
    if (!(procExtra & PROC_EX_CAST_END) && procFlag & MELEE_BASED_TRIGGER_MASK)
    {
        // If exist crit/parry/dodge/block need update aura state (for victim and attacker)
        if (procExtra & (PROC_EX_CRITICAL_HIT | PROC_EX_PARRY | PROC_EX_DODGE | PROC_EX_BLOCK))
        {
            // for victim
            if (isVictim)
            {
                // if victim and dodge attack
                if (procExtra & PROC_EX_DODGE)
                {
                    // Update AURA_STATE on dodge
                    if (m_owner.getClass() != CLASS_ROGUE) // skip Rogue Riposte
                    {
                        ModifyAuraState(AURA_STATE_DEFENSE, true);
                        m_owner.Combat().StartReactiveTimer(REACTIVE_DEFENSE);
                    }
                }
                // if victim and parry attack
                if (procExtra & PROC_EX_PARRY)
                {
                    // For Hunters only Counterattack (skip Mongoose bite)
                    if (m_owner.getClass() == CLASS_HUNTER)
                    {
                        ModifyAuraState(AURA_STATE_HUNTER_PARRY, true);
                        m_owner.Combat().StartReactiveTimer(REACTIVE_HUNTER_PARRY);
                    }
                    else
                    {
                        ModifyAuraState(AURA_STATE_DEFENSE, true);
                        m_owner.Combat().StartReactiveTimer(REACTIVE_DEFENSE);
                    }
                }
                // if and victim block attack
                if (procExtra & PROC_EX_BLOCK)
                {
                    ModifyAuraState(AURA_STATE_DEFENSE, true);
                    m_owner.Combat().StartReactiveTimer(REACTIVE_DEFENSE);
                }
            }
            else // For attacker
            {
                // Overpower on victim dodge
                if (procExtra & PROC_EX_DODGE && m_owner.GetTypeId() == TYPEID_PLAYER && m_owner.getClass() == CLASS_WARRIOR)
                {
                    m_owner.AddComboPoints(pTarget, 1);
                    m_owner.Combat().StartReactiveTimer(REACTIVE_OVERPOWER);
                }
            }
        }
    }

    RemoveSpellList removedSpells;
    ProcTriggeredList procTriggered;
    // Fill procTriggered list
    for (SpellAuraHolderMap::const_iterator itr = GetSpellAuraHolderMap().begin(); itr != GetSpellAuraHolderMap().end(); ++itr)
    {
        // skip deleted auras (possible at recursive triggered call
        if (itr->second->GetState() != SPELLAURAHOLDER_STATE_READY || itr->second->IsDeleted())
        {
            continue;
        }

        SpellProcEventEntry const* spellProcEvent = NULL;
        // check if that aura is triggered by proc event (then it will be managed by proc handler)
        if (!IsTriggeredAtSpellProcEvent(pTarget, itr->second, procSpell, procFlag, procExtra, attType, isVictim, spellProcEvent))
        {
            // spell seem not managed by proc system, although some case need to be handled

            // only process damage case on victim
            if (!isVictim || !(procFlag & PROC_FLAG_TAKEN_ANY_DAMAGE))
            {
                continue;
            }

            const SpellEntry* se = itr->second->GetSpellProto();

            // check if the aura is interruptible by damage and if its not just added by this spell (spell who is responsible for this damage is procSpell)
            if (se->GetAuraInterruptFlags() & AURA_INTERRUPT_FLAG_DAMAGE &&
                (!procSpell || (procSpell->ID != se->ID && DamageBreaksAuras(procSpell->AttributesExD))))
            {
                DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "ProcDamageAndSpell: Added Spell %u to 'remove aura due to spell' list! Reason: Damage received.", se->ID);
                removedSpells.push_back(se->ID);
            }
            continue;
        }

        if (procSpell && !TriggeredCastStartsProcsOf(procSpell->ID, itr->second->GetSpellProto()->AttributesExC))
        {
            continue;
        }

        if (isVictim && procSpell && !DamageBreaksAuras(procSpell->AttributesExD) && BreaksOnDamage(*itr->second))
        {
            continue;
        }

        CheckProcContext checkProcCtx(m_owner, pTarget, *itr->second->GetSpellProto(), AuraHandle(*itr->second), procSpell,
                                      procFlag, procExtra, damage, absorb);
        SpellHandlerOutcome<bool> checkProc = SpellHandlerRegistry::Game().Dispatch<CheckProcHook>(itr->second->GetId(), checkProcCtx);
        if (checkProc.IsReturn() && !checkProc.GetValue())
        {
            continue;
        }

        itr->second->SetInUse(true);                        // prevent holder deletion
        procTriggered.push_back(ProcTriggeredData(spellProcEvent, itr->second, checkProc.IsReturn()));
    }

    if (!procTriggered.empty())
    {
        // the damage a victim's threshold effects count (CountsPreventedDamage): the hit's before its absorbs and
        // before the victim's damage-reduction effects, for the school the damage-taken code reads
        uint32 const schoolMask = procSpell ? procSpell->SchoolMask : uint32(m_owner.GetMeleeDamageSchoolMask());
        uint32 const thresholdDamage = isVictim
            ? ThresholdDamage(damage, absorb, ReductionEffectsMultiplier(m_owner, procSpell, attType, schoolMask))
            : damage;

        // Handle effects proceed this time
        for (ProcTriggeredList::const_iterator itr = procTriggered.begin(); itr != procTriggered.end(); ++itr)
        {
            // Some auras can be deleted in function called in this loop (except first, ofc)
            SpellAuraHolder* triggeredByHolder = itr->triggeredByHolder;
            if (triggeredByHolder->IsDeleted())
            {
                continue;
            }

            SpellProcEventEntry const* spellProcEvent = itr->spellProcEvent;
            bool useCharges = triggeredByHolder->GetAuraCharges() > 0;
            bool procSuccess = true;
            bool anyAuraProc = false;

            // For players set spell cooldown if need
            uint32 cooldown = 0;
            if (m_owner.GetTypeId() == TYPEID_PLAYER && spellProcEvent && spellProcEvent->cooldown)
            {
                cooldown = spellProcEvent->cooldown;
            }

            for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
            {
                Aura* triggeredByAura = triggeredByHolder->GetAuraByEffectIndex(SpellEffectIndex(i));
                if (!triggeredByAura)
                {
                    continue;
                }

                SpellEffectEntry const* spellEffect = triggeredByHolder->GetSpellProto()->GetSpellEffect(SpellEffectIndex(i));
                if (!spellEffect)
                {
                    continue;
                }

                uint32 const effectDamage =
                    CountsPreventedDamage(spellEffect->EffectAura,
                                          triggeredByHolder->GetSpellProto()->GetAuraInterruptFlags(),
                                          triggeredByHolder->GetAuraCharges())
                    ? thresholdDamage : damage;

                if (procSpell)
                {
                    if (spellProcEvent)
                    {
                        if (spellProcEvent->spellFamilyMask[i])
                        {
                            if (!procSpell->IsFitToFamilyMask(spellProcEvent->spellFamilyMask[i]))
                            {
                                continue;
                            }

                            // don't allow proc from cast end for non modifier spells
                            // unless they have proc ex defined for that
                            if (IsCastEndProcModifierAura(triggeredByHolder->GetSpellProto(), SpellEffectIndex(i), procSpell))
                            {
                                if (useCharges && procExtra != PROC_EX_CAST_END && spellProcEvent->procEx == PROC_EX_NONE)
                                {
                                    continue;
                                }
                            }
                            else if (spellProcEvent->procEx == PROC_EX_NONE && procExtra == PROC_EX_CAST_END)
                            {
                                continue;
                            }
                        }
                        // don't check dbc FamilyFlags if schoolMask exists
                        else if (!triggeredByAura->CanProcFrom(procSpell, procFlag, spellProcEvent->procEx, procExtra,
                                                               effectDamage != 0, !spellProcEvent->schoolMask))
                        {
                            continue;
                        }
                    }
                    else
                    {
                        // Mastery proc auras: the DBC's EffectSpellClassMask is narrow for these, so
                        // CanProcFrom's generic mask check would drop every proc. An aura with its own
                        // case in HandleProcTriggerSpellAuraProc or HandleDummyAuraProc skips the check,
                        // and that case decides.
                        // A holder whose check-proc script answered true for the event skips the check too: the
                        // script decided.
                        bool isCoreHandledMasteryProc = IsCoreHandledMasteryProc(triggeredByHolder->GetId());
                        bool const decided = isCoreHandledMasteryProc || itr->scriptAccepted;
                        if (!decided
                            && !triggeredByAura->CanProcFrom(procSpell, procFlag, PROC_EX_NONE, procExtra,
                                                             effectDamage != 0, true))
                        {
                            continue;
                        }
                        // CAST_END suppression for core-handled mastery
                        // procs. Spell::cast() at Spell.cpp:4371/4375 fires
                        // ProcDamageAndSpell unconditionally with procExtra=
                        // PROC_EX_CAST_END and m_procAttacker matching the
                        // hit's procFlag — so for every spell cast there
                        // are TWO proc events on the caster: one at cast
                        // end (procEx=CAST_END) and one at hit delivery
                        // (procEx=NORMAL_HIT). Without filtering, a mastery
                        // matching by procFlag alone rolls twice per cast,
                        // doubling its effective rate and producing wasted
                        // 0-damage triggered casts (because CAST_END is
                        // called with damage=0). The standard procEx-
                        // unspecified path in the if (spellProcEvent)
                        // branch above filters this at Unit.cpp:14378
                        // ("if procEx is unspecified and event is CAST_END
                        // only, skip"); masteries that bypass CanProcFrom
                        // miss that guard, so mirror it here. Verified via
                        // [DIAG WQ] in world-server.log 2026-05-17 16:28:
                        // every successful auto-shot produced two proc
                        // events with procFlag=0x40 (RANGED_HIT) and
                        // procEx alternating 0x80000 (CAST_END) / 0x1
                        // (NORMAL_HIT), explaining the ~30% observed Wild
                        // Quiver rate against ~16% Cata baseline.
                        if (decided
                            && procExtra == PROC_EX_CAST_END)
                        {
                            continue;
                        }
                    }
                }

                OnProcContext onProcCtx(m_owner, pTarget, *triggeredByHolder->GetSpellProto(), SpellEffectIndex(i),
                                        AuraHandle(*triggeredByHolder), procSpell, procFlag, procExtra, damage,
                                        triggeredByAura->GetModifier()->m_amount, triggeredByAura->GetCastItemGuid(),
                                        cooldown, triggeredByAura, m_owner.Casting().GetSpellCooldownMgr(),
                                        m_owner.m_cooldownCallbacks ? &m_owner.m_cooldownCallbacks->modified : NULL, absorb,
                                        healBeforeTaken);
                SpellHandlerOutcome<SpellAuraProcResult> onProc = SpellHandlerRegistry::Game().Dispatch<OnProcHook>(triggeredByHolder->GetId(), onProcCtx);
                SpellAuraProcResult procResult = onProc.IsReturn() ? onProc.GetValue()
                    : (*this.*AuraProcHandler[spellEffect->EffectAura])(pTarget, effectDamage, triggeredByAura,
                                                                         procSpell, procFlag, procExtra, cooldown);
                switch (procResult)
                {
                    case SPELL_AURA_PROC_CANT_TRIGGER:
                        continue;
                    case SPELL_AURA_PROC_FAILED:
                        procSuccess = false;
                        break;
                    case SPELL_AURA_PROC_OK:
                        break;
                }

                anyAuraProc = true;
            }

            // Remove charge (aura can be removed by triggers)
            if (useCharges && procSuccess && anyAuraProc && !triggeredByHolder->IsDeleted())
            {
                // If last charge dropped add spell to remove list
                if (triggeredByHolder->DropAuraCharge())
                {
                    removedSpells.push_back(triggeredByHolder->GetId());
                }
            }

            triggeredByHolder->SetInUse(false);
        }
    }

    if (!removedSpells.empty())
    {
        // Sort spells and remove duplicates
        removedSpells.sort();
        removedSpells.unique();
        // Remove auras from removedAuras
        for (RemoveSpellList::const_iterator i = removedSpells.begin(); i != removedSpells.end(); ++i)
        {
            RemoveAurasDueToSpell(*i);
        }
    }
}

bool OnProcContext::MoveAuraTo(Unit& to, Unit& auraCaster, uint32 charges)
{
    SpellAuraHolder* holder = caster.Auras().GetSpellAuraHolder(spell.ID, aura.CasterGuid());
    Aura* procAura = holder ? holder->GetAuraByEffectIndex(effIndex) : NULL;
    if (!procAura || holder->GetTrackedAuraType() != TRACK_AURA_TYPE_SINGLE_TARGET)
    {
        return false;
    }

    SpellAuraHolder* moved = CreateSpellAuraHolder(&spell, &to, &auraCaster);
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        Aura* effect = holder->GetAuraByEffectIndex(SpellEffectIndex(i));
        if (!effect)
        {
            continue;
        }
        int32 basePoints = effect->GetBasePoints();
        Aura* copy = CreateAura(&spell, effect->GetEffIndex(), &basePoints, moved, &to, &auraCaster);
        moved->AddAura(copy, copy->GetEffIndex());
    }
    moved->SetAuraCharges(charges, false);

    // the script's words go with the aura: the moved holder is the same aura on a new unit
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        moved->ScriptWord(SpellEffectIndex(i)) = holder->ScriptWord(SpellEffectIndex(i));
    }

    // the old holder goes when the new one lands; its aura stays valid for the rest of the row
    procAura->SetInUse(true);
    bool const added = to.Auras().AddSpellAuraHolder(moved);
    procAura->SetInUse(false);

    // marked ready as every adder marks the holder it puts on; the proc loop passes over a holder that is not
    if (added)
    {
        moved->SetState(SPELLAURAHOLDER_STATE_READY);
    }
    return added;
}

Unit* OnProcContext::TrackedSingleTarget(uint32 spellId) const
{
    UnitAuras::TrackedAuraTargetMap const& tracked = caster.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
    for (UnitAuras::TrackedAuraTargetMap::const_iterator i = tracked.begin(); i != tracked.end(); ++i)
    {
        if (!i->first || i->first->ID != spellId)
        {
            continue;
        }
        // a unit in no world has no map to look on; the target is looked for on the map the holder's unit is on
        if (!caster.IsInWorld())
        {
            return NULL;
        }
        Unit* const unit = caster.GetMap()->GetUnit(i->second);
        return unit && unit->IsAlive() ? unit : NULL;
    }
    return NULL;
}

Unit* OnProcContext::RandomGroupUnitNear(float radius) const
{
    // a player's own group, as the engine's walk takes it; a pet's is its owner's
    Player* owner = caster.ToPlayer();
    if (!owner && caster.IsPet())
    {
        owner = caster.GetCharmerOrOwnerPlayerOrPlayerItself();
    }
    Group* group = owner ? owner->GetGroup() : NULL;
    if (!group)
    {
        return NULL;
    }

    std::vector<Unit*> takers;
    for (GroupReference* itr = group->GetFirstMember(); itr != NULL; itr = itr->next())
    {
        Player* member = itr->getSource();
        if (!member)
        {
            continue;
        }
        Unit* const candidates[] = { member, member->GetPet() };
        for (Unit* candidate : candidates)
        {
            if (candidate && GroupUnitMayTake(candidate == &caster, candidate->IsAlive(),
                                              InReach(caster, *candidate, radius), candidate->Auras().HasInvisibilityAura(),
                                              caster.IsHostileTo(candidate)))
            {
                takers.push_back(candidate);
            }
        }
    }
    return takers.empty() ? NULL : takers[urand(0, uint32(takers.size()) - 1)];
}

bool OnProcContext::GroupUnitMayTake(bool self, bool alive, bool inReach, bool invisible, bool hostile)
{
    return !self && alive && inReach && !invisible && !hostile;
}
