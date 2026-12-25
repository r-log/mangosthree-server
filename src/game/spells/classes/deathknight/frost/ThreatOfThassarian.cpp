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

#include "spells/classes/deathknight/frost/ThreatOfThassarian.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "entities/item/Item.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const STRIKES[] = { 45462, 45902, 49020, 49143, 49998, 56815 };  ///< the strikes with an off-hand spell
    uint32 const OFF_HAND_STRIKES[] = { 66188, 66196, 66198, 66215, 66216, 66217 };

    /// Whether the weapon in `hand` of the caster is usable and fits `requirement`, the talent's own (one-handed
    /// weapons).
    bool HandFits(Unit const& caster, WeaponAttackType hand, SpellEntry const& requirement)
    {
        Item const* weapon = caster.GetWeaponForAttack(hand, true, true);
        return weapon && weapon->IsFitToSpellRequirements(&requirement);
    }

    /// The six strikes as they go off, at the launch step: with a rank, a living target other than himself (a strike
    /// at his own selection reaches this step) and a fitting weapon in each hand, the rank's chance casts the
    /// off-hand spell at the target by the talent's aura. The main hand's hit comes after.
    SpellHandlerOutcome<void> StrikeWithBothHands(LaunchContext& ctx)
    {
        uint32 const rank = DeathKnight::HeldRank(ctx.caster, { 66192, 66191, 65661 });
        if (!rank || !ctx.target || ctx.target == &ctx.caster || !ctx.target->IsAlive())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellEntry const* requirement = sSpellStore.LookupEntry(rank);
        if (!requirement || !HandFits(ctx.caster, BASE_ATTACK, *requirement) ||
            !HandFits(ctx.caster, OFF_ATTACK, *requirement))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const chance = DeathKnight::HeldRankAmount(ctx.caster, { rank }, EFFECT_INDEX_0);
        if (Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), rank, float(chance)))
        {
            ctx.CastTriggeredByAura(*ctx.target, DeathKnight::OffHandStrikeOf(ctx.spell.ID), rank, EFFECT_INDEX_0);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The off-hand spells' fixed part (effect 0), which the weapon damage rule multiplies by the off hand's percent:
    /// the client's row is already half the main hand's, so it is doubled here (assumed). The same for the attack power
    /// part, which only Rune Strike's 66217 has (0.05 to the main hand's 0.1): the rule adds it once, and it is given
    /// here once more. Nerves of Cold Steel's percent still counts.
    SpellHandlerOutcome<void> OffHandFixedPart(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value = DeathKnight::OffHandFixedValue(ctx.value) +
                        ctx.caster.Combat().SpellBonusWithCoeffs(&ctx.spell, 0, 0, 0, SPELL_DIRECT_DAMAGE, true,
                                                                 SPELL_BONUS_KIND_DAMAGE);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterThreatOfThassarian(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<LaunchHook>(registry, STRIKES, &StrikeWithBothHands);
    rows += RegisterRanks<EffectValueHook>(registry, OFF_HAND_STRIKES, &OffHandFixedPart);
    return rows;
}

uint32 DeathKnight::OffHandStrikeOf(uint32 strike)
{
    switch (strike)
    {
        case 45462:             // Plague Strike
            return 66216;
        case 45902:             // Blood Strike
            return 66215;
        case 49020:             // Obliterate
            return 66198;
        case 49143:             // Frost Strike
            return 66196;
        case 49998:             // Death Strike
            return 66188;
        case 56815:             // Rune Strike
            return 66217;
        default:
            return 0;
    }
}

int32 DeathKnight::OffHandFixedValue(int32 value)
{
    return value * 2;
}
