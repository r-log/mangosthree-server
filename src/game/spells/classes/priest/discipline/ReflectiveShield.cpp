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

#include "spells/classes/priest/discipline/ReflectiveShield.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The shields of the priest's family that carry the mask 0x1 with no mechanic test here: Power Word: Shield (17),
    /// 27607, 27779 (Divine Protection, which carries an absorb aura too), 44175, 44291, 46193, 71548, 71780, 71781.
    uint32 const REFLECTING_SHIELDS[] = { 17, 27607, 27779, 44175, 44291, 46193, 71548, 71780, 71781 };

    /// Reflective Shield's two ranks, the higher rank first (a priest holds one: learning a rank unlearns the other,
    /// PlayerTalent.cpp:189): 33202 reflects 45 percent, 33201 22 percent, of what the shield absorbs.
    uint32 const REFLECTIVE_SHIELD[] = { 33202, 33201 };

    /// The spell that casts the reflected damage back at the attacker.
    uint32 const REFLECTIVE_SHIELD_DAMAGE = 33619;

    /// The nine shields: only the priest's own shield on himself reflects, from an attacker other than himself, when
    /// the blow may be reflected and no other reflect was recorded; the reflect is the held rank's percent of what the
    /// shield takes of the blow. Every branch answers Continue(): the shield is spent as any.
    SpellHandlerOutcome<void> ReflectiveShieldAbsorbs(AbsorbContext& ctx)
    {
        if (!ctx.canReflect || ctx.ReflectTaken())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (&ctx.attacker == &ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.aura.CasterGuid() != ctx.target.GetObjectGuid())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const rank = Priest::HeldRank(ctx.target, REFLECTIVE_SHIELD);
        if (!rank)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const percent = Priest::HeldAmount(ctx.target, rank, EFFECT_INDEX_0);
        ctx.Reflect(REFLECTIVE_SHIELD_DAMAGE,
                    percent * (ctx.remaining >= ctx.absorb ? ctx.absorb : ctx.remaining) / 100);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Priest::RegisterReflectiveShield(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AbsorbHook>(registry, REFLECTING_SHIELDS, &ReflectiveShieldAbsorbs);
}
