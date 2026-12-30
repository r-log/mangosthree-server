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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_AURARULETABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_AURARULETABLES_H

#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"
#include "data/dbc/DBCStructure.h"

#include <cstddef>

/**
 * @file AuraRuleTables.h
 * @brief What an aura does when it is made and while it holds: charges, stacks, diminishing returns, the aura
 *        state a holder sets, durations and the exclusive resistance sums.
 */

namespace Spells
{
    /// Whether the class mask of a proc aura's effect takes `spell`. A spell without class options is in no mask: a
    /// spell modifier aura (`modifierAura`) takes none, so its charge stays; any other proc aura takes it as before.
    /// Without a spell_proc_event row (`hasProcRow` false) a mask of a class family names spells of that family only:
    /// the same bits in another family are another spell. A row has its own family test, and a generic aura (an item's)
    /// names the family its mask is of nowhere, so both are compared by the mask alone.
    bool ProcMaskTakesSpell(SpellEntry const& spell, ClassFamilyMask const& mask, uint32 auraFamily, bool modifierAura,
                            bool hasProcRow);

    /// The ground auras of the hunter's two traps, Ice Trap (13810) and Explosive Trap (13812): harmful magic that
    /// carries no magic dispel type, which what keeps harmful magic off a unit keeps off too.
    uint32 const TRAP_GROUND_AURAS[] = { 13810, 13812 };

    /// Whether `spellId` is one of TRAP_GROUND_AURAS.
    bool IsTrapGroundAura(uint32 spellId);

    /// Whether damage of an event of `procFlag` takes off an aura of `interruptFlags`: any damage one marked
    /// AURA_INTERRUPT_FLAG_DAMAGE, and all but a periodic tick one marked AURA_INTERRUPT_FLAG_DIRECT_DAMAGE.
    bool InterruptedByDamage(uint32 interruptFlags, uint32 procFlag);
}

/// Whether a modifier aura gets exactly one charge when it applies.
bool IsOneChargeModifierAura(uint32 spellId);

/// Whether a max-health percent aura sets its target's health to the new maximum when it changes.
bool IsHealthToMaxAura(uint32 spellId);

/// Whether an aura holder starts at the spell's maximum stack.
bool IsMaxStackAtCreateAura(uint32 spellId);

/// Whether the control effect of a spell also counts in the one shared diminishing-returns group besides its own group:
/// Deep Freeze (44572) and Ring of Frost's freeze (82691).
bool SharesDiminishingReturns(uint32 spellId);

namespace Spells
{
    /// Whether a recast of the periodic damage `spellId` by the same caster rolls what the old one had not dealt into
    /// the new one (Aura holder replacement, as SPELL_ATTR_EX4_STACK_DOT_MODIFIER spells do): Deep Wounds' bleed (12721),
    /// whose attribute the client data lacks.
    bool RollsUnspentDamage(uint32 spellId);

    /// Whether a steal of the aura `spellId`, which the client marks as not to be stolen, still takes it off its holder
    /// and gives the thief nothing: Lava Flows' haste (65264).
    bool StealOnlyRemoves(uint32 spellId);

    /// Whether the single-target aura `spellId` leaves its target when a change of specialization takes the spell from its
    /// caster: Bane of Havoc (80240).
    bool EndsWithoutItsTalent(uint32 spellId);

    /// Whether the root of the fear `spellId` holds its target in place: Fear (5782) and Psychic Scream (8122) keep their
    /// root effect only for a caster with their glyph (the aura-apply rows of the two take it off otherwise), and the
    /// glyph's text is that the target trembles in place instead of fleeing.
    bool TremblesInPlace(uint32 spellId);

    /// Whether the mount `spellId` is not entered from a transform: Running Wild (87840).
    bool MountRefusesTransform(uint32 spellId);

    /// What a unit takes no aura state as: the aura states start at 1, so 0 stands for none.
    constexpr AuraState NoAuraState = AuraState(0);

    /// The aura state a holder of `spellId` sets on the unit that holds it, while any such holder stands
    /// (SpellAuraHolder::_AddSpellAuraHolder sets it, _RemoveSpellAuraHolder clears it once no other holder of a spell
    /// the table gives that state is left): AURA_STATE_CONFLAGRATE for Immolate (348) alone, the state Conflagrate's
    /// cast check reads on its target for the warlock's own holder (UnitAuras::HasAuraStateForCaster); NoAuraState for every
    /// other spell, the Shadowflame damage over time (47960) and the NPC ranks of Immolate included; and
    /// AURA_STATE_WARRIOR_VICTORY_RUSH for the two Victorious holders (32216, 82368), and AURA_STATE_JUDGEMENT for
    /// every seal (the spells PaladinSpellSpecific answers SPELL_SEAL for: Judgement's cast check asks for it), and
    /// AURA_STATE_DEFENSE for Blood Presence (48263: Rune Strike's cast check asks for it); AURA_STATE_SWIFTMEND for
    /// the druid's Rejuvenations (774, 70691, 90801) and Regrowth (8936), which Swiftmend's cast check asks for, and
    /// AURA_STATE_FAERIE_FIRE for Faerie Fire (91565); AURA_STATE_DEADLY_POISON for the rogue's Deadly Poison (2818),
    /// which Envenom's cast check asks for. A state a reactive window also opens stays while either the
    /// window or a holder gives it. The state the other classes' holders set stays with their family cases.
    AuraState HolderAuraState(uint32 spellId);

    /// Whether a holder of `spellId` sets no Enrage aura state on its unit (AURA_STATE_ENRAGE, which a holder whose
    /// dispel type is Enrage sets and Enraged Regeneration's cast needs) though its dispel type is Enrage: Vengeance's
    /// buff (76691), whose text reads "can be disabled by abilities which dispel Enrage, but does not activate Enraged
    /// Regeneration". A dispel still takes it off; the state a holder of any other Enrage spell sets is unchanged.
    bool SetsNoEnrageState(uint32 spellId);

    /// The mechanics a spell's mechanic immunity mask effect (SPELL_AURA_MECHANIC_IMMUNITY_MASK) makes its holder immune
    /// to, given the number `dataMask` the effect holds in the client data: for Bladestorm (46924) every mechanic of
    /// loss of control and of movement impairment, as its 4.3.4 text reads "cannot be stopped unless killed or
    /// disarmed", and for its creature copies (67541, 69652) and Whirlpool (78732), "unless killed", the disarm as
    /// well; Pillar of Frost's (51271) the grip alone; the glyphed Pillar of Frost's (90259) the mechanics of loss of
    /// control (assumed: not silence, disarm, snares or roots); Killing Spree's (61851) every mechanic of loss of
    /// control and of movement impairment; the data's own mask for every other spell. The aura's modifier reads it.
    uint32 ImmunityMaskOf(uint32 spellId, uint32 dataMask);

    /// The mechanics the cast check of a caster lets `spellId` be cast through: ImmunityMaskOf's, except for the
    /// Bladestorms above, whose immunities hold once they run but give no cast from a stun or a fear: the data's
    /// number (less the disarm for 46924).
    uint32 CastImmunityMaskOf(uint32 spellId, uint32 dataMask);

    /// The diminishing-returns group the table names for a spell, DIMINISHING_NONE for any other: Dragon's Breath (31661,
    /// 35250, 37289) and Glyph of Dragon's Breath (56373), Shackle Undead (9484, 40135) and Glyph of Shackle Undead
    /// (57986) are the disorient group. The table also holds the warrior's, the death knight's and the druid's rows;
    /// the druid's are Cyclone (33786, 88010), Infected Wounds' slow (58179, 58180) and Faerie Fire's debuff (91565).
    DiminishingGroup DiminishingGroupOf(uint32 spellId);

    /// Whether a spell knows no diminishing returns although its mechanic has a group: Solar Beam's silence (81261),
    /// which the beam renews each half second on whoever stands in it.
    bool HasNoDiminishing(uint32 spellId);

    /// Whether the duration of `spellId` is a duration for each Holy Power the cast spent (UnitAuras::CalculateAuraDuration
    /// multiplies it by Spell::GetUsedHolyPower): Inquisition (84963), 4 s for each of the 1 to 3 Holy Power spent. The
    /// duration of every other spell is its own.
    bool LastsPerHolyPower(uint32 spellId);

    /// The most a unit's exclusive resistance auras (aura 143, Aura::HandleAuraModResistanceExclusive) give it in one
    /// school: the highest of their `count` positive `amounts`, 0 when none is positive. Only the highest counts, so a
    /// racial resistance, Mark of the Wild and Shadow Protection never add up; a negative amount is no buff and holds
    /// no place in it.
    int32 HighestExclusive(int32 const* amounts, std::size_t count);

    /// What an exclusive resistance effect of `amount` changes in what a unit carries of its school when it is applied
    /// (`apply`) or taken off, beside `others`, the `count` amounts of the unit's other aura-143 effects on the school:
    /// the difference of HighestExclusive with and without it (the whole of `amount` while it is the highest, the
    /// part by which it passes the next one, 0 under another one), taken off the other way on removal. A negative or
    /// empty amount carries in full: +`amount` on apply, -`amount` on removal.
    int32 ExclusiveChange(int32 const* others, std::size_t count, int32 amount, bool apply);

    /// The longest `spellId` holds a player, in milliseconds, in place of the 8 s limit a duration-limited diminishing
    /// returns group gives by default (GetDiminishingReturnsLimitDuration reads it first): Repentance (20066) 6000, as
    /// the retail 4.3.4 sniff (build 15595, 2012-05-28) shows it on players, 9 of 9 casts at 6,000 ms, and Faerie
    /// Fire's debuff (91565) 40000. Hunter's Mark (1130) 30000: the same sniff shows 30 s on players in 47 of 47
    /// captured auras, a time no client table holds. Wyvern Sting (19386) 6000, as its sleep is cut on a player. 0 for
    /// every other spell, which has no limit of its own in this table.
    int32 PvpDurationLimitMs(uint32 spellId);

    /// Whether a holder of `spellId` is never saved with its player, though it is not passive and has no duration:
    /// Tree of Life's button swap (81098), Bandit's Guile's insight buffs (84745 to 84747), the light on Focus Fire's
    /// button (88843) and Nature's Bounty's buff (96206), which the game puts on again when their reason is there;
    /// and the two the fable's wolf puts on its rider (73841, 73919), which a logout must not keep.
    bool HolderIsNeverSaved(uint32 spellId);

    /// Whether another unit's holder of `spellId` goes with AURA_REMOVE_BY_LEAVING_MAP when its caster or its holder
    /// leaves the map, so that nothing follows its end: Sap (6770), which leaves no Groggy then.
    bool EndsQuietlyOffMap(uint32 spellId);

    /// Whether `spellId` is a hidden aura beside a death knight's presence or a druid's form that stays as long as that
    /// does, though its client data would let a death or an arena entry take it: Improved Blood Presence's rune speed
    /// (63611), Improved Frost Presence's runic power (63621) and Tree of Life's passive (81098).
    /// IsDeathPersistentSpell and UnitAuras::RemoveArenaAuras read it; the removal of the presence or form still takes
    /// them off.
    bool StandsWithItsPresence(uint32 spellId);

    /// Whether `debuff` has no time of its own and stands only while its caster's `partner` is on the same unit:
    /// Blood Frenzy's debuffs (30069, 30070) beside Rend's bleed (94009) or Deep Wounds' (12721), Savage Combat's
    /// (58683, 58684) beside a lasting poison (2818, 3409, 5760, 13218), Brittle Bones' (81325, 81326) beside Frost
    /// Fever (55095) and Jinx's on a unit's costs (85539-85542) beside Curse of Weakness (702). While the game runs,
    /// the partner's removal takes the debuff off.
    bool StandsOnlyBeside(uint32 debuff, uint32 partner);

    /// An aura a login loaded: its spell and its caster.
    struct LoadedAura
    {
        uint32 spellId;
        uint64 casterGuid;
    };

    /// Whether `debuff` of `caster` is to go after a login: a spell StandsOnlyBeside names, with none of its partners
    /// from the same caster among the `count` auras of `held`. A debuff's partner ages while the player is away and
    /// the debuff does not. False for every spell without partners.
    bool LostItsPartners(uint32 debuff, uint64 caster, LoadedAura const* held, std::size_t count);

    /// The effects that move a unit and carry no mechanic.
    constexpr uint32 FORCED_MOVES[] =
    {
        SPELL_EFFECT_KNOCK_BACK, SPELL_EFFECT_PLAYER_PULL, SPELL_EFFECT_KNOCKBACK_FROM_POSITION,
        SPELL_EFFECT_GRAVITY_PULL
    };

    /// Whether `effect` is one of FORCED_MOVES. An immunity to such an effect refuses what others do to a unit, not
    /// what it casts at itself (UnitAuras::IsImmuneToSpellEffect).
    bool IsForcedMove(uint32 effect);

    /// Whether `spellId` is one of the slows the client calls a daze (Dazed, Concussive Shot, Piercing Howl and so
    /// on), which Glyph of Dazzled Prey asks its target for. Wing Clip and the traps' slows are none.
    bool IsDaze(uint32 spellId);
}

#endif
