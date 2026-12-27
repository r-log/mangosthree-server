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
 * @file Frenzy.cpp
 * @brief The attack speed a hunter's pet takes from its Basic Attacks.
 */

#include "spells/classes/hunter/pets/Frenzy.h"
#include "entities/unit/Unit.h"
#include "spells/classes/hunter/beast_mastery/FocusFire.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const FRENZY_PASSIVE = 20784;            ///< Tamed Pet Passive 07, which every hunter's pet holds
    uint32 const FRENZY_EFFECT = 19615;

    /// Frenzy Effect on the pet at the passive's amount; nothing for a hunter without the talent (the amount is 0).
    SpellHandlerOutcome<SpellAuraProcResult> FrenzyProc(OnProcContext& ctx)
    {
        if (ctx.triggerAmount <= 0)
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const points[MAX_EFFECT_INDEX] = { ctx.triggerAmount, 0, 0 };
        ctx.CastTriggered(ctx.caster, FRENZY_EFFECT, points);
        Hunter::LightFocusFire(ctx.caster);
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Hunter::RegisterFrenzy(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, FRENZY_PASSIVE, &FrenzyProc) ? 1 : 0;
}
