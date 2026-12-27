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

#include "spells/classes/rogue/subtlety/Vanish.h"
#include "spells/classes/rogue/Rogue.h"
#include "spells/classes/rogue/subtlety/StealthWindows.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraExpireHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Vanish, and the two Vanishes that creatures cast.
    uint32 const VANISHES[] = { 1856, 27617, 44290 };

    /// The vanishing unit sheds roots, slows and stalking. Effect 1 triggers 18461, which the client does not have.
    SpellHandlerOutcome<void> VanishCast(PreHitContext& ctx)
    {
        ctx.target.Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_ROOT);
        ctx.target.Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_DECREASE_SPEED);
        ctx.target.Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_STALKED);
        ctx.SkipEffect(EFFECT_INDEX_1);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The better stealth is on: Stealth, which it displaced, is ready again, and the windows of stealth start or run
    /// on. Stealth's cooldown begins when Stealth ends, so it is taken off here and not at the cast of Vanish.
    SpellHandlerOutcome<void> HiddenApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading())
        {
            ctx.target.Casting().RemoveSpellCooldown(Rogue::STEALTH, true);
            Rogue::StealthBegins(ctx.target, Rogue::VANISH_HIDDEN);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The better stealth has run out and is still on: a player goes on into Stealth, and whoever fought him while he
    /// was hidden loses him. Stealth's form takes the expiring aura off while its own stealth already counts.
    SpellHandlerOutcome<void> HiddenExpires(AuraExpireContext& ctx)
    {
        if (ctx.target.GetTypeId() == TYPEID_PLAYER)
        {
            ctx.CastTriggered(ctx.target, Rogue::SANCTUARY);
            ctx.CastTriggered(ctx.target, Rogue::STEALTH);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::RegisterVanish(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PreHitHook>(registry, VANISHES, &VanishCast) +
           (RegisterScript<AuraApplyHook>(registry, VANISH_HIDDEN, &HiddenApplied) ? 1 : 0) +
           (RegisterScript<AuraExpireHook>(registry, VANISH_HIDDEN, &HiddenExpires) ? 1 : 0);
}
