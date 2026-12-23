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

#include "spells/classes/warlock/pets/Felhunter.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    /// Shadow Bite.
    uint32 const SHADOW_BITE[] = { 54049 };

    /// Devour Magic's heal, which a Devour Magic that took an effect casts at the demon.
    uint32 const DEVOUR_MAGIC_HEAL[] = { 19658 };

    /// Glyph of Felhunter, the aura the glyph puts on the warlock.
    uint32 const GLYPH_OF_FELHUNTER = 56249;

    /// The spells whose holders are the owner's damage over time effects on the target, ascending.
    uint32 const DAMAGE_OVER_TIME[] =
    {
        172,    // Corruption
        348,    // Immolate
        603,    // Bane of Doom
        689,    // Drain Life
        980,    // Bane of Agony
        1120,   // Drain Soul
        27243,  // Seed of Corruption
        30108,  // Unstable Affliction
        47960,  // Shadowflame
        85421,  // Burning Embers (Soul Fire's talent effect: no family or skill line)
        89420,  // Drain Life under Soulburn
    };

    /// 54049: Shadow Bite's hit. The whole hit, its base and its spell power share, is multiplied by one plus the
    /// spell's third effect (30 percent) for each of the damage over time effects its demon's owner has on the victim
    /// (Warlock::ShadowBiteFactor), read as the damage is reckoned, before the victim's damage-taken step and the crit.
    SpellHandlerOutcome<void> ShadowBiteDone(DamageDoneContext& ctx)
    {
        uint32 const count = Warlock::OwnDamageOverTimeCount(ctx.victim, ctx.caster.GetOwnerGuid());
        ctx.doneTotalMod *= Warlock::ShadowBiteFactor(count, ctx.spell.CalculateSimpleValue(EFFECT_INDEX_2));
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 19658: the heal's first effect. The demon's spell power takes the heal's coefficient into the value the heal
    /// carries (Warlock::DevourMagicHeal), as the heal rules of a spell with a damage class would, for the heal has
    /// none; the demon's spell power is what its damage takes (UnitCombat::SpellBaseDamageBonusDone), half its owner's.
    SpellHandlerOutcome<void> DevourMagicValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(EFFECT_INDEX_0);
        if (effect)
        {
            int32 const spellPower = ctx.caster.Combat().SpellBaseDamageBonusDone(GetSpellSchoolMask(&ctx.spell));
            ctx.value = Warlock::DevourMagicHeal(ctx.value, effect->EffectBonusCoefficient, spellPower);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 19658: a Devour Magic heal went through. When it healed the demon itself and the warlock holds Glyph of
    /// Felhunter, the demon casts it again at the warlock, triggered by this heal: the same caster, so the same
    /// amount. The second heal's target is the warlock, so it casts nothing again.
    SpellHandlerOutcome<void> DevourMagicHealed(AfterHitContext& ctx)
    {
        Unit* owner = ctx.caster.GetOwner();
        if (owner && ctx.heal &&
            Warlock::DevourMagicHealsOwner(&ctx.target == &ctx.caster, owner->Auras().HasAura(GLYPH_OF_FELHUNTER)))
        {
            ctx.CastTriggered(*owner, ctx.spell.ID);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterFelhunter(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DamageDoneHook>(registry, SHADOW_BITE, &ShadowBiteDone) +
           RegisterRanks<EffectValueHook>(registry, DEVOUR_MAGIC_HEAL, &DevourMagicValue) +
           RegisterRanks<AfterHitHook>(registry, DEVOUR_MAGIC_HEAL, &DevourMagicHealed);
}

uint32 const* Warlock::OwnDamageOverTimeIds()
{
    return DAMAGE_OVER_TIME;
}

std::size_t Warlock::OwnDamageOverTimeIdCount()
{
    return sizeof(DAMAGE_OVER_TIME) / sizeof(DAMAGE_OVER_TIME[0]);
}

uint32 Warlock::OwnDamageOverTimeCount(Unit const& victim, ObjectGuid const& owner)
{
    uint32 count = 0;
    for (uint32 const spellId : DAMAGE_OVER_TIME)
    {
        if (victim.Auras().GetSpellAuraHolder(spellId, owner))
        {
            ++count;
        }
    }
    return count;
}

float Warlock::ShadowBiteFactor(uint32 count, int32 percent)
{
    return percent > 0 ? 1.0f + float(percent) * float(count) / 100.0f : 1.0f;
}

int32 Warlock::DevourMagicHeal(int32 scaled, float coefficient, int32 spellPower)
{
    if (coefficient <= 0.0f || spellPower <= 0)
    {
        return scaled;
    }
    return scaled + int32(float(spellPower) * coefficient);
}

bool Warlock::DevourMagicHealsOwner(bool healedSelf, bool ownerHoldsGlyph)
{
    return healedSelf && ownerHoldsGlyph;
}
