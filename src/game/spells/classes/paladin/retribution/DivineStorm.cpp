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

#include "spells/classes/paladin/retribution/DivineStorm.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <algorithm>
#include <cstdint>
#include <limits>

namespace
{
    /// Divine Storm: an instant weapon attack on the enemies around the caster, with a dummy effect holding the heal's
    /// percent and an energize effect for the caster.
    uint32 const DIVINE_STORM = 53385;

    /// The heal's trigger: a dummy aimed at the raid around the caster, cast once for each enemy the hit damaged.
    uint32 const DIVINE_STORM_HEALS = 54171;

    /// The heal itself: aimed at one ally, cast by the trigger's dummy for each member it keeps.
    uint32 const DIVINE_STORM_HEAL = 54172;

    /// "will grant a charge of Holy Power if it hits 4 or more targets" (53385's text): the fewest enemies the cast
    /// landed on that give the charge. The client data holds the number in the text alone.
    uint32 const HOLY_POWER_ENEMIES = 4;

    /// "heals up to 3 party or raid members" (53385's text): the most members of the caster's raid or party the heal
    /// reaches. The client data holds the number in the text alone.
    uint32 const HEALED_MEMBERS = 3;

    /// 53385 on the caster's own hit: its first effect, the energize of 1 Holy Power, is taken off, so that a cast
    /// that lands on fewer than 4 enemies gives none; the cast's end gives it when it landed on enough. The effect is
    /// the caster's alone (it aims at the caster), so no enemy's hit carries it.
    SpellHandlerOutcome<void> DivineStormPreHit(PreHitContext& ctx)
    {
        if (&ctx.target == &ctx.caster)
        {
            ctx.SkipEffect(EFFECT_INDEX_0);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 53385 at the cast's end: when the cast landed on enough enemies (AfterCastContext::enemiesHit counts the hits
    /// with no miss, dodge, parry or immunity), the caster is energized by the first effect's value, 1 Holy Power,
    /// with the energize log of the spell as the effect gave it. Then the roll of Divine Purpose, once for a cast that
    /// landed on an enemy, whatever the number of them.
    SpellHandlerOutcome<void> DivineStormAfterCast(AfterCastContext& ctx)
    {
        if (Paladin::DivineStormGivesHolyPower(ctx.enemiesHit))
        {
            int32 const points = ctx.caster.Combat().CalculateSpellDamage(&ctx.caster, &ctx.spell, EFFECT_INDEX_0, NULL);
            if (points > 0)
            {
                ctx.caster.Combat().EnergizeBySpell(&ctx.caster, ctx.spell.ID, uint32(points), POWER_HOLY_POWER);
            }
        }
        Paladin::RollDivinePurpose(ctx, true);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 53385 after the hit on an enemy that took damage: the heal's trigger is cast at the caster, its first effect's
    /// base points the heal this enemy's hit sends (the second effect's percent of the damage dealt and the part an
    /// absorb took). A heal, the caster's own hit (it deals nothing) and a hit that dealt and lost nothing cast
    /// nothing; a share below 1 is no heal and casts nothing.
    SpellHandlerOutcome<void> DivineStormAfterHit(AfterHitContext& ctx)
    {
        if (ctx.heal || &ctx.target == &ctx.caster || ctx.amount + ctx.absorbed == 0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const percent = ctx.caster.Combat().CalculateSpellDamage(&ctx.target, &ctx.spell, EFFECT_INDEX_1, NULL);
        int32 const heal = Paladin::DivineStormHeal(ctx.amount, ctx.absorbed, percent);
        if (heal > 0)
        {
            int32 const basePoints[MAX_EFFECT_INDEX] = { heal, 0, 0 };
            ctx.CastTriggered(ctx.caster, DIVINE_STORM_HEALS, basePoints);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 54171 effect 0, at its raid target mode: the units the engine's fill found give way to the engine's pick of the
    /// most injured members of the caster's raid or party with their pets (SelectTargetsContext::
    /// RaidOrPartyByHealthWithPets: the living ones of the lowest health percent first, the caster among them), up to
    /// the count the text names, and their count is the cast's word, which the dummy row divides the heal by.
    SpellHandlerOutcome<void> DivineStormTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.RaidOrPartyByHealthWithPets(HEALED_MEMBERS);
            ctx.SetCastWord(int32(ctx.targets.size()));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 54171 effect 0, once for each member kept: the value is the heal one enemy's hit sends (the base points the
    /// after-hit row gave), and the member is healed by 54172 for its part, the value divided by the members kept (the
    /// cast's word). The effect is the whole of the spell, so the row answers it handled.
    SpellHandlerOutcome<void> DivineStormHealDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const share = Paladin::DivineStormShare(ctx.value, ctx.word);
        if (ctx.target && share > 0)
        {
            int32 const basePoints[MAX_EFFECT_INDEX] = { share, 0, 0 };
            ctx.CastTriggered(*ctx.target, DIVINE_STORM_HEAL, basePoints);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Paladin::RegisterDivineStorm(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<PreHitHook>(registry, DIVINE_STORM, &DivineStormPreHit) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, DIVINE_STORM, &DivineStormAfterCast) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, DIVINE_STORM, &DivineStormAfterHit) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, DIVINE_STORM_HEALS, &DivineStormTargets) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, DIVINE_STORM_HEALS, &DivineStormHealDummy) ? 1 : 0;
    return rows;
}

bool Paladin::DivineStormGivesHolyPower(uint32 enemiesHit)
{
    return enemiesHit >= HOLY_POWER_ENEMIES;
}

int32 Paladin::DivineStormHeal(uint32 damage, uint32 absorbed, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    int64_t const heal = (int64_t(damage) + int64_t(absorbed)) * int64_t(percent) / 100;
    return int32(std::min<int64_t>(heal, std::numeric_limits<int32_t>::max()));
}

int32 Paladin::DivineStormShare(int32 heal, int32 members)
{
    return heal > 0 ? heal / std::max(members, 1) : 0;
}
