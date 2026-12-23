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

/// Tests of warrior/fury/DeathWish.cpp: the two rows it registers on Death Wish (12292), the cast check and the apply
/// row, in the game's table and the golden too; the three buffs of the Enrage talent that its cast ends (12880, 14201,
/// 14202) and the two of Wrecking Crew (57518, 57519) that it leaves; the cast check run on a bare unit, which refuses
/// with "can't do that right now" while it holds Enraged Regeneration (55694); and the apply row, which does nothing
/// before the real apply. Scenario 1922 records the cast's cost, duration, amounts and cooldown; scenarios 1921 and
/// 1923 record the end of the buff and the refusal.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/DeathWish.h"
#include "spells/classes/warrior/fury/Enrage.h"
#include "spells/classes/warrior/fury/EnragedRegeneration.h"
#include "spells/classes/warrior/arms/WreckingCrew.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckCastHook.h"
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

    // A holder's storage without its constructor, every byte 0: the aura handle reads its script words there.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(WarriorDeathWish_TheFileHoldsACheckCastRowAndAnAuraApplyRowOnDeathWishInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterDeathWish(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckCastHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckCastHook>(Warrior::DEATH_WISH) != NULL);
    CHECK(registry.Find<AuraApplyHook>(Warrior::DEATH_WISH) != NULL);
    CHECK(game.Find<CheckCastHook>(Warrior::DEATH_WISH) == registry.Find<CheckCastHook>(Warrior::DEATH_WISH));
    CHECK(game.Find<AuraApplyHook>(Warrior::DEATH_WISH) == registry.Find<AuraApplyHook>(Warrior::DEATH_WISH));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckCastHook::Key), Warrior::DEATH_WISH)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), Warrior::DEATH_WISH)));

    // the glyph and the Enrage buffs hold no row of the file
    for (uint32 spellId : { 94374u, Warrior::ENRAGE_BUFF_RANK_3 })
    {
        CHECK(registry.Find<CheckCastHook>(spellId) == NULL);
        CHECK(registry.Find<AuraApplyHook>(spellId) == NULL);
    }
}

TEST(WarriorDeathWish_ItsCastEndsTheEnrageTalentsThreeBuffsAndNoOtherAura)
{
    CHECK(Warrior::DeathWishEndsEnrage(12880));
    CHECK(Warrior::DeathWishEndsEnrage(14201));
    CHECK(Warrior::DeathWishEndsEnrage(14202));
    CHECK(Warrior::DeathWishEndsEnrage(Warrior::ENRAGE_BUFF_RANK_1));
    CHECK(Warrior::DeathWishEndsEnrage(Warrior::ENRAGE_BUFF_RANK_2));
    CHECK(Warrior::DeathWishEndsEnrage(Warrior::ENRAGE_BUFF_RANK_3));

    // Wrecking Crew's two Enrages stay (ruling 10), and so do Death Wish itself, the talent, Berserker Rage, Enraged
    // Regeneration, Unholy Frenzy and no spell
    for (uint32 spellId : { Warrior::WRECKING_CREW_BUFF_RANK_1, Warrior::WRECKING_CREW_BUFF_RANK_2, Warrior::DEATH_WISH,
                            Warrior::ENRAGE_RANK_3, 18499u, Warrior::ENRAGED_REGENERATION, 49016u, 0u })
    {
        CHECK(!Warrior::DeathWishEndsEnrage(spellId));
    }
    CHECK_EQ(Warrior::WRECKING_CREW_BUFF_RANK_1, uint32(57518));
    CHECK_EQ(Warrior::WRECKING_CREW_BUFF_RANK_2, uint32(57519));
}

TEST(WarriorDeathWish_TheCheckRefusesTheCastOnlyWhileEnragedRegenerationHealsTheCaster)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterDeathWish(registry);
    BareCreature warrior;
    SpellRowStorage row;
    HolderStorage regeneration;

    // no Enraged Regeneration: the cast goes on to the engine's own checks
    CheckCastContext unblocked(warrior, NULL, SpellRow(row, Warrior::DEATH_WISH), true);
    SpellHandlerOutcome<SpellCastResult> const allowed = registry.Dispatch<CheckCastHook>(Warrior::DEATH_WISH, unblocked);
    CHECK(allowed.IsContinue());
    CHECK(!allowed.IsReturn());

    // Enraged Regeneration held: refused, can't do that right now
    warrior.HoldAura(Warrior::ENRAGED_REGENERATION, EmptyHolder(regeneration));
    CheckCastContext blocked(warrior, NULL, SpellRow(row, Warrior::DEATH_WISH), true);
    SpellHandlerOutcome<SpellCastResult> const refused = registry.Dispatch<CheckCastHook>(Warrior::DEATH_WISH, blocked);
    CHECK(refused.IsReturn());
    CHECK_EQ(int(refused.GetValue()), int(SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW));
}

TEST(WarriorDeathWish_TheApplyRowDoesNothingBeforeTheRealApply)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterDeathWish(registry);
    BareCreature warrior;
    SpellRowStorage row;
    HolderStorage holderStorage;
    HolderStorage buff;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);

    // the Enrage buff stands: the call before the stacking checks (`real` false) leaves it, and continues
    warrior.HoldAura(Warrior::ENRAGE_BUFF_RANK_3, EmptyHolder(buff));
    AuraApplyContext early(warrior, NULL, SpellRow(row, Warrior::DEATH_WISH), AuraHandle(holder), false);
    SpellHandlerOutcome<void> const outcome = registry.Dispatch<AuraApplyHook>(Warrior::DEATH_WISH, early);
    CHECK(outcome.IsContinue());
    CHECK(!outcome.IsReturn());
    CHECK(warrior.Auras().HasAura(Warrior::ENRAGE_BUFF_RANK_3));
}

TEST(WarriorDeathWish_TheIdIsTheClientsSpell)
{
    CHECK_EQ(Warrior::DEATH_WISH, uint32(12292));
}
