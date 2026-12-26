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

#include "support/TestHarness.h"
#include "spells/SpellScriptQueries.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"

#include <cmath>
#include <vector>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI, which holds percent auras on the
    // per-type lists the engine reads them from; it deletes their holders when it goes.
    class TakenVictim : public Creature
    {
        public:
            TakenVictim()
            {
                _InitValues();
            }

            ~TakenVictim()
            {
                Drop();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Holds `spell`'s effect 0.
            void Hold(SpellEntry const* spell)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(spell, this, NULL, NULL, NULL);
                holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, NULL, holder, this), EFFECT_INDEX_0);
                Auras().AddAuraToModList(holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
                m_held.push_back(holder);
            }

            void Drop()
            {
                Auras().ByType(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN).clear();
                Auras().ByType(SPELL_AURA_MOD_DAMAGE_FROM_CASTER).clear();
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
                m_held.clear();
            }

        private:
            std::vector<SpellAuraHolder*> m_held;
    };

    // Puts a spell whose effect 0 is an `auraType` aura of `amount` percent with misc value `misc` into the spell and
    // effect stores; `row` lives for the rest of the run.
    SpellEntry const* StoreAura(ServerSpell& row, uint32 spellId, AuraType auraType, int32 amount, int32 misc)
    {
        row.Entry().ID = spellId;
        row.effect.SpellID = spellId;
        row.effect.EffectIndex = EFFECT_INDEX_0;
        row.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        row.effect.EffectAura = auraType;
        row.effect.EffectBasePoints = amount;
        row.effect.EffectMiscValue_0 = misc;
        row.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(spellId, &row.Entry());
        AddSpellEffectEntry(&row.effect);
        return &row.Entry();
    }

    bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 1e-6f;
    }
}

TEST(DamagePercentTaken_OnlyTheHighestMagicVulnerabilityCounts)
{
    static ServerSpell curseRow;
    static ServerSpell moonRow;
    static ServerSpell otherRow;
    static ServerSpell plagueRow;
    SpellEntry const* curse = StoreAura(curseRow, 1490, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, 8, 0x7e);
    SpellEntry const* moon = StoreAura(moonRow, 60433, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, 8, 0x7e);
    SpellEntry const* other = StoreAura(otherRow, 94331, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, 10, SPELL_SCHOOL_MASK_ALL);
    // Ebon Plague: no percent-taken aura; its second effect holds the 8.
    SpellEntry const* plague = StoreAura(plagueRow, 65142, SPELL_AURA_MOD_DAMAGE_FROM_CASTER, 30, 22);
    static SpellEffectEntry plagueValue = {};
    plagueValue.SpellID = 65142;
    plagueValue.EffectIndex = EFFECT_INDEX_1;
    plagueValue.Effect = SPELL_EFFECT_TRIGGER_SPELL;
    plagueValue.EffectBasePoints = 8;
    AddSpellEffectEntry(&plagueValue);

    TakenVictim victim;
    victim.Hold(curse);
    victim.Hold(moon);
    victim.Hold(other);

    // The two vulnerabilities count once, the third aura multiplies; `magicOnly` leaves it out, as it covers physical
    // damage too; physical damage takes it alone.
    CHECK(Near(Spells::DamagePercentTaken(victim, SPELL_SCHOOL_MASK_SHADOW), 1.08f * 1.10f));
    CHECK(Near(Spells::DamagePercentTaken(victim, SPELL_SCHOOL_MASK_SHADOW, true), 1.08f));
    CHECK(Near(Spells::DamagePercentTaken(victim, SPELL_SCHOOL_MASK_NORMAL), 1.10f));

    // The debuff without an aura counts for magic, and does not add to another of its group.
    victim.Drop();
    victim.Hold(plague);
    CHECK(Near(Spells::DamagePercentTaken(victim, SPELL_SCHOOL_MASK_SHADOW), 1.08f));
    CHECK(Near(Spells::DamagePercentTaken(victim, SPELL_SCHOOL_MASK_NORMAL), 1.0f));
    victim.Hold(curse);
    CHECK(Near(Spells::DamagePercentTaken(victim, SPELL_SCHOOL_MASK_SHADOW), 1.08f));

    victim.Drop();
    for (uint32 spellId : { 1490, 60433, 94331, 65142 })
    {
        sSpellStore.SetEntry(spellId, NULL);
    }
}
