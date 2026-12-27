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

/// The passive spells a player or a pet knows whose caster aura state is the flag ModifyAuraState has
/// just set on it, which Unit asks the unit to cast.
///
/// Unit declares the cast protected, with no default argument. A Unit that is neither a Player nor a
/// Pet knows no spells: a Creature probe with its update fields allocated (no map, no AI, no auras, no
/// session) makes it public with a using-declaration; for every aura state it leaves the probe
/// with no aura holder and every update field as it was. A Player cannot be built in this binary
/// (it needs a WorldSession and a map), so the loop in Player's body is not run here. Player's
/// override is private: the static_asserts pin Unit's declaration through the probe, Player's own
/// declaration with Unit's exact signature (named in an explicit instantiation, where access is
/// not checked), and that a call through a Unit or through a Player does not compile.
///
/// Pet's override is private and pinned the same way. A pet that knows no passive of the state casts
/// nothing; a cast itself needs a map, which this binary has not.

#include "support/TestHarness.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"

#include <type_traits>
#include <utility>
#include <vector>

namespace
{
    /// A Creature with its update fields allocated; the passive casts Unit asks a player for are
    /// public here.
    class AuraStatePassiveCastsUnit : public Creature
    {
        public:
            using Unit::CastPassiveSpellsForAuraState;

            static_assert(std::is_same<decltype(&AuraStatePassiveCastsUnit::CastPassiveSpellsForAuraState),
                                       void (Unit::*)(AuraState)>::value,
                          "Unit declares the passive casts of an aura state");

            AuraStatePassiveCastsUnit() : Creature(CREATURE_SUBTYPE_GENERIC)
            {
                _InitValues();
            }

            /// Unit::CleanupsBeforeDelete runs the in-world teardown only for an object whose
            /// update fields exist; this one was never in a world, so they go first.
            ~AuraStatePassiveCastsUnit()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            std::vector<uint32> Fields() const
            {
                std::vector<uint32> fields;
                for (uint16 i = 0; i < GetValuesCount(); ++i)
                {
                    fields.push_back(GetUInt32Value(i));
                }
                return fields;
            }
    };

    /// Checks the type of the member it is instantiated with. Player's override is private, so it
    /// is named only in the explicit instantiation below: a member Player does not declare itself
    /// has Unit's member pointer type, which fails the check, and an overloaded name has no type.
    template<class Member, Member member>
    struct PlayerAuraStatePassiveCastsDeclaration
    {
        static_assert(std::is_same<Member, void (Player::*)(AuraState)>::value,
                      "Player declares the passive casts of an aura state with Unit's signature");
    };

    template struct PlayerAuraStatePassiveCastsDeclaration<decltype(&Player::CastPassiveSpellsForAuraState),
                                                           &Player::CastPassiveSpellsForAuraState>;

    template<class Member, Member member>
    struct PetAuraStatePassiveCastsDeclaration
    {
        static_assert(std::is_same<Member, void (Pet::*)(AuraState)>::value,
                      "Pet declares the passive casts of an aura state with Unit's signature");
    };

    template struct PetAuraStatePassiveCastsDeclaration<decltype(&Pet::CastPassiveSpellsForAuraState),
                                                        &Pet::CastPassiveSpellsForAuraState>;

    /// A pet with its update fields allocated and no world, map, template, owner or AI.
    class AuraStatePassiveCastsPet : public Pet
    {
        public:
            AuraStatePassiveCastsPet()
            {
                _InitValues();
            }

            ~AuraStatePassiveCastsPet()
            {
                m_spells.clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            void Know(uint32 spellId, PetSpellState state)
            {
                PetSpell spell;
                spell.active = ACT_PASSIVE;
                spell.state = state;
                spell.type = PETSPELL_FAMILY;
                m_spells[spellId] = spell;
            }
    };

    /// Puts a spell that asks for the caster aura state of `restrictions` into the spell store.
    void StoreStateSpell(ServerSpell& row, uint32 spellId, uint32 attributes, uint32 restrictions)
    {
        row.Entry().ID = spellId;
        row.Entry().Attributes = attributes;
        row.Entry().AuraRestrictionsID = restrictions;
        sSpellStore.SetEntry(spellId, &row.Entry());
    }

    template<class T>
    auto CallsPassiveCasts(int)
        -> decltype(std::declval<T&>().CastPassiveSpellsForAuraState(AURA_STATE_DEFENSE), std::true_type());
    template<class T>
    std::false_type CallsPassiveCasts(...);
}

static_assert(decltype(CallsPassiveCasts<AuraStatePassiveCastsUnit>(0))::value,
              "a call through the probe reaches Unit's passive casts");
static_assert(!decltype(CallsPassiveCasts<Unit>(0))::value,
              "Unit's passive casts are protected: a call through a Unit does not compile");
static_assert(!decltype(CallsPassiveCasts<Player>(0))::value,
              "Player's passive casts are private: a call through a Player does not compile");

TEST(UnitAuraStatePassiveCasts_ACreatureCastsNothing)
{
    AuraStatePassiveCastsUnit creature;
    AuraStatePassiveCastsUnit& unit = creature;
    std::vector<uint32> const fields = creature.Fields();
    CHECK(!fields.empty());

    for (uint32 state = 0; state <= AURA_STATE_HEALTH_ABOVE_75_PERCENT; ++state)
    {
        unit.CastPassiveSpellsForAuraState(AuraState(state));
        CHECK(unit.Auras().GetSpellAuraHolderMap().empty());
        CHECK(creature.Fields() == fields);
    }
}

TEST(UnitAuraStatePassiveCasts_APetCastsOnlyItsPassivesOfTheState)
{
    uint32 const restrictionsId = 94371;
    uint32 const removed = 94372;       // a passive of the state the pet has forgotten
    uint32 const active = 94373;        // a spell of the state that is no passive
    uint32 const otherState = 94374;    // a passive that asks for no state
    uint32 const unknown = 94375;       // a spell the store lacks

    static SpellAuraRestrictionsEntry restrictions;
    restrictions.CasterAuraState = AURA_STATE_HEALTHLESS_35_PERCENT;
    sSpellAuraRestrictionsStore.SetEntry(restrictionsId, &restrictions);
    static ServerSpell removedRow;
    static ServerSpell activeRow;
    static ServerSpell otherRow;
    StoreStateSpell(removedRow, removed, SPELL_ATTR_PASSIVE, restrictionsId);
    StoreStateSpell(activeRow, active, 0, restrictionsId);
    StoreStateSpell(otherRow, otherState, SPELL_ATTR_PASSIVE, 0);

    AuraStatePassiveCastsPet pet;
    pet.Know(removed, PETSPELL_REMOVED);
    pet.Know(active, PETSPELL_UNCHANGED);
    pet.Know(otherState, PETSPELL_UNCHANGED);
    pet.Know(unknown, PETSPELL_UNCHANGED);

    Unit& unit = pet;
    unit.Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, true);
    CHECK(unit.HasFlag(UNIT_FIELD_AURASTATE, 1 << (AURA_STATE_HEALTHLESS_35_PERCENT - 1)));
    CHECK(unit.Auras().GetSpellAuraHolderMap().empty());

    sSpellStore.SetEntry(removed, NULL);
    sSpellStore.SetEntry(active, NULL);
    sSpellStore.SetEntry(otherState, NULL);
    sSpellAuraRestrictionsStore.SetEntry(restrictionsId, NULL);
}
