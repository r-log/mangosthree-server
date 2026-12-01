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

/// Tests of the warlock's control files: affliction/Fear.cpp, demonology/Banish.cpp, demonology/HealthFunnel.cpp and
/// demonology/DemonSoul.cpp: the rows they register, in the game's table too; Fear's root kept only when the caster
/// holds Glyph of Fear and the glyph's cooldown in milliseconds; Banish's end of the caster's own banish and the clear
/// of the cast's targets; Health Funnel's cost, held to the health he has, and its tick; and Demon Soul's power for each
/// of the five demons' creature entries. Rows run on bare Creatures (update fields allocated; no world, map, template or
/// AI) wherever they cast nothing. A Fear cast that starts the glyph's cooldown, a Banish that lands nothing, a funnel
/// that heals the demon and a Demon Soul that casts a demon's power need a world: scenarios 1316, 1317 and 1318 record
/// them in play.

#include "TestHarness.h"
#include "spells/classes/warlock/affliction/Fear.h"
#include "spells/classes/warlock/demonology/Banish.h"
#include "spells/classes/warlock/demonology/DemonSoul.h"
#include "spells/classes/warlock/demonology/HealthFunnel.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

#include <cstddef>
#include <cstdint>
#include <list>

namespace
{
    uint32 const FEAR = 5782;
    uint32 const GLYPH_OF_FEAR = 56244;
    uint32 const BANISH = 710;
    uint32 const HEALTH_FUNNEL = 755;
    uint32 const DEMON_SOUL = 77801;

    // The demons' creature entries and the powers of Demon Soul the client's text names for them.
    uint32 const IMP = 416;
    uint32 const FELHUNTER = 417;
    uint32 const VOIDWALKER = 1860;
    uint32 const SUCCUBUS = 1863;
    uint32 const FELGUARD = 17252;
    uint32 const DEMON_SOUL_IMP = 79459;
    uint32 const DEMON_SOUL_FELHUNTER = 79460;
    uint32 const DEMON_SOUL_VOIDWALKER = 79464;
    uint32 const DEMON_SOUL_SUCCUBUS = 79463;
    uint32 const DEMON_SOUL_FELGUARD = 79462;

    // Spells of the tests' own: a spell of three auras for Fear's holder and a row that holds Health Funnel's cost
    // (effect 2: 1).
    uint32 const THREE_AURAS = 94561;
    uint32 const FUNNEL_ROW = 94562;

    // The guid parts of the units the tests stand a warlock and a target up as.
    uint32 const WARLOCK_ENTRY = 600021;
    uint32 const WARLOCK_COUNTER = 600021;
    uint32 const TARGET_ENTRY = 50249;
    uint32 const TARGET_COUNTER = 600022;
    uint32 const DEMON_COUNTER = 600023;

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
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
            }

            // Puts `holder` in the holder map under `spellId`, as Unit::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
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

    // A holder's storage without its constructor, every byte 0: it has no aura and no unit.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // A spell effect row of `spellId` at effect `index` of kind `effectKind` with `basePoints`, kept in `row`, in the
    // effect table.
    void StoreEffect(SpellEffectEntry& row, uint32 spellId, SpellEffectIndex index, uint32 effectKind, int32 basePoints)
    {
        row = SpellEffectEntry();
        row.SpellID = spellId;
        row.EffectIndex = index;
        row.Effect = effectKind;
        row.EffectBasePoints = basePoints;
        AddSpellEffectEntry(&row);
    }

    // Health Funnel's cost effect (effect 2: 1), put in the effect table once.
    void StoreFunnelEffect()
    {
        static SpellEffectEntry cost;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        StoreEffect(cost, FUNNEL_ROW, EFFECT_INDEX_2, 0, 1);
    }

    // A spell of three auras, put into the spell and effect stores once for the rest of the run: each an aura at the
    // target that the unit's damage taken reads and whose apply and removal change nothing.
    struct StoredAuras
    {
        ServerSpell spell;
        SpellEffectEntry more[MAX_EFFECT_INDEX - 1];
    };

    SpellEntry const* StoreThreeAuras(StoredAuras& rows)
    {
        if (rows.spell.Entry().ID == THREE_AURAS)
        {
            return &rows.spell.Entry();
        }
        rows.spell.Entry().ID = THREE_AURAS;
        for (uint32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
        {
            SpellEffectEntry& row = eff == 0 ? rows.spell.effect : rows.more[eff - 1];
            row = SpellEffectEntry();
            row.SpellID = THREE_AURAS;
            row.EffectIndex = eff;
            row.Effect = SPELL_EFFECT_APPLY_AURA;
            row.EffectAura = SPELL_AURA_MOD_DAMAGE_FROM_CASTER;
            row.EffectBasePoints = 7;
            row.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            if (eff > 0)
            {
                AddSpellEffectEntry(&row);
            }
        }
        sSpellStore.SetEntry(THREE_AURAS, &rows.spell.Entry());
        AddSpellEffectEntry(&rows.spell.effect);
        return &rows.spell.Entry();
    }

    // A holder of `spell` on `target`, made through its constructor with no caster, so the target is its caster, and an
    // aura made through CreateAura at every effect the spell has.
    SpellAuraHolder* AuraHolder(SpellEntry const* spell, Unit& target)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
        for (int32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
        {
            SpellEffectEntry const* row = spell->GetSpellEffect(SpellEffectIndex(eff));
            if (!row)
            {
                continue;
            }
            int32 basePoints = row->EffectBasePoints;
            holder->AddAura(CreateAura(spell, SpellEffectIndex(eff), &basePoints, holder, &target), SpellEffectIndex(eff));
        }
        return holder;
    }

    // A holder of Banish (a zeroed spell row the store holds under 710) on `target`, made through its constructor with no
    // caster, so the target is its caster, and put in the target's holder map.
    class StoredBanish
    {
        public:
            StoredBanish()
            {
                m_spell.Entry().ID = BANISH;
                sSpellStore.SetEntry(BANISH, &m_spell.Entry());
            }

            ~StoredBanish()
            {
                sSpellStore.SetEntry(BANISH, NULL);
            }

            SpellAuraHolder* HeldOn(BareCreature& target)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(&m_spell.Entry(), &target, NULL, NULL, NULL);
                target.HoldAura(BANISH, *holder);
                return holder;
            }

        private:
            ServerSpell m_spell;
    };
}

TEST(WarlockControl_TheFilesHoldTheirRowsInTheGame)
{
    // Fear: the aura-apply, aura-remove and after-cast rows of 5782; Banish: the select-targets row of 710; Health Funnel:
    // the periodic-tick, aura-apply and aura-remove rows of 755; Demon Soul: the after-cast row of 77801 and the
    // aura-remove row of 79464. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterFear(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterBanish(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterHealthFunnel(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterDemonSoul(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(9));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(FEAR) != NULL);
    CHECK(game.Find<AuraApplyHook>(FEAR) == registry.Find<AuraApplyHook>(FEAR));
    CHECK(registry.Find<AfterCastHook>(FEAR) != NULL);
    CHECK(game.Find<AfterCastHook>(FEAR) == registry.Find<AfterCastHook>(FEAR));
    CHECK(registry.Find<SelectTargetsHook>(BANISH) != NULL);
    CHECK(game.Find<SelectTargetsHook>(BANISH) == registry.Find<SelectTargetsHook>(BANISH));
    CHECK(registry.Find<PeriodicTickHook>(HEALTH_FUNNEL) != NULL);
    CHECK(game.Find<PeriodicTickHook>(HEALTH_FUNNEL) == registry.Find<PeriodicTickHook>(HEALTH_FUNNEL));
    CHECK(registry.Find<AfterCastHook>(DEMON_SOUL) != NULL);
    CHECK(game.Find<AfterCastHook>(DEMON_SOUL) == registry.Find<AfterCastHook>(DEMON_SOUL));

    // The glyph, the powers of Demon Soul and the other hooks of these spells hold none of these rows.
    CHECK(game.Find<AuraApplyHook>(GLYPH_OF_FEAR) == NULL);
    CHECK(game.Find<AfterCastHook>(GLYPH_OF_FEAR) == NULL);
    CHECK(game.Find<AfterCastHook>(BANISH) == NULL);
    CHECK(game.Find<AuraApplyHook>(BANISH) == NULL);
    CHECK(game.Find<AfterCastHook>(HEALTH_FUNNEL) == NULL);
    CHECK(game.Find<AfterCastHook>(DEMON_SOUL_FELHUNTER) == NULL);
    CHECK(game.Find<PeriodicTickHook>(FEAR) == NULL);
}

TEST(WarlockControl_TheGlyphOfFearIsHeldByAUnitThatHoldsItsAura)
{
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);

    // No unit holds none; a unit without the aura holds none; one with it holds it, and another spell's holder does not
    // count.
    CHECK(!Warlock::HoldsGlyphOfFear(NULL));
    CHECK(!Warlock::HoldsGlyphOfFear(&warlock));
    HolderStorage other;
    warlock.HoldAura(GLYPH_OF_FEAR + 1, EmptyHolder(other));
    CHECK(!Warlock::HoldsGlyphOfFear(&warlock));
    HolderStorage glyph;
    warlock.HoldAura(GLYPH_OF_FEAR, EmptyHolder(glyph));
    CHECK(Warlock::HoldsGlyphOfFear(&warlock));
}

TEST(WarlockControl_TheGlyphOfFearsCooldownIsItsEffectsSecondsAsMilliseconds)
{
    // The client's number, 5: Fear has a 5 second cooldown.
    CHECK_EQ(Warlock::FearGlyphCooldownMs(5), uint32(5000));
    CHECK_EQ(Warlock::FearGlyphCooldownMs(1), uint32(1000));

    // A value of 0 or less gives none, and the largest value is held to what a cooldown can hold.
    CHECK_EQ(Warlock::FearGlyphCooldownMs(0), uint32(0));
    CHECK_EQ(Warlock::FearGlyphCooldownMs(-5), uint32(0));
    CHECK_EQ(Warlock::FearGlyphCooldownMs(INT32_MAX), uint32(UINT32_MAX));
    CHECK_EQ(Warlock::FearGlyphCooldownMs(4294967), uint32(4294967000u));
    CHECK_EQ(Warlock::FearGlyphCooldownMs(4294968), uint32(UINT32_MAX));
}

TEST(WarlockControl_FearKeepsItsRootOnlyForACasterWhoHoldsTheGlyph)
{
    static StoredAuras rows;
    SpellEntry const* threeAuras = StoreThreeAuras(rows);
    SpellRowStorage castRow;
    SpellEntry const& cast = SpellRow(castRow, FEAR);
    HolderStorage glyph;
    BareCreature glyphed;
    glyphed.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    glyphed.HoldAura(GLYPH_OF_FEAR, EmptyHolder(glyph));
    BareCreature plain;
    plain.Be(WARLOCK_ENTRY, WARLOCK_COUNTER + 1);
    BareCreature target;
    target.Be(TARGET_ENTRY, TARGET_COUNTER);

    // Without the glyph, at the call before the holder is added, the holder loses its third effect (the root, aura 26 in
    // the client's data) and keeps the first two; with the glyph it keeps all three.
    SpellAuraHolder* unglyphed = AuraHolder(threeAuras, target);
    AuraApplyContext without(target, &plain, cast, AuraHandle(*unglyphed), false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(FEAR, without).IsContinue());
    CHECK(unglyphed->GetAuraByEffectIndex(EFFECT_INDEX_0) != NULL);
    CHECK(unglyphed->GetAuraByEffectIndex(EFFECT_INDEX_1) != NULL);
    CHECK(unglyphed->GetAuraByEffectIndex(EFFECT_INDEX_2) == NULL);
    delete unglyphed;

    SpellAuraHolder* glyphedHolder = AuraHolder(threeAuras, target);
    AuraApplyContext with(target, &glyphed, cast, AuraHandle(*glyphedHolder), false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(FEAR, with).IsContinue());
    CHECK(glyphedHolder->GetAuraByEffectIndex(EFFECT_INDEX_0) != NULL);
    CHECK(glyphedHolder->GetAuraByEffectIndex(EFFECT_INDEX_1) != NULL);
    CHECK(glyphedHolder->GetAuraByEffectIndex(EFFECT_INDEX_2) != NULL);
    delete glyphedHolder;

    // A holder whose caster cannot be found holds no glyph either: it loses the root.
    SpellAuraHolder* orphan = AuraHolder(threeAuras, target);
    AuraApplyContext lost(target, NULL, cast, AuraHandle(*orphan), false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(FEAR, lost).IsContinue());
    CHECK(orphan->GetAuraByEffectIndex(EFFECT_INDEX_2) == NULL);
    delete orphan;

    // The call after the holder is added changes nothing, glyph or none.
    SpellAuraHolder* added = AuraHolder(threeAuras, target);
    AuraApplyContext real(target, &plain, cast, AuraHandle(*added), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(FEAR, real).IsContinue());
    CHECK(added->GetAuraByEffectIndex(EFFECT_INDEX_0) != NULL);
    CHECK(added->GetAuraByEffectIndex(EFFECT_INDEX_1) != NULL);
    CHECK(added->GetAuraByEffectIndex(EFFECT_INDEX_2) != NULL);
    delete added;
}

TEST(WarlockControl_FearsAfterCastRowStartsNothingForACasterThatIsNotAPlayer)
{
    // A creature that holds the glyph is no player: the cooldown is the player's, so nothing is started or thrown.
    HolderStorage glyph;
    BareCreature caster;
    caster.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    caster.HoldAura(GLYPH_OF_FEAR, EmptyHolder(glyph));
    SpellRowStorage castRow;
    SpellEntry const& cast = SpellRow(castRow, FEAR);
    AfterCastContext ctx(caster, cast, 1, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterCastHook>(FEAR, ctx).IsContinue());
}

TEST(WarlockControl_BanishEndsTheCastersOwnBanishAndOnlyThat)
{
    StoredBanish store;
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    BareCreature target;
    target.Be(TARGET_ENTRY, TARGET_COUNTER);

    // No target holds none; a target with no Banish holds none; a Banish whose caster is the target itself (another
    // unit's, to the warlock) is not the warlock's.
    CHECK(!Warlock::HoldsBanishOf(NULL, warlock));
    CHECK(!Warlock::EndBanish(NULL, warlock));
    CHECK(!Warlock::HoldsBanishOf(&target, warlock));
    SpellAuraHolder* foreign = store.HeldOn(target);
    CHECK(!Warlock::HoldsBanishOf(&target, warlock));
    CHECK(Warlock::HoldsBanishOf(&target, target));
    CHECK(!Warlock::EndBanish(&target, warlock));
    CHECK(target.GetSpellAuraHolder(BANISH) == foreign);

    // The hook leaves a list whose targets hold none of the caster's Banish as it was: the target and the holder stay,
    // and the cast goes on to its other checks.
    std::list<Unit*> targets;
    targets.push_back(&target);
    uint32 maxTargets = 0;
    SpellRowStorage castRow;
    SpellEntry const& cast = SpellRow(castRow, BANISH);
    SelectTargetsContext keeps(warlock, cast, EFFECT_INDEX_0, TARGET_CHAIN_DAMAGE, targets, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(BANISH, keeps).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(target.GetSpellAuraHolder(BANISH) == foreign);

    // A caster whose own Banish the target holds (here the target is the caster, the one unit whose guid the holder's
    // caster is): the holder goes, the list is cleared and final, so the cast lands on nothing.
    SelectTargetsContext ends(target, cast, EFFECT_INDEX_0, TARGET_CHAIN_DAMAGE, targets, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(BANISH, ends).IsReturn());
    CHECK(targets.empty());
    CHECK(target.GetSpellAuraHolder(BANISH) == NULL);
    CHECK(target.GetSpellAuraHolderMap().empty());

    // The same cast again, with nothing to end: the list is kept.
    targets.push_back(&target);
    SelectTargetsContext again(target, cast, EFFECT_INDEX_0, TARGET_CHAIN_DAMAGE, targets, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(BANISH, again).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
}

TEST(WarlockControl_HealthFunnelCostsTheThirdEffectsShareOfHisMaxHealthUpToAllHeHas)
{
    // The client's number, 1 of the maximum health: a maximum of 1000 costs 10 a tick.
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 1000, 1, 0), uint32(10));
    CHECK_EQ(Warlock::HealthFunnelCost(500, 100000, 1, 0), uint32(500));
    CHECK_EQ(Warlock::HealthFunnelCost(100000, 100000, 1, 0), uint32(1000));

    // The fraction is cut off: a maximum of 199 costs 1, and one of 99 costs nothing.
    CHECK_EQ(Warlock::HealthFunnelCost(199, 199, 1, 0), uint32(1));
    CHECK_EQ(Warlock::HealthFunnelCost(99, 99, 1, 0), uint32(0));

    // The cost is held to the health he has: a health above the cost pays it whole, and a health at or below it pays
    // all of it (the tick that kills him); a health of 0 pays nothing.
    CHECK_EQ(Warlock::HealthFunnelCost(11, 1000, 1, 0), uint32(10));
    CHECK_EQ(Warlock::HealthFunnelCost(10, 1000, 1, 0), uint32(10));
    CHECK_EQ(Warlock::HealthFunnelCost(6, 1000, 1, 0), uint32(6));
    CHECK_EQ(Warlock::HealthFunnelCost(1, 1000, 1, 0), uint32(1));
    CHECK_EQ(Warlock::HealthFunnelCost(0, 1000, 1, 0), uint32(0));

    // A percent of 0 or less costs nothing, and the largest numbers wrap nowhere: 1 percent of 2^32 - 1 is 42949672.
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 1000, 0, 0), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(1000, 1000, -1, 0), uint32(0));
    CHECK_EQ(Warlock::HealthFunnelCost(UINT32_MAX, UINT32_MAX, 1, 0), uint32(42949672));
}

TEST(WarlockControl_HealthFunnelTakesTheCostFromHisHealthWhileHeCanPayIt)
{
    StoreFunnelEffect();
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, FUNNEL_ROW);
    BareCreature warlock;
    warlock.SetMaxHealth(1000);

    // At full health: 10 off his health a tick; again, from 990: 980.
    warlock.SetHealth(1000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, 0), uint32(10));
    CHECK_EQ(warlock.GetHealth(), uint32(990));
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, 0), uint32(10));
    CHECK_EQ(warlock.GetHealth(), uint32(980));

    // A health of 11 pays 10 and is left at 1, still alive. (A health of 10 or less would pay all of it and die
    // through the engine's self-damage path, which needs a world: the live check and the leaf above judge it.)
    warlock.SetHealth(11);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 1, 0), uint32(10));
    CHECK_EQ(warlock.GetHealth(), uint32(1));
    CHECK(warlock.IsAlive());

    // A percent of 0 pays nothing.
    warlock.SetHealth(1000);
    CHECK_EQ(Warlock::HealthFunnelPay(warlock, funnel, 0, 0), uint32(0));
    CHECK_EQ(warlock.GetHealth(), uint32(1000));
}

TEST(WarlockControl_HealthFunnelsTickCostsTheCasterOnTheHealEffectAlone)
{
    StoreFunnelEffect();
    SpellRowStorage funnelRow;
    SpellEntry const& funnel = SpellRow(funnelRow, FUNNEL_ROW);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    warlock.SetMaxHealth(1000);
    warlock.SetHealth(1000);
    BareCreature demon;
    demon.Be(TARGET_ENTRY, DEMON_COUNTER);
    demon.SetMaxHealth(1000);
    demon.SetHealth(500);
    uint32 heal = 60;

    // A tick of the heal effect on the demon, cast by the warlock: 1 percent of his maximum, 10, off his health; the
    // heal amount is the engine's and is left as it was.
    PeriodicTickContext tick(demon, &warlock, funnel, EFFECT_INDEX_0, AuraHandle(holder), heal, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, tick).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(990));
    CHECK_EQ(demon.GetHealth(), uint32(500));
    CHECK_EQ(heal, uint32(60));
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, tick).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(980));

    // Another effect, a dummy tick, an aura with no caster and a tick on the caster himself cost nothing.
    PeriodicTickContext other(demon, &warlock, funnel, EFFECT_INDEX_1, AuraHandle(holder), heal, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, other).IsContinue());
    PeriodicTickContext dummy(demon, &warlock, funnel, EFFECT_INDEX_0, AuraHandle(holder), heal, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, dummy).IsContinue());
    PeriodicTickContext orphan(demon, NULL, funnel, EFFECT_INDEX_0, AuraHandle(holder), heal, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, orphan).IsContinue());
    PeriodicTickContext onSelf(warlock, &warlock, funnel, EFFECT_INDEX_0, AuraHandle(holder), heal, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, onSelf).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(980));

    // A tick he can still pay leaves him alive and lets the heal go on: from 11 health a tick of 10 leaves 1.
    warlock.SetHealth(11);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(HEALTH_FUNNEL, tick).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(1));
    CHECK(warlock.IsAlive());
}

TEST(WarlockControl_DemonSoulGivesEachDemonItsOwnPower)
{
    // The client's text of Demon Soul names the five powers: the Imp's, the Felhunter's, the Voidwalker's, the
    // Succubus' and the Felguard's.
    CHECK_EQ(Warlock::DemonSoulSpellOf(IMP), DEMON_SOUL_IMP);
    CHECK_EQ(Warlock::DemonSoulSpellOf(FELHUNTER), DEMON_SOUL_FELHUNTER);
    CHECK_EQ(Warlock::DemonSoulSpellOf(VOIDWALKER), DEMON_SOUL_VOIDWALKER);
    CHECK_EQ(Warlock::DemonSoulSpellOf(SUCCUBUS), DEMON_SOUL_SUCCUBUS);
    CHECK_EQ(Warlock::DemonSoulSpellOf(FELGUARD), DEMON_SOUL_FELGUARD);

    // The five powers are five spells; no other creature gives one.
    uint32 const powers[] = { DEMON_SOUL_IMP, DEMON_SOUL_FELHUNTER, DEMON_SOUL_VOIDWALKER, DEMON_SOUL_SUCCUBUS, DEMON_SOUL_FELGUARD };
    for (std::size_t i = 0; i < 5; ++i)
    {
        for (std::size_t j = i + 1; j < 5; ++j)
        {
            CHECK(powers[i] != powers[j]);
        }
    }
    CHECK_EQ(Warlock::DemonSoulSpellOf(0), uint32(0));
    CHECK_EQ(Warlock::DemonSoulSpellOf(50249), uint32(0));
    CHECK_EQ(Warlock::DemonSoulSpellOf(DEMON_SOUL), uint32(0));
}

TEST(WarlockControl_DemonSoulCastsNothingForAWarlockWithNoDemon)
{
    // A warlock whose pet guid is empty has no demon: the row finds none and casts nothing.
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    CHECK(warlock.GetPetGuid().IsEmpty());
    SpellRowStorage castRow;
    SpellEntry const& cast = SpellRow(castRow, DEMON_SOUL);
    AfterCastContext ctx(warlock, cast, 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterCastHook>(DEMON_SOUL, ctx).IsContinue());
    CHECK(warlock.GetSpellAuraHolderMap().empty());
}
