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

/// Tests of the leaves of the warlock's fear (affliction/Fear.cpp).

#include "support/TestHarness.h"
#include "spells/classes/warlock/affliction/Fear.h"
#include "spells/classes/warlock/demonology/Banish.h"
#include "spells/classes/warlock/demonology/DemonSoul.h"
#include "spells/classes/warlock/demonology/HealthFunnel.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "session/WorldSession.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace WarlockTests;

namespace
{
    uint32 const GLYPH_OF_FEAR = 56244;

    // Spells of the tests' own: a spell of three auras for Fear's holder and a row that holds Health Funnel's cost
    // (effect 2: 1).
    uint32 const THREE_AURAS = 94561;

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
