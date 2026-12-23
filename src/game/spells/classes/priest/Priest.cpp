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

#include "spells/classes/priest/Priest.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "data/dbc/DBCStores.h"
#include "Log/Log.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"

namespace Priest
{
    // Each mechanic file's registration, Priest::Register<Mechanic> (PriestScriptFiles.inc, src/game/CMakeLists.txt).
#define CLASS_SCRIPT_FILE(mechanic) uint32 Register##mechanic(SpellHandlerRegistry& registry);
#include "PriestScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
}

std::vector<Priest::ScriptFile> const& Priest::ScriptFiles()
{
    static std::vector<ScriptFile> const files =
    {
#define CLASS_SCRIPT_FILE(mechanic) { #mechanic, &Priest::Register##mechanic },
#include "PriestScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
    };
    return files;
}

uint32 RegisterPriestScripts(SpellHandlerRegistry& registry)
{
    return Priest::RegisterFiles(registry, Priest::ScriptFiles());
}

bool Priest::ProcEffectIs(OnProcContext const& ctx, uint32 auraType)
{
    SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
    return effect && effect->EffectAura == auraType;
}

SpellAuraProcResult Priest::CastProcSpell(OnProcContext& ctx, Unit& to, uint32 spellId, int32 const* basePoints)
{
    if (!sSpellStore.LookupEntry(spellId))
    {
        sLog.outError("Priest proc script of spell %u: the spell it casts, %u, is not in the spell store", ctx.spell.ID, spellId);
        return SPELL_AURA_PROC_FAILED;
    }
    return ctx.CastTriggered(to, spellId, basePoints) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;
}

SpellAuraProcResult Priest::CastProcTriggerSpell(OnProcContext& ctx, uint32 spellId, Unit* to, int32 const* basePoints)
{
    SpellEntry const* entry = sSpellStore.LookupEntry(spellId);
    if (!entry || (ctx.caster.Combat().m_extraAttacks && IsSpellHaveEffect(entry, SPELL_EFFECT_ADD_EXTRA_ATTACKS)))
    {
        return SPELL_AURA_PROC_FAILED;
    }
    Unit* target = to ? to : !(ctx.procFlag & PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL) && IsPositiveSpell(spellId) ? &ctx.caster : ctx.victim;
    if (!target)
    {
        return SPELL_AURA_PROC_FAILED;
    }
    return ctx.CastTriggered(*target, spellId, basePoints) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;
}

bool Priest::HoldsAura(Unit const& unit, uint32 spellId)
{
    return unit.Auras().GetSpellAuraHolder(spellId) != NULL;
}

int32 Priest::HeldAmount(Unit const& unit, uint32 spellId, SpellEffectIndex eff)
{
    SpellAuraHolder* holder = spellId ? unit.Auras().GetSpellAuraHolder(spellId) : NULL;
    return holder ? AuraHandle(*holder).Amount(eff) : 0;
}
