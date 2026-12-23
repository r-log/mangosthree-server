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

#ifndef MANGOS_HARNESS_STAGEDSHAMANSCENARIO_H
#define MANGOS_HARNESS_STAGEDSHAMANSCENARIO_H

#include "StagedCasterScenario.h"
#include "entities/creature/Totem.h"
#include "entities/creature/Pet.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/world/ObjectMgr.h"

#include <algorithm>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <list>
#include <string>
#include <vector>

/**
 * @file StagedShamanScenario.h
 * @brief StagedShamanScenario, the base of every shaman scenario: a StagedCasterScenario that stages a shaman
 * (CLASS_SHAMAN: a dwarf, since the class has no human; both are Alliance, as the friend a scenario stages is), with the
 * totems' and the elementals' creature entries, a totem dropped by its summon spell and read, the guardians a shaman
 * summons found and read, and the fingerprints of what a totem casts or carries. Every ScenariosShaman<Topic>.cpp under
 * Harness/scenarios/shaman/ derives from it (through ShamanScenarioHelpers.h); the later waves extend it.
 *
 * It names no spells/classes/shaman/ header and calls no Shaman:: leaf, and it reads a totem's second spell through the
 * creature template and Creature::HasSpell, so that it builds on master as on the head (the box builds master with the
 * wave's scenario files for the BUG lines).
 */

namespace Harness
{
    /**
     * What every shaman scenario shares: a level 85 shaman staged as StagedCasterScenario stages him, with
     *  - the creature entries of the totems, the elemental totems, the elementals and the wolf;
     *  - a totem dropped by its summon spell (DropTotem: he casts it at himself, triggered, his mana set to its maximum
     *    first), found in its slot (TotemIn), read (ReadTotem, TotemText) and ended with the rest (EndTotems:
     *    Unit::UnsummonAllTotems), so that a run leaves no totem;
     *  - a guardian of his found (GuardianOf, Alive: a guardian is a Pet, which the map keeps among a cell's world
     *    objects, so Cell::VisitAllObjects), read (ReadGuardian, GuardianText) and ended (EndGuardians: Pet::Unsummon in
     *    its delete mode, so that no `character_pet` row is left);
     *  - TotemPrints, the fingerprints of what the totems cast or carry, a scenario that drops a totem appends them to
     *    its Prints(): RunStep refuses every step while a holder that can proc on the shaman or the Camel is not
     *    fingerprinted. The shaman's own spells are the scenario's to print.
     * No pet number or guid is read into a trace or a note.
     */
    class StagedShamanScenario : public StagedCasterScenario
    {
    public:
        StagedShamanScenario(char const* name, int order, char const* ownCategory)
            : StagedCasterScenario(name, order, ownCategory, CLASS_SHAMAN) {}

    protected:
        /// The creature entries of the totems.
        static constexpr uint32 kHealingStreamTotem = 3527;
        static constexpr uint32 kMagmaTotem = 5929;
        static constexpr uint32 kFlametongueTotem = 5950;
        static constexpr uint32 kWrathOfAirTotem = 15447;
        static constexpr uint32 kStrengthOfEarthTotem = 5874;
        static constexpr uint32 kStoneskinTotem = 5873;
        static constexpr uint32 kManaSpringTotem = 3573;
        static constexpr uint32 kElementalResistanceTotem = 5927;
        static constexpr uint32 kWindfuryTotem = 6112;
        static constexpr uint32 kGroundingTotem = 5925;
        static constexpr uint32 kSearingTotem = 2523;
        static constexpr uint32 kTremorTotem = 5913;
        static constexpr uint32 kEarthbindTotem = 2630;
        static constexpr uint32 kStoneclawTotem = 3579;
        static constexpr uint32 kTranquilMindTotem = 47069;
        static constexpr uint32 kManaTideTotem = 10467;
        /// The creature entries of the elemental totems, the elementals they summon and the wolf of Feral Spirit.
        static constexpr uint32 kFireElementalTotem = 15439;
        static constexpr uint32 kEarthElementalTotem = 15430;
        static constexpr uint32 kFireElemental = 15438;
        static constexpr uint32 kEarthElemental = 15352;
        static constexpr uint32 kSpiritWolf = 29264;

        /// The yards within which Alive looks for a creature of an entry.
        static constexpr float kSearchYards = 60.0f;

        /// The spells that put a shaman's totems down, as they are cast at himself, triggered.
        static constexpr uint32 kHealingStreamTotemSpell = 5394;
        static constexpr uint32 kElementalResistanceTotemSpell = 8184;
        static constexpr uint32 kTranquilMindTotemSpell = 87718;
        static constexpr uint32 kManaTideTotemSpell = 16190;

        /// `spell` cast by him at himself, triggered, his mana set to its maximum first: a totem's summon, as a totem is
        /// put down by the cast.
        static void DropTotem(Player& p, uint32 spell)
        {
            p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
            p.CastSpell(&p, spell, true);
        }

        /// The totem in his slot `slot` (0 fire, 1 earth, 2 water, 3 air); NULL for an empty slot.
        static Totem* TotemIn(Player& p, uint32 slot)
        {
            return slot < MAX_TOTEM_SLOT ? p.GetTotem(TotemSlot(slot)) : NULL;
        }

        /// The first totem of his, by slot (fire, earth, water, air); NULL when he has none. A scenario that drops one
        /// totem does not name its slot.
        static Totem* FirstTotem(Player& p)
        {
            for (uint32 slot = 0; slot < MAX_TOTEM_SLOT; ++slot)
            {
                if (Totem* totem = TotemIn(p, slot))
                {
                    return totem;
                }
            }
            return NULL;
        }

        /// Every totem of his ended, so that the run leaves none.
        static void EndTotems(Player* p)
        {
            if (p)
            {
                p->UnsummonAllTotems();
            }
        }

        /// What a totem holds: its creature entry; its spells 1 and 2 as the creature template names them
        /// (creature_template_spells; 0 for none) and whether it loaded its second spell among its own (Creature::HasSpell);
        /// its type (0 passive, 1 active, 2 statue), its level, faction, unit flags and health, and whether it has time
        /// left (the time itself is not read: no clock value reaches a trace).
        struct TotemRead
        {
            bool present = false;
            uint32 entry = 0;
            uint32 spell1 = 0;
            uint32 spell2 = 0;
            bool loadsSpell2 = false;
            uint32 type = 0;
            uint32 level = 0;
            uint32 faction = 0;
            uint32 flags = 0;
            uint32 health = 0;
            uint32 maxHealth = 0;
            bool hasTimeLeft = false;
        };

        /// `totem`'s TotemRead; none (present false) for a null pointer.
        static TotemRead ReadTotem(Totem* totem)
        {
            TotemRead read;
            if (!totem)
            {
                return read;
            }
            read.present = true;
            read.entry = totem->GetEntry();
            if (CreatureTemplateSpells const* spells = ObjectMgr::GetCreatureTemplateSpells(read.entry))
            {
                read.spell1 = spells->spells[0];
                read.spell2 = spells->spells[1];
            }
            read.loadsSpell2 = read.spell2 && totem->HasSpell(read.spell2);
            read.type = uint32(totem->GetTotemType());
            read.level = totem->getLevel();
            read.faction = totem->getFaction();
            read.flags = totem->GetUInt32Value(UNIT_FIELD_FLAGS);
            read.health = totem->GetHealth();
            read.maxHealth = totem->GetMaxHealth();
            read.hasTimeLeft = totem->GetTotemDuration() > 0;
            return read;
        }

        /// `totem`'s numbers as a trace prints them.
        static std::string TotemText(TotemRead const& totem)
        {
            if (!totem.present)
            {
                return "no totem";
            }
            char buf[256];
            snprintf(buf, sizeof(buf),
                     "totem %u: spell 1 %u, spell 2 %u (%s), type %u, level %u, faction %u, flags 0x%x, health %u of %u, %s",
                     totem.entry, totem.spell1, totem.spell2, totem.loadsSpell2 ? "loaded" : "not loaded", totem.type, totem.level,
                     totem.faction, totem.flags, totem.health, totem.maxHealth, totem.hasTimeLeft ? "time left" : "no time left");
            return buf;
        }

        /// The live creatures of `entry` within kSearchYards of `p`. A guardian is a Pet, which the map keeps among a
        /// cell's world objects (Map::AddToGrid), so Cell::VisitAllObjects searches both stores.
        static std::vector<Creature*> Alive(Player* p, uint32 entry)
        {
            std::vector<Creature*> out;
            if (!p || !p->IsInWorld())
            {
                return out;
            }
            std::list<Creature*> found;
            MaNGOS::AllCreaturesOfEntryInRangeCheck entryInRange(p, entry, kSearchYards);
            MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> entrySearcher(found, entryInRange);
            Cell::VisitAllObjects(p, entrySearcher, kSearchYards);
            for (Creature* creature : found)
            {
                if (creature->IsAlive())
                {
                    out.push_back(creature);
                }
            }
            return out;
        }

        /// The guardian of `entry` he has; NULL for none.
        static Pet* GuardianOf(Player& p, uint32 entry)
        {
            return p.FindGuardianWithEntry(entry);
        }

        /// Every guardian of `entry` he has ended (Pet::Unsummon in its delete mode); answers how many.
        static uint32 EndGuardians(Player* p, uint32 entry)
        {
            uint32 ended = 0;
            while (p && ended < 400)
            {
                Pet* guardian = p->FindGuardianWithEntry(entry);
                if (!guardian)
                {
                    break;
                }
                guardian->Unsummon(PET_SAVE_AS_DELETED);
                ++ended;
            }
            return ended;
        }

        /// What a guardian holds of what it takes of its shaman: whether it is his (its owner is him; the guid is never
        /// printed), its level, its maximum health and mana, its bonus damage (Pet::GetBonusDamage), its weapon damage
        /// (the unit fields' main-hand minimum and maximum, whole numbers) and its main-hand swing time in milliseconds.
        struct GuardianRead
        {
            bool present = false;
            bool his = false;
            uint32 level = 0;
            uint32 maxHealth = 0;
            uint32 maxMana = 0;
            int32 bonusDamage = 0;
            int32 minDamage = 0;
            int32 maxDamage = 0;
            uint32 swing = 0;
        };

        /// `guardian`'s GuardianRead for `p`; none (present false) for a null pointer.
        static GuardianRead ReadGuardian(Player const& p, Pet* guardian)
        {
            GuardianRead read;
            if (!guardian)
            {
                return read;
            }
            read.present = true;
            read.his = guardian->GetOwnerGuid() == p.GetObjectGuid();
            read.level = guardian->getLevel();
            read.maxHealth = guardian->GetMaxHealth();
            read.maxMana = guardian->GetMaxPower(POWER_MANA);
            read.bonusDamage = guardian->GetBonusDamage();
            read.minDamage = int32(guardian->GetFloatValue(UNIT_FIELD_MINDAMAGE));
            read.maxDamage = int32(guardian->GetFloatValue(UNIT_FIELD_MAXDAMAGE));
            read.swing = guardian->GetAttackTime(BASE_ATTACK);
            return read;
        }

        /// `guardian`'s numbers as a trace prints them.
        static std::string GuardianText(GuardianRead const& guardian)
        {
            if (!guardian.present)
            {
                return "no guardian";
            }
            char buf[224];
            snprintf(buf, sizeof(buf),
                     "guardian %s his: level %u, maximum health %u, maximum mana %u, bonus damage %d, weapon damage %d to %d, swing %u ms",
                     guardian.his ? "is" : "is not", guardian.level, guardian.maxHealth, guardian.maxMana, guardian.bonusDamage,
                     guardian.minDamage, guardian.maxDamage, guardian.swing);
            return buf;
        }

        /// The fingerprints of `ids`, in AllTotemPrints' order.
        static std::vector<SpellPrint> TotemPrintsOf(std::initializer_list<uint32> ids)
        {
            std::vector<SpellPrint> picked;
            for (SpellPrint const& print : AllTotemPrints())
            {
                if (std::find(ids.begin(), ids.end(), print.spell) != ids.end())
                {
                    picked.push_back(print);
                }
            }
            return picked;
        }

        /// The fingerprints of what the totems of the first wave cast or carry (every print of the table but the crit
        /// aura's, which a scenario's staging holds): Healing Stream's aura, its tick and its heal, Elemental Resistance,
        /// Tranquil Mind and Mana Tide's aura and its trigger, with the summons and talents that name them.
        static std::vector<SpellPrint> TotemPrints()
        {
            std::vector<SpellPrint> picked;
            for (SpellPrint const& print : AllTotemPrints())
            {
                if (print.spell != kCritAura)
                {
                    picked.push_back(print);
                }
            }
            return picked;
        }

        /// TotemPrints appended to `prints`, the spells `prints` already holds left out.
        static void AppendTotemPrints(std::vector<SpellPrint>& prints)
        {
            for (SpellPrint const& print : TotemPrints())
            {
                bool held = false;
                for (SpellPrint const& have : prints)
                {
                    held = held || have.spell == print.spell;
                }
                if (!held)
                {
                    prints.push_back(print);
                }
            }
        }

    private:
        /// Every spell a totem of the first wave casts or carries, once, and the summons and talents that name them, each
        /// as prints.py writes it from the client data: Healing Stream Totem's summon (5394), aura (5672), tick (52041) and
        /// heal (52042), the tick's script effect 98856, Soothing Rains (16187, 16205), Glyph of Healing Stream Totem
        /// (55456), Elemental Resistance (8185) and its summon (8184), Totem of Tranquil Mind (87718) and its aura
        /// (87717), Mana Tide Totem (16190), its aura (16191) and the spell the aura triggers (39610), and the crit aura (23434).
        static std::vector<SpellPrint> const& AllTotemPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 5394: 26 fields, fnv 5971b658
                { 5394, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3527 }, { "eff0.EffectMiscValue_1", 82 }, { "eff0.ImplicitTarget_0", 42 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5672: 26 fields, fnv 1b8a4f33
                { 5672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1034509982 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 52041 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 52041: 26 fields, fnv f70c7206
                { 52041, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 20 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 52042: 26 fields, fnv aef20495
                { 52042, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBonusCoefficient", 1034509982 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 98856: 26 fields, fnv 22591947
                { 98856, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16187: 49 fields, fnv a69199e2
                { 16187, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 8388608 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16205: 49 fields, fnv c9414753
                { 16205, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 8388608 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55456: 49 fields, fnv 171e90a7
                { 55456, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8185: 26 fields, fnv 3b1a09e1
                { 8185, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 143 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8184: 26 fields, fnv 095e3066
                { 8184, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5927 }, { "eff0.EffectMiscValue_1", 82 }, { "eff0.ImplicitTarget_0", 42 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 87718: 26 fields, fnv 1c6f12a3
                { 87718, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 47069 }, { "eff0.EffectMiscValue_1", 82 }, { "eff0.ImplicitTarget_0", 42 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 87717: 26 fields, fnv f955b323
                { 87717, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 149 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16190: 49 fields, fnv ccf533a9
                { 16190, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10467 }, { "eff0.EffectMiscValue_1", 82 }, { "eff0.ImplicitTarget_0", 42 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16191: 49 fields, fnv ffc56553
                { 16191, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectMiscValue_1", 16 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 39610 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 39610: 26 fields, fnv 1b2f1172
                { 39610, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }
    };
}

#endif
