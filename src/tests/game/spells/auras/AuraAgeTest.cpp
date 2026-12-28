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

/// An aura's age (SpellAuraHolder::GetAuraAge), which a script's shortening of its duration keeps: the half second
/// in which damage does not break it is counted from when it landed.

#include "support/TestHarness.h"

#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"
#include "spells/hooks/AuraHandle.h"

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
}

TEST(AuraAge_AShortenedAuraKeepsItsAge)
{
    static ServerSpell spell;
    spell.Entry().ID = 990501;
    sSpellStore.SetEntry(990501, &spell.Entry());
    BareCreature unit;
    SpellAuraHolder* holder = new SpellAuraHolder(&spell.Entry(), &unit, NULL, NULL, NULL);
    holder->SetAuraMaxDuration(10000);
    holder->SetAuraDuration(8000);
    CHECK_EQ(holder->GetAuraAge(), int32(2000));

    AuraHandle(*holder).Shorten(3000);
    CHECK_EQ(holder->GetAuraDuration(), int32(5000));
    CHECK_EQ(holder->GetAuraAge(), int32(2000));

    AuraHandle(*holder).Extend(1000);
    holder->SetAuraDuration(5000);
    CHECK_EQ(holder->GetAuraAge(), int32(3000));

    holder->RefreshHolder();
    CHECK_EQ(holder->GetAuraAge(), int32(0));
}
