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

#include "spells/classes/paladin/holy/AuraMastery.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Whether the holder is the paladin's own aura on himself: its caster is its target and a player. A party or raid
    /// member who gets the aura through the area effect has another caster and is left alone.
    bool OwnAuraOfAPlayer(ObjectGuid const& casterGuid, Unit const& target)
    {
        return casterGuid == target.GetObjectGuid() && casterGuid.IsPlayer();
    }

    /// 465, 7294, 19746, 19891, 32223: once a paladin aura is on its paladin (not at the call before the stacking
    /// checks), he casts the three placeholders at himself, triggered, for the caster of the holder, as the holder's
    /// boosts cast: the talents' spell modifiers reach the aura's area through them. Concentration Aura with his Aura
    /// Mastery up casts the immunity aura as well.
    SpellHandlerOutcome<void> PaladinAuraApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || !OwnAuraOfAPlayer(ctx.aura.CasterGuid(), ctx.target))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (uint32 overflow : Paladin::AURA_OVERFLOWS)
        {
            ctx.CastTriggered(ctx.target, overflow);
        }
        if (Paladin::AuraMasteryImmunityHolds(ctx.target.Auras().HasAura(Paladin::AURA_MASTERY),
                                              ctx.spell.ID == Paladin::CONCENTRATION_AURA))
        {
            ctx.CastTriggered(ctx.target, Paladin::AURA_MASTERY_IMMUNITY);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 465, 7294, 19746, 19891, 32223: once a paladin aura is taken off its paladin, the placeholders and the immunity
    /// aura that he put on himself go with it. The test is the guids of the holder and its unit, not the caster found:
    /// a paladin who has died or left the world still has his auras taken off.
    SpellHandlerOutcome<void> PaladinAuraRemoved(AuraRemoveContext& ctx)
    {
        if (!OwnAuraOfAPlayer(ctx.aura.CasterGuid(), ctx.target))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (uint32 overflow : Paladin::AURA_OVERFLOWS)
        {
            ctx.RemoveAuraOfCaster(ctx.target, overflow);
        }
        ctx.RemoveAuraOfCaster(ctx.target, Paladin::AURA_MASTERY_IMMUNITY);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 31821: Aura Mastery: once its holder is on the paladin, with his own Concentration Aura up he casts the
    /// immunity aura at himself, triggered. The immunity aura has no duration, so the removal row below and the
    /// remove row of the auras are what end it.
    SpellHandlerOutcome<void> AuraMasteryApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || !OwnAuraOfAPlayer(ctx.aura.CasterGuid(), ctx.target))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        bool const concentrationUp =
            ctx.target.Auras().GetSpellAuraHolder(Paladin::CONCENTRATION_AURA, ctx.target.GetObjectGuid()) != NULL;
        if (Paladin::AuraMasteryImmunityHolds(true, concentrationUp))
        {
            ctx.CastTriggered(ctx.target, Paladin::AURA_MASTERY_IMMUNITY);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 31821: Aura Mastery: once its holder is taken off, the immunity aura goes with it.
    SpellHandlerOutcome<void> AuraMasteryRemoved(AuraRemoveContext& ctx)
    {
        if (OwnAuraOfAPlayer(ctx.aura.CasterGuid(), ctx.target))
        {
            ctx.RemoveAuraOfCaster(ctx.target, Paladin::AURA_MASTERY_IMMUNITY);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterAuraMastery(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<AuraApplyHook>(registry, PALADIN_AURAS, &PaladinAuraApplied);
    rows += RegisterRanks<AuraRemoveHook>(registry, PALADIN_AURAS, &PaladinAuraRemoved);
    rows += RegisterScript<AuraApplyHook>(registry, AURA_MASTERY, &AuraMasteryApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, AURA_MASTERY, &AuraMasteryRemoved) ? 1 : 0;
    return rows;
}

bool Paladin::AuraMasteryImmunityHolds(bool auraMasteryUp, bool concentrationAuraUp)
{
    return auraMasteryUp && concentrationAuraUp;
}
