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

#include "spells/classes/deathknight/unholy/ShadowInfusion.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/classes/deathknight/pets/Ghoul.h"
#include "spells/classes/deathknight/unholy/DarkTransformation.h"
#include "spells/classes/deathknight/unholy/DeathCoil.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<bool> CheckOutcome;
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Whether the knight's permanent ghoul is there and holds five stacks of his.
    bool GhoulHoldsFullStacks(Unit const& knight)
    {
        Pet* ghoul = DeathKnight::PermanentGhoul(knight);
        SpellAuraHolder* stacks = ghoul ? ghoul->Auras().GetSpellAuraHolder(DeathKnight::SHADOW_INFUSION,
                                                                            knight.GetObjectGuid())
                                        : NULL;
        return stacks && AuraHandle(*stacks).Stacks() >= DeathKnight::SHADOW_INFUSION_MAX_STACKS;
    }

    /// Answered for every event: the talent has no proc row, so true also skips its class mask, which names Lichborne
    /// alone. A bolt that lands on a corpse gives nothing; the coil that kills is asked before its damage lands.
    CheckOutcome ShadowInfusionCheckProc(CheckProcContext& ctx)
    {
        Pet* ghoul = DeathKnight::PermanentGhoul(ctx.owner);
        bool const answers = ghoul && !ghoul->Auras().HasAura(DeathKnight::DARK_TRANSFORMATION) && ctx.procSpell &&
                             ctx.victim && ctx.victim->IsAlive() &&
                             DeathKnight::ShadowInfusionAnswers(ctx.procSpell->ID, ctx.procEx, ctx.damage, ctx.absorbed,
                                                                ctx.victim == ghoul);
        return CheckOutcome::Return(answers);
    }

    /// A stack on the ghoul; at five stacks the knight's aura too. A coil at five stacks renews both.
    ProcOutcome ShadowInfusionProc(OnProcContext& ctx)
    {
        if (!ctx.CastTriggered(ctx.caster, DeathKnight::SHADOW_INFUSION))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (GhoulHoldsFullStacks(ctx.caster))
        {
            ctx.CastTriggered(ctx.caster, DeathKnight::DARK_TRANSFORMATION_READY);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// The stacks gone (their time, the ghoul's death, Dark Transformation): the knight's aura goes with them.
    SpellHandlerOutcome<void> ShadowInfusionRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.caster)
        {
            ctx.RemoveAura(*ctx.caster, DeathKnight::DARK_TRANSFORMATION_READY);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The knight's aura ends when the ghoul no longer holds five stacks: one put away loses them with no removal row.
    SpellHandlerOutcome<void> DarkTransformationReadyTick(PeriodicTickContext& ctx)
    {
        if (GhoulHoldsFullStacks(ctx.target))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.aura.Remove(AURA_REMOVE_BY_DEFAULT);            // nothing of the holder is touched after this
        return SpellHandlerOutcome<void>::Return();
    }
}

Pet* DeathKnight::PermanentGhoul(Unit const& knight)
{
    Pet* pet = knight.GetPet();
    return pet && pet->IsAlive() && pet->GetEntry() == GHOUL_ENTRY ? pet : NULL;
}

bool DeathKnight::ShadowInfusionAnswers(uint32 spellId, uint32 procEx, uint32 damage, uint32 absorbed, bool atGhoul)
{
    if ((procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) == 0 || (!damage && !absorbed))
    {
        return false;
    }
    return spellId == DEATH_COIL_DAMAGE || (spellId == DEATH_COIL_HEAL && atGhoul);
}

uint32 DeathKnight::RegisterShadowInfusion(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, SHADOW_INFUSION_RANKS, &ShadowInfusionCheckProc);
    rows += RegisterRanks<OnProcHook>(registry, SHADOW_INFUSION_RANKS, &ShadowInfusionProc);
    rows += RegisterScript<AuraRemoveHook>(registry, SHADOW_INFUSION, &ShadowInfusionRemoved) ? 1 : 0;
    rows += RegisterScript<PeriodicTickHook>(registry, DARK_TRANSFORMATION_READY, &DarkTransformationReadyTick) ? 1 : 0;
    return rows;
}
