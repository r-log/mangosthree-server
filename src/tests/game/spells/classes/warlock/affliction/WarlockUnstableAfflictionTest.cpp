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

/// Tests of the leaves of the warlock's unstable affliction (affliction/UnstableAffliction.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "spells/SpellCooldownMgr.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/warlock/affliction/UnstableAffliction.h"
#include "spells/classes/warlock/affliction/Pandemic.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <vector>

using namespace WarlockTests;

namespace
{
    // A bare creature that holds a spell power aura on the per-type list the engine reads it from, from a holder made
    // through its constructor; it deletes it when it goes. Its rank factor is 1, as a creature with no template reads
    // none, so that the done-side step of a damage over time runs on it.
    class SpellPowerCaster : public BareCreature
    {
        public:
            ~SpellPowerCaster()
            {
                Drop();
            }

            float SpellDamageRankFactor() const override
            {
                return 1.0f;
            }

            // A bare creature has no template, whose type the done side asks of the victim.
            uint32 GetCreatureType() const override
            {
                return CREATURE_TYPE_HUMANOID;
            }

            // Holds `spell`'s effect 0, a MOD_DAMAGE_DONE aura.
            void Hold(SpellEntry const* spell)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(spell, this, NULL, NULL, NULL);
                holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, NULL, holder, this), EFFECT_INDEX_0);
                Auras().AddAuraToModList(holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
                m_held.push_back(holder);
            }

            // Takes the spell power off the list and deletes its holder.
            void Drop()
            {
                Auras().ByType(SPELL_AURA_MOD_DAMAGE_DONE).clear();
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
                m_held.clear();
            }

        private:
            std::vector<SpellAuraHolder*> m_held;
    };

    // A spell of Unstable Affliction's shape under an id of its own (the real id belongs to other tests' rows): 15 s,
    // its one effect the periodic damage at index 1, every 3 s, of 110 and a spell power coefficient of 0.2, of the Shadow
    // school; and a spell of +300 damage done at every school.
    uint32 const AFFLICTION_SHAPE = 94245;

    uint32 const SPELL_POWER = 94246;

    ServerSpell s_shape;

    SpellDurationEntry s_shapeDuration;

    ServerSpell s_power;

    void StoreShape()
    {
        s_shapeDuration.ID = AFFLICTION_SHAPE;
        s_shapeDuration.Duration[0] = 15000;
        s_shapeDuration.Duration[1] = 0;
        s_shapeDuration.Duration[2] = 15000;
        sSpellDurationStore.SetEntry(AFFLICTION_SHAPE, &s_shapeDuration);
        s_shape.Entry().ID = AFFLICTION_SHAPE;
        s_shape.Entry().DurationIndex = AFFLICTION_SHAPE;
        s_shape.Entry().SchoolMask = SPELL_SCHOOL_MASK_SHADOW;
        s_shape.effect = SpellEffectEntry();
        s_shape.effect.SpellID = AFFLICTION_SHAPE;
        s_shape.effect.EffectIndex = EFFECT_INDEX_1;
        s_shape.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        s_shape.effect.EffectAura = SPELL_AURA_PERIODIC_DAMAGE;
        s_shape.effect.EffectAuraPeriod = 3000;
        s_shape.effect.EffectBasePoints = 110;
        s_shape.effect.EffectBonusCoefficient = 0.2f;
        s_shape.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(AFFLICTION_SHAPE, &s_shape.Entry());
        AddSpellEffectEntry(&s_shape.effect);

        s_power.Entry().ID = SPELL_POWER;
        s_power.effect = SpellEffectEntry();
        s_power.effect.SpellID = SPELL_POWER;
        s_power.effect.EffectIndex = EFFECT_INDEX_0;
        s_power.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        s_power.effect.EffectAura = SPELL_AURA_MOD_DAMAGE_DONE;
        s_power.effect.EffectBasePoints = 300;
        s_power.effect.EffectMiscValue_0 = SPELL_SCHOOL_MASK_ALL;
        s_power.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(SPELL_POWER, &s_power.Entry());
        AddSpellEffectEntry(&s_power.effect);
    }
}

TEST(WarlockHauntUa_TheBacklashIsTwiceNineTicksPlusOneAndEightTenthsOfTheSpellPower)
{
    // The client's text "$*9;s2": nine times the periodic effect's value, 223 at level 85; the 4.1.0 notes double it;
    // the spell power part is nine times 0.2 of it, the coefficient of the periodic effect's second row.
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 0, 0.2f), 4014);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 1000, 0.2f), 5814);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 4000, 0.2f), 11214);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(1, 0, 0.2f), 18);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0, 1000, 0.2f), 1800);

    // The fraction is cut off: 1.8 x 3 is 5.4 and 1.8 x 4 is 7.2.
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 3, 0.2f), 4014 + 5);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 4, 0.2f), 4014 + 7);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 1, 0.2f), 4014 + 1);

    // Nothing makes nothing; a value or a spell power below 0 counts as 0.
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0, 0, 0.2f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(-5, 0, 0.2f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0, -500, 0.2f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, -500, 0.2f), 4014);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(-223, 1000, 0.2f), 1800);

    // The coefficient is the spell's: without one the spell power adds nothing, and one below 0 counts as 0.
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 1000, 0.0f), 4014);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 1000, -0.2f), 4014);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(223, 1000, 0.4f), 4014 + 3600);

    // The sum is held to the largest int32.
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0x7FFFFFFF, 0x7FFFFFFF, 0.2f), 0x7FFFFFFF);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0x7FFFFFFF, 0, 0.2f), 0x7FFFFFFF);
    CHECK_EQ(Warlock::UnstableAfflictionBacklash(0, 0x7FFFFFFF, 0.2f), 0x7FFFFFFF);
}

TEST(WarlockHauntUa_TheBacklashTakesTheWarlocksShadowDoneMultiplierOnce)
{
    // 31117 takes no damage modifier of its own, so the word takes his Shadow Mastery (30%) at the dispel: the box's
    // 6121 becomes 7957, the fraction cut off.
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(6121, 1.30f), 7957);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(4321, 1.0f), 4321);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(10, 1.25f), 12);

    // Nothing makes nothing; a word or a multiplier of 0 or less gives 0; the product is held to the largest int32.
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(0, 1.30f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(-5, 1.30f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(6121, 0.0f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(6121, -1.0f), 0);
    CHECK_EQ(Warlock::UnstableAfflictionBacklashDone(0x7FFFFFFF, 2.0f), 0x7FFFFFFF);
}

TEST(WarlockHauntUa_UnstableAfflictionsRowsLeaveTheWordAloneWhenNothingIsDispelled)
{
    // The aura-apply row reckons the backlash at the real call, for a caster it finds, which needs a world: scenario
    // 1326 records it. At the call before the stacking checks, and for a holder whose caster is not found, the word
    // stays 0. The aura-remove row casts the backlash for a dispel alone (the mode and the dispeller both); every
    // other removal, and a dispel that names no dispeller, casts nothing and leaves the word.
    StoreHeldForHauntUa();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, UNSTABLE_AFFLICTION);
    BareCreature warlock;
    warlock.Be(2961, 600021);
    BareCreature target;
    target.Be(50249, 600022);
    BareCreature dispeller;
    dispeller.Be(50249, 600023);
    SpellAuraHolder* holder = HoldFromCaster(UNSTABLE_AFFLICTION, target, warlock);

    AuraApplyContext before(target, &warlock, row, AuraHandle(*holder), false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(UNSTABLE_AFFLICTION, before).IsContinue());
    CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 0);
    AuraApplyContext orphan(target, NULL, row, AuraHandle(*holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(UNSTABLE_AFFLICTION, orphan).IsContinue());
    CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 0);

    AuraHandle(*holder).ScriptWord(SCRIPT_WORD) = 5814;
    for (AuraRemoveMode mode : MODES)
    {
        // No dispeller named: whatever the mode, nothing is cast.
        AuraRemoveContext none(target, &warlock, row, AuraHandle(*holder), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(UNSTABLE_AFFLICTION, none).IsContinue());
        CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 5814);

        // A dispeller named for a removal that is no dispel: nothing is cast either.
        if (mode != AURA_REMOVE_BY_DISPEL)
        {
            AuraRemoveContext notDispelled(target, &warlock, row, AuraHandle(*holder), mode, &dispeller);
            CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(UNSTABLE_AFFLICTION, notDispelled).IsContinue());
            CHECK_EQ(AuraHandle(*holder).ScriptWord(SCRIPT_WORD), 5814);
        }
    }

    delete holder;
    ForgetHeldForHauntUa();
}

TEST(WarlockHauntUa_ACreaturesUnstableAfflictionBacklashIsNineTimesItsPeriodicDamage)
{
    // 34439 and 35183 read "$*9;s1": nine times their periodic effect's value (300 and 508 in the client data, which
    // master's dispel case dealt as 2,700 and 4,572); nothing for 0 or less, held to the largest int32.
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(300), 2700);
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(508), 4572);
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(1), 9);
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(0), 0);
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(-300), 0);
    CHECK_EQ(Warlock::CreatureUnstableAfflictionBacklash(0x7FFFFFFF), 0x7FFFFFFF);

    // Their aura-remove rows cast nothing for a removal that names no dispeller, whatever the mode, nor for a
    // dispeller named at a removal that is no dispel.
    BareCreature caster;
    caster.Be(18829, 600031);
    BareCreature target;
    target.Be(50249, 600032);
    BareCreature dispeller;
    dispeller.Be(50249, 600033);
    for (uint32 spellId : CREATURE_UNSTABLE_AFFLICTIONS)
    {
        SpellRowStorage storage;
        SpellEntry const& row = SpellRow(storage, spellId);
        HolderStorage holderStorage;
        SpellAuraHolder& holder = EmptyHolder(holderStorage);
        for (AuraRemoveMode mode : MODES)
        {
            AuraRemoveContext none(target, &caster, row, AuraHandle(holder), mode);
            CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(spellId, none).IsContinue());
            if (mode != AURA_REMOVE_BY_DISPEL)
            {
                AuraRemoveContext notDispelled(target, &caster, row, AuraHandle(holder), mode, &dispeller);
                CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(spellId, notDispelled).IsContinue());
            }
        }
    }
}

TEST(WarlockRefreshes_ARefreshedUnstableAfflictionReckonsItsBacklashAgainWithTheSpellPowerOfNow)
{
    // A holder of the shape of Unstable Affliction that its caster made at no spell power: 15 s, a tick every 3 s with
    // 2 s to the next, 110 a tick, and in the word of its periodic effect the backlash then (2 x 9 x its value, no spell
    // power). The warlock now has 300 spell power. The refresh lasts the 15 s again after the tick that is due, takes
    // the done-side step at the spell power of now (110 + 300 a tick for a creature, whose coefficient is 1), and the
    // word is the backlash of now: nine times 0.2 of the 300 more, 540. A real Unstable Affliction on a real target
    // does the same through the dummy-effect row of 92931; that cast needs a world, scenario 1329 records it.
    StoreShape();
    SpellEntry const* shape = sSpellStore.LookupEntry(AFFLICTION_SHAPE);
    SpellEntry const* power = sSpellStore.LookupEntry(SPELL_POWER);
    SpellPowerCaster warlock;
    SpellAuraHolder* holder = new SpellAuraHolder(shape, &warlock, &warlock, NULL, NULL);
    int32 basePoints = 110;
    holder->AddAura(CreateAura(shape, EFFECT_INDEX_1, &basePoints, holder, &warlock), EFFECT_INDEX_1);
    Aura* dot = holder->GetAuraByEffectIndex(EFFECT_INDEX_1);
    dot->SetPeriodic(true);
    dot->CarryTickTimer(2000);
    holder->SetAuraDuration(9000);
    AuraHandle handle(*holder);
    int32 const base = warlock.Combat().CalculateSpellDamage(&warlock, shape, EFFECT_INDEX_1);
    int32 const before = Warlock::UnstableAfflictionBacklash(base, 0, 0.2f);
    handle.ScriptWord(EFFECT_INDEX_1) = before;
    CHECK_EQ(Warlock::ReckonUnstableAfflictionBacklash(warlock, warlock, *shape), before);

    warlock.Hold(power);
    Warlock::RefreshUnstableAffliction(warlock, warlock, *holder, *shape);
    CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_1), Warlock::ReckonUnstableAfflictionBacklash(warlock, warlock, *shape));
    CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_1), Warlock::UnstableAfflictionBacklash(base, 300, 0.2f));
    CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_1) - before, 540);
    CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_0), 0);
    CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_2), 0);

    // The refresh itself: the 15 s and the due tick, the amount at the spell power of now.
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(17000));
    CHECK_EQ(holder->GetAuraDuration(), int32(17000));
    CHECK_EQ(dot->GetPeriodicTimer(), int32(2000));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_1), 410);
    CHECK_EQ(dot->GetTickAmountBeforeDone(), int32(110));
    delete holder;
}
