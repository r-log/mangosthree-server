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

/// Tests of the warlock's Immolate-fire files: destruction/Conflagrate.cpp, destruction/Shadowflame.cpp and the Improved
/// Fear row of affliction/Fear.cpp: the rows they register, in the game's table too; Conflagrate's hit from the tick of the
/// caster's own Immolate, its ticks and its percent; the leaves of the hit, of Improved Fear's Nightmare and of the two
/// engine tables the files read (the aura state a holder sets, the damage that takes no done bonus). Rows run on bare
/// Creatures (update fields allocated; no world, map, template or AI) wherever they cast nothing. A Shadowflame cone that
/// casts its damage over time, the Shadowsnare it lays, the snare's removal with the damage over time and the Nightmare
/// a Fear leaves need a world: scenarios 1355, 1356 and 1357 record them in play. The service that removes a caster's
/// holder is tested in SpellScriptHooksTest.cpp.

#include "support/TestHarness.h"
#include "spells/classes/warlock/affliction/Fear.h"
#include "spells/classes/warlock/destruction/Conflagrate.h"
#include "spells/classes/warlock/destruction/Shadowflame.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/UnitAuras.h"

#include <climits>
#include <cstddef>
#include <cstdint>

namespace
{
    uint32 const CONFLAGRATE = 17962;
    uint32 const IMMOLATE = 348;
    uint32 const SHADOWFLAME = 47897;
    uint32 const SHADOWFLAME_DOT = 47960;
    uint32 const GLYPH_OF_SHADOWFLAME = 63310;
    uint32 const FEAR = 5782;
    uint32 const IMPROVED_FEAR_RANK_1 = 53754;
    uint32 const IMPROVED_FEAR_RANK_2 = 53759;
    uint32 const NIGHTMARE_RANK_1 = 60946;
    uint32 const NIGHTMARE_RANK_2 = 60947;

    // Spells of the tests' own: an Immolate whose third effect is the damage over time, and a Conflagrate whose second
    // effect holds the percent. The holders of the first are filed under Immolate's id in the holder map.
    uint32 const IMMOLATE_ROW = 94611;
    uint32 const CONFLAGRATE_ROW = 94612;

    // The guid parts of the units the tests stand two warlocks and a target up as.
    uint32 const WARLOCK_ENTRY = 600031;
    uint32 const FIRST_COUNTER = 600031;
    uint32 const SECOND_COUNTER = 600032;
    uint32 const TARGET_ENTRY = 50249;
    uint32 const TARGET_COUNTER = 600033;

    // A creature with its update fields allocated and no world, map, template or AI.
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

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
            }

            // Puts `holder` in the holder map under `spellId`, as UnitAuras::AddSpellAuraHolder files it.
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

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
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

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the contexts.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // A spell's records in the spell and effect stores, kept alive for the rest of the run.
    struct StoredSpell
    {
        ServerSpell spell;
    };

    // Puts `spellId` into the stores once with its one effect at `index` of kind `effectKind` and aura `auraKind`, of
    // `basePoints`, ticking every `period` ms.
    SpellEntry const* Store(StoredSpell& row, uint32 spellId, SpellEffectIndex index, uint32 effectKind, uint32 auraKind,
                            int32 basePoints, uint32 period)
    {
        if (row.spell.Entry().ID == spellId)
        {
            return &row.spell.Entry();
        }
        row.spell.Entry().ID = spellId;
        row.spell.effect = SpellEffectEntry();
        row.spell.effect.SpellID = spellId;
        row.spell.effect.EffectIndex = index;
        row.spell.effect.Effect = effectKind;
        row.spell.effect.EffectAura = auraKind;
        row.spell.effect.EffectBasePoints = basePoints;
        row.spell.effect.EffectAuraPeriod = period;
        row.spell.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(spellId, &row.spell.Entry());
        AddSpellEffectEntry(&row.spell.effect);
        return &row.spell.Entry();
    }

    // The Immolate stand-in: a periodic damage aura at effect 2 every 3000 ms.
    SpellEntry const* StoreImmolate()
    {
        static StoredSpell row;
        return Store(row, IMMOLATE_ROW, EFFECT_INDEX_2, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DAMAGE, 1, 3000);
    }

    // The Conflagrate stand-in: a second effect of no kind whose base points are the percent, 60.
    SpellEntry const* StoreConflagrate()
    {
        static StoredSpell row;
        return Store(row, CONFLAGRATE_ROW, EFFECT_INDEX_1, 0, 0, 60, 0);
    }

    // A holder of the Immolate stand-in on `target`, put by `caster`, filed under Immolate's id: its third effect ticks
    // for `tick` every `period` ms and the holder lasts `whole` ms.
    SpellAuraHolder* ImmolateOn(BareCreature& target, ObjectGuid const& caster, int32 tick, uint32 period, int32 whole)
    {
        SpellEntry const* spell = StoreImmolate();
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
        holder->SetCasterGuid(caster);
        int32 basePoints = tick;
        holder->AddAura(CreateAura(spell, EFFECT_INDEX_2, &basePoints, holder, &target), EFFECT_INDEX_2);
        holder->GetAuraByEffectIndex(EFFECT_INDEX_2)->GetModifier()->periodictime = period;
        holder->SetAuraMaxDuration(whole);
        holder->SetAuraDuration(whole);
        target.HoldAura(IMMOLATE, *holder);
        return holder;
    }
}

TEST(WarlockConflagrate_TheFilesHoldTheirRowsInTheGame)
{
    // Conflagrate: the effect-value row of 17962; Shadowflame: the after-hit row of 47897 and the aura-apply and
    // aura-remove rows of 47960; Fear: its aura-apply, aura-remove and after-cast rows. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterConflagrate(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterShadowflame(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterFear(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(7));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));

    // The five keys the golden adds are the game's, the bodies the files', and no other hook of the spells holds a row.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(CONFLAGRATE) != NULL);
    CHECK(game.Find<EffectValueHook>(CONFLAGRATE) == registry.Find<EffectValueHook>(CONFLAGRATE));
    CHECK(game.Find<AfterHitHook>(SHADOWFLAME) != NULL);
    CHECK(game.Find<AfterHitHook>(SHADOWFLAME) == registry.Find<AfterHitHook>(SHADOWFLAME));
    CHECK(game.Find<AuraApplyHook>(SHADOWFLAME_DOT) != NULL);
    CHECK(game.Find<AuraApplyHook>(SHADOWFLAME_DOT) == registry.Find<AuraApplyHook>(SHADOWFLAME_DOT));
    CHECK(game.Find<AuraRemoveHook>(SHADOWFLAME_DOT) != NULL);
    CHECK(game.Find<AuraRemoveHook>(SHADOWFLAME_DOT) == registry.Find<AuraRemoveHook>(SHADOWFLAME_DOT));
    CHECK(game.Find<AuraRemoveHook>(FEAR) != NULL);
    CHECK(game.Find<AuraRemoveHook>(FEAR) == registry.Find<AuraRemoveHook>(FEAR));
    CHECK(game.Find<AfterHitHook>(CONFLAGRATE) == NULL);
    CHECK(game.Find<AuraApplyHook>(SHADOWFLAME) == NULL);
    CHECK(game.Find<AfterHitHook>(SHADOWFLAME_DOT) == NULL);
    CHECK(game.Find<EffectValueHook>(SHADOWFLAME_DOT) == NULL);
    CHECK(game.Find<AuraRemoveHook>(CONFLAGRATE) == NULL);
    CHECK(game.Find<AuraRemoveHook>(GLYPH_OF_SHADOWFLAME) == NULL);
}

TEST(WarlockConflagrate_TheHitIsTheGivenPercentOfTheTicksOfAWholeImmolate)
{
    // Five ticks of 1000 at 60 percent are three of them; six are 3.6; a tick of nothing is nothing.
    CHECK_EQ(Warlock::ConflagrateDamage(1000, 5, 60), 3000);
    CHECK_EQ(Warlock::ConflagrateDamage(1000, 6, 60), 3600);
    CHECK_EQ(Warlock::ConflagrateDamage(0, 5, 60), 0);
    CHECK_EQ(Warlock::ConflagrateDamage(-5, 5, 60), 0);
    CHECK_EQ(Warlock::ConflagrateDamage(1000, 0, 60), 0);
    CHECK_EQ(Warlock::ConflagrateDamage(1000, 5, 0), 0);
    CHECK_EQ(Warlock::ConflagrateDamage(1000, 5, -60), 0);

    // The fraction is cut off, and a product past the largest int32 is held to it.
    CHECK_EQ(Warlock::ConflagrateDamage(1001, 5, 60), 3003);
    CHECK_EQ(Warlock::ConflagrateDamage(333, 5, 60), 999);
    CHECK_EQ(Warlock::ConflagrateDamage(7, 5, 60), 21);
    CHECK_EQ(Warlock::ConflagrateDamage(3, 1, 60), 1);
    CHECK_EQ(Warlock::ConflagrateDamage(INT32_MAX, 100, 100), INT32_MAX);

    // The ticks of a whole duration: its time over the period, and none for a duration or a period that is none.
    CHECK_EQ(Warlock::WholeTicks(15000, 3000), uint32(5));
    CHECK_EQ(Warlock::WholeTicks(14050, 2810), uint32(5));
    CHECK_EQ(Warlock::WholeTicks(15000, 2500), uint32(6));
    CHECK_EQ(Warlock::WholeTicks(21000, 3000), uint32(7));
    CHECK_EQ(Warlock::WholeTicks(2999, 3000), uint32(0));
    CHECK_EQ(Warlock::WholeTicks(-1, 3000), uint32(0));
    CHECK_EQ(Warlock::WholeTicks(0, 3000), uint32(0));
    CHECK_EQ(Warlock::WholeTicks(15000, 0), uint32(0));
    CHECK_EQ(Warlock::WholeTicks(15000, -3000), uint32(0));
}

TEST(WarlockConflagrate_AnImprovedFearRankGivesItsOwnNightmare)
{
    CHECK_EQ(Warlock::ImprovedFearNightmare(IMPROVED_FEAR_RANK_1), NIGHTMARE_RANK_1);
    CHECK_EQ(Warlock::ImprovedFearNightmare(IMPROVED_FEAR_RANK_2), NIGHTMARE_RANK_2);
    CHECK_EQ(Warlock::ImprovedFearNightmare(0), uint32(0));
    CHECK_EQ(Warlock::ImprovedFearNightmare(FEAR), uint32(0));
    CHECK_EQ(Warlock::ImprovedFearNightmare(NIGHTMARE_RANK_1), uint32(0));
    CHECK_EQ(Warlock::ImprovedFearNightmare(56244), uint32(0));          // Glyph of Fear shares Improved Fear's icon
}

TEST(WarlockConflagrate_ImmolateAloneSetsTheConflagrateStateAndTheHitTakesNoDoneBonus)
{
    // The state is Immolate's alone: not Shadowflame's damage over time, which the old mask took in, not Unstable
    // Affliction, not the NPC ranks of Immolate the old mask caught, and not a spell the table does not hold.
    CHECK_EQ(int(Spells::HolderAuraState(IMMOLATE)), int(AURA_STATE_CONFLAGRATE));
    CHECK_EQ(int(Spells::HolderAuraState(SHADOWFLAME_DOT)), int(Spells::NoAuraState));
    CHECK_EQ(int(Spells::HolderAuraState(30108)), int(Spells::NoAuraState));
    CHECK_EQ(int(Spells::HolderAuraState(44267)), int(Spells::NoAuraState));
    CHECK_EQ(int(Spells::HolderAuraState(46191)), int(Spells::NoAuraState));
    CHECK_EQ(int(Spells::HolderAuraState(CONFLAGRATE)), int(Spells::NoAuraState));
    CHECK_EQ(int(Spells::HolderAuraState(0)), int(Spells::NoAuraState));
    CHECK_EQ(int(Spells::NoAuraState), 0);

    // Conflagrate's hit is a share of the tick that holds the caster's done side; Improved Devouring Plague's hit is the
    // other spell the table holds, and neither Immolate nor Shadowflame is one.
    CHECK(Spells::DamageTakesNoDoneBonus(CONFLAGRATE));
    CHECK(Spells::DamageTakesNoDoneBonus(63675));
    CHECK(!Spells::DamageTakesNoDoneBonus(IMMOLATE));
    CHECK(!Spells::DamageTakesNoDoneBonus(SHADOWFLAME));
    CHECK(!Spells::DamageTakesNoDoneBonus(SHADOWFLAME_DOT));
}

TEST(WarlockConflagrate_TheHitReadsTheCastersOwnImmolateAsItTicksAndNoOthers)
{
    SpellEntry const* conflagrate = StoreConflagrate();
    StoreImmolate();
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, FIRST_COUNTER);
    BareCreature other;
    other.Be(WARLOCK_ENTRY, SECOND_COUNTER);
    BareCreature target;
    target.Be(TARGET_ENTRY, TARGET_COUNTER);
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterConflagrate(registry), uint32(1));

    // No Immolate on the target: the value the effect had stays, and so for an Immolate of another warlock's alone.
    int32 value = 1;
    EffectValueContext none(warlock, &target, *conflagrate, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(CONFLAGRATE, none).IsContinue());
    CHECK_EQ(value, 1);
    SpellAuraHolder* theirs = ImmolateOn(target, other.GetObjectGuid(), 4000, 3000, 15000);
    value = 1;
    EffectValueContext foreign(warlock, &target, *conflagrate, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(CONFLAGRATE, foreign).IsContinue());
    CHECK_EQ(value, 1);

    // His own Immolate of a tick of 1000 every 3000 ms for 15 s: five ticks, three thousand; it stays on the target.
    SpellAuraHolder* mine = ImmolateOn(target, warlock.GetObjectGuid(), 1000, 3000, 15000);
    value = 1;
    EffectValueContext plain(warlock, &target, *conflagrate, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(CONFLAGRATE, plain).IsContinue());
    CHECK_EQ(value, 3000);
    CHECK(target.Auras().GetSpellAuraHolder(IMMOLATE, warlock.GetObjectGuid()) == mine);

    // A hasted Immolate keeps its whole duration and ticks every 2500 ms: six ticks.
    mine->GetAuraByEffectIndex(EFFECT_INDEX_2)->GetModifier()->periodictime = 2500;
    value = 1;
    EffectValueContext hasted(warlock, &target, *conflagrate, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(CONFLAGRATE, hasted).IsContinue());
    CHECK_EQ(value, 3600);

    // The tick is the aura's amount as it is now and the ticks are the whole duration's, not the time left: the hit
    // follows the first.
    mine->GetAuraByEffectIndex(EFFECT_INDEX_2)->GetModifier()->m_amount = 1234;
    mine->SetAuraDuration(4000);
    value = 1;
    EffectValueContext grown(warlock, &target, *conflagrate, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(CONFLAGRATE, grown).IsContinue());
    CHECK_EQ(value, 4442);

    // A holder that does not run out gives no ticks: the hit is nothing.
    mine->SetAuraMaxDuration(-1);
    value = 1;
    EffectValueContext endless(warlock, &target, *conflagrate, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(CONFLAGRATE, endless).IsContinue());
    CHECK_EQ(value, 0);

    // The second effect and a cast with no target are left alone.
    mine->SetAuraMaxDuration(15000);
    value = 77;
    EffectValueContext second(warlock, &target, *conflagrate, EFFECT_INDEX_1, value);
    CHECK(registry.Dispatch<EffectValueHook>(CONFLAGRATE, second).IsContinue());
    CHECK_EQ(value, 77);
    EffectValueContext targetless(warlock, NULL, *conflagrate, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(CONFLAGRATE, targetless).IsContinue());
    CHECK_EQ(value, 77);

    delete mine;
    delete theirs;
}

TEST(WarlockConflagrate_ShadowflamesRowsCastNothingWhereTheirGuardsRefuse)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterShadowflame(registry), uint32(3));
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, FIRST_COUNTER);
    BareCreature target;
    target.Be(TARGET_ENTRY, TARGET_COUNTER);
    SpellRowStorage hitRow;
    SpellEntry const& hit = SpellRow(hitRow, SHADOWFLAME);
    SpellRowStorage dotRow;
    SpellEntry const& dot = SpellRow(dotRow, SHADOWFLAME_DOT);
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    holder.SetCasterGuid(warlock.GetObjectGuid());

    // A heal the cone's hit dealt casts no damage over time.
    AfterHitContext healed(warlock, target, hit, 100, false, 0, 0, true);
    CHECK(registry.Dispatch<AfterHitHook>(SHADOWFLAME, healed).IsContinue());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // The damage over time lands with no snare for a caster who lacks the glyph, for a caster not found and for the call
    // before the add (`real` false); none of them casts, so the target holds nothing after each.
    AuraApplyContext noGlyph(target, &warlock, dot, AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(SHADOWFLAME_DOT, noGlyph).IsContinue());
    AuraApplyContext lost(target, NULL, dot, AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(SHADOWFLAME_DOT, lost).IsContinue());
    AuraApplyContext before(target, &warlock, dot, AuraHandle(holder), false);
    CHECK(registry.Dispatch<AuraApplyHook>(SHADOWFLAME_DOT, before).IsContinue());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // Its removal with no snare of the caster's on the unit takes none off and changes nothing.
    AuraRemoveContext removed(target, &warlock, dot, AuraHandle(holder), AURA_REMOVE_BY_EXPIRE);
    CHECK(registry.Dispatch<AuraRemoveHook>(SHADOWFLAME_DOT, removed).IsContinue());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarlockConflagrate_FearsRemovalRowCastsNothingForACasterWithoutImprovedFear)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterFear(registry), uint32(3));
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, FIRST_COUNTER);
    BareCreature target;
    target.Be(TARGET_ENTRY, TARGET_COUNTER);
    SpellRowStorage fearRow;
    SpellEntry const& fear = SpellRow(fearRow, FEAR);
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    holder.SetCasterGuid(warlock.GetObjectGuid());

    // A caster not found, and a caster who holds neither rank, whatever way the fear ended.
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DAMAGE, AURA_REMOVE_BY_CANCEL })
    {
        AuraRemoveContext lost(target, NULL, fear, AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(FEAR, lost).IsContinue());
        AuraRemoveContext plain(target, &warlock, fear, AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(FEAR, plain).IsContinue());
        CHECK(target.Auras().GetSpellAuraHolderMap().empty());
        CHECK(warlock.Auras().GetSpellAuraHolderMap().empty());
    }
}
