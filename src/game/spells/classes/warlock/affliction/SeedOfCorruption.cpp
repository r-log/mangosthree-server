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

#include "spells/classes/warlock/affliction/SeedOfCorruption.h"
#include "spells/classes/warlock/demonology/Soulburn.h"
#include "spells/data/SpellMgr.h"
#include "entities/Unit.h"
#include "DBCStores.h"

#include <list>

namespace
{
    /// Seed of Corruption.
    uint32 const SEED_OF_CORRUPTION[] = { 27243 };

    /// Soulburn: Seed of Corruption, the spell a warlock knows once Soulburn may be used on his Seeds, and Soulburn.
    uint32 const SOULBURN_SEED = 86664;
    uint32 const SOULBURN = 74434;

    /// Soulburn Dummy, the client's hidden self aura with no duration that marks the warlock who spent Soulburn on a Seed.
    uint32 const SOULBURN_MARK = 93313;

    /// Soul Shard: an energize of one Soul Shard at its caster.
    uint32 const SOUL_SHARD = 87388;

    /// Corruption, the spell the detonation spreads, and the detonation's damage, whose first effect's radius is the
    /// spread's.
    uint32 const CORRUPTION = 172;
    uint32 const SEED_DETONATION = 27285;

    /// The yards within which the detonation (27285) strikes around the seeded unit: its first effect's radius in the
    /// client's data (15); 0 when the store lacks the spell or the effect.
    float DetonationRadius()
    {
        SpellEntry const* detonation = sSpellStore.LookupEntry(SEED_DETONATION);
        SpellEffectEntry const* effect = detonation ? detonation->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        return effect ? GetSpellRadius(sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex())) : 0.0f;
    }

    /// 27243: a Seed of Corruption begins. A warlock who knows 86664 and holds Soulburn (Warlock::SoulburnSeedArmed)
    /// uses Soulburn up (Warlock::ConsumeSoulburn, as Soul Fire and the summons do as they begin) and casts the mark
    /// (93313) at himself, triggered. A Seed that is interrupted or does not land has paid: the mark stays until one of
    /// his Seeds detonates. A triggered Seed (a cast no client began) does not reach this row.
    SpellHandlerOutcome<void> SeedBegins(CastStartContext& ctx)
    {
        if (Warlock::SoulburnSeedArmed(ctx.caster.HasSpell(SOULBURN_SEED), ctx.caster.HasAura(SOULBURN)))
        {
            Warlock::ConsumeSoulburn(ctx.caster);
            ctx.CastTriggered(ctx.caster, SOULBURN_MARK);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 27243: a Seed of Corruption leaves its target. When that is the detonation's removal and the Seed's caster holds
    /// the mark (Warlock::SeedDetonationPays), the mark comes off him first (so that nothing the casts below remove can
    /// pay him twice), then he casts the refund (87388) at himself and, triggered, his own Corruption at each enemy
    /// within the detonation's radius of the seeded unit, that unit among them when it qualifies
    /// (AuraRemoveContext::EnemiesAround: the area fill's rule, not the detonation's own hit list). The engine casts the
    /// detonation's damage after this removal returns, so the Corruptions land before it. Nothing for any other removal.
    SpellHandlerOutcome<void> SeedEnds(AuraRemoveContext& ctx)
    {
        Unit* const warlock = ctx.caster;
        if (!Warlock::SeedDetonationPays(ctx.mode, warlock && warlock->HasAura(SOULBURN_MARK), warlock != NULL))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        warlock->RemoveAurasDueToSpell(SOULBURN_MARK);
        ctx.CastTriggeredFrom(*warlock, *warlock, SOUL_SHARD);
        std::list<Unit*> enemies;
        ctx.EnemiesAround(ctx.target, DetonationRadius(), enemies);
        for (Unit* enemy : enemies)
        {
            ctx.CastTriggeredFrom(*warlock, *enemy, CORRUPTION);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterSeedOfCorruption(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CastStartHook>(registry, SEED_OF_CORRUPTION, &SeedBegins) +
           RegisterRanks<AuraRemoveHook>(registry, SEED_OF_CORRUPTION, &SeedEnds);
}

bool Warlock::SoulburnSeedArmed(bool knowsSoulburnSeed, bool holdsSoulburn)
{
    return knowsSoulburnSeed && holdsSoulburn;
}

bool Warlock::SeedDetonationPays(AuraRemoveMode mode, bool casterHoldsMark, bool casterFound)
{
    return mode == AURA_REMOVE_BY_DEFAULT && casterFound && casterHoldsMark;
}
