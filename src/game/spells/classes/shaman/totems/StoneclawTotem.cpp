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

#include "spells/classes/shaman/totems/StoneclawTotem.h"
#include "entities/creature/Totem.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Stoneclaw Totem's second spell, which the totem casts at itself when it is summoned (creature_template_spells of
    /// 3579): effect 0 is a script effect at the totem's master, its value the shield (scaling class -1, coefficient
    /// 9.353); effect 1 is a dummy aura of the totem.
    uint32 const STONECLAW_TOTEM_SHIELD = 55328;
    /// The absorb of Stoneclaw Totem (a school absorb of every school, 15 s): its own 450 is replaced by the shield.
    uint32 const STONECLAW_ABSORB = 55277;
    /// Glyph of Stoneclaw Totem: a dummy aura of the shaman, effect 0 the times (4) the shield is on him.
    uint32 const GLYPH_OF_STONECLAW_TOTEM = 63298;

    /// 55328 effect 0: the Stoneclaw Totem shields each totem of its owner in the other three slots with 55277 for the
    /// effect's value (the totem is the caster of each absorb), and the owner himself under the glyph for the glyph's
    /// times that value (Shaman::StoneclawGlyphShield). Return(): the effect is the script's.
    SpellHandlerOutcome<void> StoneclawShield(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit* owner = ctx.caster.GetOwner();
        if (!owner || ctx.value <= 0)
        {
            return SpellHandlerOutcome<void>::Return();
        }
        uint32 ownSlot = MAX_TOTEM_SLOT;
        for (uint32 slot = 0; slot < MAX_TOTEM_SLOT; ++slot)
        {
            if (owner->GetTotemGuid(TotemSlot(slot)) == ctx.caster.GetObjectGuid())
            {
                ownSlot = slot;
            }
        }
        int32 const shield[MAX_EFFECT_INDEX] = { ctx.value, 0, 0 };
        for (uint32 slot : Shaman::StoneclawShieldedSlots(ownSlot))
        {
            if (Totem* totem = owner->GetTotem(TotemSlot(slot)))
            {
                ctx.CastTriggered(*totem, STONECLAW_ABSORB, shield);
            }
        }
        if (SpellAuraHolder* glyph = owner->Auras().GetSpellAuraHolder(GLYPH_OF_STONECLAW_TOTEM))
        {
            int32 const glyphShield[MAX_EFFECT_INDEX] = { Shaman::StoneclawGlyphShield(ctx.value, AuraHandle(*glyph).Amount(EFFECT_INDEX_0)), 0, 0 };
            ctx.CastTriggered(*owner, STONECLAW_ABSORB, glyphShield);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Shaman::RegisterStoneclawTotem(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, STONECLAW_TOTEM_SHIELD, &StoneclawShield) ? 1 : 0;
}

std::vector<uint32> Shaman::StoneclawShieldedSlots(uint32 ownSlot)
{
    std::vector<uint32> slots;
    for (uint32 slot = 0; slot < MAX_TOTEM_SLOT; ++slot)
    {
        if (slot != ownSlot)
        {
            slots.push_back(slot);
        }
    }
    return slots;
}

int32 Shaman::StoneclawGlyphShield(int32 shield, int32 times)
{
    if (shield <= 0 || times <= 0)
    {
        return 0;
    }
    int64_t const total = int64_t(shield) * int64_t(times);
    return total > INT32_MAX ? INT32_MAX : int32(total);
}
