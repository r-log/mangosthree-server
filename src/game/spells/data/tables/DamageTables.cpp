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

#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/TableSupport.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <limits>

namespace
{
    /// The shields whose absorbs Incanter's Absorption counts: Mage Ward and Mana Shield.
    constexpr uint32 INCANTERS_ABSORPTION_SHIELDS[] =
    {
        543,
        1463,
    };

    /// The death-prevention auras. The chance and the percent are read from the holder's effects the row names; the
    /// follow-up is cast by the bearer on himself, and its cooldown on him is the lockout between two saves.
    constexpr DeathPreventionRow DEATH_PREVENTION[] =
    {
        // Cheat Death: "reduce you to 10% of your maximum health ... cannot occur more than once per 90 seconds."
        { 31228, 0, -1, 10, DEATH_PREVENTION_FLOOR, 31231, -1, 90, false, 0 },
        { 31229, 0, -1, 10, DEATH_PREVENTION_FLOOR, 31231, -1, 90, false, 0 },
        { 31230, 0, -1, 10, DEATH_PREVENTION_FLOOR, 31231, -1, 90, false, 0 },
        // Ardent Defender: the attack that would kill him heals him to the percent of effect 1 (15) of his maximum
        // health; the 20% off every hit is its AbsorbHook row
        { 31850, -1, 1, 0, DEATH_PREVENTION_FLOOR_AND_HEAL, 66235, 0, 0, true, 0 },
        // Guardian Spirit: "prevents the target from dying by sacrificing itself ... heals the target of $s2%", at most
        // 200% of the priest's own maximum health
        { 47788, -1, 1, 0, DEATH_PREVENTION_HEAL_PERCENT, 48153, 0, 0, true, 200 },
        // Cauterize: "bring you to $s2% of your maximum health ... burn ... once per minute."
        { 86948, 0, 1, 0, DEATH_PREVENTION_FLOOR_AND_HEAL, 87023, 1, 60, false, 0 },
        { 86949, 0, 1, 0, DEATH_PREVENTION_FLOOR_AND_HEAL, 87023, 1, 60, false, 0 },
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(DeathPreventionRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    static_assert(SortedBySpellId(INCANTERS_ABSORPTION_SHIELDS), "Incanter's Absorption shields are sorted, each once");

    static_assert(SortedBySpellId(DEATH_PREVENTION), "death-prevention rows are sorted, each once");

    /// The damage shields a hit spends before every other, in the order it spends them: Ancestral Resolve's percent cut
    /// comes off before any shield takes a point, and Divine Aegis goes before Power Word: Shield however old each is.
    /// The shields the table does not name keep the order they were applied in.
    constexpr uint32 ABSORB_SPENT_FIRST[] =
    {
        77829,  // Ancestral Resolve, rank 1: a percent of the hit while its holder casts, never spent
        77830,  // Ancestral Resolve, rank 2
        47753,  // Divine Aegis
    };

    /// The damage spells that take none of their caster's damage-done bonus.
    constexpr uint32 DAMAGE_WITHOUT_DONE_BONUS[] =
    {
        12723,  // Sweeping Strikes' copy (the hit's dealt damage, which already holds the done percents; its damage
                // class is none, so the done step would run in full)
        17962,  // Conflagrate's hit (a share of the Immolate tick, which holds the done bonus)
        22482,  // Blade Flurry's copy (the hit's dealt damage, which already holds the done percents; its damage
                // class is none, so the done step would run in full)
        63675,  // Improved Devouring Plague's hit
        83077,  // Improved Serpent Sting's hit (a share of a full sting, whose tick holds the done bonus)
        85421,  // Burning Embers' tick (a share of a hit that already holds the warlock's bonus)
        85455,  // Bane of Havoc's copy (a share of a hit that already holds the warlock's bonus)
        99000,  // Flaming Torment (a share of a strike that already holds the death knight's bonus; a guard, as the
                // client marks it with no damage modifiers)
    };

    static_assert(SortedBySpellId(DAMAGE_WITHOUT_DONE_BONUS), "no-done-bonus damage ids are sorted, each once");

    /// The shares of a hit that has already taken its target's damage-taken percents and resilience, and its block.
    /// The retail 4.3.4 sniff (build 15595, 2012-05-28) shows it for 96172: its hit is the same part of its parent's on
    /// every target, whatever that target's resilience and auras; the client marks the four alike.
    constexpr uint32 SHARES_WITHOUT_TAKEN_STEP[] =
    {
        50536,  // Unholy Blight: a share of the Death Coil that landed
        63468,  // Piercing Shots: a share of the shot's hit and absorbed part; its tick adds the bleed bonus itself
        70890,  // Scourge Strike's Shadow part: a share of the physical hit
        96172,  // Hand of Light's hit: a share of its parent's damage and absorbed part
        99000,  // Flaming Torment: a share of the damage a strike dealt (a retail log with the target's magic debuff up
                // shows 6.0 percent of each part)
    };

    static_assert(SortedBySpellId(SHARES_WITHOUT_TAKEN_STEP), "no-taken-step ids are sorted, each once");

    /// The melee-class hits that roll no miss, dodge or parry of their own.
    constexpr uint32 ROLLS_NO_AVOIDANCE[] =
    {
        70890,  // Scourge Strike's Shadow part: the weapon hit it shares in landed
        82364,  // Brutal Impact's first rank: the Skull Bash that casts it landed (never dodged, parried or blocked)
        82365,  // Brutal Impact's second rank: the same
        85384,  // Raging Blow's off-hand hit: the blow 85288 rolled miss, dodge and parry for both of its hits
        89775,  // Glyph of Hemorrhage's bleed: the Hemorrhage that casts it landed
        96103,  // Raging Blow's main-hand hit
        96172,  // Hand of Light's hit: its parent's hit landed, and it is never dodged or parried
        98957,  // Burning Blood: the melee attack that casts it landed
    };

    static_assert(SortedBySpellId(ROLLS_NO_AVOIDANCE), "no-avoidance ids are sorted, each once");

    /// The magic-class spells whose critical strikes do double damage.
    constexpr uint32 CRITICAL_DOUBLES[] =
    {
        51963,  // Gargoyle Strike
    };

    static_assert(SortedBySpellId(CRITICAL_DOUBLES), "double-critical ids are sorted, each once");

    /// The spells whose aura of critical block chance takes the excess of its holder's avoidance as well.
    constexpr uint32 EXCESS_TO_CRITICAL_BLOCK[] =
    {
        2565,   // Shield Block: effect 2 (aura 253, base points 0), the text's "increased by the excess"
    };

    static_assert(SortedBySpellId(EXCESS_TO_CRITICAL_BLOCK), "excess-to-critical-block ids are sorted, each once");

    /// A spell and the index of its effect that holds the cap of its split-damage aura.
    struct SplitCapRow
    {
        uint32 spellId;
        int32 effect;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(SplitCapRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The split-damage spells that end once they have moved a share of their caster's maximum health.
    constexpr SplitCapRow SPLIT_DAMAGE_CAPS[] =
    {
        { 6940, EFFECT_INDEX_1 },   // Hand of Sacrifice
    };

    static_assert(SortedBySpellId(SPLIT_DAMAGE_CAPS), "split-damage cap rows are sorted by spell id, each once");
}

bool DamageBreaksAuras(uint32 attributesEx4)
{
    return !(attributesEx4 & SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC);
}

bool BreaksOnDamageProc(uint32 damage, bool takenDamage, uint32 charges, bool ownSpell, uint32 procAttributesEx4,
                        uint32 auraInterruptFlags, uint32 auraType)
{
    if (!takenDamage || !damage || charges || ownSpell || !DamageBreaksAuras(procAttributesEx4))
    {
        return false;
    }

    switch (auraType)
    {
        case SPELL_AURA_MOD_CONFUSE:
            return true;
        case SPELL_AURA_MOD_STUN:
            return (auraInterruptFlags & AURA_INTERRUPT_FLAG_DAMAGE) != 0;
        default:
            return false;
    }
}

bool AbsorbedSpellHitCounts(uint32 procFlag, uint32 damage, uint32 absorb, bool breaksOnDamage)
{
    constexpr uint32 takenHits = PROC_FLAG_TAKEN_MELEE_HIT | PROC_FLAG_TAKEN_MELEE_SPELL_HIT |
                                 PROC_FLAG_TAKEN_RANGED_HIT | PROC_FLAG_TAKEN_RANGED_SPELL_HIT |
                                 PROC_FLAG_TAKEN_AOE_SPELL_HIT | PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT |
                                 PROC_FLAG_TAKEN_ANY_DAMAGE;
    return !damage && absorb && !breaksOnDamage && (procFlag & takenHits) && !(procFlag & PROC_FLAG_ON_TAKE_PERIODIC);
}

bool SpendsBreakCharge(uint32 procFlag, uint32 damage)
{
    constexpr uint32 takenHits = PROC_FLAG_TAKEN_MELEE_HIT | PROC_FLAG_TAKEN_MELEE_SPELL_HIT |
                                 PROC_FLAG_TAKEN_RANGED_HIT | PROC_FLAG_TAKEN_RANGED_SPELL_HIT |
                                 PROC_FLAG_TAKEN_AOE_SPELL_HIT | PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT |
                                 PROC_FLAG_ON_TAKE_PERIODIC | PROC_FLAG_TAKEN_ANY_DAMAGE;
    return damage || !(procFlag & takenHits);
}

bool BreaksOnAnyDamage(uint32 auraInterruptFlags, uint32 auraType)
{
    return BreaksOnDamageProc(1, true, 0, false, 0, auraInterruptFlags, auraType);
}

bool BreaksOnFirstDamageByCharge(uint32 charges, uint32 procFlags, uint32 auraType)
{
    uint32 const anyDamageTaken = PROC_FLAG_TAKEN_MELEE_HIT | PROC_FLAG_TAKEN_MELEE_SPELL_HIT |
                                  PROC_FLAG_TAKEN_RANGED_HIT | PROC_FLAG_TAKEN_RANGED_SPELL_HIT |
                                  PROC_FLAG_TAKEN_AOE_SPELL_HIT | PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT |
                                  PROC_FLAG_ON_TAKE_PERIODIC;
    return charges == 1 && (procFlags & anyDamageTaken) == anyDamageTaken &&
           (auraType == SPELL_AURA_MOD_CONFUSE || auraType == SPELL_AURA_MOD_STUN);
}

bool CountsPreventedDamage(uint32 auraType, uint32 auraInterruptFlags, uint32 charges)
{
    if (auraType == SPELL_AURA_MOD_STUN)
    {
        return !charges && (auraInterruptFlags & AURA_INTERRUPT_FLAG_DAMAGE2) &&
               !(auraInterruptFlags & AURA_INTERRUPT_FLAG_DAMAGE);
    }
    return auraType == SPELL_AURA_MOD_FEAR || auraType == SPELL_AURA_MOD_ROOT ||
           auraType == SPELL_AURA_MOD_PACIFY_SILENCE;
}

uint32 ThresholdDamage(uint32 damage, uint32 absorbed, float reductionMultiplier)
{
    double const taken = double(damage) + double(absorbed);
    double const counted = reductionMultiplier > 0.0f && reductionMultiplier < 1.0f
                           ? taken / reductionMultiplier + 0.5 : taken;
    uint32 const most = std::numeric_limits<uint32>::max();
    return counted >= double(most) ? most : uint32(counted);
}

float BreakOnDamageChance(uint32 countedDamage, uint32 holderMaxHealth, int32 msSinceApplied)
{
    // the window and the health share quote the retail 4.3.4 sniff (build 15595): 62 hits inside 0.5 s broke nothing,
    // and after it the chance fits the hit's damage over 0.080 of the holder's maximum health
    if (msSinceApplied < kBreakWindowMs || !holderMaxHealth)
    {
        return 0.0f;
    }
    float const chance = 100.0f * float(countedDamage) / (kBreakHealthShare * float(holderMaxHealth));
    return chance < 100.0f ? chance : 100.0f;
}

bool CountsForIncantersAbsorption(uint32 spellId)
{
    return Holds(INCANTERS_ABSORPTION_SHIELDS, spellId);
}

float Spells::CreatureAttackPowerShare(uint32 creatureEntry, uint32 spellId)
{
    if (creatureEntry == 2038 && spellId == 1822)           // Lord Melenas' Rake
    {
        return 0.147f;
    }
    if (creatureEntry == 38518 && spellId == 69304)         // Warrior-Matic NX-01's Thunder Clap
    {
        return 0.228f;
    }
    return 0.0f;
}

uint32 Spells::AbsorbSpendOrder(uint32 spellId)
{
    const uint32 count = uint32(sizeof(ABSORB_SPENT_FIRST) / sizeof(ABSORB_SPENT_FIRST[0]));
    for (uint32 place = 0; place < count; ++place)
    {
        if (ABSORB_SPENT_FIRST[place] == spellId)
        {
            return place;
        }
    }
    return count;
}

bool Spells::IsUnnoticed(uint32 spellId)
{
    return spellId == 81281 || spellId == 81288 ||          // the two ranks of Fungal Growth
           spellId == 83676 ||                              // Resistance is Futile's watch on a mark
           spellId == 88611 ||                              // Smoke Bomb's cloud: no fight, no stealth broken
           spellId == 79124 || spellId == 79126 ||          // Groggy, which a Sap leaves: the rogue stays hidden
           spellId == 51699;                                // Honor Among Thieves' point: the enemy stays hidden
}

bool Spells::PiercesSchoolImmunity(uint32 spellId)
{
    return spellId == 88611;                                // Smoke Bomb's cloud
}

bool Spells::DrawsIntoCombat(SpellEntry const& spell)
{
    return !spell.HasAttribute(SPELL_ATTR_EX3_NO_INITIAL_AGGRO) && !IsUnnoticed(spell.ID);
}

bool Spells::ResistDrawsIntoCombat(SpellEntry const& spell)
{
    return spell.ID == 453 || DrawsIntoCombat(spell);       // Mind Soothe
}

bool Spells::DamageTakesNoDoneBonus(uint32 spellId)
{
    return Holds(DAMAGE_WITHOUT_DONE_BONUS, spellId);
}

bool Spells::ShareTakesNoTakenStep(uint32 spellId)
{
    return Holds(SHARES_WITHOUT_TAKEN_STEP, spellId);
}

bool Spells::RollsNoAvoidance(uint32 spellId)
{
    return Holds(ROLLS_NO_AVOIDANCE, spellId);
}

bool Spells::CriticalDoubles(uint32 spellId)
{
    return Holds(CRITICAL_DOUBLES, spellId);
}

bool Spells::ExcessToCriticalBlock(uint32 spellId)
{
    return Holds(EXCESS_TO_CRITICAL_BLOCK, spellId);
}

uint32 Spells::ExcessToCriticalBlockSpellAt(uint32 index)
{
    return index < std::size(EXCESS_TO_CRITICAL_BLOCK) ? EXCESS_TO_CRITICAL_BLOCK[index] : 0;
}

int32 Spells::SplitDamageCapEffect(uint32 spellId)
{
    SplitCapRow const* end = std::end(SPLIT_DAMAGE_CAPS);
    SplitCapRow const* row = std::lower_bound(std::begin(SPLIT_DAMAGE_CAPS), end, spellId,
                                              [](SplitCapRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->effect : NoSplitDamageCap;
}

bool Spells::SplitDamageBreaks(uint32 splitSpellId, uint32 dispel, uint32 mechanic)
{
    return splitSpellId == 6940 && dispel == DISPEL_MAGIC && mechanic == MECHANIC_POLYMORPH;
}

int32 Spells::SplitDamageWord(int32 word, uint32 moved)
{
    int64 const total = int64(word) + int64(moved);
    return int32(std::min<int64>(total, std::numeric_limits<int32>::max()));
}

bool Spells::SplitDamageCapReached(int32 word, uint32 casterMaxHealth, int32 percent)
{
    if (word <= 0 || percent <= 0)
    {
        return false;
    }
    return uint64(word) >= uint64(casterMaxHealth) * uint64(percent) / 100;
}

DeathPreventionRow const* DeathPreventionFor(uint32 spellId)
{
    DeathPreventionRow const* end = std::end(DEATH_PREVENTION);
    DeathPreventionRow const* row = std::lower_bound(std::begin(DEATH_PREVENTION), end, spellId,
                                                     [](DeathPreventionRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row : NULL;
}

bool Spells::HitTakesStealth(uint32 stealthId, uint32 hitId)
{
    return stealthId != 11327 ||                            // Vanish, the 3 s
           hitId == 91565;                                  // Faerie Fire's debuff
}

bool Spells::FormsStandTogether(ShapeshiftForm one, ShapeshiftForm other)
{
    return (one == FORM_STEALTH && other == FORM_SHADOW_DANCE) ||
           (one == FORM_SHADOW_DANCE && other == FORM_STEALTH);
}

bool Spells::TickTakesNoTakenStep(uint32 spellId)
{
    return ShareTakesNoTakenStep(spellId) || spellId == 879;
}

bool Spells::TickMetResilience(uint32 spellId, bool glyphed)
{
    return TickTakesNoTakenStep(spellId) || spellId == 12654 || (spellId == 44614 && glyphed);
}

bool Spells::EndsInvisibility(uint32 spellId)
{
    return spellId == 91565;
}
