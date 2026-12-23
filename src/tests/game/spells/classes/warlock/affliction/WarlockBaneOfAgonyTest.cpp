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

/// Tests of the leaves of the warlock's bane of agony (affliction/BaneOfAgony.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/classes/warlock/affliction/BaneOfAgony.h"
#include "spells/classes/warlock/affliction/DrainLife.h"
#include "spells/classes/warlock/destruction/FelFlame.h"
#include "spells/classes/warlock/destruction/Incinerate.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>

using namespace WarlockTests;

namespace
{
    // Spells of the tests' own, with the rows that matter to each as the client's data holds them: a periodic damage aura
    // of 24 s every 2 s (Agony's), Drain Soul's third effect (25), Fel Flame's second (6) and an all-crit aura (7).
    uint32 const AGONY_ROW = 3000021;

    uint32 const CRIT_ROW = 3000024;

    // A creature that holds an all-crit aura on the per-type list the engine reads it from, from a holder made through
    // its constructor; it deletes the holder when it goes.
    class AllCritCreature : public BareCreature
    {
        public:
            AllCritCreature() : m_holder(NULL) {}

            ~AllCritCreature()
            {
                Drop();
            }

            // Holds `spell`'s effect 0, a SPELL_AURA_MOD_ALL_CRIT_CHANCE aura.
            void HoldWithDurations(SpellEntry const* spell)
            {
                m_holder = new SpellAuraHolder(spell, this, NULL, NULL, NULL);
                m_holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, NULL, m_holder, this), EFFECT_INDEX_0);
                Auras().AddAuraToModList(m_holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
            }

            void Drop()
            {
                Auras().ByType(SPELL_AURA_MOD_ALL_CRIT_CHANCE).clear();
                delete m_holder;
                m_holder = NULL;
            }

        private:
            SpellAuraHolder* m_holder;
    };

    // A spell's records in the spell, effect and duration stores, kept alive for the rest of the run.
    struct StoredSpell
    {
        ServerSpell spell;
        SpellDurationEntry duration;
        SpellEffectEntry effect;
    };

    // Puts `spellId` into the stores once: its effect 0 of kind `effectKind` and aura `auraKind`, `basePoints`, ticking
    // every `period` ms, and a duration row of its own id of `duration` ms.
    SpellEntry const* Store(StoredSpell& row, uint32 spellId, uint32 effectKind, uint32 auraKind, int32 basePoints,
                            uint32 period, int32 duration)
    {
        if (row.spell.Entry().ID == spellId)
        {
            return &row.spell.Entry();
        }
        row.duration.ID = spellId;
        row.duration.Duration[0] = duration;
        row.duration.Duration[1] = 0;
        row.duration.Duration[2] = duration;
        sSpellDurationStore.SetEntry(spellId, &row.duration);
        row.spell.Entry().ID = spellId;
        row.spell.Entry().DurationIndex = spellId;
        row.effect = SpellEffectEntry();
        row.effect.SpellID = spellId;
        row.effect.EffectIndex = EFFECT_INDEX_0;
        row.effect.Effect = effectKind;
        row.effect.EffectAura = auraKind;
        row.effect.EffectBasePoints = basePoints;
        row.effect.EffectAuraPeriod = period;
        row.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(spellId, &row.spell.Entry());
        AddSpellEffectEntry(&row.effect);
        return &row.spell.Entry();
    }

    // The ticks Bane of Agony ramps, for a middle tick of 1100: a tenth under it, level with it and a tenth over it.
    uint32 const MIDDLE = 1100;

    uint32 const WEAK = 1000;

    uint32 const STRONG = 1200;

    // A holder of Agony's row on `target` with an aura loaded as saved so that it has made `ticks` ticks of its twelve
    // (fourteen with `glyph`: 28 s whole), a tick every 2 s.
    SpellAuraHolder* AgonyAfter(SpellEntry const* spell, BareCreature& target, uint32 ticks, bool glyph)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
        int32 basePoints = int32(MIDDLE);
        holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &basePoints, holder, &target), EFFECT_INDEX_0);
        int32 const whole = glyph ? 28000 : 24000;
        holder->SetAuraMaxDuration(whole);
        holder->SetAuraDuration(whole - 2000 * int32(ticks));
        holder->GetAuraByEffectIndex(EFFECT_INDEX_0)->SetLoadedState(int32(MIDDLE), 2000);
        return holder;
    }

    // What Agony's row leaves a tick of `amount` at, for the aura `holder` holds at effect 0.
    uint32 AgonyTickOf(SpellAuraHolder& holder, BareCreature& target, SpellEntry const& spell, uint32 amount)
    {
        uint32 tick = amount;
        PeriodicTickContext ctx(target, NULL, spell, EFFECT_INDEX_0, AuraHandle(holder), tick, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_AGONY, ctx).IsContinue());
        return tick;
    }
}

TEST(WarlockDots_TheFilesHoldTheirRowsInTheGame)
{
    // Bane of Agony: the periodic-tick row of 980; Drain Life: that of 689 and of 89420; Fel Flame: the after-hit row of
    // 77799; Incinerate: the effect-value row of 29722; Drain Soul's rows are WarlockShardsTest's. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterBaneOfAgony(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterDrainLife(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterFelFlame(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterIncinerate(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { BANE_OF_AGONY, DRAIN_LIFE, DRAIN_LIFE_SOULBURN })
    {
        CHECK(registry.Find<PeriodicTickHook>(spellId) != NULL);
        CHECK(game.Find<PeriodicTickHook>(spellId) == registry.Find<PeriodicTickHook>(spellId));
    }
    CHECK(registry.Find<AfterHitHook>(FEL_FLAME) != NULL);
    CHECK(game.Find<AfterHitHook>(FEL_FLAME) == registry.Find<AfterHitHook>(FEL_FLAME));
    CHECK(registry.Find<EffectValueHook>(INCINERATE) != NULL);
    CHECK(game.Find<EffectValueHook>(INCINERATE) == registry.Find<EffectValueHook>(INCINERATE));

    // One body for both ids of Drain Life.
    CHECK(registry.Find<PeriodicTickHook>(DRAIN_LIFE) == registry.Find<PeriodicTickHook>(DRAIN_LIFE_SOULBURN));

    // The heal and the spells the rows name hold no row of these hooks.
    for (uint32 spellId : { DRAIN_LIFE_HEAL, IMMOLATE, UNSTABLE_AFFLICTION, INCINERATE, FEL_FLAME })
    {
        CHECK(game.Find<PeriodicTickHook>(spellId) == NULL);
    }
    CHECK(game.Find<EffectValueHook>(FEL_FLAME) == NULL);
    CHECK(game.Find<AfterHitHook>(INCINERATE) == NULL);
}

TEST(WarlockDots_AgonyTicksBuildUpInElevenths)
{
    // Ticks 1 to 4 a tenth under the middle tick (10/11), 5 to 8 the middle one, 9 on a tenth over (12/11); tick 0, not
    // counted yet, is the middle one.
    CHECK_EQ(Warlock::BaneOfAgonyElevenths(0), uint32(11));
    for (uint32 tick = 1; tick <= 4; ++tick)
    {
        CHECK_EQ(Warlock::BaneOfAgonyElevenths(tick), uint32(10));
    }
    for (uint32 tick = 5; tick <= 8; ++tick)
    {
        CHECK_EQ(Warlock::BaneOfAgonyElevenths(tick), uint32(11));
    }
    for (uint32 tick = 9; tick <= 14; ++tick)
    {
        CHECK_EQ(Warlock::BaneOfAgonyElevenths(tick), uint32(12));
    }
    CHECK_EQ(Warlock::BaneOfAgonyElevenths(1000), uint32(12));

    // The middle tick 1100: 1000, 1100 and 1200.
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 1), WEAK);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 4), WEAK);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 5), MIDDLE);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 8), MIDDLE);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 9), STRONG);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 12), STRONG);
    CHECK_EQ(Warlock::BaneOfAgonyTick(0, 3), uint32(0));
}

TEST(WarlockDots_AgonyRampMatchesTheSniffsTwoRunsToAPoint)
{
    // The retail 4.3.4 sniff's runs: 442, 487, 532 and 747, 822, 897. The weak and strong ticks of a run's middle tick
    // come within a point of its weak and strong ticks (the fraction is cut off).
    auto within = [](uint32 got, uint32 want) { return got + 1 >= want && got <= want + 1; };
    CHECK(within(Warlock::BaneOfAgonyTick(487, 1), 442));
    CHECK(within(Warlock::BaneOfAgonyTick(487, 9), 532));
    CHECK(within(Warlock::BaneOfAgonyTick(822, 1), 747));
    CHECK(within(Warlock::BaneOfAgonyTick(822, 9), 897));
    CHECK_EQ(Warlock::BaneOfAgonyTick(487, 5), uint32(487));
    CHECK_EQ(Warlock::BaneOfAgonyTick(822, 5), uint32(822));
}

TEST(WarlockDots_AgonyTwelveTicksAddUpToTwelveMiddleTicksAndTheGlyphsTicksAreStrong)
{
    // Twelve ticks of a middle tick of 1100: 4 x 1000 + 4 x 1100 + 4 x 1200, as 12 x 1100, the last over the first 1.2.
    uint32 total = 0;
    for (uint32 tick = 1; tick <= 12; ++tick)
    {
        total += Warlock::BaneOfAgonyTick(MIDDLE, tick);
    }
    CHECK_EQ(total, 12 * MIDDLE);
    CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, 12) * 10, Warlock::BaneOfAgonyTick(MIDDLE, 1) * 12);

    // With Glyph of Bane of Agony the aura makes fourteen: the two it adds are strong ones.
    uint32 glyphTotal = total;
    for (uint32 tick = 13; tick <= 14; ++tick)
    {
        CHECK_EQ(Warlock::BaneOfAgonyTick(MIDDLE, tick), STRONG);
        glyphTotal += Warlock::BaneOfAgonyTick(MIDDLE, tick);
    }
    CHECK_EQ(glyphTotal, 12 * MIDDLE + 2 * STRONG);

    // An amount that does not divide by 11 loses less than a point to each tick: twelve ticks stay within twelve points
    // of twelve middle ticks.
    uint32 sum = 0;
    for (uint32 tick = 1; tick <= 12; ++tick)
    {
        sum += Warlock::BaneOfAgonyTick(487, tick);
    }
    CHECK(sum <= 12 * 487 && sum + 12 >= 12 * 487);
}

TEST(WarlockDots_AgonyRowScalesTheTickByTheNumberOfTheTickTheAuraMakes)
{
    // A periodic damage aura at effect 0, 24 s every 2 s, loaded as saved at each tick of the run: the aura's own count
    // is the tick's number, and the row leaves the tick at the ramp of that number.
    static StoredSpell row;
    SpellEntry const* spell = Store(row, AGONY_ROW, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DAMAGE, 1, 2000, 24000);
    BareCreature target;
    uint32 total = 0;
    for (uint32 tick = 1; tick <= 12; ++tick)
    {
        SpellAuraHolder* holder = AgonyAfter(spell, target, tick, false);
        CHECK_EQ(AuraHandle(*holder).Ticks(EFFECT_INDEX_0), tick);
        uint32 const dealt = AgonyTickOf(*holder, target, *spell, MIDDLE);
        CHECK_EQ(dealt, Warlock::BaneOfAgonyTick(MIDDLE, tick));
        total += dealt;
        delete holder;
    }
    CHECK_EQ(total, 12 * MIDDLE);

    // The glyph's holder is 28 s whole and ticks fourteen times: its last two are strong.
    for (uint32 tick = 13; tick <= 14; ++tick)
    {
        SpellAuraHolder* holder = AgonyAfter(spell, target, tick, true);
        CHECK_EQ(AuraHandle(*holder).Ticks(EFFECT_INDEX_0), tick);
        CHECK_EQ(AgonyTickOf(*holder, target, *spell, MIDDLE), STRONG);
        delete holder;
    }

    // A dummy tick and a tick of another effect are left as they are.
    SpellAuraHolder* holder = AgonyAfter(spell, target, 1, false);
    uint32 tick = MIDDLE;
    PeriodicTickContext dummy(target, NULL, *spell, EFFECT_INDEX_0, AuraHandle(*holder), tick, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_AGONY, dummy).IsContinue());
    CHECK_EQ(tick, MIDDLE);
    PeriodicTickContext other(target, NULL, *spell, EFFECT_INDEX_1, AuraHandle(*holder), tick, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_AGONY, other).IsContinue());
    CHECK_EQ(tick, MIDDLE);
    delete holder;
}

TEST(WarlockDots_ACreatureCritsWithItsAllCritAura)
{
    // A creature's melee crit is 5 percent and what its all-crit aura (7) adds: 12; a creature with none stays at 5.
    static StoredSpell row;
    SpellEntry const* spell = Store(row, CRIT_ROW, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_ALL_CRIT_CHANCE, 7, 0, 0);
    BareCreature victim;
    BareCreature plain;
    CHECK_EQ(plain.SwingCrit(&victim), 5.0f);
    AllCritCreature crit;
    CHECK_EQ(crit.SwingCrit(&victim), 5.0f);
    crit.HoldWithDurations(spell);
    CHECK_EQ(crit.SwingCrit(&victim), 12.0f);
    crit.Drop();
    CHECK_EQ(crit.SwingCrit(&victim), 5.0f);
}
