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

/// Tests of the spell script hooks: their keys, a body per hook on a fresh registry, the dummy-effect context's cast
/// target and script word, the target context's cast target, the after-hit context's search around a unit in no world,
/// its cast through an aura the caster lacks and its Immune notice, the after-cast context's count and point and its
/// cooldown start for a caster that is no player, the cooldown store's cut of a running cooldown and the proc context's
/// through its owner's cut sink, the aura handle's reads, its cut of a holder's time, its removal of one effect, its
/// stack count and the stack cap ModStackAmount holds a holder to, RegisterRanks, the holder's script words, the holder
/// copy's answer for a unit holding none and the period, tick time, duration and amount a copy keeps, the low-health
/// multiplier a script query answers from the caster's class-script auras, and the game table, whose only hook rows are
/// the class scripts'.
///
/// The contexts are built on bare Creatures (update fields allocated; no map, template or AI) and a hand-made
/// Spell.dbc row that is not in the spell store. A bare creature is in no world, so each context's owner check
/// passes. The aura handle runs on a holder's storage that was never constructed, its fields written through the
/// holder's setters; Amount and DropCharge are not called there (the first reads an Aura, which this binary cannot
/// build, the second tells the clients). The script words of a constructed holder are read from a holder built, on a
/// spell put into the store as the registry's own holder test does, in storage whose bytes were all 0xA5. The periodic
/// damage query reads holders and auras made through their constructors, on spells put into the spell, effect and
/// duration stores, held in a bare creature's holder map; the copy is added through UnitAuras::AddSpellAuraHolder to a bare
/// creature, which sends nothing out of a world, and removed through UnitAuras::RemoveSpellAuraHolder. The effect removal,
/// the stack count and the stack cap run on holders made the same way, of auras whose apply and removal change nothing
/// on the unit; the cap's spell takes its three stacks from a SpellAuraOptions row put into its store.
/// The low-health multiplier reads class-script auras made through their constructors, on spells put into the spell,
/// effect and class options stores, held in a bare creature's per-type aura list.
///
/// The dispel-mechanic effect's count, and its mount dispel that takes every mount, run Spell::EffectDispelMechanic of a
/// spell built on a bare creature, with the target and the value Spell::HandleEffects would set, at holders made
/// through their constructor with no aura, their mechanic the spell's own (a SpellCategories row), held in a bare
/// creature's holder map; each holder the effect takes leaves through UnitAuras::RemoveSpellAuraHolder.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/handlers/SpellHandlerSite.h"
#include "spells/SpellScriptHooks.h"
#include "spells/PeriodicTiming.h"
#include "combat/CombatNotices.h"
#include "entities/object/WorldObjectNotices.h"
#include "spells/SpellScriptQueries.h"
#include "spells/auras/SpellAuras.h"
#include "spells/pipeline/Spell.h"
#include "Auth/BigNumber.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellCooldownMgr.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ctime>
#include <list>
#include <new>
#include <utility>
#include <vector>

namespace
{
    const uint32 kHookSpell = 94201;
    const uint32 kOtherSpell = 94202;
    const uint32 kStoredHolderSpell = 94203;
    const uint32 kDotSpell = 94204;
    const uint32 kOtherDotSpell = 94205;
    const uint32 kNotHeldSpell = 94206;
    const uint32 kCopiedDotSpell = 94210;
    const uint32 kThreeAuraSpell = 94251;
    const uint32 kStackedAuraSpell = 94252;
    const uint32 kCappedAuraSpell = 94253;
    const uint32 kCappedAuraOptions = 94253;    // a SpellAuraOptions row of three stacks

    // A player with his update fields allocated, in no world and with no item on him.
    class BarePlayer : public Player
    {
        public:
            BarePlayer(WorldSession& session, uint32 guidLow) : Player(&session)
            {
                Object::_Create(guidLow, 0, HIGHGUID_PLAYER);
            }

            ~BarePlayer()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // Unit::CleanupsBeforeDelete tears down an in-world unit only while the update fields exist. The holders
            // HoldAura put in the map are the test's own and leave the map first.
            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`, as UnitAuras::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }

            // Deletes the holders and auras the unit's removals left waiting (a holder removed while in use), as the unit's
            // own update does; its destructor asks that none wait.
            void DropDeferred()
            {
                UnitAuras::AuraList auras;
                UnitAuras::SpellAuraHolderList holders;
                Auras().TakeDeferred(auras, holders);
                for (SpellAuraHolder* holder : holders)
                {
                    holder->SetInUse(false);
                    delete holder;
                }
                for (Aura* aura : auras)
                {
                    delete aura;
                }
            }
    };

    // A spell's records in the spell, effect and duration stores, kept alive for the rest of the run.
    struct StoredDot
    {
        ServerSpell spell;
        SpellDurationEntry duration;
        SpellEffectEntry dummy;
    };

    // Puts `spellId` into the stores once: effect 0 a periodic damage aura at the target every `period` ms, a duration
    // row of its own id of `duration` ms, and with `withDummy` effect 1 a dummy aura at the target.
    SpellEntry const* StoreDot(StoredDot& dot, uint32 spellId, uint32 period, int32 duration, bool withDummy)
    {
        if (dot.spell.Entry().ID == spellId)
        {
            return &dot.spell.Entry();
        }
        dot.duration.ID = spellId;
        dot.duration.Duration[0] = duration;
        dot.duration.Duration[1] = 0;
        dot.duration.Duration[2] = duration;
        sSpellDurationStore.SetEntry(spellId, &dot.duration);
        dot.spell.Entry().ID = spellId;
        dot.spell.Entry().DurationIndex = spellId;
        dot.spell.effect.SpellID = spellId;
        dot.spell.effect.EffectIndex = EFFECT_INDEX_0;
        dot.spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        dot.spell.effect.EffectAura = SPELL_AURA_PERIODIC_DAMAGE;
        dot.spell.effect.EffectAuraPeriod = period;
        dot.spell.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(spellId, &dot.spell.Entry());
        AddSpellEffectEntry(&dot.spell.effect);
        if (withDummy)
        {
            dot.dummy = SpellEffectEntry();
            dot.dummy.SpellID = spellId;
            dot.dummy.EffectIndex = EFFECT_INDEX_1;
            dot.dummy.Effect = SPELL_EFFECT_APPLY_AURA;
            dot.dummy.EffectAura = SPELL_AURA_DUMMY;
            dot.dummy.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            AddSpellEffectEntry(&dot.dummy);
        }
        return &dot.spell.Entry();
    }

    // A holder of `spell` on `target` cast by `caster`, made through its constructor, with an aura made through
    // CreateAura at every effect the spell has: `amount` at effect 0, 0 at the others.
    SpellAuraHolder* DotHolder(SpellEntry const* spell, Unit& target, ObjectGuid const& caster, int32 amount)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
        holder->SetCasterGuid(caster);
        for (int32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
        {
            if (!spell->GetSpellEffect(SpellEffectIndex(eff)))
            {
                continue;
            }
            int32 basePoints = eff == EFFECT_INDEX_0 ? amount : 0;
            holder->AddAura(CreateAura(spell, SpellEffectIndex(eff), &basePoints, holder, &target), SpellEffectIndex(eff));
        }
        return holder;
    }

    // A spell's records in the spell and effect stores, kept alive for the rest of the run.
    struct StoredAuras
    {
        ServerSpell spell;
        SpellEffectEntry more[MAX_EFFECT_INDEX - 1];
    };

    // Puts `spellId` into the stores once with `effects` effects, each an aura at the target that the unit's damage
    // taken reads and whose apply and removal change nothing (SPELL_AURA_MOD_DAMAGE_FROM_CASTER), of `basePoints`.
    SpellEntry const* StoreAuras(StoredAuras& rows, uint32 spellId, uint32 effects, int32 basePoints)
    {
        if (rows.spell.Entry().ID == spellId)
        {
            return &rows.spell.Entry();
        }
        rows.spell.Entry().ID = spellId;
        for (uint32 eff = 0; eff < effects && eff < MAX_EFFECT_INDEX; ++eff)
        {
            SpellEffectEntry& row = eff == 0 ? rows.spell.effect : rows.more[eff - 1];
            row = SpellEffectEntry();
            row.SpellID = spellId;
            row.EffectIndex = eff;
            row.Effect = SPELL_EFFECT_APPLY_AURA;
            row.EffectAura = SPELL_AURA_MOD_DAMAGE_FROM_CASTER;
            row.EffectBasePoints = basePoints;
            row.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            if (eff > 0)
            {
                AddSpellEffectEntry(&row);
            }
        }
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
        AddSpellEffectEntry(&rows.spell.effect);
        return &rows.spell.Entry();
    }

    // A holder of `spell` on `target`, made through its constructor with no caster, so the target is its caster, and an
    // aura made through CreateAura at every effect the spell has, of the effect's base points.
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

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    SpellRowStorage s_hookRow = {};
    SpellRowStorage s_storedRow = {};

    // A Spell.dbc row the contexts refer to; it is not in the spell store.
    SpellEntry const& HookSpell()
    {
        SpellEntry* row = reinterpret_cast<SpellEntry*>(s_hookRow.bytes);
        row->ID = kHookSpell;
        return *row;
    }

    // A Spell.dbc row put into the spell store, which a holder's constructor checks it against.
    SpellEntry const* StoredHolderSpell()
    {
        static bool seeded = false;
        SpellEntry* row = reinterpret_cast<SpellEntry*>(s_storedRow.bytes);
        if (!seeded)
        {
            seeded = true;
            row->ID = kStoredHolderSpell;
            sSpellStore.SetEntry(kStoredHolderSpell, row);
        }
        return row;
    }

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A holder's storage without its constructor, every byte set to `value`.
    SpellAuraHolder& HolderFilledWith(HolderStorage& storage, unsigned char value)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = value;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // The class-script rows of the low-health multiplier's vectors, in no other test: each a Spell.dbc row with one
    // effect, an OVERRIDE_CLASS_SCRIPTS aura at the caster with the script id, the amount and the class mask of the
    // client's row, under class options of the client's family.
    const uint32 kMoltenFury1 = 94301;          // 31679: script 4919, +4
    const uint32 kMoltenFury2 = 94302;          // 31680: script 4920, +8
    const uint32 kMoltenFury3 = 94303;          // 86880: script 12368, +12
    const uint32 kDeathsEmbrace3 = 94304;       // 47200, effect 1: script 6917, +12
    const uint32 kOtherScript = 94305;          // a class script of another id (Soul Siphon's 4992) on Molten Fury's mask
    // The spells asked about, with the class options of the client's rows; not in the spell store.
    const uint32 kPyroblastRow = 94306;         // 11366: mage, A 0x00400000, C 0x00001008
    const uint32 kIgniteRow = 94307;            // 12654: mage, A 0x08000000, C 0x00000008
    const uint32 kCorruptionRow = 94308;        // 172: warlock, A 0x00000002
    // The class options rows, by their own ids.
    const uint32 kOptionsMage = 94301;          // the talents' own rows: the family alone
    const uint32 kOptionsWarlock = 94302;
    const uint32 kOptionsPyroblast = 94303;
    const uint32 kOptionsIgnite = 94304;
    const uint32 kOptionsCorruption = 94305;

    // Molten Fury's mask over the mage's damage spells (A 0x20e012f7, B 0x00039048, C 0x00002080), and Death's
    // Embrace's over the warlock's Shadow spells (A 0x00082483, B 0x00059913), which the query does not read.
    ClassFamilyMask MoltenFuryMask() { return ClassFamilyMask(UI64LIT(0x00039048) << 32 | UI64LIT(0x20e012f7), 0x00002080); }
    ClassFamilyMask DeathsEmbraceMask() { return ClassFamilyMask(UI64LIT(0x00059913) << 32 | UI64LIT(0x00082483), 0); }

    // One class script's records, kept alive for the rest of the run.
    struct StoredClassScript
    {
        ServerSpell spell;
    };

    // Puts the class script `spellId` into the spell and effect stores once: its effect `effIndex` an
    // OVERRIDE_CLASS_SCRIPTS aura at the caster of `amount` with the script id `script` over `mask`, under the class
    // options `options`.
    SpellEntry const* StoreClassScript(StoredClassScript& rows, uint32 spellId, SpellEffectIndex effIndex, int32 script,
                                       int32 amount, ClassFamilyMask const& mask, uint32 options)
    {
        if (rows.spell.Entry().ID == spellId)
        {
            return &rows.spell.Entry();
        }
        rows.spell.Entry().ID = spellId;
        rows.spell.Entry().ClassOptionsID = options;
        rows.spell.effect.SpellID = spellId;
        rows.spell.effect.EffectIndex = effIndex;
        rows.spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        rows.spell.effect.EffectAura = SPELL_AURA_OVERRIDE_CLASS_SCRIPTS;
        rows.spell.effect.EffectBasePoints = amount;
        rows.spell.effect.EffectMiscValue_0 = script;
        rows.spell.effect.EffectSpellClassMask = mask;
        rows.spell.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
        AddSpellEffectEntry(&rows.spell.effect);
        return &rows.spell.Entry();
    }

    // Puts the five class options rows into their store once.
    void StoreClassOptions()
    {
        static SpellClassOptionsEntry options[5];
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        options[0].SpellClassSet = SPELLFAMILY_MAGE;
        options[1].SpellClassSet = SPELLFAMILY_WARLOCK;
        options[2].SpellClassSet = SPELLFAMILY_MAGE;
        options[2].SpellClassMask = ClassFamilyMask(UI64LIT(0x00400000), 0x00001008);
        options[3].SpellClassSet = SPELLFAMILY_MAGE;
        options[3].SpellClassMask = ClassFamilyMask(UI64LIT(0x08000000), 0x00000008);
        options[4].SpellClassSet = SPELLFAMILY_WARLOCK;
        options[4].SpellClassMask = ClassFamilyMask(UI64LIT(0x00000002));
        uint32 const ids[] = { kOptionsMage, kOptionsWarlock, kOptionsPyroblast, kOptionsIgnite, kOptionsCorruption };
        for (std::size_t i = 0; i < 5; ++i)
        {
            sSpellClassOptionsStore.SetEntry(ids[i], &options[i]);
        }
    }

    // A Spell.dbc row asked about: its id and its class options; it is not in the spell store.
    SpellEntry const& AskedRow(SpellRowStorage& storage, uint32 spellId, uint32 options)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        row->ClassOptionsID = options;
        return *row;
    }

    // A bare creature whose class-script auras sit in its per-type list, as UnitAuras::AddSpellAuraHolder files them, from
    // holders made through their constructors; it deletes them when it goes.
    class ClassScriptCaster : public BareCreature
    {
        public:
            ~ClassScriptCaster()
            {
                Drop();
            }

            // Holds the class script `spell` through its effect `effIndex`, at the amount of its row.
            void Hold(SpellEntry const* spell, SpellEffectIndex effIndex)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(spell, this, NULL, NULL, NULL);
                holder->AddAura(CreateAura(spell, effIndex, NULL, holder, this), effIndex);
                Auras().AddAuraToModList(holder->GetAuraByEffectIndex(effIndex));
                m_held.push_back(holder);
            }

            // Takes every class script off the list and deletes its holder.
            void Drop()
            {
                Auras().ByType(SPELL_AURA_OVERRIDE_CLASS_SCRIPTS).clear();
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
                m_held.clear();
            }

        private:
            std::vector<SpellAuraHolder*> m_held;
    };

    // A bare creature that holds damage-taken percent auras on the per-type list the engine reads them from, from holders
    // made through their constructors; it deletes them when it goes.
    class TakenAuraVictim : public BareCreature
    {
        public:
            ~TakenAuraVictim()
            {
                Drop();
            }

            // Holds `spell`'s effect 0, a MOD_DAMAGE_PERCENT_TAKEN or MOD_AOE_DAMAGE_AVOIDANCE aura.
            void Hold(SpellEntry const* spell)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(spell, this, NULL, NULL, NULL);
                holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, NULL, holder, this), EFFECT_INDEX_0);
                Auras().AddAuraToModList(holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
                m_held.push_back(holder);
            }

            void Drop()
            {
                Auras().ByType(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN).clear();
                Auras().ByType(SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE).clear();
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
                m_held.clear();
            }

        private:
            std::vector<SpellAuraHolder*> m_held;
    };

    // Puts a spell whose effect 0 is an `auraType` aura (MOD_DAMAGE_PERCENT_TAKEN unless given) of `amount` percent
    // over the school mask `schools` into the spell and effect stores once.
    SpellEntry const* StoreTakenAura(StoredClassScript& rows, uint32 spellId, int32 amount, int32 schools,
                                     AuraType auraType = SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN)
    {
        if (rows.spell.Entry().ID == spellId)
        {
            return &rows.spell.Entry();
        }
        rows.spell.Entry().ID = spellId;
        rows.spell.effect.SpellID = spellId;
        rows.spell.effect.EffectIndex = EFFECT_INDEX_0;
        rows.spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        rows.spell.effect.EffectAura = auraType;
        rows.spell.effect.EffectBasePoints = amount;
        rows.spell.effect.EffectMiscValue_0 = schools;
        rows.spell.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
        AddSpellEffectEntry(&rows.spell.effect);
        return &rows.spell.Entry();
    }

    // Sets the victim's health to `pct` percent of 1000 and its under-35% state as Unit::Update sets it.
    void SetHealthPct(Unit& victim, uint32 pct)
    {
        victim.SetMaxHealth(1000);
        victim.SetHealth(pct * 10);
        victim.Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, victim.GetHealth() < victim.GetMaxHealth() * 0.35f);
    }

    bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 1e-6f;
    }

    // What the bodies saw, written by them and read by the tests.
    struct Seen
    {
        uint32 amount;
        bool crit;
        uint32 absorbed;
        bool heal;
        AuraRemoveMode mode;
        AuraRemoveMode handleMode;
        uint32 charges;
        int32 duration;
        uint64 casterGuid;
        int32 triggerAmount;
        uint32 cooldown;
        bool dummy;
        uint32 targetMode;
        Unit const* castTarget;
        int32 word;
        uint32 enemies;
        bool destination;
        float x, y, z;
        uint32 itemEntry;
        Unit const* dispeller;
    };

    Seen s_seen;

    void Forget()
    {
        s_seen = Seen();
    }

    SpellHandlerOutcome<void> TestVoidBody(EffectValueContext& ctx)
    {
        ctx.value += 1;
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<SpellAuraProcResult> TestProcBody(OnProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
    }

    SpellHandlerOutcome<SpellAuraProcResult> OtherProcBody(OnProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

TEST(SpellScriptHooks_TheTwentyFiveKeysAre100To124AboveEveryLegacySite)
{
    uint32 const keys[] =
    {
        CheckCastHook::Key, SelectTargetsHook::Key, EffectValueHook::Key, DummyEffectHook::Key, AfterHitHook::Key,
        AuraAmountHook::Key, AuraApplyHook::Key, AuraRemoveHook::Key, PeriodicTickHook::Key, CheckProcHook::Key,
        OnProcHook::Key, DamageDoneHook::Key, CritChanceHook::Key, DummyAuraHook::Key, AfterCastHook::Key,
        LaunchHook::Key, CastStartHook::Key, PetDeathHook::Key, PreHitHook::Key, AbsorbHook::Key, DamageTakenHook::Key,
        AttackPowerHook::Key, PowerAmountHook::Key, PowerCostHook::Key, AuraExpireHook::Key,
    };
    CHECK_EQ(sizeof(keys) / sizeof(keys[0]), std::size_t(25));
    for (std::size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
    {
        CHECK_EQ(keys[i], uint32(100 + i));
        // SPELL_HANDLER_SITE_SPELL_EFFECT_QUEST_COMPLETE is the last and highest legacy site.
        CHECK(keys[i] > uint32(SPELL_HANDLER_SITE_SPELL_EFFECT_QUEST_COMPLETE));
    }
    // Every key the game registers sits at a legacy site, below the first hook, or at one of the twenty-five hooks,
    // where the class scripts' rows are (SpellScriptHooks_TheGameTableHoldsTheClassScriptsAndNoOtherHookRow).
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    std::size_t belowHooks = 0;
    for (uint32 site = 0; site < uint32(SPELL_SCRIPT_HOOK_CHECK_CAST); ++site)
    {
        belowHooks += game.CountAt(site);
    }
    std::size_t atHooks = 0;
    for (uint32 key : keys)
    {
        atHooks += game.CountAt(key);
    }
    CHECK_EQ(belowHooks + atHooks, game.Count());
}

TEST(SpellScriptHooks_TheCastStartHookCarriesTheSpellTheTargetAndTheCastTime)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();

    // The body notes the spell, the target and the cast time it was given; a fresh registry reaches it for its spell
    // and misses another.
    SpellHandlerRegistry registry;
    CHECK(registry.Register<CastStartHook>(kHookSpell, [](CastStartContext& ctx)
    {
        s_seen.castTarget = ctx.target;
        s_seen.amount = ctx.spell.ID;
        s_seen.duration = ctx.castTimeMs;
        return SpellHandlerOutcome<void>::Continue();
    }));
    CHECK_EQ(registry.CountAt(CastStartHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(LaunchHook::Key), std::size_t(0));

    Forget();
    CastStartContext aimed(caster, spell, &target, 1120);
    CHECK(registry.Dispatch<CastStartHook>(kHookSpell, aimed).IsContinue());
    CHECK(s_seen.castTarget == &target);
    CHECK_EQ(s_seen.amount, kHookSpell);
    CHECK_EQ(s_seen.duration, int32(1120));

    // An instant cast with no unit target carries both as they are; another spell's cast reaches no body.
    Forget();
    CastStartContext instant(caster, spell, NULL, 0);
    CHECK(registry.Dispatch<CastStartHook>(kHookSpell, instant).IsContinue());
    CHECK(s_seen.castTarget == NULL);
    CHECK_EQ(s_seen.duration, int32(0));
    Forget();
    CHECK(registry.Dispatch<CastStartHook>(kOtherSpell, aimed).IsMiss());
    CHECK_EQ(s_seen.amount, uint32(0));
}

TEST(SpellScriptHooks_ThePetDeathHookCarriesThePetItsOwnerAndTheSpellThatSummonedIt)
{
    BareCreature pet;
    BareCreature owner;
    BareCreature other;
    SpellEntry const& spell = HookSpell();

    // The body notes the owner and the spell it was given and takes nothing else; a fresh registry reaches it for its
    // spell and misses another.
    SpellHandlerRegistry registry;
    CHECK(registry.Register<PetDeathHook>(kHookSpell, [](PetDeathContext& ctx)
    {
        s_seen.castTarget = ctx.owner;
        s_seen.amount = ctx.summonSpell.ID;
        s_seen.dispeller = &ctx.pet;                // the record's second unit holds the pet
        return SpellHandlerOutcome<void>::Continue();
    }));
    CHECK_EQ(registry.CountAt(PetDeathHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CastStartHook::Key), std::size_t(0));

    Forget();
    PetDeathContext owned(pet, &owner, spell);
    CHECK(registry.Dispatch<PetDeathHook>(kHookSpell, owned).IsContinue());
    CHECK(s_seen.castTarget == &owner);
    CHECK(s_seen.dispeller == &pet);
    CHECK_EQ(s_seen.amount, kHookSpell);

    // A pet with no owner found carries none, and a cast of its context casts nothing: no unit is touched.
    Forget();
    PetDeathContext ownerless(pet, NULL, spell);
    CHECK(registry.Dispatch<PetDeathHook>(kHookSpell, ownerless).IsContinue());
    CHECK(s_seen.castTarget == NULL);
    ownerless.CastTriggered(other, kHookSpell);
    CHECK(other.Auras().GetSpellAuraHolderMap().empty());

    // Another spell's pet reaches no body.
    Forget();
    CHECK(registry.Dispatch<PetDeathHook>(kOtherSpell, owned).IsMiss());
    CHECK_EQ(s_seen.amount, uint32(0));
}

TEST(SpellScriptHooks_ThePreHitHookCarriesTheCasterTheHitUnitTheSpellAndTheItem)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    alignas(16) static unsigned char itemBytes[16];
    Item* const item = reinterpret_cast<Item*>(itemBytes);
    static Item const* s_seenItem = NULL;

    // The body notes the caster, the hit unit, the spell and the item it was given and takes nothing else; a fresh
    // registry reaches it for its spell and misses another.
    SpellHandlerRegistry registry;
    CHECK(registry.Register<PreHitHook>(kHookSpell, [](PreHitContext& ctx)
    {
        s_seen.castTarget = &ctx.caster;
        s_seen.dispeller = &ctx.target;             // the record's second unit holds the hit unit
        s_seen.amount = ctx.spell.ID;
        s_seenItem = ctx.castItem;
        return SpellHandlerOutcome<void>::Continue();
    }));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PetDeathHook::Key), std::size_t(0));

    Forget();
    PreHitContext fromItem(caster, target, spell, item);
    CHECK(registry.Dispatch<PreHitHook>(kHookSpell, fromItem).IsContinue());
    CHECK(s_seen.castTarget == &caster);
    CHECK(s_seen.dispeller == &target);
    CHECK_EQ(s_seen.amount, kHookSpell);
    CHECK(s_seenItem == item);

    // A cast from no item carries none.
    Forget();
    PreHitContext fromNone(caster, target, spell, NULL);
    CHECK(registry.Dispatch<PreHitHook>(kHookSpell, fromNone).IsContinue());
    CHECK(s_seenItem == NULL);

    // Another spell's hit reaches no body.
    Forget();
    CHECK(registry.Dispatch<PreHitHook>(kOtherSpell, fromItem).IsMiss());
    CHECK_EQ(s_seen.amount, uint32(0));
    CHECK(s_seen.castTarget == NULL);
}

TEST(SpellScriptHooks_APreHitBodySkipsAnEffectOfTheHitOnlyWhereTheContextHoldsTheHitsMask)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();

    // The hit's mask on this unit, as Spell::DoSpellHitOnUnit passes it: a skip takes one effect off and leaves the
    // others; skipping it again changes nothing, and an index past the last effect is ignored.
    uint32 effects = (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1) | (1u << EFFECT_INDEX_2);
    PreHitContext hit(caster, target, spell, NULL, &effects);
    hit.SkipEffect(EFFECT_INDEX_2);
    CHECK_EQ(effects, uint32((1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1)));
    hit.SkipEffect(EFFECT_INDEX_2);
    CHECK_EQ(effects, uint32((1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1)));
    hit.SkipEffect(EFFECT_INDEX_0);
    CHECK_EQ(effects, uint32(1u << EFFECT_INDEX_1));
    hit.SkipEffect(SpellEffectIndex(MAX_EFFECT_INDEX));
    CHECK_EQ(effects, uint32(1u << EFFECT_INDEX_1));

    // A context built without the mask (a unit test's) skips nothing and touches nothing.
    PreHitContext bare(caster, target, spell, NULL);
    bare.SkipEffect(EFFECT_INDEX_1);
    CHECK_EQ(effects, uint32(1u << EFFECT_INDEX_1));
}

TEST(SpellScriptHooks_APreHitContextCarriesTheSpellThatTriggeredTheCastAndZeroWhenBuiltWithoutOne)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();

    // Built as a cast with no trigger builds it (and as every older caller does): no triggering spell.
    PreHitContext none(caster, target, spell, NULL);
    CHECK_EQ(none.triggeredBySpell, uint32(0));
    uint32 effects = 1u << EFFECT_INDEX_0;
    PreHitContext hit(caster, target, spell, NULL, &effects);
    CHECK_EQ(hit.triggeredBySpell, uint32(0));

    // Built as Spell::DoSpellHitOnUnit builds it for a cast another spell triggered: that spell's id.
    PreHitContext triggered(caster, target, spell, NULL, &effects, kOtherSpell);
    CHECK_EQ(triggered.triggeredBySpell, kOtherSpell);
}

TEST(SpellScriptHooks_APreHitContextBuiltWithoutAHitFindsNoSchoolAnInterruptWouldStop)
{
    // A unit that casts nothing has no cast an interrupt effect would stop: the school mask is 0, in a context built with
    // no hit's effect mask and in one built with it.
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    PreHitContext none(caster, target, spell, NULL);
    CHECK_EQ(none.InterruptibleSchools(), uint32(0));
    uint32 effects = 1u << EFFECT_INDEX_0;
    PreHitContext hit(caster, target, spell, NULL, &effects);
    CHECK_EQ(hit.InterruptibleSchools(), uint32(0));
    CHECK_EQ(Spell::InterruptibleSchools(target), uint32(0));
    // A hit whose effect mask lost every effect (an immunity took the interrupt off the unit) stops nothing either.
    uint32 noEffects = 0;
    PreHitContext immune(caster, target, spell, NULL, &noEffects);
    CHECK_EQ(immune.InterruptibleSchools(), uint32(0));
}

TEST(SpellScriptHooks_TheAbsorbHookCarriesTheHitUnitTheAttackerTheShieldAndTheBlow)
{
    BareCreature target;
    BareCreature attacker;
    SpellEntry const& spell = HookSpell();
    HolderStorage storage;
    int32 remaining = 1000;
    int32 absorb = 400;
    uint32 reflectSpell = 0;
    int32 reflectDamage = 0;
    Aura* reflectAura = NULL;
    static int32 s_seenRemaining = 0;
    static bool s_seenReflect = false;

    // The body notes the unit hit, the attacker, the shield's spell, the effect and the blow it was given, lowers the
    // blow and the absorb, and answers Return(); a fresh registry reaches it for its spell and misses another.
    SpellHandlerRegistry registry;
    CHECK(registry.Register<AbsorbHook>(kHookSpell, [](AbsorbContext& ctx)
    {
        s_seen.castTarget = &ctx.target;
        s_seen.dispeller = &ctx.attacker;           // the record's second unit holds the attacker
        s_seen.amount = ctx.spell.ID;
        s_seenRemaining = ctx.remaining;
        s_seenReflect = ctx.canReflect;
        s_seen.word = int32(ctx.effIndex);
        ctx.remaining -= 100;
        ctx.absorb -= 50;
        return SpellHandlerOutcome<void>::Return();
    }));
    CHECK_EQ(registry.CountAt(AbsorbHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(0));

    Forget();
    AbsorbContext ctx(target, attacker, spell, EFFECT_INDEX_1, AuraHandle(HolderFilledWith(storage, 0)),
                      remaining, absorb,
                      true, reflectSpell, reflectDamage, reflectAura);
    CHECK(registry.Dispatch<AbsorbHook>(kHookSpell, ctx).IsReturn());
    CHECK(s_seen.castTarget == &target);
    CHECK(s_seen.dispeller == &attacker);
    CHECK_EQ(s_seen.amount, kHookSpell);
    CHECK_EQ(s_seen.word, int32(EFFECT_INDEX_1));
    CHECK_EQ(s_seenRemaining, int32(1000));
    CHECK(s_seenReflect);

    // The body's changes are the engine's locals.
    CHECK_EQ(remaining, int32(900));
    CHECK_EQ(absorb, int32(350));

    // Another spell's shield reaches no body.
    Forget();
    CHECK(registry.Dispatch<AbsorbHook>(kOtherSpell, ctx).IsMiss());
    CHECK_EQ(s_seen.amount, uint32(0));
    CHECK(s_seen.castTarget == NULL);
    CHECK_EQ(remaining, int32(900));
}

TEST(SpellScriptHooks_AnAbsorbContextRecordsOneReflectAndNoneWhenItMayNot)
{
    BareCreature target;
    BareCreature attacker;
    SpellEntry const& spell = HookSpell();
    HolderStorage storage;
    int32 remaining = 1000;
    int32 absorb = 400;

    // A blow that may not be reflected records nothing.
    {
        uint32 reflectSpell = 0;
        int32 reflectDamage = 0;
        Aura* reflectAura = NULL;
        AbsorbContext none(target, attacker, spell, EFFECT_INDEX_0, AuraHandle(HolderFilledWith(storage, 0)),
                           remaining, absorb,
                           false, reflectSpell, reflectDamage, reflectAura);
        CHECK(!none.ReflectTaken());
        none.Reflect(33619, 7);
        CHECK(!none.ReflectTaken());
        CHECK_EQ(reflectSpell, uint32(0));
        CHECK_EQ(reflectDamage, int32(0));
    }

    // One that may records the spell and the damage, once; with no aura given the aura output stays NULL.
    {
        uint32 reflectSpell = 0;
        int32 reflectDamage = 0;
        Aura* reflectAura = NULL;
        AbsorbContext some(target, attacker, spell, EFFECT_INDEX_0, AuraHandle(HolderFilledWith(storage, 0)),
                           remaining, absorb,
                           true, reflectSpell, reflectDamage, reflectAura);
        CHECK(!some.ReflectTaken());
        some.Reflect(33619, 7);
        CHECK(some.ReflectTaken());
        CHECK_EQ(reflectSpell, uint32(33619));
        CHECK_EQ(reflectDamage, int32(7));
        some.Reflect(12345, 99);
        CHECK_EQ(reflectSpell, uint32(33619));
        CHECK_EQ(reflectDamage, int32(7));
        CHECK(reflectAura == NULL);
        CHECK_EQ(remaining, int32(1000));
        CHECK_EQ(absorb, int32(400));
    }

    // A reflect the engine already recorded is kept.
    {
        uint32 reflectSpell = 5;
        int32 reflectDamage = 3;
        Aura* reflectAura = NULL;
        AbsorbContext taken(target, attacker, spell, EFFECT_INDEX_0, AuraHandle(HolderFilledWith(storage, 0)),
                            remaining, absorb,
                            true, reflectSpell, reflectDamage, reflectAura);
        CHECK(taken.ReflectTaken());
        taken.Reflect(33619, 7);
        CHECK_EQ(reflectSpell, uint32(5));
        CHECK_EQ(reflectDamage, int32(3));
    }
}

TEST(SpellScriptHooks_TheLaunchHookCarriesTheCasterTheSpellAndTheCastTime)
{
    BareCreature caster;
    SpellEntry const& spell = HookSpell();

    // The body notes the caster, the spell and the cast time it was given and takes nothing else; a fresh registry
    // reaches it for its spell and misses another.
    SpellHandlerRegistry registry;
    CHECK(registry.Register<LaunchHook>(kHookSpell, [](LaunchContext& ctx)
    {
        s_seen.castTarget = &ctx.caster;
        s_seen.amount = ctx.spell.ID;
        s_seen.duration = int32(ctx.castTime);
        return SpellHandlerOutcome<void>::Continue();
    }));
    CHECK_EQ(registry.CountAt(LaunchHook::Key), std::size_t(1));

    Forget();
    LaunchContext launch(caster, spell, 2500);
    CHECK(registry.Dispatch<LaunchHook>(kHookSpell, launch).IsContinue());
    CHECK(s_seen.castTarget == &caster);
    CHECK_EQ(s_seen.amount, kHookSpell);
    CHECK_EQ(s_seen.duration, int32(2500));
    Forget();
    LaunchContext instant(caster, spell, 0);
    CHECK(registry.Dispatch<LaunchHook>(kHookSpell, instant).IsContinue());
    CHECK_EQ(s_seen.duration, int32(0));
    Forget();
    CHECK(registry.Dispatch<LaunchHook>(kOtherSpell, launch).IsMiss());
    CHECK(s_seen.castTarget == NULL);
}

TEST(SpellScriptHooks_TheAfterCastHookCarriesTheCastsCountAndPoint)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();

    // The body notes what the context carries; a fresh registry reaches it for its spell and misses another.
    SpellHandlerRegistry registry;
    CHECK(registry.Register<AfterCastHook>(kHookSpell, [](AfterCastContext& ctx)
    {
        s_seen.enemies = ctx.enemiesHit;
        s_seen.castTarget = ctx.target;
        s_seen.destination = ctx.hasDestination;
        s_seen.x = ctx.destX;
        s_seen.y = ctx.destY;
        s_seen.z = ctx.destZ;
        s_seen.itemEntry = ctx.castItemEntry;
        return SpellHandlerOutcome<void>::Continue();
    }));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));

    // A cast from an item, with two enemies hit and a destination, carries the count, the three floats, the flag and
    // the item's entry.
    Forget();
    AfterCastContext aimed(caster, spell, 2, &target, true, 12.5f, -40.25f, 7.0f, 36799);
    CHECK(registry.Dispatch<AfterCastHook>(kHookSpell, aimed).IsContinue());
    CHECK_EQ(s_seen.enemies, uint32(2));
    CHECK(s_seen.castTarget == &target);
    CHECK(s_seen.destination);
    CHECK(s_seen.x == 12.5f);
    CHECK(s_seen.y == -40.25f);
    CHECK(s_seen.z == 7.0f);
    CHECK_EQ(s_seen.itemEntry, uint32(36799));

    // A cast from no item, with no destination and no unit target, says so; another spell's cast reaches no body.
    Forget();
    AfterCastContext unaimed(caster, spell, 0, NULL, false, 1.0f, 2.0f, 3.0f, 0);
    CHECK(registry.Dispatch<AfterCastHook>(kHookSpell, unaimed).IsContinue());
    CHECK_EQ(s_seen.enemies, uint32(0));
    CHECK(s_seen.castTarget == NULL);
    CHECK(!s_seen.destination);
    CHECK_EQ(s_seen.itemEntry, uint32(0));
    CHECK(registry.Dispatch<AfterCastHook>(kOtherSpell, unaimed).IsMiss());
}

TEST(SpellScriptHooks_TheCastHooksReturnWhatTheirBodiesAnswer)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();

    SpellHandlerRegistry registry;
    CHECK(registry.Register<CheckCastHook>(kHookSpell, [](CheckCastContext& ctx)
    {
        return SpellHandlerOutcome<SpellCastResult>::Return(ctx.strict ? SPELL_FAILED_BAD_TARGETS : SPELL_CAST_OK);
    }));
    CheckCastContext checkCast(caster, &target, spell, true);
    SpellHandlerOutcome<SpellCastResult> refused = registry.Dispatch<CheckCastHook>(kHookSpell, checkCast);
    CHECK(refused.IsReturn());
    CHECK_EQ(int(refused.GetValue()), int(SPELL_FAILED_BAD_TARGETS));
    CHECK(registry.Dispatch<CheckCastHook>(kOtherSpell, checkCast).IsMiss());

    CHECK(registry.Register<SelectTargetsHook>(kHookSpell, [](SelectTargetsContext& ctx)
    {
        s_seen.targetMode = ctx.targetMode;
        ctx.targets.pop_front();
        ctx.maxTargets = 1;
        return SpellHandlerOutcome<void>::Return();
    }));
    std::list<Unit*> targets;
    targets.push_back(&caster);
    targets.push_back(&target);
    uint32 maxTargets = 0;
    Forget();
    SelectTargetsContext selectTargets(caster, spell, EFFECT_INDEX_1, 22, targets, maxTargets);
    CHECK(selectTargets.castTarget == NULL);
    CHECK(registry.Dispatch<SelectTargetsHook>(kHookSpell, selectTargets).IsReturn());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(targets.front() == &target);
    CHECK_EQ(s_seen.targetMode, uint32(22));
    CHECK_EQ(maxTargets, uint32(1));

    // A target context built with the cast's explicit target carries it.
    std::list<Unit*> aimedTargets;
    uint32 aimedMax = 0;
    SelectTargetsContext aimedSelect(caster, spell, EFFECT_INDEX_0, 53, aimedTargets, aimedMax, &target);
    CHECK(aimedSelect.castTarget == &target);

    CHECK(registry.Register<EffectValueHook>(kHookSpell, &TestVoidBody));
    int32 value = 41;
    EffectValueContext effectValue(caster, &target, spell, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(kHookSpell, effectValue).IsContinue());
    CHECK_EQ(value, 42);

    CHECK(registry.Register<DummyEffectHook>(kHookSpell, [](DummyEffectContext& ctx)
    {
        ctx.value = ctx.target ? 7 : 8;
        return SpellHandlerOutcome<void>::Return();
    }));
    int32 dummyValue = 0;
    int32 dummyWord = 0;
    DummyEffectContext dummyEffect(caster, &target, NULL, NULL, spell, EFFECT_INDEX_2, dummyValue, ObjectGuid(), &target,
                                   dummyWord);
    CHECK(registry.Dispatch<DummyEffectHook>(kHookSpell, dummyEffect).IsReturn());
    CHECK_EQ(dummyValue, 7);

    CHECK(registry.Register<AfterHitHook>(kHookSpell, [](AfterHitContext& ctx)
    {
        s_seen.amount = ctx.amount;
        s_seen.crit = ctx.crit;
        s_seen.absorbed = ctx.absorbed;
        s_seen.heal = ctx.heal;
        return SpellHandlerOutcome<void>::Continue();
    }));
    Forget();
    AfterHitContext afterHit(caster, target, spell, 1200, true, 300, 0, true);
    CHECK(registry.Dispatch<AfterHitHook>(kHookSpell, afterHit).IsContinue());
    CHECK_EQ(s_seen.amount, uint32(1200));
    CHECK(s_seen.crit);
    CHECK_EQ(s_seen.absorbed, uint32(300));
    CHECK(s_seen.heal);

    // The damage-done and crit-chance bodies read the damage type their context carries: a periodic effect's amount
    // or tick (DOT) and a hit (SPELL_DIRECT_DAMAGE) each get their own change.
    CHECK(registry.Register<DamageDoneHook>(kHookSpell, [](DamageDoneContext& ctx)
    {
        ctx.doneTotalMod *= ctx.damageType == DOT ? 2.0f : 4.0f;
        return SpellHandlerOutcome<void>::Continue();
    }));
    float doneTotalMod = 1.5f;
    DamageDoneContext damageDone(caster, target, spell, DOT, doneTotalMod);
    CHECK(registry.Dispatch<DamageDoneHook>(kHookSpell, damageDone).IsContinue());
    CHECK(doneTotalMod == 3.0f);
    float hitMod = 1.0f;
    DamageDoneContext hitDone(caster, target, spell, SPELL_DIRECT_DAMAGE, hitMod);
    CHECK(registry.Dispatch<DamageDoneHook>(kHookSpell, hitDone).IsContinue());
    CHECK(hitMod == 4.0f);

    CHECK(registry.Register<CritChanceHook>(kHookSpell, [](CritChanceContext& ctx)
    {
        ctx.critChance += ctx.damageType == DOT ? 50.0f : 10.0f;
        return SpellHandlerOutcome<void>::Continue();
    }));
    float critChance = 5.0f;
    CritChanceContext critChanceCtx(caster, target, spell, DOT, critChance);
    CHECK(registry.Dispatch<CritChanceHook>(kHookSpell, critChanceCtx).IsContinue());
    CHECK(critChance == 55.0f);
    CHECK(registry.Dispatch<CritChanceHook>(kOtherSpell, critChanceCtx).IsMiss());
    CHECK(critChance == 55.0f);
    float hitChance = 5.0f;
    CritChanceContext hitCrit(caster, target, spell, SPELL_DIRECT_DAMAGE, hitChance);
    CHECK(registry.Dispatch<CritChanceHook>(kHookSpell, hitCrit).IsContinue());
    CHECK(hitChance == 15.0f);
}

TEST(SpellScriptHooks_ADummyEffectContextCarriesTheCastsTargetAndItsWord)
{
    BareCreature caster;
    BareCreature stunned;
    BareCreature beside;
    SpellEntry const& spell = HookSpell();

    // The body notes the cast's target and the word as it finds them, then adds one to the word.
    SpellHandlerRegistry registry;
    CHECK(registry.Register<DummyEffectHook>(kHookSpell, [](DummyEffectContext& ctx)
    {
        s_seen.castTarget = ctx.castTarget;
        s_seen.word = ctx.word;
        ++ctx.word;
        return SpellHandlerOutcome<void>::Return();
    }));

    // One cast's word, zero as the Spell makes it, seen by the effect at each of the cast's targets: the cast's target
    // is the same at both, and the second finds the first's write.
    int32 value = 0;
    int32 word = 0;
    Forget();
    DummyEffectContext atStunned(caster, &stunned, NULL, NULL, spell, EFFECT_INDEX_1, value, ObjectGuid(), &stunned,
                                 word);
    CHECK(registry.Dispatch<DummyEffectHook>(kHookSpell, atStunned).IsReturn());
    CHECK(s_seen.castTarget == &stunned);
    CHECK_EQ(s_seen.word, 0);
    CHECK_EQ(word, 1);
    Forget();
    DummyEffectContext atBeside(caster, &beside, NULL, NULL, spell, EFFECT_INDEX_1, value, ObjectGuid(), &stunned, word);
    CHECK(registry.Dispatch<DummyEffectHook>(kHookSpell, atBeside).IsReturn());
    CHECK(atBeside.target == &beside);
    CHECK(s_seen.castTarget == &stunned);
    CHECK_EQ(s_seen.word, 1);
    CHECK_EQ(word, 2);

    // A cast with no unit target gives NULL; another cast's word is its own.
    int32 otherWord = 0;
    Forget();
    DummyEffectContext noTarget(caster, NULL, NULL, NULL, spell, EFFECT_INDEX_0, value, ObjectGuid(), NULL, otherWord);
    CHECK(registry.Dispatch<DummyEffectHook>(kHookSpell, noTarget).IsReturn());
    CHECK(s_seen.castTarget == NULL);
    CHECK_EQ(s_seen.word, 0);
    CHECK_EQ(otherWord, 1);
    CHECK_EQ(word, 2);
}

TEST(SpellScriptHooks_TheAuraHooksReturnWhatTheirBodiesAnswer)
{
    BareCreature owner;
    BareCreature other;
    SpellEntry const& spell = HookSpell();
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    holder.SetRemoveMode(AURA_REMOVE_BY_DISPEL);
    holder.SetAuraCharges(2, false);
    holder.SetAuraDuration(9000);

    SpellHandlerRegistry registry;
    CHECK(registry.Register<AuraAmountHook>(kHookSpell, [](AuraAmountContext& ctx)
    {
        ctx.amount = ctx.caster ? ctx.amount * 3 : ctx.amount * 2;
        return SpellHandlerOutcome<void>::Continue();
    }));
    int32 amount = 10;
    AuraAmountContext auraAmount(NULL, owner, spell, EFFECT_INDEX_0, amount);
    CHECK(registry.Dispatch<AuraAmountHook>(kHookSpell, auraAmount).IsContinue());
    CHECK_EQ(amount, 20);

    CHECK(registry.Register<AuraApplyHook>(kHookSpell, [](AuraApplyContext& ctx)
    {
        ctx.aura.ScriptWord(EFFECT_INDEX_1) = ctx.real ? 5 : 6;
        return SpellHandlerOutcome<void>::Return();
    }));
    AuraApplyContext auraApply(owner, &other, spell, AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kHookSpell, auraApply).IsReturn());
    CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_1), 5);

    CHECK(registry.Register<AuraRemoveHook>(kHookSpell, [](AuraRemoveContext& ctx)
    {
        s_seen.mode = ctx.mode;
        s_seen.handleMode = ctx.aura.RemoveMode();
        return SpellHandlerOutcome<void>::Return();
    }));
    Forget();
    AuraRemoveContext auraRemove(owner, NULL, spell, AuraHandle(holder), AURA_REMOVE_BY_DISPEL);
    CHECK(registry.Dispatch<AuraRemoveHook>(kHookSpell, auraRemove).IsReturn());
    CHECK_EQ(int(s_seen.mode), int(AURA_REMOVE_BY_DISPEL));
    CHECK_EQ(int(s_seen.handleMode), int(AURA_REMOVE_BY_DISPEL));

    CHECK(registry.Register<PeriodicTickHook>(kHookSpell, [](PeriodicTickContext& ctx)
    {
        s_seen.dummy = ctx.dummy;
        s_seen.duration = ctx.aura.Duration();
        ctx.amount = 0;
        return SpellHandlerOutcome<void>::Return();
    }));
    Forget();
    uint32 tick = 250;
    PeriodicTickContext periodicTick(owner, &other, spell, EFFECT_INDEX_2, AuraHandle(holder), tick, true);
    CHECK(registry.Dispatch<PeriodicTickHook>(kHookSpell, periodicTick).IsReturn());
    CHECK_EQ(tick, uint32(0));
    CHECK(s_seen.dummy);
    CHECK_EQ(s_seen.duration, 9000);

    CHECK(registry.Register<CheckProcHook>(kHookSpell, [](CheckProcContext& ctx)
    {
        s_seen.charges = ctx.aura.Charges();
        return SpellHandlerOutcome<bool>::Return(false);
    }));
    Forget();
    CheckProcContext checkProc(owner, &other, spell, AuraHandle(holder), NULL, 0x10000, 0x2, 900);
    SpellHandlerOutcome<bool> vetoed = registry.Dispatch<CheckProcHook>(kHookSpell, checkProc);
    CHECK(vetoed.IsReturn());
    CHECK(!vetoed.GetValue());
    CHECK_EQ(s_seen.charges, uint32(2));

    // The part of the hit the owner's absorbs took: 0 when the event names none, as given otherwise.
    CHECK_EQ(checkProc.absorbed, uint32(0));
    CheckProcContext absorbedProc(owner, &other, spell, AuraHandle(holder), NULL, 0x8, 0x401, 0, 750);
    CHECK_EQ(absorbedProc.damage, uint32(0));
    CHECK_EQ(absorbedProc.absorbed, uint32(750));

    CHECK(registry.Register<OnProcHook>(kHookSpell, [](OnProcContext& ctx)
    {
        s_seen.triggerAmount = ctx.triggerAmount;
        s_seen.cooldown = ctx.cooldown;
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_CANT_TRIGGER);
    }));
    Forget();
    SpellCooldownMgr cooldowns;
    OnProcContext onProc(owner, &other, spell, EFFECT_INDEX_0, AuraHandle(holder), NULL, 0x10000, 0x2, 900, 13,
                         ObjectGuid(), 6, NULL, cooldowns);
    CHECK(onProc.CastItem() == NULL);
    // The part of the event's hit the victim's absorbs took: 0 for a context built without it, as given otherwise.
    CHECK_EQ(onProc.absorbed, uint32(0));
    OnProcContext absorbedOnProc(owner, &other, spell, EFFECT_INDEX_0, AuraHandle(holder), NULL, 0x10, 0x1, 0, 13,
                                 ObjectGuid(), 0, NULL, cooldowns, NULL, 15614);
    CHECK_EQ(absorbedOnProc.damage, uint32(0));
    CHECK_EQ(absorbedOnProc.absorbed, uint32(15614));
    SpellHandlerOutcome<SpellAuraProcResult> procResult = registry.Dispatch<OnProcHook>(kHookSpell, onProc);
    CHECK(procResult.IsReturn());
    CHECK_EQ(int(procResult.GetValue()), int(SPELL_AURA_PROC_CANT_TRIGGER));
    CHECK_EQ(s_seen.triggerAmount, 13);
    CHECK_EQ(s_seen.cooldown, uint32(6));
    CHECK(registry.Dispatch<OnProcHook>(kOtherSpell, onProc).IsMiss());

    // OnCooldown reads the owner's cooldown store: a spell whose cooldown runs is on cooldown, one whose cooldown
    // ended or that has none is not.
    cooldowns.AddSpellCooldown(kHookSpell, 0, time(NULL) + 30);
    cooldowns.AddSpellCooldown(kOtherSpell, 0, time(NULL) - 1);
    CHECK(onProc.OnCooldown(kHookSpell));
    CHECK(!onProc.OnCooldown(kOtherSpell));
    CHECK(!onProc.OnCooldown(kHookSpell + 1));

    // The dummy aura body doubles the amount and sets its effect's script word at the apply and goes on; at the
    // un-apply it ends the handler. The context has no aura to cast with: the body casts nothing.
    CHECK(registry.Register<DummyAuraHook>(kHookSpell, [](DummyAuraContext& ctx)
    {
        s_seen.mode = ctx.mode;
        s_seen.duration = ctx.aura.Duration();
        if (ctx.apply)
        {
            ctx.amount *= 2;
            ctx.aura.ScriptWord(ctx.effIndex) = 9;
            return SpellHandlerOutcome<void>::Continue();
        }
        return SpellHandlerOutcome<void>::Return();
    }));
    Forget();
    int32 dummyAmount = 44;
    DummyAuraContext dummyApply(owner, &other, spell, EFFECT_INDEX_1, AuraHandle(holder), true, AURA_REMOVE_BY_DEFAULT,
                                dummyAmount, NULL);
    CHECK(registry.Dispatch<DummyAuraHook>(kHookSpell, dummyApply).IsContinue());
    CHECK_EQ(dummyAmount, 88);
    CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_1), 9);
    CHECK_EQ(int(s_seen.mode), int(AURA_REMOVE_BY_DEFAULT));
    CHECK_EQ(s_seen.duration, 9000);
    Forget();
    DummyAuraContext dummyRemove(owner, NULL, spell, EFFECT_INDEX_1, AuraHandle(holder), false, AURA_REMOVE_BY_EXPIRE,
                                 dummyAmount, NULL);
    CHECK(registry.Dispatch<DummyAuraHook>(kHookSpell, dummyRemove).IsReturn());
    CHECK_EQ(int(s_seen.mode), int(AURA_REMOVE_BY_EXPIRE));
    CHECK_EQ(dummyAmount, 88);
    CHECK(registry.Dispatch<DummyAuraHook>(kOtherSpell, dummyRemove).IsMiss());
}

TEST(SpellScriptHooks_AnAuraRemoveContextNamesNoDispellerOutsideADispel)
{
    // The engine builds the context for every removal with the dispeller the dispel under way names, and for a removal
    // that is no dispel with none: the constructor's five arguments leave it NULL, whatever the mode.
    BareCreature owner;
    BareCreature other;
    BareCreature dispeller;
    SpellEntry const& spell = HookSpell();
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL,
                                 AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_SHIELD_BREAK, AURA_REMOVE_BY_EXPIRE,
                                 AURA_REMOVE_BY_DAMAGE })
    {
        AuraRemoveContext plain(owner, &other, spell, AuraHandle(holder), mode);
        CHECK(plain.dispeller == NULL);
        CHECK_EQ(int(plain.mode), int(mode));
    }

    // A dispel names its dispeller, which a body reads; the unit is the caller's, not the context's.
    AuraRemoveContext dispelled(owner, &other, spell, AuraHandle(holder), AURA_REMOVE_BY_DISPEL, &dispeller);
    CHECK(dispelled.dispeller == &dispeller);
    CHECK(dispelled.caster == &other);
    CHECK(&dispelled.target == &owner);

    // The hook sees it.
    SpellHandlerRegistry registry;
    CHECK(registry.Register<AuraRemoveHook>(kHookSpell, [](AuraRemoveContext& ctx)
    {
        s_seen.dispeller = ctx.dispeller;
        return SpellHandlerOutcome<void>::Continue();
    }));
    Forget();
    s_seen.dispeller = &owner;
    AuraRemoveContext none(owner, &other, spell, AuraHandle(holder), AURA_REMOVE_BY_EXPIRE);
    CHECK(registry.Dispatch<AuraRemoveHook>(kHookSpell, none).IsContinue());
    CHECK(s_seen.dispeller == NULL);
    CHECK(registry.Dispatch<AuraRemoveHook>(kHookSpell, dispelled).IsContinue());
    CHECK(s_seen.dispeller == &dispeller);
}

TEST(SpellScriptHooks_AnAuraRemoveContextRemovesTheRemovedAurasCastersHolderAndNoOtherCastersOnAUnit)
{
    // Two casters' holders of one spell on one unit, as two warlocks' Shadowsnares are: the removed aura is the first
    // one's, so the service takes his holder off the unit and leaves the second's.
    BareCreature target;
    ObjectGuid const first(HIGHGUID_UNIT, uint32(2961), uint32(400381));
    ObjectGuid const second(HIGHGUID_UNIT, uint32(2961), uint32(400382));
    SpellEntry const* spell = StoredHolderSpell();
    SpellAuraHolder* firstHolder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
    firstHolder->SetCasterGuid(first);
    target.HoldAura(kStoredHolderSpell, *firstHolder);
    SpellAuraHolder* secondHolder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
    secondHolder->SetCasterGuid(second);
    target.HoldAura(kStoredHolderSpell, *secondHolder);
    CHECK_EQ(target.Auras().GetSpellAuraHolderMap().size(), std::size_t(2));

    HolderStorage removedStorage;
    SpellAuraHolder& removed = HolderFilledWith(removedStorage, 0);
    removed.SetCasterGuid(first);
    AuraRemoveContext ctx(target, NULL, HookSpell(), AuraHandle(removed), AURA_REMOVE_BY_EXPIRE);
    ctx.RemoveAuraOfCaster(target, kStoredHolderSpell);
    CHECK(target.Auras().GetSpellAuraHolder(kStoredHolderSpell, first) == NULL);
    CHECK(target.Auras().GetSpellAuraHolder(kStoredHolderSpell, second) == secondHolder);
    CHECK_EQ(target.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));

    // Again, and for a spell the unit does not hold: nothing more comes off.
    ctx.RemoveAuraOfCaster(target, kStoredHolderSpell);
    ctx.RemoveAuraOfCaster(target, kNotHeldSpell);
    CHECK(target.Auras().GetSpellAuraHolder(kStoredHolderSpell, second) == secondHolder);
    CHECK_EQ(target.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));

    // The second caster's aura removed in its turn takes his holder: the unit holds none.
    removed.SetCasterGuid(second);
    ctx.RemoveAuraOfCaster(target, kStoredHolderSpell);
    CHECK(target.Auras().GetSpellAuraHolder(kStoredHolderSpell, second) == NULL);
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

namespace
{
    // The cut cooldowns reported, in order.
    std::vector<CooldownModifiedFact> s_cuts;

    CooldownModifiedSink RecordCuts()
    {
        return [](CooldownModifiedFact const& fact) { s_cuts.push_back(fact); };
    }
}

TEST(SpellScriptHooks_TheStoreCutsARunningCooldownInWholeSecondsAndReportsTheExactCut)
{
    // The cooldown manager's own cut: the store ends at the whole second at or before the client's end and carries
    // the rest to the next cut, and the report carries the exact cut for the client.
    SpellCooldownMgr cooldowns;
    SpellCooldowns const& stored = cooldowns.GetSpellCooldownMap();
    ObjectGuid const owner(uint64(0x2A));
    s_cuts.clear();

    // 45 s left, 5000 ms off: the end moves 5 s, the item kept. 12 s left, 500 ms off: a whole second.
    time_t const longEnd = time(NULL) + 45;
    time_t const shortEnd = time(NULL) + 12;
    cooldowns.AddSpellCooldown(kHookSpell, 7, longEnd);
    cooldowns.AddSpellCooldown(kOtherSpell, 0, shortEnd);
    CHECK(cooldowns.ShortenCooldown(kHookSpell, 5000, time(NULL), owner, RecordCuts()));
    CHECK(cooldowns.ShortenCooldown(kOtherSpell, 500, time(NULL), owner, RecordCuts()));
    CHECK_EQ(int64(stored.at(kHookSpell).end), int64(longEnd - 5));
    CHECK_EQ(uint32(stored.at(kHookSpell).itemid), uint32(7));
    CHECK_EQ(int64(stored.at(kOtherSpell).end), int64(shortEnd - 1));
    REQUIRE(s_cuts.size() == 2u);
    CHECK_EQ(s_cuts[0].spellId, kHookSpell);
    CHECK(s_cuts[0].owner == owner);
    CHECK_EQ(s_cuts[0].deltaMs, int32(-5000));
    CHECK_EQ(s_cuts[1].spellId, kOtherSpell);
    CHECK_EQ(s_cuts[1].deltaMs, int32(-500));

    // A second 500 ms off: the carried half second pays it, so the two half seconds took one second, not two.
    CHECK(cooldowns.ShortenCooldown(kOtherSpell, 500, time(NULL), owner, RecordCuts()));
    CHECK_EQ(int64(stored.at(kOtherSpell).end), int64(shortEnd - 1));
    CHECK_EQ(uint32(stored.at(kOtherSpell).lagMs), uint32(0));
    REQUIRE(s_cuts.size() == 3u);
    CHECK_EQ(s_cuts[2].deltaMs, int32(-500));
    s_cuts.pop_back();

    // Nothing off moves nothing and reports nothing.
    CHECK(!cooldowns.ShortenCooldown(kHookSpell, 0, time(NULL), owner, RecordCuts()));
    CHECK_EQ(int64(stored.at(kHookSpell).end), int64(longEnd - 5));
    CHECK_EQ(s_cuts.size(), std::size_t(2));

    // Less than a second left after the cut: the cooldown ends, and the client is told the whole cut.
    cooldowns.AddSpellCooldown(kDotSpell, 0, time(NULL) + 2);
    CHECK(cooldowns.ShortenCooldown(kDotSpell, 1500, time(NULL), owner, RecordCuts()));
    CHECK(stored.find(kDotSpell) == stored.end());
    cooldowns.AddSpellCooldown(kDotSpell, 0, time(NULL) + 3);
    CHECK(cooldowns.ShortenCooldown(kDotSpell, 5000, time(NULL), owner, RecordCuts()));
    CHECK(stored.find(kDotSpell) == stored.end());
    REQUIRE(s_cuts.size() == 4u);
    CHECK_EQ(s_cuts[2].deltaMs, int32(-1500));
    CHECK_EQ(s_cuts[3].deltaMs, int32(-5000));

    // A cooldown held while its spell's aura stands (the infinity mark), one that ended, and a spell with none: as
    // they were, and nothing reported.
    time_t const held = time(NULL) + time_t(SpellCooldownMgr::infinityCooldownDelay);
    time_t const ended = time(NULL) - 1;
    cooldowns.AddSpellCooldown(kOtherDotSpell, 0, held);
    cooldowns.AddSpellCooldown(kNotHeldSpell, 0, ended);
    CHECK(!cooldowns.ShortenCooldown(kOtherDotSpell, 5000, time(NULL), owner, RecordCuts()));
    CHECK(!cooldowns.ShortenCooldown(kNotHeldSpell, 5000, time(NULL), owner, RecordCuts()));
    CHECK(!cooldowns.ShortenCooldown(kCopiedDotSpell, 5000, time(NULL), owner, RecordCuts()));
    CHECK_EQ(int64(stored.at(kOtherDotSpell).end), int64(held));
    CHECK_EQ(int64(stored.at(kNotHeldSpell).end), int64(ended));
    CHECK(stored.find(kCopiedDotSpell) == stored.end());
    CHECK_EQ(stored.size(), std::size_t(4));
    CHECK_EQ(s_cuts.size(), std::size_t(4));
}

TEST(SpellScriptHooks_AProcContextCutsItsOwnersCooldownThroughHisCutSinkOnly)
{
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    SpellCooldownMgr cooldowns;
    SpellCooldowns const& stored = cooldowns.GetSpellCooldownMap();
    time_t const end = time(NULL) + 45;
    cooldowns.AddSpellCooldown(kHookSpell, 0, end);
    s_cuts.clear();

    // With no cut sink, a unit that is not a player: nothing cut, nothing reported.
    OnProcContext bare(owner, NULL, HookSpell(), EFFECT_INDEX_0, AuraHandle(holder), NULL, 0, 0, 0, 0, ObjectGuid(),
                       0, NULL, cooldowns);
    CHECK(!bare.ShortenCooldown(kHookSpell, 5000));
    CHECK_EQ(int64(stored.at(kHookSpell).end), int64(end));

    // With one: the store's cut, and its report under the owner's guid.
    CooldownModifiedSink const sink = RecordCuts();
    OnProcContext ctx(owner, NULL, HookSpell(), EFFECT_INDEX_0, AuraHandle(holder), NULL, 0, 0, 0, 0, ObjectGuid(), 0,
                      NULL, cooldowns, &sink);
    CHECK(ctx.ShortenCooldown(kHookSpell, 5000));
    CHECK_EQ(int64(stored.at(kHookSpell).end), int64(end - 5));
    REQUIRE(s_cuts.size() == 1u);
    CHECK_EQ(s_cuts[0].spellId, kHookSpell);
    CHECK(s_cuts[0].owner == owner.GetObjectGuid());
    CHECK_EQ(s_cuts[0].deltaMs, int32(-5000));
    CHECK(!ctx.ShortenCooldown(kOtherSpell, 5000));
    CHECK_EQ(s_cuts.size(), std::size_t(1));
}

TEST(SpellScriptHooks_AProcContextCastsFromAnotherUnitAndLeavesItsOwnersCooldownsAlone)
{
    BareCreature owner;
    BareCreature from;
    BareCreature to;
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    SpellCooldownMgr cooldowns;
    OnProcContext ctx(owner, &to, HookSpell(), EFFECT_INDEX_0, AuraHandle(holder), NULL, 0, 0, 0, 0, ObjectGuid(), 0,
                      NULL, cooldowns);
    owner.SetUInt32Value(UNIT_FIELD_HEALTH, 700);
    from.SetUInt32Value(UNIT_FIELD_HEALTH, 800);
    to.SetUInt32Value(UNIT_FIELD_HEALTH, 900);

    // A cast of spell 0 and of an id the spell store lacks, with and without base points: the unit's own cast returns
    // on the store miss before it touches a map, so nothing is cast, the three units' fields are as they were, and no
    // cooldown is recorded.
    int32 const points[MAX_EFFECT_INDEX] = { 15, 0, 0 };
    ctx.CastTriggeredFrom(from, to, 0);
    ctx.CastTriggeredFrom(from, to, 94299);
    ctx.CastTriggeredFrom(from, from, 94299, points);
    CHECK_EQ(owner.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(700));
    CHECK_EQ(from.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(800));
    CHECK_EQ(to.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(900));
    CHECK(owner.Auras().GetSpellAuraHolderMap().empty());
    CHECK(from.Auras().GetSpellAuraHolderMap().empty());
    CHECK(to.Auras().GetSpellAuraHolderMap().empty());
    CHECK(cooldowns.GetSpellCooldownMap().empty());
    CHECK(!ctx.OnCooldown(94299));
}

TEST(SpellScriptHooks_AnAuraRemoveContextCastsFromAUnitWithAndWithoutBasePointsAndCastsNothingForAMissingSpell)
{
    BareCreature owner;
    BareCreature from;
    BareCreature to;
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    AuraRemoveContext ctx(owner, NULL, HookSpell(), AuraHandle(holder), AURA_REMOVE_BY_DISPEL);
    owner.SetUInt32Value(UNIT_FIELD_HEALTH, 700);
    from.SetUInt32Value(UNIT_FIELD_HEALTH, 800);
    to.SetUInt32Value(UNIT_FIELD_HEALTH, 900);

    // The cast with no points, then the same cast with points that keep one effect's own value (a zero) and give
    // another its own: the unit's cast returns on the store miss before it touches a map, so nothing is cast and the
    // three units' fields are as they were. This test cannot see the points reach a cast (the test store holds no
    // spell); scenario 1687 proves they do (Lava Flows' 65264 at 90 / 60 / 30 on the head, 10 on the master).
    int32 const points[MAX_EFFECT_INDEX] = { 90, 0, 0 };
    ctx.CastTriggeredFrom(from, to, 0);
    ctx.CastTriggeredFrom(from, to, 94299);
    ctx.CastTriggeredFrom(from, from, 94299, points);
    CHECK_EQ(owner.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(700));
    CHECK_EQ(from.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(800));
    CHECK_EQ(to.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(900));
    CHECK(owner.Auras().GetSpellAuraHolderMap().empty());
    CHECK(from.Auras().GetSpellAuraHolderMap().empty());
    CHECK(to.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_AnAuraApplyContextCastsFromAUnitByTheHoldersAuraAndCastsNothingForAMissingSpell)
{
    BareCreature from;
    BareCreature to;
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    AuraApplyContext ctx(to, &from, HookSpell(), AuraHandle(holder), true);
    from.SetUInt32Value(UNIT_FIELD_HEALTH, 800);
    to.SetUInt32Value(UNIT_FIELD_HEALTH, 900);

    // A cast of spell 0 and of an id the spell store lacks, by the aura at an effect the holder has none at (the
    // trigger is then NULL), with and without base points: the unit's own cast returns on the store miss before it
    // touches a map, so nothing is cast and both units' fields are as they were.
    int32 const points[MAX_EFFECT_INDEX] = { 15, 0, 0 };
    ctx.CastTriggeredByAura(from, to, 0, EFFECT_INDEX_0);
    ctx.CastTriggeredByAura(from, to, 94299, EFFECT_INDEX_0);
    ctx.CastTriggeredByAura(from, from, 94299, EFFECT_INDEX_2, points);
    CHECK_EQ(from.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(800));
    CHECK_EQ(to.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(900));
    CHECK(from.Auras().GetSpellAuraHolderMap().empty());
    CHECK(to.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_APeriodicTickContextWithNoAuraOrNoCasterCastsNothingByTheAura)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    uint32 tick = 100;
    caster.SetUInt32Value(UNIT_FIELD_HEALTH, 700);
    target.SetUInt32Value(UNIT_FIELD_HEALTH, 900);
    int32 const points[MAX_EFFECT_INDEX] = { 15, 0, 0 };

    // Built the tests' way, with no aura: the caster casts nothing, with or without base points, and the tick's
    // amount and both units stay as they are.
    PeriodicTickContext noAura(target, &caster, spell, EFFECT_INDEX_2, AuraHandle(holder), tick, true);
    noAura.CastTriggeredByAura(target, 94299);
    noAura.CastTriggeredByAura(caster, 94299, points);
    CHECK_EQ(tick, uint32(100));
    CHECK_EQ(caster.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(700));
    CHECK_EQ(target.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(900));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // An aura whose caster cannot be found casts nothing either.
    PeriodicTickContext orphan(target, NULL, spell, EFFECT_INDEX_2, AuraHandle(holder), tick, true);
    orphan.CastTriggeredByAura(target, 94299);
    CHECK_EQ(tick, uint32(100));
    CHECK_EQ(target.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(900));
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_TheAuraHandleReadsTheHoldersFields)
{
    static unsigned char const fills[] = { 0x00, 0xA5 };
    for (unsigned char fill : fills)
    {
        HolderStorage storage;
        SpellAuraHolder& holder = HolderFilledWith(storage, fill);
        ObjectGuid const caster(HIGHGUID_UNIT, uint32(2961), uint32(400375));
        holder.SetAuraCharges(3, false);
        holder.SetRemoveMode(AURA_REMOVE_BY_EXPIRE);
        holder.SetAuraDuration(4500);
        holder.SetCasterGuid(caster);
        holder.ScriptWord(EFFECT_INDEX_0) = -1;
        holder.ScriptWord(EFFECT_INDEX_1) = 2;
        holder.ScriptWord(EFFECT_INDEX_2) = 0;

        AuraHandle handle(holder);
        CHECK_EQ(handle.Charges(), uint32(3));
        CHECK_EQ(int(handle.RemoveMode()), int(AURA_REMOVE_BY_EXPIRE));
        CHECK_EQ(handle.Duration(), 4500);
        CHECK(handle.CasterGuid() == caster);
        CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_0), -1);
        CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_1), 2);
        CHECK_EQ(handle.ScriptWord(EFFECT_INDEX_2), 0);

        // The word is the holder's: a write through the handle is read back from the holder.
        handle.ScriptWord(EFFECT_INDEX_2) = 77;
        CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_2), 77);
        CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_1), 2);
    }
}

TEST(SpellScriptHooks_TheAuraHandleCutsAHoldersTimeAndItsWholeDurationTogether)
{
    // A holder of no unit (its target pointer 0), so the update sent with the cut reaches no client: 15 s whole, 12 s
    // left, its durations sent.
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    holder.SetAuraMaxDuration(15000);
    holder.SetAuraDuration(12000);
    CHECK((holder.GetAuraFlags() & AFLAG_DURATION) != 0);
    AuraHandle handle(holder);

    // 4 s off: 8 s left, and 8 s its whole duration.
    handle.Shorten(4000);
    CHECK_EQ(holder.GetAuraDuration(), int32(8000));
    CHECK_EQ(holder.GetAuraMaxDuration(), int32(8000));

    // Nothing off, or a negative cut: as it was.
    handle.Shorten(0);
    handle.Shorten(-4000);
    CHECK_EQ(holder.GetAuraDuration(), int32(8000));
    CHECK_EQ(holder.GetAuraMaxDuration(), int32(8000));

    // More than is left: no time left and none whole, its durations still sent, so its unit expires it.
    handle.Shorten(10000);
    CHECK_EQ(holder.GetAuraDuration(), int32(0));
    CHECK_EQ(holder.GetAuraMaxDuration(), int32(0));
    CHECK((holder.GetAuraFlags() & AFLAG_DURATION) != 0);
    CHECK(!holder.IsPermanent());

    // A holder that does not run out keeps its time.
    HolderStorage lasting;
    SpellAuraHolder& permanent = HolderFilledWith(lasting, 0);
    permanent.SetAuraMaxDuration(-1);
    permanent.SetAuraDuration(-1);
    AuraHandle(permanent).Shorten(4000);
    CHECK_EQ(permanent.GetAuraDuration(), int32(-1));
    CHECK_EQ(permanent.GetAuraMaxDuration(), int32(-1));
}

TEST(SpellScriptHooks_TheAuraHandleReadsTheWholeDurationAndMinusOneForAHolderThatDoesNotRunOut)
{
    // A holder of no unit: 15 s whole, 4.5 s left. The whole duration is the holder's maximum, which the time left runs
    // down from and a carry or a prolonging may move.
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    holder.SetAuraMaxDuration(15000);
    holder.SetAuraDuration(4500);
    AuraHandle handle(holder);
    CHECK_EQ(handle.MaxDuration(), 15000);
    CHECK_EQ(handle.Duration(), 4500);
    holder.SetAuraDuration(0);
    CHECK_EQ(handle.MaxDuration(), 15000);
    holder.SetAuraMaxDuration(21000);
    CHECK_EQ(handle.MaxDuration(), 21000);

    // A holder that does not run out holds -1, as its time left is.
    HolderStorage lasting;
    SpellAuraHolder& permanent = HolderFilledWith(lasting, 0);
    permanent.SetAuraMaxDuration(-1);
    permanent.SetAuraDuration(-1);
    AuraHandle passive(permanent);
    CHECK_EQ(passive.MaxDuration(), -1);
    CHECK_EQ(passive.Duration(), -1);
}

TEST(SpellScriptHooks_TheAuraHandleAddsTimeToAHolderUpToItsWholeDurationAndSendsIt)
{
    // A holder of no unit (its target pointer 0), so the update sent with the addition reaches no client: 15 s whole,
    // 4 s left.
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    holder.SetAuraMaxDuration(15000);
    holder.SetAuraDuration(4000);
    AuraHandle handle(holder);

    // 6 s on: 10 s left, the whole duration as it was.
    handle.Prolong(6000);
    CHECK_EQ(holder.GetAuraDuration(), int32(10000));
    CHECK_EQ(holder.GetAuraMaxDuration(), int32(15000));

    // Nothing for 0 or for a negative amount.
    handle.Prolong(0);
    handle.Prolong(-6000);
    CHECK_EQ(holder.GetAuraDuration(), int32(10000));

    // More than the room to the whole duration: held to the whole duration, however much is asked.
    handle.Prolong(6000);
    CHECK_EQ(holder.GetAuraDuration(), int32(15000));
    handle.Prolong(6000);
    CHECK_EQ(holder.GetAuraDuration(), int32(15000));
    holder.SetAuraDuration(14000);
    handle.Prolong(0x7FFFFFFF);
    CHECK_EQ(holder.GetAuraDuration(), int32(15000));
    CHECK_EQ(holder.GetAuraMaxDuration(), int32(15000));

    // A holder that does not run out keeps its time.
    HolderStorage lasting;
    SpellAuraHolder& permanent = HolderFilledWith(lasting, 0);
    permanent.SetAuraMaxDuration(-1);
    permanent.SetAuraDuration(-1);
    AuraHandle(permanent).Prolong(6000);
    CHECK_EQ(permanent.GetAuraDuration(), int32(-1));
    CHECK_EQ(permanent.GetAuraMaxDuration(), int32(-1));
}

namespace
{
    const uint32 kRefreshedDotSpell = 94241;    // a damage over time of 18 s with a tick every 3 s, as Corruption is
    const uint32 kStaticDotSpell = 94242;       // 15 s of periodic damage with no period: nothing ticks
    const uint32 kSpellPowerSpell = 94243;      // +300 damage done at every school
    const uint32 kHastedDotSpell = 94244;       // the same damage over time, its period and duration cut by haste
    const uint32 kProlongedDotSpell = 94247;    // a damage over time of 15 s with a tick every 3 s, as Immolate is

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

    // Puts the damage over time `spellId` into the stores once, of the Shadow school (so that a spell power aura of every
    // school reaches it), a period of `period` ms and a duration of `duration` ms.
    SpellEntry const* StoreShadowDot(StoredDot& rows, uint32 spellId, uint32 period, int32 duration)
    {
        SpellEntry const* spell = StoreDot(rows, spellId, period, duration, false);
        rows.spell.Entry().SchoolMask = SPELL_SCHOOL_MASK_SHADOW;
        return spell;
    }

    // A holder of `spell` that `unit` cast at itself, made as UnitAuras::AddSpellAuraHolder is handed one (its constructor
    // with no caster, an aura of 500 a tick at effect 0) and an applied one is (the aura periodic), with `timeToTick`
    // ms to the next tick.
    SpellAuraHolder* PeriodicHolder(SpellEntry const* spell, Unit& unit, int32 timeToTick)
    {
        SpellAuraHolder* holder = DotHolder(spell, unit, unit.GetObjectGuid(), 500);
        Aura* dot = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);
        dot->SetPeriodic(true);
        dot->CarryTickTimer(timeToTick);
        return holder;
    }
}

TEST(SpellScriptHooks_TheAuraHandleRefreshesAHolderToItsWholeDurationPlusTheDueTickAndKeepsThatTick)
{
    // A damage over time of 18 s and 3 s a tick, 12 s left, 2 s to its next tick, cast by the unit it is on: refreshed,
    // it lasts the whole duration a new holder of the spell gets for him now (18 s) after the tick that is due, so its
    // time left and its whole duration are both 20 s, and the tick stays 2 s away.
    static StoredDot rows;
    SpellEntry const* spell = StoreShadowDot(rows, kRefreshedDotSpell, 3000, 18000);
    SpellPowerCaster unit;
    SpellAuraHolder* holder = PeriodicHolder(spell, unit, 2000);
    holder->SetAuraDuration(12000);
    Aura* dot = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);
    CHECK(dot != NULL);
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(18000));

    SpellAuraHolder fresh(spell, &unit, &unit, NULL, NULL);
    CHECK_EQ(fresh.GetAuraMaxDuration(), int32(18000));

    AuraHandle handle(*holder);
    handle.Refresh();
    CHECK_EQ(holder->GetAuraMaxDuration(), fresh.GetAuraMaxDuration() + 2000);
    CHECK_EQ(holder->GetAuraDuration(), holder->GetAuraMaxDuration());
    CHECK_EQ(dot->GetPeriodicTimer(), int32(2000));
    CHECK_EQ(handle.Period(EFFECT_INDEX_0), 3000);
    CHECK_EQ(dot->GetAuraMaxTicks(), uint32(7));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), 500);

    // Again at once: the duration is the whole one and the due tick again, not the last maximum and the tick over it.
    handle.Refresh();
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(20000));
    CHECK_EQ(holder->GetAuraDuration(), int32(20000));

    // A tick later, 0.5 s from the next one with 10 s left: it is again the whole duration and the 0.5 s, whatever the
    // maximum was before.
    dot->CarryTickTimer(500);
    holder->SetAuraDuration(10000);
    handle.Refresh();
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(18500));
    CHECK_EQ(holder->GetAuraDuration(), int32(18500));
    CHECK_EQ(dot->GetPeriodicTimer(), int32(500));

    // A timer past the aura's own period carries nothing, as the engine's carry leaves it: the whole duration alone.
    dot->CarryTickTimer(4000);
    handle.Refresh();
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(18000));
    CHECK_EQ(holder->GetAuraDuration(), int32(18000));
    delete holder;
}

namespace
{
    // A periodic damage holder of `kProlongedDotSpell` (15 s whole, 3 s a tick) that `unit` cast at itself, `left` ms
    // left and `timeToTick` ms to its next tick.
    SpellAuraHolder* ProlongedHolder(StoredDot& rows, Unit& unit, int32 left, int32 timeToTick)
    {
        SpellEntry const* spell = StoreShadowDot(rows, kProlongedDotSpell, 3000, 15000);
        SpellAuraHolder* holder = PeriodicHolder(spell, unit, timeToTick);
        holder->SetAuraDuration(left);
        return holder;
    }
}

TEST(SpellScriptHooks_TheAuraHandleProlongsUpToTheWholeDurationPlusTheTimeToTheNextTick)
{
    // 15 s whole, 3 s a tick, cast by the unit it is on: 13.8 s left with 1.8 s to the next tick, six seconds on. The
    // limit is the whole duration plus the time to the tick, 16.8 s, so the time left and the maximum are both 16.8 s;
    // the amount and the period are kept.
    static StoredDot rows;
    SpellPowerCaster unit;
    SpellAuraHolder* holder = ProlongedHolder(rows, unit, 13800, 1800);
    Aura* dot = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);
    CHECK(dot != NULL);
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(15000));
    AuraHandle handle(*holder);
    handle.Prolong(6000);
    CHECK_EQ(holder->GetAuraDuration(), int32(16800));
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(16800));
    CHECK_EQ(dot->GetPeriodicTimer(), int32(1800));
    CHECK_EQ(handle.Period(EFFECT_INDEX_0), 3000);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), 500);

    // Again at once: nothing more, the limit is reached.
    handle.Prolong(6000);
    CHECK_EQ(holder->GetAuraDuration(), int32(16800));
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(16800));
    delete holder;
}

TEST(SpellScriptHooks_TheAuraHandleProlongsByTheWholeAmountWhileTheLimitIsFarAndNeverShrinksTheMaximum)
{
    // 5 s left: six seconds on is 11 s, well under the limit (15 s plus the time to the tick, less 5 s), the maximum as
    // it was.
    static StoredDot rows;
    SpellPowerCaster unit;
    SpellAuraHolder* holder = ProlongedHolder(rows, unit, 5000, 1000);
    AuraHandle handle(*holder);
    handle.Prolong(6000);
    CHECK_EQ(holder->GetAuraDuration(), int32(11000));
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(15000));

    // 0 and a negative amount add nothing.
    handle.Prolong(0);
    handle.Prolong(-6000);
    CHECK_EQ(holder->GetAuraDuration(), int32(11000));

    // A maximum already past the limit stays: 20 s kept, 9 s left, a tick 1 s away, +6 s is 15 s, the maximum kept.
    holder->SetAuraMaxDuration(20000);
    holder->SetAuraDuration(9000);
    handle.Prolong(6000);
    CHECK_EQ(holder->GetAuraDuration(), int32(15000));
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(20000));
    delete holder;
}

TEST(SpellScriptHooks_TheAuraHandleRefreshesAtTheHasteAndTheSpellPowerOfTheCastersNow)
{
    // The holder is made at no haste and no spell power: 18 s, a tick every 3 s, the aura's amount 500 before the
    // done-side step and 600 after it (as if made at 100 spell power). Its caster now has 20% haste (a cast haste of
    // 0.8) and 300 spell power: a new holder of the spell for him lasts 19.2 s (eight hasted periods of 2.4 s), ticks
    // every 2.4 s and deals 500 + 300 a tick; the refresh makes the holder that, after the tick that is due.
    static StoredDot rows;
    SpellEntry const* spell = StoreShadowDot(rows, kHastedDotSpell, 3000, 18000);
    rows.spell.Entry().AttributesExE |= SPELL_ATTR_EX5_HASTE_AFFECTS_PERIODIC;
    static StoredClassScript powerRows;
    SpellEntry const* power = StoreTakenAura(powerRows, kSpellPowerSpell, 300, SPELL_SCHOOL_MASK_ALL, SPELL_AURA_MOD_DAMAGE_DONE);

    SpellPowerCaster unit;
    SpellAuraHolder* holder = PeriodicHolder(spell, unit, 2000);
    Aura* dot = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);
    dot->GetModifier()->m_amount = 600;
    dot->SetTickAmountBeforeDone(500);
    AuraHandle handle(*holder);
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(18000));
    CHECK_EQ(handle.Period(EFFECT_INDEX_0), 3000);

    unit.SetFloatValue(UNIT_MOD_CAST_HASTE, 0.8f);
    unit.Hold(power);
    SpellAuraHolder fresh(spell, &unit, &unit, NULL, NULL);
    CHECK_EQ(fresh.GetAuraMaxDuration(), Spells::HastedDuration(18000, Spells::HastedPeriod(3000, 0.8f)));
    CHECK_EQ(fresh.GetAuraMaxDuration(), int32(19200));
    holder->SetAuraMaxDuration(24000);
    handle.RestartDuration();       // the duration alone: a longer maximum goes, the period and the amount stay
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(21200));
    CHECK_EQ(holder->GetAuraDuration(), int32(21200));
    CHECK_EQ(handle.Period(EFFECT_INDEX_0), 3000);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), 600);
    handle.Refresh();
    CHECK_EQ(holder->GetAuraMaxDuration(), fresh.GetAuraMaxDuration() + 2000);
    CHECK_EQ(holder->GetAuraDuration(), holder->GetAuraMaxDuration());
    CHECK_EQ(handle.Period(EFFECT_INDEX_0), 2400);
    CHECK_EQ(dot->GetPeriodicTimer(), int32(2000));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), 800);
    CHECK_EQ(dot->GetTickAmountBeforeDone(), int32(500));

    // Refreshed again with the spell power gone and no haste: what a fresh holder gives, 18 s and a period of 3 s, with
    // an amount of 500.
    unit.Drop();
    unit.SetFloatValue(UNIT_MOD_CAST_HASTE, 0.0f);
    handle.Refresh();
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(20000));
    CHECK_EQ(handle.Period(EFFECT_INDEX_0), 3000);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), 500);
    CHECK_EQ(dot->GetTickAmountBeforeDone(), int32(500));
    delete holder;
}

TEST(SpellScriptHooks_TheAuraHandleRefreshesAHolderWithNoPeriodicAuraToItsWholeDurationAlone)
{
    // A holder of 15 s whose one aura has no period, 9 s whole and 4 s left (a maximum a carry or a modifier had cut):
    // its whole duration is the spell's for its caster now, 15 s, with no tick to add.
    static StoredDot rows;
    SpellEntry const* spell = StoreShadowDot(rows, kStaticDotSpell, 0, 15000);
    BareCreature unit;
    SpellAuraHolder* holder = PeriodicHolder(spell, unit, 0);
    holder->SetAuraMaxDuration(9000);
    holder->SetAuraDuration(4000);
    AuraHandle handle(*holder);
    CHECK_EQ(handle.Period(EFFECT_INDEX_0), 0);

    handle.Refresh();
    CHECK_EQ(holder->GetAuraMaxDuration(), int32(15000));
    CHECK_EQ(holder->GetAuraDuration(), int32(15000));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), 500);
    delete holder;
}

TEST(SpellScriptHooks_TheAuraHandleRefreshesNothingForAHolderThatDoesNotRunOut)
{
    // A holder of no unit (its target pointer 0) whose time left is -1: untouched, and nothing read of its spell, its
    // caster or its target.
    HolderStorage storage;
    SpellAuraHolder& unending = HolderFilledWith(storage, 0);
    unending.SetAuraMaxDuration(-1);
    unending.SetAuraDuration(-1);
    AuraHandle(unending).Refresh();
    CHECK_EQ(unending.GetAuraDuration(), int32(-1));
    CHECK_EQ(unending.GetAuraMaxDuration(), int32(-1));

    // A holder marked permanent with a time left of its own: the same.
    HolderStorage lasting;
    SpellAuraHolder& marked = HolderFilledWith(lasting, 0);
    marked.SetAuraMaxDuration(9000);
    marked.SetAuraDuration(4000);
    marked.SetPermanent(true);
    AuraHandle(marked).Refresh();
    CHECK_EQ(marked.GetAuraDuration(), int32(4000));
    CHECK_EQ(marked.GetAuraMaxDuration(), int32(9000));
}

TEST(SpellScriptHooks_AnAuraRemoveContextFindsNoEnemyAroundAUnitInNoWorldOrForAnAuraWhoseCasterIsLost)
{
    BareCreature owner;
    BareCreature caster;
    BareCreature center;
    SpellEntry const& spell = HookSpell();
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);

    // The aura's caster is found and the unit around which to look is in no world: the list is emptied and nothing is
    // added, as the after-hit context's is.
    AuraRemoveContext found(owner, &caster, spell, AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    std::list<Unit*> around;
    around.push_back(&owner);
    found.EnemiesAround(center, 15.0f, around);
    CHECK(around.empty());

    // The aura's caster cannot be found: no area spell of his, so the list is emptied and the unit is not looked at.
    AuraRemoveContext orphan(owner, NULL, spell, AuraHandle(holder), AURA_REMOVE_BY_DEFAULT);
    around.push_back(&owner);
    around.push_back(&caster);
    orphan.EnemiesAround(center, 15.0f, around);
    CHECK(around.empty());

    // The context reads the lists and casts nothing: the owner holds no aura.
    CHECK(owner.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_TheAuraHandleReadsTheTicksOfAnEffectAndZeroForOneWithNoAura)
{
    // A holder of a damage over time of two effects (a periodic damage aura at effect 0, a dummy at effect 1) on a bare
    // creature, 12 s whole with a tick every 2 s, loaded as saved with 8 s left: its first tick comes after one
    // period, so the six ticks of the whole duration have made two.
    static StoredDot rows;
    SpellEntry const* spell = StoreDot(rows, kDotSpell, 2000, 12000, true);
    BareCreature target;
    ObjectGuid const caster(HIGHGUID_UNIT, uint32(2961), uint32(400378));
    SpellAuraHolder* holder = DotHolder(spell, target, caster, 500);
    holder->SetAuraMaxDuration(12000);
    holder->SetAuraDuration(8000);
    Aura* dot = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);
    CHECK(dot != NULL);
    AuraHandle handle(*holder);

    // Made, it has made no tick: the first tick reads 1.
    CHECK_EQ(handle.Ticks(EFFECT_INDEX_0), uint32(0));
    dot->SetLoadedState(500, 2000);
    CHECK_EQ(dot->GetAuraTicks(), uint32(2));
    CHECK_EQ(handle.Ticks(EFFECT_INDEX_0), uint32(2));
    CHECK_EQ(handle.Ticks(EFFECT_INDEX_0), dot->GetAuraTicks());

    // An effect with no aura reads 0.
    CHECK_EQ(handle.Ticks(EFFECT_INDEX_2), uint32(0));
    delete holder;
}

TEST(SpellScriptHooks_TheAuraHandleTakesOneEffectOffItsHolderButNeverTheLast)
{
    // A holder of three auras of 7 made for a bare creature that does not hold it, as at the aura-apply hook's call
    // before the add: the handle takes the aura at effect 0 out of the holder alone, with its effect bit, and leaves
    // the other two as they were.
    static StoredAuras rows;
    SpellEntry const* spell = StoreAuras(rows, kThreeAuraSpell, MAX_EFFECT_INDEX, 7);
    BareCreature target;
    SpellAuraHolder* holder = AuraHolder(spell, target);
    uint32 const effectBits = AFLAG_EFF_INDEX_0 | AFLAG_EFF_INDEX_1 | AFLAG_EFF_INDEX_2;
    AuraHandle handle(*holder);
    CHECK_EQ(uint32(holder->GetAuraFlags()) & effectBits, effectBits);

    handle.RemoveEffect(EFFECT_INDEX_0);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_0) == NULL);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_1) != NULL);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_2) != NULL);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(0));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_1), int32(7));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_2), int32(7));
    CHECK_EQ(uint32(holder->GetAuraFlags()) & effectBits, uint32(AFLAG_EFF_INDEX_1 | AFLAG_EFF_INDEX_2));

    // An effect the holder no longer has changes nothing.
    handle.RemoveEffect(EFFECT_INDEX_0);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_1) != NULL);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_2) != NULL);

    // Its last aura stays: the holder is never left empty by the handle.
    handle.RemoveEffect(EFFECT_INDEX_1);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_1) == NULL);
    handle.RemoveEffect(EFFECT_INDEX_2);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_2) != NULL);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_2), int32(7));
    CHECK_EQ(uint32(holder->GetAuraFlags()) & effectBits, uint32(AFLAG_EFF_INDEX_2));
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    delete holder;
}

TEST(SpellScriptHooks_TheAuraHandleTakesAnEffectOffAHolderItsTargetHolds)
{
    // The same holder held in the bare creature's holder map: the aura at effect 0 comes off the target through the
    // unit's removal of one aura and out of the holder, with its effect bit; the other two and the holder stay.
    static StoredAuras rows;
    SpellEntry const* spell = StoreAuras(rows, kThreeAuraSpell, MAX_EFFECT_INDEX, 7);
    BareCreature target;
    SpellAuraHolder* holder = AuraHolder(spell, target);
    target.HoldAura(kThreeAuraSpell, *holder);
    uint32 const effectBits = AFLAG_EFF_INDEX_0 | AFLAG_EFF_INDEX_1 | AFLAG_EFF_INDEX_2;
    AuraHandle handle(*holder);

    handle.RemoveEffect(EFFECT_INDEX_0);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_0) == NULL);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_1) != NULL);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_2) != NULL);
    CHECK_EQ(uint32(holder->GetAuraFlags()) & effectBits, uint32(AFLAG_EFF_INDEX_1 | AFLAG_EFF_INDEX_2));
    CHECK(target.Auras().GetSpellAuraHolder(kThreeAuraSpell) == holder);
    delete holder;
}

TEST(SpellScriptHooks_TheAuraHandleReadsTheTickPeriodOfAnEffectAndZeroForOneThatDoesNotTick)
{
    // A holder of three auras whose spell gives them periods of 3000, 0 (no tick) and 2500 ms.
    static StoredAuras rows;
    SpellEntry const* spell = StoreAuras(rows, kThreeAuraSpell, MAX_EFFECT_INDEX, 7);
    rows.spell.effect.EffectAuraPeriod = 3000;
    rows.more[0].EffectAuraPeriod = 0;
    rows.more[1].EffectAuraPeriod = 2500;
    BareCreature target;
    SpellAuraHolder* holder = AuraHolder(spell, target);
    AuraHandle handle(*holder);
    CHECK_EQ(handle.Period(EFFECT_INDEX_0), 3000);
    CHECK_EQ(handle.Period(EFFECT_INDEX_1), 0);
    CHECK_EQ(handle.Period(EFFECT_INDEX_2), 2500);

    // It is the period the aura ticks at, its caster's haste in it, and not the spell's data: an aura made to tick
    // every 2667 ms reads 2667, and the data is as it was.
    holder->GetAuraByEffectIndex(EFFECT_INDEX_0)->GetModifier()->periodictime = 2667;
    CHECK_EQ(handle.Period(EFFECT_INDEX_0), 2667);
    CHECK_EQ(rows.spell.effect.EffectAuraPeriod, uint32(3000));
    CHECK_EQ(handle.Period(EFFECT_INDEX_2), 2500);

    // An effect the holder has no aura at reads 0, as one that does not tick does.
    handle.RemoveEffect(EFFECT_INDEX_2);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_2) == NULL);
    CHECK_EQ(handle.Period(EFFECT_INDEX_2), 0);
    CHECK_EQ(handle.Period(EFFECT_INDEX_0), 2667);
    delete holder;
}

TEST(SpellScriptHooks_TheAuraHandleSetsTheStacksAsAStackChangeDoes)
{
    // A holder of one aura of -40 on a bare creature that is its caster: two stacks make the amount -80, one stack
    // -40 again, each recomputed from the aura's base points; 0 stacks changes nothing.
    static StoredAuras rows;
    SpellEntry const* spell = StoreAuras(rows, kStackedAuraSpell, 1, -40);
    BareCreature target;
    SpellAuraHolder* holder = AuraHolder(spell, target);
    AuraHandle handle(*holder);
    CHECK_EQ(handle.Stacks(), uint32(1));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(-40));

    handle.SetStacks(2);
    CHECK_EQ(handle.Stacks(), uint32(2));
    CHECK_EQ(holder->GetStackAmount(), uint32(2));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(-80));

    handle.SetStacks(1);
    CHECK_EQ(handle.Stacks(), uint32(1));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(-40));

    handle.SetStacks(0);
    CHECK_EQ(handle.Stacks(), uint32(1));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(-40));

    // The amount written through the handle is the aura's; an effect the holder has no aura at takes nothing.
    handle.SetAmount(EFFECT_INDEX_0, -25);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(-25));
    handle.SetAmount(EFFECT_INDEX_1, 9);
    CHECK_EQ(handle.Amount(EFFECT_INDEX_1), int32(0));
    delete holder;
}

TEST(SpellScriptHooks_AStackCapHoldsAReapplicationAtTheCapAndRefreshesTheHolder)
{
    // A holder of one aura of -40 on a bare creature that is its caster, of a spell whose aura options allow three
    // stacks, with 4000 ms of its 9000 left.
    static StoredAuras rows;
    static SpellAuraOptionsEntry options;
    SpellEntry const* spell = StoreAuras(rows, kCappedAuraSpell, 1, -40);
    options = SpellAuraOptionsEntry();
    options.CumulativeAura = 3;
    sSpellAuraOptionsStore.SetEntry(kCappedAuraOptions, &options);
    rows.spell.Entry().AuraOptionsID = kCappedAuraOptions;
    CHECK_EQ(spell->GetStackAmount(), uint32(3));
    BareCreature target;
    SpellAuraHolder* holder = AuraHolder(spell, target);
    holder->SetAuraMaxDuration(9000);
    holder->SetAuraDuration(4000);
    AuraHandle handle(*holder);
    CHECK_EQ(holder->GetStackCap(), uint32(0));

    // Capped at one: a stack added to its one leaves one and the amount, refreshes its time and keeps the holder.
    handle.CapStacks(1);
    CHECK_EQ(holder->GetStackCap(), uint32(1));
    CHECK(!holder->ModStackAmount(1));
    CHECK_EQ(handle.Stacks(), uint32(1));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(-40));
    CHECK_EQ(handle.Duration(), int32(9000));

    // The cap given back: the spell's three. Two stacks make -80, three -120, and a fourth stays at three.
    handle.CapStacks(0);
    CHECK_EQ(holder->GetStackCap(), uint32(0));
    CHECK(!holder->ModStackAmount(1));
    CHECK_EQ(handle.Stacks(), uint32(2));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(-80));
    CHECK(!holder->ModStackAmount(1));
    CHECK(!holder->ModStackAmount(1));
    CHECK_EQ(handle.Stacks(), uint32(3));
    CHECK_EQ(handle.Amount(EFFECT_INDEX_0), int32(-120));
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    delete holder;
}

TEST(SpellScriptHooks_AHolderIsMadeWithItsScriptWordsAtZero)
{
    // The holder is made in storage whose every byte is 0xA5, so a word reads zero only when the constructor wrote it.
    BareCreature target;
    HolderStorage storage;
    HolderFilledWith(storage, 0xA5);
    SpellAuraHolder* fresh = new (storage.bytes) SpellAuraHolder(StoredHolderSpell(), &target, NULL, NULL, NULL);
    CHECK_EQ(fresh->ScriptWord(EFFECT_INDEX_0), 0);
    CHECK_EQ(fresh->ScriptWord(EFFECT_INDEX_1), 0);
    CHECK_EQ(fresh->ScriptWord(EFFECT_INDEX_2), 0);

    fresh->ScriptWord(EFFECT_INDEX_1) = 2;
    CHECK_EQ(fresh->ScriptWord(EFFECT_INDEX_0), 0);
    CHECK_EQ(fresh->ScriptWord(EFFECT_INDEX_1), 2);
    CHECK_EQ(fresh->ScriptWord(EFFECT_INDEX_2), 0);
    fresh->~SpellAuraHolder();
}

TEST(SpellScriptHooks_FindPeriodicDamageReadsTheCastersPeriodicDamageEffectsOnAUnit)
{
    // Two DoTs: one ticking every 3000 ms for 12 s with a dummy aura at effect 1, one every 2000 ms for 4 s. The mage
    // holds both on the target and another caster the first.
    static StoredDot dotRows;
    static StoredDot otherRows;
    SpellEntry const* dot = StoreDot(dotRows, kDotSpell, 3000, 12000, true);
    SpellEntry const* other = StoreDot(otherRows, kOtherDotSpell, 2000, 4000, false);
    BareCreature target;
    ObjectGuid const mage(HIGHGUID_UNIT, uint32(2961), uint32(400376));
    ObjectGuid const otherCaster(HIGHGUID_UNIT, uint32(2961), uint32(400377));
    SpellAuraHolder* mine = DotHolder(dot, target, mage, 500);
    SpellAuraHolder* theirs = DotHolder(dot, target, otherCaster, 900);
    SpellAuraHolder* mineToo = DotHolder(other, target, mage, 2000);
    mineToo->GetAuraByEffectIndex(EFFECT_INDEX_0)->GetModifier()->periodictime = 1600;
    target.HoldAura(kDotSpell, *mine);
    target.HoldAura(kDotSpell, *theirs);
    target.HoldAura(kOtherDotSpell, *mineToo);

    // The mage's, in the order of the ids asked for: the other caster's holder, the dummy effect and the id the unit
    // does not hold give nothing. Each tick, period and time left is the aura's and the holder's; the ticks left are
    // the aura's count over the holder's duration, none dealt yet.
    uint32 const asked[] = { kOtherDotSpell, kNotHeldSpell, kDotSpell };
    std::vector<PeriodicDamageView> found(1);
    CHECK_EQ(FindPeriodicDamage(target, mage, asked, 3, found), std::size_t(2));
    CHECK_EQ(found.size(), std::size_t(2));
    if (found.size() == 2)
    {
        CHECK_EQ(found[0].spellId, kOtherDotSpell);
        CHECK_EQ(int(found[0].effIndex), int(EFFECT_INDEX_0));
        CHECK_EQ(found[0].amount, int32(2000));
        CHECK_EQ(found[0].periodMs, uint32(1600));
        CHECK_EQ(found[0].remainingMs, int32(4000));
        CHECK_EQ(found[0].remainingTicks, uint32(2));
        CHECK_EQ(found[0].amountBeforeDone, int32(2000));
        CHECK_EQ(found[0].stacks, uint32(1));
        CHECK_EQ(found[0].basePeriodMs, uint32(2000));
        CHECK_EQ(found[1].spellId, kDotSpell);
        CHECK_EQ(int(found[1].effIndex), int(EFFECT_INDEX_0));
        CHECK_EQ(found[1].amount, int32(500));
        CHECK_EQ(found[1].periodMs, uint32(3000));
        CHECK_EQ(found[1].remainingMs, int32(12000));
        CHECK_EQ(found[1].remainingTicks, uint32(4));
    }

    // The other caster's holder is his alone, and its time left is the holder's as it runs down.
    theirs->SetAuraDuration(7500);
    CHECK_EQ(FindPeriodicDamage(target, otherCaster, asked, 3, found), std::size_t(1));
    CHECK(found.size() == 1 && found[0].spellId == kDotSpell && found[0].amount == 900 && found[0].remainingMs == 7500);

    // A holder already removed from the unit, which waits in its map for deletion, gives nothing.
    mineToo->SetDeleted();
    CHECK_EQ(FindPeriodicDamage(target, mage, asked, 3, found), std::size_t(1));
    CHECK(found.size() == 1 && found[0].spellId == kDotSpell && found[0].amount == 500);

    // A caster with nothing on the unit, and a list of no ids: nothing, and `out` is cleared.
    CHECK_EQ(FindPeriodicDamage(target, ObjectGuid(), asked, 3, found), std::size_t(0));
    CHECK(found.empty());
    CHECK_EQ(FindPeriodicDamage(target, mage, asked + 2, 1, found), std::size_t(1));
    CHECK_EQ(FindPeriodicDamage(target, mage, asked, 0, found), std::size_t(0));
    CHECK(found.empty());

    delete mineToo;
    delete theirs;
    delete mine;
}

TEST(SpellScriptHooks_LowHealthDamageMultiplierReadsTheCastersClassScriptsAgainstTheVictimsHealth)
{
    StoreClassOptions();
    static StoredClassScript moltenFury1Rows;
    static StoredClassScript moltenFury2Rows;
    static StoredClassScript moltenFury3Rows;
    static StoredClassScript deathsEmbraceRows;
    static StoredClassScript otherScriptRows;
    SpellEntry const* moltenFury1 = StoreClassScript(moltenFury1Rows, kMoltenFury1, EFFECT_INDEX_0, 4919, 4, MoltenFuryMask(), kOptionsMage);
    SpellEntry const* moltenFury2 = StoreClassScript(moltenFury2Rows, kMoltenFury2, EFFECT_INDEX_0, 4920, 8, MoltenFuryMask(), kOptionsMage);
    SpellEntry const* moltenFury3 = StoreClassScript(moltenFury3Rows, kMoltenFury3, EFFECT_INDEX_0, 12368, 12, MoltenFuryMask(), kOptionsMage);
    SpellEntry const* deathsEmbrace = StoreClassScript(deathsEmbraceRows, kDeathsEmbrace3, EFFECT_INDEX_1, 6917, 12, DeathsEmbraceMask(),
                                                       kOptionsWarlock);
    SpellEntry const* otherScript = StoreClassScript(otherScriptRows, kOtherScript, EFFECT_INDEX_0, 4992, 20, MoltenFuryMask(), kOptionsMage);

    SpellRowStorage pyroblastStorage, igniteStorage, corruptionStorage;
    SpellEntry const& pyroblast = AskedRow(pyroblastStorage, kPyroblastRow, kOptionsPyroblast);
    SpellEntry const& ignite = AskedRow(igniteStorage, kIgniteRow, kOptionsIgnite);
    SpellEntry const& corruption = AskedRow(corruptionStorage, kCorruptionRow, kOptionsCorruption);

    BareCreature victim;
    ClassScriptCaster caster;

    // No class script: 1.0 at any health.
    SetHealthPct(victim, 30);
    CHECK(victim.Auras().HasAuraState(AURA_STATE_HEALTHLESS_35_PERCENT));
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, pyroblast), 1.0f));

    // Rank 3 on Pyroblast: 1.12 under 35%, 1.0 at 40%, and 1.12 again when the victim falls back under it.
    caster.Hold(moltenFury3, EFFECT_INDEX_0);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, pyroblast), 1.12f));
    SetHealthPct(victim, 40);
    CHECK(!victim.Auras().HasAuraState(AURA_STATE_HEALTHLESS_35_PERCENT));
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, pyroblast), 1.0f));
    SetHealthPct(victim, 34);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, pyroblast), 1.12f));

    // Ignite's row is outside Molten Fury's mask: 1.0 whatever the health.
    SetHealthPct(victim, 30);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, ignite), 1.0f));
    SetHealthPct(victim, 100);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, ignite), 1.0f));

    // Rank 1 alone: 1.04.
    caster.Drop();
    caster.Hold(moltenFury1, EFFECT_INDEX_0);
    SetHealthPct(victim, 30);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, pyroblast), 1.04f));

    // Two class scripts that affect the spell multiply: 1.08 x 1.12 = 1.2096.
    caster.Drop();
    caster.Hold(moltenFury2, EFFECT_INDEX_0);
    caster.Hold(moltenFury3, EFFECT_INDEX_0);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, pyroblast), 1.08f * 1.12f));

    // A class script of another id over the same mask gives nothing here.
    caster.Drop();
    caster.Hold(otherScript, EFFECT_INDEX_0);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, pyroblast), 1.0f));

    // Death's Embrace rank 3 (its effect 1, script 6917) is no script of this query: the warlock's own damage-done
    // rows read it at 25% (affliction/DeathsEmbrace.cpp), so the query gives its spells 1.0 at any health, while the
    // Molten Fury beside it is read as before.
    caster.Drop();
    caster.Hold(deathsEmbrace, EFFECT_INDEX_1);
    caster.Hold(moltenFury2, EFFECT_INDEX_0);
    SetHealthPct(victim, 30);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, corruption), 1.0f));
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, pyroblast), 1.08f));
    SetHealthPct(victim, 20);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, corruption), 1.0f));
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, pyroblast), 1.08f));
    SetHealthPct(victim, 40);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, corruption), 1.0f));
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, pyroblast), 1.0f));

    // A caster with Death's Embrace alone gets 1.0 for the warlock's spell under 35% as well.
    caster.Drop();
    caster.Hold(deathsEmbrace, EFFECT_INDEX_1);
    SetHealthPct(victim, 30);
    CHECK(Near(Spells::LowHealthDamageMultiplier(caster, victim, corruption), 1.0f));
}

TEST(SpellScriptHooks_RegisterRanksPutsOneBodyUnderEveryId)
{
    uint32 const ranks[] = { 11119, 11120, 12846 };
    SpellHandlerRegistry registry;
    CHECK_EQ(RegisterRanks<OnProcHook>(registry, ranks, &TestProcBody), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    for (uint32 id : ranks)
    {
        CHECK(registry.Find<OnProcHook>(id) == &TestProcBody);
    }

    // Taken keys keep their body; the count returned still names every id, so a boot's sum exceeds Count().
    CHECK_EQ(RegisterRanks<OnProcHook>(registry, ranks, &OtherProcBody), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    for (uint32 id : ranks)
    {
        CHECK(registry.Find<OnProcHook>(id) == &TestProcBody);
    }
}

TEST(SpellScriptHooks_RegisterScriptPutsOneBodyUnderOneId)
{
    SpellHandlerRegistry registry;
    CHECK(RegisterScript<OnProcHook>(registry, 11119, &TestProcBody));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(11119) == &TestProcBody);

    // A taken key keeps its body, and a NULL body is refused.
    CHECK(!RegisterScript<OnProcHook>(registry, 11119, &OtherProcBody));
    CHECK(!RegisterScript<OnProcHook>(registry, 11120, NULL));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(11119) == &TestProcBody);
}

TEST(SpellScriptHooks_CopyAuraHolderCopiesNothingFromAUnitThatHoldsNone)
{
    // A unit that holds no holder of the spell from the caster gives nothing to copy: false, and the other unit is left
    // without a holder.
    BareCreature from;
    BareCreature to;
    ObjectGuid const mage(HIGHGUID_UNIT, uint32(2961), uint32(400378));
    CHECK(!CopyAuraHolder(from, to, kStoredHolderSpell, mage));
    CHECK(to.Auras().GetSpellAuraHolder(kStoredHolderSpell, mage) == NULL);
    CHECK(to.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_CopyAuraHolderKeepsTheSourcesPeriodTickTimeAndAmount)
{
    // A DoT of 3000 ms for 12 s in the client's data, ticking every 2400 ms on the source as a hasted caster's would,
    // 1000 ms from its next tick with 7000 ms left, and no bonus (EX6). The empty guids make the source its own caster.
    static StoredDot rows;
    SpellEntry const* dot = StoreDot(rows, kCopiedDotSpell, 3000, 12000, false);
    rows.spell.Entry().AttributesExF = SPELL_ATTR_EX6_NO_DMG_MODS;
    BareCreature from;
    BareCreature to;
    ObjectGuid const caster;
    SpellAuraHolder* source = DotHolder(dot, from, caster, 500);
    Aura* sourceAura = source->GetAuraByEffectIndex(EFFECT_INDEX_0);
    sourceAura->SetPeriodic(true);
    sourceAura->GetModifier()->periodictime = 2400;
    sourceAura->CarryTickTimer(1000);
    source->SetAuraDuration(7000);
    from.HoldAura(kCopiedDotSpell, *source);

    // The copy ticks at the source's period, not the data's, from the source's time to its next tick, lasts the time
    // the source has left as its full duration, so it deals the source's three ticks left, and holds its amount.
    CHECK(CopyAuraHolder(from, to, kCopiedDotSpell, caster));
    SpellAuraHolder* copy = to.Auras().GetSpellAuraHolder(kCopiedDotSpell, caster);
    CHECK(copy != NULL);
    if (copy)
    {
        Aura* copied = copy->GetAuraByEffectIndex(EFFECT_INDEX_0);
        CHECK(copied != NULL);
        if (copied)
        {
            CHECK_EQ(copied->GetModifier()->periodictime, uint32(2400));
            CHECK_EQ(copied->GetPeriodicTimer(), int32(1000));
            CHECK_EQ(copied->GetModifier()->m_amount, int32(500));
            CHECK_EQ(copied->GetAuraMaxTicks(), uint32(3));
        }
        CHECK_EQ(copy->GetAuraDuration(), int32(7000));
        CHECK_EQ(copy->GetAuraMaxDuration(), int32(7000));

        // A second copy finds the caster's holder already there and changes nothing.
        CHECK(!CopyAuraHolder(from, to, kCopiedDotSpell, caster));
        CHECK_EQ(to.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
        to.Auras().RemoveSpellAuraHolder(copy);
    }
    CHECK(to.Auras().GetSpellAuraHolderMap().empty());
    CHECK(from.Auras().GetSpellAuraHolder(kCopiedDotSpell, caster) == source);
    delete source;
}

TEST(SpellScriptHooks_TheGameTableHoldsTheClassScriptsAndNoOtherHookRow)
{
    // Every row at a hook is a class script's (RegisterClassScripts: the mage's, the shared folder's (the haste
    // lockout and Vengeance), the priest's, shaman's, warlock's, warrior's, death knight's and druid's; the class
    // tests under spells/ name their ids and bodies) or one of the named rows of no class (SpellHandlerGolden): at each
    // hook the two hold as many rows as goldens/spell_handler_keys.txt lists there, and the game's table no other;
    // every key of theirs is a line of the golden and a key of the game's table.
    uint32 const hooks[] =
    {
        CheckCastHook::Key, SelectTargetsHook::Key, EffectValueHook::Key, DummyEffectHook::Key, AfterHitHook::Key,
        AuraAmountHook::Key, AuraApplyHook::Key, AuraRemoveHook::Key, PeriodicTickHook::Key, CheckProcHook::Key,
        OnProcHook::Key, DamageDoneHook::Key, CritChanceHook::Key, DummyAuraHook::Key, AfterCastHook::Key,
        LaunchHook::Key, CastStartHook::Key, PetDeathHook::Key, PreHitHook::Key, AbsorbHook::Key, DamageTakenHook::Key,
        AttackPowerHook::Key, PowerAmountHook::Key, PowerCostHook::Key, AuraExpireHook::Key,
    };
    SpellHandlerRegistry const& classes = SpellHandlerGolden::ClassScripts();
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 key : hooks)
    {
        std::size_t const ofNoClass = SpellHandlerGolden::RowsOfNoClassBeyond(classes, key);
        CHECK_EQ(classes.CountAt(key) + ofNoClass, SpellHandlerGolden::CountAt(key));
        CHECK_EQ(game.CountAt(key), classes.CountAt(key) + ofNoClass);
    }
    std::vector<std::pair<uint32, uint32> > const theirs = classes.Keys();
    std::vector<std::pair<uint32, uint32> > const all = game.Keys();
    CHECK(std::includes(all.begin(), all.end(), theirs.begin(), theirs.end()));
    for (std::pair<uint32, uint32> const& key : theirs)
    {
        CHECK(SpellHandlerGolden::Holds(key));
    }
    for (std::pair<uint32, uint32> const& key : SpellHandlerGolden::HookRowsOfNoClass())
    {
        CHECK(SpellHandlerGolden::Holds(key));
        CHECK(std::binary_search(all.begin(), all.end(), key));
    }
}

namespace
{
    const uint32 kSnareSpell = 94220;
    const uint32 kOtherSnareSpell = 94221;
    const uint32 kRootSpell = 94222;
    const uint32 kDispelSpell = 94223;
    const uint32 kMountSpell = 94224;
    const uint32 kSnareCategories = 94220;
    const uint32 kRootCategories = 94222;
    const uint32 kMountCategories = 94224;

    // SpellCategories.dbc rows: { Category, DefenseType, DispelType, Mechanic, PreventionType, StartRecoveryCategory }.
    SpellCategoriesEntry s_snareCategories = { 0, 0, 0, MECHANIC_SNARE, 0, 0 };
    SpellCategoriesEntry s_rootCategories = { 0, 0, 0, MECHANIC_ROOT, 0, 0 };
    SpellCategoriesEntry s_mountCategories = { 0, 0, 0, MECHANIC_MOUNT, 0, 0 };

    SpellRowStorage s_snareRow = {};
    SpellRowStorage s_otherSnareRow = {};
    SpellRowStorage s_rootRow = {};
    SpellRowStorage s_dispelRow = {};
    SpellRowStorage s_mountRow = {};

    // A Spell.dbc row with only its id and its SpellCategories row (none for 0), put into the spell store once, beside
    // the three SpellCategories rows.
    SpellEntry const* StoredMechanicSpell(SpellRowStorage& storage, uint32 spellId, uint32 categoriesId)
    {
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        if (row->ID != spellId)
        {
            sSpellCategoriesStore.SetEntry(kSnareCategories, &s_snareCategories);
            sSpellCategoriesStore.SetEntry(kRootCategories, &s_rootCategories);
            sSpellCategoriesStore.SetEntry(kMountCategories, &s_mountCategories);
            row->ID = spellId;
            row->CategoriesID = categoriesId;
            sSpellStore.SetEntry(spellId, row);
        }
        return row;
    }

    // A spell cast by `caster` whose dispel-mechanic effect reaches `target` with the value `value`, as
    // Spell::HandleEffects leaves its target and value before it runs the effect.
    class DispelCast : public Spell
    {
        public:
            DispelCast(Unit& caster, Unit& target, int32 value)
                : Spell(&caster, StoredMechanicSpell(s_dispelRow, kDispelSpell, 0), true)
            {
                unitTarget = &target;
                damage = value;
            }
    };

    // A holder of `spell` on `target`, made through its constructor with no aura, put in the target's holder map. Its
    // caster is the target, whose guid is empty, so its removal looks up no other unit.
    SpellAuraHolder* HeldHolder(SpellEntry const* spell, BareCreature& target)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
        target.HoldAura(spell->ID, *holder);
        return holder;
    }

    // A dispel-mechanic effect row for `mechanic`.
    SpellEffectEntry MechanicDispel(Mechanics mechanic)
    {
        SpellEffectEntry effect = SpellEffectEntry();
        effect.SpellID = kDispelSpell;
        effect.Effect = SPELL_EFFECT_DISPEL_MECHANIC;
        effect.EffectMiscValue_0 = mechanic;
        return effect;
    }
}

TEST(SpellEffects_ADispelMechanicEffectRemovesAsManyHoldersAsItsValue)
{
    // Two snares and a root on the target, the snares first in its holder map, which orders holders by spell id.
    SpellEntry const* snare = StoredMechanicSpell(s_snareRow, kSnareSpell, kSnareCategories);
    SpellEntry const* otherSnare = StoredMechanicSpell(s_otherSnareRow, kOtherSnareSpell, kSnareCategories);
    SpellEntry const* root = StoredMechanicSpell(s_rootRow, kRootSpell, kRootCategories);
    BareCreature caster;
    BareCreature target;
    SpellEffectEntry const effect = MechanicDispel(MECHANIC_SNARE);
    SpellAuraHolder* firstSnare = HeldHolder(snare, target);
    SpellAuraHolder* secondSnare = HeldHolder(otherSnare, target);
    SpellAuraHolder* rooted = HeldHolder(root, target);
    CHECK(firstSnare->HasMechanic(MECHANIC_SNARE));
    CHECK(secondSnare->HasMechanic(MECHANIC_SNARE));
    CHECK(!rooted->HasMechanic(MECHANIC_SNARE));

    // A value of 0, Blazing Speed's snare effect without Molten Shields, removes none, and so does one below 0.
    for (int32 value : { 0, -1 })
    {
        DispelCast cast(caster, target, value);
        cast.EffectDispelMechanic(&effect);
        CHECK_EQ(target.Auras().GetSpellAuraHolderMap().size(), std::size_t(3));
    }

    // A value of 1, Tremor Totem's, removes the first snare and leaves the second.
    DispelCast one(caster, target, 1);
    one.EffectDispelMechanic(&effect);
    CHECK(target.Auras().GetSpellAuraHolder(kSnareSpell) == NULL);
    CHECK(target.Auras().GetSpellAuraHolder(kOtherSnareSpell) == secondSnare);
    CHECK(target.Auras().GetSpellAuraHolder(kRootSpell) == rooted);
    CHECK_EQ(target.Auras().GetSpellAuraHolderMap().size(), std::size_t(2));

    // A value of 100, Blazing Speed's with Molten Shields, removes every snare, and the root stays.
    firstSnare = HeldHolder(snare, target);
    CHECK(firstSnare->HasMechanic(MECHANIC_SNARE));
    DispelCast all(caster, target, 100);
    all.EffectDispelMechanic(&effect);
    CHECK(target.Auras().GetSpellAuraHolder(kSnareSpell) == NULL);
    CHECK(target.Auras().GetSpellAuraHolder(kOtherSnareSpell) == NULL);
    CHECK(target.Auras().GetSpellAuraHolder(kRootSpell) == rooted);
    CHECK_EQ(target.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));

    // The value counts holders, not spells: of two holders of one snare spell, 1 removes one.
    firstSnare = HeldHolder(snare, target);
    secondSnare = HeldHolder(snare, target);
    CHECK(firstSnare != secondSnare);
    DispelCast oneOfTwo(caster, target, 1);
    oneOfTwo.EffectDispelMechanic(&effect);
    CHECK_EQ(target.Auras().GetSpellAuraHolderMap().size(), std::size_t(2));
    CHECK(target.Auras().GetSpellAuraHolder(kSnareSpell) != NULL);
    CHECK(target.Auras().GetSpellAuraHolder(kRootSpell) == rooted);

    // What is left leaves through the engine's own removal.
    while (SpellAuraHolder* left = target.Auras().GetSpellAuraHolder(kSnareSpell))
    {
        target.Auras().RemoveSpellAuraHolder(left);
    }
    target.Auras().RemoveSpellAuraHolder(rooted);
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellEffects_AMountDispelRemovesEveryMountWhateverItsValue)
{
    // Two holders of a mount spell and a snare on the target. A mount dispel of value 0, the creature Polymorphs' and
    // the dismount spells', or of 1, Dazed's, removes both mounts; the snare is no mount and stays.
    SpellEntry const* mount = StoredMechanicSpell(s_mountRow, kMountSpell, kMountCategories);
    SpellEntry const* snare = StoredMechanicSpell(s_snareRow, kSnareSpell, kSnareCategories);
    BareCreature caster;
    BareCreature target;
    SpellEffectEntry const effect = MechanicDispel(MECHANIC_MOUNT);
    SpellAuraHolder* slowed = HeldHolder(snare, target);
    for (int32 value : { 0, 1 })
    {
        SpellAuraHolder* firstMount = HeldHolder(mount, target);
        SpellAuraHolder* secondMount = HeldHolder(mount, target);
        CHECK(firstMount->HasMechanic(MECHANIC_MOUNT));
        CHECK(secondMount->HasMechanic(MECHANIC_MOUNT));
        CHECK(!slowed->HasMechanic(MECHANIC_MOUNT));
        CHECK_EQ(target.Auras().GetSpellAuraHolderMap().size(), std::size_t(3));
        DispelCast cast(caster, target, value);
        cast.EffectDispelMechanic(&effect);
        CHECK(target.Auras().GetSpellAuraHolder(kMountSpell) == NULL);
        CHECK(target.Auras().GetSpellAuraHolder(kSnareSpell) == slowed);
        CHECK_EQ(target.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
    }

    // What is left leaves through the engine's own removal.
    target.Auras().RemoveSpellAuraHolder(slowed);
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_DamageTakenMultiplierIsTheProductOfTheVictimsPercentAurasForTheSpellsSchool)
{
    static StoredClassScript curseRows;
    static StoredClassScript fireRows;
    SpellEntry const* curse = StoreTakenAura(curseRows, 94311, 8, 0x7e);
    SpellEntry const* fireOnly = StoreTakenAura(fireRows, 94312, 10, SPELL_SCHOOL_MASK_FIRE);

    SpellRowStorage fireballStorage, frostboltStorage;
    SpellEntry const& fireball = AskedRow(fireballStorage, 94313, 0);
    const_cast<SpellEntry&>(fireball).SchoolMask = SPELL_SCHOOL_MASK_FIRE;
    SpellEntry const& frostbolt = AskedRow(frostboltStorage, 94314, 0);
    const_cast<SpellEntry&>(frostbolt).SchoolMask = SPELL_SCHOOL_MASK_FROST;

    BareCreature caster;
    TakenAuraVictim victim;

    // No aura: 1.0 for any school.
    CHECK(Near(Spells::DamageTakenMultiplier(victim, caster, fireball), 1.0f));

    // Curse of the Elements' +8% over the six schools: 1.08 for fire and for frost.
    victim.Hold(curse);
    CHECK(Near(Spells::DamageTakenMultiplier(victim, caster, fireball), 1.08f));
    CHECK(Near(Spells::DamageTakenMultiplier(victim, caster, frostbolt), 1.08f));

    // A fire-only +10% multiplies in for fire and leaves frost alone.
    victim.Hold(fireOnly);
    CHECK(Near(Spells::DamageTakenMultiplier(victim, caster, fireball), 1.08f * 1.10f));
    CHECK(Near(Spells::DamageTakenMultiplier(victim, caster, frostbolt), 1.08f));

    victim.Drop();
    CHECK(Near(Spells::DamageTakenMultiplier(victim, caster, fireball), 1.0f));
}

TEST(SpellScriptHooks_DamageTakenMultiplierTakesAreaAvoidanceForAnAreaRowOnly)
{
    static StoredClassScript avoidanceRows;
    static StoredClassScript areaRows;
    static StoredClassScript singleRows;
    SpellEntry const* avoidance = StoreTakenAura(avoidanceRows, 94315, -50, 0x7e, SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE);

    // A fire row whose effect 0 targets every enemy in an area (Blast Wave's), and one that targets a single enemy.
    auto storeFireRow = [](StoredClassScript& rows, uint32 spellId, Targets target) -> SpellEntry const&
    {
        if (rows.spell.Entry().ID != spellId)
        {
            rows.spell.Entry().ID = spellId;
            rows.spell.Entry().SchoolMask = SPELL_SCHOOL_MASK_FIRE;
            rows.spell.effect.SpellID = spellId;
            rows.spell.effect.EffectIndex = EFFECT_INDEX_0;
            rows.spell.effect.ImplicitTarget_0 = target;
            sSpellStore.SetEntry(spellId, &rows.spell.Entry());
            AddSpellEffectEntry(&rows.spell.effect);
        }
        return rows.spell.Entry();
    };
    SpellEntry const& blastWave = storeFireRow(areaRows, 94316, TARGET_ALL_ENEMY_IN_AREA_INSTANT);
    SpellEntry const& ignite = storeFireRow(singleRows, 94317, TARGET_CHAIN_DAMAGE);

    BareCreature caster;
    TakenAuraVictim victim;
    victim.Hold(avoidance);

    CHECK(Near(Spells::DamageTakenMultiplier(victim, caster, blastWave), 0.5f));
    CHECK(Near(Spells::DamageTakenMultiplier(victim, caster, ignite), 1.0f));

    victim.Drop();
    CHECK(Near(Spells::DamageTakenMultiplier(victim, caster, blastWave), 1.0f));
}

TEST(SpellScriptHooks_AnAfterHitContextFindsNoEnemyAroundAUnitInNoWorldAndNeedsTheAuraItCastsThrough)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    AfterHitContext afterHit(caster, target, spell, 1200, true, 0, 0, false);

    // A unit in no world has no enemy around it: the list is emptied and nothing is added.
    std::list<Unit*> found;
    found.push_back(&caster);
    afterHit.EnemiesAround(target, 10.0f, found);
    CHECK(found.empty());

    // A cast through an aura the caster does not hold casts nothing and says so.
    CHECK(!afterHit.CastTriggeredByAura(target, kOtherSpell, kHookSpell, EFFECT_INDEX_0));
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

namespace
{
    // Notices that keep the spell misses they are told, in place of the session's.
    class MissNotices : public CombatNotices
    {
        public:
            void SpellMiss(Unit& caster, Unit& target, uint32 spellId, SpellMissInfo missInfo) override
            {
                ++misses;
                lastCaster = &caster;
                lastTarget = &target;
                lastSpell = spellId;
                lastMiss = missInfo;
            }

            uint32 misses = 0;
            Unit* lastCaster = NULL;
            Unit* lastTarget = NULL;
            uint32 lastSpell = 0;
            SpellMissInfo lastMiss = SPELL_MISS_NONE;
    };
}

TEST(SpellScriptHooks_AnAfterHitContextShowsImmuneAsTheEngineDoesAndCastsNothing)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    AfterHitContext afterHit(caster, target, spell, 1200, false, 0, 0, false);

    // The miss goes out as UnitCombat::SendSpellMiss tells it: the caster's spell at the unit, immune; nothing is cast.
    MissNotices notices;
    CombatNotices* previous = CombatNotices::Install(&notices);
    afterHit.ShowImmune(target, kOtherSpell);
    CombatNotices::Install(previous);
    CHECK_EQ(notices.misses, uint32(1));
    CHECK(notices.lastCaster == &caster);
    CHECK(notices.lastTarget == &target);
    CHECK_EQ(notices.lastSpell, kOtherSpell);
    CHECK_EQ(uint32(notices.lastMiss), uint32(SPELL_MISS_IMMUNE));
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_APeriodicTickContextWithNoCasterCastsNothingAtAPoint)
{
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    uint32 tick = 100;

    // An aura whose caster cannot be found casts nothing at a point: the tick's amount and the unit it ticks on stay
    // as they are.
    PeriodicTickContext orphan(target, NULL, spell, EFFECT_INDEX_1, AuraHandle(holder), tick, true);
    orphan.CastTriggeredAt(1.0f, 2.0f, 3.0f, kOtherSpell);
    CHECK_EQ(tick, uint32(100));
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

namespace
{
    // Notices that count the cooldown packets they are told, in place of the session's.
    class CooldownNotices : public WorldObjectNotices
    {
        public:
            void SpellCooldownsTold(Player const& /*player*/, ObjectGuid /*unit*/, uint8 /*flags*/,
                                    std::vector<SpellCooldownTime> const& /*cooldowns*/) override
            {
                ++told;
            }

            void SpellCooldownCut(Player const& /*player*/, uint32 /*spellId*/, ObjectGuid /*owner*/, int32 /*deltaMs*/) override
            {
                ++cut;
            }

            uint32 told = 0;
            uint32 cut = 0;
    };
}

TEST(SpellScriptHooks_AnAfterCastContextStartsNoCooldownForACasterThatIsNotAPlayer)
{
    BareCreature caster;
    SpellEntry const& spell = HookSpell();
    AfterCastContext ctx(caster, spell, 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);

    // A creature has no cooldown store and no client: a time, and none, start nothing and tell nothing.
    CooldownNotices notices;
    WorldObjectNotices* previous = WorldObjectNotices::Install(&notices);
    ctx.StartCooldown(5000);
    ctx.StartCooldown(0);
    WorldObjectNotices::Install(previous);
    CHECK_EQ(notices.told, uint32(0));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_AnAfterCastContextCutsNoCooldownForACasterThatIsNotAPlayer)
{
    BareCreature caster;
    SpellEntry const& spell = HookSpell();
    AfterCastContext ctx(caster, spell, 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);

    // A creature has no cooldown store and no client: a cut, a cut of the cast's own spell and no cut at all answer false
    // and tell nothing.
    CooldownNotices notices;
    WorldObjectNotices* previous = WorldObjectNotices::Install(&notices);
    CHECK(!ctx.ShortenCooldown(kOtherSpell, 3000));
    CHECK(!ctx.ShortenCooldown(kHookSpell, 3000));
    CHECK(!ctx.ShortenCooldown(kOtherSpell, 0));
    WorldObjectNotices::Install(previous);
    CHECK_EQ(notices.told, uint32(0));
    CHECK_EQ(notices.cut, uint32(0));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_AnAfterHitContextCastsNothingWithBasePointsThroughAnAuraTheCasterDoesNotHold)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    AfterHitContext afterHit(caster, target, spell, 1200, true, 0, 0, false);

    // The base points ride the cast through the aura; with no such aura nothing is cast, with the points or without.
    int32 const points[MAX_EFFECT_INDEX] = { 5000, 0, 0 };
    CHECK(!afterHit.CastTriggeredByAura(target, kOtherSpell, kHookSpell, EFFECT_INDEX_0, points));
    CHECK(!afterHit.CastTriggeredByAura(target, kOtherSpell, kHookSpell, EFFECT_INDEX_0, NULL));
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_AnAfterHitContextCastsAsOwnFromACreatureAndLeavesEveryUnitAsItWas)
{
    BareCreature totem;
    BareCreature owner;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    AfterHitContext afterHit(totem, target, spell, 1200, true, 0, 0, false);
    owner.SetUInt32Value(UNIT_FIELD_HEALTH, 700);
    target.SetUInt32Value(UNIT_FIELD_HEALTH, 900);

    // A cast of spell 0 and of an id the spell store lacks: the unit's own cast returns on the store miss before it
    // touches a map, so nothing is cast from the owner, who need not be the context's caster.
    afterHit.CastTriggeredAsOwn(owner, target, 0);
    afterHit.CastTriggeredAsOwn(owner, target, 94299);
    CHECK_EQ(owner.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(700));
    CHECK_EQ(target.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(900));
    CHECK(owner.Auras().GetSpellAuraHolderMap().empty());
    CHECK(totem.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_AnAfterHitContextCastsKeepingCooldownsFromACreatureAsItsCastDoes)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    AfterHitContext afterHit(caster, target, spell, 1200, false, 0, 0, false);
    caster.SetUInt32Value(UNIT_FIELD_HEALTH, 700);
    target.SetUInt32Value(UNIT_FIELD_HEALTH, 900);

    // A creature keeps no cooldown store, so the cast is CastTriggered's; of spell 0 and of an id the spell store lacks
    // the unit's own cast returns on the store miss before it touches a map.
    afterHit.CastTriggeredKeepingCooldowns(target, 0);
    afterHit.CastTriggeredKeepingCooldowns(target, 94299);
    CHECK_EQ(caster.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(700));
    CHECK_EQ(target.GetUInt32Value(UNIT_FIELD_HEALTH), uint32(900));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    CHECK(!afterHit.OnCooldown(0));
    CHECK(!afterHit.OnCooldown(94299));
}

TEST(SpellScriptHooks_AUnitWithNoAuraIsHeldByNoControlDamageMayBreak)
{
    // The query reads the unit's control auras and asks Spells::BreaksOnDamage of each one's spell; a unit with none
    // is held by no control, as it is for the narrower HeldByControlDamageBreaks.
    BareCreature camel;
    CHECK(!Spells::HeldByControlDamageMayBreak(camel));
    CHECK(!Spells::HeldByControlDamageBreaks(camel));
}

TEST(SpellScriptHooks_AnAfterHitContextReadsNoCooldownAndStartsNoneForACasterThatIsNotAPlayer)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    AfterHitContext ctx(caster, target, spell, 1200, false, 0, 0, false);

    // A creature has no cooldown store and no client: the store holds no cooldown of any spell, the spell the context
    // is for and another alike, and a time, a time under a second and none, start nothing and tell nothing.
    CooldownNotices notices;
    WorldObjectNotices* previous = WorldObjectNotices::Install(&notices);
    CHECK(!ctx.OnCooldown(kHookSpell));
    CHECK(!ctx.OnCooldown(kOtherSpell));
    CHECK(!ctx.OnCooldown(0));
    ctx.StartCooldownOf(kOtherSpell, 6000);
    ctx.StartCooldownOf(kHookSpell, 600);
    ctx.StartCooldownOf(kOtherSpell, 0);
    CHECK(!ctx.OnCooldown(kOtherSpell));
    WorldObjectNotices::Install(previous);
    CHECK_EQ(notices.told, uint32(0));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_AProcContextNamesNoSingleTargetUnitForAnEmptyListAnotherSpellOrAUnitItCannotFindOnItsMap)
{
    BareCreature owner;
    BareCreature other;
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    SpellCooldownMgr cooldowns;
    OnProcContext ctx(owner, &other, HookSpell(), EFFECT_INDEX_0, AuraHandle(holder), NULL, 0, 0, 0, 0, ObjectGuid(), 0,
                      NULL, cooldowns);

    // The holder's unit tracks no single-target aura: no spell names a unit.
    CHECK(ctx.TrackedSingleTarget(kHookSpell) == NULL);
    CHECK(ctx.TrackedSingleTarget(kOtherSpell) == NULL);
    CHECK(ctx.TrackedSingleTarget(0) == NULL);

    // A list that holds the single-target aura of another spell names nothing for this one.
    typedef UnitAuras::TrackedAuraTargetMap::value_type Entry;
    UnitAuras::TrackedAuraTargetMap& single = owner.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
    single.insert(Entry(StoredHolderSpell(), other.GetObjectGuid()));
    CHECK(ctx.TrackedSingleTarget(kHookSpell) == NULL);

    // A list that holds the spell names its unit only on the map the holder's unit is on: this one is in no world, so the
    // unit is not found, and the answer is none (a unit that is found and alive is the answer; the harness's
    // scenario 1366 reads it where the Havoc copy lands).
    single.insert(Entry(&HookSpell(), other.GetObjectGuid()));
    CHECK(ctx.TrackedSingleTarget(kHookSpell) == NULL);
    single.clear();

    // The list of the other tracked types is no single-target list: the entry of a spell the holder's unit limits to so
    // many targets names nothing.
    owner.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_TARGET_LIMIT).insert(Entry(&HookSpell(), other.GetObjectGuid()));
    CHECK(ctx.TrackedSingleTarget(kHookSpell) == NULL);
    owner.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_TARGET_LIMIT).clear();
}

namespace
{
    const uint32 kRemovedSpell = 94310;
}

TEST(SpellScriptHooks_TheAuraHandleTakesAHolderOffItsUnitWithTheModeItIsGiven)
{
    // A holder of two auras held by a bare creature, kept in use as the proc loop keeps the holder of the aura it runs:
    // Remove takes it out of the unit's holder map with the mode it is given (the mode the holder's aura-remove row
    // reads), takes each of its auras out of it, and the holder's deletion waits.
    static StoredAuras rows;
    SpellEntry const* spell = StoreAuras(rows, kRemovedSpell, 2, 7);
    BareCreature target;
    SpellAuraHolder* holder = AuraHolder(spell, target);
    target.HoldAura(kRemovedSpell, *holder);
    CHECK(target.Auras().GetSpellAuraHolder(kRemovedSpell) == holder);
    holder->SetInUse(true);

    AuraHandle(*holder).Remove(AURA_REMOVE_BY_DAMAGE);

    CHECK(target.Auras().GetSpellAuraHolder(kRemovedSpell) == NULL);
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    CHECK(holder->IsDeleted());
    CHECK_EQ(int(holder->GetRemoveMode()), int(AURA_REMOVE_BY_DAMAGE));
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_0) == NULL);
    CHECK(holder->GetAuraByEffectIndex(EFFECT_INDEX_1) == NULL);
    target.DropDeferred();
}

TEST(SpellScriptHooks_TheDummyEffectContextMakesNoItemWithoutACast)
{
    // A context built outside a cast (the tests', which pass none) holds no cast to make the item through: CreateItem
    // makes nothing and touches nothing. The cast it is built with in the engine, Spell::EffectDummy's and
    // Spell::EffectScriptEffect's, is the one scenario 1371 makes Create Healthstone's stone through.
    BareCreature caster;
    BareCreature target;
    int32 value = 45;
    int32 word = 0;
    DummyEffectContext ctx(caster, &target, NULL, NULL, HookSpell(), EFFECT_INDEX_0, value, ObjectGuid(), &target, word);
    ctx.CreateItem(5512);
    CHECK_EQ(value, int32(45));
    CHECK_EQ(word, int32(0));
}

TEST(SpellScriptHooks_AnAfterCastContextCastsNothingAtItsOwnTargetsWithoutACast)
{
    // A context built outside a cast (the tests', which pass none) has no cast whose targets and original caster the
    // triggered spell would take: nothing is cast, for Prayer of Mending's jump (41637) and for a spell the store lacks,
    // which is refused with no cast to refuse it for. The cast it is built with in the engine, Spell::finish's, is
    // scenarios 1231 and 1522's reading of 41637 and of Holy Nova's heal.
    BareCreature caster;
    SpellEntry const& spell = HookSpell();
    AfterCastContext ctx(caster, spell, 3, NULL, false, 1.0f, 2.0f, 3.0f, 0);
    ctx.CastTriggeredAtOwnTargets(41637);
    ctx.CastTriggeredAtOwnTargets(0xFFFFFFF0u);
    CHECK_EQ(ctx.enemiesHit, uint32(3));
    CHECK(ctx.target == NULL);
    CHECK(!ctx.hasDestination);
    CHECK_EQ(ctx.castItemEntry, uint32(0));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_TheDummyEffectContextFinishesNoCastWithoutOne)
{
    // A context built outside a cast holds no cast to finish: FinishCast does nothing and touches nothing. The cast it
    // is built with in the engine is the one scenario 1206 finishes before Penance's channel.
    BareCreature caster;
    BareCreature target;
    int32 value = 45;
    int32 word = 0;
    DummyEffectContext ctx(caster, &target, NULL, NULL, HookSpell(), EFFECT_INDEX_0, value, ObjectGuid(), &target, word);
    ctx.FinishCast();
    CHECK_EQ(value, int32(45));
    CHECK_EQ(word, int32(0));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_TheAuraHandleResetsAHoldersTimeToItsCurrentWholeDuration)
{
    // A holder of no unit (its target pointer 0), so the update sent reaches no client: 15 s whole, 5 s left.
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    holder.SetAuraMaxDuration(15000);
    holder.SetAuraDuration(5000);
    AuraHandle handle(holder);

    // The time left is the whole duration again; the whole duration, which no reckoning touches, is as it was.
    handle.ResetDuration();
    CHECK_EQ(holder.GetAuraDuration(), int32(15000));
    CHECK_EQ(holder.GetAuraMaxDuration(), int32(15000));

    // A whole duration that a cut shortened is the one it is reset to (not the spell's): 4 s off leaves 11 s whole.
    handle.Shorten(4000);
    CHECK_EQ(holder.GetAuraMaxDuration(), int32(11000));
    holder.SetAuraDuration(2000);
    handle.ResetDuration();
    CHECK_EQ(holder.GetAuraDuration(), int32(11000));
    CHECK_EQ(holder.GetAuraMaxDuration(), int32(11000));
}

TEST(SpellScriptHooks_TheAuraHandleSetsAHoldersChargesAndLeavesAnEmptyCountAlone)
{
    // A holder of no unit (its target pointer 0), so the update sent reaches no client, with no charges: a count sets
    // them, another count replaces them, and 0 changes nothing (a holder is emptied by DropCharge and the engine's drop).
    HolderStorage storage;
    SpellAuraHolder& holder = HolderFilledWith(storage, 0);
    AuraHandle handle(holder);
    CHECK_EQ(handle.Charges(), uint32(0));

    handle.SetCharges(4);
    CHECK_EQ(handle.Charges(), uint32(4));
    CHECK_EQ(holder.GetAuraCharges(), uint32(4));

    handle.SetCharges(0);
    CHECK_EQ(handle.Charges(), uint32(4));

    handle.SetCharges(1);
    CHECK_EQ(handle.Charges(), uint32(1));
}

TEST(SpellScriptHooks_TheDummyEffectContextReadsNoTemporaryEnchantmentOfACasterThatHoldsNoWeapon)
{
    // A caster that is no player, and a player with nothing in his hands, have no weapon whose temporary enchantment is
    // read: 0 for each hand. A weapon's enchantment is scenario 1650's to read in play.
    BareCreature creature;
    BareCreature target;
    int32 value = 0;
    int32 word = 0;
    DummyEffectContext ofCreature(creature, &target, NULL, NULL, HookSpell(), EFFECT_INDEX_0, value, ObjectGuid(), &target, word);
    CHECK_EQ(ofCreature.TemporaryEnchantOf(BASE_ATTACK), uint32(0));
    CHECK_EQ(ofCreature.TemporaryEnchantOf(OFF_ATTACK), uint32(0));

    WorldSession session(94261, "enchant", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    BarePlayer player(session, 94261);
    DummyEffectContext ofPlayer(player, &target, NULL, NULL, HookSpell(), EFFECT_INDEX_0, value, ObjectGuid(), &target, word);
    CHECK_EQ(ofPlayer.TemporaryEnchantOf(BASE_ATTACK), uint32(0));
    CHECK_EQ(ofPlayer.TemporaryEnchantOf(OFF_ATTACK), uint32(0));
    CHECK_EQ(ofPlayer.TemporaryEnchantOf(RANGED_ATTACK), uint32(0));
}

TEST(SpellScriptHooks_AnAfterCastContextBuiltOutsideACastReportsNoPowerCost)
{
    // A context built outside a cast (the tests', which pass none) has no cast whose cost it could read: 0, whatever the
    // spell. The cost of a cast in play is scenario 1724's to read, by the shock's own power log.
    BareCreature caster;
    SpellEntry const& spell = HookSpell();
    AfterCastContext ctx(caster, spell, 1, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK_EQ(ctx.PowerCost(), uint32(0));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}

TEST(SpellScriptHooks_AnAfterCastContextBuiltOutsideACastReportsNoDispelledStacks)
{
    // A context built outside a cast (the tests', which pass none) has no cast whose dispel count it could read: 0,
    // whatever the spell, triggered or not. The count of a cast in play is scenario 1733's to read, by the heal it
    // starts.
    BareCreature caster;
    SpellEntry const& spell = HookSpell();
    AfterCastContext plain(caster, spell, 1, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK_EQ(plain.Dispelled(), uint32(0));
    AfterCastContext triggered(caster, spell, 1, NULL, false, 0.0f, 0.0f, 0.0f, 0, NULL, true);
    CHECK_EQ(triggered.Dispelled(), uint32(0));
}

TEST(SpellScriptHooks_TheContextsBuiltOutsideACastReportNoUsedHolyPower)
{
    // A context built outside a cast (the tests', which pass none) has no cast whose Holy Power spend it could read: 0
    // for the effect-value context, with and without a target, and for the after-cast context, whatever the spell and
    // triggered or not. The spend of a cast in play is scenario 2001's to read, by Inquisition's duration.
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    int32 value = 0;
    EffectValueContext withTarget(caster, &target, spell, EFFECT_INDEX_0, value);
    CHECK_EQ(withTarget.UsedHolyPower(), uint32(0));
    EffectValueContext withoutTarget(caster, NULL, spell, EFFECT_INDEX_1, value);
    CHECK_EQ(withoutTarget.UsedHolyPower(), uint32(0));
    EffectValueContext noCast(caster, &target, spell, EFFECT_INDEX_2, value, NULL);
    CHECK_EQ(noCast.UsedHolyPower(), uint32(0));

    AfterCastContext plain(caster, spell, 1, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK_EQ(plain.UsedHolyPower(), uint32(0));
    CHECK_EQ(plain.UsedComboPoints(), uint32(0));
    AfterCastContext triggered(caster, spell, 1, NULL, false, 0.0f, 0.0f, 0.0f, 0, NULL, true);
    CHECK_EQ(triggered.UsedHolyPower(), uint32(0));
    CHECK_EQ(triggered.UsedComboPoints(), uint32(0));
    CHECK_EQ(value, int32(0));
}

TEST(SpellScriptHooks_ALaunchContextCastsNothingForASpellTheStoreLacks)
{
    // The launch context casts as the cast-start context does, from its caster alone and with no trigger spell or aura:
    // a spell the store lacks is refused with an error line, with and without base points, and no holder lands on either
    // unit. The positive case, the carrier 96300 cast by the launch row of 73920, is scenario 1724's (a cast needs a map).
    BareCreature caster;
    BareCreature other;
    SpellEntry const& spell = HookSpell();
    LaunchContext ctx(caster, spell, 2000);
    ctx.CastTriggered(other, 0xFFFFFFF0u);
    int32 const points[MAX_EFFECT_INDEX] = { 30, 0, 0 };
    ctx.CastTriggered(caster, 0xFFFFFFF0u, points);
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(other.Auras().GetSpellAuraHolderMap().empty());
    CHECK_EQ(ctx.castTime, uint32(2000));
    CHECK(&ctx.caster == &caster);
}

TEST(SpellScriptHooks_AnAfterCastContextSaysWhetherTheCastWasTriggered)
{
    // A context built outside a cast says the cast was not triggered unless it is told so; the engine passes the cast's
    // own flag (Spell::finish), which Focused Insight's row reads to ignore Lava Lash's Flame Shock spread.
    BareCreature caster;
    SpellEntry const& spell = HookSpell();
    AfterCastContext plain(caster, spell, 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(!plain.triggered);
    AfterCastContext triggered(caster, spell, 0, NULL, false, 0.0f, 0.0f, 0.0f, 0, NULL, true);
    CHECK(triggered.triggered);
    CHECK_EQ(triggered.PowerCost(), uint32(0));
}

TEST(SpellScriptHooks_ADamageDoneContextReadsAndSetsTheCastWordOnlyWithACast)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();

    // A context built with no word (a damage dispatch, the tooltip's report) reads 0 and keeps nothing
    float none = 1.0f;
    DamageDoneContext without(caster, target, spell, HEAL, none);
    CHECK_EQ(without.CastWord(), 0);
    without.SetCastWord(7);
    CHECK_EQ(without.CastWord(), 0);

    // A context built with the cast's word reads it and writes it, so a later hit of the cast finds what an earlier one set
    int32 word = 0;
    DamageDoneContext first(caster, target, spell, HEAL, none, &word);
    CHECK_EQ(first.CastWord(), 0);
    first.SetCastWord(2);
    CHECK_EQ(word, 2);
    DamageDoneContext second(caster, target, spell, HEAL, none, &word);
    CHECK_EQ(second.CastWord(), 2);
    second.SetCastWord(0);
    CHECK_EQ(word, 0);
}

TEST(SpellScriptHooks_ADamageDoneRowOfAHitReadsTheWordTheCallerPassedAndWritesItBack)
{
    // A melee-class hit's call passes the cast's word like a heal's: the row reads it, writes it back, and reads 0
    // when the call passes none.
    SpellHandlerRegistry registry;
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    CHECK(registry.Register<DamageDoneHook>(kHookSpell, [](DamageDoneContext& ctx)
    {
        ctx.doneTotalMod *= float(ctx.CastWord() + 1);
        ctx.SetCastWord(ctx.CastWord() + 5);
        return SpellHandlerOutcome<void>::Continue();
    }));

    int32 word = 2;
    float done = 1.0f;
    DamageDoneContext withWord(caster, target, spell, SPELL_DIRECT_DAMAGE, done, &word);
    CHECK(registry.Dispatch<DamageDoneHook>(kHookSpell, withWord).IsContinue());
    CHECK(done == 3.0f);
    CHECK_EQ(word, 7);

    float none = 1.0f;
    DamageDoneContext withoutWord(caster, target, spell, SPELL_DIRECT_DAMAGE, none);
    CHECK(registry.Dispatch<DamageDoneHook>(kHookSpell, withoutWord).IsContinue());
    CHECK(none == 1.0f);
    CHECK_EQ(word, 7);
}

TEST(SpellScriptHooks_ASelectTargetsContextSetsTheCastWordOnlyWithACastAndAnEffectValueContextReadsIt)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    std::list<Unit*> targets;
    uint32 maxTargets = 0;
    int32 value = 0;

    // A context built with no word (outside a cast) sets nothing, and an effect-value context with none reads 0
    SelectTargetsContext without(caster, spell, EFFECT_INDEX_1, 31, targets, maxTargets);
    without.SetCastWord(7);
    EffectValueContext readsNone(caster, &target, spell, EFFECT_INDEX_0, value);
    CHECK_EQ(readsNone.CastWord(), 0);

    // A context built with the cast's word writes it, so the effect-value context of a later hit of the cast reads what
    // the target row set, and a later write replaces it
    int32 word = 0;
    SelectTargetsContext counted(caster, spell, EFFECT_INDEX_1, 31, targets, maxTargets, NULL, NULL, 0.0f, &word);
    EffectValueContext before(caster, &target, spell, EFFECT_INDEX_0, value, NULL, &word);
    CHECK_EQ(before.CastWord(), 0);
    counted.SetCastWord(8);
    CHECK_EQ(word, 8);
    EffectValueContext after(caster, &target, spell, EFFECT_INDEX_0, value, NULL, &word);
    CHECK_EQ(after.CastWord(), 8);
    CHECK_EQ(before.CastWord(), 8);
    counted.SetCastWord(0);
    CHECK_EQ(word, 0);
    CHECK_EQ(after.CastWord(), 0);

    // The word is the one the done context reads: a heal's call passes the same
    counted.SetCastWord(12);
    float done = 1.0f;
    DamageDoneContext healDone(caster, target, spell, HEAL, done, &word);
    CHECK_EQ(healDone.CastWord(), 12);
    CHECK_EQ(value, 0);
}

TEST(SpellScriptHooks_AnEffectValueContextSetsTheCastWordOnlyWithACastAndTheDoneContextReadsIt)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    int32 value = 0;

    // A context built with no word (outside a cast) sets nothing
    EffectValueContext without(caster, &target, spell, EFFECT_INDEX_0, value);
    without.SetCastWord(5);
    CHECK_EQ(without.CastWord(), 0);

    // A context built with the cast's word writes it: the done context of the heal that follows in the same hit, and
    // the effect-value context of the next target, read what the row set; a later write replaces it
    int32 word = 0;
    EffectValueContext first(caster, &target, spell, EFFECT_INDEX_0, value, NULL, &word);
    first.SetCastWord(3);
    CHECK_EQ(word, 3);
    CHECK_EQ(first.CastWord(), 3);
    float done = 1.0f;
    DamageDoneContext heal(caster, target, spell, HEAL, done, &word);
    CHECK_EQ(heal.CastWord(), 3);
    EffectValueContext next(caster, &target, spell, EFFECT_INDEX_0, value, NULL, &word);
    CHECK_EQ(next.CastWord(), 3);
    next.SetCastWord(1);
    CHECK_EQ(heal.CastWord(), 1);
    CHECK_EQ(value, 0);
}

TEST(SpellScriptHooks_AnAfterHitContextReadsTheCastWordOnlyWithACast)
{
    BareCreature caster;
    BareCreature target;
    SpellEntry const& spell = HookSpell();
    int32 value = 0;

    // A context built with no word (outside a cast, the tests') reads 0
    AfterHitContext without(caster, target, spell, 100, false, 0, 0, true);
    CHECK_EQ(without.CastWord(), 0);

    // A context built with the cast's word reads what the effect-value row of the same hit wrote
    int32 word = 0;
    EffectValueContext row(caster, &target, spell, EFFECT_INDEX_0, value, NULL, &word);
    row.SetCastWord(3);
    AfterHitContext with(caster, target, spell, 100, false, 0, 0, true, &word);
    CHECK_EQ(with.CastWord(), 3);
    row.SetCastWord(1);
    CHECK_EQ(with.CastWord(), 1);
    CHECK_EQ(value, 0);
}
