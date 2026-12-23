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

/// Tests of the mage's Ice Barrier, the script of spells/classes/mage/frost/IceBarrier.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/IceBarrier.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"

using namespace MageTests;

namespace
{
    const uint32 kGlyphOfIceBarrier = 63095;
    const uint32 kBarrierShieldSpell = 94264;
}

TEST(MageScripts_ShatteredBarrierFreezesOnlyWhenDamageUsesUpTheBarrier)
{
    // The two ranks' texts: "freeze all enemies within $55080a1 yds for $55080d" (44745) and "for $83073d" (54787),
    // "when it is destroyed": the barrier's last point used up by damage (the shield-break mode). The second rank's
    // freeze wins over the first's; a mage who knows neither freezes nothing.
    CHECK_EQ(Mage::ShatteredBarrierFreeze(AURA_REMOVE_BY_SHIELD_BREAK, false, true), uint32(83073));
    CHECK_EQ(Mage::ShatteredBarrierFreeze(AURA_REMOVE_BY_SHIELD_BREAK, true, false), uint32(55080));
    CHECK_EQ(Mage::ShatteredBarrierFreeze(AURA_REMOVE_BY_SHIELD_BREAK, true, true), uint32(83073));
    CHECK_EQ(Mage::ShatteredBarrierFreeze(AURA_REMOVE_BY_SHIELD_BREAK, false, false), uint32(0));

    // A barrier that runs out, is cancelled, dispelled, removed, replaced by a new one, taken at death or deleted, a
    // tracked aura's replacement, a target limit and a crowd control's break by damage freeze nothing.
    AuraRemoveMode const silent[] =
    {
        AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEFAULT,
        AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_DELETE, AURA_REMOVE_BY_TRACKING,
        AURA_REMOVE_BY_TARGET_LIMIT, AURA_REMOVE_BY_DAMAGE,
    };
    for (AuraRemoveMode mode : silent)
    {
        CHECK_EQ(Mage::ShatteredBarrierFreeze(mode, true, true), uint32(0));
        CHECK_EQ(Mage::ShatteredBarrierFreeze(mode, true, false), uint32(0));
        CHECK_EQ(Mage::ShatteredBarrierFreeze(mode, false, true), uint32(0));
    }

    // The script stands for 11426 at the aura-remove hook, in the game's table too, and lets the removal's boosts run
    // every time. A barrier with no caster, one whose caster knows neither rank, and one the second rank's holder lost
    // by running out, by a dispel or by a cancel cast nothing; a break whose caster holds the second rank (54787) goes
    // on to the cast of its freeze (83073), which the test's spell store lacks, so nothing is cast.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<AuraRemoveHook>(registry, ICE_BARRIER_IDS);
    BareCreature mage;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    AuraRemoveContext noCaster(mage, NULL, SpellRow(row, 11426), AuraHandle(holder), AURA_REMOVE_BY_SHIELD_BREAK);
    CHECK(registry.Dispatch<AuraRemoveHook>(11426, noCaster).IsContinue());
    AuraRemoveContext noTalent(mage, &mage, SpellRow(row, 11426), AuraHandle(holder), AURA_REMOVE_BY_SHIELD_BREAK);
    CHECK(registry.Dispatch<AuraRemoveHook>(11426, noTalent).IsContinue());
    HolderStorage talentStorage;
    mage.HoldAura(54787, EmptyHolder(talentStorage));
    CHECK(mage.Auras().HasAura(54787));
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_CANCEL })
    {
        AuraRemoveContext silentRemoval(mage, &mage, SpellRow(row, 11426), AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(11426, silentRemoval).IsContinue());
    }
    CHECK(sSpellStore.LookupEntry(83073) == NULL);
    AuraRemoveContext broken(mage, &mage, SpellRow(row, 11426), AuraHandle(holder), AURA_REMOVE_BY_SHIELD_BREAK);
    CHECK(registry.Dispatch<AuraRemoveHook>(11426, broken).IsContinue());
    CHECK(!mage.Auras().HasAura(83073));
}

TEST(MageScripts_GlyphOfIceBarrierRaisesTheWholeAbsorbByItsPercent)
{
    // The glyph's percent is its effect 0 value (30); SpellDescriptionVariables 227 multiplies the whole absorb by it:
    // `$absorb=$?s63095[${$<base>*1.3}]` with `$base=${$m1+$SPFR*0.87}`. 8069 is the barrier's base at level 85;
    // 10679 is it with 3000 frost spell power (8069 + int(3000 x 0.87)). A percent of 0 or less changes nothing.
    CHECK_EQ(Mage::GlyphedBarrierAmount(8069, 30), int32(10489));
    CHECK_EQ(Mage::GlyphedBarrierAmount(10679, 30), int32(13882));
    CHECK_EQ(Mage::GlyphedBarrierAmount(8069, 0), int32(8069));
    CHECK_EQ(Mage::GlyphedBarrierAmount(8069, -5), int32(8069));

    // The spell power part takes the 30% too: 9110 (8069 + int(1197 x 0.87)) gives 11843, not the 11530 a raise of the
    // base alone would give.
    CHECK_EQ(Mage::GlyphedBarrierAmount(9110, 30), int32(11843));
    CHECK(Mage::GlyphedBarrierAmount(9110, 30) != 9110 + 8069 * 30 / 100);

    // The script stands for 11426 at the aura-apply hook, in the game's table too, and lets the holder's boosts run.
    // At the add, a caster who holds the glyph raises the shield of 8069 to 10489, with the glyph's percent read from
    // its effect 0 in the spell store; the call before the add, a caster without the glyph and an apply with no
    // caster leave it at 8069.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<AuraApplyHook>(registry, ICE_BARRIER_IDS);
    static StoredAuras glyphRows;
    static StoredAuras shieldRows;
    StoreAuras(glyphRows, kGlyphOfIceBarrier, 1, 30);
    SpellEntry const* shield = StoreAuras(shieldRows, kBarrierShieldSpell, 1, 8069);
    SpellRowStorage row;
    BareCreature mage;
    BareCreature glyphed;
    HolderStorage glyph;
    glyphed.HoldAura(kGlyphOfIceBarrier, EmptyHolder(glyph));

    SpellAuraHolder* glyphedShield = HolderWithOneAura(shield, mage, EFFECT_INDEX_0, 8069);
    AuraApplyContext beforeAdd(mage, &glyphed, SpellRow(row, 11426), AuraHandle(*glyphedShield), false);
    CHECK(registry.Dispatch<AuraApplyHook>(11426, beforeAdd).IsContinue());
    CHECK_EQ(AuraHandle(*glyphedShield).Amount(EFFECT_INDEX_0), int32(8069));
    AuraApplyContext added(mage, &glyphed, SpellRow(row, 11426), AuraHandle(*glyphedShield), true);
    CHECK(registry.Dispatch<AuraApplyHook>(11426, added).IsContinue());
    CHECK_EQ(AuraHandle(*glyphedShield).Amount(EFFECT_INDEX_0), int32(10489));
    delete glyphedShield;

    BareCreature plain;
    SpellAuraHolder* plainShield = HolderWithOneAura(shield, mage, EFFECT_INDEX_0, 8069);
    AuraApplyContext plainAdd(mage, &plain, SpellRow(row, 11426), AuraHandle(*plainShield), true);
    CHECK(registry.Dispatch<AuraApplyHook>(11426, plainAdd).IsContinue());
    CHECK_EQ(AuraHandle(*plainShield).Amount(EFFECT_INDEX_0), int32(8069));
    AuraApplyContext noCaster(mage, NULL, SpellRow(row, 11426), AuraHandle(*plainShield), true);
    CHECK(registry.Dispatch<AuraApplyHook>(11426, noCaster).IsContinue());
    CHECK_EQ(AuraHandle(*plainShield).Amount(EFFECT_INDEX_0), int32(8069));
    delete plainShield;
    CHECK(mage.Auras().GetSpellAuraHolderMap().empty());
}
