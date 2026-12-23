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

#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/ArcaneBlast.h"
#include "spells/classes/mage/arcane/ArcaneShared.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellScriptQueries.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "Log/Log.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitCasting.h"

#include <algorithm>
#include <iterator>

namespace
{
    uint32 const ARCANE_EXPLOSION = 1449;

    /// 36032: Arcane Blast's buff: the engine's proc handling, which spends the buff's one charge and so removes it, is
    /// reached only at the end of the mage's own cast of an Arcane damage spell other than Arcane Blast and Arcane
    /// Explosion (Mage::ArcaneBlastBuffEnds). Every other event is dropped: the end of an Arcane Blast or Arcane
    /// Explosion cast, where the engine lets a modifier aura with charges spend one, a triggered spell's and any hit.
    /// A cast is his own when it stands in one of his current spell slots, where no triggered cast goes.
    SpellHandlerOutcome<bool> ArcaneBlastBuffCheckProc(CheckProcContext& ctx)
    {
        SpellEntry const* const spell = ctx.procSpell;
        if (spell && Mage::ArcaneBlastBuffEnds(spell->ID, spell->SchoolMask, Mage::DealsOrTriggersDamage(*spell),
                                               (ctx.procEx & PROC_EX_CAST_END) != 0,
                                               ctx.owner.Casting().FindCurrentSpellBySpellId(spell->ID) != NULL))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }

    uint32 const ARCANE_BLAST_BUFF[] = { 36032 };
}

bool Mage::ArcaneBlastBuffEnds(uint32 spellId, uint32 schoolMask, bool dealsDamage, bool castEnd, bool ownCast)
{
    return castEnd && ownCast && dealsDamage && (schoolMask & SPELL_SCHOOL_MASK_ARCANE) != 0 &&
           spellId != ARCANE_BLAST && spellId != ARCANE_EXPLOSION;
}

bool Mage::DealsOrTriggersDamage(SpellEntry const& spell)
{
    if (Spells::DealsDamage(spell))
    {
        return true;
    }
    for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* const effect = spell.GetSpellEffect(SpellEffectIndex(i));
        if (!effect || !effect->EffectTriggerSpell)
        {
            continue;
        }
        SpellEntry const* const triggered = sSpellStore.LookupEntry(effect->EffectTriggerSpell);
        if (triggered && Spells::DealsDamage(*triggered))
        {
            return true;
        }
    }
    return false;
}

namespace Mage
{
    uint32 RegisterArcaneBlast(SpellHandlerRegistry& registry)
    {
        return RegisterRanks<CheckProcHook>(registry, ARCANE_BLAST_BUFF, &ArcaneBlastBuffCheckProc);
    }
}
