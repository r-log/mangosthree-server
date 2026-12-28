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

/// Helpers that two or more of the mage's test files share: the bare creature and the session player the cases run
/// on, the storage of the rows a context names, the spell and effect rows put into the stores once for the rest of
/// the run, and the ids the rows' tests hold. They stand in namespace MageTests; a test file that uses them adds
/// `using namespace MageTests;` after its includes.

#ifndef MANGOSSERVER_TESTS_SPELLS_MAGE_MAGETESTHELPERS_H
#define MANGOSSERVER_TESTS_SPELLS_MAGE_MAGETESTHELPERS_H

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "support/TestCooldowns.h"
#include "entities/unit/UnitAuras.h"

#include <cmath>
#include <cstddef>
#include <memory>
#include <vector>

namespace MageTests
{
    uint32 const FINGERS_OF_FROST_IDS[] = { 44543, 44545, 83074 };

    // Brain Freeze's ranks, which the check-proc hook holds with Fingers of Frost's body.
    uint32 const BRAIN_FREEZE_IDS[] = { 44546, 44548, 44549 };

    // Permafrost's ranks, whose dummy effect's proc heals the caster's pet.
    uint32 const PERMAFROST_IDS[] = { 11175, 12569, 12571 };

    // The id Piercing Chill's script holds at the target hook: its chill, cast at the target of a Frostbolt crit.
    uint32 const PIERCING_CHILL_CHILL_IDS[] = { 83154 };

    // The ids the Frost launch script holds at the launch hook: Ice Lance, Deep Freeze and Frostfire Bolt, which use
    // Fingers of Frost's charges, and Fireball, which uses Brain Freeze's buff with Frostfire Bolt.
    uint32 const FROST_LAUNCH_IDS[] = { 30455, 44572, 44614, 133 };

    // The id the Ice Block launch script holds: Ice Block, whose launch ends Frost Nova's cooldown with its glyph.
    uint32 const ICE_BLOCK_LAUNCH_IDS[] = { 45438 };

    // The id the Icy Veins script holds at the launch hook, and the ids Ice Block's script holds at the pre-hit hook:
    // the class's Ice Block and the two creatures' ones.
    uint32 const ICY_VEINS_LAUNCH_IDS[] = { 12472 };

    // The ids the class files register at the dummy-effect hook for the arms that were the mage's legacy site: Polymorph
    // Cast Visual, Blink, Conjure Refreshment, the two raid buffs, Cold Snap and Conjure Mana Gem's eight ranks.
    uint32 const CASTS_DUMMY_IDS[] = { 32826, 38194, 42955, 1459, 61316, 11958, 759, 3552, 10053, 10054, 27101, 42985,
                                       42986, 74624 };
    uint32 const ICE_BLOCK_PRE_HIT_IDS[] = { 45438, 46604, 68252 };

    // The id Ice Barrier's scripts hold at the aura-apply and aura-remove hooks: Ice Barrier, which Glyph of Ice
    // Barrier raises and whose break by damage casts Shattered Barrier's freeze.
    uint32 const ICE_BARRIER_IDS[] = { 11426 };

    // The ids Reactive Barrier's scripts hold at the check-proc and proc hooks: its two ranks.
    uint32 const REACTIVE_BARRIER_IDS[] = { 86303, 86304 };

    // The id the aura-remove script holds: Hot Streak's buff, which gives the Tier 10 two-piece bonus's haste when it is
    // used up.
    uint32 const HOT_STREAK_BUFF_IDS[] = { 48108 };

    // The id Molten Shields' aura-remove script holds: Mage Ward, whose break by damage brings Blazing Speed.
    uint32 const MAGE_WARD_IDS[] = { 543 };

    // The id the class-wide file holds at the aura-apply and aura-remove hooks: Invisibility, which hides the mage's
    // pet with him.
    uint32 const INVISIBILITY_IDS[] = { 32612 };

    // The id the class-wide file holds at the dummy-effect hook: Ritual of Refreshment, whose dummy casts the rank the
    // caster's level allows.
    uint32 const RITUAL_OF_REFRESHMENT_IDS[] = { 43987 };

    // The ids Pyromaniac's scripts hold at the aura-apply and aura-remove hooks: the eight DoTs it counts (Flamestrike's
    // ground effect, Pyroblast, Ignite, Living Bomb, Frostfire Bolt, Combustion, the free Flamestrike's ground effect,
    // Pyroblast!) and the talent's two ranks.
    uint32 const PYROMANIAC_DOT_IDS[] = { 2120, 11366, 12654, 44457, 44614, 83853, 88148, 92315 };
    uint32 const PYROMANIAC_IDS[] = { 34293, 34295 };

    // The id the dummy-effect script holds: Combustion, whose script effect puts its DoT (83853) on the target.
    uint32 const COMBUSTION_IDS[] = { 11129 };

    // Impact's ids at the proc hook: the talent's two ranks.
    uint32 const IMPACT_IDS[] = { 11103, 12357 };

    // The id Clearcasting's script holds at the check-proc hook: the buff, whose charge only a spell it makes cheaper
    // takes.
    uint32 const CLEARCASTING_IDS[] = { 12536 };

    // The id Impact's spread holds at the dummy-effect hook: the spell the Impact buff casts at its Fire Blast's victim.
    uint32 const IMPACT_SPREAD_IDS[] = { 12355 };

    // The orbs' ids: Flame Orb, Frostfire Orb and each orb's scan at the dummy-effect hook, each orb's scan at the
    // target hook (MageOrbTest tests their bodies).
    uint32 const ORB_DUMMY_EFFECT_IDS[] = { 82731, 82734, 92283, 84718 };

    // The ring's freeze, whose targets and removal the ring's scripts hold.
    uint32 const RING_FREEZE_IDS[] = { 82691 };

    // The images' ids: Mirror Image and Clone Me! at the dummy-effect hook, Initialize Images at the target hook
    // (MageImagesTest tests their bodies).
    uint32 const IMAGE_DUMMY_EFFECT_IDS[] = { 55342, 45204 };

    // The id Improved Freeze's script holds at the after-cast hook: the Water Elemental's Freeze, whose cast that hit
    // an enemy gives the pet's mage Fingers of Frost's charges.
    uint32 const WATER_ELEMENTAL_FREEZE_IDS[] = { 33395 };

    // The id Arcane Missiles' pairing holds at the aura-apply and aura-remove hooks: Arcane Missiles!, which Arcane
    // Missiles Aurastate (79808) follows; and the id the channel's script holds at the aura-apply hook: Arcane
    // Missiles, whose cast uses Arcane Missiles! up.
    uint32 const ARCANE_MISSILES_BUFF_IDS[] = { 79683 };
    uint32 const ARCANE_MISSILES_IDS[] = { 5143 };

    // The id the check-proc script of Arcane Blast's buff holds: the buff, which only the end of the mage's own cast of
    // an Arcane damage spell other than Arcane Blast and Arcane Explosion spends.
    uint32 const ARCANE_BLAST_BUFF_IDS[] = { 36032 };

    // The ids the check-proc script of Arcane Potency's buffs holds: the buff of each rank, whose charges a spell that
    // neither deals nor triggers damage never spends.
    uint32 const ARCANE_POTENCY_BUFF_IDS[] = { 57529, 57531 };

    // The ids Arcane Potency's channel script holds at the launch hook: Blizzard and Arcane Missiles, whose launch takes
    // one charge of the buff and casts its hidden aura.
    uint32 const ARCANE_POTENCY_CHANNEL_IDS[] = { 10, 5143 };

    // The ids Torment the Weak's script holds at the damage-done hook: its three ranks, which the engine runs it for
    // as dummy auras of the caster.
    uint32 const TORMENT_THE_WEAK_IDS[] = { 29447, 55339, 55340 };

    // The ids Nether Vortex's script holds at the proc hook: its two ranks.
    uint32 const NETHER_VORTEX_IDS[] = { 86181, 86209 };

    // The ids Focus Magic's script holds at the proc hook: the spell, whose proc-trigger effect it ends and whose
    // crit-chance effect casts the buff for the mage.
    uint32 const FOCUS_MAGIC_IDS[] = { 54646 };

    // The ids the item spells' scripts hold at the proc hook: the Scarab Brooch's Persistent Shield and Val'anyr's
    // Blessing of Ancient Kings.
    uint32 const PERSISTENT_SHIELD_IDS[] = { 26467 };
    uint32 const ANCIENT_KINGS_IDS[] = { 64411 };

    // The ids Invocation's script holds at the check-proc hook: its two ranks, whose buff only a Counterspell that
    // interrupted a cast gives.
    uint32 const INVOCATION_IDS[] = { 84722, 84723 };

    // The ids Improved Polymorph's script holds at the aura-remove hook and Glyph of Polymorph's at the aura-apply
    // hook: every form of Polymorph a mage casts, the spells of the Arcane skill line with Polymorph's class mask and a
    // confuse and a transform aura.
    uint32 const POLYMORPH_IDS[] = { 118, 28271, 28272, 61025, 61305, 61721, 61780 };

    // The id Incanter's Absorption's script holds at the aura-remove hook: Mana Shield, whose break by damage knocks
    // the enemies around the mage back.
    uint32 const MANA_SHIELD_BREAK_IDS[] = { 1463 };

    // The id Improved Mana Gem's script holds at the after-cast hook: Replenish Mana, the Mana Gem's spell.
    uint32 const REPLENISH_MANA_IDS[] = { 5405 };

    // Every id of `ids` is a key of `Site` on `registry`, and the game's table holds the same body for it.
    template <class Site, std::size_t N>
    void CheckRowsInTheGame(SpellHandlerRegistry const& registry, uint32 const (&ids)[N])
    {
        SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
        for (uint32 spellId : ids)
        {
            CHECK(registry.Find<Site>(spellId) != NULL);
            CHECK(game.Find<Site>(spellId) == registry.Find<Site>(spellId));
        }
    }

    // Every id of `ids` holds one body at the proc hook, on `registry` and in the game's table alike; answers it.
    template <std::size_t N>
    SpellHandler<OnProcHook>::Function OneProcBody(SpellHandlerRegistry const& registry, uint32 const (&ids)[N])
    {
        SpellHandler<OnProcHook>::Function body = registry.Find<OnProcHook>(ids[0]);
        CHECK(body != NULL);
        for (uint32 spellId : ids)
        {
            CHECK(registry.Find<OnProcHook>(spellId) == body);
            CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(spellId) == body);
        }
        return body;
    }

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // Unit::CleanupsBeforeDelete tears down an in-world unit only while the update fields exist. The holders
            // HoldAura put in the map are the test's own storage and leave the map first.
            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                for (AuraType type : m_markedTypes)
                {
                    Auras().ByType(type).clear();
                }
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`, so UnitAuras::HasAura(spellId) finds it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }

            // The state a death leaves: a corpse, so Unit::IsAlive answers false.
            void LieDead()
            {
                m_deathState = CORPSE;
            }

            // Puts an entry with no aura in the list of `type`, so UnitAuras::HasAuraType(type) answers true; the list is
            // emptied before the creature goes.
            void MarkAuraType(AuraType type)
            {
                Auras().ByType(type).push_back(NULL);
                m_markedTypes.push_back(type);
            }

            // Puts `aura` in the list of `type`, so the unit's queries of that aura type read its amount; the list is
            // emptied before the creature goes.
            void ListAura(AuraType type, Aura* aura)
            {
                Auras().ByType(type).push_back(aura);
                m_markedTypes.push_back(type);
            }

        private:
            std::vector<AuraType> m_markedTypes;
    };

    // A player with its update fields allocated, on a session with no socket, in no world.
    class SessionPlayer : public Player
    {
        public:
            explicit SessionPlayer(PlayerSession& session) : Player(&session)
            {
                Object::_Create(1, 0, HIGHGUID_PLAYER);
            }

            // The holders HoldAura put in the map are the test's own storage and leave the map first.
            ~SessionPlayer()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`, so UnitAuras::HasAura(spellId) finds it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its id, which the proc context names; it is not in the spell store.
    inline SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0: the aura handle reads its script words there.
    inline SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // The effect rows of the client's data the proc scripts read, (spell, index, aura type) each, put into the effect
    // store once for the rest of the run; no other test uses these ids.
    inline void AddProcEffectRows()
    {
        struct Row
        {
            uint32 spellId;
            uint32 effectIndex;
            uint32 aura;
        };
        static Row const rows[] =
        {
            { 29074, 0, SPELL_AURA_DUMMY },
            { 12846, 0, SPELL_AURA_DUMMY },
            { 31571, 0, SPELL_AURA_DUMMY },
            { 44445, 0, SPELL_AURA_DUMMY }, { 44445, 1, SPELL_AURA_DUMMY },
            { 79684, 0, SPELL_AURA_PROC_TRIGGER_SPELL },
            { 31641, 0, SPELL_AURA_PROC_TRIGGER_SPELL },
            { 1463, 0, SPELL_AURA_MANA_SHIELD },
            { 26467, 0, SPELL_AURA_PROC_TRIGGER_SPELL },
            { 64411, 0, SPELL_AURA_DUMMY }, { 64411, 1, SPELL_AURA_PROC_TRIGGER_SPELL },
            { 71761, 0, SPELL_AURA_PROC_TRIGGER_SPELL },
            { 83074, 0, SPELL_AURA_PROC_TRIGGER_SPELL },
            { 86181, 0, SPELL_AURA_DUMMY },
            { 86209, 0, SPELL_AURA_DUMMY },
            { 12571, 0, SPELL_AURA_DUMMY }, { 12571, 1, SPELL_AURA_ADD_FLAT_MODIFIER },
            { 54646, 0, SPELL_AURA_MOD_SPELL_CRIT_CHANCE }, { 54646, 1, SPELL_AURA_PROC_TRIGGER_SPELL },
        };
        static SpellEffectEntry effects[sizeof(rows) / sizeof(rows[0])];
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        for (std::size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i)
        {
            effects[i] = SpellEffectEntry();
            effects[i].SpellID = rows[i].spellId;
            effects[i].EffectIndex = rows[i].effectIndex;
            effects[i].Effect = SPELL_EFFECT_APPLY_AURA;
            effects[i].EffectAura = rows[i].aura;
            AddSpellEffectEntry(&effects[i]);
        }
    }

    // Effect rows shaped as the client's data holds the spells a proc's damage check reads, under test-only ids, put
    // into the effect store once for the rest of the run: a direct damage spell (Fireball, Fire Blast), a periodic
    // damage aura beside a dummy (Living Bomb), a periodic percent damage and a periodic leech aura, a weapon damage
    // effect, and the spells that deal none (Slow's three auras, Polymorph's confuse, Counterspell's interrupt, Deep
    // Freeze's stun) and one that only triggers a spell.
    uint32 const ROW_DIRECT_DAMAGE = 9420001;
    uint32 const ROW_PERIODIC_DAMAGE_WITH_DUMMY = 9420002;
    uint32 const ROW_PERIODIC_PERCENT = 9420003;
    uint32 const ROW_PERIODIC_LEECH = 9420004;
    uint32 const ROW_WEAPON_DAMAGE = 9420005;
    uint32 const ROW_SLOW_AURAS = 9420006;
    uint32 const ROW_CONFUSE = 9420007;
    uint32 const ROW_INTERRUPT = 9420008;
    uint32 const ROW_STUN = 9420009;
    uint32 const ROW_TRIGGERS_DAMAGE = 9420010;

    inline void AddDamageCheckRows()
    {
        struct Row
        {
            uint32 spellId;
            uint32 effectIndex;
            uint32 effect;
            uint32 aura;
        };
        static Row const rows[] =
        {
            { ROW_DIRECT_DAMAGE, 0, SPELL_EFFECT_SCHOOL_DAMAGE, 0 },
            { ROW_PERIODIC_DAMAGE_WITH_DUMMY, 0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DAMAGE },
            { ROW_PERIODIC_DAMAGE_WITH_DUMMY, 1, SPELL_EFFECT_DUMMY, 0 },
            { ROW_PERIODIC_PERCENT, 0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DAMAGE_PERCENT },
            { ROW_PERIODIC_LEECH, 0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_LEECH },
            { ROW_WEAPON_DAMAGE, 0, SPELL_EFFECT_NORMALIZED_WEAPON_DMG, 0 },
            { ROW_SLOW_AURAS, 0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DECREASE_SPEED },
            { ROW_SLOW_AURAS, 1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RANGED_HASTE },
            { ROW_SLOW_AURAS, 2, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK },
            { ROW_CONFUSE, 0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_CONFUSE },
            { ROW_INTERRUPT, 0, SPELL_EFFECT_INTERRUPT_CAST, 0 },
            { ROW_STUN, 0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STUN },
            { ROW_TRIGGERS_DAMAGE, 0, SPELL_EFFECT_TRIGGER_SPELL, 0 },
        };
        static SpellEffectEntry effects[sizeof(rows) / sizeof(rows[0])];
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        for (std::size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i)
        {
            effects[i] = SpellEffectEntry();
            effects[i].SpellID = rows[i].spellId;
            effects[i].EffectIndex = rows[i].effectIndex;
            effects[i].Effect = rows[i].effect;
            effects[i].EffectAura = rows[i].aura;
            AddSpellEffectEntry(&effects[i]);
        }
    }

    // Spells shaped as the client's data holds the ones a check one level down reads, under test-only ids: a channel
    // whose effect 0 is a dummy aura and whose effect 1 a periodic trigger of a missile that deals direct damage
    // (Arcane Missiles, 5143, and its missile, 7268), a spell that triggers one that only stuns, and one that triggers
    // an id the spell store lacks. The two triggered spells are put into the spell and effect stores, the three that
    // trigger them into the effect store, once for the rest of the run; no other test uses these ids.
    uint32 const ROW_MISSILE_CHANNEL = 9420011;
    uint32 const ROW_MISSILE = 9420012;
    uint32 const ROW_TRIGGERS_STUN = 9420013;
    uint32 const ROW_STUN_ONLY = 9420014;
    uint32 const ROW_TRIGGERS_ABSENT = 9420015;
    uint32 const ROW_ABSENT = 9420016;

    inline void AddTriggerCheckRows()
    {
        static ServerSpell triggered[2];
        static SpellEffectEntry effects[4];
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        uint32 const triggeredIds[2] = { ROW_MISSILE, ROW_STUN_ONLY };
        for (std::size_t i = 0; i < 2; ++i)
        {
            triggered[i].Entry().ID = triggeredIds[i];
            triggered[i].effect.SpellID = triggeredIds[i];
            triggered[i].effect.EffectIndex = EFFECT_INDEX_0;
            triggered[i].effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        }
        triggered[0].effect.Effect = SPELL_EFFECT_SCHOOL_DAMAGE;
        triggered[1].effect.Effect = SPELL_EFFECT_APPLY_AURA;
        triggered[1].effect.EffectAura = SPELL_AURA_MOD_STUN;
        for (ServerSpell& spell : triggered)
        {
            sSpellStore.SetEntry(spell.Entry().ID, &spell.Entry());
            AddSpellEffectEntry(&spell.effect);
        }

        struct Row
        {
            uint32 spellId;
            uint32 effectIndex;
            uint32 effect;
            uint32 aura;
            uint32 triggerSpell;
        };
        static Row const rows[] =
        {
            { ROW_MISSILE_CHANNEL, 0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY, 0 },
            { ROW_MISSILE_CHANNEL, 1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_TRIGGER_SPELL, ROW_MISSILE },
            { ROW_TRIGGERS_STUN, 0, SPELL_EFFECT_TRIGGER_SPELL, 0, ROW_STUN_ONLY },
            { ROW_TRIGGERS_ABSENT, 0, SPELL_EFFECT_TRIGGER_SPELL, 0, ROW_ABSENT },
        };
        for (std::size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i)
        {
            effects[i] = SpellEffectEntry();
            effects[i].SpellID = rows[i].spellId;
            effects[i].EffectIndex = rows[i].effectIndex;
            effects[i].Effect = rows[i].effect;
            effects[i].EffectAura = rows[i].aura;
            effects[i].EffectTriggerSpell = rows[i].triggerSpell;
            AddSpellEffectEntry(&effects[i]);
        }
    }

    // A proc of `spellId`'s effect `effIndex` on `owner`, with the event's spell, flags and the aura's amount given;
    // the event's other unit and its damage too, when given.
    inline SpellHandlerOutcome<SpellAuraProcResult> Proc(SpellHandlerRegistry const& registry, Unit& owner, uint32 spellId,
                                                  SpellEffectIndex effIndex, SpellAuraHolder& holder, SpellEntry const* procSpell,
                                                  uint32 procEx, int32 amount, Unit* victim = NULL, uint32 damage = 900)
    {
        SpellRowStorage row;
        std::shared_ptr<SpellCooldownMgr> const cooldowns = MakeTestCooldowns();
        OnProcContext ctx(owner, victim, SpellRow(row, spellId), effIndex, AuraHandle(holder), procSpell, 0x10000, procEx,
                          damage, amount, ObjectGuid(), 0, NULL, *cooldowns);
        return registry.Dispatch<OnProcHook>(spellId, ctx);
    }

    const uint32 kGlyphOfFrostfire = 61205;

    // A spell's records in the spell and effect stores, kept alive for the rest of the run.
    struct StoredAuras
    {
        ServerSpell spell;
        SpellEffectEntry more[MAX_EFFECT_INDEX - 1];
    };

    // Puts `spellId` into the stores once with `effects` effects, each an aura at the target whose apply and removal
    // change nothing on the unit (SPELL_AURA_MOD_DAMAGE_FROM_CASTER), of `basePoints`; no other test reads it.
    inline SpellEntry const* StoreAuras(StoredAuras& rows, uint32 spellId, uint32 effects, int32 basePoints)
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
            AddSpellEffectEntry(&row);
        }
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
        return &rows.spell.Entry();
    }

    // A holder of `spell` on `target` with one aura, at `eff`, of `amount`.
    inline SpellAuraHolder* HolderWithOneAura(SpellEntry const* spell, Unit& target, SpellEffectIndex eff, int32 amount)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
        int32 basePoints = amount;
        holder->AddAura(CreateAura(spell, eff, &basePoints, holder, &target), eff);
        return holder;
    }

    uint32 const kShatterRankOne = 11170;
    uint32 const kShatterRankTwo = 12982;

    uint32 const kFingersOfFrost = 44544;
    uint32 const kFrostbolt = 116;
    uint32 const kIceLance = 30455;
    uint32 const kDeepFreeze = 44572;
    uint32 const kDeepFreezeDamage = 71757;
    uint32 const kFrostfireBoltSpell = 44614;
    uint32 const kBrainFreezeBuff = 57761;

    inline bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 0.0001f;
    }

    inline void Freeze(Unit& unit)
    {
        unit.SetFlag(UNIT_FIELD_AURASTATE, 1 << (AURA_STATE_FROZEN - 1));
    }

    // Piercing Chill's two ranks (83156, 83157) as the client's data holds them: effect 0 a dummy aura on the caster of
    // 1 and 2, the units a Frostbolt crit chills, its target among them. Put into the spell and effect stores once for
    // the rest of the run; no other test reads them.
    inline void AddPiercingChillRanks()
    {
        static ServerSpell ranks[2];
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        uint32 const ids[2] = { 83156, 83157 };
        int32 const counts[2] = { 1, 2 };
        for (std::size_t i = 0; i < 2; ++i)
        {
            ranks[i].Entry().ID = ids[i];
            ranks[i].effect.SpellID = ids[i];
            ranks[i].effect.EffectIndex = EFFECT_INDEX_0;
            ranks[i].effect.Effect = SPELL_EFFECT_APPLY_AURA;
            ranks[i].effect.EffectAura = SPELL_AURA_DUMMY;
            ranks[i].effect.EffectBasePoints = counts[i];
            ranks[i].effect.ImplicitTarget_0 = TARGET_SELF;
            sSpellStore.SetEntry(ids[i], &ranks[i].Entry());
            AddSpellEffectEntry(&ranks[i].effect);
        }
    }
}

#endif
