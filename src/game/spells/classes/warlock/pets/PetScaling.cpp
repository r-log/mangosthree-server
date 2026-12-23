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

#include "spells/classes/warlock/pets/PetScaling.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Warlock Pet Scaling 01 (maximum health, attack power, spell damage), 02 (maximum mana, armor, fire resistance)
    /// and 06 (crit, haste, spell penetration): the passives whose effects carry the owner's numbers. 03, 04 and 05
    /// (resistances, mana regeneration, hit, expertise) keep the 0 of their data.
    uint32 const SCALING_HEALTH_POWER = 34947;
    uint32 const SCALING_MANA = 34956;
    uint32 const SCALING_CRIT_HASTE_PENETRATION = 89953;

    /// Glyph of Voidwalker: "Increases your Voidwalker's total health by $56247s1%", its effect 0 a dummy aura of 20.
    uint32 const GLYPH_OF_VOIDWALKER = 56247;

    /// The demons' creature entries.
    uint32 const IMP = 416;
    uint32 const VOIDWALKER = 1860;
    uint32 const SUCCUBUS = 1863;
    uint32 const FELHUNTER = 417;
    uint32 const FELGUARD = 17252;

    /// The share of its owner's maximum health and mana a demon takes, on top of its base: the retail 4.3.4 sniff
    /// (build 15595, 2012-05-28) shows six pairs of an owner and a Felhunter whose maximum health fits "base + 0.6916 x
    /// its owner's" and whose maximum mana fits "base + 0.5655 x his"; its one pair of an owner and an Imp gives 0.6450
    /// and 0.6584. The sniff holds no pair of a Voidwalker or a Felguard, which take the Felhunter's health
    /// share until a capture shows theirs.
    ///
    /// The Felhunter and the Succubus take 0.5316455 of their owner's maximum mana, not 0.5655: the retail 4.3.4 sniff
    /// (build 15595) holds 13 pairs of an owner and a Felhunter or a Succubus whose maximum mana fits "6859 (plus 2126
    /// under its own Fel Intelligence, 54424 effect 0) + int(0.5316455 x the owner's)" in all 13 (0.531645 fits 12,
    /// 0.5317 none); the 0.5655 above came from six pairs read before that fit. The Voidwalker and the Felguard have
    /// no pair, differ from the Felhunter in their bases (5655 and 7274 at level 85) and keep 0.5655.
    double const FELHUNTER_HEALTH_SHARE = 0.6916;
    double const FELHUNTER_MANA_SHARE = 0.5655;
    double const FELHUNTER_SUCCUBUS_MANA_SHARE = 0.5316455;
    double const IMP_HEALTH_SHARE = 0.6450;
    double const IMP_MANA_SHARE = 0.6584;

    /// The share of the owner's spell power the demon's spell damage takes: the 4.x demon spells' tooltips write
    /// "$SP*0.5" for their spell damage, and "($SP*0.5)*2" into the Felguard's attack power terms, so a demon's attack
    /// power is all of its owner's spell power and its spell damage half of it.
    int32 const SPELL_POWER_PER_SPELL_DAMAGE = 2;

    /// The warlock that owns `demon`, when the unit is one of the five demons and a warlock player's pet; NULL for any
    /// other unit: the Infernal and the Doomguard learn the six passives too (the client's data lists them in the
    /// Doomguard's skill line) and keep their 0, until their own scaling (the guardians' PR).
    Unit* OwningWarlock(Unit& demon)
    {
        if (Warlock::DemonHealthShare(demon.GetEntry()) == 0.0)
        {
            return NULL;
        }
        Unit* owner = demon.GetOwner();
        return owner && owner->GetTypeId() == TYPEID_PLAYER && owner->getClass() == CLASS_WARLOCK ? owner : NULL;
    }

    /// The warlock's spell power: the higher of his fire and shadow spell power, as a demon of his scales.
    int32 SpellPowerOf(Unit& warlock)
    {
        int32 const fire = warlock.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
        int32 const shadow = warlock.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
        return fire > shadow ? fire : shadow;
    }

    /// The percent of the effect `eff` of the warlock's holder of `spellId`; 0 when he holds none.
    int32 HeldAmount(Unit const& warlock, uint32 spellId, SpellEffectIndex eff)
    {
        SpellAuraHolder* holder = warlock.Auras().GetSpellAuraHolder(spellId);
        return holder ? AuraHandle(*holder).Amount(eff) : 0;
    }

    /// 34947: Scaling 01. Effect 0, the maximum health, is the demon's share of its owner's maximum health (with the
    /// owner's Glyph of Voidwalker, for a Voidwalker); effect 1, the attack power, his spell power; effect 2, the spell
    /// damage of every magic school, half of it. The amounts are the owner's as of the call: the aura is made with them
    /// and Pet::UpdateOwnerScaling reckons them again as he changes. A target with no warlock for its owner keeps the
    /// data's 0.
    SpellHandlerOutcome<void> ScalingHealthPower(AuraAmountContext& ctx)
    {
        Unit* warlock = OwningWarlock(ctx.target);
        if (!warlock)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        switch (ctx.effIndex)
        {
            case EFFECT_INDEX_0:
            {
                uint32 const entry = ctx.target.GetEntry();
                int32 const glyph = entry == VOIDWALKER ? HeldAmount(*warlock, GLYPH_OF_VOIDWALKER, EFFECT_INDEX_0) : 0;
                ctx.amount = Warlock::DemonHealthAmount(entry, ctx.target.GetCreateHealth(), warlock->GetMaxHealth(),
                                                        glyph);
                break;
            }
            case EFFECT_INDEX_1:
                ctx.amount = Warlock::DemonAttackPower(SpellPowerOf(*warlock));
                break;
            case EFFECT_INDEX_2:
                ctx.amount = Warlock::DemonSpellDamage(SpellPowerOf(*warlock));
                break;
            default:
                break;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 34956: Scaling 02. Effect 0, the maximum mana, is the demon's share of its owner's maximum mana. The armor and
    /// the fire resistance (effects 1 and 2) keep the data's 0.
    SpellHandlerOutcome<void> ScalingMana(AuraAmountContext& ctx)
    {
        Unit* warlock = OwningWarlock(ctx.target);
        if (warlock && ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.amount = Warlock::DemonManaAmount(ctx.target.GetEntry(), warlock->GetMaxPower(POWER_MANA));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 89953: Scaling 06. Effect 0, the crit chance, is the owner's spell crit as a whole percent; effect 2, the spell
    /// penetration of every magic school, his own, as his PLAYER_FIELD_MOD_TARGET_RESISTANCE holds it (the sum of his
    /// penetration auras, negative amounts). Effect 1, the haste, keeps the data's 0: the demon's cast haste and swing
    /// time are his, exactly (Pet::UpdateOwnerScaling).
    SpellHandlerOutcome<void> ScalingCritPenetration(AuraAmountContext& ctx)
    {
        Unit* warlock = OwningWarlock(ctx.target);
        if (!warlock)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        switch (ctx.effIndex)
        {
            case EFFECT_INDEX_0:
                ctx.amount = Warlock::DemonSpellCrit(warlock->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE),
                                                     warlock->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_SHADOW));
                break;
            case EFFECT_INDEX_2:
                ctx.amount = warlock->GetInt32Value(PLAYER_FIELD_MOD_TARGET_RESISTANCE);
                break;
            default:
                break;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterPetScaling(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AuraAmountHook>(registry, SCALING_HEALTH_POWER, &ScalingHealthPower) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, SCALING_MANA, &ScalingMana) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, SCALING_CRIT_HASTE_PENETRATION, &ScalingCritPenetration) ? 1 : 0;
    return rows;
}

double Warlock::DemonHealthShare(uint32 entry)
{
    switch (entry)
    {
        case IMP:
            return IMP_HEALTH_SHARE;
        case VOIDWALKER:
        case SUCCUBUS:
        case FELHUNTER:
        case FELGUARD:
            return FELHUNTER_HEALTH_SHARE;
        default:
            return 0.0;
    }
}

double Warlock::DemonManaShare(uint32 entry)
{
    switch (entry)
    {
        case IMP:
            return IMP_MANA_SHARE;
        case SUCCUBUS:
        case FELHUNTER:
            return FELHUNTER_SUCCUBUS_MANA_SHARE;
        case VOIDWALKER:
        case FELGUARD:
            return FELHUNTER_MANA_SHARE;
        default:
            return 0.0;
    }
}

int32 Warlock::DemonHealthAmount(uint32 entry, uint32 createHealth, uint32 ownerMaxHealth, int32 glyphPercent)
{
    double const share = DemonHealthShare(entry);
    if (share == 0.0)
    {
        return 0;
    }
    double const total = double(createHealth) + share * double(ownerMaxHealth);
    if (entry == VOIDWALKER && glyphPercent > 0)
    {
        return int32(total * double(100 + glyphPercent) / 100.0) - int32(createHealth);
    }
    return int32(total) - int32(createHealth);
}

int32 Warlock::DemonManaAmount(uint32 entry, uint32 ownerMaxMana)
{
    return int32(DemonManaShare(entry) * double(ownerMaxMana));
}

int32 Warlock::DemonAttackPower(int32 spellPower)
{
    return spellPower > 0 ? spellPower : 0;
}

int32 Warlock::DemonSpellDamage(int32 spellPower)
{
    return spellPower > 0 ? spellPower / SPELL_POWER_PER_SPELL_DAMAGE : 0;
}

int32 Warlock::DemonSpellCrit(float fireCrit, float shadowCrit)
{
    return int32(fireCrit > shadowCrit ? fireCrit : shadowCrit);
}
