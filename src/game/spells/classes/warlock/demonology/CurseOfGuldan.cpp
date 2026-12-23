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

#include "spells/classes/warlock/demonology/CurseOfGuldan.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The abilities of the warlock's demons the curse's crit reaches: Firebolt, Torment, Whiplash, Lash of Pain, Pursuit,
    /// Legion Strike, Shadow Bite, the Doomguard's Doom Bolt and Felstorm's tick. Their damage class is magic (the
    /// existing dispatch of UnitCombat::IsSpellCrit) except Legion Strike's and Felstorm's, which are melee-class (the melee and
    /// ranged branch's dispatch).
    uint32 const DEMON_ABILITIES[] = { 3110, 3716, 6360, 7814, 30153, 30213, 54049, 85692, 89753 };

    /// Curse of Gul'dan, the area aura Hand of Gul'dan's meteor puts on the enemies within 4 yards.
    uint32 const CURSE_OF_GULDAN = 86000;

    /// The ability's crit chance with the curse: the caster is a creature whose owner is a warlock player and the victim
    /// holds the curse (of any caster), whose first effect's amount is added once.
    SpellHandlerOutcome<void> CurseCrit(CritChanceContext& ctx)
    {
        Unit* owner = ctx.caster.GetOwner();
        bool const demonOfAWarlock = ctx.caster.GetTypeId() == TYPEID_UNIT && owner && owner->GetTypeId() == TYPEID_PLAYER &&
                                     owner->getClass() == CLASS_WARLOCK;
        SpellAuraHolder* curse = ctx.victim.Auras().GetSpellAuraHolder(CURSE_OF_GULDAN);
        int32 const amount = curse ? AuraHandle(*curse).Amount(EFFECT_INDEX_0) : 0;
        ctx.critChance += float(Warlock::CurseOfGuldanBonus(demonOfAWarlock, curse != NULL, amount));
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Warlock::CurseOfGuldanBonus(bool demonOfAWarlock, bool victimHoldsCurse, int32 amount)
{
    return demonOfAWarlock && victimHoldsCurse ? amount : 0;
}

uint32 Warlock::RegisterCurseOfGuldan(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CritChanceHook>(registry, DEMON_ABILITIES, &CurseCrit);
}
