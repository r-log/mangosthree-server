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

/// Tests of spells/classes/shaman/totems/SearingTotem.cpp and of the two engine rules it stands on: the pick it
/// registers in TotemAI for Searing Totem's entry (and no handler row), which auras of the owner make a unit the
/// preferred victim, the choice among candidates (no victim while the owner is out of combat; a holder of the owner's
/// Flame Shock or Stormstrike over a nearer unit and over the victim the totem has; else that victim; else the
/// nearest), and the search range of a totem's spell with and without the range modifiers of its owner
/// (TotemAI::SearchRange, which TotemAI::UpdateAI reads through Unit::GetSpellMods). The choice runs on bare creatures
/// (update fields allocated; no world, map, template or AI) that hold a holder of the tests' own spell filed under the
/// spell it stands for; the grid search around the totem and the cast itself need a world: scenarios 1625 and 1626 record
/// the preference, the combat rule and the range in play.

#include "support/TestHarness.h"
#include "Auth/BigNumber.h"
#include "ai/TotemAI.h"
#include "spells/classes/shaman/totems/SearingTotem.h"
#include "spells/SpellModMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "data/stores/ServerSpellStore.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/creature/Totem.h"
#include "session/WorldSession.h"
#include "entities/unit/UnitAuras.h"

#include <cmath>
#include <cstddef>
#include <vector>

using namespace ShamanTests;

namespace
{
    uint32 const SEARING_TOTEM_ENTRY = 2523;
    uint32 const FLAME_SHOCK = 8050;
    uint32 const STORMSTRIKE = 17364;

    // The spell ids and class options ids of the tests' own; no client spell and no other test in this binary holds them.
    uint32 const kMarkSpell = 94291;                // the aura of the holders the units hold
    uint32 const kSearingLike = 94292;              // a spell of Searing Bolt's class bit
    uint32 const kOtherLike = 94293;                // a spell of another class bit
    uint32 const kOptionsSearing = 94294;
    uint32 const kOptionsOther = 94295;

    /// A creature that files a holder it is handed under the spell id it is handed.
    class HolderUnit : public BareCreature
    {
        public:
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    /// The test's mark spell: one effect, a dummy aura, put in the spell store once for the run under its own id.
    SpellEntry const* StoreMark()
    {
        static ServerSpell spell;
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            spell.Entry().ID = kMarkSpell;
            spell.effect.SpellID = kMarkSpell;
            spell.effect.EffectIndex = EFFECT_INDEX_0;
            spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
            spell.effect.EffectAura = SPELL_AURA_DUMMY;
            spell.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            sSpellStore.SetEntry(kMarkSpell, &spell.Entry());
            AddSpellEffectEntry(&spell.effect);
        }
        return &spell.Entry();
    }

    /// A holder of the mark spell on `unit`, filed under `filedUnder` (the id of the spell it stands for), its caster
    /// the guid `caster`. It is deleted when the object goes, before the unit.
    class MarkHolder
    {
        public:
            MarkHolder(HolderUnit& unit, uint32 filedUnder, ObjectGuid caster)
            {
                SpellEntry const* spell = StoreMark();
                m_holder = new SpellAuraHolder(spell, &unit, NULL, NULL, NULL);
                m_holder->SetCasterGuid(caster);
                int32 basePoints = 1;
                m_holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &basePoints, m_holder, &unit), EFFECT_INDEX_0);
                unit.HoldAura(filedUnder, *m_holder);
            }

            ~MarkHolder()
            {
                delete m_holder;
            }

        private:
            SpellAuraHolder* m_holder;
    };

    /// A unit of a counter of its own, with no holder.
    void Stand(HolderUnit& unit, uint32 counter)
    {
        unit.Be(50249, counter);
    }

    ObjectGuid const kOwner(HIGHGUID_PLAYER, uint32(94301));
    ObjectGuid const kOtherShaman(HIGHGUID_PLAYER, uint32(94302));

    /// A shaman of the guid `guidLow`: once it arrives it is flagged in world and registered, until it leaves.
    class OwnerPlayer : public Player
    {
        public:
            OwnerPlayer(WorldSession& session, uint32 guidLow) : Player(&session), m_arrived(false)
            {
                Object::_Create(guidLow, 0, HIGHGUID_PLAYER);
                SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_SHAMAN);
            }

            ~OwnerPlayer()
            {
                Leave();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            void Arrive()
            {
                Object::AddToWorld();
                sPlayerRegistry.Add(this);
                m_arrived = true;
            }

            void Leave()
            {
                if (m_arrived)
                {
                    sPlayerRegistry.Remove(this);
                    Object::RemoveFromWorld();
                    m_arrived = false;
                }
            }

        private:
            bool m_arrived;
    };

    /// A totem with its update fields allocated; never in a world.
    class RangeTotem : public Totem
    {
        public:
            RangeTotem()
            {
                _InitValues();
            }

            ~RangeTotem()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    SpellClassOptionsEntry s_optionsSearing;
    SpellClassOptionsEntry s_optionsOther;
    ServerSpell s_searingLike;
    ServerSpell s_otherLike;

    /// Puts the two class spells into the spell store, their class options into theirs: Searing Bolt's class bit
    /// (0x40000000) and another (0x2000), both of the shaman family.
    void StoreClassSpells()
    {
        s_optionsSearing.SpellClassSet = SPELLFAMILY_SHAMAN;
        s_optionsSearing.SpellClassMask = ClassFamilyMask(UI64LIT(0x40000000));
        s_optionsOther.SpellClassSet = SPELLFAMILY_SHAMAN;
        s_optionsOther.SpellClassMask = ClassFamilyMask(UI64LIT(0x2000));
        sSpellClassOptionsStore.SetEntry(kOptionsSearing, &s_optionsSearing);
        sSpellClassOptionsStore.SetEntry(kOptionsOther, &s_optionsOther);
        s_searingLike.Entry().ID = kSearingLike;
        s_searingLike.Entry().ClassOptionsID = kOptionsSearing;
        s_otherLike.Entry().ID = kOtherLike;
        s_otherLike.Entry().ClassOptionsID = kOptionsOther;
        sSpellStore.SetEntry(kSearingLike, &s_searingLike.Entry());
        sSpellStore.SetEntry(kOtherLike, &s_otherLike.Entry());
    }

    void ForgetClassSpells()
    {
        sSpellStore.SetEntry(kSearingLike, NULL);
        sSpellStore.SetEntry(kOtherLike, NULL);
    }

    /// A range modifier as an aura holds it: its amount and its class mask, which the list entry points at.
    struct RangeMod
    {
        float amount;
        ClassFamilyMask mask;
    };

    /// The list entry of a flat range modifier `mod` of the aura named by `identity` (never dereferenced).
    SpellModEntry Flat(RangeMod const& mod, uintptr_t identity)
    {
        SpellModEntry entry = { reinterpret_cast<Aura const*>(identity), true, &mod.amount, int32(SPELLMOD_RANGE),
                                uint32(SPELLFAMILY_SHAMAN), &mod.mask, false, 0, 0 };
        return entry;
    }

    void Ignore(SpellModChangedFact const& /*fact*/)
    {
    }

    bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 0.001f;
    }
}

TEST(ShamanSearingTotem_TheFileHoldsNoRowAndRegistersThePickOfSearingTotemsEntryInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterSearingTotem(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));

    TotemAI::VictimPick const pick = TotemAI::GetVictimPick(SEARING_TOTEM_ENTRY);
    CHECK(pick != NULL);

    // Registering again changes nothing; no other entry has a pick (Magma Totem, Healing Stream Totem, Flametongue
    // Totem, none).
    CHECK_EQ(Shaman::RegisterSearingTotem(registry), uint32(0));
    CHECK(TotemAI::GetVictimPick(SEARING_TOTEM_ENTRY) == pick);
    for (uint32 entry : { 5929u, 3527u, 5950u, 0u })
    {
        CHECK(TotemAI::GetVictimPick(entry) == NULL);
    }

    // The game's table is built once, its class scripts registered: the pick is the same there.
    SpellHandlerRegistry::Game();
    CHECK(TotemAI::GetVictimPick(SEARING_TOTEM_ENTRY) == pick);

    // A NULL pick takes it back; the file puts it again.
    TotemAI::SetVictimPick(SEARING_TOTEM_ENTRY, NULL);
    CHECK(TotemAI::GetVictimPick(SEARING_TOTEM_ENTRY) == NULL);
    CHECK_EQ(Shaman::RegisterSearingTotem(registry), uint32(0));
    CHECK(TotemAI::GetVictimPick(SEARING_TOTEM_ENTRY) == pick);
}

TEST(ShamanSearingTotem_FlameShockAndStormstrikeOfTheOwnerMakeAUnitPreferredAndNoOtherAuraDoes)
{
    HolderUnit clean;
    HolderUnit shocked;
    HolderUnit struck;
    HolderUnit shockedByAnother;
    HolderUnit marked;
    Stand(clean, 94401);
    Stand(shocked, 94402);
    Stand(struck, 94403);
    Stand(shockedByAnother, 94404);
    Stand(marked, 94405);
    MarkHolder shock(shocked, FLAME_SHOCK, kOwner);
    MarkHolder strike(struck, STORMSTRIKE, kOwner);
    MarkHolder otherShock(shockedByAnother, FLAME_SHOCK, kOtherShaman);
    MarkHolder otherSpell(marked, 8056, kOwner);            // Frost Shock, an aura of the owner's that is neither

    CHECK(!Shaman::SearingPrefers(clean, kOwner));
    CHECK(Shaman::SearingPrefers(shocked, kOwner));
    CHECK(Shaman::SearingPrefers(struck, kOwner));
    // Another shaman's Flame Shock does not count for this owner, and counts for its own.
    CHECK(!Shaman::SearingPrefers(shockedByAnother, kOwner));
    CHECK(Shaman::SearingPrefers(shockedByAnother, kOtherShaman));
    CHECK(!Shaman::SearingPrefers(marked, kOwner));
    // The owner's Flame Shock on a unit is not another shaman's preference.
    CHECK(!Shaman::SearingPrefers(shocked, kOtherShaman));
}

TEST(ShamanSearingTotem_TheVictimIsNoneOutOfCombatAHolderOverANearerUnitAndTheVictimItHasElseTheNearest)
{
    HolderUnit closest;
    HolderUnit middle;
    HolderUnit farthest;
    HolderUnit shockedFarthest;
    Stand(closest, 94411);
    Stand(middle, 94412);
    Stand(farthest, 94413);
    Stand(shockedFarthest, 94414);
    MarkHolder shock(shockedFarthest, FLAME_SHOCK, kOwner);
    std::vector<Unit*> const clean = { &closest, &middle, &farthest };
    std::vector<Unit*> const withHolder = { &closest, &middle, &shockedFarthest };

    // Out of combat: none, whatever stands there, holds an aura or is the victim already.
    CHECK(Shaman::ChooseSearingVictim(false, withHolder, kOwner, &closest) == NULL);
    CHECK(Shaman::ChooseSearingVictim(false, clean, kOwner, NULL) == NULL);
    CHECK(Shaman::ChooseSearingVictim(false, std::vector<Unit*>(), kOwner, NULL) == NULL);

    // In combat, nothing marked: the nearest candidate, the first of the list; none for an empty list.
    CHECK(Shaman::ChooseSearingVictim(true, clean, kOwner, NULL) == &closest);
    CHECK(Shaman::ChooseSearingVictim(true, std::vector<Unit*>(), kOwner, NULL) == NULL);

    // The victim the totem has is kept while nothing is marked, a nearer unit appearing does not move it.
    CHECK(Shaman::ChooseSearingVictim(true, clean, kOwner, &farthest) == &farthest);
    CHECK(Shaman::ChooseSearingVictim(true, clean, kOwner, &middle) == &middle);

    // A holder of the owner's Flame Shock is chosen over a nearer clean unit, and over the victim the totem has.
    CHECK(Shaman::ChooseSearingVictim(true, withHolder, kOwner, NULL) == &shockedFarthest);
    CHECK(Shaman::ChooseSearingVictim(true, withHolder, kOwner, &closest) == &shockedFarthest);

    // The owner's target comes before the victim the totem has and the nearest, and after a holder; none out of combat.
    CHECK(Shaman::ChooseSearingVictim(true, clean, kOwner, NULL, &middle) == &middle);
    CHECK(Shaman::ChooseSearingVictim(true, clean, kOwner, &closest, &farthest) == &farthest);
    CHECK(Shaman::ChooseSearingVictim(true, withHolder, kOwner, NULL, &middle) == &shockedFarthest);
    CHECK(Shaman::ChooseSearingVictim(false, clean, kOwner, NULL, &middle) == NULL);

    // The holder is the owner's: for the totem of another shaman nothing is marked, the nearest again.
    CHECK(Shaman::ChooseSearingVictim(true, withHolder, kOtherShaman, NULL) == &closest);
    CHECK(Shaman::ChooseSearingVictim(true, withHolder, ObjectGuid(HIGHGUID_PLAYER, uint32(94303)), NULL) == &closest);
}

TEST(ShamanSearingTotem_OfTwoHoldersTheNearerIsChosenWhicheverAuraItHolds)
{
    HolderUnit closest;
    HolderUnit shocked;
    HolderUnit struck;
    Stand(closest, 94421);
    Stand(shocked, 94422);
    Stand(struck, 94423);
    MarkHolder shock(shocked, FLAME_SHOCK, kOwner);
    MarkHolder strike(struck, STORMSTRIKE, kOwner);

    // No order between the two auras: the one nearer the totem is the victim.
    CHECK(Shaman::ChooseSearingVictim(true, std::vector<Unit*>{ &closest, &struck, &shocked }, kOwner, NULL) == &struck);
    CHECK(Shaman::ChooseSearingVictim(true, std::vector<Unit*>{ &closest, &shocked, &struck }, kOwner, NULL) == &shocked);
    // A unit holding both is one holder.
    MarkHolder both(struck, FLAME_SHOCK, kOwner);
    CHECK(Shaman::ChooseSearingVictim(true, std::vector<Unit*>{ &closest, &struck, &shocked }, kOwner, NULL) == &struck);
}

TEST(ShamanSearingTotem_ATotemsSearchRangeTakesTheRangeModifiersOfItsSpell)
{
    StoreClassSpells();
    {
        SpellModMgr mods;
        // Elemental Reach's last rank (29000) gives +15 yards to the spells its class mask names (effect 2), Totemic
        // Reach's last rank (86936) +6 to Searing Bolt's class bit (effect 1).
        RangeMod elementalReach = { 15.0f, ClassFamilyMask(UI64LIT(0xd0100000)) };
        RangeMod totemicReach = { 6.0f, ClassFamilyMask(UI64LIT(0x40000000)) };

        // No modifiers: the range is the spell's own, and a manager with none listed leaves it alone.
        CHECK(Near(TotemAI::SearchRange(20.0f, NULL, kSearingLike), 20.0f));
        CHECK(Near(TotemAI::SearchRange(20.0f, &mods, kSearingLike), 20.0f));

        mods.Change(Flat(elementalReach, 1), true, &Ignore);
        CHECK(Near(TotemAI::SearchRange(20.0f, &mods, kSearingLike), 35.0f));
        // A spell the mask does not name, and one the store does not hold, keep their range.
        CHECK(Near(TotemAI::SearchRange(20.0f, &mods, kOtherLike), 20.0f));
        CHECK(Near(TotemAI::SearchRange(20.0f, &mods, 94299), 20.0f));

        mods.Change(Flat(totemicReach, 2), true, &Ignore);
        CHECK(Near(TotemAI::SearchRange(20.0f, &mods, kSearingLike), 41.0f));

        mods.Change(Flat(elementalReach, 1), false, &Ignore);
        CHECK(Near(TotemAI::SearchRange(20.0f, &mods, kSearingLike), 26.0f));
        mods.Change(Flat(totemicReach, 2), false, &Ignore);
        CHECK(Near(TotemAI::SearchRange(20.0f, &mods, kSearingLike), 20.0f));
    }
    ForgetClassSpells();
}

TEST(ShamanSearingTotem_ATotemTakesTheRangeModifiersOfItsPlayerOwnerAndOfNoOtherUnit)
{
    StoreClassSpells();
    {
        WorldSession session(94291, "totem range", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
        OwnerPlayer owner(session, 94291);
        RangeTotem totem;
        totem.SetOwnerGuid(owner.GetObjectGuid());
        RangeMod elementalReach = { 15.0f, ClassFamilyMask(UI64LIT(0xd0100000)) };

        SpellModMgr* ownMods = owner.GetSpellMods();
        REQUIRE(ownMods != NULL);
        ownMods->Change(Flat(elementalReach, 1), true, &Ignore);

        // The owner is not on the map: the totem has no modifiers, its range is the spell's own.
        CHECK(totem.GetSpellMods() == NULL);
        CHECK(Near(TotemAI::SearchRange(20.0f, totem.GetSpellMods(), kSearingLike), 20.0f));

        // The owner arrived: the totem answers his modifiers, and the range is the modified one.
        owner.Arrive();
        CHECK(totem.GetSpellMods() == ownMods);
        CHECK(Near(TotemAI::SearchRange(20.0f, totem.GetSpellMods(), kSearingLike), 35.0f));

        ownMods->Change(Flat(elementalReach, 1), false, &Ignore);
        CHECK(Near(TotemAI::SearchRange(20.0f, totem.GetSpellMods(), kSearingLike), 20.0f));
        owner.Leave();
    }
    ForgetClassSpells();
}
