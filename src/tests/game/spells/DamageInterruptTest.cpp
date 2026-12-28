/**
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

/// What damage takes off: the interrupt flags (Spells::InterruptedByDamage) and the one predicate for an aura damage
/// breaks (Spells::BreaksOnDamage).

#include "support/TestHarness.h"

#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/SpellScriptQueries.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/AuraRuleTables.h"

TEST(DamageInterrupt_ADirectDamageFlagIsNotBrokenByATick)
{
    uint32 const hit = PROC_FLAG_TAKEN_ANY_DAMAGE | PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT;
    uint32 const tick = PROC_FLAG_TAKEN_ANY_DAMAGE | PROC_FLAG_ON_TAKE_PERIODIC;
    CHECK(Spells::InterruptedByDamage(AURA_INTERRUPT_FLAG_DIRECT_DAMAGE, hit));
    CHECK(!Spells::InterruptedByDamage(AURA_INTERRUPT_FLAG_DIRECT_DAMAGE, tick));
    CHECK(Spells::InterruptedByDamage(AURA_INTERRUPT_FLAG_DAMAGE, tick));
    CHECK(!Spells::InterruptedByDamage(0, hit));
}

TEST(DamageInterrupt_TheSecondDamageFlagBreaksAnAuraThatProcsOnDamage)
{
    static ServerSpell spell;
    static SpellAuraOptionsEntry options;
    static SpellInterruptsEntry interrupts;
    uint32 const id = 990301;
    options.ProcTypeMask = PROC_FLAG_TAKEN_ANY_DAMAGE;
    interrupts.AuraInterruptFlags_0 = AURA_INTERRUPT_FLAG_DAMAGE2;
    sSpellAuraOptionsStore.SetEntry(id, &options);
    sSpellInterruptsStore.SetEntry(id, &interrupts);
    SpellEntry& row = spell.Entry();
    row.ID = id;
    row.AuraOptionsID = id;
    row.InterruptsID = id;
    spell.effect.SpellID = id;
    spell.effect.EffectIndex = EFFECT_INDEX_0;
    spell.effect.EffectAura = SPELL_AURA_DUMMY;
    AddSpellEffectEntry(&spell.effect);
    CHECK(Spells::BreaksOnDamage(row));
}
