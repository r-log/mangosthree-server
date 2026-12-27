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

#include "spells/classes/hunter/pets/RoarOfSacrifice.h"
#include "combat/DamageInfo.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/Register.h"

namespace
{
    constexpr uint32 ROAR_OF_SACRIFICE = 53480;
    constexpr uint32 ROAR_OF_SACRIFICE_DAMAGE = 67481;

    /// 53480 on the unit hit: that unit passes the share to the pet, as the source of the hit and of its log, whoever
    /// hit him. The hit is made here, not cast, so that it takes no bonus of its source, and it is dealt as damage
    /// over time: it takes no stealth from the source, puts nobody in combat and starts no attack on the pet (the
    /// source of a fall is the hunter himself). A shield on the pet absorbs it and its resistance does not lessen it:
    /// in a retail capture a pet with resistance to every school took twelve shares whole. A share that kills the pet is
    /// the hunter's kill, which gives no experience, honor or kill proc for a pet.
    SpellHandlerOutcome<void> ShareWithThePet(DamageTakenContext& ctx)
    {
        Unit* pet = ctx.aura.Caster();
        SpellEntry const* spell = sSpellStore.LookupEntry(ROAR_OF_SACRIFICE_DAMAGE);
        uint32 const share = Hunter::RoarShare(ctx.damage, ctx.aura.Amount(EFFECT_INDEX_1));
        if (!pet || pet == &ctx.victim || !pet->IsAlive() || !spell || !share)
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        SpellNonMeleeDamage hit(&ctx.victim, pet, spell->ID, GetSpellSchoolMask(spell));
        hit.damage = share;
        pet->Combat().CalculateDamageAbsorbAndResist(&ctx.victim, hit.schoolMask, SPELL_DIRECT_DAMAGE, hit.damage,
                                                     &hit.absorb, &hit.resist, false, false);
        hit.damage -= hit.absorb;
        ctx.victim.Combat().DealDamageMods(pet, hit.damage, &hit.absorb);
        ctx.victim.Combat().SendSpellNonMeleeDamageLog(&hit);
        ctx.victim.Combat().DealDamage(pet, hit.damage, NULL, DOT, hit.schoolMask, spell, false);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RoarShare(uint32 damage, int32 percent)
{
    return percent > 0 ? uint32(uint64(damage) * uint32(percent) / 100) : 0;
}

uint32 Hunter::RegisterRoarOfSacrifice(SpellHandlerRegistry& registry)
{
    return RegisterScript<DamageTakenHook>(registry, ROAR_OF_SACRIFICE, &ShareWithThePet) ? 1 : 0;
}
