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

/// Tests of the mage's Shatter, the script of spells/classes/mage/frost/Shatter.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/Frostburn.h"
#include "spells/classes/mage/frost/Shatter.h"
#include "spells/classes/mage/frost/FrostShared.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DamageDoneHook.h"

#include <cstddef>

using namespace MageTests;

namespace
{
    // A mage spell with a damage effect and its class mask, as the client's data holds them.
    struct MaskedSpell
    {
        uint32 id;
        uint32 a;
        uint32 b;
        uint32 c;
    };

    MaskedSpell const MAGE_DAMAGE_SPELLS[] =
    {
        { 116, 0x20, 0x0, 0x0 }, { 120, 0x200, 0x0, 0x0 }, { 122, 0x40, 0x0, 0x0 }, { 133, 0x1, 0x0, 0x8 },
        { 1449, 0x1000, 0x0, 0x0 }, { 2120, 0x4, 0x0, 0x0 }, { 2136, 0x2, 0x0, 0x0 }, { 2948, 0x10, 0x0, 0x0 },
        { 7268, 0x200000, 0x0, 0x0 }, { 11113, 0x0, 0x40, 0x0 }, { 11129, 0x0, 0x4000000, 0x8 },
        { 11366, 0x400000, 0x0, 0x1008 }, { 12654, 0x8000000, 0x0, 0x8 }, { 30451, 0x20000000, 0x0, 0x0 },
        { 30455, 0x20000, 0x0, 0x0 }, { 31661, 0x800000, 0x0, 0x0 }, { 34913, 0x0, 0x8, 0x0 },
        { 42208, 0x80080, 0x0, 0x0 }, { 44425, 0x0, 0x8000, 0x0 }, { 44457, 0x0, 0x20000, 0x8 },
        { 44461, 0x0, 0x10000, 0x0 }, { 44614, 0x0, 0x1000, 0x8 }, { 71757, 0x0, 0x0, 0x20 },
        { 82739, 0x0, 0x0, 0x80 }, { 83619, 0x0, 0x0, 0x0 }, { 83853, 0x0, 0x0, 0x408 },
        { 84721, 0x0, 0x0, 0x4080 }, { 88148, 0x4, 0x0, 0x0 }, { 92315, 0x400000, 0x0, 0x8 },
        { 95969, 0x0, 0x0, 0x4080 },
    };

    // The class masks of Shatter's and Frostburn's first effect.
    MaskedSpell const SHATTER_MASK = { 0, 0x20EA1277, 0x139048, 0xA0 };
    MaskedSpell const FROSTBURN_MASK = { 0, 0x20EA1277, 0x119048, 0x20 };

    bool MaskMeets(MaskedSpell const& talent, MaskedSpell const& spell)
    {
        return (talent.a & spell.a) != 0 || (talent.b & spell.b) != 0 || (talent.c & spell.c) != 0;
    }
}

TEST(MageScripts_TheTwoFrostListsHoldExactlyTheSpellsTheTalentMasksCover)
{
    // Every mage damage spell of the table: listed for Shatter exactly when Shatter's class mask meets its own, and for
    // Frostburn exactly when Frostburn's does; the lists hold 26 and 22 of the table's spells. Arcane Brilliance's
    // buff (1459) and a spell of another class are on neither.
    std::size_t shatter = 0;
    std::size_t frostburn = 0;
    for (MaskedSpell const& spell : MAGE_DAMAGE_SPELLS)
    {
        CHECK_EQ(Mage::ShatterCovers(spell.id), MaskMeets(SHATTER_MASK, spell));
        CHECK_EQ(Mage::FrostburnCovers(spell.id), MaskMeets(FROSTBURN_MASK, spell));
        shatter += Mage::ShatterCovers(spell.id) ? 1 : 0;
        frostburn += Mage::FrostburnCovers(spell.id) ? 1 : 0;
    }
    CHECK_EQ(shatter, std::size_t(26));
    CHECK_EQ(frostburn, std::size_t(22));
    for (uint32 spellId : { 1459u, 1u, 0u })
    {
        CHECK(!Mage::ShatterCovers(spellId));
        CHECK(!Mage::FrostburnCovers(spellId));
    }

    // The hooks hold the same ids, the same body for every id of a list, and the game's table the same beside the
    // other class scripts' rows; the damage-done hook also holds Torment the Weak's three ranks, none of them a spell
    // of the table.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK_EQ(registry.CountAt(CritChanceHook::Key), std::size_t(26));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(22 + sizeof(TORMENT_THE_WEAK_IDS) / sizeof(uint32)));
    CHECK_EQ(game.CountAt(CritChanceHook::Key),
             SpellHandlerGolden::RowsWithClassScripts(registry, CritChanceHook::Key));
    CHECK_EQ(game.CountAt(DamageDoneHook::Key),
             SpellHandlerGolden::RowsWithClassScripts(registry, DamageDoneHook::Key));
    SpellHandler<CritChanceHook>::Function const crit = registry.Find<CritChanceHook>(kFrostbolt);
    SpellHandler<DamageDoneHook>::Function const done = registry.Find<DamageDoneHook>(kFrostbolt);
    CHECK(crit != NULL);
    CHECK(done != NULL);
    for (MaskedSpell const& spell : MAGE_DAMAGE_SPELLS)
    {
        CHECK(registry.Find<CritChanceHook>(spell.id) == (Mage::ShatterCovers(spell.id) ? crit : NULL));
        CHECK(registry.Find<DamageDoneHook>(spell.id) == (Mage::FrostburnCovers(spell.id) ? done : NULL));
        CHECK(game.Find<CritChanceHook>(spell.id) == registry.Find<CritChanceHook>(spell.id));
        CHECK(game.Find<DamageDoneHook>(spell.id) == registry.Find<DamageDoneHook>(spell.id));
    }
}

TEST(MageScripts_ShatterMultipliesTheCritChanceByTwoOrThree)
{
    CHECK_EQ(Mage::ShatterFactor(false, false), 1.0f);
    CHECK_EQ(Mage::ShatterFactor(true, false), 2.0f);
    CHECK_EQ(Mage::ShatterFactor(false, true), 3.0f);
    CHECK_EQ(Mage::ShatterFactor(true, true), 3.0f);
}

TEST(MageScripts_ASpellCountsItsTargetAsFrozenByTheStateOrByAFingersChargeForTwoSpells)
{
    BareCreature caster;
    BareCreature victim;
    BareCreature fingers;
    HolderStorage fingersStorage;
    fingers.HoldAura(kFingersOfFrost, EmptyHolder(fingersStorage));
    SpellRowStorage row;

    // An unfrozen target: Ice Lance and Deep Freeze count it as frozen under Fingers of Frost alone; Frostbolt, a
    // Frostfire Bolt without Brain Freeze's buff and the rest do not, and nothing does without the charge. Deep
    // Freeze's damage does not, with the charge or without.
    for (uint32 spellId : { kIceLance, kDeepFreeze })
    {
        CHECK_EQ(int(Mage::CountsAsFrozen(fingers, victim, SpellRow(row, spellId), SPELL_DIRECT_DAMAGE, 0)),
                 int(Mage::FINGERS));
        CHECK_EQ(int(Mage::CountsAsFrozen(caster, victim, SpellRow(row, spellId), SPELL_DIRECT_DAMAGE, 0)),
                 int(Mage::NOT_FROZEN));
    }
    for (uint32 spellId : { kFrostbolt, kFrostfireBoltSpell, 122u, 133u })
    {
        CHECK_EQ(int(Mage::CountsAsFrozen(fingers, victim, SpellRow(row, spellId), SPELL_DIRECT_DAMAGE, 0)),
                 int(Mage::NOT_FROZEN));
        CHECK_EQ(int(Mage::CountsAsFrozen(caster, victim, SpellRow(row, spellId), SPELL_DIRECT_DAMAGE, 0)),
                 int(Mage::NOT_FROZEN));
    }
    CHECK_EQ(int(Mage::CountsAsFrozen(caster, victim, SpellRow(row, kDeepFreezeDamage), SPELL_DIRECT_DAMAGE, 0)),
             int(Mage::NOT_FROZEN));
    CHECK_EQ(int(Mage::CountsAsFrozen(fingers, victim, SpellRow(row, kDeepFreezeDamage), SPELL_DIRECT_DAMAGE, 0)),
             int(Mage::NOT_FROZEN));

    // The Frostfire Bolt Brain Freeze makes instant counts it as frozen under Fingers of Frost, and not without it; one
    // cast in full does not, under a buff that came during its cast too.
    BareCreature brainFreeze;
    BareCreature both;
    HolderStorage brainFreezeStorage;
    HolderStorage bothFingers;
    HolderStorage bothBrainFreeze;
    brainFreeze.HoldAura(kBrainFreezeBuff, EmptyHolder(brainFreezeStorage));
    both.HoldAura(kFingersOfFrost, EmptyHolder(bothFingers));
    both.HoldAura(kBrainFreezeBuff, EmptyHolder(bothBrainFreeze));
    CHECK_EQ(int(Mage::CountsAsFrozen(both, victim, SpellRow(row, kFrostfireBoltSpell), SPELL_DIRECT_DAMAGE, 0)),
             int(Mage::FINGERS));
    CHECK_EQ(int(Mage::CountsAsFrozen(both, victim, SpellRow(row, kFrostfireBoltSpell), SPELL_DIRECT_DAMAGE, 2500)),
             int(Mage::NOT_FROZEN));
    CHECK_EQ(int(Mage::CountsAsFrozen(brainFreeze, victim, SpellRow(row, kFrostfireBoltSpell), SPELL_DIRECT_DAMAGE, 0)),
             int(Mage::NOT_FROZEN));
    CHECK_EQ(int(Mage::CountsAsFrozen(both, victim, SpellRow(row, kFrostbolt), SPELL_DIRECT_DAMAGE, 0)),
             int(Mage::NOT_FROZEN));

    // The bolt's periodic effect counts the target by its own state alone: under both buffs it does not count an
    // unfrozen target as frozen, and neither does any other periodic effect.
    for (uint32 spellId : { kFrostfireBoltSpell, kIceLance, kDeepFreezeDamage })
    {
        CHECK_EQ(int(Mage::CountsAsFrozen(both, victim, SpellRow(row, spellId), DOT, 0)), int(Mage::NOT_FROZEN));
    }

    // A frozen target: every spell counts it as frozen, with the charge or without, and so does a periodic effect.
    Freeze(victim);
    CHECK(victim.Auras().IsFrozen());
    for (uint32 spellId : { kIceLance, kDeepFreeze, kDeepFreezeDamage, kFrostbolt, kFrostfireBoltSpell, 122u })
    {
        CHECK_EQ(int(Mage::CountsAsFrozen(fingers, victim, SpellRow(row, spellId), SPELL_DIRECT_DAMAGE, 0)),
                 int(Mage::REALLY_FROZEN));
        CHECK_EQ(int(Mage::CountsAsFrozen(caster, victim, SpellRow(row, spellId), SPELL_DIRECT_DAMAGE, 0)),
                 int(Mage::REALLY_FROZEN));
    }
    CHECK_EQ(int(Mage::CountsAsFrozen(both, victim, SpellRow(row, kFrostfireBoltSpell), DOT, 0)),
             int(Mage::REALLY_FROZEN));
}

TEST(MageScripts_ShatterRaisesTheCritChanceOfASpellThatCountsItsTargetAsFrozen)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature none;
    BareCreature rankOne;
    BareCreature rankTwo;
    BareCreature victim;
    HolderStorage oneStorage;
    HolderStorage twoStorage;
    rankOne.HoldAura(kShatterRankOne, EmptyHolder(oneStorage));
    rankTwo.HoldAura(kShatterRankTwo, EmptyHolder(twoStorage));
    SpellRowStorage row;

    // An unfrozen target leaves the chance as it is.
    float chance = 20.0f;
    CritChanceContext unfrozen(rankTwo, victim, SpellRow(row, kFrostbolt), SPELL_DIRECT_DAMAGE, chance);
    CHECK(registry.Dispatch<CritChanceHook>(kFrostbolt, unfrozen).IsContinue());
    CHECK_EQ(chance, 20.0f);

    // A frozen one: 20 becomes 40 with the first rank, 60 with the second and stays 20 without Shatter; 35 becomes 70
    // and 105 (the engine caps the chance later).
    Freeze(victim);
    struct Vector
    {
        BareCreature* caster;
        float chance;
        float expected;
    };
    Vector const vectors[] =
    {
        { &rankOne, 20.0f, 40.0f }, { &rankTwo, 20.0f, 60.0f }, { &none, 20.0f, 20.0f },
        { &rankOne, 35.0f, 70.0f }, { &rankTwo, 35.0f, 105.0f },
    };
    for (Vector const& v : vectors)
    {
        float value = v.chance;
        CritChanceContext frozen(*v.caster, victim, SpellRow(row, kFrostbolt), SPELL_DIRECT_DAMAGE, value);
        CHECK(registry.Dispatch<CritChanceHook>(kFrostbolt, frozen).IsContinue());
        CHECK(Near(value, v.expected));
    }

    // Flame Orb's hit (82739) is on the list: it takes the factor the same way.
    float orbHit = 10.0f;
    CritChanceContext orb(rankTwo, victim, SpellRow(row, 82739), SPELL_DIRECT_DAMAGE, orbHit);
    CHECK(registry.Dispatch<CritChanceHook>(82739, orb).IsContinue());
    CHECK(Near(orbHit, 30.0f));

    // A Frostfire Bolt of a caster with the second rank, Fingers of Frost and Brain Freeze's buff: its hit at an
    // unfrozen target takes the factor, a tick of its periodic effect does not; a tick at a frozen target does.
    BareCreature boltMage;
    BareCreature unfrozenVictim;
    HolderStorage boltShatter;
    HolderStorage boltFingers;
    HolderStorage boltBrainFreeze;
    boltMage.HoldAura(kShatterRankTwo, EmptyHolder(boltShatter));
    boltMage.HoldAura(kFingersOfFrost, EmptyHolder(boltFingers));
    boltMage.HoldAura(kBrainFreezeBuff, EmptyHolder(boltBrainFreeze));
    struct TickVector
    {
        Unit* victim;
        DamageEffectType type;
        float expected;
    };
    TickVector const ticks[] =
    {
        { &unfrozenVictim, SPELL_DIRECT_DAMAGE, 60.0f }, { &unfrozenVictim, DOT, 20.0f }, { &victim, DOT, 60.0f },
    };
    for (TickVector const& v : ticks)
    {
        float value = 20.0f;
        CritChanceContext bolt(boltMage, *v.victim, SpellRow(row, kFrostfireBoltSpell), v.type, value);
        CHECK(registry.Dispatch<CritChanceHook>(kFrostfireBoltSpell, bolt).IsContinue());
        CHECK(Near(value, v.expected));
    }

    // Deep Freeze's damage (71757) takes the factor at a frozen target alone: at an unfrozen one the chance stays as
    // it is, whether the caster holds a Fingers of Frost charge or not.
    BareCreature deepFreezeMage;
    HolderStorage deepFreezeShatter;
    HolderStorage deepFreezeFingers;
    deepFreezeMage.HoldAura(kShatterRankTwo, EmptyHolder(deepFreezeShatter));
    deepFreezeMage.HoldAura(kFingersOfFrost, EmptyHolder(deepFreezeFingers));
    for (BareCreature* caster : { &rankTwo, &deepFreezeMage })
    {
        float unfrozenChance = 20.0f;
        CritChanceContext atUnfrozen(*caster, unfrozenVictim, SpellRow(row, kDeepFreezeDamage), SPELL_DIRECT_DAMAGE,
                                     unfrozenChance);
        CHECK(registry.Dispatch<CritChanceHook>(kDeepFreezeDamage, atUnfrozen).IsContinue());
        CHECK_EQ(unfrozenChance, 20.0f);
        float frozenChance = 20.0f;
        CritChanceContext atFrozen(*caster, victim, SpellRow(row, kDeepFreezeDamage), SPELL_DIRECT_DAMAGE,
                                   frozenChance);
        CHECK(registry.Dispatch<CritChanceHook>(kDeepFreezeDamage, atFrozen).IsContinue());
        CHECK(Near(frozenChance, 60.0f));
    }

    // The engine adds the spell's flat crit-chance modifiers after the hook, and Shatter multiplies them too: a sheet
    // chance of 20 with Glyph of Frostbolt's 5 and the second rank leaves 70 at the hook and ends at 75; without the
    // glyph it leaves 60. The first rank with the glyph ends at 50.
    CHECK(Near(Mage::ShatterCritChance(20.0f, 3.0f, 5.0f), 70.0f));
    CHECK(Near(Mage::ShatterCritChance(20.0f, 3.0f, 5.0f) + 5.0f, 75.0f));
    CHECK(Near(Mage::ShatterCritChance(20.0f, 3.0f, 0.0f), 60.0f));
    CHECK(Near(Mage::ShatterCritChance(20.0f, 2.0f, 5.0f) + 5.0f, 50.0f));
    CHECK(Near(Mage::ShatterCritChance(20.0f, 1.0f, 5.0f), 20.0f));
}
