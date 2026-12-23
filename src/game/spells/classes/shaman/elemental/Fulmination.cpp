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

#include "spells/classes/shaman/elemental/Fulmination.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    /// Earth Shock: the spell whose hit spends the surplus charges.
    uint32 const EARTH_SHOCK = 8042;

    /// Fulmination, the talent's passive; its first effect holds the charges the shield keeps (3).
    uint32 const FULMINATION = 88766;

    /// Fulmination's hit: Nature damage at the enemy target, with no spell power share of its own.
    uint32 const FULMINATION_HIT = 88767;

    /// Lightning Shield: the aura whose charges are spent; its first effect is the one that triggers the orb.
    uint32 const LIGHTNING_SHIELD = 324;

    /// The orb the shield's aura triggers: the hit one surplus charge is worth.
    uint32 const LIGHTNING_SHIELD_ORB = 26364;

    /// Rolling Thunder, rank 2: its first effect holds the most charges the shield can reach (9).
    uint32 const ROLLING_THUNDER = 88764;

    /// The base points of `spellId`'s first effect in the client's data; 0 when the data lacks it.
    uint32 FirstEffectPoints(uint32 spellId)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        SpellEffectEntry const* effect = spell ? spell->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        return effect && effect->EffectBasePoints > 0 ? uint32(effect->EffectBasePoints) : 0;
    }

    /// One orb: the shield's own hit at the shaman's spell power now, the scaled base of its first effect (the effect's
    /// own points, as a cast passes them) plus its bonus coefficient times his Nature spell power, rounded to the nearest;
    /// 0 when the client's data lacks the spell or the effect.
    int32 OrbOf(Unit& shaman, Unit& target)
    {
        SpellEntry const* orb = sSpellStore.LookupEntry(LIGHTNING_SHIELD_ORB);
        SpellEffectEntry const* effect = orb ? orb->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        if (!effect)
        {
            return 0;
        }
        int32 points = effect->EffectBasePoints;
        int32 const scaledBase = shaman.Combat().CalculateSpellDamage(&target, orb, EFFECT_INDEX_0, &points);
        int32 const power = shaman.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE);
        double const share = power > 0 ? double(effect->EffectBonusCoefficient) * double(power) : 0.0;
        return scaledBase + int32(share + 0.5);
    }

    /// 8042: a hit that leaves a living target while he holds Fulmination and a Lightning Shield with surplus charges
    /// casts Fulmination at the target for the surplus orbs, as a proc of the shield's aura, and leaves the shield its
    /// kept charges. Nothing for a heal, a shaman with no talent or no shield, a target the hit killed, and a shock that
    /// hit himself (a reflected one).
    SpellHandlerOutcome<void> EarthShockHit(AfterHitContext& ctx)
    {
        typedef SpellHandlerOutcome<void> Outcome;
        Unit& shaman = ctx.caster;
        if (ctx.heal || &ctx.target == &shaman || !ctx.target.IsAlive() || !shaman.Auras().GetSpellAuraHolder(FULMINATION))
        {
            return Outcome::Continue();
        }
        SpellAuraHolder* shield = shaman.Auras().GetSpellAuraHolder(LIGHTNING_SHIELD);
        if (!shield)
        {
            return Outcome::Continue();
        }
        uint32 const charges = AuraHandle(*shield).Charges();
        uint32 const surplus = Shaman::FulminationSurplus(charges, FirstEffectPoints(FULMINATION), FirstEffectPoints(ROLLING_THUNDER));
        int32 const amount = Shaman::FulminationDamage(surplus, OrbOf(shaman, ctx.target));
        if (!amount)
        {
            return Outcome::Continue();
        }
        int32 const points[MAX_EFFECT_INDEX] = { amount, 0, 0 };
        if (ctx.CastTriggeredByAura(ctx.target, FULMINATION_HIT, LIGHTNING_SHIELD, EFFECT_INDEX_0, points))
        {
            // the cast is over: the shield is looked up again and left what it keeps
            if (SpellAuraHolder* kept = shaman.Auras().GetSpellAuraHolder(LIGHTNING_SHIELD))
            {
                AuraHandle(*kept).SetCharges(charges - surplus);
            }
        }
        return Outcome::Continue();
    }
}

uint32 Shaman::RegisterFulmination(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterHitHook>(registry, EARTH_SHOCK, &EarthShockHit) ? 1 : 0;
}

uint32 Shaman::FulminationSurplus(uint32 charges, uint32 kept, uint32 most)
{
    if (!kept || most <= kept || charges <= kept)
    {
        return 0;
    }
    uint32 const spare = charges - kept;
    uint32 const cap = most - kept;
    return spare < cap ? spare : cap;
}

int32 Shaman::FulminationDamage(uint32 surplus, int32 orb)
{
    if (!surplus || orb <= 0)
    {
        return 0;
    }
    int64 const total = int64(surplus) * int64(orb);
    return total >= int64(INT32_MAX) ? INT32_MAX : int32(total);
}
