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

#include "spells/classes/deathknight/blood/DarkSimulacrum.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "spells/pipeline/Spell.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Whether any effect of the spell brings a pet or puts down a totem.
    bool BringsPetOrTotem(SpellEntry const& spell)
    {
        for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectEntry const* effect = spell.GetSpellEffect(SpellEffectIndex(i));
            if (!effect)
            {
                continue;
            }
            SummonPropertiesEntry const* summon = effect->Effect == SPELL_EFFECT_SUMMON
                ? sSummonPropertiesStore.LookupEntry(effect->EffectMiscValue_1) : nullptr;
            if (!DeathKnight::DarkSimulacrumCopiesEffect(effect->Effect, summon ? summon->Title : 0))
            {
                return true;
            }
        }
        return false;
    }

    /// Whether the holder is casting this spell itself: a triggered spell never takes a cast slot.
    bool IsOwnCast(Unit const& holder, SpellEntry const& spell)
    {
        Spell const* cast = holder.Casting().FindCurrentSpellBySpellId(spell.ID);
        return cast && cast->getState() != SPELL_STATE_FINISHED;
    }

    /// 77606's check: only the end of the holder's own cast of a spell it copies takes the charge.
    SpellHandlerOutcome<bool> WardCheck(CheckProcContext& ctx)
    {
        SpellEntry const* spell = ctx.procSpell;
        bool const copies = spell && IsOwnCast(ctx.owner, *spell) && !BringsPetOrTotem(*spell) &&
            DeathKnight::DarkSimulacrumCopies(spell->PowerType, spell->GetManaCost(), spell->GetManaCostPercentage(),
                ctx.owner.GetTypeId() != TYPEID_PLAYER, IsPositiveSpell(spell), Spell::CanBeReflected(*spell),
                IsSpellHaveEffect(spell, SPELL_EFFECT_INSTAKILL));
        return SpellHandlerOutcome<bool>::Return(copies);
    }

    /// 77606's proc: the knight who put the ward takes the copy of the spell; nothing when he is gone. The answer is
    /// OK, so the charge is spent.
    ProcOutcome WardProc(OnProcContext& ctx)
    {
        Unit* knight = ctx.aura.Caster();
        if (knight && ctx.procSpell)
        {
            int32 const points[MAX_EFFECT_INDEX] = { int32(ctx.procSpell->ID), 0, 0 };
            ctx.CastTriggeredFrom(*knight, *knight, DeathKnight::DARK_SIMULACRUM_COPY, points);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 DeathKnight::RegisterDarkSimulacrum(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, DARK_SIMULACRUM, &WardCheck) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, DARK_SIMULACRUM, &WardProc) ? 1 : 0;
    return rows;
}

bool DeathKnight::DarkSimulacrumCopies(uint32 powerType, uint32 manaCost, uint32 manaCostPct, bool creature,
                                       bool positive, bool reflectable, bool instantKill)
{
    bool const absorbed = !creature || (!positive && reflectable && !instantKill);
    return powerType == POWER_MANA && (manaCost || manaCostPct) && absorbed;
}

bool DeathKnight::DarkSimulacrumCopiesEffect(uint32 effect, uint32 summonTitle)
{
    return effect != SPELL_EFFECT_SUMMON_PET &&
           !(effect == SPELL_EFFECT_SUMMON && summonTitle == UNITNAME_SUMMON_TITLE_TOTEM);
}
