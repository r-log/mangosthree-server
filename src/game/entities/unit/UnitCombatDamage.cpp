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
#include <cmath>
#include <utility>
#include <vector>
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "combat/ArmorReduction.h"
#include "combat/Block.h"
#include "combat/DeathPrevention.h"
#include "combat/SpellBonus.h"
#include "combat/ForcedMeleeOutcome.h"
#include "combat/MagicResistance.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "data/dbc/DBCStores.h"
#include "maps/GridMap.h"
#include "Utilities/ObjectGuid.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/DamageTables.h"
#include "data/world/QuestDef.h"
#include "entities/player/Player.h"
#include "entities/creature/Creature.h"
#include "ai/CreatureAI.h"
#include "ai/PetAssist.h"
#include "maps/InstanceData.h"
#include "maps/Map.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "data/hooks/BattleGroundHooks.h"
#include "data/hooks/OutdoorPvPHooks.h"
#include "data/hooks/GroupHooks.h"
#include "combat/Formulas.h"
#include "Utilities/Util.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "data/world/CreatureLinkingMgr.h"
#include "Time/GameTime.h"
#include "maps/CreatureLinkingHolder.h"
#include "entities/player/ClientCallbacks.h"
#include "entities/player/inventory/ItemCallbacks.h"
#include "combat/HostileRefManager.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"
#include "combat/DamageInfo.h"

#include <math.h>
#include <stdarg.h>

namespace
{
    /// Spirit of Redemption, the Holy talent: a passive that the client's data gives one school absorb effect. It takes
    /// no part of a blow, and DealDamage looks for it at a priest's killing blow to start the form (27827).
    uint32 const SPIRIT_OF_REDEMPTION_TALENT = 20711;

    /// Cheating Death, the rogue's after a save by Cheat Death: a dummy aura whose amount is the percent, below zero, of
    /// every hit and tick a player holding it absorbs.
    uint32 const CHEATING_DEATH = 45182;

    /// Spirit of Redemption's form: the priest who holds it takes no damage (DealDamage) but the form's own end.
    uint32 const SPIRIT_OF_REDEMPTION_FORM = 27827;

    /// The form's spirit aura, whose removal kills him (aura 176): its damage passes the form's guard, so a removal
    /// that takes it off before the form (`.unaura all` goes by spell id) still ends in his death.
    uint32 const SPIRIT_OF_REDEMPTION_SPIRIT = 27795;

    /// The amount of `holder`'s aura of `effect`; `fallback` when `effect` is -1, 0 when the holder has no aura there.
    int32 DeathPreventionAmount(SpellAuraHolder const* holder, int8 effect, int32 fallback)
    {
        if (effect < 0)
        {
            return fallback;
        }
        Aura* aura = holder->GetAuraByEffectIndex(SpellEffectIndex(effect));
        return aura ? aura->GetModifier()->m_amount : 0;
    }

    /// Whether a hit spends the damage shield `first` before `second` (Spells::AbsorbSpendOrder).
    bool SpentBefore(Aura const* first, Aura const* second)
    {
        return Spells::AbsorbSpendOrder(first->GetId()) < Spells::AbsorbSpendOrder(second->GetId());
    }

    /// The clients around `holder`'s target are told the amounts its effects hold now, when it sits in a visible slot
    /// and its update sends them (AFLAG_EFFECT_AMOUNT_SEND).
    void SendShieldAmounts(SpellAuraHolder const& holder)
    {
        if (holder.GetAuraSlot() < MAX_AURAS && (holder.GetAuraFlags() & AFLAG_EFFECT_AMOUNT_SEND))
        {
            holder.SendAuraUpdate(false);
        }
    }
}

/**
 * @brief Reduces physical damage by the victim's effective armor.
 *
 * @param pVictim The victim whose armor is used.
 * @param damage The incoming physical damage.
 * @return The reduced damage amount.
 */
uint32 UnitCombat::CalcArmorReducedDamage(Unit* pVictim, const uint32 damage)
{
    // The armor the attacker's own armor-ignoring auras on the victim leave (Colossus Smash, aura 345)
    bool const victimIsPlayer = pVictim->GetTypeId() == TYPEID_PLAYER;
    int32 summedBypass = 0;
    UnitAuras::AuraList const& bypassAuras = pVictim->Auras().GetAurasByType(SPELL_AURA_MOD_IGNORE_ARMOR_PCT);
    for (UnitAuras::AuraList::const_iterator itr = bypassAuras.begin(); itr != bypassAuras.end(); ++itr)
    {
        if ((*itr)->GetCasterGuid() == m_owner.GetObjectGuid())
        {
            summedBypass += Combat::ArmorBypassHolderAmount((*itr)->GetId(), (*itr)->GetModifier()->m_amount, victimIsPlayer);
        }
    }
    uint32 const victimArmor = Combat::ArmorAfterBypass(
        pVictim->GetArmor(), Combat::ArmorBypassPercent(summedBypass));
    int32 const targetResistanceMod = m_owner.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_TARGET_RESISTANCE, SPELL_SCHOOL_MASK_NORMAL);
    bool const isPlayer = m_owner.GetTypeId() == TYPEID_PLAYER;
    uint32 const victimLevel = pVictim->getLevel(); // read twice by the body
    uint32 const attackerLevel = m_owner.getLevel(); // read twice by the body

    float armorPenetrationPct = 0.0f;
    if (isPlayer)
    {
        armorPenetrationPct = m_owner.GetArmorPenetrationPct();
    }

    return Combat::ArmorReducedDamage(damage, victimArmor, targetResistanceMod, isPlayer,
                                      attackerLevel, victimLevel, armorPenetrationPct);
}

int32 Combat::ResistanceAgainst(Unit const& victim, Unit const& caster, uint32 schoolMask)
{
    int32 penetration = 0;
    if (Player const* casterPlayer = caster.ToPlayer())
    {
        penetration = casterPlayer->GetSpellPenetrationItemMod();
    }
    // a spell of two schools meets the lower of the victim's resistances in them
    int32 lowest = -1;
    for (uint32 school = SPELL_SCHOOL_HOLY; school < MAX_SPELL_SCHOOL; ++school)
    {
        if (schoolMask & (1 << school))
        {
            int32 const held = int32(victim.GetResistance(SpellSchools(school)));
            lowest = lowest < 0 ? held : std::min(lowest, held);
        }
    }
    return EffectiveResistance(std::max(lowest, 0),
                               caster.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_TARGET_RESISTANCE, SpellSchoolMask(schoolMask)),
                               penetration);
}

float Combat::ResistShareOfCritical(Unit& caster, SpellEntry const* spellProto, Unit& victim, bool periodic)
{
    uint32 const critical = caster.Combat().SpellCriticalDamageBonus(spellProto, 10000, &victim, periodic);
    return critical > 10000 ? 10000.0f / critical : 1.0f;
}

/**
 * @brief Calculates resistance, absorbs, and split-damage effects for incoming damage.
 *
 * A blow that would still kill the unit after them meets its death-prevention auras (DeathPreventionFor): one of them
 * may save him, and what it absorbs of the blow is counted in `absorb`. The Spirit of Redemption talent's absorb takes
 * nothing of a blow and keeps its amount, so that DealDamage finds the talent on the priest at his killing blow.
 *
 * @param pCaster The attacking caster.
 * @param schoolMask The incoming damage school mask.
 * @param damagetype The damage effect type.
 * @param damage The incoming damage amount.
 * @param absorb Output absorbed amount.
 * @param resist Output resisted amount.
 * @param canReflect Whether the absorb loop may reflect the damage back at the caster.
 * @param canResist Whether the unit's resistance may take a part of magic damage.
 * @param resistShare The share of `damage` that is logged as the hit the resisted step is taken from: below 1 for a
 * critical hit, whose resisted part is taken off before the critical bonus. The step still comes off all of `damage`
 * (the bonus of the resisted part goes with it); `resist` is the logged part, without the bonus.
 * @param takenByResist Set to what the step takes off `damage`: more than `resist` when `resistShare` is below 1.
 */
void UnitCombat::CalculateDamageAbsorbAndResist(Unit* pCaster, SpellSchoolMask schoolMask, DamageEffectType damagetype, const uint32 damage, uint32* absorb, uint32* resist, bool canReflect, bool canResist,
                                                float resistShare, uint32* takenByResist)
{
    if (takenByResist)
    {
        *takenByResist = 0;
    }

    if (!pCaster || !m_owner.IsAlive() || !damage)
    {
        return;
    }

    // what the resisted step takes off the hit
    uint32 taken = 0;

    // Magic damage, check for resists
    if (canResist && (schoolMask & SPELL_SCHOOL_MASK_NORMAL) == 0)
    {
        // The victim's resistance in the school, less the caster's target-resistance auras and its player's spell
        // penetration, as an average share of the damage taken (the 4.3.4 client's R / (R + K) from the caster's level,
        // at most 75%), lost in 10% steps around that average
        int32 const resistance = Combat::ResistanceAgainst(m_owner, *pCaster, schoolMask);
        float const average = Combat::AverageResistance(resistance, pCaster->getLevel());

        // one draw per magic damage hit, whatever the resistance (the fixture's forced Hit is "no step")
        uint32 tenths = 0;
        Combat::ForcedOutcome forced = Combat::ForcedOutcome::Hit;
        if (!Combat::TakeForcedOutcome(pCaster->GetObjectGuid(), m_owner.GetObjectGuid(), Combat::ForcedRoll::PartialResist, forced,
                                       int32(average * 10000.0f)))
        {
            tenths = Combat::PartialResistTenths(average, urand(0, 9999));
        }
        *resist += uint32(uint64(uint32(damage * resistShare)) * tenths / 10);
        if (*resist > damage)
        {
            *resist = damage;
        }
        taken = std::min(uint32(uint64(damage) * tenths / 10), damage);
    }
    else
    {
        *resist = 0;
    }

    if (takenByResist)
    {
        *takenByResist = taken;
    }

    int32 RemainingDamage = damage - taken;

    // Cheating Death takes its part before the shields: retail 4.3.4 logs 80% of every hit and tick as absorbed
    if (m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        if (Aura const* cheating = m_owner.Auras().GetAura(CHEATING_DEATH, EFFECT_INDEX_0))
        {
            int32 const percent = std::min(std::max(-cheating->GetModifier()->m_amount, 0), 100);
            RemainingDamage -= int32(int64(RemainingDamage) * percent / 100);
        }
    }

    // Get unit state (need for some absorb check)
    uint32 unitflag = m_owner.GetUInt32Value(UNIT_FIELD_FLAGS);
    // Reflect damage spells (not cast any damage spell in aura lookup)
    uint32 reflectSpell = 0;
    int32  reflectDamage = 0;
    Aura*  reflectTriggeredBy = NULL;                       // expected as not expired at reflect as in current cases

    // Need remove expired auras after
    bool existExpired = false;

    // Incanter's Absorption, for converting to spell power
    int32 incanterAbsorption = 0;

    // The death-prevention auras the blow meets, with their rows
    std::vector<std::pair<Aura*, DeathPreventionRow const*> > deathPreventions;

    // The shields the hit took points from and left standing, in the order it spent them
    std::vector<Aura*> drained;

    // absorb without mana cost, the shields in the order a hit spends them: those Spells::AbsorbSpendOrder places
    // first, then every other in the order it was applied
    UnitAuras::AuraList const& vSchoolAbsorb = m_owner.Auras().GetAurasByType(SPELL_AURA_SCHOOL_ABSORB);
    std::vector<Aura*> spendOrder(vSchoolAbsorb.begin(), vSchoolAbsorb.end());
    if (spendOrder.size() > 1)
    {
        std::stable_sort(spendOrder.begin(), spendOrder.end(), SpentBefore);
    }
    // Asks the aura's AbsorbHook row, if it has one; true when the row answered Return() (the hit's remaining
    // damage may then have changed). pool is what the shield can absorb, which a row may lower.
    auto askAbsorbRow = [&](Aura* aura, SpellEntry const* proto, int32& pool) -> bool
    {
        if (!SpellHandlerRegistry::Game().Find<AbsorbHook>(proto->ID))
        {
            return false;
        }
        AbsorbContext absorbCtx(m_owner, *pCaster, *proto, aura->GetEffIndex(), AuraHandle(*aura->GetHolder()),
                                RemainingDamage, pool, canReflect, reflectSpell, reflectDamage, reflectTriggeredBy,
                                aura);
        return SpellHandlerRegistry::Game().Dispatch<AbsorbHook>(proto->ID, absorbCtx).IsReturn();
    };

    for (std::vector<Aura*>::const_iterator i = spendOrder.begin(); i != spendOrder.end() && RemainingDamage > 0; ++i)
    {
        // a shield this unit lost while an earlier one was spent is not spent
        if (std::find(vSchoolAbsorb.begin(), vSchoolAbsorb.end(), *i) == vSchoolAbsorb.end())
        {
            continue;
        }

        Modifier* mod = (*i)->GetModifier();
        if (!(mod->m_miscvalue & schoolMask))
        {
            continue;
        }

        SpellEntry const* spellProto = (*i)->GetSpellProto();

        // A death-prevention aura spends none of its amount here and is decided on after the split damage; an
        // AbsorbHook row of its own may still cut the hit (Ardent Defender's 20%)
        if (DeathPreventionRow const* row = DeathPreventionFor(spellProto->ID))
        {
            deathPreventions.push_back(std::make_pair(*i, row));
            int32 amount = mod->m_amount;                   // a copy: a row cannot write the aura's own amount
            askAbsorbRow(*i, spellProto, amount);
            continue;
        }

        // The Spirit of Redemption talent absorbs nothing: a hit would spend it and take the talent off the priest
        if (spellProto->ID == SPIRIT_OF_REDEMPTION_TALENT)
        {
            continue;
        }

        // Max Amount can be absorbed by this aura
        int32  currentAbsorb = mod->m_amount;

        // Found empty aura (impossible but..)
        if (currentAbsorb <= 0)
        {
            existExpired = true;
            continue;
        }

        // Handle custom absorb auras
        // TODO: try find better way
        if (askAbsorbRow(*i, spellProto, currentAbsorb))
        {
            continue;
        }

        switch(spellProto->GetSpellFamilyName())
        {
            case SPELLFAMILY_GENERIC:
            {
                // Astral Shift
                if (spellProto->SpellIconID == 3066)
                {
                    // reduces all damage taken while stun, fear or silence
                    if (unitflag & (UNIT_FLAG_STUNNED | UNIT_FLAG_FLEEING | UNIT_FLAG_SILENCED))
                    {
                        RemainingDamage -= RemainingDamage * currentAbsorb / 100;
                    }
                    continue;
                }
                // Nerves of Steel
                if (spellProto->SpellIconID == 2115)
                {
                    // while affected by Stun and Fear
                    if (unitflag & (UNIT_FLAG_STUNNED | UNIT_FLAG_FLEEING))
                    {
                        RemainingDamage -= RemainingDamage * currentAbsorb / 100;
                    }
                    continue;
                }
                // Spell Deflection
                if (spellProto->SpellIconID == 3006)
                {
                    // You have a chance equal to your Parry chance
                    if (damagetype == SPELL_DIRECT_DAMAGE &&// Only for direct spell damage
                            roll_chance_f(GetUnitParryChance()))             // Roll chance
                        RemainingDamage -= RemainingDamage * currentAbsorb / 100;
                    continue;
                }
                // Reflective Shield (Lady Malande boss)
                if (spellProto->ID == 41475 && canReflect && !reflectTriggeredBy)
                {
                    if (RemainingDamage < currentAbsorb)
                    {
                        reflectDamage = RemainingDamage / 2;
                    }
                    else
                    {
                        reflectDamage = currentAbsorb / 2;
                    }
                    reflectSpell = 33619;
                    reflectTriggeredBy = *i;
                    reflectTriggeredBy->SetInUse(true);     // lock aura from final deletion until processing
                    reflectTriggeredBy->GetHolder()->SetInUse(true);    // and its holder, past a spent shield's removal
                    break;
                }
                if (spellProto->ID == 39228 ||              // Argussian Compass
                        spellProto->ID == 60218)            // Essence of Gossamer
                {
                    // Max absorb stored in 1 dummy effect
                    int32 max_absorb = spellProto->CalculateSimpleValue(EFFECT_INDEX_1);
                    if (max_absorb < currentAbsorb)
                    {
                        currentAbsorb = max_absorb;
                    }
                    break;
                }
                break;
            }
            default:
                break;
        }

        // currentAbsorb - damage can be absorbed by shield
        // If need absorb less damage
        if (RemainingDamage < currentAbsorb)
        {
            currentAbsorb = RemainingDamage;
        }

        RemainingDamage -= currentAbsorb;

        // what Mage Ward absorbs counts toward Incanter's Absorption
        if (CountsForIncantersAbsorption(spellProto->ID))
        {
            incanterAbsorption += currentAbsorb;
        }

        // Reduce shield amount; a holder with charges sends its update when it drops one
        SpellAuraHolder* holder = (*i)->GetHolder();
        const bool chargeSends = holder->GetAuraCharges() != 0;
        mod->m_amount -= currentAbsorb;
        if (holder->DropAuraCharge())
        {
            mod->m_amount = 0;
        }
        // A shield the hit used up is removed below, and the clients hear what one it left standing has left
        if (mod->m_amount <= 0)
        {
            existExpired = true;
        }
        else if (currentAbsorb > 0 && !chargeSends)
        {
            drained.push_back(*i);
        }
    }

    // Each shield the hit used up leaves, its own holder alone (RemoveDepletedShield)
    if (existExpired)
    {
        for (UnitAuras::AuraList::const_iterator i = vSchoolAbsorb.begin(); i != vSchoolAbsorb.end();)
        {
            if ((*i)->GetModifier()->m_amount <= 0)
            {
                RemoveDepletedShield((*i)->GetHolder());
                i = vSchoolAbsorb.begin();
            }
            else
            {
                ++i;
            }
        }
    }

    // The clients hear what each shield the hit left standing has left, once the used-up ones are gone
    for (Aura* shield : drained)
    {
        if (std::find(vSchoolAbsorb.begin(), vSchoolAbsorb.end(), shield) != vSchoolAbsorb.end())
        {
            SendShieldAmounts(*shield->GetHolder());
        }
    }

    // Cast back reflect damage spell
    if (canReflect && reflectSpell)
    {
        m_owner.CastCustomSpell(pCaster, reflectSpell, &reflectDamage, NULL, NULL, true, NULL, reflectTriggeredBy);
        reflectTriggeredBy->GetHolder()->SetInUse(false);
        reflectTriggeredBy->SetInUse(false);                // free lock from deletion
    }

    // absorb by mana cost
    UnitAuras::AuraList const& vManaShield = m_owner.Auras().GetAurasByType(SPELL_AURA_MANA_SHIELD);
    for (UnitAuras::AuraList::const_iterator i = vManaShield.begin(), next; i != vManaShield.end() && RemainingDamage > 0; i = next)
    {
        next = i; ++next;

        // check damage school mask
        if (((*i)->GetModifier()->m_miscvalue & schoolMask) == 0)
        {
            continue;
        }

        int32 currentAbsorb;
        if (RemainingDamage >= (*i)->GetModifier()->m_amount)
        {
            currentAbsorb = (*i)->GetModifier()->m_amount;
        }
        else
        {
            currentAbsorb = RemainingDamage;
        }

        SpellEffectEntry const* spellEffect = (*i)->GetSpellProto()->GetSpellEffect((*i)->GetEffIndex());

        if (float manaMultiplier = (spellEffect ? spellEffect->EffectAmplitude : 0))
        {
            if (SpellModMgr* modOwner = m_owner.GetSpellMods())
            {
                modOwner->ApplySpellMod((*i)->GetId(), SPELLMOD_MULTIPLE_VALUE, manaMultiplier);
            }

            int32 maxAbsorb = int32(m_owner.GetPower(POWER_MANA) / manaMultiplier);
            if (currentAbsorb > maxAbsorb)
            {
                currentAbsorb = maxAbsorb;
            }

            int32 manaReduction = int32(currentAbsorb * manaMultiplier);
            m_owner.ApplyPowerMod(POWER_MANA, manaReduction, false);
        }

        // what Mana Shield absorbs counts toward Incanter's Absorption
        if (CountsForIncantersAbsorption((*i)->GetId()))
        {
            incanterAbsorption += currentAbsorb;
        }

        // a shield the damage used up is removed as broken, its own holder alone (RemoveDepletedShield)
        (*i)->GetModifier()->m_amount -= currentAbsorb;
        if ((*i)->GetModifier()->m_amount <= 0)
        {
            RemoveDepletedShield((*i)->GetHolder());
            next = vManaShield.begin();
        }
        else if (currentAbsorb > 0)
        {
            // the clients hear what the shield has left, as after a school absorb
            SendShieldAmounts(*(*i)->GetHolder());
        }

        RemainingDamage -= currentAbsorb;
    }

    // effects dependent from full absorb amount
    // Incanter's Absorption, if have affective absorbing
    if (incanterAbsorption)
    {
        UnitAuras::AuraList const& auras = m_owner.Auras().GetAurasByType(SPELL_AURA_DUMMY);
        for (UnitAuras::AuraList::const_iterator itr = auras.begin(); itr != auras.end(); ++itr)
        {
            SpellEntry const* itr_spellProto = (*itr)->GetSpellProto();

            // Incanter's Absorption
            if (itr_spellProto->GetSpellFamilyName() == SPELLFAMILY_GENERIC &&
                itr_spellProto->SpellIconID == 2941)
            {
                int32 amount = int32(incanterAbsorption * (*itr)->GetModifier()->m_amount / 100);

                // apply normalized part of already accumulated amount in aura
                if (Aura* spdAura = m_owner.Auras().GetAura(44413, EFFECT_INDEX_0))
                {
                    amount += spdAura->GetModifier()->m_amount * spdAura->GetAuraDuration() / spdAura->GetAuraMaxDuration();
                }

                // Incanter's Absorption (triggered absorb based spell power, will replace existing if any)
                m_owner.CastCustomSpell(&m_owner, 44413, &amount, NULL, NULL, true);
                break;
            }
        }
    }

    // only split damage if not damaging yourself
    if (pCaster != &m_owner)
    {
        // the holders that moved their cap's worth of damage to their caster in this blow, by spell and caster
        std::vector<std::pair<uint32, ObjectGuid> > capReached;

        UnitAuras::AuraList const& vSplitDamagePct = m_owner.Auras().GetAurasByType(SPELL_AURA_SPLIT_DAMAGE_PCT);
        for (UnitAuras::AuraList::const_iterator i = vSplitDamagePct.begin(), next; i != vSplitDamagePct.end() && RemainingDamage >= 0; i = next)
        {
            next = i; ++next;

            // check damage school mask
            if (((*i)->GetModifier()->m_miscvalue & schoolMask) == 0)
            {
                continue;
            }

            // Damage can be splitted only if aura has an alive caster
            Unit* caster = (*i)->GetCaster();
            if (!caster || caster == &m_owner || !caster->IsInWorld() || !caster->IsAlive())
            {
                continue;
            }

            uint32 splitted = uint32(RemainingDamage * (*i)->GetModifier()->m_amount / 100.0f);

            RemainingDamage -=  int32(splitted);

            uint32 split_absorb = 0;
            pCaster->Combat().DealDamageMods(caster, splitted, &split_absorb);

            // a spell with a cap (Hand of Sacrifice) counts in its holder's word what its caster took of the damage,
            // and ends once that reaches the cap's share of the caster's maximum health; the holder is taken off after
            // the loop, found again by its spell and caster
            SpellEntry const* splitSpell = (*i)->GetSpellProto();
            int32 const capEffect = Spells::SplitDamageCapEffect(splitSpell->ID);
            if (capEffect != Spells::NoSplitDamageCap)
            {
                int32& word = (*i)->GetHolder()->ScriptWord(SpellEffectIndex(capEffect));
                word = Spells::SplitDamageWord(word, splitted);
                if (Spells::SplitDamageCapReached(word, caster->GetMaxHealth(),
                                                  splitSpell->CalculateSimpleValue(SpellEffectIndex(capEffect))))
                {
                    capReached.push_back(std::make_pair(splitSpell->ID, caster->GetObjectGuid()));
                }
            }

            pCaster->Combat().SendSpellNonMeleeDamageLog(caster, splitSpell->ID, splitted, schoolMask, split_absorb, 0, false, 0,
                                                false);

            CleanDamage cleanDamage = CleanDamage(splitted, BASE_ATTACK, MELEE_HIT_NORMAL);
            pCaster->Combat().DealDamage(caster, splitted, &cleanDamage, DIRECT_DAMAGE, schoolMask, splitSpell, false);

            // the split damage runs no procs, which would end the controls that damage ends
            std::vector<uint32> broken;
            for (Aura const* control : caster->Auras().GetAurasByType(SPELL_AURA_MOD_CONFUSE))
            {
                SpellEntry const* held = control->GetSpellProto();
                if (splitted && Spells::SplitDamageBreaks(splitSpell->ID, held->GetDispel(), held->GetMechanic()))
                {
                    broken.push_back(held->ID);
                }
            }
            for (uint32 spellId : broken)
            {
                caster->Auras().RemoveAurasDueToSpell(spellId);
            }
        }

        for (std::vector<std::pair<uint32, ObjectGuid> >::const_iterator reached = capReached.begin();
             reached != capReached.end(); ++reached)
        {
            if (SpellAuraHolder* holder = m_owner.Auras().GetSpellAuraHolder(reached->first, reached->second))
            {
                m_owner.Auras().RemoveSpellAuraHolder(holder);
            }
        }
    }

    // A blow that would kill meets one death-prevention aura (Combat::DeathPreventionChoice). It saves when its
    // follow-up spell is not on cooldown and its chance rolls; the save sets the damage the unit keeps, removes the
    // aura when the save uses it up, casts the follow-up with the heal in the row's effect and starts the lockout
    if (!deathPreventions.empty() && Combat::WouldKill(RemainingDamage, m_owner.GetHealth()))
    {
        std::vector<bool> usedUp;
        for (size_t k = 0; k < deathPreventions.size(); ++k)
        {
            usedUp.push_back(deathPreventions[k].second->consumed);
        }
        std::pair<Aura*, DeathPreventionRow const*> const chosen = deathPreventions[Combat::DeathPreventionChoice(usedUp)];
        Aura* preventing = chosen.first;
        DeathPreventionRow const* row = chosen.second;
        SpellAuraHolder* holder = preventing->GetHolder();

        const int64 now = WorldClock::NowUnixMs();
        const bool locked = row->lockoutSeconds && m_owner.Casting().GetSpellCooldownMgr().HasSpellCooldown(row->followUpSpell, now);
        if (!locked && (row->chanceEffect < 0 || roll_chance_i(DeathPreventionAmount(holder, row->chanceEffect, 100))))
        {
            const int32 percent = DeathPreventionAmount(holder, row->percentEffect, int32(row->percent));
            const Combat::DeathPreventionOutcome outcome =
                Combat::SaveFromKillingBlow(row->shape, m_owner.GetHealth(), m_owner.GetMaxHealth(), percent > 0 ? uint32(percent) : 0);
            RemainingDamage = outcome.damageKept;

            // An aura the save uses up goes before the follow-up, so the follow-up's heal takes none of its effects;
            // the aura and its holder stay in memory until the cast that names the aura as its trigger has run
            if (row->consumed)
            {
                preventing->SetInUse(true);
                holder->SetInUse(true);
                m_owner.Auras().RemoveAurasDueToSpell(row->spellId);
            }
            if (row->followUpSpell)
            {
                int32 basePoints[MAX_EFFECT_INDEX] = { 0, 0, 0 };
                int32 const* slots[MAX_EFFECT_INDEX] = { NULL, NULL, NULL };
                if (row->healEffect >= 0 && row->healEffect < MAX_EFFECT_INDEX && outcome.heal >= 0)
                {
                    Unit* caster = preventing->GetCaster();
                    basePoints[row->healEffect] = !caster ? outcome.heal
                        : Combat::CappedSaveHeal(outcome.heal, caster->GetMaxHealth(), row->casterHealCapPercent);
                    slots[row->healEffect] = &basePoints[row->healEffect];
                }
                m_owner.CastCustomSpell(&m_owner, row->followUpSpell, slots[0], slots[1], slots[2], true, NULL, preventing);
            }
            if (row->consumed)
            {
                holder->SetInUse(false);
                preventing->SetInUse(false);
            }
            if (row->lockoutSeconds)
            {
                m_owner.Casting().GetSpellCooldownMgr().AddSpellCooldown(row->followUpSpell, 0, now + int64(row->lockoutSeconds) * IN_MILLISECONDS);
            }
        }
    }

    *absorb = damage - RemainingDamage - taken;
}

/**
 * @brief Calculates block, absorb, and resist results for spell-based damage.
 *
 * @param pCaster The attacking caster.
 * @param damageInfo The mutable spell damage information.
 * @param spellProto The spell entry causing damage.
 * @param attType The associated attack type.
 */
void UnitCombat::CalculateAbsorbResistBlock(Unit* pCaster, SpellNonMeleeDamage* damageInfo, SpellEntry const* spellProto, WeaponAttackType attType, bool periodic)
{
    bool blocked = false;
    // Get blocked status
    switch (spellProto->GetDmgClass())
    {
            // Melee and Ranged Spells
        case SPELL_DAMAGE_CLASS_RANGED:
        case SPELL_DAMAGE_CLASS_MELEE:
            blocked = IsSpellBlocked(pCaster, spellProto, attType);
            break;
        default:
            break;
    }

    if (blocked)
    {
        damageInfo->blocked = Combat::BlockedAmount(damageInfo->damage, float(m_owner.GetShieldBlockDamageValue()));

        // A special attack or a spell-class hit rolls the critical block as a white swing does: it doubles the blocked
        // part. A fixture's forced roll (null outside a harness run) asks first, and is told the chance in hundredths
        // of a percent. With no chance the roll takes no draw (the white swing's own roll always draws).
        float const criticalBlockChance = Combat::CriticalBlockChance(m_owner, *pCaster);
        Combat::ForcedOutcome forcedBlock = Combat::ForcedOutcome::Hit;
        bool const criticalBlock =
            Combat::TakeForcedOutcome(pCaster->GetObjectGuid(), m_owner.GetObjectGuid(), Combat::ForcedRoll::CriticalBlock,
                                      forcedBlock, int32(std::lround(criticalBlockChance * 100.0f)))
                ? forcedBlock == Combat::ForcedOutcome::Crit
                : (criticalBlockChance > 0.0f && roll_chance_f(criticalBlockChance));
        if (criticalBlock)
        {
            damageInfo->blocked = uint32(std::min<uint64>(uint64(damageInfo->blocked) * 2, damageInfo->damage));
        }
        if (damageInfo->damage < damageInfo->blocked)
        {
            damageInfo->blocked = damageInfo->damage;
        }
        damageInfo->damage -= damageInfo->blocked;
    }

    uint32 absorb_affected_damage = pCaster->Combat().CalcNotIgnoreAbsorbDamage(damageInfo->damage, GetSpellSchoolMask(spellProto), spellProto);
    // a critical hit's partial resist is a step of the hit before its critical bonus
    float const resistShare = (damageInfo->HitInfo & SPELL_HIT_TYPE_CRIT)
                              ? Combat::ResistShareOfCritical(*pCaster, spellProto, m_owner) : 1.0f;
    uint32 resisted = 0;
    CalculateDamageAbsorbAndResist(pCaster, GetSpellSchoolMask(spellProto), SPELL_DIRECT_DAMAGE, absorb_affected_damage, &damageInfo->absorb, &damageInfo->resist, !spellProto->HasAttribute(SPELL_ATTR_EX_CANT_REFLECTED), true, resistShare, &resisted);
    damageInfo->damage -= damageInfo->absorb + resisted;

    // Resistance stopped the whole thing, and nothing else contributed. That is
    // the one event the client's SPELL_RESIST combat text describes, and it is
    // not the same as a miss: SendSpellMiss reports a spell that never landed,
    // where this one landed and was resisted down to nothing.
    //
    // The test is on the damage that remains, not on absorb_affected_damage. Those
    // differ whenever the caster carries SPELL_AURA_MOD_IGNORE_ABSORB_SCHOOL or
    // ..._FOR_SPELL: CalcNotIgnoreAbsorbDamage then returns only a fraction of the
    // hit, and resisting all of *that* fraction still leaves real damage to land --
    // which SendSpellNonMeleeDamageLog reports for the same hit, so the client
    // would have been told a blow was resisted while it was busy taking it.
    //
    // Periodic ticks are excluded by the caller rather than by the resist maths.
    // The DOT carve-out in CalculateDamageAbsorbAndResist holds a tick at
    // damage - 1 so that it always reports something, but it keys off damagetype
    // DOT and this routine passes SPELL_DIRECT_DAMAGE for every caller -- so a
    // periodic power burn can reach a full resist, and without this would announce
    // one for a tick whose power drain had already succeeded.
    if (!periodic && damageInfo->damage == 0 && damageInfo->resist > 0 &&
        damageInfo->absorb == 0 && damageInfo->blocked == 0)
    {
        pCaster->Combat().SendSpellDamageResist(&m_owner, spellProto->ID);
    }
}

void UnitCombat::CalculateHealAbsorb(const uint32 heal, uint32* absorb)
{
    if (!m_owner.IsAlive() || !heal)
    {
        return;
    }

    int32 RemainingHeal = heal;

    // Need remove expired auras after
    bool existExpired = false;

    // absorb
    UnitAuras::AuraList const& vHealAbsorb = m_owner.Auras().GetAurasByType(SPELL_AURA_HEAL_ABSORB);
    for (UnitAuras::AuraList::const_iterator i = vHealAbsorb.begin(); i != vHealAbsorb.end() && RemainingHeal > 0; ++i)
    {
        Modifier* mod = (*i)->GetModifier();

        // Max Amount can be absorbed by this aura
        int32  currentAbsorb = mod->m_amount;

        // Found empty aura (impossible but..)
        if (currentAbsorb <= 0)
        {
            existExpired = true;
            continue;
        }

        // currentAbsorb - heal can be absorbed
        // If need absorb less heal
        if (RemainingHeal < currentAbsorb)
        {
            currentAbsorb = RemainingHeal;
        }

        RemainingHeal -= currentAbsorb;

        // Reduce aura amount
        mod->m_amount -= currentAbsorb;
        if ((*i)->GetHolder()->DropAuraCharge())
        {
            mod->m_amount = 0;
        }
        // Need remove it later
        if (mod->m_amount <= 0)
        {
            existExpired = true;
        }
    }

    // Remove all expired absorb auras
    if (existExpired)
    {
        for (UnitAuras::AuraList::const_iterator i = vHealAbsorb.begin(); i != vHealAbsorb.end();)
        {
            if ((*i)->GetModifier()->m_amount <= 0)
            {
                // the spent holder alone: another caster's absorb of the same spell stays
                m_owner.Auras().RemoveSpellAuraHolder((*i)->GetHolder(), AURA_REMOVE_BY_SHIELD_BREAK);
                i = vHealAbsorb.begin();
            }
            else
            {
                ++i;
            }
        }
    }

    *absorb = heal - RemainingHeal;
}

/**
 * @brief Applies script-driven damage modifications before damage is dealt, and tells the victim of a hit that left
 * something: the point every damage path passes, with the hit's absorbed part, after armor and block.
 *
 * For a hit that left damage or an absorbed part (`damage + absorbed` above 0, `absorbed` what `absorb` held when the
 * call began: the part the victim's absorbs took, not the part this function's own checks add), a player victim whose
 * power type is rage (a warrior, a druid in bear form) who is not the attacker gains rage by the hit's whole size
 * (Combat::RageFromDamageTaken: damage and absorbed part counted, a hit that was avoided or fully blocked is no hit),
 * and the victim's DamageTaken rows run (Spells::DispatchDamageTaken). Environmental damage and a unit's own damage pay
 * no rage.
 *
 * @param pVictim The victim taking damage.
 * @param damage The mutable damage amount.
 * @param absorb Optional absorbed damage accumulator.
 */
void UnitCombat::DealDamageMods(Unit* pVictim, uint32& damage, uint32* absorb)
{
    if (!pVictim->IsAlive() || pVictim->IsTaxiFlying() || pVictim->IsInEvadeMode())
    {
        if (absorb)
        {
            *absorb += damage;
        }
        damage = 0;
        return;
    }

    uint32 const absorbed = absorb ? *absorb : 0;

    // You don't lose health from damage taken from another player while in a sanctuary
    // You still see it in the combat log though; such a hit pays no rage and reaches no DamageTaken row
    bool const sanctuary = !IsAllowedDamageInArea(pVictim);
    if (sanctuary)
    {
        if (absorb)
        {
            *absorb += damage;
        }
        damage = 0;
    }

    uint32 originalDamage = damage;

    // Script Event damage Deal
    if (m_owner.GetTypeId() == TYPEID_UNIT && m_owner.AI())
    {
        m_owner.AI()->DamageDeal(pVictim, damage);
    }
    // Script Event damage taken
    if (pVictim->GetTypeId() == TYPEID_UNIT && pVictim->AI())
    {
        pVictim->AI()->DamageTaken(&m_owner, damage);
    }

    if (absorb && originalDamage > damage)
    {
        *absorb += (originalDamage - damage);
    }

    if (sanctuary || uint64(damage) + absorbed == 0)
    {
        return;
    }

    // Rage from the hit taken: its size is what it left and what his absorbs took
    if (&m_owner != pVictim && pVictim->GetTypeId() == TYPEID_PLAYER && pVictim->GetPowerType() == POWER_RAGE)
    {
        pVictim->RewardRage(damage + absorbed, 0, false);
    }

    Spells::DispatchDamageTaken(*pVictim, m_owner, damage, absorbed);
}

// Obsolete func need remove, here only for comotability vs another patches
uint32 UnitCombat::SpellNonMeleeDamageLog(Unit* pVictim, uint32 spellID, uint32 damage)
{
    SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellID);
    SpellNonMeleeDamage damageInfo(&m_owner, pVictim, spellInfo->ID, SpellSchoolMask(spellInfo->SchoolMask));
    CalculateSpellDamage(&damageInfo, damage, spellInfo);
    damageInfo.target->Combat().CalculateAbsorbResistBlock(&m_owner, &damageInfo, spellInfo);
    DealDamageMods(damageInfo.target, damageInfo.damage, &damageInfo.absorb);
    SendSpellNonMeleeDamageLog(&damageInfo);
    DealSpellDamage(&damageInfo, true);
    return damageInfo.damage;
}

/**
 * @brief Computes final spell damage before application to a target.
 *
 * @param damageInfo The damage result structure to populate.
 * @param damage The raw base damage.
 * @param spellInfo The spell entry causing damage.
 * @param attackType The associated attack type.
 */
void UnitCombat::CalculateSpellDamage(SpellNonMeleeDamage* damageInfo, int32 damage, SpellEntry const* spellInfo, WeaponAttackType attackType, int32* castWord)
{
    SpellSchoolMask damageSchoolMask = damageInfo->schoolMask;
    Unit* pVictim = damageInfo->target;

    if (damage < 0)
    {
        return;
    }

    if (!pVictim)
    {
        return;
    }

    // units which are not alive cannot deal damage except for dying creatures
    if ((!m_owner.IsAlive() || !pVictim->IsAlive()) && (m_owner.GetTypeId() != TYPEID_UNIT || m_owner.GetDeathState() != DEAD))
    {
        return;
    }

    // Check spell crit chance
    bool crit = IsSpellCrit(pVictim, spellInfo, damageSchoolMask, attackType);

    // damage bonus (per damage class)
    switch (spellInfo->GetDmgClass())
    {
            // Melee and Ranged Spells
        case SPELL_DAMAGE_CLASS_RANGED:
        case SPELL_DAMAGE_CLASS_MELEE:
        {
            // Calculate damage bonus
            damage = MeleeDamageBonusDone(pVictim, damage, attackType, spellInfo, SPELL_DIRECT_DAMAGE, 1, castWord);
            if (!Spells::ShareTakesNoTakenStep(spellInfo->ID))
            {
                damage = pVictim->Combat().MeleeDamageBonusTaken(&m_owner, damage, attackType, spellInfo,
                                                                 SPELL_DIRECT_DAMAGE);
            }

            // if crit add critical bonus
            if (crit)
            {
                damageInfo->HitInfo |= SPELL_HIT_TYPE_CRIT;
                damage = SpellCriticalDamageBonus(spellInfo, damage, pVictim);
                // Cata 4.0.1: no separate crit-damage resilience reduction;
                // the single GetDamageReduction call below covers crit damage.
            }
        }
        break;
        // Magical Attacks
        case SPELL_DAMAGE_CLASS_NONE:
        case SPELL_DAMAGE_CLASS_MAGIC:
        {
            // Calculate damage bonus
            damage = SpellDamageBonusDone(pVictim, spellInfo, damage, SPELL_DIRECT_DAMAGE);
            if (!Spells::ShareTakesNoTakenStep(spellInfo->ID))
            {
                damage = pVictim->Combat().SpellDamageBonusTaken(&m_owner, spellInfo, damage, SPELL_DIRECT_DAMAGE);
            }

            // If crit add critical bonus
            if (crit)
            {
                damageInfo->HitInfo |= SPELL_HIT_TYPE_CRIT;
                damage = SpellCriticalDamageBonus(spellInfo, damage, pVictim);
                // Cata 4.0.1: no separate crit-damage resilience reduction;
                // the single GetDamageReduction call below covers crit damage.
            }
        }
        break;
    }

    // only from players; a share of a hit has met its target's resilience with the hit
    if (m_owner.GetTypeId() == TYPEID_PLAYER && pVictim != &m_owner && !Spells::ShareTakesNoTakenStep(spellInfo->ID))
    {
        uint32 reduction_affected_damage = CalcNotIgnoreDamageReduction(damage, damageSchoolMask);
        damage -= pVictim->Combat().GetDamageReduction(reduction_affected_damage);
    }

    // damage mitigation
    if (damage > 0)
    {
        // physical damage => armor, which takes nothing off a bleed's direct hit
        if ((damageSchoolMask & SPELL_SCHOOL_MASK_NORMAL) && !IsBleedingHit(spellInfo))
        {
            uint32 armor_affected_damage = CalcNotIgnoreDamageReduction(damage, damageSchoolMask);
            damage = damage - armor_affected_damage + CalcArmorReducedDamage(pVictim, armor_affected_damage);
        }
    }
    else
    {
        damage = 0;
    }
    damageInfo->damage = damage;
}

/**
 * @brief Applies prepared spell damage to a target.
 *
 * @param damageInfo The prepared non-melee damage information.
 * @param durabilityLoss True to apply durability loss rules.
 */
void UnitCombat::DealSpellDamage(SpellNonMeleeDamage* damageInfo, bool durabilityLoss)
{
    if (!damageInfo)
    {
        return;
    }

    Unit* pVictim = damageInfo->target;

    if (!pVictim)
    {
        return;
    }

    if (!pVictim->IsAlive() || pVictim->IsTaxiFlying() || pVictim->IsInEvadeMode())
    {
        return;
    }

    SpellEntry const* spellProto = sSpellStore.LookupEntry(damageInfo->SpellID);
    if (spellProto == NULL)
    {
        sLog.outError("UnitCombat::DealSpellDamage have wrong damageInfo->SpellID: %u", damageInfo->SpellID);
        return;
    }

    // You don't lose health from damage taken from another player while in a sanctuary
    // You still see it in the combat log though
    if (!IsAllowedDamageInArea(pVictim))
    {
        return;
    }

    // Call default DealDamage (send critical in hit info for threat calculation)
    CleanDamage cleanDamage(0, BASE_ATTACK, damageInfo->HitInfo & SPELL_HIT_TYPE_CRIT ? MELEE_HIT_CRIT : MELEE_HIT_NORMAL);
    DealDamage(pVictim, damageInfo->damage, &cleanDamage, SPELL_DIRECT_DAMAGE, damageInfo->schoolMask, spellProto, durabilityLoss);
}

uint32 UnitCombat::CalcNotIgnoreAbsorbDamage(uint32 damage, SpellSchoolMask damageSchoolMask, SpellEntry const* spellInfo /*= NULL*/)
{
    float absorb_affected_rate = 1.0f;
    UnitAuras::AuraList const& ignoreAbsorbSchool = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_IGNORE_ABSORB_SCHOOL);
    for (UnitAuras::AuraList::const_iterator i = ignoreAbsorbSchool.begin(); i != ignoreAbsorbSchool.end(); ++i)
        if ((*i)->GetMiscValue() & damageSchoolMask)
        {
            absorb_affected_rate *= (100.0f - (*i)->GetModifier()->m_amount) / 100.0f;
        }

    if (spellInfo)
    {
        UnitAuras::AuraList const& ignoreAbsorbForSpell = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_IGNORE_ABSORB_FOR_SPELL);
        for (UnitAuras::AuraList::const_iterator citr = ignoreAbsorbForSpell.begin(); citr != ignoreAbsorbForSpell.end(); ++citr)
            if ((*citr)->isAffectedOnSpell(spellInfo))
            {
                absorb_affected_rate *= (100.0f - (*citr)->GetModifier()->m_amount) / 100.0f;
            }
    }

    return absorb_affected_rate <= 0.0f ? 0 : (absorb_affected_rate < 1.0f  ? uint32(damage * absorb_affected_rate) : damage);
}

uint32 UnitCombat::CalcNotIgnoreDamageReduction(uint32 damage, SpellSchoolMask damageSchoolMask)
{
    float absorb_affected_rate = 1.0f;
    UnitAuras::AuraList const& ignoreAbsorb = m_owner.Auras().GetAurasByType(SPELL_AURA_MOD_IGNORE_DAMAGE_REDUCTION_SCHOOL);
    for (UnitAuras::AuraList::const_iterator i = ignoreAbsorb.begin(); i != ignoreAbsorb.end(); ++i)
        if ((*i)->GetMiscValue() & damageSchoolMask)
        {
            absorb_affected_rate *= (100.0f - (*i)->GetModifier()->m_amount) / 100.0f;
        }

    return absorb_affected_rate <= 0.0f ? 0 : (absorb_affected_rate < 1.0f  ? uint32(damage * absorb_affected_rate) : damage);
}

float UnitCombat::GetCombatRatingReduction(CombatRating cr) const
{
    if (m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        return m_owner.GetRatingBonusValue(cr);
    }
    else if (m_owner.IsPet())
    {
        // Player's pet get 100% resilience from owner
        if (Unit* owner = m_owner.GetOwner())
            if (owner->GetTypeId() == TYPEID_PLAYER)
            {
                return owner->GetRatingBonusValue(cr);
            }
    }

    return 0.0f;
}

uint32 UnitCombat::GetCombatRatingDamageReduction(CombatRating cr, float rate, float cap, uint32 damage) const
{
    float percent = GetCombatRatingReduction(cr) * rate;
    if (percent > cap)
    {
        percent = cap;
    }
    return uint32(percent * damage / 100.0f);
}

/**
 * @brief Applies final damage to a victim and handles combat side effects.
 *
 * @param pVictim The victim taking damage.
 * @param damage The final damage amount.
 * @param cleanDamage Optional clean-damage metadata.
 * @param damagetype The damage effect classification.
 * @param damageSchoolMask The damage school mask.
 * @param spellProto The responsible spell, if any.
 * @param durabilityLoss True to apply durability loss rules.
 * @return The damage amount effectively processed.
 */
uint32 UnitCombat::DealDamage(Unit* pVictim, uint32 damage, CleanDamage const* cleanDamage, DamageEffectType damagetype, SpellSchoolMask damageSchoolMask, SpellEntry const* spellProto, bool durabilityLoss)
{
    Player* const victimPlayer = pVictim->ToPlayer();
    Creature* const victimCreature = pVictim->ToCreature();

    // remove affects from attacker at any non-DoT damage (including 0 damage)
    if (damagetype != DOT)
    {
        if (damagetype != SELF_DAMAGE_ROGUE_FALL)
        {
            m_owner.Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_STEALTH);
            m_owner.Auras().RemoveSpellsCausingAura(SPELL_AURA_CAMOUFLAGE);
        }
        m_owner.Auras().RemoveSpellsCausingAura(SPELL_AURA_FEIGN_DEATH);

        if (victimPlayer && !pVictim->IsStandState() && !pVictim->Blocked(Motion::ReasonStunned))
        {
            pVictim->SetStandState(UNIT_STAND_STATE_STAND);
        }
    }

    if (!damage)
    {
        return 0;
    }

    // A priest in Spirit of Redemption's form takes no damage. The form's immunity (62371) misses the hits that reach
    // here with no immunity check (a lava tick, the fall into the void), and a lethal one would find the talent again
    // and cast the form anew, ending it at once. The form's own end still kills him: 27827 has left him by then, and
    // the spirit aura's own damage passes in any case.
    if (victimPlayer && pVictim->Auras().HasAura(SPIRIT_OF_REDEMPTION_FORM) &&
        !(spellProto && spellProto->ID == SPIRIT_OF_REDEMPTION_SPIRIT))
    {
        return 0;
    }

    DEBUG_FILTER_LOG(LOG_FILTER_DAMAGE, "DealDamageStart");

    uint32 health = pVictim->GetHealth();
    DEBUG_FILTER_LOG(LOG_FILTER_DAMAGE, "deal dmg:%d to health:%d ", damage, health);

    // the novices who strike a training target do it for show: only a player, or what he commands, wears it down
    if (pVictim != &m_owner && victimCreature && victimCreature->IsPracticeTarget() &&
        !m_owner.GetCharmerOrOwnerPlayerOrPlayerItself())
    {
        damage = 0;
    }

    // Clamp damage on unkillable creatures (training dummies, etc.) so the
    // death cascade below never fires. Damage is clamped to (health - 1),
    // matching the TC-Preservation pattern: the dummy stays at 1 HP after
    // a would-be-lethal blow, and subsequent damage simply does nothing.
    // Self-damage is NOT clamped — a creature suiciding on its own effect
    // (Hellfire-style) should still resolve normally if the flag is ever
    // set on such a unit.
    if (damage >= health && pVictim != &m_owner &&
        victimCreature &&
        victimCreature->IsUnkillable())
    {
        damage = health > 1 ? health - 1 : 0;
    }

    // no xp,health if type 8 /critters/
    // A pet or guardian whose template is a critter (a death knight's bloodworm) fights and has health of its own: it
    // dies when that is gone, by the path below, not at the first point of damage.
    if (damage && victimCreature && pVictim->GetCreatureType() == CREATURE_TYPE_CRITTER && !victimCreature->IsPet())
    {
        // TODO: fix this part
        // Critter may not die of damage taken, instead expect it to run away (no fighting back)
        // If (this) is TYPEID_PLAYER, (this) will enter combat w/victim, but after some time, automatically leave combat.
        // It is unclear how it should work for other cases.

        DEBUG_FILTER_LOG(LOG_FILTER_DAMAGE, "DealDamage critter, critter dies");

        victimCreature->SetLootRecipient(&m_owner);

        JustKilledCreature(victimCreature, NULL);
        pVictim->SetHealth(0);

        return damage;
    }

    // share damage by auras
    UnitAuras::AuraList const& vShareDamageAuras = pVictim->Auras().GetAurasByType(SPELL_AURA_SHARE_DAMAGE_PCT);
    for (UnitAuras::AuraList::const_iterator itr = vShareDamageAuras.begin(); itr != vShareDamageAuras.end(); ++itr)
    {
        if (!spellProto)
        {
            break;
        }

        SpellEffectEntry const* spellEffect = spellProto->GetSpellEffect(EFFECT_INDEX_0);

        // if damage is done by another shared aura, then skip to avoid circular reference (aura 300 is only applied on effect_idx_0
        if (spellEffect && spellEffect->Effect == SPELL_EFFECT_APPLY_AURA &&
            spellEffect->EffectAura == SPELL_AURA_SHARE_DAMAGE_PCT)
            break;

        if (Unit* shareTarget = (*itr)->GetCaster())
        {
            if (shareTarget != pVictim && ((*itr)->GetMiscValue() & damageSchoolMask))
            {
                SpellEntry const* shareSpell = (*itr)->GetSpellProto();
                uint32 shareDamage = uint32(damage*(*itr)->GetModifier()->m_amount / 100.0f);
                DealDamageMods(shareTarget, shareDamage, NULL);
                DealDamage(shareTarget, shareDamage, NULL, damagetype, GetSpellSchoolMask(shareSpell), shareSpell, false);
            }
        }
    }

    // duel ends when player has 1 or less hp
    bool duel_hasEnded = false;
    if (victimPlayer && victimPlayer->duel && damage >= (health - 1))
    {
        // prevent kill only if killed in duel and killed by opponent or opponent controlled creature
        if (victimPlayer->duel->opponent == &m_owner || victimPlayer->duel->opponent->GetObjectGuid() == m_owner.GetOwnerGuid())
        {
            damage = health - 1;
        }

        duel_hasEnded = true;
    }

    // Get in CombatState
    if (pVictim != &m_owner && damagetype != DOT)
    {
        SetInCombatWith(pVictim);
        pVictim->Combat().SetInCombatWith(&m_owner);

        if (Player* attackedPlayer = pVictim->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            m_owner.SetContestedPvP(attackedPlayer);
        }
    }

    if (m_owner.GetTypeId() == TYPEID_PLAYER && &m_owner != pVictim)
    {
        m_owner.CreditDamageDealt(pVictim, damage);
    }

    if (victimPlayer)
    {
        victimPlayer->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_HIGHEST_HIT_RECEIVED, damage);
    }

    if (victimCreature && !pVictim->IsPet() && !victimCreature->HasLootRecipient())
    {
        victimCreature->SetLootRecipient(&m_owner);
    }

    if (health <= damage)
    {
        DEBUG_FILTER_LOG(LOG_FILTER_DAMAGE, "DealDamage %s Killed %s", m_owner.GetGuidStr().c_str(), pVictim->GetGuidStr().c_str());

        /*
         *                      Preparation: Who gets credit for killing whom, invoke SpiritOfRedemtion?
         */
        // for loot will be used only if group_tap == NULL
        Player* player_tap = m_owner.GetCharmerOrOwnerPlayerOrPlayerItself();
        Group* group_tap = NULL;

        // in creature kill case group/player tap stored for creature
        if (victimCreature)
        {
            group_tap = victimCreature->GetGroupLootRecipient();

            if (Player* recipient = victimCreature->GetOriginalLootRecipient())
            {
                player_tap = recipient;
            }
        }
        // in player kill case group tap selected by player_tap (killer-player itself, or charmer, or owner, etc)
        else
        {
            if (player_tap)
            {
                group_tap = player_tap->GetGroup();
            }
        }

        // Spirit of Redemtion Talent
        bool damageFromSpiritOfRedemtionTalent = spellProto && spellProto->ID == 27795;
        // if talent known but not triggered (check priest class for speedup check)
        Aura* spiritOfRedemtionTalentReady = NULL;
        if (!damageFromSpiritOfRedemtionTalent &&           // not called from SPELL_AURA_SPIRIT_OF_REDEMPTION
            victimPlayer && pVictim->getClass() == CLASS_PRIEST)
        {
            spiritOfRedemtionTalentReady = pVictim->Auras().GetAura(SPIRIT_OF_REDEMPTION_TALENT, EFFECT_INDEX_0);
        }

        /*
         *                      Generic Actions (ProcEvents, Combat-Log, Kill Rewards, Stop Combat)
         */
        // call kill spell proc event (before real die and combat stop to triggering auras removed at death/combat stop)
        if (player_tap && player_tap != pVictim)
        {
            player_tap->Auras().ProcDamageAndSpell(pVictim, PROC_FLAG_KILL, PROC_FLAG_KILLED, PROC_EX_NONE, 0);

            PartyKillLogFact partyKill;
            partyKill.killer = player_tap->GetObjectGuid();
            partyKill.victim = pVictim->GetObjectGuid();
            partyKill.group = group_tap;
            ReportClientFact(InstalledClientCallbacks(player_tap->m_clientCallbacks).partyKillLog, partyKill);
        }
        else if (m_owner.GetTypeId() == TYPEID_UNIT && &m_owner != pVictim)
        {
            m_owner.Auras().ProcDamageAndSpell(pVictim, PROC_FLAG_KILL, PROC_FLAG_KILLED, PROC_EX_NONE, 0);
        }

        // Reward player, his pets, and group/raid members
        if (player_tap != pVictim)
        {
            if (group_tap)
            {
                sGroupHooks.RewardAtKill(*group_tap, *pVictim, player_tap);
            }
            else if (player_tap)
            {
                player_tap->RewardSinglePlayerAtKill(pVictim);
            }
        }

        // stop combat
        DEBUG_FILTER_LOG(LOG_FILTER_DAMAGE, "DealDamageAttackStop");
        pVictim->Combat().CombatStop();
        pVictim->Combat().GetHostileRefManager().deleteReferences();

        /*
         *                      Actions for the killer
         */
        if (spiritOfRedemtionTalentReady)
        {
            DEBUG_FILTER_LOG(LOG_FILTER_DAMAGE, "DealDamage: Spirit of Redemtion ready");

            // save value before aura remove
            uint32 ressSpellId = pVictim->GetUInt32Value(PLAYER_SELF_RES_SPELL);
            if (!ressSpellId)
            {
                ressSpellId = victimPlayer->GetResurrectionSpellId();
            }

            // Remove all expected to remove at death auras (most important negative case like DoT or periodic triggers)
            pVictim->Auras().RemoveAllAurasOnDeath();

            // restore for use at real death
            pVictim->SetUInt32Value(PLAYER_SELF_RES_SPELL, ressSpellId);

            // FORM_SPIRITOFREDEMPTION and related auras
            pVictim->CastSpell(pVictim, 27827, true, NULL, spiritOfRedemtionTalentReady);
        }
        else
        {
            pVictim->SetHealth(0);
        }

        // Call KilledUnit for creatures
        if (m_owner.GetTypeId() == TYPEID_UNIT && m_owner.AI())
        {
            m_owner.AI()->KilledUnit(pVictim);
        }

        // Call AI OwnerKilledUnit (for any current summoned minipet/guardian/protector)
        PetOwnerKilledUnit(pVictim);

        /*
         *                      Actions for the victim
         */
        if (victimPlayer)          // Killed player
        {
            // remember victim PvP death for corpse type and corpse reclaim delay
            // at original death (not at SpiritOfRedemtionTalent timeout)
            if (!damageFromSpiritOfRedemtionTalent)
            {
                victimPlayer->SetPvPDeath(player_tap != NULL);
            }

            // achievement stuff
            victimPlayer->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_TOTAL_DAMAGE_RECEIVED, health);
            // a player who kills himself (Spirit of Redemption's end) makes no PvP kill, as the kill proc above
            if (player_tap && player_tap != pVictim)
            {
                player_tap->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_SPECIAL_PVP_KILL, 1, 0, pVictim);
            }
            if (m_owner.GetTypeId() == TYPEID_UNIT)
            {
                victimPlayer->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_KILLED_BY_CREATURE, m_owner.GetEntry());
            }
            else if (m_owner.GetTypeId() == TYPEID_PLAYER && pVictim != &m_owner)
            {
                victimPlayer->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_KILLED_BY_PLAYER, 1, victimPlayer->GetTeam());
            }

            // 10% durability loss on death
            // only if not player and not controlled by player pet. And not at BG
            if (durabilityLoss && !player_tap && !victimPlayer->InBattleGround())
            {
                DEBUG_LOG("DealDamage: Killed %s, looing 10 percents durability", pVictim->GetGuidStr().c_str());
                victimPlayer->DurabilityLossAll(0.10f, false);
                ReportClientFact(InstalledClientCallbacks(victimPlayer->m_clientCallbacks).durabilityDeath, DurabilityDeathFact());
            }

            if (!spiritOfRedemtionTalentReady)              // Before informing Battleground
            {
                DEBUG_FILTER_LOG(LOG_FILTER_DAMAGE, "SET JUST_DIED");
                pVictim->SetDeathState(JUST_DIED);
            }

            // a victim in a duel: the duel is interrupted
            // last damage from non duel opponent or non opponent controlled creature
            if (duel_hasEnded)
            {
                victimPlayer->duel->opponent->Combat().CombatStopWithPets(true);
                victimPlayer->Combat().CombatStopWithPets(true);

                victimPlayer->DuelComplete(DUEL_INTERRUPTED);
            }

            if (player_tap)                                 // PvP kill
            {
                if (!sBattleGroundHooks.PlayerKilled(*victimPlayer, *player_tap) && pVictim != &m_owner)
                {
                    // selfkills are not handled in outdoor pvp scripts
                    sOutdoorPvPHooks.PlayerKilled(victimPlayer->GetCachedZoneId(), *player_tap, *victimPlayer);
                }
            }
        }
        else                                                // Killed creature
        {
            JustKilledCreature(victimCreature, player_tap);
        }
    }
    else                                                    // if (health <= damage)
    {
        DEBUG_FILTER_LOG(LOG_FILTER_DAMAGE, "DealDamageAlive");

        if (victimPlayer)
        {
            victimPlayer->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_TOTAL_DAMAGE_RECEIVED, damage);
        }

        pVictim->ModifyHealth(- (int32)damage);

        if (damagetype != DOT)
        {
            if (!m_owner.getVictim() && !Pets::HeldBack(m_owner))
            {
                // if not have main target then attack state with target (including AI call)
                // start melee attacks only after melee hit
                Attack(pVictim, (damagetype == DIRECT_DAMAGE));
            }

            // if damage pVictim call AI reaction
            pVictim->Combat().AttackedBy(&m_owner);
        }

        if (!victimPlayer)
        {
            float threat = damage * sSpellMgr.GetSpellThreatMultiplier(spellProto);
            pVictim->Combat().AddThreat(&m_owner, threat, (cleanDamage && cleanDamage->hitOutCome == MELEE_HIT_CRIT), damageSchoolMask, spellProto);
        }
        else                                                // victim is a player
        {
            // random durability for items (HIT TAKEN)
            if (roll_chance_f(sGameConfig.getConfig(CONFIG_FLOAT_RATE_DURABILITY_LOSS_DAMAGE)))
            {
                EquipmentSlots slot = EquipmentSlots(urand(0, EQUIPMENT_SLOT_END - 1));
                victimPlayer->DurabilityPointLossForEquipSlot(slot);
            }
        }

        if (m_owner.m_itemCallbacks)
        {
            // random durability for items (HIT DONE)
            if (roll_chance_f(sGameConfig.getConfig(CONFIG_FLOAT_RATE_DURABILITY_LOSS_DAMAGE)))
            {
                EquipmentSlots slot = EquipmentSlots(urand(0, EQUIPMENT_SLOT_END - 1));
                m_owner.m_itemCallbacks->durabilityPointLoss(slot);
            }
        }

        if (damagetype != NODAMAGE && damage && victimPlayer)
        {
            if (damagetype != DOT)
            {
                for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_MAX_SPELL; ++i)
                {
                    // skip channeled spell (processed differently below)
                    if (i == CURRENT_CHANNELED_SPELL)
                    {
                        continue;
                    }

                    if (Spell* spell = pVictim->Casting().GetCurrentSpell(CurrentSpellTypes(i)))
                    {
                        if (spell->getState() == SPELL_STATE_PREPARING)
                        {
                            if (spell->m_spellInfo->GetInterruptFlags() & SPELL_INTERRUPT_FLAG_ABORT_ON_DMG)
                            {
                                pVictim->Casting().InterruptSpell(CurrentSpellTypes(i));
                            }
                            else
                            {
                                spell->Delayed();
                            }
                        }
                    }
                }
            }

            if (Spell* spell = pVictim->Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            {
                if (spell->getState() == SPELL_STATE_CASTING)
                {
                    uint32 channelInterruptFlags = spell->m_spellInfo->GetChannelInterruptFlags();
                    if (channelInterruptFlags & CHANNEL_FLAG_DELAY)
                    {
                        if (pVictim != &m_owner)                // don't shorten the duration of channeling if you damage yourself
                        {
                            spell->DelayedChannel();
                        }
                    }
                    else if ((channelInterruptFlags & (CHANNEL_FLAG_DAMAGE | CHANNEL_FLAG_DAMAGE2)))
                    {
                        DETAIL_LOG("Spell %u canceled at damage!", spell->m_spellInfo->ID);
                        pVictim->Casting().InterruptSpell(CURRENT_CHANNELED_SPELL);
                    }
                }
                else if (spell->getState() == SPELL_STATE_DELAYED)
                    // break channeled spell in delayed state on damage
                {
                    DETAIL_LOG("Spell %u canceled at damage!", spell->m_spellInfo->ID);
                    pVictim->Casting().InterruptSpell(CURRENT_CHANNELED_SPELL);
                }
            }
        }

        // last damage from duel opponent
        if (duel_hasEnded)
        {
            MANGOS_ASSERT(victimPlayer);
            MANGOS_ASSERT(victimPlayer->duel);

            victimPlayer->SetHealth(1);

            victimPlayer->duel->opponent->Combat().CombatStopWithPets(true);
            victimPlayer->Combat().CombatStopWithPets(true);

            victimPlayer->CastSpell(victimPlayer, 7267, true);                  // beg
            victimPlayer->DuelComplete(DUEL_WON);
        }
    }

    DEBUG_FILTER_LOG(LOG_FILTER_DAMAGE, "DealDamageEnd returned %d damage", damage);

    return damage;
}

struct PetOwnerKilledUnitHelper
{
    explicit PetOwnerKilledUnitHelper(Unit* pVictim) : m_victim(pVictim) {}
    void operator()(Unit* pTarget) const
    {
        if (pTarget->GetTypeId() == TYPEID_UNIT)
        {
            if (pTarget->AI())
            {
                pTarget->AI()->OwnerKilledUnit(m_victim);
            }
        }
    }

    Unit* m_victim;
};

/**
 * @brief Handles creature death notifications, bindings, and loot preparation.
 *
 * @param victim The creature that was killed.
 * @param responsiblePlayer The credited player, if any.
 */
void UnitCombat::JustKilledCreature(Creature* victim, Player* responsiblePlayer)
{
    victim->m_deathState = DEAD;                            // so that IsAlive, IsDead return expected results in the called hooks of JustKilledCreature
                                                            // must be used only shortly before SetDeathState(JUST_DIED) and only for Creatures or Pets

    // some critters required for quests (need normal entry instead possible heroic in any cases)
    if (victim->GetCreatureType() == CREATURE_TYPE_CRITTER && m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        if (CreatureInfo const* normalInfo = ObjectMgr::GetCreatureTemplate(victim->GetEntry()))
        {
            m_owner.KilledMonster(normalInfo, victim->GetObjectGuid());
        }
    }

    // Interrupt channeling spell when a Possessed Summoned is killed
    SpellEntry const* spellInfo = sSpellStore.LookupEntry(victim->GetUInt32Value(UNIT_CREATED_BY_SPELL));
    if (spellInfo && spellInfo->HasAttribute(SPELL_ATTR_EX_FARSIGHT) && spellInfo->HasAttribute(SPELL_ATTR_EX_CHANNELED_1))
    {
        Unit* creator = m_owner.GetMap()->GetUnit(victim->GetCreatorGuid());
        if (creator && creator->GetCharmGuid() == victim->GetObjectGuid())
        {
            Spell* channeledSpell = creator->Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL);
            if (channeledSpell && channeledSpell->m_spellInfo->ID == spellInfo->ID)
            {
                creator->Casting().InterruptNonMeleeSpells(false);
            }
        }
    }

    /* ******************************* Inform various hooks ************************************ */
    // Inform victim's AI
    if (victim->AI())
    {
        victim->AI()->JustDied(&m_owner);
    }

    // Inform Owner
    Unit* pOwner = victim->GetCharmerOrOwner();
    if (victim->IsTemporarySummon())
    {
        if (victim->GetSummonerGuid().IsCreatureOrVehicle())
            if (Creature* pSummoner = victim->GetMap()->GetCreature(victim->GetSummonerGuid()))
                if (pSummoner->AI())
                {
                    pSummoner->AI()->SummonedCreatureJustDied(victim);
                }
    }
    else if (pOwner && pOwner->GetTypeId() == TYPEID_UNIT)
    {
        if (pOwner->AI())
        {
            pOwner->AI()->SummonedCreatureJustDied(victim);
        }
    }

    // Inform Instance Data and Linking
    if (InstanceData* mapInstance = victim->GetInstanceData())
    {
        mapInstance->OnCreatureDeath(victim);
    }

    if (responsiblePlayer)                                  // killedby Player, inform BG
    {
        sBattleGroundHooks.CreatureKilled(*victim, *responsiblePlayer);
    }

    // Notify the outdoor pvp script
    sOutdoorPvPHooks.CreatureDied(responsiblePlayer ? responsiblePlayer->GetCachedZoneId() : m_owner.GetTerrain()->GetZoneId(m_owner.Where().X(), m_owner.Where().Y(), m_owner.Where().Z()), *victim);

    // Start creature death script
    m_owner.GetMap()->ScriptsStart(DBS_ON_CREATURE_DEATH, victim->GetEntry(), victim, responsiblePlayer ? responsiblePlayer : &m_owner);

    if (victim->IsLinkingEventTrigger())
    {
        victim->GetMap()->GetCreatureLinkingHolder()->DoCreatureLinkingEvent(LINKING_EVENT_DIE, victim);
    }

    // Dungeon specific stuff
    if (victim->GetInstanceId())
    {
        Map* m = victim->GetMap();
        Player* creditedPlayer = m_owner.GetCharmerOrOwnerPlayerOrPlayerItself();
        // TODO: do instance binding anyway if the charmer/owner is offline

        if (m->IsDungeon() && creditedPlayer)
        {
            ((DungeonMap*)m)->CreditCreatureKill(victim, creditedPlayer);
        }
    }

    bool isPet = victim->IsPet();

    /* ********************************* Set Death finally ************************************* */
    DEBUG_FILTER_LOG(LOG_FILTER_DAMAGE, "SET JUST_DIED");
    victim->SetDeathState(JUST_DIED);                       // if !spiritOfRedemtionTalentReady always true for unit

    if (isPet)
    {
        return;                                              // Pets might have been unsummoned at this place, do not handle them further!
    }

    /* ******************************** Prepare loot if can ************************************ */
    victim->Combat().DeleteThreatList();
    // only lootable if it has loot or can drop gold
    victim->PrepareBodyLootState();
    // may have no loot, so update death timer if allowed, must be after SetDeathState(JUST_DIED)
    victim->AllLootRemovedFromCorpse();
}

/**
 * @brief Notifies controlled companions that their owner killed a unit.
 *
 * @param pVictim The killed unit.
 */
void UnitCombat::PetOwnerKilledUnit(Unit* pVictim)
{
    // for minipet and guardians (including protector)
    m_owner.CallForAllControlledUnits(PetOwnerKilledUnitHelper(pVictim), CONTROLLED_MINIPET | CONTROLLED_GUARDIANS);
}

/**
 * @brief Applies healing to a victim and sends the corresponding heal log.
 *
 * @param pVictim The healed unit.
 * @param addhealth The attempted healing amount.
 * @param spellProto The spell responsible for the heal.
 * @param critical True if the heal crit.
 * @return The effective health gain.
 */
int32 UnitCombat::DealHeal(Unit* pVictim, uint32 addhealth, SpellEntry const* spellProto, bool critical, uint32 absorb)
{
    int32 gain = pVictim->ModifyHealth(int32(addhealth));

    Unit* unit = &m_owner;

    if (m_owner.CreditsHealToOwner())
    {
        unit = m_owner.GetOwner();
    }

    // overheal = addhealth - gain
    unit->Combat().SendHealSpellLog(pVictim, spellProto->ID, addhealth, addhealth - gain, critical, absorb);

    if (Player* unitPlayer = unit->ToPlayer())
    {
        sBattleGroundHooks.HealingDone(*unitPlayer, gain);

        // use the actual gain, as the overheal shall not be counted, skip gain 0 (it ignored anyway in to criteria)
        if (gain)
        {
            unitPlayer->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_HEALING_DONE, gain, 0, pVictim);
        }

        unitPlayer->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_HIGHEST_HEAL_CASTED, addhealth);
    }

    if (Player* victimPlayer = pVictim->ToPlayer())
    {
        victimPlayer->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_TOTAL_HEALING_RECEIVED, gain);
        victimPlayer->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_HIGHEST_HEALING_RECEIVED, addhealth);
    }

    // Script Event HealedBy
    if (pVictim->GetTypeId() == TYPEID_UNIT && pVictim->AI())
    {
        pVictim->AI()->HealedBy(&m_owner, addhealth);
    }

    return gain;
}

namespace
{
    /// Whether the effect `effect_index` of `spellProto` holds the amount of an aura the retail server rounds when the
    /// level scales it: an effect that applies an aura (the area auras among them) or a persistent area aura. A
    /// percent of maximum mana tick (SPELL_AURA_OBS_MOD_MANA) keeps the fraction its spell modifiers give it and is
    /// left out.
    bool RoundsScaledAmount(SpellEntry const* spellProto, SpellEffectIndex effect_index)
    {
        SpellEffectEntry const* effect = spellProto->GetSpellEffect(effect_index);
        if (!effect || effect->EffectAura == SPELL_AURA_OBS_MOD_MANA)
        {
            return false;
        }
        return IsAuraApplyEffect(spellProto, effect_index) || effect->Effect == SPELL_EFFECT_PERSISTENT_AREA_AURA;
    }
}

int32 UnitCombat::CalculateSpellDamage(Unit const* target, SpellEntry const* spellProto, SpellEffectIndex effect_index, int32 const* effBasePoints,
                                 float* exactValue)
{
    float unusedExact = 0.0f;
    float& exact = exactValue ? *exactValue : unusedExact;
    exact = 0.0f;

    SpellEffectEntry const* spellEffect = spellProto->GetSpellEffect(effect_index);
    if (!spellEffect)
    {
        return 0;
    }

    switch (spellEffect->EffectAura)
    {
        case SPELL_AURA_MOUNTED:
            if (MountCapabilityEntry const* mountCapability = m_owner.GetMountCapability(uint32(spellEffect->EffectMiscValue_1)))
            {
                exact = float(mountCapability->ID);
                return int32(mountCapability->ID);
            }
            break;
        case SPELL_AURA_MOD_SHAPESHIFT:
        {
            // a form that flies names a mount type: its aura holds the capability, as a mount's does
            SpellShapeshiftFormEntry const* form =
                sSpellShapeshiftFormStore.LookupEntry(uint32(spellEffect->EffectMiscValue_0));
            if (form && form->MountTypeID)
            {
                if (MountCapabilityEntry const* capability = m_owner.GetMountCapability(form->MountTypeID))
                {
                    exact = float(capability->ID);
                    return int32(capability->ID);
                }
            }
            break;
        }
        default:
            break;
    }

    bool unitPlayer = m_owner.GetTypeId() == TYPEID_PLAYER;
    uint32 level = m_owner.getLevel();

    SpellModOp const effectOp = effect_index == EFFECT_INDEX_0 ? SPELLMOD_EFFECT1
                                : (effect_index == EFFECT_INDEX_1 ? SPELLMOD_EFFECT2 : SPELLMOD_EFFECT3);

    // a player's mastery effect holds its bonus coefficient times his mastery points, and takes the spell modifiers of
    // the effect's value as any other effect does
    if (unitPlayer)
    {
        if (float const masteryCoefficient = MasteryCoefficient(spellProto, spellEffect))
        {
            exact = Combat::MasteryAmount(masteryCoefficient, m_owner.GetFloatValue(PLAYER_MASTERY));
            if (SpellModMgr* modOwner = m_owner.GetSpellMods())
            {
                modOwner->ApplySpellMod(spellProto->ID, SPELLMOD_ALL_EFFECTS, exact);
                modOwner->ApplySpellMod(spellProto->ID, effectOp, exact);
            }
            return int32(exact);
        }
    }

    // calculate basepoints for armor specialization spells
    if (unitPlayer && spellProto->HasAttribute(SPELL_ATTR_EX8_ARMOR_SPECIALIZATION))
    {
        // check spells not valid for current talent tree or insufficient equipped items
        if (!m_owner.FitArmorSpecializationRules(spellProto))
        {
            return 0;
        }
    }

    uint8 comboPoints = unitPlayer ? m_owner.GetComboPoints() : 0;

    int32 basePoints = 0;
    uint32 spellLevel = 0;
    float comboDamage = 0.0f;
    float scaledFraction = 0.0f;                // what the integer base of a scaled effect drops (758.4 keeps .4); an
                                                // aura's rounded-up base leaves a negative rest (4075.6 gives -.4)

    SpellScalingEntry const* scalingEntry = spellProto->GetSpellScaling();
    GtSpellScalingEntry const* gtScalingEntry = NULL;
    if (scalingEntry && scalingEntry->IsScalableEffect(effect_index))
    {
        if (target && IsAuraApplyEffect(spellProto, effect_index) && IsPositiveEffect(spellProto, effect_index))
        {
            level = std::min(level, target->getLevel());    // a buff takes the lower of the two
        }

        uint32 gtSpellScalingId = level - 1;
        if (int32(scalingEntry->Class) == -1)
        {
            gtSpellScalingId += (MAX_CLASSES - 1) * GT_MAX_LEVEL;
        }
        else
        {
            gtSpellScalingId += (scalingEntry->Class - 1) * GT_MAX_LEVEL;
        }

        gtScalingEntry = sGtSpellScalingStore.LookupEntry(gtSpellScalingId);
    }

    if (gtScalingEntry && effBasePoints && *effBasePoints != spellEffect->EffectBasePoints)
    {
        basePoints = *effBasePoints;                        // a caller's own points replace the scaled value
    }
    else if (gtScalingEntry)
    {
        float Scale = gtScalingEntry->value;
        if (uint32(scalingEntry->CastTimeMax) > 0 && uint32(scalingEntry->CastTimeMaxLevel) > level)
        {
            Scale *= float(scalingEntry->CastTimeMin + float(level - 1) * (scalingEntry->CastTimeMax - scalingEntry->CastTimeMin) / (scalingEntry->CastTimeMaxLevel - 1)) / float(scalingEntry->CastTimeMax);
        }
        if (uint32(scalingEntry->NerfMaxLevel) > level)
        {
            Scale *= (1.0f - scalingEntry->NerfFactor) * (level - 1) / (scalingEntry->NerfMaxLevel - 1) + scalingEntry->NerfFactor;
        }

        float const scaledBase = scalingEntry->Coefficient[effect_index] * Scale;
        // an aura's amount is the nearest whole number of the scaled base, a damage or heal effect's its integer part
        // (the fraction goes on in `exact`: a rounded-up aura holds a negative rest)
        basePoints = RoundsScaledAmount(spellProto, effect_index) ? Combat::ScaledAuraPoints(scaledBase)
                                                                  : int32(scaledBase);
        scaledFraction = scaledBase - float(basePoints);
        int32 randomPoints = int32(scalingEntry->Coefficient[effect_index] * Scale * scalingEntry->Variance[effect_index]);
        basePoints += irand(-randomPoints, randomPoints) / 2;
        comboDamage = uint32(scalingEntry->ComboPointsCoefficient[effect_index] * Scale);
    }
    else
    {
        spellLevel = spellProto->GetSpellLevel(); // reaches the DBC store
        uint32 maxLevel = spellProto->GetMaxLevel();
        uint32 baseLevel = spellProto->GetBaseLevel();

        Combat::SpellLegacyValue const legacy = Combat::SpellLegacyValueRange(
                level, maxLevel, baseLevel, spellEffect->EffectRealPointsPerLevel,
                effBasePoints ? *effBasePoints : spellEffect->EffectBasePoints, spellEffect->EffectDieSides,
                spellEffect->EffectPointsPerResource);
        // the value reads the client's level bonus (legacy.level); the level-damage formula below keeps the level it has
        // always read, the caster's clamped to the spell's max level, base level and spell level, which the client has no
        // counterpart of for values
        uint32 formulaLevel = maxLevel ? std::min(level, maxLevel) : level;
        formulaLevel = std::max(formulaLevel, baseLevel);
        level = std::max(formulaLevel, spellLevel) - spellLevel;
        basePoints = legacy.minPoints == legacy.maxPoints ? legacy.minPoints
                                                          : irand(legacy.minPoints, legacy.maxPoints);
        comboDamage = legacy.comboDamage;
    }

    int32 value = basePoints;

    // random damage
    if (comboDamage != 0 && unitPlayer && target && (target->GetObjectGuid() == m_owner.GetComboTargetGuid() || spellProto->HasAttribute(SPELL_ATTR_EX8_IGNORE_TARGET_FOR_COMBO_POINTS)))
    {
        value += (int32)(comboDamage * comboPoints);
    }

    exact = float(value) + scaledFraction;

    if (SpellModMgr* modOwner = m_owner.GetSpellMods())
    {
        modOwner->ApplySpellMod(spellProto->ID, SPELLMOD_ALL_EFFECTS, value);

        modOwner->ApplySpellMod(spellProto->ID, effectOp, value);

        // the same modifiers applied to a float keep the fraction the integer value drops
        if (exactValue)
        {
            modOwner->ApplySpellMod(spellProto->ID, SPELLMOD_ALL_EFFECTS, exact);
            modOwner->ApplySpellMod(spellProto->ID, effectOp, exact);
        }
    }

    if (!gtScalingEntry && spellProto->Attributes & SPELL_ATTR_LEVEL_DAMAGE_CALCULATION && spellLevel &&
            spellEffect->Effect != SPELL_EFFECT_WEAPON_PERCENT_DAMAGE &&
            spellEffect->Effect != SPELL_EFFECT_KNOCK_BACK &&
            (spellEffect->Effect != SPELL_EFFECT_APPLY_AURA || spellEffect->EffectAura != SPELL_AURA_MOD_DECREASE_SPEED))
    {
        value = int32(value * 0.25f * exp(level * (70 - spellLevel) / 1000.0f));
        exact = float(exact * 0.25f * exp(level * (70 - spellLevel) / 1000.0f));
    }

    return value;
}
