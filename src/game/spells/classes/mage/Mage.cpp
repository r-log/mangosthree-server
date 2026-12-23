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

#include "spells/classes/mage/Mage.h"
#include "spells/handlers/AurasHandlers.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/pipeline/Spell.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "entities/creature/Pet.h"
#include "data/dbc/DBCStores.h"
#include "Log/Log.h"
#include "Utilities/Util.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <vector>

/// 32826: Polymorph Cast Visual: a creature target casts one of six forms on itself at random (Squirrel, Giraffe,
/// Serpent, Dragonhawk, Worgen or Sheep Form: 32813, 32816 to 32820); the effect ends
static SpellHandlerOutcome<void> EffectDummyMagePolymorphCastVisual(DummyEffectContext& ctx)
{
    if (ctx.target && ctx.target->GetTypeId() == TYPEID_UNIT)
    {
        // Polymorph Cast Visual Rank 1
        const uint32 spell_list[6] =
        {
            32813,                          // Squirrel Form
            32816,                          // Giraffe Form
            32817,                          // Serpent Form
            32818,                          // Dragonhawk Form
            32819,                          // Worgen Form
            32820                           // Sheep Form
        };
        ctx.target->CastSpell(ctx.target, spell_list[urand(0, 5)], true);
    }
    return SpellHandlerOutcome<void>::Return();
}

/// 38194: Blink: the caster casts Blink (38203) on the unit target, if any; the effect ends
static SpellHandlerOutcome<void> EffectDummyMageBlink(DummyEffectContext& ctx)
{
    // Blink
    if (ctx.target)
    {
        ctx.caster.CastSpell(ctx.target, 38203, true);
    }

    return SpellHandlerOutcome<void>::Return();
}

namespace
{
    /// 38194: Blink: its effect keeps one of the units its target mode found, as the cut after the hook keeps them.
    SpellHandlerOutcome<void> BlinkSelectTargets(SelectTargetsContext& ctx)
    {
        ctx.maxTargets = 1;
        return SpellHandlerOutcome<void>::Continue();
    }

    uint32 const BLINK[] = { 38194 };
    uint32 const POLYMORPH_CAST_VISUAL[] = { 32826 };
}

uint32 Mage::RegisterClassWide(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<DummyEffectHook>(registry, POLYMORPH_CAST_VISUAL, &EffectDummyMagePolymorphCastVisual);
    rows += RegisterRanks<DummyEffectHook>(registry, BLINK, &EffectDummyMageBlink);
    rows += RegisterRanks<SelectTargetsHook>(registry, BLINK, &BlinkSelectTargets);
    return rows;
}

bool Mage::ProcEffectIs(OnProcContext const& ctx, uint32 auraType)
{
    SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
    return effect && effect->EffectAura == auraType;
}

SpellAuraProcResult Mage::CastProcSpell(OnProcContext& ctx, Unit& to, uint32 spellId, int32 const* basePoints)
{
    if (!sSpellStore.LookupEntry(spellId))
    {
        sLog.outError("Mage proc script of spell %u: the spell it casts, %u, is not in the spell store", ctx.spell.ID, spellId);
        return SPELL_AURA_PROC_FAILED;
    }
    return ctx.CastTriggered(to, spellId, basePoints) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED;
}

uint32 Mage::EffectTriggerSpell(OnProcContext const& ctx)
{
    SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
    return effect ? effect->EffectTriggerSpell : 0;
}

SpellAuraProcResult Mage::CastProcTriggerSpell(OnProcContext& ctx, uint32 spellId, Unit* to, int32 const* basePoints)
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

namespace Mage
{
    // Each mechanic file's registration, Mage::Register<Mechanic> (MageScriptFiles.inc, src/game/CMakeLists.txt).
#define CLASS_SCRIPT_FILE(mechanic) uint32 Register##mechanic(SpellHandlerRegistry& registry);
#include "MageScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
}

std::vector<Mage::ScriptFile> const& Mage::ScriptFiles()
{
    static std::vector<ScriptFile> const files =
    {
#define CLASS_SCRIPT_FILE(mechanic) { #mechanic, &Mage::Register##mechanic },
#include "MageScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
    };
    return files;
}

uint32 RegisterMageScripts(SpellHandlerRegistry& registry)
{
    uint32 registered = Mage::RegisterClassWide(registry);
    registered += Mage::RegisterFiles(registry, Mage::ScriptFiles());
    return registered;
}
