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

/// Tests of the mage's Torment The Weak, the script of spells/classes/mage/arcane/TormentTheWeak.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/TormentTheWeak.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/DamageDoneHook.h"

using namespace MageTests;

namespace
{
    // The class options of a mage spell, and a test-only spell of one aura that the tests list under a slow's aura
    // type, put into the stores once for the rest of the run; no other test uses these ids.
    const uint32 kOptionsMageSpell = 94212;
    const uint32 kListedSlowSpell = 94213;

    SpellClassOptionsEntry s_optionsMageSpell;

    // A Spell.dbc row with only its id, its school mask and the mage's class options.
    SpellEntry const& MageSpellRow(SpellRowStorage& storage, uint32 spellId, uint32 schoolMask)
    {
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            s_optionsMageSpell.SpellClassMask = ClassFamilyMask(0, 0);
            s_optionsMageSpell.SpellClassSet = SPELLFAMILY_MAGE;
            sSpellClassOptionsStore.SetEntry(kOptionsMageSpell, &s_optionsMageSpell);
        }
        SpellRow(storage, spellId);
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->SchoolMask = schoolMask;
        row->ClassOptionsID = kOptionsMageSpell;
        return *row;
    }

    // The test-only spell whose one aura, of -50, the tests list under a slow's aura type.
    SpellEntry const* ListedSlowSpell()
    {
        static StoredAuras rows;
        return StoreAuras(rows, kListedSlowSpell, 1, -50);
    }
}

TEST(MageScripts_TormentTheWeakCountsMovementAttackAndCastSlows)
{
    // A negative amount of a movement-speed, an attack-speed or a cast-speed aura, or of one of all speeds (all haste,
    // and the creature slows of all speeds), counts.
    uint32 const slows[] =
    {
        SPELL_AURA_MOD_DECREASE_SPEED, SPELL_AURA_MOD_ATTACKSPEED, SPELL_AURA_MOD_ATTACKSPEED_2, SPELL_AURA_MOD_MELEE_HASTE,
        SPELL_AURA_MOD_RANGED_HASTE, SPELL_AURA_MOD_MELEE_RANGED_HASTE, SPELL_AURA_HASTE_RANGED,
        SPELL_AURA_MOD_MELEE_ATTACK_SPEED, SPELL_AURA_MOD_RANGED_ATTACK_SPEED, SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK,
        SPELL_AURA_HASTE_SPELLS, SPELL_AURA_HASTE_ALL, SPELL_AURA_SLOW_ALL,
    };
    for (uint32 type : slows)
    {
        CHECK(Mage::CountsAsSlow(type, -1));
        CHECK(Mage::CountsAsSlow(type, -60));
        CHECK(!Mage::CountsAsSlow(type, 0));
        CHECK(!Mage::CountsAsSlow(type, 30));
    }

    // A root, a stun, a speed aura of another kind, ranged ammunition haste, a damage-taken aura and a dummy do not.
    for (uint32 type : { SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_STUN, SPELL_AURA_MOD_INCREASE_SPEED, SPELL_AURA_MOD_SPEED_NOT_STACK,
                         SPELL_AURA_MOD_RANGED_AMMO_HASTE, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, SPELL_AURA_DUMMY })
    {
        CHECK(!Mage::CountsAsSlow(type, -50));
    }
}

TEST(MageScripts_IsSnaredOrSlowedReadsTheAurasOnTheUnit)
{
    SpellEntry const* spell = ListedSlowSpell();
    BareCreature plain;
    CHECK(!Mage::IsSnaredOrSlowed(plain));

    // One aura on the unit, listed under the type: a movement slow as Hamstring's, a cast slow as Mind-numbing
    // Poison's and an attack slow as Thunder Clap's each slow it; a speed aura of a positive amount and a root do not.
    struct Listed
    {
        AuraType type;
        int32 amount;
        bool slowed;
    };
    Listed const cases[] =
    {
        { SPELL_AURA_MOD_DECREASE_SPEED, -50, true }, { SPELL_AURA_HASTE_SPELLS, -30, true },
        { SPELL_AURA_MOD_ATTACKSPEED_2, -20, true }, { SPELL_AURA_MOD_DECREASE_SPEED, 30, false },
        { SPELL_AURA_MOD_ROOT, -50, false },
    };
    for (Listed const& listed : cases)
    {
        BareCreature unit;
        SpellAuraHolder* holder = HolderWithOneAura(spell, unit, EFFECT_INDEX_0, listed.amount);
        unit.ListAura(listed.type, holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
        CHECK_EQ(Mage::IsSnaredOrSlowed(unit), listed.slowed);
        delete holder;
    }
}

TEST(MageScripts_IsSnaredOrSlowedSkipsAMeleeSpeedAuraThatItsOwnHasteCancels)
{
    // A holder of +20 melee haste and -20 melee attack speed (Improved Blood Presence's rune speed: its swing is
    // unchanged) slows nothing; a holder whose two amounts do not cancel, or one with the attack speed aura alone,
    // slows. The unit lists each aura under its type and holds the holder, as a unit in the world does.
    struct Listed
    {
        uint32 spellId;
        int32 haste;
        int32 speed;
        bool slowed;
    };
    static StoredAuras rows[3];
    Listed const cases[] =
    {
        { 94214, 20, -20, false }, { 94215, 10, -20, true }, { 94216, 0, -20, true },
    };
    for (std::size_t i = 0; i < 3; ++i)
    {
        Listed const& listed = cases[i];
        SpellEntry const* spell = StoreAuras(rows[i], listed.spellId, 2, 0);
        rows[i].spell.effect.EffectAura = SPELL_AURA_MOD_MELEE_HASTE;
        rows[i].more[0].EffectAura = SPELL_AURA_MOD_MELEE_ATTACK_SPEED;
        BareCreature unit;
        SpellAuraHolder* holder = HolderWithOneAura(spell, unit, EFFECT_INDEX_0, listed.haste);
        int32 speed = listed.speed;
        holder->AddAura(CreateAura(spell, EFFECT_INDEX_1, &speed, holder, &unit), EFFECT_INDEX_1);
        unit.HoldAura(listed.spellId, *holder);
        unit.ListAura(SPELL_AURA_MOD_MELEE_HASTE, holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
        unit.ListAura(SPELL_AURA_MOD_MELEE_ATTACK_SPEED, holder->GetAuraByEffectIndex(EFFECT_INDEX_1));
        CHECK_EQ(Mage::IsSnaredOrSlowed(unit), listed.slowed);
        unit.Auras().GetSpellAuraHolderMap().clear();
        delete holder;
    }
}

TEST(MageScripts_TormentTheWeakMultipliesTheMagesArcaneSpellsAtASlowedTarget)
{
    // 1 + the rank's percent for a mage spell whose school mask holds Arcane, at a target that is snared or slowed.
    CHECK(Near(Mage::TormentTheWeakMultiplier(6, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_ARCANE, true), 1.06f));
    CHECK(Near(Mage::TormentTheWeakMultiplier(4, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_ARCANE, true), 1.04f));
    CHECK(Near(Mage::TormentTheWeakMultiplier(2, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_ARCANE, true), 1.02f));
    CHECK(Near(Mage::TormentTheWeakMultiplier(6, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_ARCANE | SPELL_SCHOOL_MASK_FIRE, true),
               1.06f));

    // 1 at a target that is not, for a spell of other schools (Fireball's, Frostfire Bolt's), for a spell of no
    // mage, and with no percent.
    CHECK_EQ(Mage::TormentTheWeakMultiplier(6, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_ARCANE, false), 1.0f);
    CHECK_EQ(Mage::TormentTheWeakMultiplier(6, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_FIRE, true), 1.0f);
    CHECK_EQ(Mage::TormentTheWeakMultiplier(6, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_FROST, true), 1.0f);
    CHECK_EQ(Mage::TormentTheWeakMultiplier(6, SPELLFAMILY_GENERIC, SPELL_SCHOOL_MASK_ARCANE, true), 1.0f);
    CHECK_EQ(Mage::TormentTheWeakMultiplier(0, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_ARCANE, true), 1.0f);
}

TEST(MageScripts_TormentTheWeaksRanksRaiseTheDamageAtTheDamageDoneHook)
{
    // The rows: the three ranks at the damage-done hook, one body, not Frostburn's, the same in the game's table.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<DamageDoneHook>(registry, TORMENT_THE_WEAK_IDS);
    SpellHandler<DamageDoneHook>::Function const torment = registry.Find<DamageDoneHook>(55340);
    for (uint32 rank : TORMENT_THE_WEAK_IDS)
    {
        CHECK(registry.Find<DamageDoneHook>(rank) == torment);
    }
    CHECK(torment != registry.Find<DamageDoneHook>(30451));

    // A mage who holds the third rank (6), as the engine runs the row for the dummy aura he holds: his Arcane spell
    // at a snared Camel deals 6% more, on top of the multiplier so far.
    static StoredAuras rankRows;
    SpellEntry const* rank = StoreAuras(rankRows, 55340, 1, 6);
    SpellEntry const* slow = ListedSlowSpell();
    BareCreature mage;
    SpellAuraHolder* talent = HolderWithOneAura(rank, mage, EFFECT_INDEX_0, 6);
    mage.HoldAura(55340, *talent);
    BareCreature snared;
    SpellAuraHolder* snare = HolderWithOneAura(slow, snared, EFFECT_INDEX_0, -50);
    snared.ListAura(SPELL_AURA_MOD_DECREASE_SPEED, snare->GetAuraByEffectIndex(EFFECT_INDEX_0));
    BareCreature unslowed;
    BareCreature plain;
    SpellRowStorage arcaneRow;
    SpellRowStorage fireRow;
    SpellEntry const& arcane = MageSpellRow(arcaneRow, 30451, SPELL_SCHOOL_MASK_ARCANE);
    SpellEntry const& fire = MageSpellRow(fireRow, 133, SPELL_SCHOOL_MASK_FIRE);

    float mod = 1.5f;
    DamageDoneContext slowed(mage, snared, arcane, SPELL_DIRECT_DAMAGE, mod);
    CHECK(registry.Dispatch<DamageDoneHook>(55340, slowed).IsContinue());
    CHECK(Near(mod, 1.5f * 1.06f));

    // Nothing at a Camel that is not slowed, for his Fire spell, or for a caster without the talent.
    float notSlowed = 1.0f;
    DamageDoneContext freeCtx(mage, unslowed, arcane, SPELL_DIRECT_DAMAGE, notSlowed);
    CHECK(registry.Dispatch<DamageDoneHook>(55340, freeCtx).IsContinue());
    CHECK_EQ(notSlowed, 1.0f);
    float fireMod = 1.0f;
    DamageDoneContext fireCtx(mage, snared, fire, SPELL_DIRECT_DAMAGE, fireMod);
    CHECK(registry.Dispatch<DamageDoneHook>(55340, fireCtx).IsContinue());
    CHECK_EQ(fireMod, 1.0f);
    float plainMod = 1.0f;
    DamageDoneContext plainCtx(plain, snared, arcane, SPELL_DIRECT_DAMAGE, plainMod);
    CHECK(registry.Dispatch<DamageDoneHook>(55340, plainCtx).IsContinue());
    CHECK_EQ(plainMod, 1.0f);
    delete talent;
    delete snare;
}
