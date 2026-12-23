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

/// Tests of Avenging Wrath with Sanctified Wrath: the two rows of 31884 (the apply row that casts Sanctified Wrath's
/// aura 57318 for a paladin who knows a rank, the remove row that takes it off), their place in the game's table and
/// the golden, the three ranks, and the engine's answer to the aura 57318 holds: an ignore-unit-state aura whose misc
/// value is 127 stands for every state (UnitAuras::IsIgnoreUnitState) where the values 0, 1 and 126 stand for their own.
/// The unit tests' spell store holds none of the talent's spells, so a row's cast lands nothing here; scenario 2060
/// reads the holders and Hammer of Wrath's cast.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/classes/paladin/retribution/AvengingWrath.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <iterator>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Avenging Wrath and Hammer of Wrath (Spell.dbc): the spell the rows are keyed by and the spell the aura frees.
    uint32 const kAvengingWrath = 31884;
    uint32 const kHammerOfWrath = 24275;

    // The three ranks of Sanctified Wrath (Spell.dbc) and the aura they cast.
    uint32 const kRankOne = 53375;
    uint32 const kRankTwo = 90286;
    uint32 const kRankThree = 53376;
    uint32 const kSanctifiedWrathAura = 57318;

    // A creature with a guid of its own and a list of the spells it knows.
    class KnowingCreature : public BareCreature
    {
        public:
            explicit KnowingCreature(uint32 counter)
            {
                Be(50249, counter);
            }

            // He knows `spellId` (the first free place of the creature's list).
            void Know(uint32 spellId)
            {
                for (uint32& slot : m_spells)
                {
                    if (!slot)
                    {
                        slot = spellId;
                        return;
                    }
                }
            }

            // Files `aura` in the list of his ignore-unit-state auras, as UnitAuras::AddAuraToModList files it.
            void HoldIgnoreAura(Aura* aura)
            {
                Auras().ByType(SPELL_AURA_IGNORE_UNIT_STATE).push_back(aura);
            }

            // The list of his ignore-unit-state auras empties, so that the test deletes the auras with their holders.
            void ForgetIgnoreAuras()
            {
                Auras().ByType(SPELL_AURA_IGNORE_UNIT_STATE).clear();
            }
    };

    // The ids the engine test stores: an aura spell for each misc value, the spell the auras are asked about (Hammer
    // of Wrath's family and class mask) and a spell of the family their mask does not reach.
    uint32 const kAuraSpells[4] = { 94961, 94962, 94963, 94964 };
    int32 const kAuraMiscs[4] = { 0, 1, 126, 127 };
    uint32 const kAskedSpell = 94965;
    uint32 const kOtherSpell = 94966;
    uint32 const kAuraOptionsId = 94961;
    uint32 const kAskedOptionsId = 94962;
    uint32 const kOtherOptionsId = 94963;

    SpellClassOptionsEntry s_auraOptions;
    SpellClassOptionsEntry s_askedOptions;
    SpellClassOptionsEntry s_otherOptions;
    ServerSpell s_auraSpells[4];
    ServerSpell s_askedSpell;
    ServerSpell s_otherSpell;

    // Puts the stored spells into the stores once. The aura spells hold the paladin family and one aura effect (aura
    // 262) with the class mask [0, 128, 0] of 57318's, the asked spell that mask, the other spell [0, 8192, 0].
    void StoreSpells()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;

        uint64 const hammerMask = uint64(128) << 32;            // the class mask [0, 128, 0]
        uint64 const otherMask = uint64(8192) << 32;            // the class mask [0, 8192, 0]
        s_auraOptions.SpellClassSet = SPELLFAMILY_PALADIN;
        s_askedOptions.SpellClassSet = SPELLFAMILY_PALADIN;
        s_askedOptions.SpellClassMask = ClassFamilyMask(hammerMask);
        s_otherOptions.SpellClassSet = SPELLFAMILY_PALADIN;
        s_otherOptions.SpellClassMask = ClassFamilyMask(otherMask);
        sSpellClassOptionsStore.SetEntry(kAuraOptionsId, &s_auraOptions);
        sSpellClassOptionsStore.SetEntry(kAskedOptionsId, &s_askedOptions);
        sSpellClassOptionsStore.SetEntry(kOtherOptionsId, &s_otherOptions);

        for (size_t i = 0; i < 4; ++i)
        {
            ServerSpell& spell = s_auraSpells[i];
            spell.Entry().ID = kAuraSpells[i];
            spell.Entry().ClassOptionsID = kAuraOptionsId;
            spell.effect.SpellID = kAuraSpells[i];
            spell.effect.EffectIndex = EFFECT_INDEX_0;
            spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
            spell.effect.EffectAura = SPELL_AURA_IGNORE_UNIT_STATE;
            spell.effect.EffectMiscValue_0 = kAuraMiscs[i];
            spell.effect.EffectSpellClassMask = ClassFamilyMask(hammerMask);
            spell.effect.ImplicitTarget_0 = TARGET_SELF;
            sSpellStore.SetEntry(kAuraSpells[i], &spell.Entry());
            AddSpellEffectEntry(&spell.effect);
        }
        s_askedSpell.Entry().ID = kAskedSpell;
        s_askedSpell.Entry().ClassOptionsID = kAskedOptionsId;
        sSpellStore.SetEntry(kAskedSpell, &s_askedSpell.Entry());
        s_otherSpell.Entry().ID = kOtherSpell;
        s_otherSpell.Entry().ClassOptionsID = kOtherOptionsId;
        sSpellStore.SetEntry(kOtherSpell, &s_otherSpell.Entry());
    }

    // The three states a spell can be asked to be ignored for (IgnoreUnitState).
    IgnoreUnitState const kStates[3] = { IGNORE_UNIT_TARGET_STATE, IGNORE_UNIT_COMBAT_STATE,
                                         IGNORE_UNIT_TARGET_NON_FROZEN };
}

TEST(PaladinAvengingWrath_TheTwoRowsOfTheSpellAreInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterAvengingWrath(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraApplyHook>(kAvengingWrath) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(kAvengingWrath) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraApplyHook>(kAvengingWrath) == registry.Find<AuraApplyHook>(kAvengingWrath));
    CHECK(game.Find<AuraRemoveHook>(kAvengingWrath) == registry.Find<AuraRemoveHook>(kAvengingWrath));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), kAvengingWrath)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), kAvengingWrath)));

    // Hammer of Wrath, the talent's ranks and its aura hold no row: the aura's removal is Avenging Wrath's.
    for (uint32 spellId : { kHammerOfWrath, kRankOne, kRankTwo, kRankThree, kSanctifiedWrathAura })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
    }
}

TEST(PaladinAvengingWrath_APaladinWhoKnowsAnyOfTheThreeRanksKnowsSanctifiedWrath)
{
    CHECK_EQ(Paladin::SANCTIFIED_WRATH_AURA, kSanctifiedWrathAura);
    CHECK_EQ(std::size(Paladin::SANCTIFIED_WRATH_RANKS), std::size_t(3));
    CHECK_EQ(Paladin::SANCTIFIED_WRATH_RANKS[0], kRankOne);
    CHECK_EQ(Paladin::SANCTIFIED_WRATH_RANKS[1], kRankTwo);
    CHECK_EQ(Paladin::SANCTIFIED_WRATH_RANKS[2], kRankThree);

    for (uint32 mask = 0; mask < 8; ++mask)
    {
        bool const knows[3] = { (mask & 1) != 0, (mask & 2) != 0, (mask & 4) != 0 };
        CHECK_EQ(Paladin::KnowsSanctifiedWrath(knows), mask != 0);
    }
}

TEST(PaladinAvengingWrath_TheRowsAnswerContinueForEveryPaladinAndNothingLandsWithoutTheTalentsSpells)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAvengingWrath(registry);

    KnowingCreature none(1);
    KnowingCreature ranked(2);
    ranked.Know(kRankTwo);
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // The call before the stacking checks (the holder is not held yet) and the call after it: the row answers Continue
    // to both, for a paladin with a rank and one with none; the unit tests' spell store holds neither the ranks'
    // aura, so no holder lands.
    for (KnowingCreature* paladin : { &none, &ranked })
    {
        for (bool real : { false, true })
        {
            AuraApplyContext ctx(*paladin, paladin, SpellRow(row, kAvengingWrath), AuraHandle(holder), real);
            CHECK(registry.Dispatch<AuraApplyHook>(kAvengingWrath, ctx).IsContinue());
        }
        AuraRemoveContext removed(*paladin, paladin, SpellRow(row, kAvengingWrath), AuraHandle(holder),
                                  AURA_REMOVE_BY_EXPIRE);
        CHECK(registry.Dispatch<AuraRemoveHook>(kAvengingWrath, removed).IsContinue());
        CHECK(paladin->Auras().GetSpellAuraHolderMap().empty());
    }

    // An aura of a caster that cannot be found: the apply row has no paladin to read and does nothing.
    AuraApplyContext orphan(none, NULL, SpellRow(row, kAvengingWrath), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kAvengingWrath, orphan).IsContinue());
    CHECK(none.Auras().GetSpellAuraHolderMap().empty());
}

TEST(PaladinAvengingWrath_AnIgnoreStateAuraOfMisc127StandsForEveryStateAndTheOthersForTheirOwn)
{
    StoreSpells();

    SpellEntry const* asked = sSpellStore.LookupEntry(kAskedSpell);
    SpellEntry const* other = sSpellStore.LookupEntry(kOtherSpell);
    REQUIRE(asked != NULL);
    REQUIRE(other != NULL);

    KnowingCreature first(11);
    KnowingCreature second(12);
    KnowingCreature third(13);
    KnowingCreature fourth(14);
    KnowingCreature* const units[4] = { &first, &second, &third, &fourth };
    SpellAuraHolder* holders[4] = { NULL, NULL, NULL, NULL };
    for (size_t i = 0; i < 4; ++i)
    {
        SpellEntry const* auraSpell = sSpellStore.LookupEntry(kAuraSpells[i]);
        REQUIRE(auraSpell != NULL);
        holders[i] = new SpellAuraHolder(auraSpell, units[i], NULL, NULL, NULL);
        int32 basePoints = 0;
        Aura* aura = CreateAura(auraSpell, EFFECT_INDEX_0, &basePoints, holders[i], units[i]);
        holders[i]->AddAura(aura, EFFECT_INDEX_0);
        units[i]->HoldIgnoreAura(aura);
        CHECK_EQ(aura->GetModifier()->m_miscvalue, kAuraMiscs[i]);
    }

    // Misc 0, 1 and 126 answer the one state they name (the target state, the caster's combat state, the absent frozen
    // state) for a spell their class mask reaches, and no other; misc 127 answers all three.
    for (size_t i = 0; i < 4; ++i)
    {
        for (IgnoreUnitState state : kStates)
        {
            bool const own = int32(state) == kAuraMiscs[i];
            bool const every = kAuraMiscs[i] == 127;
            CHECK_EQ(units[i]->Auras().IsIgnoreUnitState(asked, state), own || every);

            // A spell of the family their mask does not reach is ignored for no state by any of them.
            CHECK(!units[i]->Auras().IsIgnoreUnitState(other, state));
        }
    }

    // A unit with no such aura ignores nothing.
    KnowingCreature bare(15);
    for (IgnoreUnitState state : kStates)
    {
        CHECK(!bare.Auras().IsIgnoreUnitState(asked, state));
    }

    for (size_t i = 0; i < 4; ++i)
    {
        units[i]->ForgetIgnoreAuras();
        delete holders[i];
    }
}
