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

#include "spells/classes/deathknight/pets/GhoulScaling.h"
#include "combat/PetOwnerShare.h"
#include "data/stores/PetLevelInfoStore.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The share of the knight's strength the ghoul has.
    constexpr double GHOUL_STRENGTH_SHARE = 1.01;

    /// The share of his stamina: 65447 - 14921 = 14 x 3609 of 7543 stamina and 65629 - 14921 = 14 x 3622 of 7571
    /// (retail 4.3.4 sniff, build 15595), which only a share between 0.478457 and 0.478536 gives.
    constexpr double GHOUL_STAMINA_SHARE = 0.4785;

    /// The player who owns `ghoul` when he is a death knight, else NULL.
    Unit* OwningKnight(Unit& ghoul)
    {
        Unit* owner = ghoul.GetOwner();
        return owner && owner->GetTypeId() == TYPEID_PLAYER && owner->getClass() == CLASS_DEATH_KNIGHT ? owner : NULL;
    }

    /// The knight's melee crit, as whole percent.
    int32 MeleeCrit(Unit const& knight)
    {
        return int32(knight.GetFloatValue(PLAYER_CRIT_PERCENTAGE));
    }

    /// 54566: effect 0, the stamina, and effect 1, the strength, are the ghoul's shares of its owner's; effect 2, the
    /// spell damage, keeps the data's 0. Pet::UpdateOwnerScaling reckons them again as he changes.
    SpellHandlerOutcome<void> ScalingStaminaStrength(AuraAmountContext& ctx)
    {
        Unit* knight = OwningKnight(ctx.target);
        if (!knight)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const glyph = DeathKnight::GhoulGlyphPercent(*knight);
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.amount = DeathKnight::GhoulShare(int32(knight->GetStat(STAT_STAMINA)), GHOUL_STAMINA_SHARE, glyph);
        }
        else if (ctx.effIndex == EFFECT_INDEX_1)
        {
            ctx.amount = DeathKnight::GhoulShare(int32(knight->GetStat(STAT_STRENGTH)), GHOUL_STRENGTH_SHARE, glyph);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 110474: effect 0, the crit chance, is the owner's melee crit; effect 2 keeps the data's 0.
    SpellHandlerOutcome<void> ScalingCrit(AuraAmountContext& ctx)
    {
        Unit* knight = OwningKnight(ctx.target);
        if (knight && ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.amount = MeleeCrit(*knight);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterGhoulScaling(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AuraAmountHook>(registry, GHOUL_SCALING_STATS, &ScalingStaminaStrength) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, GHOUL_SCALING_CRIT, &ScalingCrit) ? 1 : 0;
    return rows;
}

int32 DeathKnight::GhoulShare(int32 ownerStat, double share, int32 glyphPercent)
{
    return int32(double(ownerStat) * (share + double(glyphPercent) / 100.0));
}

Shared::GuardianNumbers DeathKnight::GhoulNumbers(int32 strength, int32 stamina, int32 glyphPercent,
                                                  uint32 baseHealth, int32 baseStrength, float weaponMin,
                                                  float weaponMax, uint32 swingMs, float haste)
{
    Shared::GuardianNumbers numbers;
    numbers.health = baseHealth + uint32(Combat::PetHealthPerStamina(GHOUL_ENTRY)) *
                                  uint32(GhoulShare(stamina, GHOUL_STAMINA_SHARE, glyphPercent));
    numbers.mana = 0;
    numbers.weaponMin = weaponMin;
    numbers.weaponMax = weaponMax;
    numbers.swingMs = uint32(float(swingMs) * haste + 0.5f);
    numbers.shareSwingMs = swingMs;
    numbers.bonusDamage = 0;
    numbers.attackPower = 2 * (baseStrength + GhoulShare(strength, GHOUL_STRENGTH_SHARE, glyphPercent)) - 20;
    return numbers;
}

int32 DeathKnight::GhoulGlyphPercent(Unit const& knight)
{
    SpellAuraHolder* holder = knight.Auras().GetSpellAuraHolder(GLYPH_OF_RAISE_DEAD);
    return holder ? AuraHandle(*holder).Amount(EFFECT_INDEX_0) : 0;
}

Shared::GuardianNumbers DeathKnight::GhoulSnapshotNumbers(Unit const& knight, Pet& ghoul, int32 glyphPercent)
{
    PetLevelInfo const* info = sObjectMgr.GetPetLevelInfo(GHOUL_ENTRY, ghoul.getLevel());
    uint32 const baseHealth = info ? uint32(info->health) : ghoul.GetMaxHealth();
    int32 const baseStrength = info ? int32(info->stats[STAT_STRENGTH]) : 0;
    // an Army ghoul swings as the Risen Ghoul does, not by its own entry's template
    CreatureInfo const* risen = ObjectMgr::GetCreatureTemplate(GHOUL_ENTRY);
    uint32 const swingMs = risen ? risen->MeleeBaseAttackTime : ghoul.GetCreatureInfo()->MeleeBaseAttackTime;
    return GhoulNumbers(int32(knight.GetStat(STAT_STRENGTH)), int32(knight.GetStat(STAT_STAMINA)), glyphPercent,
                        baseHealth, baseStrength, ghoul.GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE),
                        ghoul.GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE),
                        swingMs, Combat::MeleeHasteFactor(knight));
}

void DeathKnight::GhoulSnapshotCrit(Unit const& knight, Pet& ghoul)
{
    ghoul.SetFloatValue(UNIT_MOD_CAST_HASTE, Combat::MeleeHasteFactor(knight));
    ghoul.CastSpell(&ghoul, GHOUL_SCALING_CRIT, true);
}
