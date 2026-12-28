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

#ifndef MANGOS_TESTS_SPELLS_WARLOCK_WARLOCKTESTHELPERS_H
#define MANGOS_TESTS_SPELLS_WARLOCK_WARLOCKTESTHELPERS_H

#include "support/TestHarness.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "entities/creature/Pet.h"
#include "spells/data/SpellMgr.h"
#include "support/TestCooldowns.h"
#include "Utilities/ObjectGuid.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/warlock/affliction/CurseOfExhaustion.h"
#include "spells/classes/warlock/affliction/CurseOfTheElements.h"
#include "spells/classes/warlock/affliction/CurseOfTongues.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <cmath>
#include <cstddef>
#include <memory>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

/// What the warlock test files that were one group file share: the bare units, the row storage and the stored-row helpers,
/// kept once here in namespace WarlockTests now that a group's tests sit in more than one file.

namespace WarlockTests
{
    uint32 const FEAR = 5782;

    uint32 const BANISH = 710;

    uint32 const HEALTH_FUNNEL = 755;

    uint32 const DEMON_SOUL = 77801;

    // The demons' creature entries and the powers of Demon Soul the client's text names for them.
    uint32 const IMP = 416;

    uint32 const FELHUNTER = 417;

    uint32 const VOIDWALKER = 1860;

    uint32 const SUCCUBUS = 1863;

    uint32 const FELGUARD = 17252;

    uint32 const DEMON_SOUL_FELHUNTER = 79460;

    // The guid parts of the units the tests stand a warlock and a target up as.
    uint32 const WARLOCK_ENTRY = 600021;

    uint32 const WARLOCK_COUNTER = 600021;

    uint32 const TARGET_ENTRY = 50249;

    uint32 const TARGET_COUNTER = 600022;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // The holders HoldAura put in the map and the engine did not remove are the test's own, and leave the
            // map first.
            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
            }

            // Puts `holder` in the holder map under `spellId`, as UnitAuras::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }

            // The unit of `guid` made his owner.
            void BeOwnedBy(ObjectGuid guid)
            {
                SetGuidValue(UNIT_FIELD_SUMMONEDBY, guid);
            }

            // Lets go of every holder, which the caller then owns again.
            void ForgetAuras()
            {
                Auras().GetSpellAuraHolderMap().clear();
            }

            // His critical chance at a melee swing at `victim`.
            float SwingCrit(Unit const* victim) const
            {
                return Combat().GetUnitCriticalChance(BASE_ATTACK, victim);
            }

            // His health as `health` of `maxHealth`.
            void SetHealthOf(uint32 health, uint32 maxHealth)
            {
                SetMaxHealth(maxHealth);
                SetHealth(health);
            }

            // His guid, as a player's carries it: the unit is a player to everything that reads the guid.
            void BeAPlayer(uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_PLAYER, counter));
            }

            // Charmed by the unit of `guid`.
            void BeCharmedBy(ObjectGuid guid)
            {
                SetGuidValue(UNIT_FIELD_CHARMEDBY, guid);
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

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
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

    // A holder's storage without its constructor, every byte 0: it has no aura and no unit.
    inline SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // A spell effect row of `spellId` at effect `index` of kind `effectKind` with `basePoints`, kept in `row`, in the
    // effect table.
    inline void StoreEffect(SpellEffectEntry& row, uint32 spellId, SpellEffectIndex index, uint32 effectKind, int32 basePoints)
    {
        row = SpellEffectEntry();
        row.SpellID = spellId;
        row.EffectIndex = index;
        row.Effect = effectKind;
        row.EffectBasePoints = basePoints;
        AddSpellEffectEntry(&row);
    }

    uint32 const SHADOW_BITE = 54049;

    uint32 const DEVOUR_MAGIC = 19505;

    uint32 const DEVOUR_MAGIC_HEAL = 19658;

    uint32 const SEDUCTION = 6358;

    uint32 const SACRIFICE = 7812;

    uint32 const CORRUPTION = 172;

    uint32 const IMMOLATE = 348;

    uint32 const BANE_OF_AGONY = 980;

    uint32 const SHADOW_BOLT = 686;

    uint32 const SOUL_LINK_AURA = 25228;

    uint32 const GLYPH_OF_SOUL_LINK = 63312;

    uint32 const VOIDWALKER_POWER = 79464;

    uint32 const WARLOCK_COUNTER_DEMON_KEEPERS = 600082;

    uint32 const DEMON_COUNTER_DEMON_KEEPERS = 600083;

    uint32 const VOIDWALKER_ENTRY = 1860;

    uint32 const WARLOCK_ENTRY_DEMON_KEEPERS = 600084;

    // A spell of the tests' own with an aura at its first and at its second effect: the stand-in of a talent's rank or of
    // a glyph. Its rows are put into the effect table once, and into the spell store for as long as the stand-in lives.
    class StandIn
    {
        public:
            StandIn(uint32 spellId, AuraType firstAura, int32 firstPoints, AuraType secondAura, int32 secondPoints)
                : m_id(spellId)
            {
                m_spell.Entry().ID = spellId;
                SpellEffectEntry& first = m_spell.effect;
                first = SpellEffectEntry();
                first.SpellID = spellId;
                first.EffectIndex = EFFECT_INDEX_0;
                first.Effect = SPELL_EFFECT_APPLY_AURA;
                first.EffectAura = firstAura;
                first.EffectBasePoints = firstPoints;
                first.ImplicitTarget_0 = TARGET_SELF;
                AddSpellEffectEntry(&first);
                m_second = SpellEffectEntry();
                m_second.SpellID = spellId;
                m_second.EffectIndex = EFFECT_INDEX_1;
                m_second.Effect = SPELL_EFFECT_APPLY_AURA;
                m_second.EffectAura = secondAura;
                m_second.EffectBasePoints = secondPoints;
                m_second.ImplicitTarget_0 = TARGET_SELF;
                AddSpellEffectEntry(&m_second);
                sSpellStore.SetEntry(spellId, &m_spell.Entry());
            }

            ~StandIn()
            {
                sSpellStore.SetEntry(m_id, NULL);
            }

            // A holder of the stand-in on `target`, made through its constructor with no caster, so the target is its
            // caster, with an aura through CreateAura at each of its two effects: the amounts are the base points.
            SpellAuraHolder* HolderOn(Unit& target)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(&m_spell.Entry(), &target, NULL, NULL, NULL);
                for (int32 eff = 0; eff < 2; ++eff)
                {
                    int32 basePoints = eff == 0 ? m_spell.effect.EffectBasePoints : m_second.EffectBasePoints;
                    holder->AddAura(CreateAura(&m_spell.Entry(), SpellEffectIndex(eff), &basePoints, holder, &target),
                                    SpellEffectIndex(eff));
                }
                return holder;
            }

        private:
            uint32 m_id;
            ServerSpell m_spell;
            SpellEffectEntry m_second;
    };

    uint32 const IMPROVED_SOUL_FIRE_RANK_1 = 18119;

    uint32 const IMPROVED_SOUL_FIRE_RANK_2 = 18120;

    uint32 const SOUL_LEECH_RANK_1 = 30293;

    uint32 const SOUL_LEECH_RANK_2 = 30295;

    uint32 const RAIN_OF_FIRE_TICK = 42223;

    uint32 const HELLFIRE_TICK = 5857;

    // A creature with its update fields allocated and no world, map, template or AI. Its destructor leaves the holders
    // in place.
    class BareCreatureLeavingAuras : public Creature
    {
        public:
            BareCreatureLeavingAuras()
            {
                _InitValues();
            }

            ~BareCreatureLeavingAuras()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His class, as a unit's class byte holds it.
            void BeClass(uint8 classId)
            {
                SetByteValue(UNIT_FIELD_BYTES_0, 1, classId);
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
            }

            // The unit of `guid` made his owner.
            void BeOwnedBy(ObjectGuid guid)
            {
                SetGuidValue(UNIT_FIELD_SUMMONEDBY, guid);
            }
    };

    // The on-proc row of `spellId` for an event of `procSpellId` (0 for no spell) at effect `index` of the aura held by
    // `owner`, whose amount is `amount`, with `victim` the other unit of the event (NULL for none).
    inline SpellAuraProcResult OnProc(uint32 spellId, BareCreatureLeavingAuras& owner, BareCreatureLeavingAuras* victim, SpellEffectIndex index,
                               uint32 procSpellId, int32 amount)
    {
        SpellRowStorage auraRow;
        SpellRowStorage procRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        std::shared_ptr<SpellCooldownMgr> const cooldowns = MakeTestCooldowns();
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procRow, procSpellId) : NULL;
        OnProcContext ctx(owner, victim, SpellRow(auraRow, spellId), index, AuraHandle(holder), procSpell,
                          PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, 1000, amount, ObjectGuid(), 0,
                          NULL, *cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<OnProcHook>(spellId, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }

    uint32 const DRAIN_LIFE = 689;

    uint32 const DRAIN_LIFE_SOULBURN = 89420;

    uint32 const DRAIN_LIFE_HEAL = 89653;

    uint32 const DRAIN_SOUL = 1120;

    uint32 const FEL_FLAME = 77799;

    uint32 const UNSTABLE_AFFLICTION = 30108;

    uint32 const INCINERATE = 29722;

    // A holder of `spellId` on `target`, cast by `caster`, `whole` ms whole with `left` left, put in the map.
    inline SpellAuraHolder* HoldWithDurations(uint32 spellId, BareCreature& target, BareCreature& caster, int32 whole, int32 left)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &caster, NULL, NULL);
        holder->SetAuraMaxDuration(whole);
        holder->SetAuraDuration(left);
        target.HoldAura(spellId, *holder);
        return holder;
    }

    inline uint32 const HELD[] = { IMMOLATE, UNSTABLE_AFFLICTION };

    inline ServerSpell s_held[2];

    // Puts the two damage over time spells into the spell store, with only their ids.
    inline void StoreHeld()
    {
        for (uint32 i = 0; i < 2; ++i)
        {
            s_held[i].Entry().ID = HELD[i];
            sSpellStore.SetEntry(HELD[i], &s_held[i].Entry());
        }
    }

    // Takes them out of the spell store again.
    inline void ForgetHeld()
    {
        for (uint32 spellId : HELD)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // A spell effect row of `spellId` at effect `index` with `basePoints`, kept in `row`, in the effect table.
    inline void StoreEffectWithoutKind(SpellEffectEntry& row, uint32 spellId, SpellEffectIndex index, int32 basePoints)
    {
        row = SpellEffectEntry();
        row.SpellID = spellId;
        row.EffectIndex = index;
        row.EffectBasePoints = basePoints;
        AddSpellEffectEntry(&row);
    }

    uint32 const DEATHS_EMBRACE_1 = 47198;

    uint32 const DEATHS_EMBRACE_2 = 47199;

    uint32 const DEATHS_EMBRACE_3 = 47200;

    uint32 const SOUL_SIPHON_1 = 17804;

    uint32 const SOUL_SIPHON_2 = 17805;

    uint32 const BANE_OF_DOOM = 603;

    uint32 const SEED_OF_CORRUPTION = 27243;

    uint32 const HAUNT = 48181;

    uint32 const SHADOW_EMBRACE_1 = 32386;

    uint32 const SHADOW_EMBRACE_2 = 32388;

    uint32 const SHADOW_EMBRACE_3 = 32389;

    uint32 const NIGHTMARE_1 = 60946;

    uint32 const NIGHTMARE_2 = 60947;

    uint32 const SHADOWFLAME_DOT = 47960;

    uint32 const JINX_1 = 85547;

    uint32 const JINX_2 = 86105;

    // A talent's rows in the spell and effect stores, kept alive for the rest of the run.
    struct StoredTalent
    {
        ServerSpell spell;
        SpellEffectEntry more[2];
    };

    inline StoredTalent s_deathsEmbrace[3];

    inline StoredTalent s_soulSiphon[2];

    // Puts the talent `spellId` into the stores with the base points of its three effects (0 for an effect the rank lacks).
    inline void StoreTalent(StoredTalent& rows, uint32 spellId, int32 first, int32 second, int32 third)
    {
        int32 const points[3] = { first, second, third };
        rows.spell.Entry().ID = spellId;
        for (uint32 eff = 0; eff < 3; ++eff)
        {
            SpellEffectEntry& row = eff == 0 ? rows.spell.effect : rows.more[eff - 1];
            row = SpellEffectEntry();
            row.SpellID = spellId;
            row.EffectIndex = eff;
            row.Effect = points[eff] ? SPELL_EFFECT_APPLY_AURA : 0;
            row.EffectBasePoints = points[eff];
            AddSpellEffectEntry(&row);
        }
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
    }

    // The client's numbers: Death's Embrace 1 / 2 / 3 on Drain Life's heal, 4 / 8 / 12 on the damage, 25 on the first
    // rank alone; Soul Siphon 3 / 6 and 9 / 18.
    inline void StoreTalents()
    {
        StoreTalent(s_deathsEmbrace[0], DEATHS_EMBRACE_1, 1, 4, 25);
        StoreTalent(s_deathsEmbrace[1], DEATHS_EMBRACE_2, 2, 8, 0);
        StoreTalent(s_deathsEmbrace[2], DEATHS_EMBRACE_3, 3, 12, 0);
        StoreTalent(s_soulSiphon[0], SOUL_SIPHON_1, 3, 9, 0);
        StoreTalent(s_soulSiphon[1], SOUL_SIPHON_2, 6, 18, 0);
    }

    // The spells the tests hold, with only their ids in the spell store.
    inline uint32 const HELD_DRAIN_TALENTS[] =
    {
        CORRUPTION, BANE_OF_AGONY, BANE_OF_DOOM, SEED_OF_CORRUPTION, UNSTABLE_AFFLICTION, HAUNT, SHADOW_EMBRACE_1,
        SHADOW_EMBRACE_2, SHADOW_EMBRACE_3, 1490, 702, 1714, 18223, FEAR, 5484, 6789, NIGHTMARE_1, NIGHTMARE_2, DRAIN_LIFE,
        DRAIN_LIFE_SOULBURN, DRAIN_SOUL, SHADOWFLAME_DOT, JINX_1, JINX_2
    };

    inline ServerSpell s_held_drain_talents[sizeof(HELD_DRAIN_TALENTS) / sizeof(HELD_DRAIN_TALENTS[0])];

    // Puts the held spells into the spell store.
    inline void StoreHeldForDrainTalents()
    {
        for (std::size_t i = 0; i < sizeof(HELD_DRAIN_TALENTS) / sizeof(HELD_DRAIN_TALENTS[0]); ++i)
        {
            s_held_drain_talents[i].Entry().ID = HELD_DRAIN_TALENTS[i];
            sSpellStore.SetEntry(HELD_DRAIN_TALENTS[i], &s_held_drain_talents[i].Entry());
        }
    }

    // Takes the held spells and the talents out of the spell store again (the talents' effect rows stay in the effect
    // map, unreachable without their spell rows).
    inline void ForgetStored()
    {
        for (uint32 spellId : HELD_DRAIN_TALENTS)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
        for (uint32 spellId : { DEATHS_EMBRACE_1, DEATHS_EMBRACE_2, DEATHS_EMBRACE_3, SOUL_SIPHON_1, SOUL_SIPHON_2 })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // A holder of `spellId`, from the store, cast by `target` on itself, put in its map.
    inline void Hold(uint32 spellId, BareCreature& target)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &target, NULL, NULL);
        target.HoldAura(spellId, *holder);
    }

    // The holders a test made, deleted with it; declared after the creatures that hold them, so they go first.
    class Holders
    {
        public:
            ~Holders()
            {
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
            }

            // A holder of `spellId` on `target`, cast by `caster`, put in the map.
            void Hold(uint32 spellId, BareCreature& target, BareCreature& caster)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &caster, NULL, NULL);
                target.HoldAura(spellId, *holder);
                m_held.push_back(holder);
            }

        private:
            std::vector<SpellAuraHolder*> m_held;
    };

    inline bool Near(float value, float expected)
    {
        return std::fabs(value - expected) < 1e-5f;
    }

    // The text of a file of src/game, read whole; empty when it cannot be read.
    inline std::string GameFile(char const* folder, char const* name)
    {
        std::filesystem::path const path = std::filesystem::path(MANGOS_TEST_DATA_DIR) / ".." / ".." / "game" / folder / name;
        std::ifstream file(path.string().c_str(), std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }

    // The multiplier the damage-done row `key` of the game's table makes of 1 for the damage of `spellId` that `caster`
    // deals `victim`, dispatched as the engine dispatches it.
    inline float DoneFor(uint32 key, uint32 spellId, BareCreature& caster, BareCreature& victim)
    {
        SpellRowStorage storage;
        float mod = 1.0f;
        DamageDoneContext ctx(caster, victim, SpellRow(storage, spellId), DOT, mod);
        CHECK(SpellHandlerRegistry::Game().Dispatch<DamageDoneHook>(key, ctx).IsContinue());
        return mod;
    }

    uint32 const FEL_ARMOR = 28176;

    uint32 const TARGET_LINK = 85767;

    uint32 const WARLOCK_LINK = 85768;

    // Stand-ins for Shadow Bolt, Corruption, Rain of Fire's hit and Rain of Fire: ids no other test or store holds, since the
    // effect table the tests add to is global.
    uint32 const SHADOW_BOLT_FEL_ARMOR_DARK_INTENT = 3000001;

    uint32 const CORRUPTION_FEL_ARMOR_DARK_INTENT = 3000002;

    // The flags of a harmful spell's hit, of a damage over time's tick, of a heal over time's tick, of a helpful spell's
    // hit and of a swing, and the extras that go with them.
    uint32 const HIT = PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT;

    uint32 const TICK = PROC_FLAG_ON_DO_PERIODIC;

    uint32 const HELP = PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL;

    uint32 const TAKEN_TICK = PROC_FLAG_ON_TAKE_PERIODIC;

    uint32 const SWING = PROC_FLAG_SUCCESSFUL_MELEE_HIT;

    uint32 const NORMAL = PROC_EX_NORMAL_HIT;

    uint32 const CRIT = PROC_EX_CRITICAL_HIT;

    uint32 const HEAL_TICK = PROC_EX_PERIODIC_POSITIVE;

    // The check-proc row of `spellId` for an event of `procSpell` held by `owner`.
    inline bool CheckProc(uint32 spellId, BareCreatureLeavingAuras& owner, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx,
                   uint32 damage)
    {
        SpellRowStorage auraRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, spellId), AuraHandle(holder), procSpell, procFlag, procEx,
                             damage);
        SpellHandlerOutcome<bool> outcome = SpellHandlerRegistry::Game().Dispatch<CheckProcHook>(spellId, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }

    // The on-proc row of `spellId` for an event of `procSpell` at effect `index` of the aura held by `owner`, whose
    // amount is `amount`.
    inline SpellAuraProcResult OnProcWithProcFlags(uint32 spellId, BareCreatureLeavingAuras& owner, SpellEffectIndex index, SpellEntry const* procSpell,
                               uint32 procFlag, uint32 procEx, uint32 damage, int32 amount)
    {
        SpellRowStorage auraRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        std::shared_ptr<SpellCooldownMgr> const cooldowns = MakeTestCooldowns();
        OnProcContext ctx(owner, NULL, SpellRow(auraRow, spellId), index, AuraHandle(holder), procSpell, procFlag,
                          procEx, damage, amount, ObjectGuid(), 0, NULL, *cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<OnProcHook>(spellId, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }

    uint32 const FIRE_AND_BRIMSTONE_1 = 47266;

    uint32 const FIRE_AND_BRIMSTONE_2 = 47267;

    uint32 const FIRE_AND_BRIMSTONE_3 = 47268;

    uint32 const IMPROVED_SEARING_PAIN_1 = 17927;

    uint32 const IMPROVED_SEARING_PAIN_2 = 17929;

    uint32 const SEARING_PAIN = 5676;

    uint32 const SOULBURN = 74434;

    uint32 const SHADOWBURN = 17877;

    uint32 const SHADOWBURN_MARKER = 29341;

    uint32 const GLYPH_OF_SHADOWBURN = 56229;

    inline StoredTalent s_fireAndBrimstone[3];

    inline StoredTalent s_improvedSearingPain[2];

    // Puts the talent `spellId` into the stores with the base points of its three effects (0 for an effect the rank lacks)
    // and the aura kind of its first.
    inline void StoreTalentWithFirstAura(StoredTalent& rows, uint32 spellId, int32 first, int32 second, int32 third, uint32 firstAura)
    {
        int32 const points[3] = { first, second, third };
        rows.spell.Entry().ID = spellId;
        for (uint32 eff = 0; eff < 3; ++eff)
        {
            SpellEffectEntry& row = eff == 0 ? rows.spell.effect : rows.more[eff - 1];
            row = SpellEffectEntry();
            row.SpellID = spellId;
            row.EffectIndex = eff;
            row.Effect = points[eff] ? SPELL_EFFECT_APPLY_AURA : 0;
            row.EffectAura = eff == 0 ? firstAura : 0;
            row.EffectBasePoints = points[eff];
            row.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
            AddSpellEffectEntry(&row);
        }
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
    }

    // The client's numbers: Fire and Brimstone 5 / 10 / 15 on the first effect; Improved Searing Pain 20 and 40 on the first,
    // the percent of health, 25, on the first rank's second.
    inline void StoreFireTalents()
    {
        StoreTalentWithFirstAura(s_fireAndBrimstone[0], FIRE_AND_BRIMSTONE_1, 5, 5, 0, SPELL_AURA_DUMMY);
        StoreTalentWithFirstAura(s_fireAndBrimstone[1], FIRE_AND_BRIMSTONE_2, 10, 10, 0, SPELL_AURA_DUMMY);
        StoreTalentWithFirstAura(s_fireAndBrimstone[2], FIRE_AND_BRIMSTONE_3, 15, 15, 0, SPELL_AURA_DUMMY);
        StoreTalentWithFirstAura(s_improvedSearingPain[0], IMPROVED_SEARING_PAIN_1, 20, 25, 0, SPELL_AURA_DUMMY);
        StoreTalentWithFirstAura(s_improvedSearingPain[1], IMPROVED_SEARING_PAIN_2, 40, 0, 0, SPELL_AURA_DUMMY);
    }

    // The spells the tests hold, with only their ids in the spell store.
    inline uint32 const HELD_FIRE_TALENTS[] = { IMMOLATE, SOULBURN, GLYPH_OF_SHADOWBURN };

    inline ServerSpell s_held_fire_talents[sizeof(HELD_FIRE_TALENTS) / sizeof(HELD_FIRE_TALENTS[0])];

    // Puts the held spells into the spell store.
    inline void StoreHeldForFireTalents()
    {
        for (std::size_t i = 0; i < sizeof(HELD_FIRE_TALENTS) / sizeof(HELD_FIRE_TALENTS[0]); ++i)
        {
            s_held_fire_talents[i].Entry().ID = HELD_FIRE_TALENTS[i];
            sSpellStore.SetEntry(HELD_FIRE_TALENTS[i], &s_held_fire_talents[i].Entry());
        }
    }

    // Takes the held spells and the talents out of the spell store again (the talents' effect rows stay in the effect
    // map, unreachable without their spell rows).
    inline void ForgetStoredForFireTalents()
    {
        for (uint32 spellId : HELD_FIRE_TALENTS)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
        for (uint32 spellId : { FIRE_AND_BRIMSTONE_1, FIRE_AND_BRIMSTONE_2, FIRE_AND_BRIMSTONE_3, IMPROVED_SEARING_PAIN_1,
                                IMPROVED_SEARING_PAIN_2 })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // A holder of `spellId` on `target`, from the spell store, put there by itself, with no aura.
    inline void HoldTargetFirst(BareCreature& target, uint32 spellId)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &target, NULL, NULL);
        target.HoldAura(spellId, *holder);
    }

    uint32 const BANE_OF_HAVOC = 80240;

    inline uint32 const CREATURE_UNSTABLE_AFFLICTIONS[] = { 34439, 35183 };

    /// The periodic effect of Unstable Affliction and the dummy effect of Haunt: the effects whose script words hold the
    /// backlash and the heal.
    SpellEffectIndex const SCRIPT_WORD = EFFECT_INDEX_1;

    /// Every way a holder leaves its unit.
    inline AuraRemoveMode const MODES[] =
    {
        AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL,
        AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_DELETE, AURA_REMOVE_BY_SHIELD_BREAK, AURA_REMOVE_BY_EXPIRE,
        AURA_REMOVE_BY_TRACKING, AURA_REMOVE_BY_TARGET_LIMIT, AURA_REMOVE_BY_DAMAGE,
    };

    inline uint32 const HELD_HAUNT_UA[] = { HAUNT, UNSTABLE_AFFLICTION };

    inline ServerSpell s_held_haunt_ua[2];

    // Puts the two spells into the spell store, with only their ids.
    inline void StoreHeldForHauntUa()
    {
        for (uint32 i = 0; i < 2; ++i)
        {
            s_held_haunt_ua[i].Entry().ID = HELD_HAUNT_UA[i];
            sSpellStore.SetEntry(HELD_HAUNT_UA[i], &s_held_haunt_ua[i].Entry());
        }
    }

    // Takes them out of the spell store again.
    inline void ForgetHeldForHauntUa()
    {
        for (uint32 spellId : HELD_HAUNT_UA)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // A holder of `spellId` on `target`, cast by `caster`, put in the map.
    inline SpellAuraHolder* HoldFromCaster(uint32 spellId, BareCreature& target, BareCreature& caster)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &caster, NULL, NULL);
        target.HoldAura(spellId, *holder);
        return holder;
    }

    uint32 const DEMON_ARMOR = 687;

    uint32 const NETHER_WARD_TALENT = 91713;

    uint32 const NETHER_PROTECTION_RANK_1 = 30299;

    uint32 const NETHER_PROTECTION_RANK_2 = 30301;

    uint32 const CONSUME_SHADOWS = 17767;

    uint32 const DECIMATION_RANK_1 = 63156;

    uint32 const DECIMATION_RANK_2 = 63158;

    uint32 const CHEAT_DEATH = 28845;

    // A Spell.dbc row with only its id and school mask, which the contexts name; it is not in the spell store.
    inline SpellEntry const& SpellRowOfSchool(SpellRowStorage& storage, uint32 spellId, uint32 schoolMask = 0)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        row->SchoolMask = schoolMask;
        return *row;
    }

    // The on-proc row of `spellId` for an event of `procSpellId` (school mask `schoolMask`; 0 for no spell) that dealt
    // `damage`, at effect `index` of the aura held by `owner`, whose amount is `amount`, `victim` the other unit of the
    // event (NULL for none).
    inline SpellAuraProcResult OnProcWithSchoolMask(uint32 spellId, BareCreature& owner, BareCreature* victim, SpellEffectIndex index,
                               uint32 procSpellId, uint32 schoolMask, int32 amount, uint32 damage)
    {
        SpellRowStorage auraRow;
        SpellRowStorage procRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        std::shared_ptr<SpellCooldownMgr> const cooldowns = MakeTestCooldowns();
        SpellEntry const* procSpell = procSpellId ? &SpellRowOfSchool(procRow, procSpellId, schoolMask) : NULL;
        OnProcContext ctx(owner, victim, SpellRowOfSchool(auraRow, spellId), index, AuraHandle(holder), procSpell,
                          PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, amount, ObjectGuid(), 0,
                          NULL, *cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<OnProcHook>(spellId, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }

    // What the check-proc row of `spellId` answers for an event that dealt `damage`, of which an absorb took `absorbed`,
    // on `owner`, with `victim` the other unit of the event: 1 for Continue, 0 for Return(false), -1 for Return(true) and
    // -2 for a spell with no row.
    inline int CheckProcWithVictim(uint32 spellId, BareCreature& owner, BareCreature* victim, uint32 damage, uint32 absorbed)
    {
        SpellRowStorage auraRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        CheckProcContext ctx(owner, victim, SpellRowOfSchool(auraRow, spellId), AuraHandle(holder), NULL,
                             PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, absorbed);
        SpellHandlerOutcome<bool> outcome = SpellHandlerRegistry::Game().Dispatch<CheckProcHook>(spellId, ctx);
        if (outcome.IsContinue())
        {
            return 1;
        }
        if (!outcome.IsReturn())
        {
            return -2;
        }
        return outcome.GetValue() ? -1 : 0;
    }

    uint32 const FIREBOLT = 3110;

    // The guid parts of the Imp and its owner the tests stand up.
    uint32 const IMP_ENTRY = 416;

    uint32 const EBON_IMP_SUMMON = 18662;

    uint32 const CURSE_OF_WEAKNESS = 702;

    uint32 const CURSE_OF_THE_ELEMENTS = 1490;

    uint32 const CURSE_OF_TONGUES = 1714;

    uint32 const CURSE_OF_EXHAUSTION = 18223;

    uint32 const CAMEL_ENTRY = 50249;

    // Spells of the tests' own: Life Tap's numbers (effect 1: 120, effect 2: 15), Bane of Doom's chance (effect 1: 20),
    // a summon and an aura, and the rows the specifics are read from.
    uint32 const TAP_ROW = 94510;

    uint32 const DOOM_ROW = 94511;

    uint32 const SUMMON_ROW = 94512;

    uint32 const AURA_ROW = 94513;

    uint32 const OPTIONS_WARLOCK = 94520;

    uint32 const OPTIONS_TONGUES = 94521;

    uint32 const OPTIONS_PRIEST = 94522;

    uint32 const OPTIONS_FAERIE_FIRE = 94523;

    uint32 const CATEGORIES_CURSE = 94530;

    uint32 const CATEGORIES_NONE = 94531;

    // The test spells' effect rows, put in the effect table once: Life Tap's second and third effects (120 and 15),
    // Bane of Doom's second (20), a summon's first and an aura's first.
    inline void StoreTestEffects()
    {
        static SpellEffectEntry tapMana;
        static SpellEffectEntry tapCost;
        static SpellEffectEntry doomChance;
        static SpellEffectEntry summon;
        static SpellEffectEntry aura;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        StoreEffect(tapMana, TAP_ROW, EFFECT_INDEX_1, 0, 120);
        StoreEffect(tapCost, TAP_ROW, EFFECT_INDEX_2, 0, 15);
        StoreEffect(doomChance, DOOM_ROW, EFFECT_INDEX_1, 0, 20);
        StoreEffect(summon, SUMMON_ROW, EFFECT_INDEX_0, SPELL_EFFECT_SUMMON, 1);
        StoreEffect(aura, AURA_ROW, EFFECT_INDEX_0, SPELL_EFFECT_APPLY_AURA, 1);
    }

    struct SpecificRow
    {
        uint32 spellId;
        uint32 options;
        uint32 categories;
        SpellSpecific specific;
    };

    inline SpellClassOptionsEntry s_optionsWarlock;

    inline SpellClassOptionsEntry s_optionsTongues;

    inline SpellClassOptionsEntry s_optionsPriest;

    inline SpellClassOptionsEntry s_optionsFaerieFire;

    inline SpellCategoriesEntry s_categoriesCurse;

    inline SpellCategoriesEntry s_categoriesNone;

    inline ServerSpell s_stored[16];

    inline uint32 s_storedIds[16];

    inline std::size_t s_storedCount = 0;

    // The class options and categories the rows name, put in their stores once.
    inline void StoreOptions()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        s_optionsWarlock.SpellClassSet = SPELLFAMILY_WARLOCK;
        s_optionsWarlock.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0);
        sSpellClassOptionsStore.SetEntry(OPTIONS_WARLOCK, &s_optionsWarlock);
        s_optionsTongues.SpellClassSet = SPELLFAMILY_WARLOCK;
        s_optionsTongues.SpellClassMask = ClassFamilyMask(UI64LIT(0x80000000), 2048);
        sSpellClassOptionsStore.SetEntry(OPTIONS_TONGUES, &s_optionsTongues);
        s_optionsPriest.SpellClassSet = SPELLFAMILY_PRIEST;
        s_optionsPriest.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0);
        sSpellClassOptionsStore.SetEntry(OPTIONS_PRIEST, &s_optionsPriest);
        s_optionsFaerieFire.SpellClassSet = SPELLFAMILY_DRUID;
        s_optionsFaerieFire.SpellClassMask = ClassFamilyMask(UI64LIT(0x400), 0);
        sSpellClassOptionsStore.SetEntry(OPTIONS_FAERIE_FIRE, &s_optionsFaerieFire);
        s_categoriesCurse.DispelType = DISPEL_CURSE;
        sSpellCategoriesStore.SetEntry(CATEGORIES_CURSE, &s_categoriesCurse);
        s_categoriesNone.DispelType = DISPEL_NONE;
        sSpellCategoriesStore.SetEntry(CATEGORIES_NONE, &s_categoriesNone);
    }

    // Puts the spell of each row into the spell store with the options and categories the row names.
    inline void StoreRows(SpecificRow const* rows, std::size_t count)
    {
        StoreOptions();
        for (std::size_t i = 0; i < count; ++i)
        {
            SpellEntry& entry = s_stored[s_storedCount].Entry();
            entry.ID = rows[i].spellId;
            entry.ClassOptionsID = rows[i].options;
            entry.CategoriesID = rows[i].categories;
            sSpellStore.SetEntry(rows[i].spellId, &entry);
            s_storedIds[s_storedCount] = rows[i].spellId;
            ++s_storedCount;
        }
    }

    // Takes every spell StoreRows put out of the spell store again.
    inline void ForgetRowsForLifeTapCurses()
    {
        for (std::size_t i = 0; i < s_storedCount; ++i)
        {
            sSpellStore.SetEntry(s_storedIds[i], NULL);
        }
        s_storedCount = 0;
    }

    struct CurseCut
    {
        uint32 spellId;
        int32 playerMs;
        int32 (*cut)(int32 left);
        int32 (*time)();
    };

    inline CurseCut const CUTS[] =
    {
        { CURSE_OF_THE_ELEMENTS, 120000, &Warlock::CurseOfTheElementsCut, &Warlock::CurseOfTheElementsPlayerMs },
        { CURSE_OF_TONGUES,      12000,  &Warlock::CurseOfTonguesCut,     &Warlock::CurseOfTonguesPlayerMs },
        { CURSE_OF_EXHAUSTION,   10000,  &Warlock::CurseOfExhaustionCut,  &Warlock::CurseOfExhaustionPlayerMs },
    };

    uint32 const MANA_FEED_PASSIVE = 91702;

    uint32 const VICTIM_COUNTER_PROC_TALENTS = 600073;

    uint32 const EVERLASTING_RANK_1 = 47201;

    uint32 const EVERLASTING_RANK_2 = 47202;

    uint32 const EVERLASTING_RANK_3 = 47203;

    uint32 const PANDEMIC_RANK_1 = 85099;

    uint32 const PANDEMIC_RANK_2 = 85100;

    inline ServerSpell s_everlasting[3];

    inline SpellAuraOptionsEntry s_everlastingOptions[3];

    inline ServerSpell s_pandemic[2];

    inline SpellEffectEntry s_drainSoulThird;

    // Puts the three ranks of Everlasting Affliction into the spell store with the proc chances of the client's data
    // (33, 66, 100), and the two ranks of Pandemic with the first effect's value of the client's data (a dummy effect of
    // 50 and 100), and gives Drain Soul's third effect (25) to its id, which the tick row reads.
    inline void StoreRefreshTalents()
    {
        uint32 const ranks[3] = { EVERLASTING_RANK_1, EVERLASTING_RANK_2, EVERLASTING_RANK_3 };
        uint32 const chances[3] = { 33, 66, 100 };
        for (uint32 i = 0; i < 3; ++i)
        {
            s_everlasting[i].Entry().ID = ranks[i];
            s_everlasting[i].Entry().AuraOptionsID = ranks[i];
            s_everlastingOptions[i] = SpellAuraOptionsEntry();
            s_everlastingOptions[i].ProcChance = chances[i];
            sSpellAuraOptionsStore.SetEntry(ranks[i], &s_everlastingOptions[i]);
            sSpellStore.SetEntry(ranks[i], &s_everlasting[i].Entry());
        }
        uint32 const pandemic[2] = { PANDEMIC_RANK_1, PANDEMIC_RANK_2 };
        int32 const values[2] = { 50, 100 };
        for (uint32 i = 0; i < 2; ++i)
        {
            s_pandemic[i].Entry().ID = pandemic[i];
            s_pandemic[i].effect = SpellEffectEntry();
            s_pandemic[i].effect.SpellID = pandemic[i];
            s_pandemic[i].effect.EffectIndex = EFFECT_INDEX_0;
            s_pandemic[i].effect.Effect = SPELL_EFFECT_DUMMY;
            s_pandemic[i].effect.EffectBasePoints = values[i];
            sSpellStore.SetEntry(pandemic[i], &s_pandemic[i].Entry());
            AddSpellEffectEntry(&s_pandemic[i].effect);
        }
        s_drainSoulThird = SpellEffectEntry();
        s_drainSoulThird.SpellID = DRAIN_SOUL;
        s_drainSoulThird.EffectIndex = EFFECT_INDEX_2;
        s_drainSoulThird.EffectBasePoints = 25;
        AddSpellEffectEntry(&s_drainSoulThird);
    }

    uint32 const SOULSTONE_RESURRECTION = 20707;

    uint32 const RESURRECTION = 95750;
}

#endif
