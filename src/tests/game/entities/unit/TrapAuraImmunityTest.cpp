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

/// What keeps harmful magic off a unit (aura 186, as Anti-Magic Shell's) keeps off the ground auras of the hunter's
/// traps, which carry no magic dispel type (UnitAuras::IsImmuneToSpellEffect).

#include "support/TestHarness.h"

#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"

namespace
{
    /// A creature with its update fields and no world, map or template; the lists let go of the auras before it goes.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                for (int type = 0; type < TOTAL_AURAS; ++type)
                {
                    Auras().ByType(AuraType(type)).clear();
                }
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    void StoreGroundAura(ServerSpell& spell, uint32 id)
    {
        spell.Entry().ID = id;
        spell.Entry().SchoolMask = SPELL_SCHOOL_MASK_FIRE;
        spell.Entry().Attributes = SPELL_ATTR_NEGATIVE;
        spell.effect.SpellID = id;
        spell.effect.EffectIndex = EFFECT_INDEX_0;
        spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        spell.effect.EffectAura = SPELL_AURA_PERIODIC_DAMAGE;
        AddSpellEffectEntry(&spell.effect);
    }
}

TEST(TrapAuraImmunity_ASchoolImmunityToHarmfulMagicTakesTheTrapsAuras)
{
    static ServerSpell shell;
    static ServerSpell explosive;
    static ServerSpell other;
    uint32 const kShell = 990601;
    shell.Entry().ID = kShell;
    sSpellStore.SetEntry(kShell, &shell.Entry());
    shell.effect.SpellID = kShell;
    shell.effect.EffectIndex = EFFECT_INDEX_0;
    shell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
    shell.effect.EffectAura = SPELL_AURA_MOD_IMMUNE_AURA_APPLY_SCHOOL;
    shell.effect.EffectMiscValue_0 = SPELL_SCHOOL_MASK_MAGIC;
    AddSpellEffectEntry(&shell.effect);
    StoreGroundAura(explosive, 13812);
    StoreGroundAura(other, 990602);

    BareCreature knight;
    CHECK(!knight.Auras().IsImmuneToSpellEffect(&explosive.Entry(), EFFECT_INDEX_0, false));

    SpellAuraHolder* holder = new SpellAuraHolder(&shell.Entry(), &knight, NULL, NULL, NULL);
    int32 amount = 0;
    Aura* aura = CreateAura(&shell.Entry(), EFFECT_INDEX_0, &amount, holder, &knight);
    holder->AddAura(aura, EFFECT_INDEX_0);
    knight.Auras().AddAuraToModList(aura);

    CHECK(knight.Auras().IsImmuneToSpellEffect(&explosive.Entry(), EFFECT_INDEX_0, false));
    CHECK(!knight.Auras().IsImmuneToSpellEffect(&other.Entry(), EFFECT_INDEX_0, false));
}
