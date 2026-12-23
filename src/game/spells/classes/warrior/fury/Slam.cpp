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

#include "spells/classes/warrior/fury/Slam.h"
#include "entities/unit/Unit.h"
#include "entities/item/Item.h"
#include "spells/pipeline/Spell.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"

namespace
{
    /// Whether the weapon in `hand` of the caster fits `requirement`, Single-Minded Fury's own (its weapon class and
    /// the subclasses it takes), and is usable: the test the passive's modifier takes for the weapon of a swing.
    bool HandFits(Unit const& caster, WeaponAttackType hand, SpellEntry const& requirement)
    {
        Item const* weapon = caster.GetWeaponForAttack(hand, true, true);
        return weapon && weapon->IsFitToSpellRequirements(&requirement);
    }

    /// Whether the cast the caster has under way is a Slam that Bloodsurge made instant (Warrior::SlamUsedBloodsurge):
    /// the cast's own cast end has already spent the buff when the dummy effect runs, so the cast's record is read, not
    /// the buff. False when he has no cast under way.
    bool CastUsedBloodsurge(Unit const& caster)
    {
        Spell const* cast = caster.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
        return cast && cast->m_spellInfo && Warrior::SlamUsedBloodsurge(cast->m_spellInfo->ID, cast->GetCastTime());
    }

    /// 1464 (Slam), its first effect, the dummy effect at the target: the caster casts the hit at the target with the
    /// dummy's value as the hit's first effect, triggered (50782; 50783 when Bloodsurge made the cast instant), and
    /// with Single-Minded Fury and a fitting weapon in each hand the off-hand hit after it (81101; 97992 under
    /// Bloodsurge), with the same points; the effect ends, with no target as with one. Bloodsurge and the hands are
    /// read once, before the first hit.
    SpellHandlerOutcome<void> SlamDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target)
        {
            bool const bloodsurge = CastUsedBloodsurge(ctx.caster);
            bool bothHands = false;
            if (ctx.caster.Auras().HasAura(Warrior::SINGLE_MINDED_FURY))
            {
                SpellEntry const* requirement = sSpellStore.LookupEntry(Warrior::SINGLE_MINDED_FURY);
                bothHands = requirement &&
                            Warrior::SlamStrikesWithBothHands(true, HandFits(ctx.caster, BASE_ATTACK, *requirement),
                                                              HandFits(ctx.caster, OFF_ATTACK, *requirement));
            }
            int32 const points[MAX_EFFECT_INDEX] = { ctx.value, 0, 0 };
            ctx.CastTriggered(*ctx.target, Warrior::SlamHitFor(bloodsurge), points);
            if (bothHands)
            {
                ctx.CastTriggered(*ctx.target, Warrior::SlamOffHitFor(bloodsurge), points);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warrior::RegisterSlam(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, SLAM, &SlamDummy);
}

uint32 Warrior::SlamHitFor(bool bloodsurge)
{
    return bloodsurge ? SLAM_HIT_BLOODSURGE : SLAM_HIT;
}

uint32 Warrior::SlamOffHitFor(bool bloodsurge)
{
    return bloodsurge ? SLAM_OFF_HIT_BLOODSURGE : SLAM_OFF_HIT;
}

bool Warrior::SlamStrikesWithBothHands(bool singleMindedFury, bool mainHandFits, bool offHandFits)
{
    return singleMindedFury && mainHandFits && offHandFits;
}

bool Warrior::SlamUsedBloodsurge(uint32 castSpellId, int32 castTimeMs)
{
    return castSpellId == SLAM && castTimeMs == 0;
}
