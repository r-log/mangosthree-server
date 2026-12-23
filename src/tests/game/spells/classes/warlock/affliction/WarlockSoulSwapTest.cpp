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

/// Tests of the warlock's Soul Swap file, affliction/SoulSwap.cpp: its five rows in the game's table and the golden; the
/// leaves (the five swappable spells and the bits that note them, the two script words that keep the unit Soul Swap was
/// cast on, the same-target refusal, the glyph's cooldown); and the rows that cast nothing, run on bare Creatures
/// (update fields allocated; no world, map, template or AI): Exhale's check, which refuses the cast aimed at the unit the
/// buff noted, and the rows that leave everything as it is for a caster who holds no buff, for a heal and for an Exhale
/// with no target. What a bare creature cannot show (the buff cast as Soul Swap begins, the noted set, the soul, the
/// take-back, the re-casts at the Exhale, the free window, the glyph's cooldown) is in scenarios 1333 and 1334.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/warlock/affliction/SoulSwap.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <cstdint>
#include <set>

namespace
{
    uint32 const SOUL_SWAP = 86121;
    uint32 const SWAP_BUFF = 86211;
    uint32 const EXHALE = 86213;
    uint32 const FREE_WINDOW = 92794;
    uint32 const SOUL = 92795;
    uint32 const COOLDOWN_MARKER = 94229;
    uint32 const GLYPH_OF_SOUL_SWAP = 56226;
    uint32 const CORRUPTION = 172;
    uint32 const BANE_OF_AGONY = 980;
    uint32 const BANE_OF_DOOM = 603;
    uint32 const SEED_OF_CORRUPTION = 27243;
    uint32 const UNSTABLE_AFFLICTION = 30108;

    /// The three script words of the buff's holder: the noted set and the two halves of the guid it came from.
    SpellEffectIndex const NOTE_WORD = EFFECT_INDEX_0;
    SpellEffectIndex const SOURCE_LOW_WORD = EFFECT_INDEX_1;
    SpellEffectIndex const SOURCE_HIGH_WORD = EFFECT_INDEX_2;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // The holders HoldAura put in the map and the engine did not remove are the test's own, and leave the
            // map first.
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

    // The spells the tests hold, with only their ids in the spell store.
    uint32 const HELD[] = { SWAP_BUFF, CORRUPTION, BANE_OF_AGONY, UNSTABLE_AFFLICTION };
    ServerSpell s_held[4];

    // Puts the four spells into the spell store.
    void StoreHeld()
    {
        for (uint32 i = 0; i < 4; ++i)
        {
            s_held[i].Entry().ID = HELD[i];
            sSpellStore.SetEntry(HELD[i], &s_held[i].Entry());
        }
    }

    // Takes them out of the spell store again.
    void ForgetHeld()
    {
        for (uint32 spellId : HELD)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // A holder of `spellId` on `target`, cast by `caster`, put in the map.
    SpellAuraHolder* Hold(uint32 spellId, BareCreature& target, BareCreature& caster)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &caster, NULL, NULL);
        target.HoldAura(spellId, *holder);
        return holder;
    }

    // The buff's holder on `warlock`, its words as Soul Swap's after-hit row would leave them for a Soul Swap cast on
    // `source`, the swappable spells `note` names.
    SpellAuraHolder* HoldBuff(BareCreature& warlock, int32 note, ObjectGuid source)
    {
        SpellAuraHolder* buff = Hold(SWAP_BUFF, warlock, warlock);
        int32 low = 0;
        int32 high = 0;
        Warlock::SoulSwapSource(source, low, high);
        AuraHandle(*buff).ScriptWord(NOTE_WORD) = note;
        AuraHandle(*buff).ScriptWord(SOURCE_LOW_WORD) = low;
        AuraHandle(*buff).ScriptWord(SOURCE_HIGH_WORD) = high;
        return buff;
    }

    // The outcome of Exhale's check row for a cast by `caster` at `target` (NULL for a cast with none).
    SpellHandlerOutcome<SpellCastResult> ExhaleCheck(BareCreature& caster, BareCreature* target)
    {
        SpellRowStorage storage;
        CheckCastContext ctx(caster, target, SpellRow(storage, EXHALE), true);
        return SpellHandlerRegistry::Game().Dispatch<CheckCastHook>(EXHALE, ctx);
    }
}

TEST(WarlockSoulSwap_TheFileHoldsItsFiveRowsInTheGameAndTheGoldenHoldsTheirKeys)
{
    // The cast-start, after-hit and after-cast rows of Soul Swap and the check and cast-start rows of Exhale; no default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterSoulSwap(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CastStartHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckCastHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CastStartHook>(SOUL_SWAP) != NULL);
    CHECK(game.Find<CastStartHook>(SOUL_SWAP) == registry.Find<CastStartHook>(SOUL_SWAP));
    CHECK(registry.Find<AfterHitHook>(SOUL_SWAP) != NULL);
    CHECK(game.Find<AfterHitHook>(SOUL_SWAP) == registry.Find<AfterHitHook>(SOUL_SWAP));
    CHECK(registry.Find<AfterCastHook>(SOUL_SWAP) != NULL);
    CHECK(game.Find<AfterCastHook>(SOUL_SWAP) == registry.Find<AfterCastHook>(SOUL_SWAP));
    CHECK(registry.Find<CheckCastHook>(EXHALE) != NULL);
    CHECK(game.Find<CheckCastHook>(EXHALE) == registry.Find<CheckCastHook>(EXHALE));
    CHECK(registry.Find<CastStartHook>(EXHALE) != NULL);
    CHECK(game.Find<CastStartHook>(EXHALE) == registry.Find<CastStartHook>(EXHALE));

    // The five keys are lines of the golden.
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CastStartHook::Key), SOUL_SWAP)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), SOUL_SWAP)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), SOUL_SWAP)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckCastHook::Key), EXHALE)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CastStartHook::Key), EXHALE)));

    // The other hooks of the two spells, and every spell they cast or the client marks it with, hold no row: the buff, the
    // free window, the soul and the cooldown marker are only cast, the glyph is only read, and the Exhale's own hit is
    // the engine's.
    CHECK(game.Find<CheckCastHook>(SOUL_SWAP) == NULL);
    CHECK(game.Find<AfterHitHook>(EXHALE) == NULL);
    CHECK(game.Find<AfterCastHook>(EXHALE) == NULL);
    CHECK(game.Find<DummyEffectHook>(SOUL_SWAP) == NULL);
    CHECK(game.Find<DummyEffectHook>(EXHALE) == NULL);
    for (uint32 spellId : { SWAP_BUFF, FREE_WINDOW, SOUL, COOLDOWN_MARKER, GLYPH_OF_SOUL_SWAP })
    {
        CHECK(game.Find<CastStartHook>(spellId) == NULL);
        CHECK(game.Find<CheckCastHook>(spellId) == NULL);
        CHECK(game.Find<AfterHitHook>(spellId) == NULL);
        CHECK(game.Find<AfterCastHook>(spellId) == NULL);
        CHECK(game.Find<DummyEffectHook>(spellId) == NULL);
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
    }
}

TEST(WarlockSoulSwap_TheNoteHoldsOneBitForEachOfTheFiveSpellsInAFixedOrder)
{
    // Corruption, Bane of Agony, Bane of Doom, Seed of Corruption, Unstable Affliction: the client's free window (92794) and
    // soul (92795) name exactly these five in their effect masks, and the Exhale casts them in this order.
    std::vector<uint32> const& spells = Warlock::SoulSwapSpells();
    CHECK_EQ(spells.size(), std::size_t(5));
    CHECK_EQ(spells[0], CORRUPTION);
    CHECK_EQ(spells[1], BANE_OF_AGONY);
    CHECK_EQ(spells[2], BANE_OF_DOOM);
    CHECK_EQ(spells[3], SEED_OF_CORRUPTION);
    CHECK_EQ(spells[4], UNSTABLE_AFFLICTION);

    // Each one's bit is its place; nothing noted is 0, and every one of them noted is 31.
    int32 note = 0;
    int32 bit = 1;
    for (uint32 spellId : spells)
    {
        CHECK(!Warlock::SoulSwapNoted(note, spellId));
        CHECK_EQ(Warlock::SoulSwapNote(0, spellId), bit);
        note = Warlock::SoulSwapNote(note, spellId);
        CHECK(Warlock::SoulSwapNoted(note, spellId));
        bit <<= 1;
    }
    CHECK_EQ(note, 31);

    // A bit noted twice is noted once, and a note keeps the others' bits.
    CHECK_EQ(Warlock::SoulSwapNote(Warlock::SoulSwapNote(0, BANE_OF_DOOM), BANE_OF_DOOM), 4);
    int32 const agonyAndUnstable = Warlock::SoulSwapNote(Warlock::SoulSwapNote(0, UNSTABLE_AFFLICTION), BANE_OF_AGONY);
    CHECK_EQ(agonyAndUnstable, 18);
    CHECK(Warlock::SoulSwapNoted(agonyAndUnstable, BANE_OF_AGONY));
    CHECK(Warlock::SoulSwapNoted(agonyAndUnstable, UNSTABLE_AFFLICTION));
    CHECK(!Warlock::SoulSwapNoted(agonyAndUnstable, CORRUPTION));
    CHECK(!Warlock::SoulSwapNoted(agonyAndUnstable, BANE_OF_DOOM));
    CHECK(!Warlock::SoulSwapNoted(agonyAndUnstable, SEED_OF_CORRUPTION));

    // A spell that is none of the five is no bit: noting it changes nothing, and no note holds it. Drain Life, Shadow Bolt,
    // Haunt, Immolate, Curse of Agony's old id, a rank id of the client's data and the buff and the soul themselves.
    for (uint32 spellId : { 0u, 1u, 689u, 686u, 48181u, 348u, 1014u, 87385u, SWAP_BUFF, SOUL, FREE_WINDOW })
    {
        CHECK_EQ(Warlock::SoulSwapNote(0, spellId), 0);
        CHECK_EQ(Warlock::SoulSwapNote(18, spellId), 18);
        CHECK(!Warlock::SoulSwapNoted(31, spellId));
        CHECK(!Warlock::SoulSwapNoted(-1, spellId));
    }

    // The five bits are the five lowest: a word with any other bit set holds no more of the five than the lowest five name.
    CHECK(Warlock::SoulSwapNoted(-1, CORRUPTION));
    CHECK(!Warlock::SoulSwapNoted(32, CORRUPTION));
    CHECK(!Warlock::SoulSwapNoted(32, UNSTABLE_AFFLICTION));
}

TEST(WarlockSoulSwap_TheSourceWordsKeepAGuidWhole)
{
    // A guid is its two halves: the low 32 bits in the first word and the high 32 bits in the second, each as the int32
    // the script word is, so that a half whose top bit is set (a negative word) comes back whole.
    ObjectGuid const guids[] =
    {
        ObjectGuid(uint64(1)),
        ObjectGuid(uint64(0x00000000FFFFFFFFull)),
        ObjectGuid(uint64(0xFFFFFFFF00000000ull)),
        ObjectGuid(uint64(0xF130C3B900000001ull)),
        ObjectGuid(uint64(0x0000000100000000ull)),
        ObjectGuid(uint64(0xFFFFFFFFFFFFFFFFull)),
        ObjectGuid(HIGHGUID_UNIT, uint32(50249), uint32(600003)),
        ObjectGuid(HIGHGUID_PLAYER, uint32(600001)),
    };
    for (ObjectGuid const& guid : guids)
    {
        int32 low = 7;
        int32 high = 7;
        Warlock::SoulSwapSource(guid, low, high);
        CHECK_EQ(uint32(low), uint32(guid.GetRawValue() & 0xFFFFFFFFull));
        CHECK_EQ(uint32(high), uint32(guid.GetRawValue() >> 32));
        CHECK(Warlock::SoulSwapSourceOf(low, high) == guid);
        CHECK_EQ(Warlock::SoulSwapSourceOf(low, high).GetRawValue(), guid.GetRawValue());
    }

    // The empty guid is two words of 0, and two words of 0 are the empty guid: a buff that noted nothing keeps no source.
    int32 low = 7;
    int32 high = 7;
    Warlock::SoulSwapSource(ObjectGuid(), low, high);
    CHECK_EQ(low, 0);
    CHECK_EQ(high, 0);
    CHECK(Warlock::SoulSwapSourceOf(0, 0).IsEmpty());
}

TEST(WarlockSoulSwap_TheSameTargetIsTheUnitTheWordsKeepAndNoOtherAndNoneForNoWords)
{
    ObjectGuid const first(HIGHGUID_UNIT, uint32(50249), uint32(600001));
    ObjectGuid const second(HIGHGUID_UNIT, uint32(50249), uint32(600002));
    ObjectGuid const player(HIGHGUID_PLAYER, uint32(600001));
    int32 low = 0;
    int32 high = 0;
    Warlock::SoulSwapSource(first, low, high);

    // The unit the buff noted is the same target; any other unit, a player among them whose counter is the same, is not.
    CHECK(Warlock::SoulSwapSameTarget(low, high, first));
    CHECK(!Warlock::SoulSwapSameTarget(low, high, second));
    CHECK(!Warlock::SoulSwapSameTarget(low, high, player));

    // Only the whole guid is the same: a unit that differs in one half only is another unit.
    CHECK(!Warlock::SoulSwapSameTarget(low, high + 1, first));
    CHECK(!Warlock::SoulSwapSameTarget(low + 1, high, first));

    // Words of 0 keep no source: no target is the same, the empty guid included.
    CHECK(!Warlock::SoulSwapSameTarget(0, 0, first));
    CHECK(!Warlock::SoulSwapSameTarget(0, 0, ObjectGuid()));
}

TEST(WarlockSoulSwap_TheGlyphGivesSoulSwapItsSecondsAsMilliseconds)
{
    // The glyph's first effect holds 30 (the client's text: "gives Soul Swap a $s1 sec cooldown").
    CHECK_EQ(Warlock::SoulSwapGlyphCooldownMs(30), uint32(30000));
    CHECK_EQ(Warlock::SoulSwapGlyphCooldownMs(1), uint32(1000));

    // A value of 0 or less is no cooldown.
    CHECK_EQ(Warlock::SoulSwapGlyphCooldownMs(0), uint32(0));
    CHECK_EQ(Warlock::SoulSwapGlyphCooldownMs(-1), uint32(0));
    CHECK_EQ(Warlock::SoulSwapGlyphCooldownMs(INT32_MIN), uint32(0));

    // A value too large for the milliseconds is held to the largest uint32.
    CHECK_EQ(Warlock::SoulSwapGlyphCooldownMs(INT32_MAX), uint32(UINT32_MAX));
}

TEST(WarlockSoulSwap_AnExhaleIsRefusedAtTheUnitTheBuffNotedAndNowhereElse)
{
    StoreHeld();
    {
        BareCreature warlock;
        warlock.Be(2961, 610001);
        BareCreature first;
        first.Be(50249, 610002);
        BareCreature second;
        second.Be(50249, 610003);

        // No buff: the row has nothing to say; the engine refuses an Exhale with no buff through 86213's aura restriction.
        CHECK(ExhaleCheck(warlock, &first).IsContinue());

        // The buff of a Soul Swap cast on `first`, the five spells noted or none: Exhale at `first` is refused as a bad
        // target, at `second` it is not, and a cast with no unit target is left to the engine.
        for (int32 note : { 0, 1, 7, 31 })
        {
            SpellAuraHolder* buff = HoldBuff(warlock, note, first.GetObjectGuid());
            SpellHandlerOutcome<SpellCastResult> const same = ExhaleCheck(warlock, &first);
            CHECK(same.IsReturn());
            CHECK(same.GetValue() == SPELL_FAILED_BAD_TARGETS);
            CHECK(ExhaleCheck(warlock, &second).IsContinue());
            CHECK(ExhaleCheck(warlock, NULL).IsContinue());
            warlock.Auras().GetSpellAuraHolderMap().clear();
            delete buff;
        }

        // The buff of a Soul Swap whose hit missed or was immune noted no source: Exhale at either unit is not refused.
        SpellAuraHolder* empty = HoldBuff(warlock, 0, ObjectGuid());
        CHECK(ExhaleCheck(warlock, &first).IsContinue());
        CHECK(ExhaleCheck(warlock, &second).IsContinue());
        warlock.Auras().GetSpellAuraHolderMap().clear();
        delete empty;

        // The buff of another warlock is not his: a holder of 86211 cast by another unit is read by nobody else.
        BareCreature other;
        other.Be(2961, 610004);
        SpellAuraHolder* theirs = Hold(SWAP_BUFF, warlock, other);
        int32 low = 0;
        int32 high = 0;
        Warlock::SoulSwapSource(first.GetObjectGuid(), low, high);
        AuraHandle(*theirs).ScriptWord(SOURCE_LOW_WORD) = low;
        AuraHandle(*theirs).ScriptWord(SOURCE_HIGH_WORD) = high;
        CHECK(ExhaleCheck(warlock, &first).IsContinue());
        warlock.Auras().GetSpellAuraHolderMap().clear();
        delete theirs;
    }
    ForgetHeld();
}

TEST(WarlockSoulSwap_TheOtherRowsLeaveEverythingAsItIsForACasterWithNoBuffAHealOrAnExhaleWithNoTarget)
{
    StoreHeld();
    {
        BareCreature warlock;
        warlock.Be(2961, 610011);
        BareCreature target;
        target.Be(50249, 610012);
        SpellAuraHolder* corruption = Hold(CORRUPTION, target, warlock);
        SpellAuraHolder* agony = Hold(BANE_OF_AGONY, target, warlock);
        SpellAuraHolder* unstable = Hold(UNSTABLE_AFFLICTION, target, warlock);
        SpellRowStorage swapRow;
        SpellRowStorage exhaleRow;
        SpellEntry const& swap = SpellRow(swapRow, SOUL_SWAP);
        SpellEntry const& exhale = SpellRow(exhaleRow, EXHALE);

        // A Soul Swap hit by a caster with no buff (a cast that began no cast of a client: nothing gave him the buff)
        // notes nothing, casts no soul and takes nothing off the target.
        AfterHitContext unbuffed(warlock, target, swap, 1500, false, 0, 0, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SOUL_SWAP, unbuffed).IsContinue());
        CHECK(target.Auras().GetSpellAuraHolder(CORRUPTION, warlock.GetObjectGuid()) == corruption);
        CHECK(target.Auras().GetSpellAuraHolder(BANE_OF_AGONY, warlock.GetObjectGuid()) == agony);
        CHECK(target.Auras().GetSpellAuraHolder(UNSTABLE_AFFLICTION, warlock.GetObjectGuid()) == unstable);

        // With the buff, a heal of that spell leaves the words as they were and the target's holders where they are.
        SpellAuraHolder* buff = HoldBuff(warlock, 0, ObjectGuid());
        AfterHitContext heal(warlock, target, swap, 999, false, 0, 0, true);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SOUL_SWAP, heal).IsContinue());
        CHECK_EQ(AuraHandle(*buff).ScriptWord(NOTE_WORD), 0);
        CHECK_EQ(AuraHandle(*buff).ScriptWord(SOURCE_LOW_WORD), 0);
        CHECK_EQ(AuraHandle(*buff).ScriptWord(SOURCE_HIGH_WORD), 0);
        CHECK(target.Auras().GetSpellAuraHolder(CORRUPTION, warlock.GetObjectGuid()) == corruption);
        warlock.Auras().GetSpellAuraHolderMap().clear();
        delete buff;

        // An Exhale that begins for a caster with no buff casts nothing and notes nothing.
        CastStartContext noBuff(warlock, exhale, &target, 0);
        CHECK(SpellHandlerRegistry::Game().Dispatch<CastStartHook>(EXHALE, noBuff).IsContinue());
        CHECK(warlock.Auras().GetSpellAuraHolderMap().empty());

        // An Exhale with no target leaves the buff's words as they were: the noted set is not spent on a cast that has none.
        SpellAuraHolder* noted = HoldBuff(warlock, 31, target.GetObjectGuid());
        int32 low = AuraHandle(*noted).ScriptWord(SOURCE_LOW_WORD);
        int32 high = AuraHandle(*noted).ScriptWord(SOURCE_HIGH_WORD);
        CastStartContext noTarget(warlock, exhale, NULL, 0);
        CHECK(SpellHandlerRegistry::Game().Dispatch<CastStartHook>(EXHALE, noTarget).IsContinue());
        CHECK_EQ(AuraHandle(*noted).ScriptWord(NOTE_WORD), 31);
        CHECK_EQ(AuraHandle(*noted).ScriptWord(SOURCE_LOW_WORD), low);
        CHECK_EQ(AuraHandle(*noted).ScriptWord(SOURCE_HIGH_WORD), high);
        CHECK(warlock.Auras().GetSpellAuraHolderMap().size() == 1);
        warlock.Auras().GetSpellAuraHolderMap().clear();
        delete noted;

        target.Auras().GetSpellAuraHolderMap().clear();
        delete corruption;
        delete agony;
        delete unstable;
    }
    ForgetHeld();
}
