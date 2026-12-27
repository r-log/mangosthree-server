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
 * @file ChimeraShot.cpp
 * @brief Chimera Shot: its script effect renews the hunter's stings on the target and casts its heal.
 */

#include "spells/classes/hunter/marksmanship/ChimeraShot.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const CHIMERA_SHOT = 53209;
    uint32 const CHIMERA_SHOT_HEAL = 53353;
    /// Serpent Sting and the two that Serpent Spread puts on.
    uint32 const SERPENT_STINGS[] = { 1978, 88453, 88466 };

    /// A hit renews the hunter's own stings, each whole and keeping its running tick (AuraHandle::Prolong cuts the
    /// added time to the whole duration plus the time to the next tick), and heals him. A miss has no effects.
    SpellHandlerOutcome<void> ChimeraShotEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target)
        {
            for (uint32 sting : SERPENT_STINGS)
            {
                // another hunter's sting on the target is his own holder
                if (SpellAuraHolder* holder =
                        ctx.target->Auras().GetSpellAuraHolder(sting, ctx.caster.GetObjectGuid()))
                {
                    AuraHandle handle(*holder);
                    handle.Prolong(handle.MaxDuration() + handle.Period(EFFECT_INDEX_0));
                }
            }
            ctx.CastTriggered(ctx.caster, CHIMERA_SHOT_HEAL);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Hunter::RegisterChimeraShot(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, CHIMERA_SHOT, &ChimeraShotEffect) ? 1 : 0;
}
