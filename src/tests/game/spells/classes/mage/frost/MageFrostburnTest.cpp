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

/// Tests of the mage's Frostburn, the script of spells/classes/mage/frost/Frostburn.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageDoneHook.h"

using namespace MageTests;

namespace
{
    uint32 const kFrostburn = 76613;
}

TEST(MageScripts_FrostburnShatterAndIceLanceMultiplyTheDamageOnceEachForAFrozenTarget)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    static StoredAuras shatterOne;
    static StoredAuras shatterTwo;
    static StoredAuras frostburnRow;
    static StoredAuras iceLanceRow;
    StoreAuras(shatterOne, kShatterRankOne, 2, 10);
    StoreAuras(shatterTwo, kShatterRankTwo, 2, 20);
    SpellEntry const* frostburn = StoreAuras(frostburnRow, kFrostburn, 1, 5);
    frostburnRow.spell.effect.EffectAura = SPELL_AURA_DUMMY;    // as in the client's data; it keeps a mastery's fraction
    StoreAuras(iceLanceRow, kIceLance, 2, 100);

    BareCreature plain;
    BareCreature frostMage;
    BareCreature shatterMage;
    BareCreature fingersMage;
    BareCreature victim;
    SpellRowStorage row;
    HolderStorage oneStorage;
    HolderStorage twoStorage;
    HolderStorage fingersStorage;
    SpellAuraHolder* frostburnHolder = HolderWithOneAura(frostburn, frostMage, EFFECT_INDEX_0, 5);
    frostMage.HoldAura(kFrostburn, *frostburnHolder);
    shatterMage.HoldAura(kShatterRankTwo, EmptyHolder(twoStorage));
    fingersMage.HoldAura(kFingersOfFrost, EmptyHolder(fingersStorage));
    BareCreature rankOneMage;
    rankOneMage.HoldAura(kShatterRankOne, EmptyHolder(oneStorage));

    // An unfrozen target takes none of it.
    float mod = 1.5f;
    DamageDoneContext unfrozen(frostMage, victim, SpellRow(row, kFrostbolt), SPELL_DIRECT_DAMAGE, mod);
    CHECK(registry.Dispatch<DamageDoneHook>(kFrostbolt, unfrozen).IsContinue());
    CHECK_EQ(mod, 1.5f);

    Freeze(victim);
    struct Vector
    {
        BareCreature* caster;
        uint32 spellId;
        float expected;
    };
    Vector const vectors[] =
    {
        { &frostMage, 133, 1.05f },                 // Frostburn's 5 percent alone
        { &frostMage, 116, 1.05f },                 // no Shatter: no Frostbolt bonus
        { &frostMage, kIceLance, 2.1f },            // Ice Lance doubles, then Frostburn
        { &frostMage, kDeepFreezeDamage, 1.05f },   // Deep Freeze's damage takes Frostburn
        { &shatterMage, kFrostbolt, 1.2f },         // Shatter's second rank: 20 percent, no Frostburn
        { &rankOneMage, kFrostbolt, 1.1f },         // the first rank: 10 percent
        { &shatterMage, 133, 1.0f },                // only Frostbolt takes the Shatter percent
        { &plain, kIceLance, 2.0f },                // Ice Lance doubles with no talent
        { &plain, 2136, 1.0f },
    };
    for (Vector const& v : vectors)
    {
        float value = 1.0f;
        DamageDoneContext frozen(*v.caster, victim, SpellRow(row, v.spellId), SPELL_DIRECT_DAMAGE, value);
        CHECK(registry.Dispatch<DamageDoneHook>(v.spellId, frozen).IsContinue());
        CHECK(Near(value, v.expected));
    }

    // Under Fingers of Frost at an unfrozen target, Ice Lance and Deep Freeze count it as frozen: Ice Lance doubles,
    // and deals 25 percent more for the charge it uses; at a frozen target the charge adds the same 25 percent.
    BareCreature unfrozenVictim;
    float lance = 1.0f;
    DamageDoneContext fingersLance(fingersMage, unfrozenVictim, SpellRow(row, kIceLance), SPELL_DIRECT_DAMAGE, lance);
    CHECK(registry.Dispatch<DamageDoneHook>(kIceLance, fingersLance).IsContinue());
    CHECK(Near(lance, 2.5f));
    float frozenLance = 1.0f;
    DamageDoneContext fingersFrozenLance(fingersMage, victim, SpellRow(row, kIceLance), SPELL_DIRECT_DAMAGE,
                                         frozenLance);
    CHECK(registry.Dispatch<DamageDoneHook>(kIceLance, fingersFrozenLance).IsContinue());
    CHECK(Near(frozenLance, 2.5f));
    float bolt = 1.0f;
    DamageDoneContext fingersBolt(fingersMage, unfrozenVictim, SpellRow(row, kFrostbolt), SPELL_DIRECT_DAMAGE, bolt);
    CHECK(registry.Dispatch<DamageDoneHook>(kFrostbolt, fingersBolt).IsContinue());
    CHECK_EQ(bolt, 1.0f);

    // Deep Freeze's damage takes Frostburn at an unfrozen target too, and nothing more: no Frostburn, no bonus.
    float deepFreeze = 1.0f;
    DamageDoneContext unfrozenDeepFreeze(frostMage, unfrozenVictim, SpellRow(row, kDeepFreezeDamage),
                                         SPELL_DIRECT_DAMAGE, deepFreeze);
    CHECK(registry.Dispatch<DamageDoneHook>(kDeepFreezeDamage, unfrozenDeepFreeze).IsContinue());
    CHECK(Near(deepFreeze, 1.05f));
    float fingersDeepFreeze = 1.0f;
    DamageDoneContext noFrostburn(fingersMage, unfrozenVictim, SpellRow(row, kDeepFreezeDamage), SPELL_DIRECT_DAMAGE,
                                  fingersDeepFreeze);
    CHECK(registry.Dispatch<DamageDoneHook>(kDeepFreezeDamage, noFrostburn).IsContinue());
    CHECK_EQ(fingersDeepFreeze, 1.0f);

    // A Frostfire Bolt under Fingers of Frost and Brain Freeze's buff: its hit at an unfrozen target takes Frostburn,
    // the amount of its periodic effect does not; at a frozen target the periodic amount takes it too.
    BareCreature boltMage;
    HolderStorage boltFingers;
    HolderStorage boltBrainFreeze;
    SpellAuraHolder* boltFrostburn = HolderWithOneAura(frostburn, boltMage, EFFECT_INDEX_0, 5);
    boltMage.HoldAura(kFrostburn, *boltFrostburn);
    boltMage.HoldAura(kFingersOfFrost, EmptyHolder(boltFingers));
    boltMage.HoldAura(kBrainFreezeBuff, EmptyHolder(boltBrainFreeze));
    struct TypeVector
    {
        Unit* victim;
        DamageEffectType type;
        float expected;
    };
    TypeVector const types[] =
    {
        { &unfrozenVictim, SPELL_DIRECT_DAMAGE, 1.05f }, { &unfrozenVictim, DOT, 1.0f }, { &victim, DOT, 1.05f },
    };
    for (TypeVector const& v : types)
    {
        float value = 1.0f;
        DamageDoneContext ffb(boltMage, *v.victim, SpellRow(row, kFrostfireBoltSpell), v.type, value);
        CHECK(registry.Dispatch<DamageDoneHook>(kFrostfireBoltSpell, ffb).IsContinue());
        CHECK(Near(value, v.expected));
    }

    // A mastery's fraction counts: an amount of 5.9 multiplies by 1.059.
    AuraHandle(*frostburnHolder).SetExactAmount(EFFECT_INDEX_0, 5.9f);
    float fraction = 1.0f;
    DamageDoneContext exactAmount(frostMage, victim, SpellRow(row, 133), SPELL_DIRECT_DAMAGE, fraction);
    CHECK(registry.Dispatch<DamageDoneHook>(133, exactAmount).IsContinue());
    CHECK(Near(fraction, 1.059f));

    // A Frostburn of no amount (a mage without the Mastery passive) multiplies nothing.
    AuraHandle(*frostburnHolder).SetAmount(EFFECT_INDEX_0, 0);
    float none = 1.0f;
    DamageDoneContext noAmount(frostMage, victim, SpellRow(row, 133), SPELL_DIRECT_DAMAGE, none);
    CHECK(registry.Dispatch<DamageDoneHook>(133, noAmount).IsContinue());
    CHECK_EQ(none, 1.0f);
    delete frostburnHolder;
    delete boltFrostburn;
}
