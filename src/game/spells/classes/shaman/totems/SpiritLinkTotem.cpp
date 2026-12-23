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

#include "spells/classes/shaman/totems/SpiritLinkTotem.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <cstdint>

namespace
{
    /// Spirit Link (98017): the aura the totem holds, which casts the pulse every second; its script word keeps the share
    /// of health the pulse found.
    uint32 const SPIRIT_LINK_AURA = 98017;
    /// Spirit Link (98020): the pulse, a dummy effect on the raid area within 10 yards of the totem.
    uint32 const SPIRIT_LINK_PULSE = 98020;
    /// Spirit Link (98021): the spell the loss and the gain are told as; it is never cast.
    uint32 const SPIRIT_LINK_HEALTH = 98021;

    /// 98020 effect 0's targets: only the living players stay (the user's ruling: players only, the dead never), and the
    /// share of health they hold together goes to the totem's 98017 holder as millionths of the maximum. A totem that
    /// holds no 98017 writes nothing. The list is final.
    SpellHandlerOutcome<void> SpiritLinkTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint64 health = 0;
        uint64 maxHealth = 0;
        for (std::list<Unit*>::iterator i = ctx.targets.begin(); i != ctx.targets.end();)
        {
            Unit* unit = *i;
            if (!unit || unit->GetTypeId() != TYPEID_PLAYER || !unit->IsAlive())
            {
                i = ctx.targets.erase(i);
                continue;
            }
            health += unit->GetHealth();
            maxHealth += unit->GetMaxHealth();
            ++i;
        }
        if (SpellAuraHolder* holder = ctx.caster.Auras().GetSpellAuraHolder(SPIRIT_LINK_AURA))
        {
            AuraHandle(*holder).ScriptWord(EFFECT_INDEX_0) = Shaman::SpiritLinkAverage(health, maxHealth);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 98020 effect 0, once for each player the pulse kept: he is brought to the share the targets row wrote. A player
    /// above it loses the difference as plain nature damage, a player below it gains the difference as a heal; neither
    /// takes a modifier (see SpiritLinkTotem.h). The loss is taken as a health cost is (Spell::TakePower): the health
    /// goes with no attacker, combat, durability roll or kill path, and the 98021 damage log tells the client the health
    /// that went. The effect ends.
    SpellHandlerOutcome<void> SpiritLinkEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellAuraHolder* holder = ctx.caster.Auras().GetSpellAuraHolder(SPIRIT_LINK_AURA);
        SpellEntry const* link = sSpellStore.LookupEntry(SPIRIT_LINK_HEALTH);
        Unit* target = ctx.target;
        if (!holder || !link || !target || !target->IsAlive())
        {
            return SpellHandlerOutcome<void>::Return();
        }
        int64 const delta = Shaman::SpiritLinkDelta(AuraHandle(*holder).ScriptWord(EFFECT_INDEX_0), target->GetHealth(), target->GetMaxHealth());
        if (delta < 0)
        {
            uint32 const loss = uint32(-delta);
            int32 const taken = -target->ModifyHealth(-int32(loss));
            if (taken > 0)
            {
                target->Combat().SendSpellNonMeleeDamageLog(target, SPIRIT_LINK_HEALTH, uint32(taken), SPELL_SCHOOL_MASK_NATURE, 0, 0, false, 0);
            }
        }
        else if (delta > 0)
        {
            ctx.caster.Combat().DealHeal(target, uint32(delta), link);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Shaman::RegisterSpiritLinkTotem(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<SelectTargetsHook>(registry, SPIRIT_LINK_PULSE, &SpiritLinkTargets) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, SPIRIT_LINK_PULSE, &SpiritLinkEffect) ? 1 : 0;
    return rows;
}

int32 Shaman::SpiritLinkAverage(uint64 health, uint64 maxHealth)
{
    if (!maxHealth)
    {
        return 0;
    }
    uint64 const share = health * 1000000u / maxHealth;
    return share > uint64(INT32_MAX) ? INT32_MAX : int32(share);
}

int64 Shaman::SpiritLinkDelta(int32 share, uint64 health, uint64 maxHealth)
{
    if (!maxHealth || share <= 0)
    {
        return 0;
    }
    uint64 goal = maxHealth * uint64(share) / 1000000u;
    if (!goal)
    {
        goal = 1;
    }
    return int64(goal) - int64(health);
}
