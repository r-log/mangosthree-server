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

#include "spells/classes/warrior/arms/ImprovedHamstring.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 12289, 12668: the ranks of Improved Hamstring.
    uint32 const IMPROVED_HAMSTRING_RANKS[] = { Warrior::IMPROVED_HAMSTRING_RANK_1, Warrior::IMPROVED_HAMSTRING_RANK_2 };

    /// The script word of the talent's holder that holds the pre-hit note.
    SpellEffectIndex const REAPPLIED_WORD = EFFECT_INDEX_0;

    /// The warrior's holder of Improved Hamstring, at whichever rank he holds; NULL when he holds none.
    SpellAuraHolder* TalentHolder(Unit& caster)
    {
        for (uint32 rank : IMPROVED_HAMSTRING_RANKS)
        {
            if (SpellAuraHolder* held = caster.Auras().GetSpellAuraHolder(rank, caster.GetObjectGuid()))
            {
                return held;
            }
        }
        return NULL;
    }

    /// 1715 (Hamstring), before each unit's hit: the warrior who holds Improved Hamstring notes in its holder whether
    /// the unit held his Hamstring before this hit.
    SpellHandlerOutcome<void> HamstringHit(PreHitContext& ctx)
    {
        if (SpellAuraHolder* talent = TalentHolder(ctx.caster))
        {
            AuraHandle handle(*talent);
            handle.ScriptWord(REAPPLIED_WORD) = Warrior::HamstringReappliedWord(
                ctx.target.Auras().GetSpellAuraHolder(Warrior::HAMSTRING, ctx.caster.GetObjectGuid()) != NULL);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 12289, 12668, their first effect: a proc the pre-hit row did not note as a re-application fails; one it did
    /// clears the note, sets the proc cooldown from the rank's points and casts the root at the victim (a cast the
    /// cooldown refuses fails the proc).
    ProcOutcome ImprovedHamstringProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        int32& word = ctx.aura.ScriptWord(REAPPLIED_WORD);
        if (!ctx.victim || word == 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        word = 0;
        ctx.cooldown = Warrior::ImprovedHamstringCooldownMs(ctx.triggerAmount);
        return ctx.CastTriggered(*ctx.victim, Warrior::IMPROVED_HAMSTRING_ROOT) ? ProcOutcome::Return(SPELL_AURA_PROC_OK)
                                                                                : ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warrior::RegisterImprovedHamstring(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<PreHitHook>(registry, HAMSTRING, &HamstringHit) ? 1 : 0;
    rows += RegisterRanks<OnProcHook>(registry, IMPROVED_HAMSTRING_RANKS, &ImprovedHamstringProc);
    return rows;
}

int32 Warrior::HamstringReappliedWord(bool heldBefore)
{
    return heldBefore ? 1 : 0;
}

uint32 Warrior::ImprovedHamstringCooldownMs(int32 seconds)
{
    return seconds > 0 ? uint32(seconds) * 1000 : 0;
}
