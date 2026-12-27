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
/**
 * @file Rogue.h
 * @brief The rogue's script rows: the list of the folder's mechanic files and their registration.
 *
 * Rogue.cpp holds RegisterRogueScripts and the list of the folder's mechanic files. Every other .cpp under
 * spells/classes/rogue defines Rogue::Register<Mechanic> (the file's name), and RegisterRogueScripts calls each of
 * them, so a new mechanic file is registered without a line here.
 */

#include "spells/classes/rogue/subtlety/HonorAmongThieves.h"
#include "entities/object/ObjectLookup.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "Utilities/Timer.h"

namespace
{
    uint32 const HONOR_POINT = 51699;           ///< one combo point; its client cooldown is the 4 s of rank 1
    float const HONOR_RANGE = 100.0f;           ///< 51699's range in the client data, yards
    int32 const HONOR_BASE_GAP_MS = 4000;       ///< 51699's cooldown, which the rank's third effect cuts

    /// Whether `rogue` can give a point on `target`: a living enemy he may attack, within 51699's range.
    bool CanBeStruck(Unit& rogue, Unit const* target)
    {
        return target && target->IsAlive() && target->IsTargetableForAttack() && !rogue.IsFriendlyTo(target) &&
               InReach(rogue, *target, HONOR_RANGE);
    }

    /// Runs on the holder of a member of the party or raid, the rogue himself among them: ctx.caster made the critical
    /// strike and ctx.aura.Caster() is the rogue.
    SpellHandlerOutcome<SpellAuraProcResult> HonorProc(OnProcContext& ctx)
    {
        typedef SpellHandlerOutcome<SpellAuraProcResult> Outcome;
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return Outcome::Continue();
        }

        // a pet holds the aura too and gives nothing; a rogue on another map is not cast from here
        Unit* rogue = ctx.aura.Caster();
        if (ctx.caster.GetTypeId() != TYPEID_PLAYER || !rogue || !rogue->IsInWorld() || !rogue->IsAlive() ||
            rogue->GetMap() != ctx.caster.GetMap())
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }

        Unit* selection = ObjectLookup::GetUnit(*rogue, rogue->GetSelectionGuid());
        Unit* holder = Spells::ComboTargetOf(*rogue);
        Rogue::HonorTarget const goes =
            Rogue::HonorPointGoesTo(CanBeStruck(*rogue, selection), CanBeStruck(*rogue, holder));
        if (goes == Rogue::HonorTarget::None)
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Unit& target = goes == Rogue::HonorTarget::Selection ? *selection : *holder;

        // the clock is on the rogue's own holder, so that all members share it; another rogue's aura of this talent,
        // of this rank or a higher one, may lie on him too, so the holder is looked up by its caster
        SpellAuraHolder* own = NULL;
        for (uint32 rank : { 51701u, 51700u, 51698u })
        {
            own = rogue->Auras().GetSpellAuraHolder(rank, rogue->GetObjectGuid());
            if (own)
            {
                break;
            }
        }
        if (!own)
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        AuraHandle held(*own);
        // asked last: OpensGate starts the clock when it answers true
        if (!ClassScripts::OpensGate(held.ScriptWord(EFFECT_INDEX_0), getMSTime(),
                                     Rogue::HonorGapMs(held.Amount(EFFECT_INDEX_2))))
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }

        // a finisher of his own spends the points after its hits: his point waits for that
        if (&ctx.caster == rogue)
        {
            ctx.CastAfterFinish(target, HONOR_POINT);
        }
        else
        {
            ctx.CastTriggeredFrom(*rogue, target, HONOR_POINT);
        }
        return Outcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Rogue::HonorGapMs(int32 cut)
{
    int32 const gap = HONOR_BASE_GAP_MS + cut;
    return gap > 0 ? uint32(gap) : 0;
}

Rogue::HonorTarget Rogue::HonorPointGoesTo(bool selectionCanBeStruck, bool holderCanBeStruck)
{
    if (selectionCanBeStruck)
    {
        return HonorTarget::Selection;
    }
    return holderCanBeStruck ? HonorTarget::PointHolder : HonorTarget::None;
}

uint32 Rogue::RegisterHonorAmongThieves(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 rank : { 51698u, 51700u, 51701u })
    {
        rows += RegisterScript<OnProcHook>(registry, rank, &HonorProc) ? 1 : 0;
    }
    return rows;
}
