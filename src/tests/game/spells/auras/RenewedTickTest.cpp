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

/// The tick timer of an aura that ticks at its apply and takes over the running tick of the one it replaces. The aura
/// is made of no type, so a tick does nothing but count.

#include "support/TestHarness.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "spells/auras/SpellAuras.h"

namespace
{
    const uint32 kRenewedDotSpell = 94249;      // a damage over time of 2 s with a tick every 1 s, as Explosive Shot is

    // A creature with its update fields allocated and no world, map, template or AI.
    class UnplacedCreature : public Creature
    {
        public:
            UnplacedCreature()
            {
                _InitValues();
            }

            // Unit::CleanupsBeforeDelete tears down an in-world unit only while the update fields exist.
            ~UnplacedCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    // Puts the damage over time into the spell, effect and duration stores once: 2 s and 1 s a tick.
    SpellEntry const* StoreRenewedDot()
    {
        static ServerSpell spell;
        static SpellDurationEntry duration;
        if (spell.Entry().ID != kRenewedDotSpell)
        {
            duration.ID = kRenewedDotSpell;
            duration.Duration[0] = 2000;
            duration.Duration[1] = 0;
            duration.Duration[2] = 2000;
            sSpellDurationStore.SetEntry(kRenewedDotSpell, &duration);
            spell.Entry().ID = kRenewedDotSpell;
            spell.Entry().DurationIndex = kRenewedDotSpell;
            spell.effect.SpellID = kRenewedDotSpell;
            spell.effect.EffectIndex = EFFECT_INDEX_0;
            spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
            spell.effect.EffectAura = SPELL_AURA_PERIODIC_DAMAGE;
            spell.effect.EffectAuraPeriod = 1000;
            spell.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            sSpellStore.SetEntry(kRenewedDotSpell, &spell.Entry());
            AddSpellEffectEntry(&spell.effect);
        }
        return &spell.Entry();
    }
}

TEST(SpellAuras_ARenewedAuraThatTicksAtItsApplyKeepsThatTickAndTheCarriedOne)
{
    // 2 s and 1 s a tick, 858 ms carried over, so 2858 ms whole: the tick at the apply, then ticks at 858, 1858 and
    // 2858, the three the count knows.
    SpellEntry const* spell = StoreRenewedDot();
    UnplacedCreature unit;
    SpellAuraHolder* holder = new SpellAuraHolder(spell, &unit, NULL, NULL, NULL);
    int32 basePoints = 500;
    holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &basePoints, holder, &unit), EFFECT_INDEX_0);
    holder->SetAuraMaxDuration(2858);
    holder->SetAuraDuration(2858);
    Aura* dot = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);
    dot->SetPeriodic(true);
    dot->SetModifier(SPELL_AURA_NONE, 500, 1000, 0);
    dot->CarryTickTimer(858, true);
    CHECK_EQ(dot->GetAuraMaxTicks(), uint32(3));
    CHECK_EQ(dot->GetPeriodicTimer(), int32(0));

    dot->UpdateAura(1);
    CHECK_EQ(dot->GetAuraTicks(), uint32(0));
    CHECK_EQ(dot->GetPeriodicTimer(), int32(857));
    dot->UpdateAura(856);
    CHECK_EQ(dot->GetAuraTicks(), uint32(0));
    dot->UpdateAura(1);
    CHECK_EQ(dot->GetAuraTicks(), uint32(1));
    dot->UpdateAura(1000);
    dot->UpdateAura(1000);
    CHECK_EQ(dot->GetAuraTicks(), uint32(3));

    // Without the flag the carried tick is the only one that is due.
    dot->CarryTickTimer(858);
    CHECK_EQ(dot->GetPeriodicTimer(), int32(858));

    // A load takes the tick at the apply of a carried timer with it: the next tick is of the count.
    dot->CarryTickTimer(858, true);
    dot->SetLoadedState(500, 1000);
    uint32 const loaded = dot->GetAuraTicks();
    dot->UpdateAura(1000);
    CHECK_EQ(dot->GetAuraTicks(), loaded + 1);
    delete holder;
}

TEST(SpellAuras_ALoadedDamageOverTimeKeepsItsAmountBeforeTheBonuses)
{
    // Saved at 500 a tick with the bonuses, 400 before them: what a re-application carries is the 400. A row saved
    // without the amount (-1) gives the saved tick, as before.
    SpellEntry const* spell = StoreRenewedDot();
    UnplacedCreature unit;
    SpellAuraHolder* holder = new SpellAuraHolder(spell, &unit, NULL, NULL, NULL);
    int32 basePoints = 500;
    holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &basePoints, holder, &unit), EFFECT_INDEX_0);
    holder->SetAuraMaxDuration(2000);
    holder->SetAuraDuration(2000);
    Aura* dot = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);

    dot->SetLoadedState(500, 1000, 400);
    CHECK_EQ(dot->GetModifier()->m_amount, int32(500));
    CHECK_EQ(dot->GetTickAmountBeforeDone(), int32(400));

    dot->SetLoadedState(500, 1000, -1);
    CHECK_EQ(dot->GetTickAmountBeforeDone(), int32(500));
    delete holder;
}
