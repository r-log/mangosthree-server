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

/// Tests of the files that keep the warlock's demon: demonology/HealthFunnel.cpp (the cost Improved Health Funnel cuts, and
/// the damage cut 60955 / 60956 that the funnel's aura on the demon brings and takes with it), demonology/SoulLink.cpp (the
/// 25 percent of Soul Link with Glyph of Soul Link) and demonology/DemonSoul.cpp (the end of the Voidwalker's threat
/// redirection). The rows they register, in the game's table and the golden; the leaves at their edges; the rows run through
/// the game's table on bare units (a bare unit has no world to cast in, so the cast of the damage cut is the scenarios',
/// 1349 to 1352: the tests run the rows at the events that cast nothing).

#include "TestHarness.h"
#include "Auth/BigNumber.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/warlock/demonology/DemonSoul.h"
#include "spells/classes/warlock/demonology/HealthFunnel.h"
#include "spells/classes/warlock/demonology/SoulLink.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Player.h"
#include "PlayerRegistry.h"
#include "WorldSession.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <utility>

namespace
{
    uint32 const HEALTH_FUNNEL = 755;
    uint32 const IMPROVED_HEALTH_FUNNEL_1 = 18703;
    uint32 const IMPROVED_HEALTH_FUNNEL_2 = 18704;
    uint32 const FUNNEL_CUT_1 = 60955;
    uint32 const FUNNEL_CUT_2 = 60956;
    uint32 const SOUL_LINK_AURA = 25228;
    uint32 const SOUL_LINK = 19028;
    uint32 const GLYPH_OF_SOUL_LINK = 63312;
    uint32 const DEMON_SOUL = 77801;
    uint32 const VOIDWALKER_POWER = 79464;
    uint32 const DEMON_SOUL_FELHUNTER = 79460;

    // Spells of the tests' own: the row that holds Health Funnel's cost (effect 2: 1), the talent's two ranks and the
    // glyph. The effect table the tests add to is global, so no id is another test file's.
    uint32 const FUNNEL_ROW = 94581;
    uint32 const TALENT_RANK_1 = 94582;
    uint32 const TALENT_RANK_2 = 94583;
    uint32 const GLYPH_ROW = 94584;

    // The guid parts of the units the tests stand a warlock and his demon up as.
    uint32 const WARLOCK_LOW = 600081;
    uint32 const WARLOCK_COUNTER = 600082;
    uint32 const DEMON_COUNTER = 600083;
    uint32 const VOIDWALKER_ENTRY = 1860;
    uint32 const WARLOCK_ENTRY = 600084;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature() : Creature(CREATURE_SUBTYPE_GENERIC)
            {
                _InitValues();
            }

            ~BareCreature()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
            }

            // The unit of `guid` made his owner.
            void BeOwnedBy(ObjectGuid guid)
            {
                SetGuidValue(UNIT_FIELD_SUMMONEDBY, guid);
            }

            // Puts `holder` in the holder map under `spellId`, as Unit::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
            }

            // Lets go of every holder, which the caller then owns again.
            void ForgetAuras()
            {
                m_auras.Holders().clear();
            }
    };

    // A player of the class `classId` and the low guid `guidLow`; once it arrives it is flagged in world and registered, so
    // that a guid lookup finds it, until it leaves.
    class BarePlayer : public Player
    {
        public:
            BarePlayer(WorldSession& session, uint32 guidLow, uint8 classId) : Player(&session), m_arrived(false)
            {
                Object::_Create(guidLow, 0, HIGHGUID_PLAYER);
                SetByteValue(UNIT_FIELD_BYTES_0, 1, classId);
            }

            ~BarePlayer()
            {
                Leave();
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            void Arrive()
            {
                Object::AddToWorld();
                sPlayerRegistry.Add(this);
                m_arrived = true;
            }

            void Leave()
            {
                if (m_arrived)
                {
                    sPlayerRegistry.Remove(this);
                    Object::RemoveFromWorld();
                    m_arrived = false;
                }
            }

            // Puts `holder` in the holder map under `spellId`, as Unit::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
            }

            // Lets go of every holder, which the caller then owns again.
            void ForgetAuras()
            {
                m_auras.Holders().clear();
            }

        private:
            bool m_arrived;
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

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the contexts.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // Health Funnel's cost effect (effect 2: 1), put in the effect table once, as the client's data holds it.
    void StoreFunnelEffect()
    {
        static SpellEffectEntry cost;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        cost = SpellEffectEntry();
        cost.SpellID = FUNNEL_ROW;
        cost.EffectIndex = EFFECT_INDEX_2;
        cost.Effect = 0;
        cost.EffectBasePoints = 1;
        AddSpellEffectEntry(&cost);
    }

    // A spell of the tests' own with an aura at its first and at its second effect: the stand-in of a talent's rank or of
    // a glyph. Its rows are put into the effect table once, and into the spell store for as long as the stand-in lives.
    class StandIn
    {
        public:
            StandIn(uint32 spellId, AuraType firstAura, int32 firstPoints, AuraType secondAura, int32 secondPoints)
                : m_id(spellId)
            {
                m_spell.Entry().ID = spellId;
                SpellEffectEntry& first = m_spell.effect;
                first = SpellEffectEntry();
                first.SpellID = spellId;
                first.EffectIndex = EFFECT_INDEX_0;
                first.Effect = SPELL_EFFECT_APPLY_AURA;
                first.EffectAura = firstAura;
                first.EffectBasePoints = firstPoints;
                first.ImplicitTarget_0 = TARGET_SELF;
                AddSpellEffectEntry(&first);
                m_second = SpellEffectEntry();
                m_second.SpellID = spellId;
                m_second.EffectIndex = EFFECT_INDEX_1;
                m_second.Effect = SPELL_EFFECT_APPLY_AURA;
                m_second.EffectAura = secondAura;
                m_second.EffectBasePoints = secondPoints;
                m_second.ImplicitTarget_0 = TARGET_SELF;
                AddSpellEffectEntry(&m_second);
                sSpellStore.SetEntry(spellId, &m_spell.Entry());
            }

            ~StandIn()
            {
                sSpellStore.SetEntry(m_id, NULL);
            }

            // A holder of the stand-in on `target`, made through its constructor with no caster, so the target is its
            // caster, with an aura through CreateAura at each of its two effects: the amounts are the base points.
            SpellAuraHolder* HolderOn(Unit& target)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(&m_spell.Entry(), &target, NULL, NULL, NULL);
                for (int32 eff = 0; eff < 2; ++eff)
                {
                    int32 basePoints = eff == 0 ? m_spell.effect.EffectBasePoints : m_second.EffectBasePoints;
                    holder->AddAura(CreateAura(&m_spell.Entry(), SpellEffectIndex(eff), &basePoints, holder, &target),
                                    SpellEffectIndex(eff));
                }
                return holder;
            }

        private:
            uint32 m_id;
            ServerSpell m_spell;
            SpellEffectEntry m_second;
    };

    // Two zeroed spells under the ids of the funnel's damage cuts, in the spell store for as long as the object lives, so
    // that a holder of either can be made on a bare unit and taken off it.
    class StoredCuts
    {
        public:
            StoredCuts()
            {
                m_first.Entry().ID = FUNNEL_CUT_1;
                m_second.Entry().ID = FUNNEL_CUT_2;
                sSpellStore.SetEntry(FUNNEL_CUT_1, &m_first.Entry());
                sSpellStore.SetEntry(FUNNEL_CUT_2, &m_second.Entry());
            }

            ~StoredCuts()
            {
                sSpellStore.SetEntry(FUNNEL_CUT_1, NULL);
                sSpellStore.SetEntry(FUNNEL_CUT_2, NULL);
            }

            // A holder of the cut `rank` (1 or 2) on `target`, made through its constructor with no caster, and put in the
            // target's holder map.
            SpellAuraHolder* HeldOn(BareCreature& target, uint32 rank)
            {
                ServerSpell& spell = rank == 1 ? m_first : m_second;
                SpellAuraHolder* holder = new SpellAuraHolder(&spell.Entry(), &target, NULL, NULL, NULL);
                target.HoldAura(rank == 1 ? FUNNEL_CUT_1 : FUNNEL_CUT_2, *holder);
                return holder;
            }

        private:
            ServerSpell m_first;
            ServerSpell m_second;
    };
}

TEST(WarlockDemonKeepers_HealthFunnelsCostIsTheThirdEffectsShareCutByImprovedHealthFunnel)
{
    // The client's number, 1 of the maximum health, with no talent, with rank 1 (-10 percent) and with rank 2 (-20): 1000,
    // 900 and 800 of a maximum of 100000.
    CHECK_EQ(Warlock::HealthFunnelCost(100000, 100000, 1, 0), uint32(1000));
    CHECK_EQ(Warlock::HealthFunnelCost(100000, 100000, 1, -10), uint32(900));
    CHECK_EQ(Warlock::HealthFunnelCost(100000, 100000, 1, -20), uint32(800));

    // The fraction is cut off once, after the modifier: a maximum of 199 costs 1 at 80 percent of 1, one of 99 costs 0, and
    // one of 12345 costs 98 (98.76).
    CHECK_EQ(Warlock::HealthFunnelCost(199, 199, 1, -20), uint32(1));
    CHECK_EQ(Warlock::HealthFunnelCost(99, 99, 1, -20), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(12345, 12345, 1, -20), uint32(98));

    // The cost is held to the health he has, and a health equal to the cost is the tick that kills him.
    CHECK_EQ(Warlock::HealthFunnelCost(500, 100000, 1, -20), uint32(500));
    CHECK_EQ(Warlock::HealthFunnelCost(800, 100000, 1, -20), uint32(800));
    CHECK_EQ(Warlock::HealthFunnelCost(801, 100000, 1, -20), uint32(800));
    CHECK_EQ(Warlock::HealthFunnelCost(0, 100000, 1, -20), uint32(0));

    // A percent of 0 or less costs nothing, and so does a modifier that takes the whole cost off or more; a modifier that
    // raises the cost is taken as it stands, and the largest numbers wrap nowhere.
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 100000, 0, -20), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 100000, -1, -20), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 100000, 1, -100), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 100000, 1, -150), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(100000, 100000, 1, 50), uint32(1500));
    CHECK_EQ(Warlock::HealthFunnelCost(UINT32_MAX, UINT32_MAX, 1, 0), uint32(42949672));
    CHECK_EQ(Warlock::HealthFunnelCost(UINT32_MAX, UINT32_MAX, 1, -20), uint32(34359738));
}

TEST(WarlockDemonKeepers_HealthFunnelTakesTheCutCostFromHisHealth)
{
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, FUNNEL_ROW);
    BareCreature warlock;
    warlock.SetMaxHealth(100000);

    // With no talent: 1000 a tick; with rank 2: 800; with rank 1: 900.
    warlock.SetHealth(100000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, 0), uint32(1000));
    CHECK_EQ(warlock.GetHealth(), uint32(99000));
    warlock.SetHealth(100000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, -20), uint32(800));
    CHECK_EQ(warlock.GetHealth(), uint32(99200));
    warlock.SetHealth(100000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, -10), uint32(900));
    CHECK_EQ(warlock.GetHealth(), uint32(99100));

    // A modifier of the whole cost pays nothing.
    warlock.SetHealth(100000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, -100), uint32(0));
    CHECK_EQ(warlock.GetHealth(), uint32(100000));
}

TEST(WarlockDemonKeepers_ImprovedHealthFunnelGivesTheCutOfTheHighestRankHeld)
{
    CHECK_EQ(Warlock::ImprovedHealthFunnelAura(true, false), FUNNEL_CUT_1);
    CHECK_EQ(Warlock::ImprovedHealthFunnelAura(false, true), FUNNEL_CUT_2);
    CHECK_EQ(Warlock::ImprovedHealthFunnelAura(true, true), FUNNEL_CUT_2);
    CHECK_EQ(Warlock::ImprovedHealthFunnelAura(false, false), uint32(0));
}

TEST(WarlockDemonKeepers_GlyphOfSoulLinkAddsItsFirstEffectsAmount)
{
    // The client's number, 5: 25 percent for 20.
    CHECK_EQ(Warlock::SoulLinkGlyphBonus(5), 5);
    CHECK_EQ(Warlock::SoulLinkGlyphBonus(0), 0);
    // A negative amount adds nothing.
    CHECK_EQ(Warlock::SoulLinkGlyphBonus(-5), 0);
}

TEST(WarlockDemonKeepers_TheFilesHoldTheirRowsInTheGameAndTheGoldenHoldsTheirKeys)
{
    // Health Funnel: the periodic-tick, aura-apply and aura-remove rows of 755; Soul Link: the aura-amount row of 25228;
    // Demon Soul: the after-cast row of 77801 and the aura-remove row of 79464. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterHealthFunnel(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterSoulLink(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterDemonSoul(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PeriodicTickHook>(HEALTH_FUNNEL) != NULL);
    CHECK(game.Find<PeriodicTickHook>(HEALTH_FUNNEL) == registry.Find<PeriodicTickHook>(HEALTH_FUNNEL));
    CHECK(registry.Find<AuraApplyHook>(HEALTH_FUNNEL) != NULL);
    CHECK(game.Find<AuraApplyHook>(HEALTH_FUNNEL) == registry.Find<AuraApplyHook>(HEALTH_FUNNEL));
    CHECK(registry.Find<AuraRemoveHook>(HEALTH_FUNNEL) != NULL);
    CHECK(game.Find<AuraRemoveHook>(HEALTH_FUNNEL) == registry.Find<AuraRemoveHook>(HEALTH_FUNNEL));
    CHECK(registry.Find<AuraAmountHook>(SOUL_LINK_AURA) != NULL);
    CHECK(game.Find<AuraAmountHook>(SOUL_LINK_AURA) == registry.Find<AuraAmountHook>(SOUL_LINK_AURA));
    CHECK(registry.Find<AfterCastHook>(DEMON_SOUL) != NULL);
    CHECK(game.Find<AfterCastHook>(DEMON_SOUL) == registry.Find<AfterCastHook>(DEMON_SOUL));
    CHECK(registry.Find<AuraRemoveHook>(VOIDWALKER_POWER) != NULL);
    CHECK(game.Find<AuraRemoveHook>(VOIDWALKER_POWER) == registry.Find<AuraRemoveHook>(VOIDWALKER_POWER));

    // The four keys this change adds, and the two it leaves, are in the golden.
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), HEALTH_FUNNEL)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), HEALTH_FUNNEL)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), SOUL_LINK_AURA)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), VOIDWALKER_POWER)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), HEALTH_FUNNEL)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), DEMON_SOUL)));

    // The talent, the damage cuts, Soul Link's spell, the glyph and the other demons' powers hold none of these rows, and
    // the funnel holds no after-cast row.
    for (uint32 spellId : { IMPROVED_HEALTH_FUNNEL_1, IMPROVED_HEALTH_FUNNEL_2, FUNNEL_CUT_1, FUNNEL_CUT_2, SOUL_LINK,
                            GLYPH_OF_SOUL_LINK, DEMON_SOUL_FELHUNTER })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
        CHECK(game.Find<AuraAmountHook>(spellId) == NULL);
    }
    CHECK(game.Find<AfterCastHook>(HEALTH_FUNNEL) == NULL);
    CHECK(game.Find<AuraAmountHook>(HEALTH_FUNNEL) == NULL);
    CHECK(game.Find<AuraApplyHook>(SOUL_LINK_AURA) == NULL);
    CHECK(game.Find<AuraRemoveHook>(SOUL_LINK_AURA) == NULL);
    CHECK(game.Find<AuraApplyHook>(VOIDWALKER_POWER) == NULL);
}

TEST(WarlockDemonKeepers_HealthFunnelsTickCostsWhatHisImprovedHealthFunnelLeaves)
{
    StoreFunnelEffect();
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, FUNNEL_ROW);
    StandIn rankOne(TALENT_RANK_1, SPELL_AURA_ADD_PCT_MODIFIER, 10, SPELL_AURA_ADD_PCT_MODIFIER, -10);
    StandIn rankTwo(TALENT_RANK_2, SPELL_AURA_ADD_PCT_MODIFIER, 20, SPELL_AURA_ADD_PCT_MODIFIER, -20);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    warlock.SetMaxHealth(1000);
    BareCreature demon;
    demon.Be(VOIDWALKER_ENTRY, DEMON_COUNTER);
    demon.SetMaxHealth(1000);
    demon.SetHealth(500);
    uint32 heal = 60;

    // No talent: 1 percent of 1000, 10 a tick.
    warlock.SetHealth(1000);
    PeriodicTickContext plain(demon, &warlock, funnel, EFFECT_INDEX_0, AuraHandle(holder), heal, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, plain).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(990));

    // Rank 1 (-10 percent of the cost: 9) as the unit holds it under 18703, whose second effect holds the -10.
    SpellAuraHolder* first = rankOne.HolderOn(warlock);
    warlock.HoldAura(IMPROVED_HEALTH_FUNNEL_1, *first);
    warlock.SetHealth(1000);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, plain).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(991));

    // Rank 2 as well: the highest rank held answers (-20 percent: 8).
    SpellAuraHolder* second = rankTwo.HolderOn(warlock);
    warlock.HoldAura(IMPROVED_HEALTH_FUNNEL_2, *second);
    warlock.SetHealth(1000);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, plain).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(992));
    CHECK_EQ(demon.GetHealth(), uint32(500));
    CHECK_EQ(heal, uint32(60));

    warlock.ForgetAuras();
    delete first;
    delete second;
}

TEST(WarlockDemonKeepers_HealthFunnelsAuraOnTheDemonCastsNothingWhereTheCutIsNotDue)
{
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, HEALTH_FUNNEL);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    BareCreature demon;
    demon.Be(VOIDWALKER_ENTRY, DEMON_COUNTER);

    // A warlock who holds neither rank, at the call after the holder is added: no cut is cast (a bare unit has no world to
    // cast in, so a cast here would be the test's own end).
    AuraApplyContext plain(demon, &warlock, funnel, AuraHandle(holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(HEALTH_FUNNEL, plain).IsContinue());

    // The call before the holder is added, the warlock's own holder (his target is his caster) and an aura with no caster
    // cast nothing either, the talent held or not.
    StandIn rankTwo(TALENT_RANK_2, SPELL_AURA_ADD_PCT_MODIFIER, 20, SPELL_AURA_ADD_PCT_MODIFIER, -20);
    SpellAuraHolder* talent = rankTwo.HolderOn(warlock);
    warlock.HoldAura(IMPROVED_HEALTH_FUNNEL_2, *talent);
    AuraApplyContext before(demon, &warlock, funnel, AuraHandle(holder), false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(HEALTH_FUNNEL, before).IsContinue());
    AuraApplyContext onWarlock(warlock, &warlock, funnel, AuraHandle(holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(HEALTH_FUNNEL, onWarlock).IsContinue());
    AuraApplyContext orphan(demon, NULL, funnel, AuraHandle(holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(HEALTH_FUNNEL, orphan).IsContinue());

    warlock.ForgetAuras();
    delete talent;
}

TEST(WarlockDemonKeepers_HealthFunnelsAuraLeavingTheDemonTakesBothCutsOffIt)
{
    StoredCuts cuts;
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, HEALTH_FUNNEL);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    BareCreature demon;
    demon.Be(VOIDWALKER_ENTRY, DEMON_COUNTER);

    // Whatever the mode the funnel's holder on the demon leaves by, the cut of either rank leaves the demon with it.
    AuraRemoveMode const modes[] = { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL,
                                     AURA_REMOVE_BY_DEATH };
    for (AuraRemoveMode mode : modes)
    {
        cuts.HeldOn(demon, 1);
        cuts.HeldOn(demon, 2);
        CHECK(demon.GetSpellAuraHolder(FUNNEL_CUT_1) != NULL);
        CHECK(demon.GetSpellAuraHolder(FUNNEL_CUT_2) != NULL);
        AuraRemoveContext ends(demon, &warlock, funnel, AuraHandle(holder), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(HEALTH_FUNNEL, ends).IsContinue());
        CHECK(demon.GetSpellAuraHolder(FUNNEL_CUT_1) == NULL);
        CHECK(demon.GetSpellAuraHolder(FUNNEL_CUT_2) == NULL);
    }

    // The same when the caster is not found.
    cuts.HeldOn(demon, 2);
    AuraRemoveContext lost(demon, NULL, funnel, AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(HEALTH_FUNNEL, lost).IsContinue());
    CHECK(demon.GetSpellAuraHolder(FUNNEL_CUT_2) == NULL);

    // The warlock's own holder (his target is his caster) takes nothing off anyone: a cut held by the unit stays.
    SpellAuraHolder* kept = cuts.HeldOn(warlock, 2);
    AuraRemoveContext own(warlock, &warlock, funnel, AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(HEALTH_FUNNEL, own).IsContinue());
    CHECK(warlock.GetSpellAuraHolder(FUNNEL_CUT_2) == kept);

    warlock.ForgetAuras();
    delete kept;
}

TEST(WarlockDemonKeepers_SoulLinksAmountIsTwentyAndTheGlyphsFiveAtTheDemonsOwner)
{
    SpellRowStorage auraRow;
    SpellEntry const& aura = SpellRow(auraRow, SOUL_LINK_AURA);
    StandIn glyph(GLYPH_ROW, SPELL_AURA_DUMMY, 5, SPELL_AURA_DUMMY, 0);
    WorldSession session(1, "soullink", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    BarePlayer warlock(session, WARLOCK_LOW, CLASS_WARLOCK);
    warlock.Arrive();
    BareCreature demon;
    demon.Be(VOIDWALKER_ENTRY, DEMON_COUNTER);
    demon.BeOwnedBy(warlock.GetObjectGuid());
    // The owner's area holder sits on the warlock, but the row reads only the caster (the demon) and its owner, never
    // the holder's target; and a context asserts its target's map, which a unit test's warlock in the world (there so
    // that the demon's owner is found) does not have. A unit out of the world stands for him as that target.
    BareCreature areaTarget;
    areaTarget.Be(WARLOCK_ENTRY, WARLOCK_COUNTER + 2);

    // An owner without the glyph: the amount stays 20, for the demon's own holder and for the owner's.
    int32 own = 20;
    AuraAmountContext plainOwn(&demon, demon, aura, EFFECT_INDEX_0, own);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, plainOwn).IsContinue());
    CHECK_EQ(own, 20);
    int32 area = 20;
    AuraAmountContext plainArea(&demon, areaTarget, aura, EFFECT_INDEX_0, area);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, plainArea).IsContinue());
    CHECK_EQ(area, 20);

    // An owner who holds the glyph (the aura's first effect holds 5): 25 on both, the same for the two holders.
    BareCreature carrier;
    carrier.Be(WARLOCK_ENTRY, WARLOCK_COUNTER + 1);
    SpellAuraHolder* glyphHolder = glyph.HolderOn(carrier);
    warlock.HoldAura(GLYPH_OF_SOUL_LINK, *glyphHolder);
    own = 20;
    AuraAmountContext glyphedOwn(&demon, demon, aura, EFFECT_INDEX_0, own);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, glyphedOwn).IsContinue());
    CHECK_EQ(own, 25);
    area = 20;
    AuraAmountContext glyphedArea(&demon, areaTarget, aura, EFFECT_INDEX_0, area);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, glyphedArea).IsContinue());
    CHECK_EQ(area, 25);

    // Another effect, and an aura with no caster, are left as they were.
    int32 other = 20;
    AuraAmountContext second(&demon, areaTarget, aura, EFFECT_INDEX_1, other);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, second).IsContinue());
    CHECK_EQ(other, 20);
    AuraAmountContext orphan(NULL, areaTarget, aura, EFFECT_INDEX_0, other);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, orphan).IsContinue());
    CHECK_EQ(other, 20);

    // A demon whose owner is not found holds no glyph either.
    BareCreature wild;
    wild.Be(VOIDWALKER_ENTRY, DEMON_COUNTER + 1);
    int32 lost = 20;
    AuraAmountContext noOwner(&wild, areaTarget, aura, EFFECT_INDEX_0, lost);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, noOwner).IsContinue());
    CHECK_EQ(lost, 20);

    warlock.ForgetAuras();
    delete glyphHolder;
}

TEST(WarlockDemonKeepers_TheVoidwalkersPowerLeavingTheWarlockEndsTheThreatRedirection)
{
    SpellRowStorage powerRow;
    SpellEntry const& power = SpellRow(powerRow, VOIDWALKER_POWER);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    BareCreature demon;
    demon.Be(VOIDWALKER_ENTRY, DEMON_COUNTER);

    // The redirection of all his threat to the demon, as the power's first effect sets it, is gone after the holder
    // leaves, by whatever mode.
    AuraRemoveMode const modes[] = { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL,
                                     AURA_REMOVE_BY_DEATH };
    for (AuraRemoveMode mode : modes)
    {
        warlock.GetHostileRefManager().SetThreatRedirection(demon.GetObjectGuid(), 100);
        CHECK_EQ(warlock.GetHostileRefManager().GetThreatRedirectionMod(), 1.0f);
        AuraRemoveContext ends(warlock, &warlock, power, AuraHandle(holder), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(VOIDWALKER_POWER, ends).IsContinue());
        CHECK_EQ(warlock.GetHostileRefManager().GetThreatRedirectionMod(), 0.0f);
        CHECK(warlock.GetHostileRefManager().GetThreatRedirectionTarget() == NULL);
    }

    // With none set, the row changes nothing.
    AuraRemoveContext none(warlock, &warlock, power, AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(VOIDWALKER_POWER, none).IsContinue());
    CHECK_EQ(warlock.GetHostileRefManager().GetThreatRedirectionMod(), 0.0f);
}
