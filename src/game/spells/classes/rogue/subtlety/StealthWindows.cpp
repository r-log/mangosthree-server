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

#include "spells/classes/rogue/subtlety/StealthWindows.h"
#include "spells/classes/rogue/Rogue.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// One talent's window.
    struct Window
    {
        uint32 talent;              ///< the passive the rogue holds
        uint32 buff;                ///< what it gives him
        uint32 fade;                ///< the spell that times the buff after stealth; 0: the buff takes `stayMs`
        int32 stayMs;               ///< how long the buff stays after stealth when no spell times it
        bool amountOfTalent;        ///< the buff takes the passive's amount
        bool fromShadowmeld;        ///< Shadowmeld starts and ends it too
    };

    Window const WINDOWS[] =
    {
        { Rogue::MASTER_OF_SUBTLETY, Rogue::MASTER_OF_SUBTLETY_BUFF, Rogue::MASTER_OF_SUBTLETY_FADE, 0, true, true },
        { Rogue::OVERKILL, Rogue::OVERKILL_BUFF, 0, 20 * IN_MILLISECONDS, false, false },
    };

    /// The buff's time left: -1 when it does not run out, 0 when he does not hold it.
    int32 LeftOf(Unit& rogue, uint32 buff)
    {
        SpellAuraHolder* holder = rogue.Auras().GetSpellAuraHolder(buff);
        if (!holder)
        {
            return 0;
        }
        AuraHandle const held(*holder);
        return held.MaxDuration() < 0 ? -1 : held.Duration();
    }

    void Start(Unit& rogue, Window const& window)
    {
        if (window.fade)
        {
            rogue.Auras().RemoveAurasDueToSpell(window.fade);
        }
        if (window.amountOfTalent)
        {
            int32 amount = Rogue::HeldRankAmount(rogue, { window.talent }, EFFECT_INDEX_0);
            rogue.CastCustomSpell(&rogue, window.buff, &amount, NULL, NULL, true);
        }
        else
        {
            rogue.CastSpell(&rogue, window.buff, true);
        }
    }

    void Fade(Unit& rogue, Window const& window)
    {
        if (window.fade)
        {
            rogue.CastSpell(&rogue, window.fade, true);
        }
        else if (SpellAuraHolder* holder = rogue.Auras().GetSpellAuraHolder(window.buff))
        {
            AuraHandle(*holder).SetDuration(window.stayMs);
        }
    }

    void Step(Unit& rogue, uint32 stealth, bool begins)
    {
        bool const stealthLeft = rogue.Auras().HasAuraType(SPELL_AURA_MOD_STEALTH);
        for (Window const& window : WINDOWS)
        {
            if (stealth == Rogue::SHADOWMELD && !window.fromShadowmeld)
            {
                continue;
            }
            switch (Rogue::StealthWindow(Rogue::HeldRank(rogue, { window.talent }) != 0, begins, stealthLeft,
                                         LeftOf(rogue, window.buff)))
            {
                case Rogue::WindowStep::Start:
                    Start(rogue, window);
                    break;
                case Rogue::WindowStep::Fade:
                    Fade(rogue, window);
                    break;
                default:
                    break;
            }
        }
    }

    /// 31666 is on: the buff shows the time the fade has left.
    SpellHandlerOutcome<void> FadeApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            if (SpellAuraHolder* holder = ctx.target.Auras().GetSpellAuraHolder(Rogue::MASTER_OF_SUBTLETY_BUFF))
            {
                AuraHandle(*holder).SetDuration(ctx.aura.Duration());
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> FadeRemoved(AuraRemoveContext& ctx)
    {
        ctx.target.Auras().RemoveAurasDueToSpell(Rogue::MASTER_OF_SUBTLETY_BUFF);
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> ShadowmeldApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading())
        {
            Rogue::StealthBegins(ctx.target, Rogue::SHADOWMELD);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> ShadowmeldRemoved(AuraRemoveContext& ctx)
    {
        Rogue::StealthEnds(ctx.target, Rogue::SHADOWMELD);
        return SpellHandlerOutcome<void>::Continue();
    }
}

Rogue::WindowStep Rogue::StealthWindow(bool talent, bool begins, bool stealthLeft, int32 buffLeftMs)
{
    if (!talent)
    {
        return WindowStep::None;
    }
    if (begins)
    {
        return buffLeftMs < 0 ? WindowStep::Keep : WindowStep::Start;
    }
    return stealthLeft ? WindowStep::Keep : WindowStep::Fade;
}

void Rogue::StealthBegins(Unit& rogue, uint32 stealth)
{
    Step(rogue, stealth, true);
}

void Rogue::StealthEnds(Unit& rogue, uint32 stealth)
{
    Step(rogue, stealth, false);
}

uint32 Rogue::RegisterStealthWindows(SpellHandlerRegistry& registry)
{
    return (RegisterScript<AuraApplyHook>(registry, MASTER_OF_SUBTLETY_FADE, &FadeApplied) ? 1 : 0) +
           (RegisterScript<AuraRemoveHook>(registry, MASTER_OF_SUBTLETY_FADE, &FadeRemoved) ? 1 : 0) +
           (RegisterScript<AuraApplyHook>(registry, SHADOWMELD, &ShadowmeldApplied) ? 1 : 0) +
           (RegisterScript<AuraRemoveHook>(registry, SHADOWMELD, &ShadowmeldRemoved) ? 1 : 0);
}
