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

#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/TableSupport.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"

#include <algorithm>
#include <cstddef>
#include <iterator>

namespace
{
    uint32 const BLADESTORM = 46924;

    /// The modifier auras that get exactly one charge.
    constexpr uint32 ONE_CHARGE_MODIFIER_AURAS[] =
    {
        17941,  // Shadow Trance
        22008,  // Netherwind Focus
        34936,  // Backlash
        47283,  // Empowered Imp (the Imp's proc: the warlock's next Soul Fire is instant)
        51124,  // Killing Machine
        57761,  // Brain Freeze
        64823,  // Elune's Wrath (Balance druid t8 set)
    };

    /// The hidden auras that stay as long as the death knight's presence or the druid's form they stand beside.
    constexpr uint32 STANDS_WITH_ITS_PRESENCE[] =
    {
        63611,  // Improved Blood Presence: rune speed
        63621,  // Improved Frost Presence: runic power
        81098,  // Tree of Life: the passive with Wrath's cast time and the Lifebloom swap
    };

    /// The auras that are never saved with their player or pet.
    constexpr uint32 NEVER_SAVED[] =
    {
        57894,  // Lesser Proportion: the hunter's glyph gives it to his pet at every call
        73841,  // Hunting: the rider of the wolf in Durotar's fable, put on by the wolf and gone with it
        73919,  // the same ride's sight of the kodos, which hides the rider too
        81098,  // Tree of Life: the button swap
        84745,  // Bandit's Guile: the three insight buffs, which the talent's unsaved state would leave behind
        84746,
        84747,
        88843,  // Focus Fire: the light on its button
        96206,  // Nature's Bounty: Nourish's cast time
    };

    /// The max-health percent auras that set their target's health to the new maximum.
    constexpr uint32 HEALTH_TO_MAX_AURAS[] =
    {
        60430,  // Molten Fury
        64193,  // Heartbreak
        65737,  // Heartbreak
    };

    /// The auras whose holders start at the spell's maximum stack.
    constexpr uint32 MAX_STACK_AT_CREATE_AURAS[] =
    {
        24575,  // Brittle Armor
        24659,  // Unstable Power
        24662,  // Restless Strength
        26464,  // Mercurial Shield
        62519,  // Attuned to Nature
        63050,  // Sanity
        64455,  // Feral Essence
        65294,  // Empowered
        71564,  // Deadly Precision
    };

    /// The spells whose control effect also counts in the shared diminishing-returns group.
    constexpr uint32 SHARED_DIMINISHING[] =
    {
        44572,  // Deep Freeze
        82691,  // Ring of Frost (the freeze)
    };

    static_assert(SortedBySpellId(STANDS_WITH_ITS_PRESENCE), "presence aura ids are sorted, each once");
    static_assert(SortedBySpellId(ONE_CHARGE_MODIFIER_AURAS), "one-charge modifier ids are sorted, each once");

    static_assert(SortedBySpellId(HEALTH_TO_MAX_AURAS), "health-to-max ids are sorted, each once");

    static_assert(SortedBySpellId(MAX_STACK_AT_CREATE_AURAS), "max-stack ids are sorted, each once");

    static_assert(SortedBySpellId(SHARED_DIMINISHING), "shared diminishing ids are sorted, each once");

    /// The periodic damage spells whose recast rolls the damage the old one had not dealt into the new one's ticks.
    constexpr uint32 ROLLS_UNSPENT_DAMAGE[] =
    {
        12721,  // Deep Wounds: the retail sniff's 72 refreshes (new tick = (own x 6 + old x ticks left) / 7)
    };

    static_assert(SortedBySpellId(ROLLS_UNSPENT_DAMAGE), "unspent-damage rolling ids are sorted, each once");

    /// A spell whose holder sets an aura state on the unit that holds it.
    struct HolderAuraStateRow
    {
        uint32 spellId;
        AuraState state;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(HolderAuraStateRow const (&rows)[N])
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

    /// The spells whose holders set an aura state on their holder. Conflagrate's state is per caster
    /// (UnitAuras::HasAuraStateForCaster): its cast check asks for the warlock's own Immolate. The warrior's Victorious
    /// states are the unit's: Victory Rush's usable state stands while either holder does. The paladin's seals are the
    /// spells PALADIN_SPELL_SPECIFICS answers SPELL_SEAL for: the state Judgement's cast check asks for stands while
    /// any seal does. The death knight's Blood Presence gives the defense state Rune Strike asks for, beside the window
    /// a dodge or a parry opens (UnitCombat::StartReactiveTimer), and neither ends the other's.
    /// The druid's Rejuvenations and Regrowth give the state Swiftmend's cast check asks for, whoever cast them.
    constexpr HolderAuraStateRow HOLDER_AURA_STATES[] =
    {
        { 348, AURA_STATE_CONFLAGRATE },            // Immolate
        { 774, AURA_STATE_SWIFTMEND },              // Rejuvenation
        { 2818, AURA_STATE_DEADLY_POISON },         // Deadly Poison
        { 8936, AURA_STATE_SWIFTMEND },             // Regrowth
        { 20154, AURA_STATE_JUDGEMENT },            // Seal of Righteousness
        { 20164, AURA_STATE_JUDGEMENT },            // Seal of Justice
        { 20165, AURA_STATE_JUDGEMENT },            // Seal of Insight
        { 31801, AURA_STATE_JUDGEMENT },            // Seal of Truth
        { 32216, AURA_STATE_WARRIOR_VICTORY_RUSH }, // Victorious
        { 33127, AURA_STATE_JUDGEMENT },            // Seal of Command, a creature's
        { 37555, AURA_STATE_JUDGEMENT },            // Mark of Light, a creature's seal
        { 38008, AURA_STATE_JUDGEMENT },            // Seal of Blood, a creature's
        { 41459, AURA_STATE_JUDGEMENT },            // Seal of Blood, a creature's
        { 48263, AURA_STATE_DEFENSE },              // Blood Presence
        { 70691, AURA_STATE_SWIFTMEND },            // Rejuvenation, a jump of it
        { 82368, AURA_STATE_WARRIOR_VICTORY_RUSH }, // Victorious (Impending Victory's)
        { 90801, AURA_STATE_SWIFTMEND },            // Rejuvenation, a second one of the client's
        { 91565, AURA_STATE_FAERIE_FIRE },          // Faerie Fire
    };

    static_assert(SortedBySpellId(HOLDER_AURA_STATES), "holder aura state rows are sorted by spell id, each once");

    /// The Enrage-dispel spells whose holders set no Enrage aura state.
    constexpr uint32 SETS_NO_ENRAGE_STATE[] =
    {
        76691,  // Vengeance: its text, "but does not activate Enraged Regeneration" (dispel type 9 in the data)
    };

    static_assert(SortedBySpellId(SETS_NO_ENRAGE_STATE), "no-enrage-state ids are sorted, each once");

    /// A spell and the diminishing-returns group its control effect belongs to.
    struct DiminishingRow
    {
        uint32 spellId;
        DiminishingGroup group;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(DiminishingRow const (&rows)[N])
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

    /// The spells the old tests of the mage's and the priest's cases of GetDiminishingReturnsGroupForSpell gave the
    /// disorient group: the icon 1548 of Dragon's Breath and of its glyph's passive, and the icon 27 of Shackle Undead
    /// and of its glyph's passive.
    /// Hamstring (1715) and Improved Hamstring (24428) are the limit-only group, the duration limit of a hit on a player
    /// (the default 8 s): the rows the warrior's case of that function answered by the family's mask 0x2.
    /// Hungering Cold (49203) and its glyph's passive, the spells of icon 2797, are the disorient group; the roots of
    /// Chilblains (96293, 96294) are the group of cast roots.
    /// The druid's Cyclone (33786) and the creatures' (88010) are the cyclone group; Infected Wounds' slow of both
    /// ranks (58179, 58180) and Faerie Fire's debuff (91565) are limit-only.
    /// Hunter's Mark (1130) is limit-only: a hit on a player has a limit and no diminishing returns.
    /// Freezing Trap (3355), Wyvern Sting (19386) and the creatures' auras of their two icons are the disorient group;
    /// Wyvern Sting's damage (24131) shares the icon but is a damage over time and has none.
    /// The rogue's Blind (2094) and the creatures' of its family are the fear group; Crippling Poison's slows are
    /// limit-only. His stuns have no row: their mechanic puts them with every other stun.
    // generated from the 4.3.4 client data (dragonsbreath)
    // generated from the 4.3.4 client data (shackle)
    constexpr DiminishingRow DIMINISHING_GROUPS[] =
    {
        { 1130, DIMINISHING_LIMITONLY },        // Hunter's Mark [class]
        { 1715, DIMINISHING_LIMITONLY },        // Hamstring [class]
        { 2094, DIMINISHING_FEAR_CHARM_BLIND }, // Blind [class]
        { 3355, DIMINISHING_DISORIENT },        // Freezing Trap [class]
        { 3409, DIMINISHING_LIMITONLY },        // Crippling Poison [class]
        { 9484, DIMINISHING_DISORIENT },        // Shackle Undead [class]
        { 19386, DIMINISHING_DISORIENT },       // Wyvern Sting [class]
        { 24428, DIMINISHING_LIMITONLY },       // Improved Hamstring [other]
        { 26108, DIMINISHING_FEAR_CHARM_BLIND }, // Glimpse of Madness [other]
        { 26180, DIMINISHING_DISORIENT },       // Wyvern Sting, a creature's [other]
        { 26233, DIMINISHING_DISORIENT },       // Wyvern Sting, a creature's [other]
        { 26748, DIMINISHING_DISORIENT },       // Wyvern Sting, a creature's [other]
        { 30981, DIMINISHING_LIMITONLY },       // Crippling Poison, a creature's [other]
        { 31661, DIMINISHING_DISORIENT },       // Dragon's Breath [class]
        { 31932, DIMINISHING_DISORIENT },       // Freezing Trap, a creature's [other]
        { 32013, DIMINISHING_LIMITONLY },       // Mucky Sludge, a creature's [other]
        { 32317, DIMINISHING_LIMITONLY },       // Mucky Sludge, a creature's [other]
        { 33786, DIMINISHING_CYCLONE },         // Cyclone [class]
        { 33925, DIMINISHING_LIMITONLY },       // Phantom Strike, a creature's [other]
        { 34654, DIMINISHING_FEAR_CHARM_BLIND }, // Blind [other]
        { 34694, DIMINISHING_FEAR_CHARM_BLIND }, // Blind [other]
        { 35250, DIMINISHING_DISORIENT },       // Dragon's Breath [other]
        { 36839, DIMINISHING_LIMITONLY },       // Impairing Poison, a creature's [other]
        { 37289, DIMINISHING_DISORIENT },       // Dragon's Breath [other]
        { 39332, DIMINISHING_LIMITONLY },       // Phantom Strike, a creature's [other]
        { 40135, DIMINISHING_DISORIENT },       // Shackle Undead [other]
        { 41186, DIMINISHING_DISORIENT },       // Wyvern Sting, a creature's [other]
        { 41397, DIMINISHING_FEAR_CHARM_BLIND }, // Confusion [other]
        { 41978, DIMINISHING_LIMITONLY },       // Debilitating Poison, a creature's [other]
        { 42972, DIMINISHING_FEAR_CHARM_BLIND }, // Blind [other]
        { 43415, DIMINISHING_DISORIENT },       // Freezing Trap, a creature's [other]
        { 44289, DIMINISHING_LIMITONLY },       // Crippling Poison [class]
        { 48558, DIMINISHING_FEAR_CHARM_BLIND }, // Backfire [other]
        { 49203, DIMINISHING_DISORIENT },       // Hungering Cold [class]
        { 55041, DIMINISHING_DISORIENT },       // Freezing Trap, a creature's [other]
        { 56373, DIMINISHING_DISORIENT },       // Glyph of Dragon's Breath [class]
        { 56404, DIMINISHING_FEAR_CHARM_BLIND }, // Startling Flare [other]
        { 57986, DIMINISHING_DISORIENT },       // Glyph of Shackle Undead [class]
        { 58179, DIMINISHING_LIMITONLY },       // Infected Wounds, rank 1's slow [other]
        { 58180, DIMINISHING_LIMITONLY },       // Infected Wounds, rank 2's slow [other]
        { 63331, DIMINISHING_DISORIENT },       // Glyph of Hungering Cold [class]
        { 81428, DIMINISHING_FEAR_CHARM_BLIND }, // Song of Persuasion [other]
        { 88010, DIMINISHING_CYCLONE },         // Cyclone, the creatures' [other]
        { 91565, DIMINISHING_LIMITONLY },       // Faerie Fire's debuff [other]
        { 96293, DIMINISHING_CONTROL_ROOT },    // Chains of Ice, Chilblains rank 1 [class]
        { 96294, DIMINISHING_CONTROL_ROOT },    // Chains of Ice, Chilblains rank 2 [class]
    };

    static_assert(SortedBySpellId(DIMINISHING_GROUPS), "diminishing rows are sorted by spell id, each once");

    /// The spells that last their duration for each Holy Power the cast spent.
    constexpr uint32 LASTS_PER_HOLY_POWER[] =
    {
        84963,  // Inquisition
    };

    static_assert(SortedBySpellId(LASTS_PER_HOLY_POWER), "per-Holy-Power duration ids are sorted, each once");

    /// A debuff without a time of its own and one of the auras it stands beside.
    struct PartnerRow
    {
        uint32 debuff;
        uint32 partner;
    };

    template <std::size_t N>
    constexpr bool SortedByPair(PartnerRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].debuff < rows[i].debuff ||
                  (rows[i - 1].debuff == rows[i].debuff && rows[i - 1].partner < rows[i].partner)))
            {
                return false;
            }
        }
        return true;
    }

    /// The debuffs that stand only beside another aura of their caster. Trauma and Shadowsnare run their own time.
    constexpr PartnerRow PARTNERS[] =
    {
        { 30069, 12721 },   // Blood Frenzy, rank 1: Deep Wounds
        { 30069, 94009 },   // Blood Frenzy, rank 1: Rend
        { 30070, 12721 },   // Blood Frenzy, rank 2: Deep Wounds
        { 30070, 94009 },   // Blood Frenzy, rank 2: Rend
        { 58683, 2818 },    // Savage Combat, rank 2: Deadly Poison
        { 58683, 3409 },    // Savage Combat, rank 2: Crippling Poison
        { 58683, 5760 },    // Savage Combat, rank 2: Mind-numbing Poison
        { 58683, 13218 },   // Savage Combat, rank 2: Wound Poison
        { 58684, 2818 },    // Savage Combat, rank 1: Deadly Poison
        { 58684, 3409 },    // Savage Combat, rank 1: Crippling Poison
        { 58684, 5760 },    // Savage Combat, rank 1: Mind-numbing Poison
        { 58684, 13218 },   // Savage Combat, rank 1: Wound Poison
        { 81325, 55095 },   // Brittle Bones, rank 1: Frost Fever
        { 81326, 55095 },   // Brittle Bones, rank 2: Frost Fever
        { 85539, 702 },     // Jinx, rage costs: Curse of Weakness
        { 85540, 702 },     // Jinx, energy costs
        { 85541, 702 },     // Jinx, runic power costs
        { 85542, 702 },     // Jinx, focus costs
    };

    static_assert(SortedByPair(PARTNERS), "partner rows are sorted by debuff, then partner, each once");

    /// The spells that hold a player for a limit of their own, and that limit in milliseconds.
    constexpr SpellAnswer PVP_DURATION_LIMITS[] =
    {
        { 1130, 30000 },    // Hunter's Mark
        { 19386, 6000 },    // Wyvern Sting
        { 20066, 6000 },    // Repentance
        { 91565, 40000 },   // Faerie Fire's debuff
    };

    static_assert(SortedBySpellId(PVP_DURATION_LIMITS), "PvP duration limit rows are sorted by spell id, each once");

    /// The slows the client calls a daze: each spell with a MOD_DECREASE_SPEED effect (aura 33) whose Name,
    /// Description or AuraDescription in the 4.3.4 client data says "daze". The client has no single mark for it:
    /// some carry mechanic 11, some 27, some none.
    constexpr uint32 DAZES[] =
    {
        1604,  // Dazed
        5116,  // Concussive Shot
        11113, // Blast Wave
        12323, // Piercing Howl
        12705, // Long Daze
        13496, // Dazed
        15571, // Dazed
        17174, // Concussive Shot
        18118, // Aftermath
        22914, // Concussive Shot
        23600, // Piercing Howl
        26379, // Piercing Shriek
        27634, // Concussive Shot
        29703, // Dazed
        31125, // Blade Twisting
        32674, // Avenger's Shield
        32774, // Avenger's Shield
        35101, // Concussive Barrage
        35955, // Dazed
        37554, // Avenger's Shield
        38256, // Piercing Howl
        38631, // Avenger's Shield
        38767, // Daze
        43530, // Piercing Howl
        50259, // Dazed
        50411, // Dazed
        51372, // Dazed
        51585, // Blade Twisting
        51681, // Rearing Stomp
        52744, // Piercing Howl
        52807, // Avenger's Shield
        52889, // Envenomed Shot
        57799, // Avenger's Shield
        59999, // Avenger's Shield
        61391, // Typhoon
        63529, // Dazed - Avenger's Shield
        68551, // Avenger's Shield
        69927, // Avenger's Shield
        71117, // Avenger's Shield
        75413, // Flame Wave
        77993, // Concussive Strike
        78755, // Avenger's Shield
        79965, // Avenger's Shield
        85691, // Piercing Howl
        88075, // Typhoon
        92784, // Typhoon
        93824, // Stormhammer
        97071, // Blast Wave TEST
        97154, // Concussive Shot
    };
    static_assert(SortedBySpellId(DAZES), "daze ids are sorted, each once");
}

bool IsOneChargeModifierAura(uint32 spellId)
{
    return Holds(ONE_CHARGE_MODIFIER_AURAS, spellId);
}

bool IsHealthToMaxAura(uint32 spellId)
{
    return Holds(HEALTH_TO_MAX_AURAS, spellId);
}

bool IsMaxStackAtCreateAura(uint32 spellId)
{
    return Holds(MAX_STACK_AT_CREATE_AURAS, spellId);
}

bool SharesDiminishingReturns(uint32 spellId)
{
    return Holds(SHARED_DIMINISHING, spellId);
}

bool Spells::RollsUnspentDamage(uint32 spellId)
{
    return Holds(ROLLS_UNSPENT_DAMAGE, spellId);
}

AuraState Spells::HolderAuraState(uint32 spellId)
{
    HolderAuraStateRow const* end = std::end(HOLDER_AURA_STATES);
    HolderAuraStateRow const* row = std::lower_bound(std::begin(HOLDER_AURA_STATES), end, spellId,
                                                     [](HolderAuraStateRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->state : NoAuraState;
}

bool Spells::SetsNoEnrageState(uint32 spellId)
{
    return Holds(SETS_NO_ENRAGE_STATE, spellId);
}

uint32 Spells::ImmunityMaskOf(uint32 spellId, uint32 dataMask)
{
    // Aura 147's number in the data is not a mask of mechanics for these, which hold the mask their text gives
    struct MaskRow
    {
        uint32 spellId;
        uint32 mask;
    };
    uint32 const LOSS_OF_CONTROL = uint32(IMMUNE_TO_MOVEMENT_IMPAIRMENT_AND_LOSS_CONTROL_MASK);
    // the creatures' Bladestorms and Whirlpool "cannot be stopped unless killed": the disarm too
    uint32 const UNLESS_KILLED = LOSS_OF_CONTROL | (1u << (MECHANIC_DISARM - 1));
    static MaskRow const MASKS[] =                      // sorted by spell id
    {
        // Bladestorm: no fear, no remorse, not stopped "unless killed or disarmed"
        { BLADESTORM, LOSS_OF_CONTROL },
        // Pillar of Frost: the grip, which Death Grip carries (knock backs and pulls are refused by effect)
        { 51271, 1u << (MECHANIC_GRIP - 1) },
        // Killing Spree's freedom from loss of control and from what hinders movement; not silence or disarm
        { 61851, LOSS_OF_CONTROL },
        { 67541, UNLESS_KILLED },                       // Bladestorm (creature)
        { 69652, UNLESS_KILLED },                       // Bladestorm (creature)
        { 78732, UNLESS_KILLED },                       // Whirlpool (creature)
        // the glyphed Pillar of Frost's loss of control; not silence, disarm, snare or root
        { 90259, (1u << (MECHANIC_CHARM - 1)) | (1u << (MECHANIC_DISORIENTED - 1)) | (1u << (MECHANIC_FEAR - 1)) |
                 (1u << (MECHANIC_SLEEP - 1)) | (1u << (MECHANIC_STUN - 1)) | (1u << (MECHANIC_FREEZE - 1)) |
                 (1u << (MECHANIC_KNOCKOUT - 1)) | (1u << (MECHANIC_POLYMORPH - 1)) | (1u << (MECHANIC_BANISH - 1)) |
                 (1u << (MECHANIC_SHACKLE - 1)) | (1u << (MECHANIC_TURN - 1)) | (1u << (MECHANIC_HORROR - 1)) |
                 (1u << (MECHANIC_SAPPED - 1)) },
    };
    for (MaskRow const& row : MASKS)
    {
        if (row.spellId == spellId)
        {
            return row.mask;
        }
    }
    return dataMask;
}

uint32 Spells::CastImmunityMaskOf(uint32 spellId, uint32 dataMask)
{
    // A Bladestorm's immunities hold while it runs; its cast is no way out of a stun or a fear, so the cast check
    // keeps the data's number (less the disarm for the warrior's)
    switch (spellId)
    {
        case BLADESTORM:
            return dataMask & ~(1u << (MECHANIC_DISARM - 1));
        case 67541:
        case 69652:
        case 78732:
            return dataMask;
        default:
            return ImmunityMaskOf(spellId, dataMask);
    }
}

DiminishingGroup Spells::DiminishingGroupOf(uint32 spellId)
{
    DiminishingRow const* end = std::end(DIMINISHING_GROUPS);
    DiminishingRow const* row = std::lower_bound(std::begin(DIMINISHING_GROUPS), end, spellId,
                                                 [](DiminishingRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->group : DIMINISHING_NONE;
}

bool Spells::HasNoDiminishing(uint32 spellId)
{
    return spellId == 81261;
}

bool Spells::LastsPerHolyPower(uint32 spellId)
{
    return Holds(LASTS_PER_HOLY_POWER, spellId);
}

int32 Spells::HighestExclusive(int32 const* amounts, std::size_t count)
{
    int32 highest = 0;
    for (std::size_t i = 0; i < count; ++i)
    {
        highest = std::max(highest, amounts[i]);
    }
    return highest;
}

int32 Spells::ExclusiveChange(int32 const* others, std::size_t count, int32 amount, bool apply)
{
    if (amount <= 0)
    {
        return apply ? amount : -amount;
    }
    int32 const alone = HighestExclusive(others, count);
    int32 const together = std::max(alone, amount);
    return apply ? together - alone : alone - together;
}

bool Spells::StandsWithItsPresence(uint32 spellId)
{
    return Holds(STANDS_WITH_ITS_PRESENCE, spellId);
}

bool Spells::StandsOnlyBeside(uint32 debuff, uint32 partner)
{
    return std::any_of(std::begin(PARTNERS), std::end(PARTNERS), [debuff, partner](PartnerRow const& row)
    {
        return row.debuff == debuff && row.partner == partner;
    });
}

bool Spells::LostItsPartners(uint32 debuff, uint64 caster, LoadedAura const* held, std::size_t count)
{
    bool const bound = std::any_of(std::begin(PARTNERS), std::end(PARTNERS), [debuff](PartnerRow const& row)
    {
        return row.debuff == debuff;
    });
    return bound && std::none_of(held, held + count, [debuff, caster](LoadedAura const& aura)
    {
        return aura.casterGuid == caster && StandsOnlyBeside(debuff, aura.spellId);
    });
}

bool Spells::HolderIsNeverSaved(uint32 spellId)
{
    return Holds(NEVER_SAVED, spellId);
}

bool Spells::EndsQuietlyOffMap(uint32 spellId)
{
    return spellId == 6770;                                 // Sap
}

bool Spells::IsForcedMove(uint32 effect)
{
    return std::find(std::begin(FORCED_MOVES), std::end(FORCED_MOVES), effect) != std::end(FORCED_MOVES);
}

int32 Spells::PvpDurationLimitMs(uint32 spellId)
{
    return int32(AnswerOf(PVP_DURATION_LIMITS, spellId));
}

bool Spells::IsDaze(uint32 spellId)
{
    return Holds(DAZES, spellId);
}

bool Spells::ProcMaskTakesSpell(SpellEntry const& spell, ClassFamilyMask const& mask, uint32 auraFamily,
                                bool modifierAura, bool hasProcRow)
{
    SpellClassOptionsEntry const* classOptions = spell.GetSpellClassOptions();
    if (!classOptions)
    {
        return !modifierAura;
    }
    if (!hasProcRow && auraFamily && classOptions->SpellClassSet != auraFamily)
    {
        return false;
    }
    return mask.IsFitToFamilyMask(classOptions->SpellClassMask);
}

bool Spells::IsTrapGroundAura(uint32 spellId)
{
    return std::find(std::begin(TRAP_GROUND_AURAS), std::end(TRAP_GROUND_AURAS), spellId) != std::end(TRAP_GROUND_AURAS);
}

bool Spells::InterruptedByDamage(uint32 interruptFlags, uint32 procFlag)
{
    return (interruptFlags & AURA_INTERRUPT_FLAG_DAMAGE) ||
           ((interruptFlags & AURA_INTERRUPT_FLAG_DIRECT_DAMAGE) && !(procFlag & PROC_FLAG_ON_TAKE_PERIODIC));
}

bool Spells::StealOnlyRemoves(uint32 spellId)
{
    return spellId == 65264;                                // Lava Flows' haste
}

bool Spells::EndsWithoutItsTalent(uint32 spellId)
{
    return spellId == 80240;                                // Bane of Havoc
}

bool Spells::TremblesInPlace(uint32 spellId)
{
    return spellId == 5782 || spellId == 8122;
}

bool Spells::MountRefusesTransform(uint32 spellId)
{
    return spellId == 87840;
}
