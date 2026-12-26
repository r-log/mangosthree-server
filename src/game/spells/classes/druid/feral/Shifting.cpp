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

#include "spells/classes/druid/feral/Shifting.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"

namespace
{
    /// A spell he holds that slows him and that a shift ends; NULL when there is none.
    SpellEntry const* SlowToEnd(Unit const& druid)
    {
        for (auto const& held : druid.Auras().GetSpellAuraHolderMap())
        {
            SpellEntry const* spell = sSpellStore.LookupEntry(held.first);
            if (!spell || !Druid::ShiftEndsSlow(*spell))
            {
                continue;
            }

            AuraHandle const holder(*held.second);
            for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
            {
                SpellEffectEntry const* effect = spell->GetSpellEffect(SpellEffectIndex(i));
                if (effect && effect->EffectAura == SPELL_AURA_MOD_DECREASE_SPEED &&
                    holder.HasEffect(SpellEffectIndex(i)))
                {
                    return spell;
                }
            }
        }
        return NULL;
    }

    void EndMovementImpairing(Unit& druid, ShapeshiftForm form)
    {
        if (Druid::ShiftEndsRoots(form, druid.Auras().HasAura(Druid::DISENTANGLEMENT)))
        {
            druid.Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_ROOT);
        }

        // one spell at a time: a removal changes the holders
        while (SpellEntry const* slow = SlowToEnd(druid))
        {
            druid.Auras().RemoveAurasDueToSpellByCancel(slow->ID);
        }
    }
}

bool Druid::ShiftEndsRoots(ShapeshiftForm form, bool disentanglement)
{
    return disentanglement || form == FORM_MOONKIN;
}

bool Druid::ShiftEndsSlow(SpellEntry const& slow)
{
    uint32 const mechanics = GetAllSpellMechanicMask(&slow);
    if (mechanics & MECHANIC_NOT_REMOVED_BY_SHAPESHIFT)
    {
        return false;
    }

    // some daze spells carry this icon and no dispel type instead of MECHANIC_DAZE; a snare is not one of them
    return !(slow.SpellIconID == 15 && slow.GetDispel() == 0 && (mechanics & (1 << (MECHANIC_SNARE - 1))) == 0);
}

void Druid::ShiftingEntered(AuraApplyContext& ctx, ShapeshiftForm form)
{
    EndMovementImpairing(ctx.target, form);
}

void Druid::ShiftingLeft(AuraRemoveContext& ctx, ShapeshiftForm form)
{
    EndMovementImpairing(ctx.target, form);
}

uint32 Druid::RegisterShifting(SpellHandlerRegistry& /*registry*/)
{
    return 0;
}
