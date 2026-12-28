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

#include "spells/classes/druid/feral/MassRegeneration.h"
#include "spells/classes/druid/feral/FrenziedRegeneration.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "Time/GameTime.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <algorithm>
#include <list>

namespace
{
    /// Bear Form's passive: it goes on with the form and comes off with it.
    constexpr uint32 BEAR_FORM_PASSIVE = 1178;
    constexpr uint32 FRENZIED_REGENERATION = 22842;
    constexpr uint32 TIER_13_FOUR_PIECES = 105735;
    constexpr uint32 MASS_REGENERATION = 105737;
    constexpr uint32 MASS_REGENERATION_HEAL = 105739;

    /// Notes on the passive's holder when the druid entered the form.
    SpellHandlerOutcome<void> FormEntered(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            Druid::StampAuraStart(ctx.aura);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The players of the raid, without the druid, who has his own Frenzied Regeneration.
    SpellHandlerOutcome<void> RaidPlayers(SelectTargetsContext& ctx)
    {
        Unit const* const druid = &ctx.caster;
        ctx.targets.remove_if([druid](Unit const* unit)
        {
            return !unit || unit == druid || unit->GetTypeId() != TYPEID_PLAYER;
        });
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The heal goes only to the players who hold this druid's share.
    SpellHandlerOutcome<void> SharingPlayers(SelectTargetsContext& ctx)
    {
        RaidPlayers(ctx);
        ObjectGuid const druid = ctx.caster.GetObjectGuid();
        ctx.targets.remove_if([druid](Unit const* unit)
        {
            return !unit->Auras().GetSpellAuraHolder(MASS_REGENERATION, druid);
        });
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The value arrives as the rage the druid turned into health, in tenths; each member is healed for the percent his
    /// share holds of his own maximum health a point of it, halved: a member's heal is 25 percent of what Frenzied
    /// Regeneration gives the druid, and the share's 15 is half of its 30.
    SpellHandlerOutcome<void> ShareOfTheHeal(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellAuraHolder* const share =
            ctx.target->Auras().GetSpellAuraHolder(MASS_REGENERATION, ctx.caster.GetObjectGuid());
        int32 const hundredths = share ? AuraHandle(*share).Amount(EFFECT_INDEX_0) : 0;
        ctx.value = Druid::FrenziedHeal(ctx.target->GetMaxHealth(), uint32(std::max<int32>(ctx.value, 0)), hundredths) / 2;
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterMassRegeneration(SpellHandlerRegistry& registry)
{
    uint32 const formIds[] = { BEAR_FORM_PASSIVE };
    uint32 const shareIds[] = { MASS_REGENERATION };
    uint32 const healIds[] = { MASS_REGENERATION_HEAL };
    return RegisterRanks<AuraApplyHook>(registry, formIds, &FormEntered) +
           RegisterRanks<SelectTargetsHook>(registry, shareIds, &RaidPlayers) +
           RegisterRanks<SelectTargetsHook>(registry, healIds, &SharingPlayers) +
           RegisterRanks<EffectValueHook>(registry, healIds, &ShareOfTheHeal);
}

bool Druid::SharesRegeneration(Unit const& druid)
{
    SpellAuraHolder* const set = druid.Auras().GetSpellAuraHolder(TIER_13_FOUR_PIECES);
    SpellAuraHolder* const form = druid.Auras().GetSpellAuraHolder(BEAR_FORM_PASSIVE);
    SpellAuraHolder* const regeneration = druid.Auras().GetSpellAuraHolder(FRENZIED_REGENERATION);
    return set && form && regeneration &&
           LongEnoughInForm(AuraHandle(*form).ScriptWord(EFFECT_INDEX_0),
                            AuraHandle(*regeneration).ScriptWord(EFFECT_INDEX_0),
                            AuraHandle(*set).Amount(EFFECT_INDEX_1));
}

void Druid::StampAuraStart(AuraHandle& aura)
{
    // the game's clock and not the holder's own apply time, which reads the machine's clock: the two agree on a live
    // server, and only the first one runs with the world when the world is stepped
    aura.ScriptWord(EFFECT_INDEX_0) = int32(GameTime::GetGameTime());
}

bool Druid::LongEnoughInForm(int64 formSince, int64 regenerationSince, int32 seconds)
{
    return regenerationSince - formSince >= int64(seconds);
}
