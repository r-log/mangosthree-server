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

#include <algorithm>
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "combat/ForcedMeleeOutcome.h"
#include "combat/SpellBonus.h"
#include "combat/SpellPowerFromAp.h"
#include "combat/WeaponDamage.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "Utilities/ObjectGuid.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/ClassSpellTables.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/HealTables.h"
#include "data/world/QuestDef.h"
#include "entities/player/Player.h"
#include "entities/creature/Creature.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Pet.h"
#include "Utilities/Util.h"
#include "entities/creature/Totem.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "data/world/CreatureLinkingMgr.h"
#include "Time/GameTime.h"
#include "spells/handlers/UnitSpellBonusHandlers.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/SpellScriptQueries.h"
#include "entities/unit/UnitAuras.h"
// NOTE: no legacy movement-layout header to avoid here anymore -- the registry
// in src/proto/wire is the only layout source (P2-B retired MovementStructures.h).

#include <math.h>
#include <stdarg.h>
#include <vector>

namespace
{
    /// The melee attack power a creature of its level and unit class has, from creature_template_classlevelstats; 0
    /// with no row. The attack power share of a creature's spell is taken of it, not of the attack power its template
    /// gives its white swings (1 or 4 for the two creatures that take a share).
    float CreatureLevelAttackPower(Creature const& creature)
    {
        CreatureInfo const* info = creature.GetCreatureInfo();
        CreatureClassLvlStats const* stats =
            sObjectMgr.GetCreatureClassLvlStats(creature.getLevel(), info->UnitClass, info->Expansion);
        return stats ? stats->BaseMeleeAttackPower : 0.0f;
    }

    /// Adds up the flat physical MOD_DAMAGE_DONE auras of `caster`: the general ones and those fitting `weapon`.
    int32 PhysicalDamageDone(Unit const& caster, Item const* weapon)
    {
        int32 done = 0;
        UnitAuras::AuraList const& mModDamageDone = caster.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_DONE);
        for (UnitAuras::AuraList::const_iterator i = mModDamageDone.begin(); i != mModDamageDone.end(); ++i)
        {
            if ((*i)->GetModifier()->m_miscvalue & SPELL_SCHOOL_MASK_NORMAL &&           // schoolmask has to fit with the physical school
                (((*i)->GetSpellProto()->GetEquippedItemClass() == -1) ||                 // general, weapon independent
                (weapon && weapon->IsFitToSpellRequirements((*i)->GetSpellProto()))))    // OR used weapon fits aura requirements
            {
                done += (*i)->GetModifier()->m_amount;
            }
        }
        return done;
    }

    /// A player's spell power benefit for `spellProto`: Combat::SpellPowerBenefit over the base spell damage bonus of the
    /// spell's school and the flat physical damage-done auras, each read only when the school mask needs it.
    int32 PlayerSpellPowerBenefit(Unit& caster, SpellEntry const* spellProto, Item const* weapon)
    {
        SpellSchoolMask const schoolMask = GetSpellSchoolMask(spellProto);
        int32 const schoolSpellPower = schoolMask != SPELL_SCHOOL_MASK_NORMAL ? caster.Combat().SpellBaseDamageBonusDone(schoolMask) : 0;
        int32 const physicalDamageDone = (schoolMask & SPELL_SCHOOL_MASK_NORMAL) ? PhysicalDamageDone(caster, weapon) : 0;
        return Combat::SpellPowerBenefit(schoolMask, schoolSpellPower, physicalDamageDone);
    }

    /// Whether `caster`'s `spell` takes no percent damage done and no percent healing done: a player or a pet with a
    /// spell that carries SPELL_ATTR_EX3_NO_DONE_BONUS, as the 4.3.4 client values such a spell.
    bool TakesNoDonePercent(Unit const& caster, SpellEntry const* spell)
    {
        return (caster.GetTypeId() == TYPEID_PLAYER || caster.IsPet()) &&
               spell->HasAttribute(SPELL_ATTR_EX3_NO_DONE_BONUS);
    }
}

/** Adds the spell power share and the attack power share of one hit or tick to `total`
 *
 * this is the caster of the spell/ melee attacker
 * @param spellProto SpellEntry of the used spell
 * @param total current value onto which the shares are added
 * @param benefit the spell power the share is taken of (done or taken); a player's done benefit for damage is his
 *        spell power by the spell's school (PlayerSpellPowerBenefit): the spell power of the school, or for the
 *        physical school alone the flat physical damage-done auras alone
 * @param ap_benefit attack power from auras, added to the attack power the attack power share is taken of
 * @param damagetype DOT for a periodic tick, any other type for a direct amount
 * @param donePart calculate for done or taken
 * @param kind the kind of amount: damage, heal or absorb
 * @param stack the stacks of the amount: `total` and every share are returned for all of them, each share cut once
 *        over the whole stack
 *
 * The spell power coefficient has three branches, by caster:
 * - a player takes SpellPowerCoefficient: the client's value (EffectBonusCoefficient of the spell's first effect of
 *   `kind`, at the player's level) when it is nonzero, else the spell_bonus_data row's part, else 0; for damage of
 *   the physical school alone the row never fills in;
 * - a pet takes PetSpellPowerCoefficient: the row's part when it is nonzero, else the client's value at the pet's
 *   level when it is nonzero, else the cast-time default CalculateDefaultCoefficient; a hunter's pet has no default:
 *   the client's texts of its abilities hold their whole formula;
 * - any other creature takes its whole spell power and no row.
 * A damage kind of a spell with SPELL_ATTR_EX3_NO_DONE_BONUS takes none for a player or a pet. A coefficient above 0
 * goes through SPELLMOD_SPELL_BONUS_DAMAGE as a percent.
 *
 * At the done side, a player's damage of the physical school alone also takes the tooltip's term on the spell power:
 * TextSpellPowerCoefficient, the row's spell power part, through SPELLMOD_SPELL_BONUS_DAMAGE as a percent, taken of
 * the spell power of the magic schools; it does not depend on `benefit`, so the weapon damage call, which passes no
 * benefit, takes it too.
 *
 * At the done side the attack power share follows. Any other creature takes Spells::CreatureAttackPowerShare, which
 * names two. A player or a pet takes AttackPowerCoefficient, Spell.dbc's
 * coefficient for a player's damage when the spell takes attack power, else the row's attack power part, else 0;
 * above 0 it goes through SPELLMOD_SPELL_BONUS_DAMAGE as a percent and is taken of the melee attack power for a spell
 * of the melee class and of the larger of the melee and the ranged one for any other, plus `ap_benefit`. The two
 * creatures take theirs of their level's melee attack power instead (CreatureLevelAttackPower). A heal, an
 * absorb and a pet's spell take the row's part only.
 */
int32 UnitCombat::SpellBonusWithCoeffs(SpellEntry const* spellProto, int32 total, int32 benefit, int32 ap_benefit, DamageEffectType damagetype, bool donePart, SpellBonusKind kind, uint32 stack)
{
    float const stacks = float(stack);
    total *= int32(stack);
    bool const player = m_owner.GetTypeId() == TYPEID_PLAYER;
    bool const pet = !player && m_owner.IsPet();
    SpellBonusEntry const* bonus = player || pet ? sSpellMgr.GetSpellBonusData(spellProto->ID) : NULL;
    bool const physical = kind == SPELL_BONUS_KIND_DAMAGE && GetSpellSchoolMask(spellProto) == SPELL_SCHOOL_MASK_NORMAL;

    if (benefit)
    {
        float coeff = 1.0f;
        if (player || pet)
        {
            bool const noDoneBonus = spellProto->HasAttribute(SPELL_ATTR_EX3_NO_DONE_BONUS);
            float const client = EffectBonusCoefficient(spellProto, m_owner.getLevel(), kind, damagetype);
            if (player)
            {
                coeff = SpellPowerCoefficient(client, bonus, kind, damagetype, noDoneBonus, physical);
            }
            else
            {
                float const row = bonus ? (damagetype == DOT ? bonus->dot_damage : bonus->direct_damage) : 0.0f;
                bool const hunterPet = static_cast<Pet const&>(m_owner).getPetType() == HUNTER_PET;
                float const byCastTime = hunterPet ? 0.0f : CalculateDefaultCoefficient(spellProto, damagetype);
                coeff = PetSpellPowerCoefficient(row, client, byCastTime, kind, noDoneBonus);
            }
        }

        if (coeff > 0.0f)
        {
            // Spellmod SpellDamage
            if (SpellModMgr* modOwner = m_owner.GetSpellMods())
            {
                coeff *= 100.0f;
                modOwner->ApplySpellMod(spellProto->ID, SPELLMOD_SPELL_BONUS_DAMAGE, coeff);
                coeff /= 100.0f;
            }

            total += int32(benefit * coeff * stacks);
        }
    }

    // the tooltip's term on the spell power of a player's physical damage, at the done side only
    if (donePart && player && physical)
    {
        float coeff = TextSpellPowerCoefficient(bonus, damagetype, spellProto->HasAttribute(SPELL_ATTR_EX3_NO_DONE_BONUS));
        if (coeff > 0.0f)
        {
            if (SpellModMgr* modOwner = m_owner.GetSpellMods())
            {
                coeff *= 100.0f;
                modOwner->ApplySpellMod(spellProto->ID, SPELLMOD_SPELL_BONUS_DAMAGE, coeff);
                coeff /= 100.0f;
            }

            total += int32(SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_MAGIC) * coeff * stacks);
        }
    }

    // the attack power share, at the done side only: a flat part of the total, so the taken side shares it
    if (donePart)
    {
        float coeff = player || pet
            ? AttackPowerCoefficient(spellProto, bonus, damagetype, player && kind == SPELL_BONUS_KIND_DAMAGE)
            : Spells::CreatureAttackPowerShare(m_owner.GetEntry(), spellProto->ID);
        if (coeff > 0.0f)
        {
            // the 4.3.4 client gives the attack power coefficient the modifier as it is, not as a percent of 100
            if (SpellModMgr* modOwner = m_owner.GetSpellMods())
            {
                modOwner->ApplySpellMod(spellProto->ID, SPELLMOD_SPELL_BONUS_DAMAGE, coeff);
            }

            // a melee-class spell takes melee attack power ($AP in the client's texts, $RAP is ranged); any other the
            // higher of the two
            float attackPower = 0.0f;
            if (player || pet)
            {
                attackPower = spellProto->GetDmgClass() == SPELL_DAMAGE_CLASS_MELEE
                    ? m_owner.GetTotalAttackPowerValue(BASE_ATTACK)
                    : std::max(m_owner.GetTotalAttackPowerValue(BASE_ATTACK),
                               m_owner.GetTotalAttackPowerValue(RANGED_ATTACK));
            }
            else
            {
                attackPower = CreatureLevelAttackPower(static_cast<Creature const&>(m_owner));
            }
            total += Combat::AttackPowerBonus(coeff * stacks, attackPower + ap_benefit);
        }
    }

    return total;
};

/**
 * Calculates caster part of spell damage bonuses,
 * also includes different bonuses dependent from target auras.
 *
 * A spell with SPELL_ATTR_EX6_NO_DMG_MODS takes none of them: no spell power, no percent aura, no talent and no
 * ordinary spell modifier. It takes one thing: its caster's spell modifiers of the damage operation (SPELLMOD_DOT for
 * a tick, SPELLMOD_DAMAGE otherwise) whose aura's spell is a mastery, truncated as the done damage is.
 */
uint32 UnitCombat::SpellDamageBonusDone(Unit* pVictim, SpellEntry const* spellProto, uint32 pdamage, DamageEffectType damagetype, uint32 stack)
{
    if (!spellProto || !pVictim || damagetype == DIRECT_DAMAGE)
    {
        return pdamage;
    }

    // A damage spell the table keeps from the done bonus deals the amount it was cast with
    if (Spells::DamageTakesNoDoneBonus(spellProto->ID))
    {
        return pdamage;
    }

    if (spellProto->HasAttribute(SPELL_ATTR_EX6_NO_DMG_MODS))
    {
        float masteryDamage = float(pdamage);
        if (SpellModMgr* modOwner = m_owner.GetSpellMods())
        {
            modOwner->ApplySpellMod(spellProto->ID, damagetype == DOT ? SPELLMOD_DOT : SPELLMOD_DAMAGE, masteryDamage, true);
        }
        return masteryDamage > 0 ? uint32(masteryDamage) : 0;
    }

    // For totems get damage bonus from owner (statue isn't totem in fact)
    if (m_owner.GetTypeId() == TYPEID_UNIT && m_owner.IsTotem() && ((Totem*)&m_owner)->GetTotemType() != TOTEM_STATUE)
    {
        if (Unit* owner = m_owner.GetOwner())
        {
            return owner->Combat().SpellDamageBonusDone(pVictim, spellProto, pdamage, damagetype);
        }
    }

    uint32 creatureTypeMask = pVictim->GetCreatureTypeMask();
    float DoneTotalMod = 1.0f;
    int32 DoneTotal = 0;

    // the unit's kind: a creature's elite rank rate
    DoneTotalMod *= m_owner.SpellDamageRankFactor();

    // a player's or a pet's spell with SPELL_ATTR_EX3_NO_DONE_BONUS takes no percent damage done, as no healing done
    // percent either
    bool const noDonePercent = TakesNoDonePercent(m_owner, spellProto);

    UnitAuras::AuraList const& mModDamagePercentDone = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
    for (UnitAuras::AuraList::const_iterator i = mModDamagePercentDone.begin(); i != mModDamagePercentDone.end() && !noDonePercent; ++i)
    {
        SpellEquippedItemsEntry const* spellEquip = (*i)->GetSpellProto()->GetSpellEquippedItems();
        if (((*i)->GetModifier()->m_miscvalue & GetSpellSchoolMask(spellProto)) &&
            !Spells::RaidEffectOutdone(**i) &&
            (!spellEquip || (spellEquip->EquippedItemClass == -1 &&
            // -1 == any item class (not wand then)
            spellEquip->EquippedItemInvTypes == 0)))
            // 0 == any inventory type (not wand then)
        {
            DoneTotalMod *= ((*i)->ExactAmount() + 100.0f) / 100.0f;
        }
    }

    // Add flat bonus from spell damage versus
    DoneTotal += m_owner.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_FLAT_SPELL_DAMAGE_VERSUS, creatureTypeMask);

    // Add pct bonus from spell damage versus
    DoneTotalMod *= m_owner.Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_DONE_VERSUS, creatureTypeMask);

    // the done percent by the spell's mechanics (a mastery's bleed damage): a bleed takes it when it is put on
    DoneTotalMod *= m_owner.Auras().GetTotalAuraMultiplierByMiscValueForMask(SPELL_AURA_MOD_DAMAGE_DONE_BY_MECHANIC,
                                                                             GetAllSpellMechanicMask(spellProto));

    // Add flat bonus from spell damage creature
    DoneTotal += m_owner.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_DAMAGE_DONE_CREATURE, creatureTypeMask);

    if (m_owner.GetPowerType() == POWER_MANA)
    {
        UnitAuras::AuraList const& doneFromManaPctAuras = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_DONE_FROM_PCT_POWER);
        if (!doneFromManaPctAuras.empty())
        {
            uint32 maxPower = m_owner.GetMaxPower(POWER_MANA);
            float powerPct = maxPower ? std::min(float(m_owner.GetPower(POWER_MANA)) / maxPower, 1.0f) : 0.0f;
            for (UnitAuras::AuraList::const_iterator itr = doneFromManaPctAuras.begin(); itr != doneFromManaPctAuras.end(); ++itr)
            {
                if (GetSpellSchoolMask(spellProto) & (*itr)->GetModifier()->m_miscvalue)
                {
                    DoneTotalMod *= (100.0f + (*itr)->ExactAmount() * powerPct) / 100.0f;
                }
            }
        }
    }

    // done scripted mod (take it from owner)
    Unit* owner = m_owner.GetOwner();
    if (!owner)
    {
        owner = &m_owner;
    }

    UnitAuras::AuraList const& mOverrideClassScript = owner->Auras().GetAurasByType(SPELL_AURA_OVERRIDE_CLASS_SCRIPTS);
    for (UnitAuras::AuraList::const_iterator i = mOverrideClassScript.begin(); i != mOverrideClassScript.end(); ++i)
    {
        if (!(*i)->isAffectedOnSpell(spellProto))
        {
            continue;
        }

        switch ((*i)->GetModifier()->m_miscvalue)
        {
            case 4418: // Increased Shock Damage
            case 4554: // Increased Lightning Damage
            case 4555: // Improved Moonfire
            case 5142: // Increased Lightning Damage
            case 5147: // Improved Consecration / Libram of Resurgence
            case 5148: // Idol of the Shooting Star
            case 6008: // Increased Lightning Damage
            case 8627: // Totem of Hex
            {
                DoneTotal += (*i)->GetModifier()->m_amount;
                break;
            }
            // Twisted Faith
            case 7377:
            {
                if (pVictim->Auras().GetAura(SPELL_AURA_PERIODIC_DAMAGE, SPELLFAMILY_PRIEST, UI64LIT(0x0000000000008000), 0, m_owner.GetObjectGuid()))
                {
                    DoneTotalMod *= ((*i)->GetModifier()->m_amount + 100.0f) / 100.0f;
                }
                break;
            }
        }
    }

    // the class scripts that follow the victim's health: a direct hit takes them here, a periodic effect at each tick
    if (damagetype != DOT)
    {
        DoneTotalMod *= Spells::LowHealthDamageMultiplier(m_owner, *pVictim, *spellProto);
    }

    DamageDoneContext damageDoneCtx(m_owner, *pVictim, *spellProto, damagetype, DoneTotalMod);
    SpellHandlerRegistry::Game().Dispatch<DamageDoneHook>(spellProto->ID, damageDoneCtx);

    // the rows of the caster's dummy auras, each keyed by its aura's spell: a talent that changes the damage of the
    // spells it covers; a dummy aura of the spell itself (another caster's Bane of Agony, Seed or Haunt on him) is
    // skipped, its row having run above
    UnitAuras::AuraList const& doneDummies = m_owner.Auras().GetAurasByType(SPELL_AURA_DUMMY);
    for (UnitAuras::AuraList::const_iterator i = doneDummies.begin(); i != doneDummies.end(); ++i)
    {
        if ((*i)->GetId() == spellProto->ID)
        {
            continue;
        }

        SpellHandler<DamageDoneHook>::Function const done =
            SpellHandlerRegistry::Game().Find<DamageDoneHook>((*i)->GetId());
        if (done)
        {
            done(damageDoneCtx);
        }
    }

    // Done fixed damage bonus auras; a player's is his spell power by the spell's school
    int32 DoneAdvertisedBenefit = m_owner.GetTypeId() == TYPEID_PLAYER
                                  ? PlayerSpellPowerBenefit(m_owner, spellProto, m_owner.GetWeaponForAttack(BASE_ATTACK, true, false))
                                  : SpellBaseDamageBonusDone(GetSpellSchoolMask(spellProto));

    // Pets just add their bonus damage to their spell damage
    // note that their spell damage is just gain of their own auras
    if (Pet const* pet = ToPet(&m_owner))
    {
        DoneAdvertisedBenefit += pet->GetBonusDamage();
    }

    // apply ap bonus and benefit affected by the spell power coefficient
    DoneTotal = SpellBonusWithCoeffs(spellProto, DoneTotal, DoneAdvertisedBenefit, 0, damagetype, true, SPELL_BONUS_KIND_DAMAGE, stack);

    float tmpDamage = (int32(pdamage) + DoneTotal) * DoneTotalMod;
    // apply spellmod to Done damage (flat and pct)
    if (SpellModMgr* modOwner = m_owner.GetSpellMods())
    {
        modOwner->ApplySpellMod(spellProto->ID, damagetype == DOT ? SPELLMOD_DOT : SPELLMOD_DAMAGE, tmpDamage);
    }

    return tmpDamage > 0 ? uint32(tmpDamage) : 0;
}

/**
 * Calculates target part of spell damage bonuses,
 * will be called on each tick for periodic damage over time auras
 */
uint32 UnitCombat::SpellDamageBonusTaken(Unit* pCaster, SpellEntry const* spellProto, uint32 pdamage, DamageEffectType damagetype, uint32 stack)
{
    if (!spellProto || !pCaster || damagetype == DIRECT_DAMAGE)
    {
        return pdamage;
    }

    int32 TakenTotal = 0;

    // Taken total percent damage auras
    float const TakenTotalMod = Spells::DamageTakenMultiplier(m_owner, *pCaster, *spellProto);

    // Taken fixed damage bonus auras
    int32 TakenAdvertisedBenefit = SpellBaseDamageBonusTaken(GetSpellSchoolMask(spellProto));

    // apply benefit affected by the spell power coefficient
    TakenTotal = pCaster->Combat().SpellBonusWithCoeffs(spellProto, TakenTotal, TakenAdvertisedBenefit, 0, damagetype, false, SPELL_BONUS_KIND_DAMAGE, stack);

    float tmpDamage = (int32(pdamage) + TakenTotal) * TakenTotalMod;

    return tmpDamage > 0 ? uint32(tmpDamage) : 0;
}

/**
 * @brief Computes the unit's advertised spell damage bonus for a school mask.
 *
 * @param schoolMask The spell school mask.
 * @return The advertised damage bonus.
 */
int32 UnitCombat::SpellBaseDamageBonusDone(SpellSchoolMask schoolMask)
{
    int32 DoneAdvertisedBenefit = 0;

    UnitAuras::AuraList const& mOverrideSpellPowerAuras = m_owner.Auras().GetAurasByType(SPELL_AURA_OVERRIDE_SPELL_POWER_BY_AP_PCT);
    if (!mOverrideSpellPowerAuras.empty())
    {
        for (UnitAuras::AuraList::const_iterator itr = mOverrideSpellPowerAuras.begin(); itr != mOverrideSpellPowerAuras.end(); ++itr)
            if (schoolMask & (*itr)->GetModifier()->m_miscvalue)
            {
                DoneAdvertisedBenefit += (*itr)->GetModifier()->m_amount;
            }

        return Combat::SpellPowerFromAttackPower(m_owner.GetTotalAttackPowerValue(BASE_ATTACK), DoneAdvertisedBenefit);
    }

    // ..done
    UnitAuras::AuraList const& mDamageDone = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_DONE);
    for (UnitAuras::AuraList::const_iterator i = mDamageDone.begin(); i != mDamageDone.end(); ++i)
    {
        SpellEquippedItemsEntry const* spellEquip = (*i)->GetSpellProto()->GetSpellEquippedItems();
        if (((*i)->GetModifier()->m_miscvalue & schoolMask) != 0 &&
            (!spellEquip || (spellEquip->EquippedItemClass == -1 &&     // -1 == any item class (not wand then)
            spellEquip->EquippedItemInvTypes == 0)))           //  0 == any inventory type (not wand then)
                DoneAdvertisedBenefit += (*i)->GetModifier()->m_amount;
    }

    if (m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        // Base value
        DoneAdvertisedBenefit += m_owner.GetBaseSpellPowerBonus();

        if (m_owner.GetPowerIndex(POWER_MANA) != INVALID_POWER_INDEX)
        {
            DoneAdvertisedBenefit += std::max(0, int32(m_owner.GetStat(STAT_INTELLECT)) - 10);  // spellpower from intellect
        }

        // Damage bonus from stats
        UnitAuras::AuraList const& mDamageDoneOfStatPercent = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_SPELL_DAMAGE_OF_STAT_PERCENT);
        for (UnitAuras::AuraList::const_iterator i = mDamageDoneOfStatPercent.begin(); i != mDamageDoneOfStatPercent.end(); ++i)
        {
            if ((*i)->GetModifier()->m_miscvalue & schoolMask)
            {
                // stat used stored in miscValueB for this aura
                Stats usedStat = Stats((*i)->GetMiscBValue());
                DoneAdvertisedBenefit += int32(m_owner.GetStat(usedStat) * (*i)->GetModifier()->m_amount / 100.0f);
            }
        }
        // ... and attack power
        UnitAuras::AuraList const& mDamageDonebyAP = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_SPELL_DAMAGE_OF_ATTACK_POWER);
        for (UnitAuras::AuraList::const_iterator i = mDamageDonebyAP.begin(); i != mDamageDonebyAP.end(); ++i)
        {
            if ((*i)->GetModifier()->m_miscvalue & schoolMask)
            {
                DoneAdvertisedBenefit += int32(m_owner.GetTotalAttackPowerValue(BASE_ATTACK) * (*i)->GetModifier()->m_amount / 100.0f);
            }
        }
    }

    // pct spell power modifier
    UnitAuras::AuraList const& mSpellPowerPctAuras = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_INCREASE_SPELL_POWER_PCT);
    for (UnitAuras::AuraList::const_iterator itr = mSpellPowerPctAuras.begin(); itr != mSpellPowerPctAuras.end(); ++itr)
    {
        if (!(*itr)->GetModifier()->m_miscvalue || (*itr)->GetModifier()->m_miscvalue & schoolMask)
        {
            DoneAdvertisedBenefit = int32(DoneAdvertisedBenefit * (100.0f + (*itr)->GetModifier()->m_amount) / 100.0f);
        }
    }

    return DoneAdvertisedBenefit;
}

/**
 * @brief Computes the target's advertised spell damage taken bonus for a school mask.
 *
 * @param schoolMask The spell school mask.
 * @return The advertised taken-damage bonus.
 */
int32 UnitCombat::SpellBaseDamageBonusTaken(SpellSchoolMask schoolMask)
{
    int32 TakenAdvertisedBenefit = 0;

    // ..taken
    UnitAuras::AuraList const& mDamageTaken = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_TAKEN);
    for (UnitAuras::AuraList::const_iterator i = mDamageTaken.begin(); i != mDamageTaken.end(); ++i)
    {
        if (((*i)->GetModifier()->m_miscvalue & schoolMask) != 0)
        {
            TakenAdvertisedBenefit += (*i)->GetModifier()->m_amount;
        }
    }

    return TakenAdvertisedBenefit;
}

/// The crit chance the victim's crit-from-caster auras give this caster: those he put on it whose class mask names the
/// spell. A pet's attacks have the pet's guid, so its owner's auras give it nothing.
static float CritFromCaster(Unit const& victim, ObjectGuid caster, SpellEntry const& spell)
{
    float chance = 0.0f;
    UnitAuras::AuraList const& auras = victim.Auras().GetAurasByType(SPELL_AURA_MOD_CRIT_FROM_CASTER);
    for (UnitAuras::AuraList::const_iterator i = auras.begin(); i != auras.end(); ++i)
    {
        if ((*i)->GetCasterGuid() == caster && (*i)->isAffectedOnSpell(&spell))
        {
            chance += (*i)->GetModifier()->m_amount;
        }
    }
    return chance;
}

/**
 * @brief Checks whether a spell cast critically hits a victim.
 *
 * @param pVictim The spell victim.
 * @param spellProto The spell entry.
 * @param schoolMask The spell school mask.
 * @param attackType The associated attack type.
 * @param damageType SPELL_DIRECT_DAMAGE for a hit, DOT for a periodic tick, HEAL for a heal.
 * @return True if the spell crits; otherwise, false.
 */
bool UnitCombat::IsSpellCrit(Unit* pVictim, SpellEntry const* spellProto, SpellSchoolMask schoolMask,
                       WeaponAttackType attackType, DamageEffectType damageType, bool periodicTick)
{
    // not critting spell
    if (spellProto->HasAttribute(SPELL_ATTR_EX2_CANT_CRIT))
    {
        return false;
    }

    // Creatures do not crit with their spells or abilities, unless it is owned by a player (pet, totem, etc)
    Unit* critSheetOwner = NULL;
    if (m_owner.GetTypeId() != TYPEID_PLAYER)
    {
        Unit* owner = m_owner.GetOwner();
        if (!owner || owner->GetTypeId() != TYPEID_PLAYER)
        {
            return false;
        }

        // a totem of a player (a statue too; none casts a spell that can crit) crits at its owner's spell crit chance,
        // not at a creature's own
        if (m_owner.IsTotem())
        {
            critSheetOwner = owner;
        }
    }

    // a fixture's forced crit or hit, after the rules that bar a crit (a creature's own, a class-none spell); null outside a harness run
    Combat::ForcedOutcome forced = Combat::ForcedOutcome::Hit;
    if (pVictim && Spells::HealRuleDamageClass(spellProto->ID, spellProto->GetDmgClass()) != SPELL_DAMAGE_CLASS_NONE &&
        Combat::TakeForcedOutcome(m_owner.GetObjectGuid(), pVictim->GetObjectGuid(), Combat::ForcedRoll::SpecialCrit, forced))
    {
        return forced == Combat::ForcedOutcome::Crit;
    }

    float crit_chance = 0.0f;
    // a class-none heal the table names rolls as a magic heal
    switch(Spells::HealRuleDamageClass(spellProto->ID, spellProto->GetDmgClass()))
    {
        case SPELL_DAMAGE_CLASS_NONE:
            return false;
        case SPELL_DAMAGE_CLASS_MAGIC:
        {
            if (schoolMask & SPELL_SCHOOL_MASK_NORMAL)
            {
                crit_chance = 0.0f;
            }
            // For other schools
            else if (m_owner.GetTypeId() == TYPEID_PLAYER)
            {
                crit_chance = m_owner.GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + GetFirstSchoolInMask(schoolMask));
            }
            else if (critSheetOwner)
            {
                // the owner's sheet in place of the creature's base chance; the victim's part is added below as for any caster
                crit_chance = critSheetOwner->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + GetFirstSchoolInMask(schoolMask));
            }
            else
            {
                crit_chance = float(m_baseSpellCritChance);
                crit_chance += m_owner.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_SPELL_CRIT_CHANCE_SCHOOL, schoolMask);
                // a creature has no crit field for the all-crit aura (a player's is in his spell crit fields)
                crit_chance += m_owner.Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE);
            }
            // taken
            if (pVictim)
            {
                if (!IsPositiveSpell(spellProto->ID))
                {
                    // Modify critical chance by victim SPELL_AURA_MOD_ATTACKER_SPELL_CRIT_CHANCE
                    crit_chance += pVictim->Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_ATTACKER_SPELL_CRIT_CHANCE, schoolMask);
                    // Modify critical chance by victim SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE
                    crit_chance += pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE);
                }

                // a heal, a hit or a periodic tick alike
                crit_chance += CritFromCaster(*pVictim, m_owner.GetObjectGuid(), *spellProto);

                CritChanceContext critChanceCtx(m_owner, *pVictim, *spellProto, damageType, crit_chance, periodicTick);
                SpellHandlerRegistry::Game().Dispatch<CritChanceHook>(spellProto->ID, critChanceCtx);
            }
            break;
        }
        case SPELL_DAMAGE_CLASS_MELEE:
        case SPELL_DAMAGE_CLASS_RANGED:
        {
            if (pVictim)
            {
                crit_chance = GetUnitCriticalChance(attackType, pVictim);
            }

            crit_chance += m_owner.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_SPELL_CRIT_CHANCE_SCHOOL, schoolMask);

            // a script row of the cast spell, as the magic branch runs it (Curse of Gul'dan: Legion Strike, Felstorm)
            if (pVictim)
            {
                crit_chance += CritFromCaster(*pVictim, m_owner.GetObjectGuid(), *spellProto);

                CritChanceContext critChanceCtx(m_owner, *pVictim, *spellProto, damageType, crit_chance, periodicTick);
                SpellHandlerRegistry::Game().Dispatch<CritChanceHook>(spellProto->ID, critChanceCtx);
            }
            break;
        }
        default:
            return false;
    }
    // percent done
    // only players use intelligence for critical chance computations
    if (SpellModMgr* modOwner = m_owner.GetSpellMods())
    {
        modOwner->ApplySpellMod(spellProto->ID, SPELLMOD_CRITICAL_CHANCE, crit_chance);
    }

    crit_chance = crit_chance > 0.0f ? crit_chance : 0.0f;
    if (roll_chance_f(crit_chance))
    {
        return true;
    }
    return false;
}

/**
 * @brief Applies critical damage bonuses for a spell hit.
 *
 * @param spellProto The spell entry.
 * @param damage The base damage.
 * @param pVictim The victim, if any.
 * @param periodic Whether the damage is a periodic tick (Combat::CriticalBaseClass).
 * @return The damage after critical bonuses.
 */
uint32 UnitCombat::SpellCriticalDamageBonus(SpellEntry const* spellProto, uint32 damage, Unit* pVictim, bool periodic)
{
    uint32 const dmgClass = spellProto->GetDmgClass(); // read once for both tests
    const int32 pctBonus = m_owner.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_CRIT_DAMAGE_BONUS, GetSpellSchoolMask(spellProto));

    // a spell the table names doubles on a critical strike, as a melee-class one does
    int32 crit_bonus = Combat::SpellCritDamageBonusBase(
        damage,
        Spells::CriticalDoubles(spellProto->ID) ? uint32(SPELL_DAMAGE_CLASS_MELEE)
                                                : Combat::CriticalBaseClass(dmgClass, periodic),
        pctBonus);

    // adds additional damage to crit_bonus (from talents)
    if (SpellModMgr* modOwner = m_owner.GetSpellMods())
    {
        modOwner->ApplySpellMod(spellProto->ID, SPELLMOD_CRIT_DAMAGE_BONUS, crit_bonus);
    }

    // The victim's crit damage modifiers: pVictim is nullable and only one of the three
    // aggregators is ever read.
    bool isRangedAttack = false;
    int32 victimRangedCritDamageMod = 0;
    int32 victimMeleeCritDamageMod = 0;
    int32 victimSpellCritDamageMod = 0;
    if (pVictim)
    {
        if (dmgClass >= SPELL_DAMAGE_CLASS_MELEE)
        {
            isRangedAttack = (GetWeaponAttackType(spellProto) == RANGED_ATTACK);
            if (isRangedAttack)
            {
                victimRangedCritDamageMod = pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_RANGED_CRIT_DAMAGE);
            }
            else
            {
                victimMeleeCritDamageMod = pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_MELEE_CRIT_DAMAGE);
            }
        }
        else
        {
            victimSpellCritDamageMod = pVictim->Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_ATTACKER_SPELL_CRIT_DAMAGE, GetSpellSchoolMask(spellProto));
        }
    }

    return Combat::SpellCritDamageBonusTaken(damage, crit_bonus, pVictim != NULL, dmgClass,
                                             isRangedAttack, victimRangedCritDamageMod,
                                             victimMeleeCritDamageMod, victimSpellCritDamageMod);
}

/**
 * @brief Applies critical healing bonuses for a spell heal.
 *
 * @param spellProto The spell entry.
 * @param damage The base healing amount.
 * @param pVictim The healed victim, if any.
 * @return The healing after critical bonuses.
 */
uint32 UnitCombat::SpellCriticalHealingBonus(SpellEntry const* /*spellProto*/, uint32 damage, Unit* /*pVictim*/)
{
    float const criticalHealingMultiplier = m_owner.Auras().GetTotalAuraMultiplier(SPELL_AURA_MOD_CRITICAL_HEALING_AMOUNT);

    return Combat::SpellCriticalHealingBonus(damage, criticalHealingMultiplier);
}

/**
 * The healing multiplier a caster's Deep Healing style auras give a heal on a victim (declared in combat/SpellBonus.h;
 * defined here, beside the loop it was moved from, because the combat leaves hold no include of the aura header).
 */
float Combat::HealingFromHealthPctMultiplier(Unit const& caster, Unit const& victim, SpellEntry const& spell)
{
    float multiplier = 1.0f;
    UnitAuras::AuraList const& auras = caster.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_FROM_PCT_HEALTH);
    if (auras.empty())
    {
        return multiplier;
    }
    uint32 const maxHealth = victim.GetMaxHealth();
    float const missing = maxHealth ? std::max(0.0f, 1.0f - float(victim.GetHealth()) / maxHealth) : 0.0f;
    for (UnitAuras::AuraList::const_iterator i = auras.begin(); i != auras.end(); ++i)
    {
        Aura const* aura = *i;
        if (!aura->isAffectedOnSpell(&spell))
        {
            continue;
        }
        // a player's mastery keeps its fraction (the amount's integer would cut it), as a mastery spell
        // modifier does (Aura constructor)
        float amount = float(aura->GetModifier()->m_amount);
        if (caster.GetTypeId() == TYPEID_PLAYER)
        {
            if (float const coefficient = MasteryCoefficient(aura->GetSpellProto(), aura->GetSpellEffect()))
            {
                amount = Combat::MasteryAmount(coefficient, caster.GetFloatValue(PLAYER_MASTERY));
            }
        }
        multiplier *= (100.0f + amount * missing) / 100.0f;
    }
    return multiplier;
}

/**
 * Calculates caster part of healing spell bonuses,
 * also includes different bonuses dependent from target auras
 */
uint32 UnitCombat::SpellHealingBonusDone(Unit* pVictim, SpellEntry const* spellProto, int32 healamount, DamageEffectType damagetype, uint32 stack, int32* castWord, float* uncut)
{
    // `uncut` receives the done heal with its fraction, for the taken step (SpellHealingBonusTaken)
    // For totems get healing bonus from owner (statue isn't totem in fact)
    if (m_owner.GetTypeId() == TYPEID_UNIT && m_owner.IsTotem() && ((Totem*)&m_owner)->GetTotemType() != TOTEM_STATUE)
        if (Unit* owner = m_owner.GetOwner())
        {
            return owner->Combat().SpellHealingBonusDone(pVictim, spellProto, healamount, damagetype, stack, castWord, uncut);
        }

    // No heal amount for this class spells, unless the table makes the heal a spell heal, nor for a heal the table
    // keeps from the done bonus
    if (Spells::HealRuleDamageClass(spellProto->ID, spellProto->GetDmgClass()) == SPELL_DAMAGE_CLASS_NONE ||
        Spells::HealTakesNoDoneBonus(spellProto->ID))
    {
        if (uncut)
        {
            *uncut = float(std::max(healamount, 0));
        }
        return healamount < 0 ? 0 : healamount;
    }

    // Healing Done
    // Done total percent damage auras
    float  DoneTotalMod = 1.0f;
    int32  DoneTotal = 0;

    // Healing done percent
    bool const noDonePercent = TakesNoDonePercent(m_owner, spellProto);
    UnitAuras::AuraList const& mHealingDonePct = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
    for (UnitAuras::AuraList::const_iterator i = mHealingDonePct.begin(); i != mHealingDonePct.end() && !noDonePercent; ++i)
    {
        DoneTotalMod *= (100.0f + (*i)->GetModifier()->m_amount) / 100.0f;
    }

    // Deep Healing: a heal over time takes it at each tick (Aura::PeriodicTick), for the target's health then; its
    // application (damagetype DOT) leaves it out
    if (pVictim && damagetype != DOT)
    {
        DoneTotalMod *= Combat::HealingFromHealthPctMultiplier(m_owner, *pVictim, *spellProto);
    }

    // the rows of the heal's own done key: a heal reaches them with its victim as a damage spell reaches them in
    // SpellDamageBonusDone; a totem's call has gone to its owner above, so the context's caster is the shaman
    if (pVictim)
    {
        DamageDoneContext healDoneCtx(m_owner, *pVictim, *spellProto, damagetype, DoneTotalMod, castWord);
        SpellHandlerRegistry::Game().Dispatch<DamageDoneHook>(spellProto->ID, healDoneCtx);
    }

    // done scripted mod (take it from owner)
    Unit* owner = m_owner.GetOwner();
    if (!owner)
    {
        owner = &m_owner;
    }
    UnitAuras::AuraList const& mOverrideClassScript = owner->Auras().GetAurasByType(SPELL_AURA_OVERRIDE_CLASS_SCRIPTS);
    for (UnitAuras::AuraList::const_iterator i = mOverrideClassScript.begin(); i != mOverrideClassScript.end(); ++i)
    {
        if (!(*i)->isAffectedOnSpell(spellProto))
        {
            continue;
        }
        switch ((*i)->GetModifier()->m_miscvalue)
        {
            case 4415: // Increased Rejuvenation Healing
            case 4953:
            case 3736: // Hateful Totem of the Third Wind / Increased Lesser Healing Wave / LK Arena (4/5/6) Totem of the Third Wind / Savage Totem of the Third Wind
                DoneTotal += (*i)->GetModifier()->m_amount;
                break;
            case   21: // Test of Faith
            case 6935:
            case 6918:
                if (pVictim->GetHealth() < pVictim->GetMaxHealth() / 2)
                {
                    DoneTotalMod *= ((*i)->GetModifier()->m_amount + 100.0f) / 100.0f;
                }
                break;
            default:
                break;
        }
    }

    // Done fixed damage bonus auras
    int32 DoneAdvertisedBenefit  = SpellBaseHealingBonusDone(GetSpellSchoolMask(spellProto));

    // apply ap bonus and benefit affected by the spell power coefficient
    DoneTotal = SpellBonusWithCoeffs(spellProto, DoneTotal, DoneAdvertisedBenefit, 0, damagetype, true, SPELL_BONUS_KIND_HEAL, stack);

    // use float as more appropriate for negative values and percent applying
    float heal = (healamount + DoneTotal) * DoneTotalMod;
    // apply spellmod to Done amount
    if (SpellModMgr* modOwner = m_owner.GetSpellMods())
    {
        modOwner->ApplySpellMod(spellProto->ID, damagetype == DOT ? SPELLMOD_DOT : SPELLMOD_DAMAGE, heal);
    }

    if (uncut)
    {
        *uncut = std::max(heal, 0.0f);
    }
    return heal < 0 ? 0 : uint32(heal);
}

/**
 * Calculates target part of healing spell bonuses,
 * will be called on each tick for periodic damage over time auras
 */
uint32 UnitCombat::SpellHealingBonusTaken(Unit* pCaster, SpellEntry const* spellProto, float healamount, DamageEffectType damagetype, uint32 stack)
{
    // Healing taken percent, which a heal the table names ignores
    float TakenTotalMod = 1.0f;
    if (!Spells::HealIgnoresTakenPercent(spellProto->ID))
    {
        int32 const healingPctNegative = m_owner.Auras().GetMaxNegativeAuraModifier(SPELL_AURA_MOD_HEALING_PCT);
        int32 const healingPctPositive = m_owner.Auras().GetMaxPositiveAuraModifier(SPELL_AURA_MOD_HEALING_PCT);
        TakenTotalMod = Combat::SpellHealingTakenPercent(healingPctNegative, healingPctPositive);
    }

    // No heal amount for this class spells, unless the table makes the heal a spell heal
    if (Spells::HealRuleDamageClass(spellProto->ID, spellProto->GetDmgClass()) == SPELL_DAMAGE_CLASS_NONE)
    {
        float const taken = healamount * TakenTotalMod;
        return taken < 0 ? 0 : uint32(taken);
    }

    // Healing Done
    // Done total percent damage auras
    int32  TakenTotal = 0;

    // Taken fixed damage bonus auras
    int32 TakenAdvertisedBenefit = SpellBaseHealingBonusTaken(GetSpellSchoolMask(spellProto));

    // apply benefit affected by the spell power coefficient
    TakenTotal = pCaster->Combat().SpellBonusWithCoeffs(spellProto, TakenTotal, TakenAdvertisedBenefit, 0, damagetype, false, SPELL_BONUS_KIND_HEAL, stack);

    // A healing-received aura raises only the heals of the unit that put it on: its caster's.
    UnitAuras::AuraList const& mHealingGet = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_RECEIVED);
    for (UnitAuras::AuraList::const_iterator i = mHealingGet.begin(); i != mHealingGet.end(); ++i)
        if ((*i)->GetCasterGuid() == pCaster->GetObjectGuid() && (*i)->isAffectedOnSpell(spellProto))
        {
            TakenTotalMod *= ((*i)->GetModifier()->m_amount + 100.0f) / 100.0f;
        }

    // use float as more appropriate for negative values and percent applying
    float heal = (healamount + TakenTotal) * TakenTotalMod;

    return heal < 0 ? 0 : uint32(heal);
}

/**
 * @brief Computes the unit's advertised healing bonus for a school mask.
 *
 * @param schoolMask The spell school mask.
 * @return The advertised healing bonus.
 */
int32 UnitCombat::SpellBaseHealingBonusDone(SpellSchoolMask schoolMask)
{
    int32 AdvertisedBenefit = 0;

    UnitAuras::AuraList const& mOverrideSpellPowerAuras = m_owner.Auras().GetAurasByType(SPELL_AURA_OVERRIDE_SPELL_POWER_BY_AP_PCT);
    if (!mOverrideSpellPowerAuras.empty())
    {
        for (UnitAuras::AuraList::const_iterator itr = mOverrideSpellPowerAuras.begin(); itr != mOverrideSpellPowerAuras.end(); ++itr)
            if (schoolMask & (*itr)->GetModifier()->m_miscvalue)
            {
                AdvertisedBenefit += (*itr)->GetModifier()->m_amount;
            }

        return Combat::SpellPowerFromAttackPower(m_owner.GetTotalAttackPowerValue(BASE_ATTACK), AdvertisedBenefit);
    }

    UnitAuras::AuraList const& mHealingDone = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE);
    for (UnitAuras::AuraList::const_iterator i = mHealingDone.begin(); i != mHealingDone.end(); ++i)
        if (!(*i)->GetModifier()->m_miscvalue || ((*i)->GetModifier()->m_miscvalue & schoolMask) != 0)
        {
            AdvertisedBenefit += (*i)->GetModifier()->m_amount;
        }

    // Healing bonus of spirit, intellect and strength
    if (m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        // Base value
        AdvertisedBenefit += m_owner.GetBaseSpellPowerBonus();

        if (m_owner.GetPowerIndex(POWER_MANA) != INVALID_POWER_INDEX)
        {
            AdvertisedBenefit += std::max(0, int32(m_owner.GetStat(STAT_INTELLECT)) - 10);  // spellpower from intellect
        }

        // Healing bonus from stats
        UnitAuras::AuraList const& mHealingDoneOfStatPercent = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_SPELL_HEALING_OF_STAT_PERCENT);
        for (UnitAuras::AuraList::const_iterator i = mHealingDoneOfStatPercent.begin(); i != mHealingDoneOfStatPercent.end(); ++i)
        {
            // stat used dependent from misc value (stat index)
            Stats usedStat = Stats((*i)->GetSpellProto()->GetEffectMiscValue((*i)->GetEffIndex()));
            AdvertisedBenefit += int32(m_owner.GetStat(usedStat) * (*i)->GetModifier()->m_amount / 100.0f);
        }

        // ... and attack power
        UnitAuras::AuraList const& mHealingDonebyAP = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_SPELL_HEALING_OF_ATTACK_POWER);
        for (UnitAuras::AuraList::const_iterator i = mHealingDonebyAP.begin(); i != mHealingDonebyAP.end(); ++i)
            if ((*i)->GetModifier()->m_miscvalue & schoolMask)
            {
                AdvertisedBenefit += int32(m_owner.GetTotalAttackPowerValue(BASE_ATTACK) * (*i)->GetModifier()->m_amount / 100.0f);
            }
    }

    // pct spell power modifier
    UnitAuras::AuraList const& mSpellPowerPctAuras = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_INCREASE_SPELL_POWER_PCT);
    for (UnitAuras::AuraList::const_iterator itr = mSpellPowerPctAuras.begin(); itr != mSpellPowerPctAuras.end(); ++itr)
    {
        if (!(*itr)->GetModifier()->m_miscvalue || (*itr)->GetModifier()->m_miscvalue & schoolMask)
        {
            AdvertisedBenefit = int32(AdvertisedBenefit * (100.0f + (*itr)->GetModifier()->m_amount) / 100.0f);
        }
    }

    return AdvertisedBenefit;
}

/**
 * @brief Computes the target's advertised healing taken bonus for a school mask.
 *
 * @param schoolMask The spell school mask.
 * @return The advertised healing taken bonus.
 */
int32 UnitCombat::SpellBaseHealingBonusTaken(SpellSchoolMask schoolMask)
{
    int32 AdvertisedBenefit = 0;
    UnitAuras::AuraList const& mDamageTaken = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING);
    for (UnitAuras::AuraList::const_iterator i = mDamageTaken.begin(); i != mDamageTaken.end(); ++i)
        if ((*i)->GetModifier()->m_miscvalue & schoolMask)
        {
            AdvertisedBenefit += (*i)->GetModifier()->m_amount;
        }

    return AdvertisedBenefit;
}

/**
 * Calculates caster part of melee damage bonuses,
 * also includes different bonuses dependent from target auras
 *
 * A periodic damage aura of a player or a pet takes the step on an amount of 0 too: its value may be its coefficient
 * terms alone (Censure: base points 0, its spell power and attack power shares a stack), which the step adds as it adds
 * them to any amount. It ends at 0 below when the spell holds none, and a damage over time of a school with no
 * physical bit takes the done percents of its own school (Inquisition reaches Censure): Combat::DonePercentFitsSchool.
 */
uint32 UnitCombat::MeleeDamageBonusDone(Unit* pVictim, uint32 pdamage, WeaponAttackType attType, SpellEntry const* spellProto, DamageEffectType damagetype, uint32 stack, int32* castWord)
{
    if (!pVictim || (spellProto && (spellProto->HasAttribute(SPELL_ATTR_EX6_NO_DMG_MODS) ||
                                    Spells::DamageTakesNoDoneBonus(spellProto->ID))))
    {
        return pdamage;
    }

    bool const periodic = spellProto && damagetype == DOT;
    if (pdamage == 0 && !(periodic && Combat::PeriodicDamageTakesDoneStep(pdamage, m_owner.GetTypeId() == TYPEID_PLAYER || m_owner.IsPet())))
    {
        return pdamage;
    }

    // differentiate for weapon damage based spells
    bool isWeaponDamageBasedSpell = !(spellProto && (damagetype == DOT || IsSpellHaveEffect(spellProto, SPELL_EFFECT_SCHOOL_DAMAGE)));
    Item*  pWeapon          = m_owner.GetWeaponForAttack(attType, true, false);
    uint32 creatureTypeMask = pVictim->GetCreatureTypeMask();
    uint32 schoolMask       = spellProto ? spellProto->SchoolMask : uint32(m_owner.GetMeleeDamageSchoolMask());

    // FLAT damage bonus auras
    // =======================
    int32 DoneFlat  = 0;
    int32 APbonus   = 0;

    // ..done flat, already included in weapon damage based spells; a player's is his spell power by the spell's school
    if (!isWeaponDamageBasedSpell && m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        DoneFlat = PlayerSpellPowerBenefit(m_owner, spellProto, pWeapon);
    }
    else if (!isWeaponDamageBasedSpell)
    {
        UnitAuras::AuraList const& mModDamageDone = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_DONE);
        for (UnitAuras::AuraList::const_iterator i = mModDamageDone.begin(); i != mModDamageDone.end(); ++i)
        {
            if ((*i)->GetModifier()->m_miscvalue & schoolMask &&                         // schoolmask has to fit with the intrinsic spell school
                (*i)->GetModifier()->m_miscvalue & m_owner.GetMeleeDamageSchoolMask() &&         // AND schoolmask has to fit with weapon damage school (essential for non-physical spells)
                (((*i)->GetSpellProto()->GetEquippedItemClass() == -1) ||                 // general, weapon independent
                (pWeapon && pWeapon->IsFitToSpellRequirements((*i)->GetSpellProto()))))  // OR used weapon fits aura requirements
            {
                DoneFlat += (*i)->GetModifier()->m_amount;
            }
        }

        // Pets just add their bonus damage to their melee damage
        if (Pet const* pet = ToPet(&m_owner))
        {
            DoneFlat += pet->GetBonusDamage();
        }
    }

    // The creature-type and attack-power aggregators, gathered under the original guards.
    int32 const damageDoneCreatureMod = m_owner.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_DAMAGE_DONE_CREATURE, creatureTypeMask);
    int32 victimRangedApAttackerBonus = 0;
    int32 rangedApVersusMod = 0;
    int32 victimMeleeApAttackerBonus = 0;
    int32 meleeApVersusMod = 0;
    if (attType == RANGED_ATTACK)
    {
        // the hunters' marks do not add up, and Expose Weakness stacks with the highest of them
        std::vector<Combat::AttackerApBonus> held;
        for (Aura const* aura : pVictim->Auras().GetAurasByType(SPELL_AURA_RANGED_ATTACK_POWER_ATTACKER_BONUS))
        {
            held.push_back({ aura->GetId(), aura->GetModifier()->m_amount });
        }
        victimRangedApAttackerBonus = Combat::RangedAttackerApBonus(held);
        rangedApVersusMod = m_owner.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_RANGED_ATTACK_POWER_VERSUS, creatureTypeMask);
    }
    else
    {
        victimMeleeApAttackerBonus = pVictim->Auras().GetTotalAuraModifier(SPELL_AURA_MELEE_ATTACK_POWER_ATTACKER_BONUS);
        meleeApVersusMod = m_owner.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_MELEE_ATTACK_POWER_VERSUS, creatureTypeMask);
    }

    Combat::MeleeDamageDoneParts const doneParts = Combat::MeleeDamageDoneBase(DoneFlat, APbonus, attType,
            damageDoneCreatureMod, victimRangedApAttackerBonus, rangedApVersusMod,
            victimMeleeApAttackerBonus, meleeApVersusMod);
    DoneFlat = doneParts.DoneFlat;
    APbonus = doneParts.APbonus;
    float DonePercent = doneParts.DonePercent;

    // ..done pct, already included in weapon damage based spells
    if (spellProto && TakesNoDonePercent(m_owner, spellProto))
    {
        // none: the spell carries SPELL_ATTR_EX3_NO_DONE_BONUS
    }
    else if (!isWeaponDamageBasedSpell)
    {
        UnitAuras::AuraList const& mModDamagePercentDone = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
        for (UnitAuras::AuraList::const_iterator i = mModDamagePercentDone.begin(); i != mModDamagePercentDone.end(); ++i)
        {
            // the school has to fit with the intrinsic spell school AND with the weapon damage school (essential for
            // non-physical hits); a damage over time with no physical school takes its own school's alone
            if (Combat::DonePercentFitsSchool((*i)->GetModifier()->m_miscvalue, schoolMask, m_owner.GetMeleeDamageSchoolMask(), damagetype == DOT) &&
                !Spells::RaidEffectOutdone(**i) &&
                (((*i)->GetSpellProto()->GetEquippedItemClass()) == -1 ||                 // general, weapon independent
                (pWeapon && pWeapon->IsFitToSpellRequirements((*i)->GetSpellProto()))))  // OR used weapon fits aura requirements
            {
                DonePercent *= ((*i)->ExactAmount() + 100.0f) / 100.0f;
            }
        }

        if (attType == OFF_ATTACK)
        {
            DonePercent *= m_owner.GetModifierValue(UNIT_MOD_DAMAGE_OFFHAND, TOTAL_PCT);                     // no school check required
        }
    }
    else if (spellProto && (schoolMask & ~uint32(SPELL_SCHOOL_MASK_NORMAL)))
    {
        // A weapon damage based spell of a magic school: an aura whose misc holds the physical school is already in the
        // weapon's damage (HandleModDamagePercentDone), one that holds none and holds the spell's school is not, and is
        // applied here (the mastery Enhanced Elements, Flametongue Weapon's percent).
        UnitAuras::AuraList const& mModDamagePercentDone = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
        for (UnitAuras::AuraList::const_iterator i = mModDamagePercentDone.begin(); i != mModDamagePercentDone.end(); ++i)
        {
            if (!((*i)->GetModifier()->m_miscvalue & SPELL_SCHOOL_MASK_NORMAL) &&
                ((*i)->GetModifier()->m_miscvalue & schoolMask) &&
                (((*i)->GetSpellProto()->GetEquippedItemClass()) == -1 ||
                (pWeapon && pWeapon->IsFitToSpellRequirements((*i)->GetSpellProto()))))
            {
                DonePercent *= ((*i)->ExactAmount() + 100.0f) / 100.0f;
            }
        }
    }

    if (!spellProto)
    {
        // apply SPELL_AURA_MOD_AUTOATTACK_DAMAGE for white damage
        UnitAuras::AuraList const& mModAutoAttackDamageAuras = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_AUTOATTACK_DAMAGE);
        for (UnitAuras::AuraList::const_iterator i = mModAutoAttackDamageAuras.begin(); i != mModAutoAttackDamageAuras.end(); ++i)
        {
            if ((*i)->GetSpellProto()->GetEquippedItemClass() == -1 ||                  // general, weapon independent
                (pWeapon && pWeapon->IsFitToSpellRequirements((*i)->GetSpellProto())))  // OR used weapon fits aura requirements
            {
                DonePercent *= ((*i)->GetModifier()->m_amount + 100.0f) / 100.0f;
            }
        }
    }

    // ..done pct (by creature type mask)
    DonePercent *= m_owner.Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_DONE_VERSUS, creatureTypeMask);

    // the rows of the spell's own done-damage key: a melee-class spell reaches them here as a magic spell reaches them in
    // SpellDamageBonusDone
    if (spellProto)
    {
        // as SpellDamageBonusDone takes it
        DonePercent *= m_owner.Auras().GetTotalAuraMultiplierByMiscValueForMask(SPELL_AURA_MOD_DAMAGE_DONE_BY_MECHANIC,
                                                                                GetAllSpellMechanicMask(spellProto));
        DamageDoneContext damageDoneCtx(m_owner, *pVictim, *spellProto, damagetype, DonePercent, castWord);
        SpellHandlerRegistry::Game().Dispatch<DamageDoneHook>(spellProto->ID, damageDoneCtx);
    }

    // special dummys/class scripts and other effects
    // =============================================
    // .. done (class scripts)
    UnitAuras::AuraList const& mclassScritAuras = m_owner.Auras().GetAurasByType(SPELL_AURA_OVERRIDE_CLASS_SCRIPTS);
    for (UnitAuras::AuraList::const_iterator i = mclassScritAuras.begin(); i != mclassScritAuras.end(); ++i)
    {
        switch ((*i)->GetMiscValue())
        {
                // Dirty Deeds
            case 6427:
            case 6428:
                if (pVictim->Auras().HasAuraState(AURA_STATE_HEALTHLESS_35_PERCENT))
                {
                    Aura* eff0 = m_owner.Auras().GetAura((*i)->GetId(), EFFECT_INDEX_0);
                    if (!eff0 || (*i)->GetEffIndex() != EFFECT_INDEX_1)
                    {
                        sLog.outError("Spell structure of DD (%u) changed.", (*i)->GetId());
                        continue;
                    }

                    // effect 0 have expected value but in negative state
                    DonePercent *= (-eff0->GetModifier()->m_amount + 100.0f) / 100.0f;
                }
                break;
        }
    }

    // final calculation
    // =================

    float DoneTotal = 0.0f;

    // scaling of non weapon based spells
    if (!isWeaponDamageBasedSpell)
    {
        // apply ap bonus and benefit affected by the spell power coefficient
        DoneTotal = SpellBonusWithCoeffs(spellProto, DoneTotal, DoneFlat, APbonus, damagetype, true, SPELL_BONUS_KIND_DAMAGE, stack);
    }
    // weapon damage based spells
    else if (APbonus || DoneFlat)
    {
        bool normalized = spellProto ? IsSpellHaveEffect(spellProto, SPELL_EFFECT_NORMALIZED_WEAPON_DMG) : false;
        float const apMultiplier = GetAPMultiplier(attType, normalized);

        // the switch only chooses WHICH UnitMods the TOTAL_PCT read uses, so it stays here
        UnitMods unitMod;
        switch (attType)
        {
            default:
            case BASE_ATTACK:   unitMod = UNIT_MOD_DAMAGE_MAINHAND; break;
            case OFF_ATTACK:    unitMod = UNIT_MOD_DAMAGE_OFFHAND;  break;
            case RANGED_ATTACK: unitMod = UNIT_MOD_DAMAGE_RANGED;   break;
        }
        float const damageTotalPct = m_owner.GetModifierValue(unitMod, TOTAL_PCT);

        DoneTotal = Combat::MeleeDamageDoneWeaponBased(DoneTotal, APbonus, DoneFlat,
                                                       apMultiplier, damageTotalPct);
    }

    // an amount of 0 that no coefficient term lifts ends at 0: the step ran on it only for the terms
    if (Combat::PeriodicDamageEndsAtZero(pdamage, DoneTotal))
    {
        return 0;
    }

    // the coefficient shares above are already for every stack; the weapon's part is for one
    float tmpDamage = float(int32(pdamage) + DoneTotal * (isWeaponDamageBasedSpell ? int32(stack) : 1)) * DonePercent;

    // apply spellmod to Done damage
    if (spellProto)
    {
        if (SpellModMgr* modOwner = m_owner.GetSpellMods())
        {
            modOwner->ApplySpellMod(spellProto->ID, damagetype == DOT ? SPELLMOD_DOT : SPELLMOD_DAMAGE, tmpDamage);
        }
    }

    // bonus result can be negative
    return tmpDamage > 0 ? uint32(tmpDamage) : 0;
}

/**
 * Calculates target part of melee damage bonuses,
 * will be called on each tick for periodic damage over time auras
 */
uint32 UnitCombat::MeleeDamageBonusTaken(Unit* pCaster, uint32 pdamage, WeaponAttackType attType, SpellEntry const* spellProto, DamageEffectType damagetype, uint32 stack)
{
    if (!pCaster)
    {
        return pdamage;
    }

    if (pdamage == 0)
    {
        return pdamage;
    }

    // differentiate for weapon damage based spells
    bool isWeaponDamageBasedSpell = !(spellProto && (damagetype == DOT || IsSpellHaveEffect(spellProto, SPELL_EFFECT_SCHOOL_DAMAGE)));
    // a swing has its attacker's school
    uint32 schoolMask       = spellProto ? spellProto->SchoolMask : uint32(pCaster->GetMeleeDamageSchoolMask());
    uint32 mechanicMask     = spellProto ? GetAllSpellMechanicMask(spellProto) : 0;

    if (spellProto)
    {
        mechanicMask |= Spells::AddedMechanicMask(spellProto->ID);
    }

    // The melee/ranged aggregators, gathered under the original guard: the body reads
    // exactly one arm of each pair, so the other stays neutral.
    int32 rangedDamageTakenMod = 0;
    int32 meleeDamageTakenMod = 0;
    float rangedDamageTakenPct = 1.0f;
    float meleeDamageTakenPct = 1.0f;
    if (attType == RANGED_ATTACK)
    {
        rangedDamageTakenMod = m_owner.Auras().GetTotalAuraModifier(SPELL_AURA_MOD_RANGED_DAMAGE_TAKEN);
        rangedDamageTakenPct = m_owner.Auras().GetTotalAuraMultiplier(SPELL_AURA_MOD_RANGED_DAMAGE_TAKEN_PCT);
    }
    else
    {
        meleeDamageTakenMod = m_owner.Auras().GetTotalAuraModifier(SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN);
        meleeDamageTakenPct = m_owner.Auras().GetTotalAuraMultiplier(SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN_PCT);
    }

    int32 const damageTakenSchoolMod = m_owner.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_DAMAGE_TAKEN, schoolMask);
    float const damagePercentTakenMultiplier = Spells::DamagePercentTaken(m_owner, schoolMask);
    float const mechanicDamageTakenMultiplier = m_owner.Auras().GetTotalAuraMultiplierByMiscValueForMask(SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, mechanicMask);

    // ..taken pct (aoe avoidance)
    bool const isAreaOfEffectSpell = spellProto && IsAreaOfEffectSpell(spellProto);
    float aoeDamageAvoidanceMultiplier = 1.0f;
    bool isPet = false;
    float petAoeDamageAvoidanceMultiplier = 1.0f;
    if (isAreaOfEffectSpell)
    {
        aoeDamageAvoidanceMultiplier = m_owner.Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE, schoolMask);
        // a pet's avoidance is against creatures' area attacks, not a player's or his summons'
        isPet = m_owner.IsPet() && !pCaster->IsCharmerOrOwnerPlayerOrPlayerItself();
        if (isPet)
        {
            petAoeDamageAvoidanceMultiplier = m_owner.Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_PET_AOE_DAMAGE_AVOIDANCE, schoolMask);
        }
    }

    Combat::MeleeDamageTakenParts const takenParts = Combat::MeleeDamageTaken(attType,
            rangedDamageTakenMod, meleeDamageTakenMod, damageTakenSchoolMod,
            damagePercentTakenMultiplier, mechanicDamageTakenMultiplier,
            rangedDamageTakenPct, meleeDamageTakenPct, isAreaOfEffectSpell,
            aoeDamageAvoidanceMultiplier, isPet, petAoeDamageAvoidanceMultiplier);
    int32 TakenFlat = takenParts.TakenFlat;
    float TakenPercent = takenParts.TakenPercent;

    // special dummys/class scripts and other effects
    // =============================================

    // .. taken (dummy auras)
    UnitAuras::AuraList const& mDummyAuras = m_owner.Auras().GetAurasByType(SPELL_AURA_DUMMY);
    for (UnitAuras::AuraList::const_iterator i = mDummyAuras.begin(); i != mDummyAuras.end(); ++i)
    {
        MeleeDamageTakenContext ctx(&m_owner, TakenPercent, i);
        if (SpellHandlerRegistry::Game().Dispatch<MeleeDamageTakenSite>((*i)->GetId(), ctx).IsLoopContinue())
        {
            continue;
        }
    }

    // .. taken (a debuff that raises the damage of its caster's spells of its mask, as Spells::DamageTakenMultiplier reads it)
    if (spellProto)
    {
        UnitAuras::AuraList const& mOwnerTaken = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_FROM_CASTER);
        for (UnitAuras::AuraList::const_iterator i = mOwnerTaken.begin(); i != mOwnerTaken.end(); ++i)
        {
            if ((*i)->GetCasterGuid() == pCaster->GetObjectGuid() && (*i)->isAffectedOnSpell(spellProto))
            {
                TakenPercent *= ((*i)->GetModifier()->m_amount + 100.0f) / 100.0f;
            }
        }
    }
    else if (attType != RANGED_ATTACK)
    {
        // a white melee swing: what its attacker's own mark on the unit raises it by
        TakenPercent *= Spells::MeleeDamageFromCaster(m_owner, *pCaster);
    }

    // .. taken (the attacker's bonus against an aura state the unit is in; read here, at every swing, hit and tick)
    TakenPercent *= Spells::DamageToAuraState(*pCaster, m_owner);

    // final calculation
    // =================

    // scaling of non weapon based spells
    if (!isWeaponDamageBasedSpell)
    {
        // apply benefit affected by the spell power coefficient
        TakenFlat = pCaster->Combat().SpellBonusWithCoeffs(spellProto, 0, TakenFlat, 0, damagetype, false, SPELL_BONUS_KIND_DAMAGE);
    }

    float tmpDamage = float(int32(pdamage) + TakenFlat * int32(stack)) * TakenPercent;

    // bonus result can be negative
    return tmpDamage > 0 ? uint32(tmpDamage) : 0;
}
