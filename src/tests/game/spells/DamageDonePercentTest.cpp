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

/// Tests of Spells::NonPhysicalDamageDone: which damage-done percents of a school it takes, and that they multiply.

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
    // A creature with its update fields allocated and no world, map, template or AI, which holds damage-done percents
    // on the list the engine reads them from; it deletes their holders when it goes.
    class DoneCaster : public Creature
    {
        public:
            DoneCaster()
            {
                _InitValues();
            }

            ~DoneCaster()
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
                Auras().ByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE).clear();
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
                m_held.clear();
            }

        private:
            std::vector<SpellAuraHolder*> m_held;
    };

    // Puts a spell whose effect 0 is a damage-done percent of `amount` with misc value `misc` into the spell and effect
    // stores; `row` lives for the rest of the run.
    SpellEntry const* StoreDone(ServerSpell& row, uint32 spellId, int32 amount, int32 misc)
    {
        row.Entry().ID = spellId;
        row.effect.SpellID = spellId;
        row.effect.EffectIndex = EFFECT_INDEX_0;
        row.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        row.effect.EffectAura = SPELL_AURA_MOD_DAMAGE_PERCENT_DONE;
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

TEST(NonPhysicalDamageDone_PercentsOfTheSchoolWithoutPhysicalMultiply)
{
    static ServerSpell shadowRow;
    static ServerSpell shadowFrostRow;
    static ServerSpell allRow;
    SpellEntry const* shadow = StoreDone(shadowRow, 94361, 20, SPELL_SCHOOL_MASK_SHADOW);                      // 32
    SpellEntry const* shadowFrost = StoreDone(shadowFrostRow, 94362, 10,
                                              SPELL_SCHOOL_MASK_SHADOW | SPELL_SCHOOL_MASK_FROST);             // 48
    SpellEntry const* all = StoreDone(allRow, 94363, 50, SPELL_SCHOOL_MASK_ALL);                               // 127

    DoneCaster caster;
    CHECK(Near(Spells::NonPhysicalDamageDone(caster, SPELL_SCHOOL_MASK_SHADOW), 1.0f));
    caster.Hold(shadow);
    caster.Hold(shadowFrost);
    caster.Hold(all);
    // the two without the physical school multiply; the one for every school is left out, as the weapon hit took it
    CHECK(Near(Spells::NonPhysicalDamageDone(caster, SPELL_SCHOOL_MASK_SHADOW), 1.2f * 1.1f));
    CHECK(Near(Spells::NonPhysicalDamageDone(caster, SPELL_SCHOOL_MASK_FROST), 1.1f));
    CHECK(Near(Spells::NonPhysicalDamageDone(caster, SPELL_SCHOOL_MASK_FIRE), 1.0f));

    caster.Drop();
    for (uint32 spellId : { 94361, 94362, 94363 })
    {
        sSpellStore.SetEntry(spellId, NULL);
    }
}
