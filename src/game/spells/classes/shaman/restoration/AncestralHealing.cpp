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

#include "spells/classes/shaman/restoration/AncestralHealing.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>
#include <cstdint>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Ancestral Healing, ranks 1 and 2: effect 0 triggers Fortitude, effect 1 holds the percent Vigor takes of a heal.
    uint32 const ANCESTRAL_HEALING_RANKS[] = { 16176, 16235 };
    /// Ancestral Vigor: the ally's maximum health up, 15 s; its one effect holds the amount the proc gives it.
    uint32 const ANCESTRAL_VIGOR = 105284;
    /// The most of the ally's maximum health Vigor gives, in percent: the talent's text, "up to a maximum of 10% of
    /// their health".
    uint32 const VIGOR_CAP_PERCENT = 10;

    /// The amount of the Vigor `victim` holds of `caster`'s; 0 for none.
    int32 HeldVigor(Unit const& caster, Unit const& victim)
    {
        SpellAuraHolder* holder = victim.Auras().GetSpellAuraHolder(ANCESTRAL_VIGOR, caster.GetObjectGuid());
        return holder ? AuraHandle(*holder).Amount(EFFECT_INDEX_0) : 0;
    }

    /// 16176, 16235: effect 0 casts the ally's Fortitude (the spell the effect names) when the heal critted; effect 1
    /// casts Vigor for a heal that is not a proc's. Everything else is a failed proc: the engine's own trigger would
    /// give Fortitude on every hit.
    ProcOutcome AncestralHealingProc(OnProcContext& ctx)
    {
        if (!ctx.victim || !ctx.victim->IsAlive() || !ctx.procSpell)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(EFFECT_INDEX_0);
            if (!effect || !effect->EffectTriggerSpell || !(ctx.procEx & PROC_EX_CRITICAL_HIT))
            {
                return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
            }
            ctx.CastTriggered(*ctx.victim, effect->EffectTriggerSpell);
            return ProcOutcome::Return(SPELL_AURA_PROC_OK);
        }
        if (ctx.effIndex == EFFECT_INDEX_1)
        {
            int32 const amount = Shaman::AncestralVigorAmount(ctx.triggerAmount, ctx.damage, ctx.victim->GetMaxHealth(),
                                                              HeldVigor(ctx.caster, *ctx.victim));
            // a hit that healed nothing (Unleash Life's self-buff hit) is no heal: it would refresh a Vigor held
            if (!ctx.damage || !Shaman::AncestralHealingVigorHeal(ctx.procSpell->ID) || amount <= 0)
            {
                return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
            }
            int32 const points[MAX_EFFECT_INDEX] = { amount, 0, 0 };
            ctx.CastTriggered(*ctx.victim, ANCESTRAL_VIGOR, points);
            return ProcOutcome::Return(SPELL_AURA_PROC_OK);
        }
        return ProcOutcome::Continue();
    }
}

uint32 Shaman::RegisterAncestralHealing(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, ANCESTRAL_HEALING_RANKS, &AncestralHealingProc);
}

int32 Shaman::AncestralVigorAmount(int32 rankPercent, uint32 heal, uint32 maxHealth, int32 current)
{
    int64_t const share = rankPercent > 0 ? int64_t(heal) * rankPercent / 100 : 0;
    int64_t const cap = int64_t(maxHealth) * VIGOR_CAP_PERCENT / 100;
    int64_t const added = std::min(share, cap);
    // a heal adds its share to the Vigor held, up to the cap: the retail 4.3.4 sniff (build 15595) shows 19 of 19 steps
    // adding 10.0% of the heal onto the amount already there
    int64_t const kept = std::min(added + (current > 0 ? current : 0), cap);
    return kept > INT32_MAX ? INT32_MAX : int32(kept);
}

bool Shaman::AncestralHealingVigorHeal(uint32 spellId)
{
    switch (spellId)
    {
        case 379:       // Earth Shield's heal
        case 51945:     // Earthliving Weapon's heal
        case 52752:     // Ancestral Awakening's heal
        case 52042:     // Healing Stream Totem's heal
        case 5672:      // Healing Stream Totem's aura
        case 86958:     // Cleansing Waters, rank 2
        case 86961:     // Cleansing Waters, rank 1
            return false;
        default:
            return true;
    }
}
