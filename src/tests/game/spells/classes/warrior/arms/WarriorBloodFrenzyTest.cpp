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

/// Tests of warrior/arms/BloodFrenzy.h: Blood Frenzy's debuffs end with the warrior's last bleed. The decision for the
/// three cases (Rend left, Deep Wounds left, neither); the removal row's body with the other bleed left on the unit
/// (the debuff stays) and with neither held (it runs through, taking off what is not there); the ids. Scenario 1898
/// records the three cases on a cast Rend and a Deep Wounds proc.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "entities/unit/Unit.h"
#include "spells/classes/warrior/arms/BloodFrenzy.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI. The holders HoldAura put in the
    // holder map are the test's own storage and leave the map first.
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
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its id, which the context names; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0 (its caster guid is the empty one).
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(WarriorBloodFrenzy_TheDebuffsEndOnlyWhenNeitherBleedIsHeld)
{
    CHECK(Warrior::BloodFrenzyEnds(false, false));
    CHECK(!Warrior::BloodFrenzyEnds(true, false));      // Rend left
    CHECK(!Warrior::BloodFrenzyEnds(false, true));      // Deep Wounds left
    CHECK(!Warrior::BloodFrenzyEnds(true, true));
    CHECK_EQ(Warrior::BLOOD_FRENZY_DEBUFF_RANK_1, uint32(30069));
    CHECK_EQ(Warrior::BLOOD_FRENZY_DEBUFF_RANK_2, uint32(30070));
}

TEST(WarriorBloodFrenzy_TheRemovalRowsKeepTheDebuffWhileTheOtherBleedStands)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterRend(registry);
    Warrior::RegisterDeepWounds(registry);
    BareCreature target;
    BareCreature warrior;
    SpellRowStorage row;
    HolderStorage removed;
    HolderStorage debuff;
    HolderStorage otherBleed;

    // the debuff and a Deep Wounds bleed stand on the target (the test's holders name the empty caster, as the removed
    // one does): Rend's removal leaves the debuff where it is
    target.HoldAura(Warrior::BLOOD_FRENZY_DEBUFF_RANK_2, EmptyHolder(debuff));
    target.HoldAura(Warrior::DEEP_WOUNDS_BLEED, EmptyHolder(otherBleed));
    AuraRemoveContext rend(target, &warrior, SpellRow(row, Warrior::REND_BLEED), AuraHandle(EmptyHolder(removed)),
                           AURA_REMOVE_BY_EXPIRE);
    CHECK(registry.Dispatch<AuraRemoveHook>(Warrior::REND_BLEED, rend).IsContinue());
    CHECK(target.Auras().HasAura(Warrior::BLOOD_FRENZY_DEBUFF_RANK_2));
    CHECK(target.Auras().HasAura(Warrior::DEEP_WOUNDS_BLEED));
}

TEST(WarriorBloodFrenzy_TheRemovalRowsOfBothBleedsLetTheBoostsRun)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterRend(registry);
    Warrior::RegisterDeepWounds(registry);
    CHECK(registry.Find<AuraRemoveHook>(Warrior::REND_BLEED) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(Warrior::DEEP_WOUNDS_BLEED) != NULL);

    // with neither bleed held the body runs through and the unit holds nothing before or after
    BareCreature target;
    BareCreature warrior;
    SpellRowStorage row;
    HolderStorage removed;
    for (uint32 bleed : { Warrior::REND_BLEED, Warrior::DEEP_WOUNDS_BLEED })
    {
        AuraRemoveContext ctx(target, &warrior, SpellRow(row, bleed), AuraHandle(EmptyHolder(removed)), AURA_REMOVE_BY_DEATH);
        SpellHandlerOutcome<void> const outcome = registry.Dispatch<AuraRemoveHook>(bleed, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
        CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    }
}
