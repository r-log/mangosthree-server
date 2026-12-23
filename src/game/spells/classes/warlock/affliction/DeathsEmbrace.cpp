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

#include "spells/classes/warlock/affliction/DeathsEmbrace.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <utility>

namespace
{
    /// The three ranks of the talent, lowest first.
    uint32 const DEATHS_EMBRACE_RANKS[] = { 47198, 47199, 47200 };

    /// The effects of a rank's spell: the first (a dummy effect over Drain Life) holds the heal, the second (the
    /// class-script aura over the Shadow spells) the damage, the third, on the first rank alone, the percent of health.
    SpellEffectIndex const HEAL_EFFECT = EFFECT_INDEX_0;
    SpellEffectIndex const DAMAGE_EFFECT = EFFECT_INDEX_1;
    SpellEffectIndex const THRESHOLD_EFFECT = EFFECT_INDEX_2;

    /// The Shadow damage spells the second effect's family mask (A 0x00082483, B 0x00059913) names, ascending: Corruption,
    /// Bane of Doom, Shadow Bolt, Bane of Agony, Death Coil, the Succubus's Lash of Pain, Shadowburn, Seed of Corruption,
    /// its detonation (27285), Unstable Affliction, Shadowfury, Shadowflame's hit, Haunt and the Seed's second
    /// detonation row (87385). The mask's bit of word A 0x2000 is Lash of Pain (7814) and "Lash" (86230, a creature's
    /// spell with no skill line); its bit of word B 0x1 is the Siphon Life and Tug Soul of creatures (35195, 50027); no
    /// spell of the client's data carries its bit of word B 0x800 (Drain Life's heal, 89653, holds it as the mask of its
    /// own effect): none of those is cast by a warlock or a demon of his but the Lash of Pain.
    uint32 constexpr DEATHS_EMBRACE_SPELLS[] =
    {
        172,    // Corruption
        603,    // Bane of Doom
        686,    // Shadow Bolt
        980,    // Bane of Agony
        6789,   // Death Coil
        7814,   // Lash of Pain (the Succubus's)
        17877,  // Shadowburn
        27243,  // Seed of Corruption
        27285,  // Seed of Corruption's detonation
        30108,  // Unstable Affliction
        30283,  // Shadowfury
        47897,  // Shadowflame's hit
        48181,  // Haunt
        87385,  // Seed of Corruption, the client's second detonation row
    };

    /// The spell a rank names in the client's data; NULL for rank 0, a rank above the third and a rank the data lacks.
    SpellEntry const* RankSpell(uint32 rank)
    {
        if (rank < 1 || rank > 3)
        {
            return NULL;
        }
        return sSpellStore.LookupEntry(DEATHS_EMBRACE_RANKS[rank - 1]);
    }

    /// The damage-done row of the spell `Spell`. The engine runs a damage-done row for the damage spell and again for
    /// each dummy aura its caster holds, keyed by that aura's spell (UnitCombat::SpellDamageBonusDone), and Bane of
    /// Agony, Seed of Corruption and Haunt apply a dummy aura: a row acts only for the spell it is keyed on, so no
    /// other spell of a warlock that holds one of those auras is raised by it.
    template <uint32 Spell>
    SpellHandlerOutcome<void> DeathsEmbraceDone(DamageDoneContext& ctx)
    {
        if (ctx.spell.ID == Spell)
        {
            Warlock::DeathsEmbraceRaise(ctx.caster, ctx.victim, ctx.doneTotalMod);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Registers the row of each spell of DEATHS_EMBRACE_SPELLS; answers how many were taken.
    template <std::size_t... Index>
    uint32 RegisterAll(SpellHandlerRegistry& registry, std::index_sequence<Index...>)
    {
        return (uint32(RegisterScript<DamageDoneHook>(registry, DEATHS_EMBRACE_SPELLS[Index],
                                                      &DeathsEmbraceDone<DEATHS_EMBRACE_SPELLS[Index]>)) + ...);
    }
}

uint32 Warlock::RegisterDeathsEmbrace(SpellHandlerRegistry& registry)
{
    return RegisterAll(registry, std::make_index_sequence<sizeof(DEATHS_EMBRACE_SPELLS) / sizeof(DEATHS_EMBRACE_SPELLS[0])>());
}

uint32 const* Warlock::DeathsEmbraceSpellIds()
{
    return DEATHS_EMBRACE_SPELLS;
}

std::size_t Warlock::DeathsEmbraceSpellIdCount()
{
    return sizeof(DEATHS_EMBRACE_SPELLS) / sizeof(DEATHS_EMBRACE_SPELLS[0]);
}

uint32 Warlock::DeathsEmbraceRank(Unit const& warlock)
{
    for (uint32 rank = 3; rank >= 1; --rank)
    {
        if (warlock.Auras().HasAura(DEATHS_EMBRACE_RANKS[rank - 1]))
        {
            return rank;
        }
    }
    return 0;
}

bool Warlock::AtOrBelowPercent(uint32 health, uint32 maxHealth, int32 percent)
{
    if (!maxHealth || percent < 0)
    {
        return false;
    }
    return uint64(health) * 100 <= uint64(maxHealth) * uint64(percent);
}

int32 Warlock::DeathsEmbraceThreshold()
{
    SpellEntry const* spell = RankSpell(1);
    return spell ? spell->CalculateSimpleValue(THRESHOLD_EFFECT) : 0;
}

int32 Warlock::DeathsEmbraceDamagePercent(uint32 rank)
{
    SpellEntry const* spell = RankSpell(rank);
    return spell ? spell->CalculateSimpleValue(DAMAGE_EFFECT) : 0;
}

int32 Warlock::DeathsEmbraceHealPercent(uint32 rank)
{
    SpellEntry const* spell = RankSpell(rank);
    return spell ? spell->CalculateSimpleValue(HEAL_EFFECT) : 0;
}

float Warlock::DeathsEmbraceFactor(uint32 rank, uint32 victimHealth, uint32 victimMaxHealth)
{
    int32 const percent = DeathsEmbraceDamagePercent(rank);
    if (percent <= 0 || !AtOrBelowPercent(victimHealth, victimMaxHealth, DeathsEmbraceThreshold()))
    {
        return 1.0f;
    }
    return (100.0f + float(percent)) / 100.0f;
}

int32 Warlock::DeathsEmbraceHealExtra(uint32 rank, uint32 health, uint32 maxHealth)
{
    int32 const percent = DeathsEmbraceHealPercent(rank);
    if (percent <= 0 || !AtOrBelowPercent(health, maxHealth, DeathsEmbraceThreshold()))
    {
        return 0;
    }
    return percent;
}

void Warlock::DeathsEmbraceRaise(Unit const& caster, Unit const& victim, float& doneTotalMod)
{
    Unit const* const owner = caster.GetOwner();
    uint32 const rank = DeathsEmbraceRank(owner ? *owner : caster);
    doneTotalMod *= DeathsEmbraceFactor(rank, victim.GetHealth(), victim.GetMaxHealth());
}
