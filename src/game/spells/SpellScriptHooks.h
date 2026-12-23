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

#ifndef MANGOSSERVER_SPELLS_SPELLSCRIPTHOOKS_H
#define MANGOSSERVER_SPELLS_SPELLSCRIPTHOOKS_H

#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/Unit.h"                                       // AuraRemoveMode, SpellAuraProcResult

#include <cstddef>
#include <list>
#include <map>
#include <utility>
#include <vector>

class Item;
class GameObject;
class Aura;
class SpellAuraHolder;
class Spell;
struct SpellEntry;

/**
 * @file SpellScriptHooks.h
 * @brief The named hooks a spell script registers on, by spell id, in the spell handler registry.
 *
 * A hook is a site of the registry's table: a traits type with a Key, a Value and a Context. It runs at one point of
 * the spell pipeline, for every spell that reaches that point. Per hook: where it runs, what its outcome does, and
 * what a body may change:
 * - CheckCast: `Spell::CheckCast`, after the checks of the spell's aura effects. Return(result) with any result but
 *   SPELL_CAST_OK refuses the cast; Return(SPELL_CAST_OK) is the same as Continue(). It runs at every check of a cast
 *   (its preparation, its cast, each update of an auto-repeat spell, the trade window's), so a body is a pure check:
 *   it changes nothing and gives the same answer each time. Its units are const.
 * - SelectTargets: `Spell::SetTargetMap`, after the target mode filled the effect's unit list. A body may remove, add
 *   or reorder units, put the caster's raid or party in their place by health
 *   (SelectTargetsContext::RaidOrPartyByHealthWithPets), change the maximum target count the cut after it applies, and
 *   set the cast's script word (SelectTargetsContext::SetCastWord), which the effect-value and done rows of the cast's
 *   hits read.
 *   Return() skips the two filters after it: the caster's removal for SPELL_ATTR_EX_CANT_TARGET_SELF and the cut to the
 *   maximum target count; the game object targets, cut to the same count, and `Spell::CheckTarget` in
 *   `Spell::FillTargetMap` still apply. It runs once per call of `Spell::SetTargetMap`, so once for each of an effect's
 *   two target modes, both filling one list, and again for the party recursion of TARGET_AREAEFFECT_PARTY; it does not
 *   run for an effect that takes the list of an earlier effect, nor when the target mode ends `Spell::SetTargetMap`
 *   itself.
 * - EffectValue: `Spell::HandleEffects`, after the effect's value for this target is calculated. A body changes only
 *   the value; it may read the Holy Power the cast spent (EffectValueContext::UsedHolyPower), read the cast's script
 *   word (EffectValueContext::CastWord) and set it (EffectValueContext::SetCastWord), which the done rows of the
 *   cast's heals and the after-hit row read. An APPLY_AURA effect's aura ignores the value set here: the aura is built
 *   from the effect's base points and its amount is recomputed in the `Aura` constructor, so the seams of an aura's
 *   amount are AuraAmount and a write to the holder's amount once the hit has added it (AuraHandle::SetAmount at the
 *   after-hit hook).
 * - DummyEffect: `Spell::EffectDummy` and `Spell::EffectScriptEffect`, before their family switches. Return() ends the
 *   effect; otherwise the family switches and the script library run. A body may cast, remove auras and shorten the
 *   time a unit's aura has left (AuraHandle::Shorten), cast a dispel and learn what it took off
 *   (DummyEffectContext::CastTriggeredDispel), end its cast (DummyEffectContext::FinishCast), and keep a count
 *   across the cast's effects and targets in the cast's script word.
 * - AfterHit: `Spell::DoAllEffectOnTarget`, after the heal or the damage is dealt; the target may be dead. A body may
 *   cast and remove auras, set the stacks and amounts of a holder through AuraHandle, and read the cast's script word
 *   (AfterHitContext::CastWord). The holder the hit put on its target stands: the hit's effects and the add of the
 *   holder come before the heal is dealt.
 * - AuraAmount: the `Aura` constructor, after the effect's amount is calculated, before the stack multiplies it. A
 *   body changes only the amount: the aura is not built yet. For a school absorb the amount a body leaves is the whole
 *   absorb: the absorb aura's apply adds no spell power part to a spell with a row here (Aura::HandleSchoolAbsorb),
 *   so the holder's slot update, sent before that apply, carries it.
 * - AuraApply: `Unit::AddSpellAuraHolder`, twice. First before the stacking checks, with `real` false: the target
 *   does not hold the holder yet, and a body may only take an effect off it (AuraHandle::RemoveEffect, which never
 *   takes the last) or cap its stack (AuraHandle::CapStacks); the outcome is not read. Then where
 *   `SpellAuraHolder::HandleSpellSpecificBoosts(true)` runs, with `real` true: Return() skips the boosts. A body may
 *   cast, remove other auras, take an effect off its own holder and set the script words.
 * - AuraRemove: `Unit::RemoveSpellAuraHolder`, where `SpellAuraHolder::HandleSpellSpecificBoosts(false)` runs, so
 *   never for AURA_REMOVE_BY_DELETE. Return() skips the boosts. A body may cast and remove other auras, and list the
 *   enemies of the aura's caster around a unit (AuraRemoveContext::EnemiesAround). It is the
 *   boosts' moment; a dummy effect's own body runs on DummyAura. The holder a dispel takes names the unit whose dispel
 *   it was (AuraRemoveContext::dispeller; Unit::RemoveAuraHolderDueToSpellByDispel); every other removal names none.
 * - PeriodicTick: `Aura::PeriodicTick`, for a damage or a heal tick, before the target's steps (its taken bonus, the
 *   crit, its absorb and resist), `Aura::PeriodicDummyTick`, before its family switch, and `Aura::TriggerSpell`, for
 *   the tick of a periodic trigger whose aura has a caster and a trigger target, before its trigger spell is looked
 *   up, with `dummy` true and the effect's amount. Return() ends the tick with nothing dealt or cast. A body may change
 *   the amount and cast at a point (PeriodicTickContext::CastTriggeredAt); a body that removes the ticking aura must
 *   Return().
 * - CheckProc: `Unit::ProcDamageAndSpellFor`, after the proc event accepted a holder. Return(false) drops the holder
 *   from this proc. Return(true) keeps it, and for a holder with no spell_proc_event row its effects then skip
 *   Aura::CanProcFrom (their class mask and the hit's kind, which refuses a hit that dealt nothing), as the core's
 *   mastery procs do; a cast end still procs none of them. Continue() keeps it and leaves those checks to run. A body
 *   changes nothing: the owner's holders are being walked, so it must not cast, nor add or remove an aura. Its units
 *   are const.
 * - OnProc: `Unit::ProcDamageAndSpellFor`, for each effect that passed the class-mask checks, before the aura type's
 *   proc handler. Return(result) is the effect's result and the handler does not run. A body may cast, drop charges,
 *   set the script words, remove the owner's auras that hold no proc of the event, and shorten the owner's cooldowns
 *   (OnProcContext::ShortenCooldown, which tells his client).
 * - DamageDone: three dispatch points. `Unit::SpellDamageBonusDone`, before its family switch: for the spell, then once
 *   for each SPELL_AURA_DUMMY aura of the caster, keyed by that aura's spell, so a talent's row changes the damage of
 *   the spells it covers; the melee dispatch of `Unit::MeleeDamageBonusDone`; and the heal dispatch of
 *   `Unit::SpellHealingBonusDone`. A body changes only the done multiplier. Its damage type is what the caller
 *   passed: SPELL_DIRECT_DAMAGE for a hit, DOT for the amount of a periodic effect (a DoT's or a HoT's apply: DOT does
 *   not tell the two apart); the heal dispatch passes HEAL for a direct heal, but Earth Shield's amount (EarthShield.cpp)
 *   and a Lifebloom apply (SpellAuraDummy.cpp) pass SPELL_DIRECT_DAMAGE. A row for a spell that both heals and
 *   damages cannot tell them apart by the damage type alone: HEAL names a direct heal, nothing else.
 * - CritChance: `Unit::IsSpellCrit`, for a magic or a melee-class spell with a victim, before its family switch. A
 *   body changes only the crit chance. Its damage type tells a hit (SPELL_DIRECT_DAMAGE) from a periodic tick (DOT)
 *   and a heal (HEAL).
 * - DummyAura: `Aura::HandleAuraDummy`, after its check for a real apply or un-apply and before its family switches,
 *   for every real apply and every real un-apply of a SPELL_AURA_DUMMY effect; so never when a unit's modifiers are
 *   only taken off and put back (`Real` false), and never for AURA_REMOVE_BY_DELETE, which skips the un-apply. At a
 *   holder's apply it runs after the holder's slot is sent and before AuraApply; at a holder's removal, before the
 *   slot is cleared and before AuraRemove; a stack change that changes the amount un-applies and re-applies the
 *   effect. Return() ends the handler, as a `return` in its family switches does: the switches, the pet aura and
 *   spell area steps and the script library's OnAuraDummy do not run. A body may cast, with this aura effect as the
 *   trigger or with none, remove other auras, change the effect's amount at the apply and set the script words. The
 *   aura is alive: at a holder's removal the holder's effects before this one are already un-applied and those after
 *   it not yet.
 * - AfterCast: `Spell::finish`, once per cast that finished successfully, only for a spell with a row, after the
 *   cast's targets are handled (an immediate cast's at once, a delayed cast's when its last target is reached, a
 *   channel's at its end; an effect that ends its own cast runs the hook with the targets handled so far) and before
 *   the caster's add-target-trigger auras. Its count is the cast's unit targets whose miss condition is none when the
 *   cast finishes (a delayed spell's target that turned immune or evaded in flight keeps it), other than the caster,
 *   that the caster is not friendly to (the units a player's area spell takes, neutral ones among them; never a pet
 *   or a friend); its point is the cast's destination when it carries one, else its explicit unit target's position,
 *   else the caster's. Return() is the same as Continue(): nothing after the hook depends on it. A body may cast and
 *   remove the caster's auras.
 * - Launch: `Spell::cast`, once per cast that goes off, only for a spell with a row: after its costs are taken and
 *   its go is sent, and, for a delayed spell, after the damage and crit of each target its hit roll let through are
 *   reckoned; before the caster's cast-end proc, and for an immediate spell before its effects. It runs whatever the
 *   cast's targets did with it: a miss, an immunity or a reflect at the launch, or none of them yet for a delayed
 *   spell. Its cast time is the one the cast's timer started at, 0 for a cast that went off as it started. Return()
 *   is the same as Continue(). A body may remove the caster's auras and stacks and end his cooldowns.
 * - CastStart: `Spell::Prepare`, once per cast the caster begins himself (never a triggered one), only for a spell with
 *   a row: after its cast time is set, its cast bar sent and its global cooldown started, and before an instant cast
 *   goes off. A cast that is interrupted or cancelled later has run it. Return() is the same as Continue(). A body may
 *   cast; what it casts changes neither this cast's cast time nor its global cooldown.
 * - PetDeath: `Pet::SetDeathState`, once when a summoned pet (SUMMON_PET) dies, keyed by the spell that summoned it
 *   (UNIT_CREATED_BY_SPELL), before it is unsummoned; the outcome is not read. A pet that is dismissed (the pet bar's
 *   dismiss sets its corpse state itself) and a pet that is unsummoned in any other way has not died and runs nothing.
 *   The pet is dead, so a body casts from its owner (PetDeathContext::CastTriggered); a pet with no owner found runs
 *   the body with none.
 * - PreHit: `Spell::DoSpellHitOnUnit`, once per unit hit, after the cast's precast spells and before the unit's aura
 *   holder and effects. A body may cast at the hit unit (PreHitContext::CastTriggered), from the cast's item, as a
 *   precast spell is cast: Ice Block's Hypothermia, Power Word: Shield's Weakened Soul.
 * - Absorb: `Unit::CalculateDamageAbsorbAndResist`, for each school-absorb aura of the unit hit that the blow reaches,
 *   keyed by the shield's spell, before the shield is spent, where the family switch's custom absorbs ran. A body may
 *   lower the blow's remaining damage and the shield's absorb (AbsorbContext::remaining, ::absorb) and ask for a
 *   reflect (AbsorbContext::Reflect). Return(): the generic step does not spend this shield (the body took its part of
 *   the blow itself: the old `continue`); Continue(): the shield is spent as any (the old `break`). The Druid, Shaman
 *   and Death Knight arms of the same switch are the next users: their `RemainingDamage -= ...; continue` becomes
 *   `ctx.remaining -= ...; Return()`.
 * - DamageTaken: `Unit::DealDamageMods`, at its end, for a hit on the victim that left damage or an absorbed part
 *   (`damage + absorbed` above 0), keyed by the spell of an aura the victim holds: once for each holder of each spell
 *   with a row (Spells::DispatchDamageTaken), each held in use through its row. Every path that deals damage passes
 *   there with the hit's absorbed part, after armor and block: the white swing, the spell hit, the periodic ticks, a
 *   proc's damage, the environmental hit and the `.damage` command. The attacker is the victim himself for an
 *   environmental hit and for damage he does himself. It runs before `Unit::DealDamage`, so a body neither deals
 *   damage nor removes the victim: it may cast (DamageTakenContext::CastTriggeredFrom) and write the amounts of the
 *   holder's auras (AuraHandle::ChangeAmount, SetAmount).
 *
 * EffectValue, AfterHit, AuraAmount, DamageDone, CritChance, AfterCast, Launch, CastStart, PetDeath, PreHit and
 * DamageTaken read no outcome: a body changes the context's values or casts, and answers Continue(). On a Continue()
 * or a Miss() every hook leaves the steps after it as they are.
 *
 * A context holds references to the live objects and to the values a script may change. Built, it checks that this
 * thread owns the unit the hook runs on (`Unit::AssertSpellSeamOwner`).
 */

/// One value per hook, never reused; the legacy sites of SpellHandlerRegistry.h use 1-85.
enum SpellScriptHook
{
    SPELL_SCRIPT_HOOK_CHECK_CAST        = 100,
    SPELL_SCRIPT_HOOK_SELECT_TARGETS    = 101,
    SPELL_SCRIPT_HOOK_EFFECT_VALUE      = 102,
    SPELL_SCRIPT_HOOK_DUMMY_EFFECT      = 103,
    SPELL_SCRIPT_HOOK_AFTER_HIT         = 104,
    SPELL_SCRIPT_HOOK_AURA_AMOUNT       = 105,
    SPELL_SCRIPT_HOOK_AURA_APPLY        = 106,
    SPELL_SCRIPT_HOOK_AURA_REMOVE       = 107,
    SPELL_SCRIPT_HOOK_PERIODIC_TICK     = 108,
    SPELL_SCRIPT_HOOK_CHECK_PROC        = 109,
    SPELL_SCRIPT_HOOK_ON_PROC           = 110,
    SPELL_SCRIPT_HOOK_DAMAGE_DONE       = 111,
    SPELL_SCRIPT_HOOK_CRIT_CHANCE       = 112,
    SPELL_SCRIPT_HOOK_DUMMY_AURA        = 113,
    SPELL_SCRIPT_HOOK_AFTER_CAST        = 114,
    SPELL_SCRIPT_HOOK_LAUNCH            = 115,
    SPELL_SCRIPT_HOOK_CAST_START        = 116,
    SPELL_SCRIPT_HOOK_PET_DEATH         = 117,
    SPELL_SCRIPT_HOOK_PRE_HIT           = 118,
    SPELL_SCRIPT_HOOK_ABSORB            = 119,
    SPELL_SCRIPT_HOOK_DAMAGE_TAKEN      = 120
};

struct AuraApplyContext;

/// What a script may ask of the aura holder it runs for, without the aura headers.
class AuraHandle
{
    friend struct AuraApplyContext;

    public:
        explicit AuraHandle(SpellAuraHolder& holder) : m_holder(holder) {}

        /// The holder's charges; 0 when it has none.
        uint32 Charges() const;
        /// Sets the holder's charges to `charges` and tells the clients; nothing for 0 (a holder is not emptied here:
        /// DropCharge takes one away, and the engine removes a holder whose last charge went). Its body sits in
        /// AuraHandle.cpp.
        void SetCharges(uint32 charges);
        /// Drops one charge and tells the clients; true when that was the last one.
        bool DropCharge();
        /// The amount of the holder's aura at `eff`; 0 when the holder has no aura there.
        int32 Amount(SpellEffectIndex eff) const;
        /// Whether the holder has an aura at `eff`.
        bool HasEffect(SpellEffectIndex eff) const;
        /// Writes the amount of the holder's aura at `eff`, when there is one, without applying the aura again. When the
        /// amount changes and the holder sends its effects' amounts (AFLAG_EFFECT_AMOUNT_SEND), the clients are told.
        void SetAmount(SpellEffectIndex eff, int32 amount);
        /// Writes the amount of the holder's aura at `eff` and applies the aura again with it, as a mastery update
        /// does: the aura's modifier is taken off (Aura::ApplyModifier, not a real application), the amount written
        /// and the modifier put on again, so a stat aura moves the unit's stat (Vengeance's attack power) where
        /// SetAmount writes the number alone. Nothing when the holder has no aura at `eff` or it holds `amount`
        /// already. The holder's stacks and duration are left alone, and so are the unit's health and powers (an aura
        /// that changes a maximum clamps the current value while it is off: it is put back, up to the new maximum).
        /// When the holder sends its effects' amounts (AFLAG_EFFECT_AMOUNT_SEND) the clients are told. Its body sits
        /// in AuraHandle.cpp.
        void ChangeAmount(SpellEffectIndex eff, int32 amount);
        /// Writes the amount the holder's aura at `eff` holds before its caster's done-side bonus (what a script reads as
        /// PeriodicDamageView::amountBeforeDone), when there is one; the aura's amount is not changed.
        void SetAmountBeforeDone(SpellEffectIndex eff, int32 amount);
        /// Takes the holder off its unit now, with `mode` as the reason (Unit::RemoveSpellAuraHolder), so that the holder's
        /// aura-remove row reads that mode: AURA_REMOVE_BY_DAMAGE is the unit's damage breaking a Seed of Corruption.
        /// Nothing when the holder has no unit. A holder the unit's proc loop holds in use stays valid for the rest of
        /// the on-proc row (its deletion waits), so this is safe at the on-proc hook; not at the aura-remove hook, where
        /// the holder is already off. Its body sits in AuraHandle.cpp.
        void Remove(AuraRemoveMode mode);
        /// The holder's stack count.
        uint32 Stacks() const;
        /// Sets the holder's stack count to `stacks`, recomputing and re-applying every aura's amount as a stack change
        /// does: a count at or above the holder's refreshes its duration, and the clients are told. Nothing for 0, and
        /// nothing when the holder's caster cannot be found; the count is not held to the spell's stack limit. Safe at
        /// the after-hit and aura-apply hooks; not at the aura-remove hook, where it would refresh and send a holder
        /// already taken off.
        void SetStacks(uint32 stacks);
        /// Takes the holder's aura at `eff` off its target and out of the holder, then tells the clients the effects the
        /// holder keeps. Nothing when the holder has no aura there, or when that aura is the holder's last: a holder is
        /// removed whole, by the unit's own removal. A holder its target does not hold yet (the aura-apply hook's call
        /// before the add) loses the aura from the holder alone: nothing is un-applied and nothing is sent. Safe at the
        /// aura-apply hook; not at the dummy-aura hook, which runs inside the holder's apply loop, where it would
        /// un-apply an aura the loop has not applied yet.
        void RemoveEffect(SpellEffectIndex eff);
        /// Holds the holder's stack to `stacks` in place of its spell's limit, so a re-application by its caster at
        /// that count refreshes the holder instead of adding a stack; 0 gives the spell's limit back. Nothing is sent.
        void CapStacks(uint32 stacks);
        /// Sets the time the holder has left to 0: the unit removes it as expired at its next update, after any tick
        /// due in that update; a permanent or passive holder is never removed this way. Nothing is removed here, so
        /// it is safe wherever the holder is kept alive.
        void Expire();
        /// Takes `ms` off the time the holder has left and makes what is left its whole duration as well, as the 4.3.4
        /// client is shown a debuff cut short, then tells the clients; a holder left with no time runs out at its
        /// unit's next update, as Expire leaves it. Nothing for `ms` of 0 or less, nor for a holder that does not run
        /// out. Its body sits in SpellScriptHooks.cpp.
        void Shorten(int32 ms);
        /// The script's word for `eff`: zero when the holder is made, never saved or sent.
        int32& ScriptWord(SpellEffectIndex eff);
        /// Why the holder is removed; AURA_REMOVE_BY_DEFAULT until a removal sets it.
        AuraRemoveMode RemoveMode() const;
        /// The guid of the holder's caster.
        ObjectGuid CasterGuid() const;
        /// The holder's caster: its unit when the aura is its own, else the unit of the caster's guid (a player on any
        /// map, a creature on the holder's map); NULL when it is not found.
        Unit* Caster() const;
        /// The milliseconds the holder has left; -1 when it does not run out.
        int32 Duration() const;
        /// The holder's whole duration in milliseconds, the one it was made with (a periodic spell's cut to whole
        /// hasted periods included) or the one a refresh, a re-application or a shortening gave it (a prolonging
        /// keeps it); -1 when it does not run out. Its body sits in AuraHandle.cpp.
        int32 MaxDuration() const;
        /// The milliseconds between the ticks of the holder's aura at `eff`, the caster's haste included (the period
        /// the aura ticks at, not the spell's data), whether that aura ticks or not; 0 when no aura is there.
        /// Its body sits in AuraHandle.cpp.
        int32 Period(SpellEffectIndex eff) const;
        /// The ticks the holder's aura at `eff` has made, the one being dealt at a tick included (the aura's own count,
        /// Aura::GetAuraTicks: the first tick reads 1); 0 when no aura is there. A refresh by the caster is a new aura,
        /// so its count starts again at 0. Its body sits in AuraHandle.cpp.
        uint32 Ticks(SpellEffectIndex eff) const;
        /// Adds `ms` to the time the holder has left, at most up to its whole duration (the one a new holder of the
        /// spell gets for its caster now) plus the time to the next tick of its first periodic aura, so the tick that
        /// falls past the whole duration is kept; the holder's maximum becomes the larger of its old one and the new
        /// time left, then the clients are told. Amounts, periods and tick counts are kept. Nothing is added, and
        /// nothing sent, for a holder that does not run out, for `ms` of 0 or less and for a holder whose time left
        /// already reaches that limit. Its body sits in AuraHandle.cpp.
        void Prolong(int32 ms);
        /// Makes the holder's time left its whole duration again and keeps the tick that is due, as a re-application by
        /// the holder's caster does (Unit::AddSpellAuraHolder): the whole duration is the one a new holder of the spell
        /// gets for its caster now (CalculateSpellDuration: the spell's duration with the caster's modifiers, a periodic
        /// spell's cut to whole hasted periods), not the holder's current maximum, which a carry may have lengthened,
        /// plus the time the holder's first periodic aura has to its next tick; the time left and the maximum both become
        /// that sum, and the due tick stays where it was. Each periodic aura takes the period, and a periodic damage aura
        /// the amount, that a new aura of the spell would get from the caster's stats now (his haste, and his spell power
        /// through the done-side step); no stat modifier is applied again, and the tick counts are left as they are.
        /// The holder's other auras stay as they were. A holder whose caster is not found, or whose spell gives its caster
        /// no duration, is refreshed to its current maximum alone (SpellAuraHolder::RefreshHolder). Tells the clients.
        /// Nothing for a holder that does not run out. Its body sits in AuraHandle.cpp.
        void Refresh();
        /// Makes the holder's time left its current maximum duration and tells the clients (SpellAuraHolder::
        /// RefreshHolder): the whole duration is not reckoned again, and the amounts, the periods and the tick counts stay.
        /// Not Refresh, which reckons them for the caster as a re-application does. Its body sits in AuraHandle.cpp.
        void ResetDuration();

    private:
        /// The holder's aura at `eff`; NULL when it has none there. Its body sits in AuraHandle.cpp.
        Aura* Effect(SpellEffectIndex eff) const;

        SpellAuraHolder& m_holder;
};

/// What a unit has lost of the auras a dispel can take: the stacks it holds of the auras whose spells' dispel types a
/// mask names, noted by spell and caster when the watch is made, against those it holds when Taken is asked. A dispel
/// names the holder it takes by its spell and its caster (Unit::RemoveAuraHolderDueToSpellByDispel) and takes it a
/// stack at a time. Its bodies sit in SpellScriptHooks.cpp.
class DispelWatch
{
    public:
        /// Notes the stacks of each holder of `unit` whose spell's dispel type is one of `dispelMask`'s (the bits of
        /// GetDispellMask), by its spell id and its caster's guid. `unit` must outlive the watch.
        DispelWatch(Unit const& unit, uint32 dispelMask);

        /// The stacks noted that `unit` no longer holds: of each holder noted, the stacks it has lost, all of them for
        /// one it no longer holds, whatever took them. A holder added since and stacks gained count nothing.
        uint32 Taken() const;

    private:
        typedef std::map<std::pair<uint32, uint64>, uint32> Stacks;   ///< stacks by (spell id, raw caster guid)

        /// The stacks of `unit`'s holders whose spells' dispel types `dispelMask` names, by spell and caster.
        static Stacks Held(Unit const& unit, uint32 dispelMask);

        Unit const& m_unit;
        uint32 m_mask;
        Stacks m_before;
};

/// CheckCast's context. Value: SpellCastResult.
struct CheckCastContext
{
    CheckCastContext(Unit const& casterUnit, Unit const* targetUnit, SpellEntry const& spellEntry, bool strictCheck)
        : caster(casterUnit), target(targetUnit), spell(spellEntry), strict(strictCheck)
    {
        caster.AssertSpellSeamOwner();
    }

    Unit const& caster;                             ///< the caster
    Unit const* target;                             ///< the cast's unit target; NULL when it has none
    SpellEntry const& spell;                        ///< the spell cast
    bool strict;                                    ///< `Spell::CheckCast`'s `strict`
};

/// SelectTargets's context. Value: void.
struct SelectTargetsContext
{
    /// `cast` is the cast whose targets are selected and `effectRadius` the radius Spell::SetTargetMap holds when the
    /// hook runs: the effect's, as Spell::GetSpellRangeAndRadius reckons it with the caster's radius modifiers, except
    /// where the target mode rescales it first: TARGET_RANDOM_NEARBY_LOC takes 30 yards for spell 40869 and then a
    /// random share of it (SpellTargeting.cpp:203-207); TARGET_91 and TARGET_RANDOM_NEARBY_DEST a random share of it
    /// when it is above 0 (:232); and each of the four dynamic-object modes, in a cast that carries no destination,
    /// 0 for an effect with no radius index and 10 yards for spell 50019 (:1415, :1420). A context built outside a
    /// cast has neither. `castWord`, when given, is the word the cast's hits share (Spell::m_scriptWord): the cast
    /// passes its own; a context built outside a cast has none.
    SelectTargetsContext(Unit& casterUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                         uint32 implicitTargetMode, std::list<Unit*>& unitTargets, uint32& maxTargetCount,
                         Unit* castTargetUnit = NULL, Spell* cast = NULL, float effectRadius = 0.0f,
                         int32* castWord = NULL)
        : caster(casterUnit), spell(spellEntry), effIndex(effectIndex), targetMode(implicitTargetMode),
          targets(unitTargets), maxTargets(maxTargetCount), castTarget(castTargetUnit), m_cast(cast),
          m_radius(effectRadius), m_castWord(castWord)
    {
        caster.AssertSpellSeamOwner();
    }

    /// Puts in the list, in place of the units it holds, the `count` living units of the lowest health percent among
    /// the members of the caster's raid or party and their pets, him and his pet included, within the context's radius
    /// of the cast's unit target (of the caster when the cast has none): Spell::FillRaidOrPartyHealthPriorityTargets
    /// of the cast, for the whole raid, with the pets and the caster. Circle of Healing's pick. A context built outside
    /// a cast leaves the list empty.
    void RaidOrPartyByHealthWithPets(uint32 count);
    /// Fills `out`, cleared first, with the units an area spell of the caster that strikes enemies takes within
    /// `radius` yards of `center`, as AfterHitContext::EnemiesAround takes them: alive and attackable, no totem, in the
    /// caster's phase, not friendly to a player-controlled caster (hostile to any other), then in the caster's line of
    /// sight. `center` itself among them when it qualifies. Empty when `center` is in no world. Its body sits in
    /// SpellScriptHooks.cpp.
    void EnemiesAround(Unit const& center, float radius, std::list<Unit*>& out) const;
    /// Sets the word the cast's hits share (Spell::m_scriptWord), which the done and the effect-value rows of the
    /// cast's later hits read (DamageDoneContext::CastWord, EffectValueContext::CastWord): the count of the units the
    /// fill kept, say. The cast's word is 0 until a body sets it. Nothing for a context built outside a cast. Its body
    /// sits in SpellScriptHooks.cpp.
    void SetCastWord(int32 value);

    Unit& caster;                                   ///< the caster
    SpellEntry const& spell;                        ///< the spell cast
    SpellEffectIndex effIndex;                      ///< the effect whose targets are selected
    uint32 targetMode;                              ///< the implicit target mode that filled the list
    std::list<Unit*>& targets;                      ///< the effect's unit list, which a body may change
    uint32& maxTargets;                             ///< the most targets the cut after the hook keeps, 0 for no cut,
                                                    ///< which a body may change
    Unit* castTarget;                               ///< the cast's explicit unit target; NULL when it has none

private:
    Spell* m_cast;                                  ///< the cast whose targets are selected; NULL outside a cast
    float m_radius;                                 ///< the radius Spell::SetTargetMap holds when the hook runs: the
                                                    ///< effect's, rescaled first by the random-point and the
                                                    ///< dynamic-object target modes (the constructor's comment)
    int32* m_castWord;                              ///< the cast's shared word (Spell::m_scriptWord); NULL outside
                                                    ///< a cast
};

/// EffectValue's context. Value: void.
struct EffectValueContext
{
    /// `cast` is the cast the effect belongs to (Spell::HandleEffects and the weapon-damage effects pass theirs); a
    /// context built outside a cast has none, and UsedHolyPower answers 0. `castWord`, when given, is the word the
    /// cast's hits share (Spell::m_scriptWord), which the same two callers pass; CastWord answers 0 without it.
    EffectValueContext(Unit& casterUnit, Unit* targetUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                       int32& effectValue, Spell* cast = NULL, int32* castWord = NULL)
        : caster(casterUnit), target(targetUnit), spell(spellEntry), effIndex(effectIndex), value(effectValue),
          m_cast(cast), m_castWord(castWord)
    {
        caster.AssertSpellSeamOwner();
    }

    /// The Holy Power the cast spent, as Spell::GetUsedHolyPower holds it: the power the cost took, 3 under Divine
    /// Purpose (Spell::TakePower sets it so), and 0 for a spell that spends none and for a context built outside a
    /// cast. The spend comes before the effects, so the value is read here as the cast made it. Its body sits in
    /// SpellScriptHooks.cpp.
    uint32 UsedHolyPower() const;
    /// The word the cast's hits share (Spell::m_scriptWord), as the cast's target rows left it
    /// (SelectTargetsContext::SetCastWord) or an effect-value row of an earlier hit: 0 until a row sets it, and 0 for
    /// a context built outside a cast. Its body sits in SpellScriptHooks.cpp.
    int32 CastWord() const;
    /// Sets the word the cast's hits share, which the heal's done row of the same hit reads (DamageDoneContext::
    /// CastWord): the effect value is reckoned before the heal's done step. Nothing for a context built outside a
    /// cast. Its body sits in SpellScriptHooks.cpp.
    void SetCastWord(int32 value);

    Unit& caster;                                   ///< the caster
    Unit* target;                                   ///< the effect's unit target; NULL when it has none
    SpellEntry const& spell;                        ///< the spell cast
    SpellEffectIndex effIndex;                      ///< the effect handled
    int32& value;                                   ///< the effect's value for this target, which a body may change

private:
    Spell* m_cast;                                  ///< the cast the effect belongs to; NULL outside a cast
    int32* m_castWord;                              ///< the cast's shared word (Spell::m_scriptWord); NULL outside
                                                    ///< a cast
};

/// DummyEffect's context. Value: void.
struct DummyEffectContext
{
    /// `cast` is the cast the effect belongs to (Spell::EffectDummy and Spell::EffectScriptEffect pass theirs); a context
    /// built outside a cast has none, and CreateItem makes nothing.
    DummyEffectContext(Unit& casterUnit, Unit* targetUnit, Item* item, GameObject* gameObject,
                       SpellEntry const& spellEntry, SpellEffectIndex effectIndex, int32& effectValue,
                       ObjectGuid originalCasterGuid, Unit* castTargetUnit, int32& scriptWord, Spell* cast = NULL)
        : caster(casterUnit), target(targetUnit), castItem(item), gameObjectTarget(gameObject), spell(spellEntry),
          effIndex(effectIndex), value(effectValue), originalCaster(originalCasterGuid), castTarget(castTargetUnit),
          word(scriptWord), m_cast(cast)
    {
        caster.AssertSpellSeamOwner();
    }

    /// The caster casts `spellId` at `to`, triggered by this spell. `basePoints`, when given, holds
    /// MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// The effect's unit target, when a player, is given the item `itemId` as the cast's own item effect gives one
    /// (Spell::DoCreateItem for this effect): the stack the effect's value makes, held to the item's stack size, into
    /// the target's bags, with the bag-full and the unique-item errors sent to him. Nothing when the context has no cast,
    /// when the spell has no such effect and when the target is not a player. Its body sits in SpellScriptHooks.cpp.
    void CreateItem(uint32 itemId);
    /// The caster casts the dispel `spellId` at `to` as CastTriggered casts it, and answers the stacks of `to`'s auras
    /// the cast took off (DispelWatch), of the dispel types its SPELL_EFFECT_DISPEL effects name in the client's data:
    /// the signal that the dispel took something. A cast that lands later than this call, at its own speed or at
    /// this spell's, has taken nothing yet, and answers 0. Nothing is cast, and 0 answered, for a spell not in the
    /// store.
    uint32 CastTriggeredDispel(Unit& to, uint32 spellId);
    /// Removes every aura of `spellId` from `from`.
    void RemoveAura(Unit& from, uint32 spellId);
    /// Ends the cooldown, and tells the caster's client of it, of every spell on the cooldown map of the caster, when he
    /// is a player, for which `picks` answers true; nothing for a caster that is no player. Its body sits in
    /// SpellScriptHooks.cpp.
    void EndCooldownsWhere(bool (*picks)(SpellEntry const& spell));
    /// Whether the caster is a player who may use a recharge spell: he holds no item of the limit category
    /// `limitCategory` with its charges full (one with fewer charges, or none at all, is the recharge's to find). False
    /// for a caster that is no player. Its body sits in SpellScriptHooks.cpp.
    bool CasterMayRecharge(uint32 limitCategory) const;
    /// Ends the cast the effect belongs to as a successful one (Spell::finish(true)), so that no interrupt message
    /// follows when the body then casts a spell in its place (Penance's heal or hurt). Nothing when the context has no
    /// cast. Its body sits in SpellScriptHooks.cpp.
    void FinishCast();
    /// The temporary enchantment on the caster's equipped, usable weapon in `hand`: its enchantment id; 0 for none, for
    /// a caster that is no player and for a broken weapon. Its body sits in SpellScriptHooks.cpp.
    uint32 TemporaryEnchantOf(WeaponAttackType hand) const;

    Unit& caster;                                   ///< the caster
    Unit* target;                                   ///< the effect's unit target; NULL when it has none
    Item* castItem;                                 ///< the item the spell is cast from; NULL when none
    GameObject* gameObjectTarget;                   ///< the effect's game object target; NULL when it has none
    SpellEntry const& spell;                        ///< the spell cast
    SpellEffectIndex effIndex;                      ///< the effect handled
    int32& value;                                   ///< the effect's value for this target, which a body may change
    ObjectGuid originalCaster;                      ///< the spell's original caster
    Unit* castTarget;                               ///< the cast's explicit unit target; NULL when it has none
    int32& word;                                    ///< the cast's script word: zero when the cast starts, shared by
                                                    ///< every effect and target of it

private:
    Spell* m_cast;                                  ///< the cast the effect belongs to; NULL outside a cast
};

/// AfterHit's context. Value: void.
struct AfterHitContext
{
    /// `castWord`, when given, is the word the cast's hits share (Spell::m_scriptWord): the cast passes its own; a
    /// context built outside a cast has none.
    AfterHitContext(Unit& casterUnit, Unit& targetUnit, SpellEntry const& spellEntry, uint32 dealt, bool critical,
                    uint32 absorbedPart, uint32 resistedPart, bool isHeal, int32* castWord = NULL)
        : caster(casterUnit), target(targetUnit), spell(spellEntry), amount(dealt), crit(critical),
          absorbed(absorbedPart), resisted(resistedPart), heal(isHeal), m_castWord(castWord)
    {
        caster.AssertSpellSeamOwner();
    }

    /// The caster casts `spellId` at `to`, triggered by this spell. `basePoints`, when given, holds
    /// MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// The caster casts `spellId` at `to` as CastTriggered does, but the cast neither waits on nor starts a cooldown: the
    /// spell's own cooldown is taken off his store before the cast (which Spell::CheckCast would refuse on it), and
    /// after it his cooldowns of the spell and of every spell of its category are put back as they were (a triggered
    /// cast starts both). For a caster that is not a player, whose store holds none, it is CastTriggered. Its body sits
    /// in SpellScriptHooks.cpp.
    void CastTriggeredKeepingCooldowns(Unit& to, uint32 spellId);
    /// The caster casts `spellId` at `to`, triggered by his own aura of `auraSpellId` at `auraEffect`, as a proc of
    /// that aura casts: the aura's spell is the trigger and its caster the original caster, so the cast's hits start
    /// no procs, while its cast end does; the hits of a spell TriggeredCastStartsProcs names start procs too, of the
    /// auras TriggeredCastStartsProcsOf admits. False, and nothing cast, when he holds no such aura. `basePoints`, when
    /// given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    bool CastTriggeredByAura(Unit& to, uint32 spellId, uint32 auraSpellId, SpellEffectIndex auraEffect,
                             int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered, with this context's caster as the original caster and this spell as
    /// the trigger. `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered, as his own cast: `from` is the original caster too, and no spell is the
    /// trigger, since a cast of speed 0 takes its trigger's speed (Spell::cast) and would land after this hit, not with
    /// it. CastTriggeredFrom differs in the original caster, which it takes from this context's caster, and in the
    /// trigger; a totem's hit that casts through it makes the totem the owner of the aura it lands, where this makes
    /// `from` (the totem's shaman) the owner.
    void CastTriggeredAsOwn(Unit& from, Unit& to, uint32 spellId);
    /// Fills `out`, cleared first, with the units an area spell of the caster that strikes enemies takes within
    /// `radius` yards of `center`, as the area fill of SPELL_TARGETS_AOE_DAMAGE takes them: alive and attackable, no
    /// totem, in the caster's phase, not friendly to a player-controlled caster (hostile to any other), then in the
    /// caster's line of sight, as Spell::CheckTarget asks. `center` itself among them when it qualifies. Empty when
    /// `center` is in no world.
    void EnemiesAround(Unit const& center, float radius, std::list<Unit*>& out) const;
    /// Tells the units around the caster that `to` is immune to his `spellId`, as the engine tells a spell its target
    /// is immune to (Unit::SendSpellMiss, SPELL_MISS_IMMUNE); nothing is cast.
    void ShowImmune(Unit& to, uint32 spellId);
    /// Removes every aura of `spellId` from `from`.
    void RemoveAura(Unit& from, uint32 spellId);
    /// Whether the caster's cooldown store holds `spellId` on cooldown now (a spell cooldown that has not run out, a
    /// category cooldown too, as the store keeps each as one for every spell it covers). False for a caster that is
    /// not a player (a creature, a pet, a unit another player has charmed), whose store holds none. Its body sits in
    /// SpellScriptHooks.cpp.
    bool OnCooldown(uint32 spellId) const;
    /// Starts a cooldown of `ms` on `spellId` in the caster's store and tells his client (the cooldown packet
    /// Player::ProhibitSpellSchool sends, the spell and `ms`), replacing a cooldown the spell holds; `spellId` need
    /// not be the spell cast (a passive spell's own limiter is kept under its id). The store keeps whole seconds, as a
    /// cast's own cooldown does: it ends `ms` / 1000 seconds on, so a time under a second is told to the client and
    /// kept by no store. Nothing for a caster that is not a player and nothing for an `ms` of 0. Its body sits in
    /// SpellScriptHooks.cpp.
    void StartCooldownOf(uint32 spellId, uint32 ms);
    /// The word the cast's hits share (Spell::m_scriptWord), as the cast's target rows and effect-value rows left it:
    /// 0 until a row sets it, and 0 for a context built outside a cast. Its body sits in SpellScriptHooks.cpp.
    int32 CastWord() const;

    Unit& caster;                                   ///< the unit that dealt the heal or the damage
    Unit& target;                                   ///< the unit it was dealt to
    SpellEntry const& spell;                        ///< the spell cast
    uint32 amount;                                  ///< the heal or the damage dealt, after absorbs and resists
    bool crit;                                      ///< whether it was a critical hit
    uint32 absorbed;                                ///< the part absorbed
    uint32 resisted;                                ///< the part resisted; 0 for a heal
    bool heal;                                      ///< true for a heal, false for damage

private:
    int32* m_castWord;                              ///< the cast's shared word (Spell::m_scriptWord); NULL outside
                                                    ///< a cast
};

/// AuraAmount's context. Value: void. For a school absorb (SPELL_AURA_SCHOOL_ABSORB) the amount a body leaves is the
/// whole absorb, its spell power part included: the absorb aura's apply adds none to a spell with an AuraAmount row.
struct AuraAmountContext
{
    AuraAmountContext(Unit* casterUnit, Unit& targetUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                      int32& auraAmount)
        : caster(casterUnit), target(targetUnit), spell(spellEntry), effIndex(effectIndex), amount(auraAmount)
    {
        target.AssertSpellSeamOwner();
    }

    Unit* caster;                                   ///< the aura's caster; NULL when there is none
    Unit& target;                                   ///< the unit the aura is made for
    SpellEntry const& spell;                        ///< the aura's spell
    SpellEffectIndex effIndex;                      ///< the aura's effect
    int32& amount;                                  ///< the amount of one stack, which a body may change
};

/// AuraApply's context. Value: void.
struct AuraApplyContext
{
    AuraApplyContext(Unit& targetUnit, Unit* casterUnit, SpellEntry const& spellEntry, AuraHandle const& holder,
                     bool realApply)
        : target(targetUnit), caster(casterUnit), spell(spellEntry), aura(holder), real(realApply)
    {
        target.AssertSpellSeamOwner();
    }

    /// The target casts `spellId` at `to`, triggered, for the aura's caster, as the holder's boosts cast: with no
    /// triggering spell. `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered, as its own cast: with no triggering spell and no other original
    /// caster.
    void CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId);
    /// `from` casts `spellId` at `to`, triggered by the applied holder's aura at `eff` (no trigger when the holder has
    /// none there), with no item and no other original caster, as `from->CastCustomSpell(to, spellId, &amount, NULL,
    /// NULL, true, 0, aura)` casts. `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that
    /// effect's own value.
    void CastTriggeredByAura(Unit& from, Unit& to, uint32 spellId, SpellEffectIndex eff, int32 const* basePoints = NULL);
    /// Removes every aura of `spellId` from `from`.
    void RemoveAura(Unit& from, uint32 spellId);

    Unit& target;                                   ///< the unit the aura is applied to
    Unit* caster;                                   ///< the aura's caster; NULL when it cannot be found
    SpellEntry const& spell;                        ///< the aura's spell
    AuraHandle aura;                                ///< the aura's holder
    bool real;                                      ///< true at the call after the holder is added and its auras
                                                    ///< applied; false at the call before the stacking checks, when
                                                    ///< the target does not hold the holder yet and none of its auras
                                                    ///< is applied: a body may then take an effect off the holder
                                                    ///< (AuraHandle::RemoveEffect) or cap its stack
                                                    ///< (AuraHandle::CapStacks)
};

/// AuraRemove's context. Value: void. The holder's auras are already removed when the hook runs, so `aura.Amount` is 0
/// for every effect and `aura.SetAmount` changes nothing.
struct AuraRemoveContext
{
    AuraRemoveContext(Unit& targetUnit, Unit* casterUnit, SpellEntry const& spellEntry, AuraHandle const& holder,
                      AuraRemoveMode removeMode, Unit* dispellingUnit = NULL)
        : target(targetUnit), caster(casterUnit), spell(spellEntry), aura(holder), mode(removeMode),
          dispeller(dispellingUnit)
    {
        target.AssertSpellSeamOwner();
    }

    /// The target casts `spellId` at `to`, triggered, for the aura's caster, as the holder's boosts cast: with no
    /// triggering spell. `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered, as its own cast with the aura's caster as the original caster: with
    /// no triggering spell or aura. The spell picks its targets as a cast of `from` does (a spell that takes the units
    /// friendly to its caster takes `from`'s friends), and the auras and hits it puts on are the aura's caster's.
    /// `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// Fills `out`, cleared first, with the units an area spell of the aura's caster that strikes enemies takes within
    /// `radius` yards of `center`, as AfterHitContext::EnemiesAround does for the caster of a hit: alive and
    /// attackable, no totem, in the caster's phase, not friendly to a player-controlled caster (hostile to any other),
    /// then in the caster's line of sight. `center` itself among them when it qualifies. Empty when `center` is in no
    /// world and when the aura's caster cannot be found.
    void EnemiesAround(Unit const& center, float radius, std::list<Unit*>& out) const;
    /// Removes every aura of `spellId` from `from`.
    void RemoveAura(Unit& from, uint32 spellId);
    /// Removes from `from` the auras of `spellId` that the removed aura's caster put on it
    /// (Unit::RemoveAurasByCasterSpell, which takes its removal as AURA_REMOVE_BY_DEFAULT whatever the mode of this
    /// removal): another caster's aura of the same spell stays.
    void RemoveAuraOfCaster(Unit& from, uint32 spellId);

    Unit& target;                                   ///< the unit the aura is removed from
    Unit* caster;                                   ///< the aura's caster; NULL when it cannot be found
    SpellEntry const& spell;                        ///< the aura's spell
    AuraHandle aura;                                ///< the aura's holder
    AuraRemoveMode mode;                            ///< why the aura is removed
    Unit* dispeller;                                ///< the unit whose dispel took the holder; NULL for every other
                                                    ///< removal
};

/// PeriodicTick's context. Value: void.
struct PeriodicTickContext
{
    PeriodicTickContext(Unit& targetUnit, Unit* casterUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                        AuraHandle const& holder, uint32& tickAmount, bool dummyTick, Aura* thisAura = NULL)
        : target(targetUnit), caster(casterUnit), spell(spellEntry), effIndex(effectIndex), aura(holder),
          amount(tickAmount), dummy(dummyTick), m_aura(thisAura)
    {
        target.AssertSpellSeamOwner();
    }

    /// The aura's caster casts `spellId` at the point, triggered, with the ticking aura's spell as the trigger and no
    /// triggering aura, as AfterCastContext::CastTriggeredAt casts: a cast of the caster's own, so its hits start his
    /// procs. Nothing when the aura has no caster.
    void CastTriggeredAt(float x, float y, float z, uint32 spellId);
    /// The aura's caster casts `spellId` at `to`, triggered by the ticking aura, as `caster->CastSpell(to, spellId,
    /// true, NULL, aura)` casts: with no item, and the original caster and the triggering spell taken from the aura.
    /// Nothing when the aura has no caster, and nothing when the context was built with no aura. `basePoints`, when
    /// given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggeredByAura(Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    Unit& target;                                   ///< the unit the aura ticks on
    Unit* caster;                                   ///< the aura's caster; NULL when it cannot be found
    SpellEntry const& spell;                        ///< the aura's spell
    SpellEffectIndex effIndex;                      ///< the ticking effect
    AuraHandle aura;                                ///< the aura's holder
    uint32& amount;                                 ///< the tick's damage or heal, which a body may change
    bool dummy;                                     ///< true for the tick of a dummy aura or of a periodic trigger,
                                                    ///< which deal nothing

    private:
        Aura* m_aura;                               ///< the ticking aura effect, the trigger of CastTriggeredByAura;
                                                    ///< NULL for a context built with none
};

/// CheckProc's context. Value: bool.
struct CheckProcContext
{
    CheckProcContext(Unit const& ownerUnit, Unit const* victimUnit, SpellEntry const& spellEntry,
                     AuraHandle const& holder, SpellEntry const* triggeringSpell, uint32 flags, uint32 extraFlags,
                     uint32 eventDamage, uint32 eventAbsorbed = 0)
        : owner(ownerUnit), victim(victimUnit), spell(spellEntry), aura(holder), procSpell(triggeringSpell),
          procFlag(flags), procEx(extraFlags), damage(eventDamage), absorbed(eventAbsorbed)
    {
        owner.AssertSpellSeamOwner();
    }

    Unit const& owner;                              ///< the unit that holds the aura
    Unit const* victim;                             ///< the other unit of the event; NULL when there is none
    SpellEntry const& spell;                        ///< the aura's spell
    AuraHandle aura;                                ///< the aura's holder
    SpellEntry const* procSpell;                    ///< the spell of the event; NULL for a melee event
    uint32 procFlag;                                ///< the event's PROC_FLAG_* mask
    uint32 procEx;                                  ///< the event's PROC_EX_* mask
    uint32 damage;                                  ///< the event's damage or heal
    uint32 absorbed;                                ///< the part of the event's hit the victim's absorbs took, for the
                                                    ///< owner on either side of it; 0 for an event with no hit
};

/// OnProc's context. Value: SpellAuraProcResult. After the effects of a proc that succeeded, the engine drops one of
/// the holder's charges itself, so a body's `aura.DropCharge` drops another.
struct OnProcContext
{
    OnProcContext(Unit& ownerUnit, Unit* victimUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                  AuraHandle const& holder, SpellEntry const* triggeringSpell, uint32 flags, uint32 extraFlags,
                  uint32 eventDamage, int32 auraAmount, ObjectGuid const& itemGuid, uint32 procCooldown,
                  Aura* triggeringAura, SpellCooldownMgr& ownerCooldowns,
                  CooldownModifiedSink const* ownerCutSink = NULL, uint32 eventAbsorbed = 0)
        : caster(ownerUnit), victim(victimUnit), spell(spellEntry), effIndex(effectIndex), aura(holder),
          procSpell(triggeringSpell), procFlag(flags), procEx(extraFlags), damage(eventDamage),
          absorbed(eventAbsorbed), triggerAmount(auraAmount), cooldown(procCooldown), m_castItemGuid(itemGuid),
          m_triggeredByAura(triggeringAura), m_cooldowns(ownerCooldowns), m_cutSink(ownerCutSink)
    {
        caster.AssertSpellSeamOwner();
    }

    /// The item the aura was cast from, looked up in the caster's items when asked; NULL when none.
    Item* CastItem() const;
    /// The caster casts `spellId` at `to`, triggered by this aura effect, from the aura's item, as
    /// `Unit::HandleDummyAuraProc` ends: false, and nothing cast, when `to` is another unit that is dead or when a
    /// player caster with a proc cooldown has `spellId` on cooldown; a player caster then gets that cooldown.
    /// `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    bool CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered by this aura effect, as `from->CastSpell(to, spellId, true, NULL,
    /// aura)` casts: with no item, no cooldown bookkeeping and no check of `to` (the caller's own). `basePoints`,
    /// when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value. The row of a proc that a
    /// unit other than the aura's holder casts for (the Focus Magic's mage, a Vampiric Touch's priest) uses it.
    void CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// Whether the cooldown store of the unit that holds the aura holds `spellId` on cooldown now: a player's spell
    /// and category cooldowns; a unit that is not a player keeps none there.
    bool OnCooldown(uint32 spellId) const;
    /// Takes `ms` milliseconds off the cooldown of `spellId` that runs in the store of the unit that holds the aura,
    /// and tells its client the exact cut (SpellCooldownMgr::ShortenCooldown: the store rounds the cut up to whole
    /// seconds, so it never refuses a cast the client allows; a cooldown left with less than a second ends). Nothing
    /// when the store holds no running cooldown of the spell, nor for one held while the spell's own aura stands
    /// (the store's infinity mark), which starts whole when the aura goes, nor for a unit with no cut sink: one that
    /// is not a player, whose store holds none. Answers whether it cut.
    bool ShortenCooldown(uint32 spellId, uint32 ms);
    /// The aura's holder moves to `to`: `to` takes a holder of the aura's spell for `auraCaster`, with this holder's
    /// auras at their base points, its script words and `charges` charges, marked ready to proc as every adder marks the holder it
    /// puts on (a spell's hit marks its own after its procs; the proc loop passes over a holder that is not marked);
    /// this holder, a single-target aura, is taken off its unit when the new one lands, while the aura this proc is
    /// for is held in use so that it stays valid for the rest of the row. False, and nothing moved, when the unit
    /// holds no such holder, when the aura's spell is not a single-target one (the old holder would stay), or when
    /// `to` refuses the new one. Its body sits in UnitAuraProcHandler.cpp.
    bool MoveAuraTo(Unit& to, Unit& auraCaster, uint32 charges);
    /// The unit the unit that holds the aura has its single-target aura `spellId` on: the entry of its tracked
    /// single-target list (Unit::GetTrackedAuraTargets) whose spell is `spellId`, its guid resolved on the map the
    /// holder's unit is on; NULL when the list holds no such spell, when that unit is not found there (another map, or
    /// no map) and when it is not alive. Its body sits in UnitAuraProcHandler.cpp.
    Unit* TrackedSingleTarget(uint32 spellId) const;
    /// A unit at random of the group of the unit that holds the aura, or of its owner's when it is a pet: of the
    /// members and their pets, one that may take a jumping aura from it (GroupUnitMayTake) within `radius` yards of it;
    /// NULL when there is none, when there is no group, and when the unit is neither a player nor a pet. Its body sits
    /// in UnitAuraProcHandler.cpp.
    Unit* RandomGroupUnitNear(float radius) const;
    /// Whether a unit may take a jumping aura from its holder: it is not the holder (`self`), it is alive, within
    /// reach of the holder (`inReach`), not invisible, and not hostile to the holder.
    static bool GroupUnitMayTake(bool self, bool alive, bool inReach, bool invisible, bool hostile);

    Unit& caster;                                   ///< the unit that holds the aura
    Unit* victim;                                   ///< the other unit of the event; NULL when there is none
    SpellEntry const& spell;                        ///< the aura's spell
    SpellEffectIndex effIndex;                      ///< the aura's effect that procs
    AuraHandle aura;                                ///< the aura's holder
    SpellEntry const* procSpell;                    ///< the spell of the event; NULL for a melee event
    uint32 procFlag;                                ///< the event's PROC_FLAG_* mask
    uint32 procEx;                                  ///< the event's PROC_EX_* mask
    uint32 damage;                                  ///< the event's damage or heal
    uint32 absorbed;                                ///< the part of the event's hit the victim's absorbs took, for the
                                                    ///< owner on either side of it; 0 for an event with no hit
    int32 triggerAmount;                            ///< the amount of the aura at `effIndex`
    uint32 cooldown;                                ///< the proc's cooldown in seconds; 0 when it has none

    private:
        ObjectGuid m_castItemGuid;                  ///< the guid of the item the aura was cast from
        Aura* m_triggeredByAura;                    ///< the aura at `effIndex`, the trigger of CastTriggered
        SpellCooldownMgr& m_cooldowns;              ///< the caster's spell cooldowns
        CooldownModifiedSink const* m_cutSink;      ///< where the caster's cut cooldowns go: his client's
                                                    ///< callback; NULL for a unit that is not a player
};

/// DamageDone's context. Value: void.
struct DamageDoneContext
{
    /// `castWord`, when given, is the word the cast's hits share (Spell::m_scriptWord): a heal's call passes it, a
    /// damage dispatch passes none.
    DamageDoneContext(Unit& casterUnit, Unit& victimUnit, SpellEntry const& spellEntry, DamageEffectType type,
                      float& doneMultiplier, int32* castWord = NULL)
        : caster(casterUnit), victim(victimUnit), spell(spellEntry), damageType(type), doneTotalMod(doneMultiplier),
          m_castWord(castWord)
    {
        caster.AssertSpellSeamOwner();
    }

    /// The word the cast's hits share, 0 until a body sets it and 0 with no cast (a call that passes none).
    int32 CastWord() const;
    /// Sets the word the cast's hits share; nothing with no cast.
    void SetCastWord(int32 value);

    Unit& caster;                                   ///< the unit that deals the damage
    Unit& victim;                                   ///< the unit it is dealt to
    SpellEntry const& spell;                        ///< the spell
    DamageEffectType damageType;                    ///< SPELL_DIRECT_DAMAGE for a hit, DOT for a periodic effect's
                                                    ///< amount, a DoT's or a HoT's apply alike; HEAL for a direct heal
                                                    ///< of SpellHealingBonusDone, though two callers there pass
                                                    ///< SPELL_DIRECT_DAMAGE (Earth Shield's amount, a Lifebloom apply)
    float& doneTotalMod;                            ///< the done multiplier, which a body may change

    private:
        int32* m_castWord;                          ///< the cast's shared word; NULL when the call has no cast
};

/// CritChance's context, for a magic or a melee-class spell with a victim. Value: void.
struct CritChanceContext
{
    CritChanceContext(Unit& casterUnit, Unit& victimUnit, SpellEntry const& spellEntry, DamageEffectType type,
                      float& chance)
        : caster(casterUnit), victim(victimUnit), spell(spellEntry), damageType(type), critChance(chance)
    {
        caster.AssertSpellSeamOwner();
    }

    Unit& caster;                                   ///< the unit that casts
    Unit& victim;                                   ///< the spell's victim
    SpellEntry const& spell;                        ///< the spell
    DamageEffectType damageType;                    ///< SPELL_DIRECT_DAMAGE for a hit, DOT for a periodic tick, HEAL
                                                    ///< for a heal
    float& critChance;                              ///< the crit chance in percent, which a body may change
};

/// DummyAura's context. Value: void. At the un-apply of a removal the holder no longer holds this effect's aura, so
/// `aura.Amount` is 0 for this effect and for the effects removed before it; `amount` is this effect's own at every
/// apply and un-apply.
struct DummyAuraContext
{
    DummyAuraContext(Unit& targetUnit, Unit* casterUnit, SpellEntry const& spellEntry, SpellEffectIndex effectIndex,
                     AuraHandle const& holder, bool applying, AuraRemoveMode removeMode, int32& auraAmount,
                     Aura* thisAura)
        : target(targetUnit), caster(casterUnit), spell(spellEntry), effIndex(effectIndex), aura(holder),
          apply(applying), mode(removeMode), amount(auraAmount), m_aura(thisAura)
    {
        target.AssertSpellSeamOwner();
    }

    /// `from` casts `spellId` at `to`, triggered by this aura effect, as `from->CastSpell(to, spellId, true, NULL,
    /// aura)` casts: with no item, and the original caster and the triggering spell taken from the aura.
    /// `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggeredByAura(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// `from` casts `spellId` at `to`, triggered, with no triggering spell or aura, as `from->CastSpell(to, spellId,
    /// true)` casts. `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggered(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// Removes every aura of `spellId` from `from`.
    void RemoveAura(Unit& from, uint32 spellId);

    Unit& target;                                   ///< the unit the aura is on
    Unit* caster;                                   ///< the aura's caster; NULL when it cannot be found
    SpellEntry const& spell;                        ///< the aura's spell
    SpellEffectIndex effIndex;                      ///< the dummy effect
    AuraHandle aura;                                ///< the aura's holder
    bool apply;                                     ///< true at the apply, false at the un-apply
    AuraRemoveMode mode;                            ///< why the aura is un-applied; AURA_REMOVE_BY_DEFAULT at the apply
                                                    ///< and at a stack change
    int32& amount;                                  ///< the effect's amount, which a body may change at the apply

    private:
        Aura* m_aura;                               ///< this aura effect, the trigger of CastTriggeredByAura
};

/// AfterCast's context: the cast that just finished, what it hit, where it was aimed and the item it was cast from.
/// Value: void.
struct AfterCastContext
{
    /// `cast` is the cast that finished (Spell::finish passes this one); a context built outside a cast has none, and
    /// CastTriggeredAtOwnTargets casts nothing.
    AfterCastContext(Unit& casterUnit, SpellEntry const& spellEntry, uint32 enemies, Unit* explicitTarget,
                     bool destinationSet, float x, float y, float z, uint32 itemEntry, Spell* cast = NULL,
                     bool triggeredCast = false)
        : caster(casterUnit), spell(spellEntry), enemiesHit(enemies), target(explicitTarget),
          hasDestination(destinationSet), destX(x), destY(y), destZ(z), castItemEntry(itemEntry),
          triggered(triggeredCast), m_cast(cast)
    {
        caster.AssertSpellSeamOwner();
    }

    /// The caster casts `spellId` at the point, triggered, with this cast's spell as the trigger and no triggering
    /// aura.
    void CastTriggeredAt(float x, float y, float z, uint32 spellId);
    /// The caster casts `spellId` at `to`, triggered, with this cast's spell as the trigger and no triggering aura.
    /// `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);
    /// Starts a cooldown of `ms` on the cast's spell in the caster's store and tells his client (the cooldown packet
    /// Player::ProhibitSpellSchool sends, the spell and `ms`), replacing a cooldown the spell holds. The store keeps
    /// whole seconds, as a cast's own cooldown does: it ends `ms` / 1000 seconds on, so a time under a second is told
    /// to the client and kept by no store. Nothing for a caster that is not a player (a creature, a pet, a unit
    /// another player has charmed) and nothing for an `ms` of 0. Its body sits in SpellScriptHooks.cpp.
    void StartCooldown(uint32 ms);
    /// Takes `ms` milliseconds off the caster's running cooldown of `spellId` and tells his client the cut, as
    /// OnProcContext::ShortenCooldown does for the holder of an aura: the store rounds the cut up to whole seconds, so
    /// it never refuses a cast the client allows, and a cooldown left with less than a second ends. The client is told
    /// the cut itself (WorldObjectNotices::SpellCooldownCut, the store's report). False, and nothing changed, for a
    /// caster that is not a player (a
    /// creature, a pet, a unit another player has charmed), for an `ms` of 0, and when the store holds no running
    /// cooldown of the spell (nor one held while the spell's own aura stands, the store's infinity mark). Its body sits
    /// in SpellScriptHooks.cpp.
    bool ShortenCooldown(uint32 spellId, uint32 ms);
    /// The caster casts `spellId`, triggered, at this cast's own targets and for its original caster, as
    /// Spell::CastTriggerSpells cast what the cast queued: a new spell started with the cast's targets, no trigger
    /// spell and no triggering aura, so that Prayer of Mending's jump is cast by the holder for the priest. A spell the
    /// store lacks is refused with an error line, as Spell::AddTriggeredSpell refused it. Nothing when the context was
    /// built without the cast. Its body sits in SpellScriptHooks.cpp.
    void CastTriggeredAtOwnTargets(uint32 spellId);
    /// The mana (or other power) the finished cast cost its caster, as the cast took it: the spell's cost with its
    /// caster's modifiers, and 0 for a triggered cast and for a context built outside a cast. Its body sits in
    /// SpellScriptHooks.cpp.
    uint32 PowerCost() const;
    /// The stacks the finished cast's dispel effects removed from their targets, summed over every effect and target
    /// (a dispel that failed its roll removes none); 0 for a cast that dispelled nothing and for a context built
    /// outside a cast. Its body sits in SpellScriptHooks.cpp.
    uint32 Dispelled() const;
    /// The Holy Power the finished cast spent, as Spell::GetUsedHolyPower holds it: the power the cost took, 3 under
    /// Divine Purpose, and 0 for a spell that spends none and for a context built outside a cast. Its body sits in
    /// SpellScriptHooks.cpp.
    uint32 UsedHolyPower() const;

    Unit& caster;                                   ///< the caster
    SpellEntry const& spell;                        ///< the spell cast
    uint32 enemiesHit;                              ///< the cast's unit targets it hit (miss condition none), other
                                                    ///< than the caster, that the caster is not friendly to
    Unit* target;                                   ///< the cast's explicit unit target; NULL when it had none or
                                                    ///< the unit can no longer be found
    bool hasDestination;                            ///< whether the cast carried a destination
    float destX, destY, destZ;                      ///< the destination when hasDestination; the explicit target's
                                                    ///< position otherwise; else the caster's
    uint32 castItemEntry;                           ///< the entry of the item the cast started from, kept when a
                                                    ///< spent last charge destroyed it; 0 for a cast from no item
    bool triggered;                                 ///< whether the cast was a triggered one (Spell::m_IsTriggeredSpell:
                                                    ///< a spell another spell or an aura cast); false outside a cast

private:
    Spell* m_cast;                                  ///< the cast that finished; NULL outside a cast
};

/// Launch's context: the cast that goes off. Value: void.
struct LaunchContext
{
    LaunchContext(Unit& casterUnit, SpellEntry const& spellEntry, uint32 castTimeMs)
        : caster(casterUnit), spell(spellEntry), castTime(castTimeMs)
    {
        caster.AssertSpellSeamOwner();
    }

    /// Removes from the caster every holder with an aura of `type` whose amount is below 0: the slows of that type, not
    /// its hastes. Its body sits in SpellScriptHooks.cpp.
    void RemoveSlowsOf(AuraType type);
    /// The caster casts `spellId` at `to`, triggered, with no trigger spell and no triggering aura (as
    /// CastStartContext::CastTriggered casts): the cast goes off before the cast-end proc that drops a charge of a
    /// modifier this cast uses, so a holder the row puts on the caster is held by the cast's own hits. `basePoints`, when
    /// given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value. Its body sits in SpellScriptHooks.cpp.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    Unit& caster;                                   ///< the caster
    SpellEntry const& spell;                        ///< the spell cast
    uint32 castTime;                                ///< the cast time in ms the cast's timer started at, with the
                                                    ///< caster's modifiers; 0 for a cast that went off as it started
};

/// CastStart's context: a cast its caster has just begun, after its cast time and its global cooldown are set. Value:
/// void.
struct CastStartContext
{
    CastStartContext(Unit& casterUnit, SpellEntry const& spellEntry, Unit* explicitTarget, int32 castTime)
        : caster(casterUnit), spell(spellEntry), target(explicitTarget), castTimeMs(castTime)
    {
        caster.AssertSpellSeamOwner();
    }

    /// The caster casts `spellId` at `to`, triggered, with no trigger spell and no triggering aura, so it does not
    /// travel at this cast's spell's speed: a spell that has no speed of its own lands at once. `basePoints`, when
    /// given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    Unit& caster;                                   ///< the caster
    SpellEntry const& spell;                        ///< the spell cast
    Unit* target;                                   ///< the cast's explicit unit target; NULL when it has none
    int32 castTimeMs;                               ///< the cast time in ms the caster was told, with his modifiers
                                                    ///< and haste; 0 for an instant cast
};

/// PetDeath's context: a summoned pet that has just died, before it is unsummoned. Value: void. Built, it checks that
/// this thread owns the pet, whose death transition the hook runs in, and the owner, whom a body's casts are made from
/// (`Unit::AssertSpellSeamOwner`).
struct PetDeathContext
{
    PetDeathContext(Unit& deadPet, Unit* petOwner, SpellEntry const& summonSpellEntry)
        : pet(deadPet), owner(petOwner), summonSpell(summonSpellEntry)
    {
        pet.AssertSpellSeamOwner();
        if (owner)
        {
            owner->AssertSpellSeamOwner();
        }
    }

    /// The owner casts `spellId` at `to`, triggered, with no trigger spell and no triggering aura: the dead pet casts
    /// nothing, so the cast is the owner's. Nothing for a pet with no owner found. `basePoints`, when given, holds
    /// MAX_EFFECT_INDEX values; a zero keeps that effect's own value. Its body sits in SpellScriptHooks.cpp.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    Unit& pet;                                      ///< the pet that died
    Unit* owner;                                    ///< its owner; NULL when none is found
    SpellEntry const& summonSpell;                  ///< the spell that summoned it (its UNIT_CREATED_BY_SPELL)
};

/// PreHit's context: a unit the cast hits, after the cast's precast spells and before the unit's aura holder and
/// effects. Value: void. `hitEffects`, when given, is the hit's effect mask on this unit (Spell::DoSpellHitOnUnit's),
/// which SkipEffect narrows; a context built without it (a unit test's) skips nothing.
struct PreHitContext
{
    PreHitContext(Unit& casterUnit, Unit& hitUnit, SpellEntry const& spellEntry, Item* item, uint32* hitEffects = NULL,
                  uint32 triggerSpellId = 0)
        : caster(casterUnit), target(hitUnit), spell(spellEntry), castItem(item), triggeredBySpell(triggerSpellId),
          m_hitEffects(hitEffects)
    {
        caster.AssertSpellSeamOwner();
    }

    /// The caster casts `spellId` at `to`, triggered, from the cast's item, with no triggering aura and no trigger spell:
    /// as the cast's precast spells are cast. Its body sits in SpellScriptHooks.cpp.
    void CastTriggered(Unit& to, uint32 spellId);
    /// Takes the effect `effIndex` off this unit's hit: the engine handles the cast's other effects on it as before, and
    /// on the other units the cast hits as their own hits say. An effect that shares its target list with another (the
    /// engine fills such a list once, Spell::FillTargetMap) is skipped here, per unit, where a target row cannot reach
    /// it. Nothing for a context built without the hit's effect mask. Its body sits in SpellScriptHooks.cpp.
    void SkipEffect(SpellEffectIndex effIndex);
    /// The school mask of the hit unit's current non-melee casts an interrupt effect of this cast would stop (the test
    /// of Spell::EffectInterruptCast, Spell::StopsOnInterrupt): 0 when it casts nothing an interrupt stops, and 0 when the
    /// hit's effect mask holds no SPELL_EFFECT_INTERRUPT_CAST (an immunity took it off the unit, or a context built without
    /// the mask). Read before the hit's effects, while the cast still stands. Its body sits in SpellScriptHooks.cpp.
    uint32 InterruptibleSchools() const;

    Unit& caster;                                   ///< the caster
    Unit& target;                                   ///< the unit hit
    SpellEntry const& spell;                        ///< the spell cast
    Item* castItem;                                 ///< the item the spell is cast from; NULL when none
    uint32 triggeredBySpell;                        ///< the id of the spell that triggered the hit's cast; 0 for none

private:
    uint32* m_hitEffects;                           ///< the hit's effect mask on this unit; NULL outside a hit
};

/// Absorb's context: a school-absorb aura of the unit hit that the blow reaches, before the shield is spent. Value:
/// void. The outputs are the engine's locals: the blow's remaining damage, the shield's absorb and the reflect the
/// engine casts back once its loop is over. The engine builds it with the shield's aura as `thisAura`; a context
/// without one is for unit tests: its Reflect records no trigger, and the engine's cast-back needs one.
struct AbsorbContext
{
    AbsorbContext(Unit& hitUnit, Unit& attackerUnit, SpellEntry const& shieldSpell, SpellEffectIndex effectIndex,
                  AuraHandle const& holder, int32& remainingDamage, int32& absorbAmount, bool reflectAllowed,
                  uint32& reflectSpellId, int32& reflectAmount, Aura*& reflectAura, Aura* thisAura = NULL)
        : target(hitUnit), attacker(attackerUnit), spell(shieldSpell), effIndex(effectIndex), aura(holder),
          remaining(remainingDamage), absorb(absorbAmount), canReflect(reflectAllowed),
          m_reflectSpell(reflectSpellId), m_reflectDamage(reflectAmount), m_reflectAura(reflectAura), m_aura(thisAura)
    {
        target.AssertSpellSeamOwner();
    }

    /// Whether a reflect is already recorded: the engine's reflect aura is set (when the context was built with the
    /// shield's aura), else its reflect spell is.
    bool ReflectTaken() const
    {
        return m_aura ? m_reflectAura != NULL : m_reflectSpell != 0;
    }

    /// Records the engine's reflect: the spell `spellId` cast back at the attacker for `damage`. Nothing when the blow
    /// cannot be reflected or a reflect is recorded. When the context was built with the shield's aura it becomes the
    /// reflect's trigger, and it and its holder are locked in use until the engine's cast is over (the engine unlocks
    /// them). Its body sits in SpellScriptHooks.cpp.
    void Reflect(uint32 spellId, int32 damage);

    Unit& target;                                   ///< the unit hit
    Unit& attacker;                                 ///< the attacker
    SpellEntry const& spell;                        ///< the shield's spell
    SpellEffectIndex effIndex;                      ///< the shield's effect
    AuraHandle aura;                                ///< the shield's holder
    int32& remaining;                               ///< the blow's remaining damage, which a body may lower
    int32& absorb;                                  ///< what the shield can absorb, which a body may lower
    bool const canReflect;                          ///< whether the blow may be reflected (set by the engine only)

    private:
        uint32& m_reflectSpell;                     ///< the engine's reflect spell
        int32& m_reflectDamage;                     ///< the engine's reflect damage
        Aura*& m_reflectAura;                       ///< the engine's reflect trigger aura
        Aura* m_aura;                               ///< the shield's aura; NULL for a context built by a unit test
};

/// DamageTaken's context: a hit on the victim that left damage or an absorbed part, after armor and block, for one
/// holder of the spell the row is keyed by. Value: void. `damage` is what the hit leaves for the victim's health and
/// `absorbed` the part his absorbs took; both are the hit's, and a body changes neither.
struct DamageTakenContext
{
    DamageTakenContext(Unit& hitUnit, Unit& attackerUnit, SpellEntry const& heldSpell, AuraHandle const& holder,
                       uint32 damageTaken, uint32 absorbedPart)
        : victim(hitUnit), attacker(attackerUnit), spell(heldSpell), aura(holder), damage(damageTaken),
          absorbed(absorbedPart)
    {
        victim.AssertSpellSeamOwner();
    }

    /// `from` casts `spellId` at `to`, triggered, with no trigger spell and no triggering aura: as the victim's own
    /// cast when `from` is the victim (Vengeance's tank casts its buff at himself, also when the hit was his Vigilance
    /// target's). `basePoints`, when given, holds MAX_EFFECT_INDEX values; a zero keeps that effect's own value. Its
    /// body sits in SpellScriptHooks.cpp.
    void CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    Unit& victim;                                   ///< the unit hit, which holds the aura
    Unit& attacker;                                 ///< the unit that hit him: the victim himself for an environmental
                                                    ///< hit and for damage he does himself
    SpellEntry const& spell;                        ///< the spell of the aura the row is keyed by
    AuraHandle aura;                                ///< the victim's holder of that spell
    uint32 damage;                                  ///< what the hit leaves for the victim's health
    uint32 absorbed;                                ///< what the victim's absorbs took of it
};

/// `Spell::CheckCast`, after the checks of the spell's aura effects. Return(result) refuses the cast unless the result
/// is SPELL_CAST_OK.
struct CheckCastHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_CHECK_CAST;
    typedef SpellCastResult Value;
    typedef CheckCastContext Context;
};

/// `Spell::SetTargetMap`, after the target mode filled the unit list. Return() skips the caster's removal and the cut
/// to the maximum target count.
struct SelectTargetsHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_SELECT_TARGETS;
    typedef void Value;
    typedef SelectTargetsContext Context;
};

/// `Spell::HandleEffects`, after the effect's value is calculated. The outcome is not read.
struct EffectValueHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_EFFECT_VALUE;
    typedef void Value;
    typedef EffectValueContext Context;
};

/// `Spell::EffectDummy` and `Spell::EffectScriptEffect`, before their family switches. Return() ends the effect.
struct DummyEffectHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_DUMMY_EFFECT;
    typedef void Value;
    typedef DummyEffectContext Context;
};

/// `Spell::DoAllEffectOnTarget`, after the heal or the damage is dealt. The outcome is not read.
struct AfterHitHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AFTER_HIT;
    typedef void Value;
    typedef AfterHitContext Context;
};

/// The `Aura` constructor, after the amount is calculated. The outcome is not read. A school absorb's amount a body
/// leaves is the whole absorb.
struct AuraAmountHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AURA_AMOUNT;
    typedef void Value;
    typedef AuraAmountContext Context;
};

/// `Unit::AddSpellAuraHolder`, before the stacking checks (`real` false, the outcome not read) and at the holder's
/// boosts (`real` true, Return() skips the boosts).
struct AuraApplyHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AURA_APPLY;
    typedef void Value;
    typedef AuraApplyContext Context;
};

/// `Unit::RemoveSpellAuraHolder`, at the holder's boosts. Return() skips the boosts.
struct AuraRemoveHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AURA_REMOVE;
    typedef void Value;
    typedef AuraRemoveContext Context;
};

/// `Aura::PeriodicTick`, before the target's steps (its taken bonus, the crit, its absorb),
/// `Aura::PeriodicDummyTick`, and `Aura::TriggerSpell`, before the trigger spell is looked up. Return() ends the tick.
struct PeriodicTickHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_PERIODIC_TICK;
    typedef void Value;
    typedef PeriodicTickContext Context;
};

/// `Unit::ProcDamageAndSpellFor`, after the event accepted a holder. Return(false) drops the holder from the proc;
/// Return(true) keeps it and lets the effects of a holder with no proc row skip their class-mask and hit-kind checks.
struct CheckProcHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_CHECK_PROC;
    typedef bool Value;
    typedef CheckProcContext Context;
};

/// `Unit::ProcDamageAndSpellFor`, before the aura type's proc handler. Return(result) replaces the handler.
struct OnProcHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_ON_PROC;
    typedef SpellAuraProcResult Value;
    typedef OnProcContext Context;
};

/// `Unit::SpellDamageBonusDone`, before its family switch, for the spell and for each dummy aura of the caster; the
/// melee dispatch of `Unit::MeleeDamageBonusDone`; and the heal dispatch of `Unit::SpellHealingBonusDone` (HEAL for a
/// direct heal; DOT for a HoT's apply, which a DoT's amount shares; two callers pass SPELL_DIRECT_DAMAGE). The outcome is
/// not read.
struct DamageDoneHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_DAMAGE_DONE;
    typedef void Value;
    typedef DamageDoneContext Context;
};

/// `Unit::IsSpellCrit`, for a magic or a melee-class spell with a victim, before its family switch. The outcome is not
/// read.
struct CritChanceHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_CRIT_CHANCE;
    typedef void Value;
    typedef CritChanceContext Context;
};

/// `Aura::HandleAuraDummy`, for a real apply or un-apply, before its family switches. Return() ends the handler.
struct DummyAuraHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_DUMMY_AURA;
    typedef void Value;
    typedef DummyAuraContext Context;
};

/// `Spell::finish`, once per cast that finished successfully, before the add-target-trigger auras. The outcome is not
/// read: Return() is the same as Continue().
struct AfterCastHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_AFTER_CAST;
    typedef void Value;
    typedef AfterCastContext Context;
};

/// `Spell::cast`, once per cast that goes off, before the caster's cast-end proc. The outcome is not read: Return() is
/// the same as Continue().
struct LaunchHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_LAUNCH;
    typedef void Value;
    typedef LaunchContext Context;
};

/// `Spell::Prepare`, once per cast the caster begins himself, after its cast time and global cooldown are set, before
/// an instant cast goes off. The outcome is not read: Return() is the same as Continue().
struct CastStartHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_CAST_START;
    typedef void Value;
    typedef CastStartContext Context;
};

/// `Pet::SetDeathState`, once when a summoned pet (SUMMON_PET) dies, keyed by the spell that summoned it
/// (UNIT_CREATED_BY_SPELL), before it is unsummoned. The outcome is not read: Return() is the same as Continue().
struct PetDeathHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_PET_DEATH;
    typedef void Value;
    typedef PetDeathContext Context;
};

/// `Spell::DoSpellHitOnUnit`, once per unit hit, after the precast spells and before the unit's aura holder and effects.
/// The outcome is not read: Return() is the same as Continue().
struct PreHitHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_PRE_HIT;
    typedef void Value;
    typedef PreHitContext Context;
};

/// `Unit::CalculateDamageAbsorbAndResist`, for each school-absorb aura of the unit hit that the blow reaches, keyed by
/// the shield's spell, before the shield is spent. Return(): the generic step does not spend this shield (the body
/// took its part of the blow itself: the old `continue`); Continue(): the shield is spent as any (the old `break`).
struct AbsorbHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_ABSORB;
    typedef void Value;
    typedef AbsorbContext Context;
};

/// `Unit::DealDamageMods`, at its end, for a hit that left damage or an absorbed part: once for each holder of a spell
/// with a row that the victim holds. The outcome is not read: Return() is the same as Continue().
struct DamageTakenHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_DAMAGE_TAKEN;
    typedef void Value;
    typedef DamageTakenContext Context;
};

namespace Spells
{
    /// The spell ids that hold a DamageTaken row in `registry`, ascending. Its body sits in SpellScriptHooks.cpp.
    std::vector<uint32> DamageTakenSpells(SpellHandlerRegistry const& registry);

    /// The DamageTaken rows of `registry` for a hit on `victim` by `attacker` that left `damage` and an absorbed
    /// part `absorbed`: for each of `spellIds` (the ids DamageTakenSpells gave) the victim's holders of it that are
    /// ready and not deleted, one dispatch each. The holders are collected first and each held in use through the
    /// dispatches, so a row that removes a holder, its own or another's, leaves the rest to run on live holders (a
    /// deleted one is skipped). Its body sits in SpellScriptHooks.cpp.
    void DispatchDamageTaken(SpellHandlerRegistry const& registry, std::vector<uint32> const& spellIds, Unit& victim,
                             Unit& attacker, uint32 damage, uint32 absorbed);

    /// The game's DamageTaken rows for a hit on `victim` by `attacker` (the dispatch above over the game's
    /// registry): the spell ids that hold a row are read once, from the game's table, at the first hit that reaches
    /// here (the table is built at world start, before any hit). Unit::DealDamageMods calls it at its end. Its body
    /// sits in SpellScriptHooks.cpp.
    void DispatchDamageTaken(Unit& victim, Unit& attacker, uint32 damage, uint32 absorbed);
}

/// Registers `f` for `spellId` on `Hook`; false, and nothing changes, when the key is taken or `f` is NULL. A legacy
/// site of SpellHandlerRegistry.h does not compile here: its rows are lines of its table.
template <class Hook>
bool RegisterScript(SpellHandlerRegistry& r, uint32 spellId, typename SpellHandler<Hook>::Function f)
{
    static_assert(Hook::Key >= SPELL_SCRIPT_HOOK_CHECK_CAST,
                  "RegisterScript takes a script hook; a legacy site's rows are lines of its table");
    return r.Register<Hook>(spellId, f);
}

/// Registers `f` under every id of `ids` on `Hook`; returns N, so the boot assert sees a key taken twice. A legacy
/// site of SpellHandlerRegistry.h does not compile here: its rows are lines of its table.
template <class Hook, size_t N>
uint32 RegisterRanks(SpellHandlerRegistry& r, uint32 const (&ids)[N], typename SpellHandler<Hook>::Function f)
{
    static_assert(Hook::Key >= SPELL_SCRIPT_HOOK_CHECK_CAST,
                  "RegisterRanks takes a script hook; a legacy site's rows are lines of its table");
    for (size_t i = 0; i < N; ++i)
    {
        RegisterScript<Hook>(r, ids[i], f);
    }
    return uint32(N);
}

#endif
