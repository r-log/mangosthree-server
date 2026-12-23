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

/// Tests of priest/discipline/ReflectiveShield.cpp: the one row the file registers at the absorb hook, on the nine
/// shields the talent reflects from, in the game's table and the golden too; and its body, which answers Continue() in
/// every branch (the shield is spent as any) and records the reflect (33619) only for a blow that may be reflected, no
/// reflect recorded yet, an attacker other than the priest, the priest's own shield on himself and a held rank of the
/// talent: the rank's percent of the smaller of the blow's remaining damage and the shield's absorb. The scripts run
/// on bare Creatures (update fields allocated; no world, map, template or AI) with guids of their own; the talent's two
/// ranks and the shield are rows of the test's own, put into the spell store by the test that reads them and taken out
/// again, and their holders are made through their constructor. Scenario 1213 records the reflect in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/discipline/ReflectiveShield.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"
#include "support/SpellHandlerGolden.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

using namespace PriestTests;

namespace
{
    uint32 const SHIELDS[] = { 17, 27607, 27779, 44175, 44291, 46193, 71548, 71780, 71781 };
    uint32 const REFLECTIVE_SHIELD_1 = 33201;
    uint32 const REFLECTIVE_SHIELD_2 = 33202;
    uint32 const REFLECTIVE_SHIELD_DAMAGE = 33619;
    uint32 const TEST_SHIELD = 94990;                   // the shield holders' row

    StoredSpell s_shield;
    StoredSpell s_rankOne;
    StoredSpell s_rankTwo;

    // The shield (a row of the test's own, so that no effect rows of a real shield stay in the global map) and the
    // talent's ranks as the client's data holds them: effect 0 of 22 and 45.
    void StoreRows()
    {
        s_shield.Store(TEST_SHIELD, 0, 0, 0);
        s_rankOne.Store(REFLECTIVE_SHIELD_1, 22, 0, 0);
        s_rankTwo.Store(REFLECTIVE_SHIELD_2, 45, 0, 0);
    }

    void ForgetRows()
    {
        s_shield.Forget(TEST_SHIELD);
        s_rankOne.Forget(REFLECTIVE_SHIELD_1);
        s_rankTwo.Forget(REFLECTIVE_SHIELD_2);
    }

    // A creature with a guid of its own.
    class GuidedCreature : public BareCreature
    {
        public:
            explicit GuidedCreature(uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_PLAYER, counter));
            }

            // The holders of the unit's map leave it, so that the test deletes them itself.
            void ForgetHolders()
            {
                Auras().GetSpellAuraHolderMap().clear();
            }
    };

    // A holder of the talent's rank `rank` (its effect 0 as `points`), held by `priest`.
    SpellAuraHolder* HoldRank(GuidedCreature& priest, StoredSpell& stored, uint32 rank, int32 points)
    {
        SpellEntry const* entry = &stored.row.Entry();
        SpellAuraHolder* holder = new SpellAuraHolder(entry, &priest, NULL, NULL, NULL);
        int32 basePoints = points;
        holder->AddAura(CreateAura(entry, EFFECT_INDEX_0, &basePoints, holder, &priest), EFFECT_INDEX_0);
        priest.HoldAura(rank, *holder);
        return holder;
    }

    // A blow of `remaining` damage at a shield of `absorb`, and what the row left in the engine's outputs.
    struct Blow
    {
        int32 remaining;
        int32 absorb;
        bool canReflect;
        uint32 reflectSpell;
        int32 reflectDamage;
        Aura* reflectAura;
        bool continued;

        Blow(int32 remainingDamage, int32 absorbAmount, bool reflectAllowed)
            : remaining(remainingDamage), absorb(absorbAmount), canReflect(reflectAllowed), reflectSpell(0),
              reflectDamage(0), reflectAura(NULL), continued(false) {}

        void Run(SpellHandlerRegistry const& registry, Unit& target, Unit& attacker, SpellAuraHolder& shield)
        {
            AbsorbContext ctx(target, attacker, *shield.GetSpellProto(), EFFECT_INDEX_0, AuraHandle(shield), remaining,
                              absorb, canReflect, reflectSpell, reflectDamage, reflectAura);
            continued = registry.Dispatch<AbsorbHook>(17, ctx).IsContinue();
        }
    };
}

TEST(PriestReflectiveShield_TheFileHoldsOneBodyOnTheNineShieldsInTheGame)
{
    // Nine rows at the absorb hook, one body; no default; the game and the golden hold the same nine, and the talent's
    // ranks and its spell are no key.
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterReflectiveShield(registry), uint32(9));
    CHECK_EQ(registry.Count(), std::size_t(9));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AbsorbHook::Key), std::size_t(9));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    SpellHandler<AbsorbHook>::Function const body = registry.Find<AbsorbHook>(SHIELDS[0]);
    CHECK(body != NULL);
    for (uint32 shield : SHIELDS)
    {
        CHECK(registry.Find<AbsorbHook>(shield) == body);
        CHECK(game.Find<AbsorbHook>(shield) == body);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AbsorbHook::Key), shield)));
    }
    for (uint32 spellId : { REFLECTIVE_SHIELD_1, REFLECTIVE_SHIELD_2, REFLECTIVE_SHIELD_DAMAGE })
    {
        CHECK(registry.Find<AbsorbHook>(spellId) == NULL);
        CHECK(game.Find<AbsorbHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AbsorbHook::Key), spellId)));
    }
}

TEST(PriestReflectiveShield_AHeldRankReflectsItsPercentOfWhatTheShieldTakesOfTheBlow)
{
    SpellHandlerRegistry registry;
    Priest::RegisterReflectiveShield(registry);
    StoreRows();
    {
        GuidedCreature priest(1);
        GuidedCreature attacker(2);
        SpellAuraHolder* shield = new SpellAuraHolder(&s_shield.row.Entry(), &priest, NULL, NULL, NULL);
        SpellAuraHolder* talent = HoldRank(priest, s_rankTwo, REFLECTIVE_SHIELD_2, 45);
        CHECK_EQ(AuraHandle(*talent).Amount(EFFECT_INDEX_0), int32(45));

        // The blow is larger than the shield: 45 percent of the 400 it absorbs.
        Blow large(1000, 400, true);
        large.Run(registry, priest, attacker, *shield);
        CHECK(large.continued);
        CHECK_EQ(large.reflectSpell, REFLECTIVE_SHIELD_DAMAGE);
        CHECK_EQ(large.reflectDamage, int32(180));
        CHECK(large.reflectAura == NULL);               // the context was built with no aura
        CHECK_EQ(large.remaining, int32(1000));
        CHECK_EQ(large.absorb, int32(400));

        // The shield is larger than the blow: 45 percent of the 300 left of it.
        Blow small(300, 400, true);
        small.Run(registry, priest, attacker, *shield);
        CHECK(small.continued);
        CHECK_EQ(small.reflectSpell, REFLECTIVE_SHIELD_DAMAGE);
        CHECK_EQ(small.reflectDamage, int32(135));

        // The two are equal: the absorb.
        Blow equal(400, 400, true);
        equal.Run(registry, priest, attacker, *shield);
        CHECK_EQ(equal.reflectDamage, int32(180));

        // Rank 1 held with rank 2: the second is the held one.
        SpellAuraHolder* first = HoldRank(priest, s_rankOne, REFLECTIVE_SHIELD_1, 22);
        Blow both(1000, 400, true);
        both.Run(registry, priest, attacker, *shield);
        CHECK_EQ(both.reflectDamage, int32(180));
        priest.ForgetHolders();
        delete talent;

        // Rank 1 alone: 22 percent.
        priest.HoldAura(REFLECTIVE_SHIELD_1, *first);
        Blow one(1000, 400, true);
        one.Run(registry, priest, attacker, *shield);
        CHECK(one.continued);
        CHECK_EQ(one.reflectSpell, REFLECTIVE_SHIELD_DAMAGE);
        CHECK_EQ(one.reflectDamage, int32(88));
        priest.ForgetHolders();
        delete first;
        delete shield;
    }
    ForgetRows();
}

TEST(PriestReflectiveShield_NoReflectIsRecordedWhenAnyGuardFails)
{
    SpellHandlerRegistry registry;
    Priest::RegisterReflectiveShield(registry);
    StoreRows();
    {
        GuidedCreature priest(1);
        GuidedCreature attacker(2);
        GuidedCreature other(3);
        SpellAuraHolder* own = new SpellAuraHolder(&s_shield.row.Entry(), &priest, NULL, NULL, NULL);
        SpellAuraHolder* onOtherByHim = new SpellAuraHolder(&s_shield.row.Entry(), &other, &priest, NULL, NULL);
        SpellAuraHolder* onHimByOther = new SpellAuraHolder(&s_shield.row.Entry(), &priest, &other, NULL, NULL);
        CHECK(own->GetCasterGuid() == priest.GetObjectGuid());
        CHECK(onHimByOther->GetCasterGuid() != priest.GetObjectGuid());

        // Without the talent: nothing, though the shield is his own.
        Blow bare(1000, 400, true);
        bare.Run(registry, priest, attacker, *own);
        CHECK(bare.continued);
        CHECK_EQ(bare.reflectSpell, uint32(0));
        CHECK_EQ(bare.reflectDamage, int32(0));

        SpellAuraHolder* talent = HoldRank(priest, s_rankTwo, REFLECTIVE_SHIELD_2, 45);

        // A blow that may not be reflected.
        Blow none(1000, 400, false);
        none.Run(registry, priest, attacker, *own);
        CHECK(none.continued);
        CHECK_EQ(none.reflectSpell, uint32(0));
        CHECK_EQ(none.reflectDamage, int32(0));

        // A reflect already recorded is kept (an earlier shield's reflect, as Lady Malande's records it, is simulated).
        Blow taken(1000, 400, true);
        taken.reflectSpell = REFLECTIVE_SHIELD_DAMAGE;
        taken.reflectDamage = 11;
        taken.Run(registry, priest, attacker, *own);
        CHECK(taken.continued);
        CHECK_EQ(taken.reflectSpell, REFLECTIVE_SHIELD_DAMAGE);
        CHECK_EQ(taken.reflectDamage, int32(11));

        // The priest's own blow on himself.
        Blow self(1000, 400, true);
        self.Run(registry, priest, priest, *own);
        CHECK(self.continued);
        CHECK_EQ(self.reflectSpell, uint32(0));

        // A shield another cast on him (its caster guid is the other's), and his shield on another.
        Blow cast(1000, 400, true);
        cast.Run(registry, priest, attacker, *onHimByOther);
        CHECK(cast.continued);
        CHECK_EQ(cast.reflectSpell, uint32(0));
        Blow away(1000, 400, true);
        away.Run(registry, other, attacker, *onOtherByHim);
        CHECK(away.continued);
        CHECK_EQ(away.reflectSpell, uint32(0));

        // The same blow with every guard met reflects.
        Blow reflected(1000, 400, true);
        reflected.Run(registry, priest, attacker, *own);
        CHECK_EQ(reflected.reflectSpell, REFLECTIVE_SHIELD_DAMAGE);
        CHECK_EQ(reflected.reflectDamage, int32(180));

        priest.ForgetHolders();
        delete talent;
        delete own;
        delete onOtherByHim;
        delete onHimByOther;
    }
    ForgetRows();
}

TEST(PriestReflectiveShield_ABodyBuiltWithTheShieldsAuraLocksItAndItsHolderUntilTheEngineUnlocksThem)
{
    // The engine's path: the context is built with the shield's aura, so the reflect's trigger is that aura, it and its
    // holder are locked in use, and a reflect is taken when the aura output is set, whatever the spell output reads.
    SpellHandlerRegistry registry;
    Priest::RegisterReflectiveShield(registry);
    StoreRows();
    {
        GuidedCreature priest(1);
        GuidedCreature attacker(2);
        SpellAuraHolder* own = HoldRank(priest, s_shield, TEST_SHIELD, 0);
        Aura* shieldAura = own->GetAuraByEffectIndex(EFFECT_INDEX_0);
        CHECK(shieldAura != NULL);
        SpellAuraHolder* talent = HoldRank(priest, s_rankTwo, REFLECTIVE_SHIELD_2, 45);

        int32 remaining = 1000;
        int32 absorb = 400;
        uint32 reflectSpell = 0;
        int32 reflectDamage = 0;
        Aura* reflectAura = NULL;
        {
            AbsorbContext ctx(priest, attacker, *own->GetSpellProto(), EFFECT_INDEX_0, AuraHandle(*own), remaining,
                              absorb, true, reflectSpell, reflectDamage, reflectAura, shieldAura);
            CHECK(!ctx.ReflectTaken());
            CHECK(registry.Dispatch<AbsorbHook>(17, ctx).IsContinue());
            CHECK_EQ(reflectSpell, REFLECTIVE_SHIELD_DAMAGE);
            CHECK_EQ(reflectDamage, int32(180));
            CHECK(reflectAura == shieldAura);
            CHECK(shieldAura->IsInUse());
            CHECK(own->IsInUse());
            CHECK(ctx.ReflectTaken());
        }

        // A second context on the same outputs, the spell output reset: taken by the aura output alone.
        reflectSpell = 0;
        {
            AbsorbContext again(priest, attacker, *own->GetSpellProto(), EFFECT_INDEX_0, AuraHandle(*own), remaining,
                                absorb, true, reflectSpell, reflectDamage, reflectAura, shieldAura);
            CHECK(again.ReflectTaken());
            CHECK(registry.Dispatch<AbsorbHook>(17, again).IsContinue());
            CHECK_EQ(reflectSpell, uint32(0));
        }

        // What the engine does after its cast: the holder and the aura unlock.
        own->SetInUse(false);
        shieldAura->SetInUse(false);
        CHECK(!own->IsInUse());
        CHECK(!shieldAura->IsInUse());

        priest.ForgetHolders();
        delete talent;
        delete own;
    }
    ForgetRows();
}
