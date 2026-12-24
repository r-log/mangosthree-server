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

#include "spells/classes/paladin/Paladin.h"
#include "combat/ForcedProcRoll.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "data/dbc/DBCStores.h"
#include "Log/Log.h"
#include "data/dbc/DBCStructure.h"
#include "data/world/DisableMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PreHitHook.h"

namespace Paladin
{
    // Each mechanic file's registration, Paladin::Register<Mechanic> (PaladinScriptFiles.inc, src/game/CMakeLists.txt).
#define CLASS_SCRIPT_FILE(mechanic) uint32 Register##mechanic(SpellHandlerRegistry& registry);
#include "PaladinScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
}

std::vector<Paladin::ScriptFile> const& Paladin::ScriptFiles()
{
    static std::vector<ScriptFile> const files =
    {
#define CLASS_SCRIPT_FILE(mechanic) { #mechanic, &Paladin::Register##mechanic },
#include "PaladinScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
    };
    return files;
}

uint32 RegisterPaladinScripts(SpellHandlerRegistry& registry)
{
    return Paladin::RegisterFiles(registry, Paladin::ScriptFiles());
}

bool Paladin::ProcEffectIs(OnProcContext const& ctx, uint32 auraType)
{
    SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
    return effect && effect->EffectAura == auraType;
}

SpellAuraProcResult Paladin::CastProcSpell(OnProcContext& ctx, Unit& to, uint32 spellId, int32 const* basePoints)
{
    if (!sSpellStore.LookupEntry(spellId))
    {
        sLog.outError("Paladin proc script of spell %u: the spell it casts, %u, is not in the spell store",
                      ctx.spell.ID, spellId);
        return SPELL_AURA_PROC_FAILED;
    }
    return ctx.CastTriggered(to, spellId, basePoints) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;
}

SpellAuraProcResult Paladin::CastProcTriggerSpell(OnProcContext& ctx, uint32 spellId, Unit* to)
{
    SpellEntry const* entry = sSpellStore.LookupEntry(spellId);
    if (!entry || (ctx.caster.Combat().m_extraAttacks && IsSpellHaveEffect(entry, SPELL_EFFECT_ADD_EXTRA_ATTACKS)))
    {
        return SPELL_AURA_PROC_FAILED;
    }
    Unit* target = to ? to
        : !(ctx.procFlag & PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL) && IsPositiveSpell(spellId) ? &ctx.caster
        : ctx.victim;
    if (!target)
    {
        return SPELL_AURA_PROC_FAILED;
    }
    return ctx.CastTriggered(*target, spellId) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;
}

bool Paladin::IsSealTriggerAttack(SpellEntry const* procSpell, uint32 procFlag)
{
    if (!procSpell)
    {
        return (procFlag & PROC_FLAG_SUCCESSFUL_MELEE_HIT) != 0;
    }
    switch (procSpell->ID)
    {
        case 35395:     // Crusader Strike
        case 85256:     // Templar's Verdict
        case 24275:     // Hammer of Wrath
        case 879:       // Exorcism
        case 31804:     // Judgement of Truth
        case 54158:     // Judgement
        case 20187:     // Judgement of Righteousness
        case 53595:     // Hammer of the Righteous
        case 53600:     // Shield of the Righteous
            return true;
        default:
            return false;
    }
}

void Paladin::PlaceForbearance(PreHitContext& ctx)
{
    for (uint32 spellId : FORBEARANCE_CASTS)
    {
        ctx.CastTriggered(ctx.target, spellId);
    }
}

bool Paladin::CountsInSplit(Unit const& caster, Unit const& unit, SpellEntry const& spell)
{
    if (!unit.IsAlive() || unit.GetCreatureType() == CREATURE_TYPE_CRITTER)
    {
        return false;
    }
    bool const ignoresSight = spell.HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS) ||
                              DisableMgr::IsLineOfSightIgnoredFor(spell.ID);
    return &unit == &caster || ignoresSight || HasLineOfSight(unit, caster);
}

uint32 Paladin::DivinePurposeRank(Unit const& caster)
{
    for (uint32 rank : DIVINE_PURPOSE_RANKS)
    {
        if (caster.Auras().HasAura(rank))
        {
            return rank;
        }
    }
    return 0;
}

bool Paladin::DivinePurposeRolls(uint32 enemiesHit, bool needsEnemy)
{
    return !needsEnemy || enemiesHit > 0;
}

void Paladin::RollDivinePurpose(AfterCastContext& ctx, bool needsEnemy)
{
    if (!DivinePurposeRolls(ctx.enemiesHit, needsEnemy))
    {
        return;
    }
    uint32 const rank = DivinePurposeRank(ctx.caster);
    SpellAuraHolder* const holder = rank ? ctx.caster.Auras().GetSpellAuraHolder(rank) : NULL;
    if (!holder)
    {
        return;
    }
    // the rank's chance is the amount of its one dummy effect: 7 or 15 (the rank holds no proc data of its own)
    if (Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), rank, float(AuraHandle(*holder).Amount(EFFECT_INDEX_0))))
    {
        ctx.CastTriggered(ctx.caster, DIVINE_PURPOSE_AURA);
    }
}

void Paladin::SpendDivinePurpose(LaunchContext& ctx)
{
    ctx.caster.Auras().RemoveAurasDueToSpell(DIVINE_PURPOSE_AURA);
}

bool Paladin::StrikeSealsOfCommand(OnProcContext& ctx)
{
    if (!ctx.victim || !ctx.victim->IsAlive() || !ctx.caster.Auras().HasAura(SEALS_OF_COMMAND))
    {
        return false;
    }
    return ctx.CastTriggered(*ctx.victim, SEALS_OF_COMMAND_STRIKE);
}
