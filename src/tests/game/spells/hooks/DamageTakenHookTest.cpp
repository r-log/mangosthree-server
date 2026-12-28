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

/// Tests of the DamageTaken hook (spells/hooks/DamageTakenHook.h) and of what it adds: the hook's key, the spell ids
/// that hold a row (Spells::DamageTakenSpells), the dispatch of a hit (Spells::DispatchDamageTaken) on a test registry,
/// which runs each row once for each ready holder of its spell that the victim holds, with the hit's damage and
/// absorbed part, each holder held in use through its row, and never for a spell without a row, a holder that is not
/// ready and a holder an earlier row deleted; and AuraHandle::ChangeAmount, which takes an aura's modifier off, writes
/// the amount and puts it on again (a stat aura moves the unit's stat), where a holder that is not applied yet only
/// takes the amount. The units are bare creatures (update fields allocated; no world, map, template or AI); the spells
/// are test-only rows put into the spell stores. Scenario 1944 and the Vengeance scenario of the next PR record the
/// hook in play.

#include "support/TestHarness.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/HookKeys.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/UnitAuras.h"

#include <cmath>
#include <vector>

namespace
{
    // The test-only spells; no client spell holds these ids. The first holds a DamageTaken row in the test registry,
    // the second none, the third an aura of melee attack speed (aura 319) at effect 0.
    uint32 const ROW_SPELL = 9427001;
    uint32 const PLAIN_SPELL = 9427002;
    uint32 const SPEED_SPELL = 9427003;

    // The attack times a test unit holds before any aura, in milliseconds: a two-hand main hand and an off hand.
    float const MAIN_TIME = 3000.0f;
    float const OFF_TIME = 1500.0f;

    // A creature of its own guid that holds two attack times and no aura.
    class BareCreature : public Creature
    {
        public:
            explicit BareCreature(uint32 counter)
            {
                _InitValues();
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, 50249, counter));
                SetUInt32Value(OBJECT_FIELD_ENTRY, 50249);
                SetFloatValue(UNIT_FIELD_BASEATTACKTIME + BASE_ATTACK, MAIN_TIME);
                SetFloatValue(UNIT_FIELD_BASEATTACKTIME + OFF_ATTACK, OFF_TIME);
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in his holder map under `spellId`; the test keeps the holder, and his destructor clears the
            // map.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }

            float Time(WeaponAttackType attack) const
            {
                return GetFloatValue(UNIT_FIELD_BASEATTACKTIME + attack);
            }
    };

    bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 0.01f;
    }

    // Whether the unit holds the two times of the start, as before any aura.
    bool AtStart(BareCreature const& unit)
    {
        return Near(unit.Time(BASE_ATTACK), MAIN_TIME) && Near(unit.Time(OFF_ATTACK), OFF_TIME);
    }

    // Puts `row` into the spell store under `spellId` with no effect.
    void StoreRow(ServerSpell& row, uint32 spellId)
    {
        row.Entry().ID = spellId;
        sSpellStore.SetEntry(spellId, &row.Entry());
    }

    void DropRow(uint32 spellId)
    {
        sSpellStore.SetEntry(spellId, NULL);
    }

    // A holder of `spellId`, from the store, that `target` cast on itself, put in its holder map; its state is ready
    // when `ready`.
    SpellAuraHolder* OwnHolder(uint32 spellId, BareCreature& target, bool ready)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, NULL, NULL, NULL);
        if (ready)
        {
            holder->SetState(SPELLAURAHOLDER_STATE_READY);
        }
        target.HoldAura(spellId, *holder);
        return holder;
    }

    // What the test row saw, for each of its runs.
    struct Seen
    {
        uint32 calls = 0;
        Unit const* victim = NULL;
        Unit const* attacker = NULL;
        uint32 spellId = 0;
        uint32 damage = 0;
        uint32 absorbed = 0;
        bool allHeldInUse = false;              ///< every holder under test was held in use at the last run
        SpellAuraHolder* holders[4] = { NULL, NULL, NULL, NULL };
        SpellAuraHolder* deletesOnRun = NULL;   ///< the holder the first run marks deleted, as a removal does
    };

    Seen s_seen;

    SpellHandler<DamageTakenHook>::Outcome CountingRow(DamageTakenContext& ctx)
    {
        ++s_seen.calls;
        s_seen.victim = &ctx.victim;
        s_seen.attacker = &ctx.attacker;
        s_seen.spellId = ctx.spell.ID;
        s_seen.damage = ctx.damage;
        s_seen.absorbed = ctx.absorbed;
        s_seen.allHeldInUse = true;
        for (SpellAuraHolder* holder : s_seen.holders)
        {
            if (holder && !holder->IsInUse())
            {
                s_seen.allHeldInUse = false;
            }
        }
        if (s_seen.calls == 1 && s_seen.deletesOnRun)
        {
            s_seen.deletesOnRun->SetDeleted();
        }
        return SpellHandler<DamageTakenHook>::Outcome::Continue();
    }

    SpellHandler<AfterHitHook>::Outcome NoAfterHitRow(AfterHitContext&)
    {
        return SpellHandler<AfterHitHook>::Outcome::Continue();
    }
}

TEST(DamageTakenHook_TheKeyIsTheNextAfterAbsorbsAndNoOtherHookHoldsIt)
{
    CHECK_EQ(uint32(SPELL_SCRIPT_HOOK_DAMAGE_TAKEN), uint32(120));
    CHECK_EQ(DamageTakenHook::Key, uint32(SPELL_SCRIPT_HOOK_DAMAGE_TAKEN));
    CHECK_EQ(DamageTakenHook::Key, AbsorbHook::Key + 1);
    CHECK(DamageTakenHook::Key != OnProcHook::Key);
    CHECK(DamageTakenHook::Key != PreHitHook::Key);
}

TEST(DamageTakenHook_TheSpellsThatHoldARowAreTheRegistrysDamageTakenKeysAscending)
{
    SpellHandlerRegistry registry;
    CHECK(Spells::DamageTakenSpells(registry).empty());

    // a row of another hook on a spell lists no id; two DamageTaken rows list theirs in id order
    CHECK(RegisterScript<AfterHitHook>(registry, PLAIN_SPELL, &NoAfterHitRow));
    CHECK(Spells::DamageTakenSpells(registry).empty());
    CHECK(RegisterScript<DamageTakenHook>(registry, ROW_SPELL + 5, &CountingRow));
    CHECK(RegisterScript<DamageTakenHook>(registry, ROW_SPELL, &CountingRow));
    CHECK(!RegisterScript<DamageTakenHook>(registry, ROW_SPELL, &CountingRow));

    std::vector<uint32> const ids = Spells::DamageTakenSpells(registry);
    CHECK_EQ(ids.size(), size_t(2));
    CHECK_EQ(ids[0], ROW_SPELL);
    CHECK_EQ(ids[1], ROW_SPELL + 5);
}

TEST(DamageTakenHook_AHitRunsTheRowOncePerReadyHolderOfItsSpellAndNeverForASpellWithNoRow)
{
    ServerSpell rowSpell;
    ServerSpell plainSpell;
    StoreRow(rowSpell, ROW_SPELL);
    StoreRow(plainSpell, PLAIN_SPELL);
    {
        BareCreature victim(1);
        BareCreature attacker(2);
        SpellHandlerRegistry registry;
        RegisterScript<DamageTakenHook>(registry, ROW_SPELL, &CountingRow);
        std::vector<uint32> const ids = Spells::DamageTakenSpells(registry);

        // two ready holders of the spell with a row, one that is not ready yet, and one of a spell with no row
        SpellAuraHolder* first = OwnHolder(ROW_SPELL, victim, true);
        SpellAuraHolder* second = OwnHolder(ROW_SPELL, victim, true);
        SpellAuraHolder* unready = OwnHolder(ROW_SPELL, victim, false);
        SpellAuraHolder* plain = OwnHolder(PLAIN_SPELL, victim, true);
        s_seen = Seen();
        s_seen.holders[0] = first;
        s_seen.holders[1] = second;

        Spells::DispatchDamageTaken(registry, ids, victim, attacker, 700, 300);

        // once for each ready holder of the spell with a row, with the hit's two parts and the two units
        CHECK_EQ(s_seen.calls, uint32(2));
        CHECK(s_seen.victim == &victim);
        CHECK(s_seen.attacker == &attacker);
        CHECK_EQ(s_seen.spellId, ROW_SPELL);
        CHECK_EQ(s_seen.damage, uint32(700));
        CHECK_EQ(s_seen.absorbed, uint32(300));

        // both ready holders were held in use through each row, and let go after the dispatch
        CHECK(s_seen.allHeldInUse);
        for (SpellAuraHolder* holder : { first, second, unready, plain })
        {
            CHECK(!holder->IsInUse());
        }

        // a hit with no ids to look for, and one on a unit that holds none of them, run nothing
        s_seen.calls = 0;
        Spells::DispatchDamageTaken(registry, std::vector<uint32>(), victim, attacker, 5, 0);
        CHECK_EQ(s_seen.calls, uint32(0));
        BareCreature bystander(3);
        Spells::DispatchDamageTaken(registry, ids, bystander, attacker, 5, 0);
        CHECK_EQ(s_seen.calls, uint32(0));

        for (SpellAuraHolder* holder : { first, second, unready, plain })
        {
            delete holder;
        }
    }
    DropRow(ROW_SPELL);
    DropRow(PLAIN_SPELL);
}

TEST(DamageTakenHook_ARowThatDeletesTheNextHolderLeavesItsRowUnrunAndEveryHolderReleased)
{
    ServerSpell rowSpell;
    StoreRow(rowSpell, ROW_SPELL);
    {
        BareCreature victim(1);
        BareCreature attacker(2);
        SpellHandlerRegistry registry;
        RegisterScript<DamageTakenHook>(registry, ROW_SPELL, &CountingRow);
        std::vector<uint32> const ids = Spells::DamageTakenSpells(registry);

        SpellAuraHolder* first = OwnHolder(ROW_SPELL, victim, true);
        SpellAuraHolder* second = OwnHolder(ROW_SPELL, victim, true);
        s_seen = Seen();
        s_seen.holders[0] = first;
        s_seen.holders[1] = second;
        s_seen.deletesOnRun = second;

        Spells::DispatchDamageTaken(registry, ids, victim, attacker, 10, 0);

        // the first row ran and marked the second holder deleted (as a removal that finds it in use does): its row is
        // skipped, and both holders were let go
        CHECK_EQ(s_seen.calls, uint32(1));
        CHECK(second->IsDeleted());
        CHECK(!first->IsInUse());
        CHECK(!second->IsInUse());

        // a holder already deleted when the next hit comes is never collected
        s_seen.calls = 0;
        s_seen.deletesOnRun = NULL;
        Spells::DispatchDamageTaken(registry, ids, victim, attacker, 10, 0);
        CHECK_EQ(s_seen.calls, uint32(1));

        delete first;
        delete second;
    }
    DropRow(ROW_SPELL);
}

TEST(DamageTakenHook_TheGamesDispatchRunsNothingForAUnitThatHoldsNoSpellWithARow)
{
    // the game's table holds a row only for spells the class scripts name: a unit that holds none of them runs no row,
    // whatever the hit's parts
    BareCreature victim(1);
    BareCreature attacker(2);
    s_seen = Seen();
    Spells::DispatchDamageTaken(victim, attacker, 100, 0);
    Spells::DispatchDamageTaken(victim, victim, 0, 50);
    CHECK_EQ(s_seen.calls, uint32(0));
    CHECK(SpellHandlerRegistry::Game().Find<DamageTakenHook>(ROW_SPELL) == NULL);
}

namespace
{
    // The spell of SPEED_SPELL: one aura of melee attack speed at effect 0 on a friend.
    SpellEntry const* SpeedSpell()
    {
        static ServerSpell row;
        if (row.Entry().ID != SPEED_SPELL)
        {
            row.Entry().ID = SPEED_SPELL;
            row.effect.SpellID = SPEED_SPELL;
            row.effect.EffectIndex = EFFECT_INDEX_0;
            row.effect.Effect = SPELL_EFFECT_APPLY_AURA;
            row.effect.EffectAura = SPELL_AURA_MOD_MELEE_ATTACK_SPEED;
            row.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            sSpellStore.SetEntry(SPEED_SPELL, &row.Entry());
            AddSpellEffectEntry(&row.effect);
        }
        return &row.Entry();
    }

    // A holder of the speed spell on `unit` with one aura of `amount` at effect 0, made as the game makes one, not yet
    // applied and in the created state.
    SpellAuraHolder* SpeedHolder(BareCreature& unit, int32 amount)
    {
        SpellEntry const* spell = SpeedSpell();
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &unit, NULL, NULL, NULL);
        int32 basePoints = amount;
        holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &basePoints, holder, &unit), EFFECT_INDEX_0);
        return holder;
    }
}

TEST(DamageTakenHook_ChangeAmountTakesTheModifierOffWritesTheAmountAndPutsItOnAgain)
{
    BareCreature unit(1);
    REQUIRE(AtStart(unit));
    SpellAuraHolder* holder = SpeedHolder(unit, 10);
    Aura* aura = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);
    REQUIRE(aura != NULL);
    AuraHandle handle(*holder);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(10));

    // a holder that is not applied yet only takes the amount: nothing moves
    handle.ChangeAmount(EFFECT_INDEX_0, 15);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(15));
    CHECK(AtStart(unit));
    handle.ChangeAmount(EFFECT_INDEX_0, 10);

    // an applied holder: +10 shortens the swing times to 1 / 1.10
    holder->SetState(SPELLAURAHOLDER_STATE_READY);
    aura->ApplyModifier(true, true);
    CHECK(Near(unit.Time(BASE_ATTACK), MAIN_TIME * 100.0f / 110.0f));
    CHECK(Near(unit.Time(OFF_ATTACK), OFF_TIME * 100.0f / 110.0f));

    // the amount changes in place: the aura is off and on again with 20, so the times are 1 / 1.20 and not those of
    // both amounts together
    uint32 const stacks = handle.Stacks();
    int32 const duration = handle.Duration();
    handle.ChangeAmount(EFFECT_INDEX_0, 20);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(20));
    CHECK(Near(unit.Time(BASE_ATTACK), MAIN_TIME * 100.0f / 120.0f));
    CHECK(Near(unit.Time(OFF_ATTACK), OFF_TIME * 100.0f / 120.0f));

    // the same amount again moves nothing; an effect the holder has no aura at takes nothing
    handle.ChangeAmount(EFFECT_INDEX_0, 20);
    CHECK(Near(unit.Time(BASE_ATTACK), MAIN_TIME * 100.0f / 120.0f));
    handle.ChangeAmount(EFFECT_INDEX_1, 30);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_1), int32(0));
    CHECK(!handle.HasEffect(EFFECT_INDEX_1));

    // the holder's stacks and duration are as they were
    CHECK_EQ(handle.Stacks(), stacks);
    CHECK_EQ(handle.Duration(), duration);

    // the aura taken off with its new amount gives the times back whole: it was un-applied with the old amount first
    aura->ApplyModifier(false, true);
    CHECK(AtStart(unit));

    delete holder;
}

TEST(DamageTakenHook_AHitStillPendingCountsAgainstTheHealthAProcsDamageSees)
{
    BareCreature victim(1);
    BareCreature other(2);
    victim.SetUInt32Value(UNIT_FIELD_HEALTH, 310);
    other.SetUInt32Value(UNIT_FIELD_HEALTH, 310);
    CHECK_EQ(Spells::PendingHit::On(victim), uint32(0));
    {
        Spells::PendingHit strike(victim, 9);
        Spells::PendingHit onAnother(other, 100);
        CHECK_EQ(Spells::PendingHit::On(victim), uint32(9));
    }
    CHECK_EQ(Spells::PendingHit::On(victim), uint32(0));
}
