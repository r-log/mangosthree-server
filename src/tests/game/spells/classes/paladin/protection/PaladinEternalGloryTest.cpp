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

/// Tests of spells/classes/paladin/protection/EternalGlory.cpp: the file registers no row of its own, the ids it names
/// are the client's (87163 and 87164 with 15 and 30 in their dummy effect, the refund 88676 with a recovery time of
/// 15000 ms), what one roll gives (nothing on a cooldown or a failed roll, else the Divine Purpose a free cast keeps
/// or the Holy Power a paid cast spent), the launch row (no talent: Divine Purpose is spent as before; no Divine
/// Purpose: the word is 0; a free cast whose roll lands keeps the aura and starts the refund's cooldown by hand;
/// a refund on its cooldown asks no roll) and the after-cast row (the word is cleared; a cast that spent nothing
/// refunds nothing). The refund cast in play is scenarios 2195 and 2196.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/unit/UnitCasting.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/classes/paladin/holy/WordOfGlory.h"
#include "spells/classes/paladin/protection/EternalGlory.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/LaunchHook.h"
#include "entities/unit/UnitAuras.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const kWordOfGlory = 85673;
    uint32 const kRankOne = 87163;
    uint32 const kRankTwo = 87164;
    uint32 const kRefund = 88676;
    uint32 const kDivinePurpose = 90174;

    // A stand-in for a rank's holder: a spell of the test's store (test range 95030 to 95039) with one dummy effect.
    uint32 const kRankRow = 95037;
    ServerSpell s_rank;
    SpellEffectEntry s_rankEffect;

    void StoreRankRow()
    {
        static bool stored = false;
        if (!stored)
        {
            s_rankEffect = SpellEffectEntry();
            s_rankEffect.SpellID = kRankRow;
            s_rankEffect.EffectIndex = EFFECT_INDEX_0;
            s_rankEffect.Effect = SPELL_EFFECT_APPLY_AURA;
            s_rankEffect.EffectAura = SPELL_AURA_DUMMY;
            s_rankEffect.ImplicitTarget_0 = TARGET_SELF;
            AddSpellEffectEntry(&s_rankEffect);
            stored = true;
        }
        s_rank.Entry().ID = kRankRow;
        sSpellStore.SetEntry(kRankRow, &s_rank.Entry());
    }

    void ForgetRankRow()
    {
        sSpellStore.SetEntry(kRankRow, NULL);
    }

    // A holder of the stand-in on `unit` whose effect 0 holds `percent`; the caller holds and deletes it.
    SpellAuraHolder* RankHolder(Unit& unit, int32 percent)
    {
        SpellEntry const* entry = &s_rank.Entry();
        SpellAuraHolder* holder = new SpellAuraHolder(entry, &unit, NULL, NULL, NULL);
        int32 points = percent;
        holder->AddAura(CreateAura(entry, EFFECT_INDEX_0, &points, holder, &unit), EFFECT_INDEX_0);
        return holder;
    }

    class Glorious : public BareCreature
    {
        public:
            Glorious()
            {
                Be(50249, 9);
            }

            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }

            bool RefundOnCooldown()
            {
                return Casting().GetSpellCooldownMgr().HasSpellCooldown(kRefund, WorldClock::NowUnixMs());
            }
    };

    // The forced roll source of the test: answers `s_answer` for every roll and counts them, with the id it was asked.
    bool s_answer = false;
    uint32 s_asked = 0;
    uint32 s_askedRank = 0;

    bool Source(ObjectGuid /*owner*/, uint32 auraSpellId, bool& lands)
    {
        ++s_asked;
        s_askedRank = auraSpellId;
        lands = s_answer;
        return true;
    }

    void Force(bool lands)
    {
        s_answer = lands;
        s_asked = 0;
        s_askedRank = 0;
        Combat::SetForcedProcSource(&Source);
    }

    void Unforce()
    {
        Combat::SetForcedProcSource(NULL);
    }

    // Whether the launch row of the talent keeps Divine Purpose: the leaf alone, since the spend itself is Divine
    // Purpose's own test (a stand-in holder is no aura to remove).
    bool Keeps(Unit& paladin)
    {
        SpellRowStorage storage;
        LaunchContext ctx(paladin, SpellRow(storage, kWordOfGlory), 0);
        return Paladin::EternalGloryLaunch(ctx);
    }
}

TEST(PaladinEternalGlory_TheFileRegistersNoRowAndNamesTheClientsIds)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterEternalGlory(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));

    // The ranks (15 and 30 in effect 0, icon 2944, passive), the refund (an energize of power 9, base points 0,
    // recovery 15000 ms, on the caster) and Divine Purpose's free cast (90174), 4.3.4.
    CHECK_EQ(Paladin::ETERNAL_GLORY_RANKS[0], kRankTwo);
    CHECK_EQ(Paladin::ETERNAL_GLORY_RANKS[1], kRankOne);
    CHECK_EQ(Paladin::ETERNAL_GLORY_REFUND, kRefund);
    CHECK_EQ(Paladin::ETERNAL_GLORY_COOLDOWN_SECONDS, uint32(15));
    CHECK_EQ(Paladin::DIVINE_PURPOSE_AURA, kDivinePurpose);

    // Word of Glory's rows stay eight: the talent has none of its own.
    SpellHandlerRegistry wordOfGlory;
    CHECK_EQ(Paladin::RegisterWordOfGlory(wordOfGlory), uint32(8));
    for (uint32 spellId : { kRankOne, kRankTwo, kRefund })
    {
        CHECK(wordOfGlory.Find<LaunchHook>(spellId) == NULL);
        CHECK(wordOfGlory.Find<AfterCastHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(LaunchHook::Key), spellId)));
    }
}

TEST(PaladinEternalGlory_OneRollGivesNothingOnACooldownOrAFailedRollElseWhatTheCastWas)
{
    using Paladin::EternalGloryEffect;
    for (bool free : { false, true })
    {
        CHECK(Paladin::EternalGloryOutcome(free, true, true) == EternalGloryEffect::NOTHING);
        CHECK(Paladin::EternalGloryOutcome(free, true, false) == EternalGloryEffect::NOTHING);
        CHECK(Paladin::EternalGloryOutcome(free, false, false) == EternalGloryEffect::NOTHING);
    }

    // A free cast keeps its Divine Purpose and gives no Holy Power; a paid cast gets what it spent back.
    CHECK(Paladin::EternalGloryOutcome(true, false, true) == EternalGloryEffect::KEEPS_PURPOSE);
    CHECK(Paladin::EternalGloryOutcome(false, false, true) == EternalGloryEffect::REFUNDS_POWER);
}

TEST(PaladinEternalGlory_TheLaunchRowKeepsNothingWithoutTheTalentOrWithoutDivinePurpose)
{
    StoreRankRow();
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    Force(true);
    {
        // no talent: Divine Purpose is spent as before, no roll asked, no cooldown started
        HolderStorage purposeStorage;
        Glorious paladin;
        paladin.HoldAura(kDivinePurpose, EmptyHolder(purposeStorage));
        CHECK(!Keeps(paladin));
        CHECK(paladin.Auras().HasAura(kDivinePurpose));
        CHECK_EQ(s_asked, uint32(0));
        CHECK(!paladin.RefundOnCooldown());
    }
    {
        // the talent without Divine Purpose: nothing to keep, no roll asked, the word is 0
        Glorious paladin;
        SpellAuraHolder* rank = RankHolder(paladin, 30);
        paladin.HoldAura(kRankTwo, *rank);
        AuraHandle(*rank).ScriptWord(EFFECT_INDEX_0) = 1;
        CHECK(!Keeps(paladin));
        CHECK_EQ(AuraHandle(*rank).ScriptWord(EFFECT_INDEX_0), 0);
        SpellRowStorage storage;
        LaunchContext ctx(paladin, SpellRow(storage, kWordOfGlory), 0);
        CHECK(registry.Dispatch<LaunchHook>(kWordOfGlory, ctx).IsContinue());
        CHECK_EQ(s_asked, uint32(0));
        CHECK(!paladin.RefundOnCooldown());
        delete rank;
    }
    Unforce();
    ForgetRankRow();
}

TEST(PaladinEternalGlory_AFreeCastWhoseRollLandsKeepsDivinePurposeAndStartsTheCooldown)
{
    StoreRankRow();
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);

    // The roll lands: the aura stays, the word notes the free cast, the refund is on its 15 s cooldown, and the roll
    // was asked at the rank's own id and chance.
    {
        HolderStorage purposeStorage;
        Glorious paladin;
        SpellAuraHolder* rank = RankHolder(paladin, 30);
        paladin.HoldAura(kRankTwo, *rank);
        paladin.HoldAura(kDivinePurpose, EmptyHolder(purposeStorage));
        Force(true);
        CHECK(Keeps(paladin));
        CHECK_EQ(AuraHandle(*rank).ScriptWord(EFFECT_INDEX_0), 1);
        CHECK_EQ(s_asked, uint32(1));
        CHECK_EQ(s_askedRank, kRankTwo);
        CHECK(paladin.RefundOnCooldown());

        // At once again: the refund is on its cooldown, so no roll is asked and Divine Purpose is not kept.
        Force(true);
        CHECK(!Keeps(paladin));
        CHECK_EQ(s_asked, uint32(0));
        CHECK_EQ(AuraHandle(*rank).ScriptWord(EFFECT_INDEX_0), 1);
        delete rank;
    }

    // The roll fails: Divine Purpose is not kept, no cooldown, and the word still notes the free cast (the after-cast
    // row reads it and gives no Holy Power for a free cast).
    {
        HolderStorage purposeStorage;
        Glorious paladin;
        SpellAuraHolder* rank = RankHolder(paladin, 15);
        paladin.HoldAura(kRankOne, *rank);
        paladin.HoldAura(kDivinePurpose, EmptyHolder(purposeStorage));
        Force(false);
        CHECK(!Keeps(paladin));
        CHECK_EQ(s_asked, uint32(1));
        CHECK_EQ(s_askedRank, kRankOne);
        CHECK(!paladin.RefundOnCooldown());
        CHECK_EQ(AuraHandle(*rank).ScriptWord(EFFECT_INDEX_0), 1);
        delete rank;
    }
    Unforce();
    ForgetRankRow();
}

TEST(PaladinEternalGlory_TheAfterCastRowClearsTheWordAndRefundsNothingForACastThatSpentNone)
{
    StoreRankRow();
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    Force(true);
    BareCreature friendUnit;
    friendUnit.Be(50249, 10);
    for (bool withTalent : { false, true })
    {
        Glorious paladin;
        SpellAuraHolder* rank = RankHolder(paladin, 30);
        if (withTalent)
        {
            paladin.HoldAura(kRankTwo, *rank);
            AuraHandle(*rank).ScriptWord(EFFECT_INDEX_0) = 1;
        }
        // a context made outside a cast spent no Holy Power: at a friend, himself or no one, no roll is asked
        for (Unit* target : { static_cast<Unit*>(&friendUnit), static_cast<Unit*>(&paladin), static_cast<Unit*>(NULL) })
        {
            SpellRowStorage storage;
            AfterCastContext ctx(paladin, SpellRow(storage, kWordOfGlory), 0, target, false, 0.0f, 0.0f, 0.0f, 0);
            CHECK(registry.Dispatch<AfterCastHook>(kWordOfGlory, ctx).IsContinue());
        }
        CHECK_EQ(s_asked, uint32(0));
        CHECK_EQ(AuraHandle(*rank).ScriptWord(EFFECT_INDEX_0), 0);
        CHECK(!paladin.RefundOnCooldown());
        delete rank;
    }
    Unforce();
    ForgetRankRow();
}
