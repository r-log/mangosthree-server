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

#include "entities/player/Player.h"
#include "data/records/Language.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "data/hooks/GameConfig.h"
#include "entities/object/UpdateMask.h"
#include "data/world/QuestDef.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "Utilities/Util.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "entities/player/spells/RuneMgr.h"
#include "spells/SpellScriptQueries.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"
#include "combat/Energy.h"
#include "combat/Rage.h"

#include <algorithm>
#include <cmath>
#include <set>

/// The speed `player`'s ranged haste gives his focus, at least 0.1. Attack-speed-only auras (320: Improved Steady Shot and
/// the raid's 10%; 342) speed his shots and casts and not his focus, as 319 and 342 leave energy (Player::MeleeHasteSpeed).
static float RangedHasteSpeed(Player const& player)
{
    float speed = 1.0f + player.GetRatingBonusValue(CR_HASTE_RANGED) / 100.0f;
    for (AuraType type : { SPELL_AURA_MOD_RANGED_HASTE, SPELL_AURA_HASTE_RANGED, SPELL_AURA_MOD_MELEE_RANGED_HASTE,
                           SPELL_AURA_HASTE_ALL })
    {
        // one spell's melee and ranged haste from two casters counts once, as the swing timer counts it
        std::set<uint32> counted;
        for (Aura const* aura : player.Auras().GetAurasByType(type))
        {
            // of a raid group's hastes only the strongest counts (Spells::RaidEffectGroup)
            if (Spells::RaidEffectOutdone(*aura))
            {
                continue;
            }
            speed *= RuneMgr::HasteFactorOnce(counted, aura->GetId(),
                                              type == SPELL_AURA_MOD_MELEE_RANGED_HASTE && !aura->GetHolder()->IsPassive(),
                                              aura->GetModifier()->m_amount);
        }
    }
    return std::max(speed, 0.1f);
}

/// The power whose bar `player`'s haste drives: focus for a player who has it, else energy.
static Powers HasteBar(Player const& player)
{
    return player.GetPowerIndex(POWER_FOCUS) != INVALID_POWER_INDEX ? POWER_FOCUS : POWER_ENERGY;
}

/// The haste speed `bar` follows: ranged haste for focus, melee haste for energy.
static float BarHasteSpeed(Player const& player, Powers bar)
{
    return bar == POWER_FOCUS ? RangedHasteSpeed(player) : player.MeleeHasteSpeed();
}

void Combat::WriteHasteRegen(Player& player)
{
    Powers const bar = HasteBar(player);
    float const regen = 1.0f / BarHasteSpeed(player, bar);
    bool changed = player.GetFloatValue(PLAYER_FIELD_MOD_HASTE_REGEN) != regen;
    float modifier = 0.0f;
    uint32 const index = player.GetPowerIndex(bar);
    if (index != INVALID_POWER_INDEX)
    {
        modifier = bar == POWER_FOCUS
                       ? FocusRegenModifier(player, sGameConfig.getConfig(CONFIG_FLOAT_RATE_POWER_FOCUS))
                       : EnergyRegenModifier(player, sGameConfig.getConfig(CONFIG_FLOAT_RATE_POWER_ENERGY));
        changed = changed || player.GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + index) != modifier;
    }
    if (!changed)
    {
        return;
    }
    // his client's bar ran at the old speed until now: that time is paid before the new speed starts
    if (player.IsAlive() && player.GetRegenTimer() < REGEN_TIME_FULL)
    {
        player.Regenerate(bar, REGEN_TIME_FULL - player.GetRegenTimer());
    }
    if (index != INVALID_POWER_INDEX)
    {
        WriteRegenModifier(player, bar, modifier);
    }
    player.SetFloatValue(PLAYER_FIELD_MOD_HASTE_REGEN, regen);
}

/// The speed `player`'s `bar` comes back at: the one his client was told, his haste itself before the first word of it.
static float BarSpeed(Player const& player, Powers bar)
{
    float const told = player.GetFloatValue(PLAYER_FIELD_MOD_HASTE_REGEN);
    return told > 0.01f ? 1.0f / told : BarHasteSpeed(player, bar);
}

/**
 * @brief Awards rage generated from receiving damage.
 *
 * The rage of dealing damage is paid by the white swing itself (Combat::SwingRage, UnitCombat::AttackerStateUpdate), by
 * the weapon's base speed and not by the damage, so a call that says the player dealt the damage pays nothing. The rage
 * of receiving damage is a share of the player's maximum health (Combat::RageFromDamageTaken), the same under Berserker
 * Rage (the retail 4.3.4 capture shows no scaling under Berserker Rage), and UnitCombat::DealDamageMods calls this for
 * each hit that left something.
 *
 * @param damage The hit taken: what it left after armor and block, with the part his absorbs took.
 */
void Player::RewardRage(uint32 damage, uint32 /*weaponSpeedHitFactor*/, bool attacker)
{
    // Dealing damage pays no rage here: the white swing pays it (a caller that passes true gets nothing)
    if (attacker)
    {
        return;
    }

    uint32 const rage = Combat::RageFromDamageTaken(damage, GetMaxHealth(),
                                                    sGameConfig.getConfig(CONFIG_FLOAT_RATE_POWER_RAGE_INCOME));
    if (rage)
    {
        ModifyPower(POWER_RAGE, int32(rage));
    }
}

/**
 * @brief Regenerates the player's health and power resources for the current tick.
 */
void Player::RegenerateAll(uint32 diff)
{
    // Not in combat or they have regeneration
    if (!IsInCombat() || Auras().HasAuraType(SPELL_AURA_MOD_REGEN_DURING_COMBAT) ||
            Auras().HasAuraType(SPELL_AURA_MOD_HEALTH_REGEN_IN_COMBAT) || Auras().IsPolymorphed() || m_baseHealthRegen)
    {
        RegenerateHealth(diff);
        if (!IsInCombat() && !Auras().HasAuraType(SPELL_AURA_INTERRUPT_REGEN))
        {
            Regenerate(POWER_RAGE, diff);
            if (getClass() == CLASS_DEATH_KNIGHT)
            {
                Regenerate(POWER_RUNIC_POWER, diff);
            }
        }
    }

    // energy and focus pay only what a cast since the last tick has not (Spell::CheckPower)
    Regenerate(POWER_ENERGY, diff);
    Regenerate(POWER_FOCUS, diff);
    m_energyPaidMs = 0;

    Regenerate(POWER_MANA, diff);

    if (getClass() == CLASS_PALADIN)
    {
        if (IsInCombat())
        {
            ResetHolyPowerRegenTimer();
        }
        else if (m_holyPowerRegenTimer <= diff)
        {
            m_holyPowerRegenTimer = 0;
        }
        else
        {
            m_holyPowerRegenTimer -= diff;
        }

        if (!m_holyPowerRegenTimer)
        {
            Regenerate(POWER_HOLY_POWER, diff);
            ResetHolyPowerRegenTimer();
        }
    }

    m_regenTimer = REGEN_TIME_FULL;
}

/**
 * @brief Regenerates or decays a specific player power type.
 *
 * @param power The power type to update.
 */
// diff contains the time in milliseconds since last regen. For energy and focus it is the time since the last tick,
// of which what was paid already (m_energyPaidMs) is not paid again.
void Player::Regenerate(Powers power, uint32 diff)
{
    uint32 powerIndex = GetPowerIndex(power);
    if (powerIndex == INVALID_POWER_INDEX)
    {
        return;
    }

    uint32 maxValue = GetMaxPowerByIndex(powerIndex);
    if (!maxValue)
    {
        return;
    }

    uint32 curValue = GetPowerByIndex(powerIndex);

    float addvalue = 0.0f;

    switch (power)
    {
        case POWER_MANA:
        {
            if (Auras().HasAuraType(SPELL_AURA_STOP_NATURAL_MANA_REGEN))
            {
                break;
            }
            float ManaIncreaseRate = sGameConfig.getConfig(CONFIG_FLOAT_RATE_POWER_MANA);

            if (IsInCombat())
            {
                // Mangos Updates Mana in intervals of 2s, which is correct
                addvalue = GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER) *  ManaIncreaseRate * 2.00f;
            }
            else
            {
                addvalue = GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER) * ManaIncreaseRate * 2.00f;
            }
            break;
        }
        case POWER_RAGE:                                    // Regenerate rage
        {
            float RageDecreaseRate = sGameConfig.getConfig(CONFIG_FLOAT_RATE_POWER_RAGE_LOSS);
            // 2.5 rage a tick of 2 s, 1.25 a second (the retail 4.3.4 sniff, build 15595: 243 out-of-combat steps)
            addvalue = Combat::RageDecayPerRegenTick() * RageDecreaseRate;
            break;
        }
        case POWER_FOCUS:
            // a second's; the flat modifier holds Rate.Focus and the focus auras, as the client reckons it
            addvalue = Combat::FOCUS_PER_SECOND + GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + powerIndex);
            break;
        case POWER_HOLY_POWER:
            if (!m_holyPowerRegenTimer)
            {
                addvalue = 1;
            }
            else
            {
                return;
            }
            break;
        case POWER_ENERGY:                                  // Regenerate energy (rogue)
            // a second's; the flat modifier holds Rate.Energy and the energy auras, as the client reckons it
            addvalue = Combat::ENERGY_PER_SECOND + GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + powerIndex);
            break;
        case POWER_RUNIC_POWER:
        {
            float RunicPowerDecreaseRate = sGameConfig.getConfig(CONFIG_FLOAT_RATE_POWER_RUNICPOWER_LOSS);
            addvalue = 30 * RunicPowerDecreaseRate;         // 3 RunicPower by tick
            break;
        }
        case POWER_HEALTH:
            break;
        default:
            break;
    }

    // Mana regen calculated in Player::UpdateManaRegen()
    // Exist only for POWER_MANA, POWER_ENERGY, POWER_FOCUS auras; energy's and focus's are in their flat modifier
    // already
    if (power != POWER_MANA && power != POWER_FOCUS && power != POWER_ENERGY)
    {
        UnitAuras::AuraList const& ModPowerRegenPCTAuras = Auras().GetAurasByType(SPELL_AURA_MOD_POWER_REGEN_PERCENT);
        for (UnitAuras::AuraList::const_iterator i = ModPowerRegenPCTAuras.begin(); i != ModPowerRegenPCTAuras.end(); ++i)
            if ((*i)->GetModifier()->m_miscvalue == int32(power))
            {
                addvalue *= ((*i)->GetModifier()->m_amount + 100) / 100.0f;
            }
    }

    if (power == POWER_ENERGY || power == POWER_FOCUS)
    {
        uint32 const unpaid = diff > m_energyPaidMs ? diff - m_energyPaidMs : 0;
        m_energyPaidMs = std::max(m_energyPaidMs, diff);
        curValue += Combat::EnergyGained(addvalue * BarSpeed(*this, power), unpaid, m_energyCarry);
        if (curValue >= maxValue)
        {
            curValue = maxValue;
            m_energyCarry = 0.0f;
        }
        SetPower(power, curValue);
        return;
    }

    // addvalue computed on a 2sec basis. => update to diff time
    addvalue *= float(diff) / REGEN_TIME_FULL;

    if (power != POWER_RAGE && power != POWER_RUNIC_POWER && power != POWER_HOLY_POWER)
    {
        curValue += uint32(addvalue);
        if (curValue > maxValue)
        {
            curValue = maxValue;
        }
    }
    else
    {
        if (curValue <= uint32(addvalue))
        {
            curValue = 0;
        }
        else
        {
            curValue -= uint32(addvalue);
        }
    }

    SetPower(power, curValue);
}

/**
 * @brief Regenerates the player's health based on state, auras, and rates.
 */
void Player::RegenerateHealth(uint32 diff)
{
    uint32 curValue = GetHealth();
    uint32 maxValue = GetMaxHealth();

    if (curValue >= maxValue)
    {
        return;
    }

    float HealthIncreaseRate = sGameConfig.getConfig(CONFIG_FLOAT_RATE_HEALTH);
    // This needs fixing
    HealthIncreaseRate = 1.0f; // having to do this as the above constantly results in 0 - mangosd.conf is obviously not being read properly

    float addvalue = 0.0f;

    // polymorphed case
    if (Auras().IsPolymorphed())
    {
        addvalue = (float)GetMaxHealth() / 3;
    }
    // normal regen case (maybe partly in combat case)
    else if (!IsInCombat() || Auras().HasAuraType(SPELL_AURA_MOD_REGEN_DURING_COMBAT))
    {
        addvalue = HealthIncreaseRate;
        if (!IsInCombat())
        {
            if (getLevel() < 15)
            {
                addvalue = 0.20f * GetMaxHealth() * addvalue / getLevel();
            }
            else
            {
                addvalue = 0.015f * GetMaxHealth() * addvalue;
            }

            UnitAuras::AuraList const& mModHealthRegenPct = Auras().GetAurasByType(SPELL_AURA_MOD_HEALTH_REGEN_PERCENT);
            for (UnitAuras::AuraList::const_iterator i = mModHealthRegenPct.begin(); i != mModHealthRegenPct.end(); ++i)
            {
                addvalue *= (100.0f + (*i)->GetModifier()->m_amount) / 100.0f;
            }

            addvalue += Auras().GetTotalAuraModifier(SPELL_AURA_MOD_REGEN) * 2.0f / 5.0f;
        }
        else if (Auras().HasAuraType(SPELL_AURA_MOD_REGEN_DURING_COMBAT))
        {
            addvalue *= Auras().GetTotalAuraModifier(SPELL_AURA_MOD_REGEN_DURING_COMBAT) / 100.0f;
        }

        if (!IsStandState())
        {
            addvalue *= 1.33f;
        }
    }

    // always regeneration bonus (including combat)
    addvalue += Auras().GetTotalAuraModifier(SPELL_AURA_MOD_HEALTH_REGEN_IN_COMBAT);

    addvalue += m_baseHealthRegen / 2.5f;

    if (addvalue < 0)
    {
        addvalue = 0;
    }

    addvalue *= (float)diff / REGEN_TIME_FULL;

    ModifyHealth(int32(addvalue));
}
