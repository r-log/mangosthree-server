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

/// Tests of Selfless Healer's part of spells/classes/paladin/holy/WordOfGlory.cpp (the done row and the after-cast row
/// of 85673): the factor the done row multiplies the heal's done total by, (1 + summed modifiers + talent) over
/// (1 + summed modifiers), so that the talent adds to the glyphs' percents the engine takes after the done total; the
/// done row's talent branch (a heal at a friend by a paladin who holds rank 1, rank 2 or both, the direct heal and the
/// heal over time, the percent read from the rank's holder, no spell modifier on a bare unit); what the rows leave
/// alone (a heal at the paladin himself, a heal by one without the talent, a cast with no Holy Power spent). The heal
/// and the buff in play, with the glyph, are scenario 2090's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/classes/paladin/holy/WordOfGlory.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "entities/unit/UnitAuras.h"

#include <cmath>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Word of Glory and the two ranks of Selfless Healer (Spell.dbc), the glyphs that move its heal: Glyph of Word of
    // Glory (+10) and Glyph of the Long Word (-50 on the direct heal), and the buff the talent gives.
    uint32 const kWordOfGlory = 85673;
    uint32 const kRankOne = 85803;
    uint32 const kRankTwo = 85804;
    uint32 const kBuff = 90811;

    // A stand-in for a rank's holder: a spell of the test's store (test range 95030 to 95039) with two dummy effects,
    // the talent's two (the percent more a heal is worth, the percent of damage done a charge gives).
    uint32 const kRankRow = 95035;
    ServerSpell s_rank;
    SpellEffectEntry s_rankEffects[2];

    // Puts the stand-in into the spell store; its two effects once.
    void StoreRankRow()
    {
        static bool stored = false;
        if (!stored)
        {
            for (uint32 i = 0; i < 2; ++i)
            {
                s_rankEffects[i] = SpellEffectEntry();
                s_rankEffects[i].SpellID = kRankRow;
                s_rankEffects[i].EffectIndex = SpellEffectIndex(i);
                s_rankEffects[i].Effect = SPELL_EFFECT_APPLY_AURA;
                s_rankEffects[i].EffectAura = SPELL_AURA_DUMMY;
                s_rankEffects[i].ImplicitTarget_0 = TARGET_SELF;
                AddSpellEffectEntry(&s_rankEffects[i]);
            }
            stored = true;
        }
        s_rank.Entry().ID = kRankRow;
        sSpellStore.SetEntry(kRankRow, &s_rank.Entry());
    }

    // Takes it out of the spell store again.
    void ForgetRankRow()
    {
        sSpellStore.SetEntry(kRankRow, NULL);
    }

    // A holder of the stand-in on `unit` whose effect 0 holds `percent` and effect 1 `perCharge`; the caller puts it in
    // the unit's holder map and deletes it.
    SpellAuraHolder* RankHolder(Unit& unit, int32 percent, int32 perCharge)
    {
        SpellEntry const* entry = &s_rank.Entry();
        SpellAuraHolder* holder = new SpellAuraHolder(entry, &unit, NULL, NULL, NULL);
        int32 points[2] = { percent, perCharge };
        for (uint32 i = 0; i < 2; ++i)
        {
            holder->AddAura(CreateAura(entry, SpellEffectIndex(i), &points[i], holder, &unit), SpellEffectIndex(i));
        }
        return holder;
    }

    bool Near(float a, float b)
    {
        return std::fabs(a - b) < 0.0001f;
    }

    // A paladin with the update fields allocated, who can hold the talent's holder (a bare one).
    class Selfless : public BareCreature
    {
        public:
            Selfless()
            {
                Be(50249, 9);
            }

            // Puts `holder` in his holder map under `spellId`; the test keeps the holder.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    // The done multiplier the done row of 85673 leaves from `done` for a heal by `paladin` at `victim`.
    float DoneAt(SpellHandlerRegistry& registry, Selfless& paladin, Unit& victim, float done, DamageEffectType type)
    {
        SpellRowStorage storage;
        DamageDoneContext ctx(paladin, victim, SpellRow(storage, kWordOfGlory), type, done);
        CHECK(registry.Dispatch<DamageDoneHook>(kWordOfGlory, ctx).IsContinue());
        return done;
    }
}

TEST(PaladinSelflessHealer_TheTalentAddsToTheSummedModifiersAndNeverMultipliesThem)
{
    // Without a glyph: the talent alone, 1.25 at rank 1 and 1.5 at rank 2.
    CHECK(Near(Paladin::SelflessHealerFactor(25, 0.0f), 1.25f));
    CHECK(Near(Paladin::SelflessHealerFactor(50, 0.0f), 1.5f));

    // With Glyph of Word of Glory (+10 percent): 1.6 of the base over the glyph's 1.1 the engine takes after the
    // factor, the talent beside the glyph and not on it (1.65 would be the two multiplied).
    CHECK(Near(Paladin::SelflessHealerFactor(50, 0.1f), 1.6f / 1.1f));
    CHECK(Near(Paladin::SelflessHealerFactor(25, 0.1f), 1.35f / 1.1f));

    // With both glyphs (+10 and -50, the sum -40): 1.1 over 0.6.
    CHECK(Near(Paladin::SelflessHealerFactor(50, -0.4f), 1.1f / 0.6f));
    CHECK(Near(Paladin::SelflessHealerFactor(25, -0.4f), 0.85f / 0.6f));

    // For every sum the engine's modifier takes after the factor leaves the heal at 1 + summed + talent of its base.
    for (float summed : { 0.0f, 0.1f, -0.4f, -0.5f, 0.35f })
    {
        for (int32 percent : { 25, 50 })
        {
            float const factor = Paladin::SelflessHealerFactor(percent, summed);
            CHECK(Near(factor * (1.0f + summed), 1.0f + summed + float(percent) / 100.0f));
        }
    }

    // No talent percent changes nothing; a sum that leaves nothing of the heal (the engine's product is 0 then) leaves
    // the factor at 1, and so does a sum below it.
    CHECK(Near(Paladin::SelflessHealerFactor(0, 0.1f), 1.0f));
    CHECK(Near(Paladin::SelflessHealerFactor(50, -1.0f), 1.0f));
    CHECK(Near(Paladin::SelflessHealerFactor(50, -2.0f), 1.0f));
}

TEST(PaladinSelflessHealer_TheDoneRowLeavesTheDoneTotalAloneForAHealAtHimselfOrWithoutTheTalent)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    BareCreature friendUnit;
    friendUnit.Be(50249, 10);
    HolderStorage holderStorage;
    SpellAuraHolder& talent = EmptyHolder(holderStorage);

    // A paladin without the talent: a heal at a friend, direct or over time, keeps its done total.
    {
        Selfless paladin;
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 1.2f, HEAL), 1.2f));
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 1.2f, DOT), 1.2f));
    }

    // A paladin with the talent heals himself: the row stops at his own guid, before it reads the talent.
    {
        Selfless paladin;
        paladin.HoldAura(kRankTwo, talent);
        CHECK(Near(DoneAt(registry, paladin, paladin, 1.2f, HEAL), 1.2f));
        CHECK(Near(DoneAt(registry, paladin, paladin, 1.0f, DOT), 1.0f));
    }
}

TEST(PaladinSelflessHealer_TheDoneRowAddsTheRanksPercentForAHealAtAFriendDirectOrOverTime)
{
    StoreRankRow();
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    BareCreature friendUnit;
    friendUnit.Be(50249, 10);

    // Rank 2 (50, 4): a bare unit holds no spell modifier of the heal, so the sum is 0 and the heal is worth 1.5 times
    // the done total, the direct heal and the heal over time alike; the buff's 4 is the second effect, not read here.
    {
        Selfless paladin;
        SpellAuraHolder* rank = RankHolder(paladin, 50, 4);
        paladin.HoldAura(kRankTwo, *rank);
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 1.2f, HEAL), 1.8f));
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 1.0f, DOT), 1.5f));
        // himself, the same paladin: nothing (the row stops at his own guid)
        CHECK(Near(DoneAt(registry, paladin, paladin, 1.2f, HEAL), 1.2f));
        delete rank;
    }

    // Rank 1 (25, 2): 1.25.
    {
        Selfless paladin;
        SpellAuraHolder* rank = RankHolder(paladin, 25, 2);
        paladin.HoldAura(kRankOne, *rank);
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 1.0f, HEAL), 1.25f));
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 2.0f, DOT), 2.5f));
        delete rank;
    }

    // Both held (a respec's leftover): the second rank counts, once.
    {
        Selfless paladin;
        SpellAuraHolder* one = RankHolder(paladin, 25, 2);
        SpellAuraHolder* two = RankHolder(paladin, 50, 4);
        paladin.HoldAura(kRankOne, *one);
        paladin.HoldAura(kRankTwo, *two);
        CHECK(Near(DoneAt(registry, paladin, friendUnit, 1.0f, HEAL), 1.5f));
        delete one;
        delete two;
    }
    ForgetRankRow();
}

TEST(PaladinSelflessHealer_NoEventReachesTheTalentsProcSoTheBuffIsTheAfterCastRowsAlone)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    BareCreature paladin;
    paladin.Be(50249, 11);
    BareCreature friendUnit;
    friendUnit.Be(50249, 12);
    HolderStorage holderStorage;

    // Each rank refuses every event the dummy proc would reach, a positive spell of the paladin's own among them: the
    // engine's cast of the trigger the talent's data names (Selfless with base points of 0) never lands, so no inert
    // holder takes the place of the after-cast row's.
    for (uint32 rank : { kRankOne, kRankTwo })
    {
        for (uint32 flag : { uint32(PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL), uint32(PROC_FLAG_SUCCESSFUL_MELEE_HIT) })
        {
            SpellRowStorage ranked;
            SpellRowStorage procSpell;
            CheckProcContext ctx(paladin, &friendUnit, SpellRow(ranked, rank), AuraHandle(EmptyHolder(holderStorage)),
                                 &SpellRow(procSpell, kWordOfGlory), flag, PROC_EX_NORMAL_HIT, 0);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
            CHECK(outcome.IsReturn());
            CHECK(!outcome.GetValue());
        }
    }
    // The buff and the spell itself hold no such row.
    CHECK(registry.Find<CheckProcHook>(kBuff) == NULL);
    CHECK(registry.Find<CheckProcHook>(kWordOfGlory) == NULL);
}

TEST(PaladinSelflessHealer_TheAfterCastRowCastsNothingWithoutTheTalentOrAnyHolyPowerSpent)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    CHECK(registry.Find<AfterCastHook>(kWordOfGlory) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(kWordOfGlory) == registry.Find<AfterCastHook>(kWordOfGlory));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), kWordOfGlory)));

    // The talent and its buff hold no row of the after-cast hook: the row is the spell's.
    for (uint32 spellId : { kRankOne, kRankTwo, kBuff })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), spellId)));
    }

    // A cast that spent no Holy Power (a context made outside a cast spent none), at a friend, himself or no one, gives
    // no buff to a paladin with the talent or without it.
    BareCreature friendUnit;
    friendUnit.Be(50249, 10);
    HolderStorage holderStorage;
    SpellAuraHolder& talent = EmptyHolder(holderStorage);
    for (bool withTalent : { false, true })
    {
        Selfless paladin;
        if (withTalent)
        {
            paladin.HoldAura(kRankTwo, talent);
        }
        for (Unit* target : { static_cast<Unit*>(&friendUnit), static_cast<Unit*>(&paladin), static_cast<Unit*>(NULL) })
        {
            SpellRowStorage storage;
            AfterCastContext ctx(paladin, SpellRow(storage, kWordOfGlory), 0, target, false, 0.0f, 0.0f, 0.0f, 0);
            CHECK(registry.Dispatch<AfterCastHook>(kWordOfGlory, ctx).IsContinue());
        }
        CHECK(!paladin.Auras().HasAura(kBuff));
    }
}
