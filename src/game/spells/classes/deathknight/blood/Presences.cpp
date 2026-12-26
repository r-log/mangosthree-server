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

#include "spells/classes/deathknight/blood/Presences.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

#include <cstddef>

namespace
{
    /// The presence `unit` holds; 0 for none.
    uint32 HeldPresence(Unit const& unit)
    {
        for (uint32 const presence : DeathKnight::PRESENCES)
        {
            if (unit.Auras().HasAura(presence))
            {
                return presence;
            }
        }
        return 0;
    }

    /// The client's value of effect `eff` of the rank of `ranks` that `unit` holds; 0 when it holds none.
    template <size_t N>
    int32 TalentValue(Unit const& unit, uint32 const (&ranks)[N], SpellEffectIndex eff)
    {
        for (uint32 const rank : ranks)
        {
            if (unit.Auras().HasAura(rank))
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(rank);
                return spell ? spell->CalculateSimpleValue(eff) : 0;
            }
        }
        return 0;
    }

    bool Any(int32 const (&values)[3])
    {
        return values[0] || values[1] || values[2];
    }

    /// The hidden auras of the context's target taken off and cast anew as `presence` and his talents ask. Two of them
    /// have a category cooldown, which a second sync within it (a login, a talent change, a quick swap) must not meet.
    template <class Context>
    void SyncCompanions(Context& ctx, uint32 presence)
    {
        Unit& knight = ctx.target;
        int32 const improvedBlood[3] =
        {
            TalentValue(knight, DeathKnight::IMPROVED_BLOOD_PRESENCE, EFFECT_INDEX_0),
            TalentValue(knight, DeathKnight::IMPROVED_BLOOD_PRESENCE, EFFECT_INDEX_1),
            TalentValue(knight, DeathKnight::IMPROVED_BLOOD_PRESENCE, EFFECT_INDEX_2)
        };
        DeathKnight::Companions const beside = DeathKnight::CompanionsOf(presence, improvedBlood,
            TalentValue(knight, DeathKnight::IMPROVED_FROST_PRESENCE, EFFECT_INDEX_0),
            TalentValue(knight, DeathKnight::IMPROVED_UNHOLY_PRESENCE, EFFECT_INDEX_0));

        ctx.RemoveAura(knight, DeathKnight::PRESENCE_DAMAGE_TAKEN);
        ctx.RemoveAura(knight, DeathKnight::PRESENCE_RUNE_SPEED);
        ctx.RemoveAura(knight, DeathKnight::PRESENCE_RUNIC_POWER);
        ctx.RemoveAura(knight, DeathKnight::PRESENCE_MOVEMENT);

        if (presence == DeathKnight::BLOOD_PRESENCE || Any(beside.taken))
        {
            ctx.CastTriggeredKeepingCooldowns(knight, DeathKnight::PRESENCE_DAMAGE_TAKEN, beside.taken);
        }
        if (Any(beside.runeSpeed))
        {
            ctx.CastTriggeredKeepingCooldowns(knight, DeathKnight::PRESENCE_RUNE_SPEED, beside.runeSpeed);
        }
        if (Any(beside.power))
        {
            ctx.CastTriggeredKeepingCooldowns(knight, DeathKnight::PRESENCE_RUNIC_POWER, beside.power);
        }
        if (Any(beside.speed))
        {
            ctx.CastTriggeredKeepingCooldowns(knight, DeathKnight::PRESENCE_MOVEMENT, beside.speed);
        }
    }

    /// 48263, 48265, 48266. Before the stacking checks: a presence he does not hold yet empties his runic power (the
    /// one he holds, cast again, keeps it; the old holder is still on him here), and the other two presences end. Once
    /// it is on him: the hidden auras are set for this presence.
    SpellHandlerOutcome<void> PresenceApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real)
        {
            if (!ctx.target.Auras().HasAura(ctx.spell.ID))
            {
                ctx.target.SetPower(POWER_RUNIC_POWER, 0);
            }
            for (uint32 const presence : DeathKnight::PRESENCES)
            {
                if (presence != ctx.spell.ID)
                {
                    ctx.RemoveAura(ctx.target, presence);
                }
            }
            return SpellHandlerOutcome<void>::Continue();
        }
        SyncCompanions(ctx, ctx.spell.ID);
        return SpellHandlerOutcome<void>::Return();
    }

    SpellHandlerOutcome<void> PresenceRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, DeathKnight::PRESENCE_DAMAGE_TAKEN);
        ctx.RemoveAura(ctx.target, DeathKnight::PRESENCE_RUNE_SPEED);
        ctx.RemoveAura(ctx.target, DeathKnight::PRESENCE_RUNIC_POWER);
        ctx.RemoveAura(ctx.target, DeathKnight::PRESENCE_MOVEMENT);
        return SpellHandlerOutcome<void>::Return();
    }

    /// The first effect of the presence held, reckoned again with the modifiers his talents put on him now: the one a
    /// rank of Improved Frost or Improved Unholy Presence changes (48266's damage, 48265's haste). A presence is
    /// neither passive nor an area aura, so the engine does not renew it when such a modifier comes or goes. Its holder
    /// stays.
    void ReckonPresence(Unit& knight, uint32 presence)
    {
        SpellAuraHolder* holder = knight.Auras().GetSpellAuraHolder(presence);
        SpellEntry const* spell = sSpellStore.LookupEntry(presence);
        if (holder && spell)
        {
            AuraHandle(*holder).ChangeAmount(EFFECT_INDEX_0,
                                             knight.Combat().CalculateSpellDamage(&knight, spell, EFFECT_INDEX_0));
        }
    }

    /// A rank of an Improved Presence talent learned, its modifier already on him: the presence held and its hidden
    /// auras follow it.
    SpellHandlerOutcome<void> TalentApplied(AuraApplyContext& ctx)
    {
        uint32 const presence = ctx.real ? HeldPresence(ctx.target) : 0;
        if (presence)
        {
            ReckonPresence(ctx.target, presence);
            SyncCompanions(ctx, presence);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// A rank lost: its holder and its modifier are already off him, so the presence and the hidden auras are set
    /// without it.
    SpellHandlerOutcome<void> TalentRemoved(AuraRemoveContext& ctx)
    {
        if (uint32 const presence = HeldPresence(ctx.target))
        {
            ReckonPresence(ctx.target, presence);
            SyncCompanions(ctx, presence);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    template <size_t N>
    uint32 RegisterTalent(SpellHandlerRegistry& registry, uint32 const (&ranks)[N])
    {
        return RegisterRanks<AuraApplyHook>(registry, ranks, &TalentApplied) +
               RegisterRanks<AuraRemoveHook>(registry, ranks, &TalentRemoved);
    }
}

uint32 DeathKnight::RegisterPresences(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterRanks<AuraApplyHook>(registry, PRESENCES, &PresenceApplied);
    rows += RegisterRanks<AuraRemoveHook>(registry, PRESENCES, &PresenceRemoved);
    rows += RegisterTalent(registry, IMPROVED_BLOOD_PRESENCE);
    rows += RegisterTalent(registry, IMPROVED_FROST_PRESENCE);
    rows += RegisterTalent(registry, IMPROVED_UNHOLY_PRESENCE);
    return rows;
}

DeathKnight::Companions DeathKnight::CompanionsOf(uint32 presence, int32 const (&improvedBlood)[3],
                                                  int32 improvedFrost, int32 improvedUnholy)
{
    Companions beside = {};
    if (presence == BLOOD_PRESENCE)
    {
        beside.taken[1] = improvedBlood[1];
        beside.runeSpeed[0] = improvedBlood[2];
        beside.runeSpeed[1] = -improvedBlood[2];
    }
    else
    {
        beside.taken[0] = -improvedBlood[0];
    }
    if (presence != FROST_PRESENCE)
    {
        beside.power[0] = improvedFrost;
        beside.power[1] = improvedFrost;
    }
    if (presence != UNHOLY_PRESENCE)
    {
        beside.speed[0] = improvedUnholy;
    }
    return beside;
}
