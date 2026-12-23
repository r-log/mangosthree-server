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

#include "spells/classes/warlock/affliction/SoulSwap.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <cstdint>

namespace
{
    /// Soul Swap, the button; and Soul Swap: Exhale, the spell its buff puts in the button's place.
    uint32 const SOUL_SWAP[] = { 86121 };
    uint32 const EXHALE[] = { 86213 };

    /// Soul Swap's buff (20 s, the action-bar override of the button to 86213), the two seconds in which the swappable
    /// spells cost no mana (92794), the soul that flies from the target to the warlock (92795) and Glyph of Soul Swap.
    uint32 const SWAP_BUFF = 86211;
    uint32 const FREE_WINDOW = 92794;
    uint32 const SOUL = 92795;
    uint32 const GLYPH_OF_SOUL_SWAP = 56226;

    /// Where the buff's holder keeps what the inhale noted: the swappable spells as bits in the script word of its
    /// first effect, the guid of the unit they came from in the words of the other two (a script word is zero when the
    /// holder is made and never saved or sent). The glyph's first effect holds its cooldown in seconds (30).
    SpellEffectIndex const NOTE_WORD = EFFECT_INDEX_0;
    SpellEffectIndex const SOURCE_LOW_WORD = EFFECT_INDEX_1;
    SpellEffectIndex const SOURCE_HIGH_WORD = EFFECT_INDEX_2;
    SpellEffectIndex const GLYPH_COOLDOWN_EFFECT = EFFECT_INDEX_0;

    /// 86121: a Soul Swap begins. The caster casts the buff (86211) at himself, triggered: his Soul Swap button becomes
    /// Exhale for 20 s. The cast is the client's (a triggered Soul Swap begins no cast and reaches no row), and the
    /// buff's holder is a new one every time, its words 0: an earlier buff of his is replaced by it.
    SpellHandlerOutcome<void> InhaleBegins(CastStartContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, SWAP_BUFF);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86121: a Soul Swap's damage is dealt. When the caster holds the buff (the cast start gave it to him), the buff's
    /// words note the swappable spells the target holds from him (Warlock::SoulSwapNote) and the target
    /// (Warlock::SoulSwapSource); the target casts the soul (92795) at him, triggered, with him as the original
    /// caster (AfterHitContext::CastTriggeredFrom), when it is alive to cast it; and, unless he holds Glyph of Soul
    /// Swap, each noted spell leaves the target: the holder taken off by a cancel, the warlock taking his own effect
    /// back (the removal rows of Unstable Affliction and of Seed of Corruption read a dispel and the detonation's
    /// damage, so they stay quiet). A hit that misses or is immune reaches no after-hit row, so the buff keeps
    /// nothing noted. Nothing for a heal, nor for a caster who holds no buff.
    SpellHandlerOutcome<void> InhaleHits(AfterHitContext& ctx)
    {
        Unit& warlock = ctx.caster;
        ObjectGuid const own = warlock.GetObjectGuid();
        SpellAuraHolder* const buff = ctx.heal ? NULL : warlock.Auras().GetSpellAuraHolder(SWAP_BUFF, own);
        if (!buff)
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        int32 note = 0;
        for (uint32 spellId : Warlock::SoulSwapSpells())
        {
            if (ctx.target.Auras().GetSpellAuraHolder(spellId, own))
            {
                note = Warlock::SoulSwapNote(note, spellId);
            }
        }
        int32 low = 0;
        int32 high = 0;
        Warlock::SoulSwapSource(ctx.target.GetObjectGuid(), low, high);
        AuraHandle handle(*buff);
        handle.ScriptWord(NOTE_WORD) = note;
        handle.ScriptWord(SOURCE_LOW_WORD) = low;
        handle.ScriptWord(SOURCE_HIGH_WORD) = high;

        if (ctx.target.IsAlive())
        {
            ctx.CastTriggeredFrom(ctx.target, warlock, SOUL);
        }

        if (!warlock.Auras().HasAura(GLYPH_OF_SOUL_SWAP))
        {
            for (uint32 spellId : Warlock::SoulSwapSpells())
            {
                if (Warlock::SoulSwapNoted(note, spellId))
                {
                    if (SpellAuraHolder* const holder = ctx.target.Auras().GetSpellAuraHolder(spellId, own))
                    {
                        ctx.target.Auras().RemoveSpellAuraHolder(holder, AURA_REMOVE_BY_CANCEL);
                    }
                }
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86121: a Soul Swap cast that went through. When the caster holds Glyph of Soul Swap, Soul Swap gets the glyph's
    /// cooldown in his store and at his client (AfterCastContext::StartCooldown). The client's marker (94229, a 30 s
    /// cooldown of Soul Swap's category) is not cast: the spell's own cooldown is what his store and client keep.
    SpellHandlerOutcome<void> InhaleCast(AfterCastContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(GLYPH_OF_SOUL_SWAP))
        {
            SpellEntry const* glyph = sSpellStore.LookupEntry(GLYPH_OF_SOUL_SWAP);
            ctx.StartCooldown(Warlock::SoulSwapGlyphCooldownMs(glyph ? glyph->CalculateSimpleValue(GLYPH_COOLDOWN_EFFECT) : 0));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 86213: an Exhale is checked. When the caster's buff names the Exhale's target as the unit the inhale came from
    /// (Warlock::SoulSwapSameTarget), the cast is refused as SPELL_FAILED_BAD_TARGETS: "You cannot Soul Swap to the same
    /// target". The client's data holds no error of its own for it. Without the buff the engine refuses the cast already
    /// (86213's aura restriction asks for it), and a cast with no unit target is left to the engine.
    SpellHandlerOutcome<SpellCastResult> ExhaleChecks(CheckCastContext& ctx)
    {
        SpellAuraHolder* const buff = ctx.caster.Auras().GetSpellAuraHolder(SWAP_BUFF, ctx.caster.GetObjectGuid());
        if (buff && ctx.target)
        {
            AuraHandle handle(*buff);
            if (Warlock::SoulSwapSameTarget(handle.ScriptWord(SOURCE_LOW_WORD), handle.ScriptWord(SOURCE_HIGH_WORD),
                                            ctx.target->GetObjectGuid()))
            {
                return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_BAD_TARGETS);
            }
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// 86213: an Exhale begins, before the cast uses the buff up. The words of the buff are read and cleared, the caster
    /// casts the free window (92794) at himself, and each swappable spell the buff noted is cast at the Exhale's target
    /// by the caster, triggered: no mana, the spell's whole duration, his stats of the moment, each hit rolled on its
    /// own, no cast time and none of the cast-start rows (a Seed of Corruption Exhaled spends no Soulburn). The engine's
    /// rules for a target take the new holders as they take any cast: one bane, one Seed or Corruption, Unstable
    /// Affliction beside no Immolate, and Bane of Doom on one target at a time (an Exhale with the glyph moves it).
    /// Nothing for a caster whose buff noted nothing or who holds none.
    SpellHandlerOutcome<void> ExhaleBegins(CastStartContext& ctx)
    {
        SpellAuraHolder* const buff = ctx.caster.Auras().GetSpellAuraHolder(SWAP_BUFF, ctx.caster.GetObjectGuid());
        if (!buff || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        AuraHandle handle(*buff);
        int32 const note = handle.ScriptWord(NOTE_WORD);
        handle.ScriptWord(NOTE_WORD) = 0;
        handle.ScriptWord(SOURCE_LOW_WORD) = 0;
        handle.ScriptWord(SOURCE_HIGH_WORD) = 0;

        ctx.CastTriggered(ctx.caster, FREE_WINDOW);
        for (uint32 spellId : Warlock::SoulSwapSpells())
        {
            if (Warlock::SoulSwapNoted(note, spellId))
            {
                ctx.CastTriggered(*ctx.target, spellId);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The place of `spellId` among the swappable spells; their count when it is none of them.
    std::size_t PlaceOf(uint32 spellId)
    {
        std::vector<uint32> const& spells = Warlock::SoulSwapSpells();
        for (std::size_t place = 0; place < spells.size(); ++place)
        {
            if (spells[place] == spellId)
            {
                return place;
            }
        }
        return spells.size();
    }
}

uint32 Warlock::RegisterSoulSwap(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CastStartHook>(registry, SOUL_SWAP, &InhaleBegins) +
           RegisterRanks<AfterHitHook>(registry, SOUL_SWAP, &InhaleHits) +
           RegisterRanks<AfterCastHook>(registry, SOUL_SWAP, &InhaleCast) +
           RegisterRanks<CheckCastHook>(registry, EXHALE, &ExhaleChecks) +
           RegisterRanks<CastStartHook>(registry, EXHALE, &ExhaleBegins);
}

std::vector<uint32> const& Warlock::SoulSwapSpells()
{
    static std::vector<uint32> const spells = { 172, 980, 603, 27243, 30108 };
    return spells;
}

int32 Warlock::SoulSwapNote(int32 note, uint32 spellId)
{
    std::size_t const place = PlaceOf(spellId);
    return place < SoulSwapSpells().size() ? int32(uint32(note) | (uint32(1) << place)) : note;
}

bool Warlock::SoulSwapNoted(int32 note, uint32 spellId)
{
    std::size_t const place = PlaceOf(spellId);
    return place < SoulSwapSpells().size() && ((uint32(note) >> place) & uint32(1)) != 0;
}

void Warlock::SoulSwapSource(ObjectGuid source, int32& low, int32& high)
{
    uint64 const raw = source.GetRawValue();
    low = int32(uint32(raw & uint64(UINT32_MAX)));
    high = int32(uint32(raw >> 32));
}

ObjectGuid Warlock::SoulSwapSourceOf(int32 low, int32 high)
{
    return ObjectGuid((uint64(uint32(high)) << 32) | uint64(uint32(low)));
}

bool Warlock::SoulSwapSameTarget(int32 low, int32 high, ObjectGuid target)
{
    ObjectGuid const source = SoulSwapSourceOf(low, high);
    return !source.IsEmpty() && source == target;
}

uint32 Warlock::SoulSwapGlyphCooldownMs(int32 seconds)
{
    if (seconds <= 0)
    {
        return 0;
    }
    uint64 const ms = uint64(seconds) * 1000u;
    return ms > uint64(UINT32_MAX) ? UINT32_MAX : uint32(ms);
}
