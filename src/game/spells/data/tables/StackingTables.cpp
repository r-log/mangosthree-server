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

#include "spells/data/tables/StackingTables.h"
#include "spells/data/tables/TableSupport.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"

#include <algorithm>
#include <cstddef>
#include <iterator>

namespace
{
    /// Shadowform, whose looks stand beside it.
    constexpr uint32 SHADOWFORM = 15473;

    /// The looks Shadowform shows beside it: the form's own and Glyph of Shadow's.
    constexpr uint32 SHADOWFORM_LOOKS[] =
    {
        107903,  // Shadowform's look
        107904,  // the look with Glyph of Shadow
    };

    static_assert(SortedBySpellId(SHADOWFORM_LOOKS), "Shadowform look ids are sorted, each once");

    /// Jinx's secondary curses, which Curse of the Elements casts around its target.
    constexpr uint32 JINX_SECONDARIES[] =
    {
        85547,  // Jinx: Curse of the Elements, rank 1's 20 yards
        86105,  // Jinx: Curse of the Elements, rank 2's 40 yards
    };

    /// The cost auras Curse of Weakness puts on its target under Jinx, one per power.
    constexpr uint32 JINX_COST_AURAS[] =
    {
        85539,  // rage
        85540,  // energy
        85541,  // runic power
        85542,  // focus
    };

    static_assert(SortedBySpellId(JINX_SECONDARIES), "Jinx secondary ids are sorted, each once");

    static_assert(SortedBySpellId(JINX_COST_AURAS), "Jinx cost aura ids are sorted, each once");

    /// The warlock's banes, which the client's data types as curses.
    constexpr uint32 WARLOCK_BANES[] =
    {
        603,    // Bane of Doom
        980,    // Bane of Agony
        80240,  // Bane of Havoc
    };

    static_assert(SortedBySpellId(WARLOCK_BANES), "warlock bane ids are sorted, each once");

    /// A spell and the SpellSpecific it is classified as.
    struct SpecificRow
    {
        uint32 spellId;
        SpellSpecific specific;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(SpecificRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells of the warlock's family, banes apart (WARLOCK_BANES), that the client's data gives a SpellSpecific by the
    /// old tests of the family's case of GetSpellSpecific: the dispel type curse, the armor mask and the mask of
    /// Unstable Affliction and Immolate. Each row is a spell of that family that a test caught, tested in that order, but
    /// Drain Life under Soulburn (89420): the armor test caught it by its third mask word's bit, so it and an enemy
    /// warlock's armor on one unit took each other off; it is a plain spell here.
    constexpr SpecificRow WARLOCK_SPELL_SPECIFICS[] =
    {
        { 265, SPELL_UA_IMMOLATE },         // Area Death (TEST), a test spell of the mask
        { 348, SPELL_UA_IMMOLATE },         // Immolate
        { 687, SPELL_WARLOCK_ARMOR },       // Demon Armor
        { 702, SPELL_CURSE },               // Curse of Weakness
        { 1490, SPELL_CURSE },              // Curse of the Elements
        { 1714, SPELL_CURSE },              // Curse of Tongues
        { 12256, SPELL_UA_IMMOLATE },       // a test spell of the mask
        { 18223, SPELL_CURSE },             // Curse of Exhaustion
        { 18671, SPELL_CURSE },             // Curse of Agony, a creature's
        { 28176, SPELL_WARLOCK_ARMOR },     // Fel Armor
        { 29539, SPELL_CURSE },             // Curse of Exhaustion, a creature's
        { 29540, SPELL_CURSE },             // Curse of Past Burdens
        { 30108, SPELL_UA_IMMOLATE },       // Unstable Affliction
        { 30879, SPELL_UA_IMMOLATE },       // a test spell of the mask
        { 34438, SPELL_UA_IMMOLATE },       // Unstable Affliction, a creature's
        { 34439, SPELL_UA_IMMOLATE },       // Unstable Affliction, a creature's
        { 35183, SPELL_UA_IMMOLATE },       // Unstable Affliction, a creature's
        { 35958, SPELL_UA_IMMOLATE },       // Mana Bomb Explosion
        { 36541, SPELL_CURSE },             // Curse of Burning Shadows
        { 36831, SPELL_CURSE },             // Curse of the Elements, a creature's
        { 38027, SPELL_CURSE },             // Boiling Blood
        { 43556, SPELL_CURSE },             // Curse of the Sepulcher
        { 44267, SPELL_UA_IMMOLATE },       // Immolate, a creature's
        { 44332, SPELL_CURSE },             // Curse of the Elements, a creature's
        { 44520, SPELL_WARLOCK_ARMOR },     // Fel Armor, a creature's
        { 44977, SPELL_WARLOCK_ARMOR },     // Fel Armor, a creature's
        { 46191, SPELL_UA_IMMOLATE },       // Immolate, a creature's
        { 51261, SPELL_WARLOCK_ARMOR },     // a test buff of the armor mask
        { 51264, SPELL_WARLOCK_ARMOR },     // a test buff of the armor mask
        { 52592, SPELL_CURSE },             // Curse of Fatigue
        { 54090, SPELL_UA_IMMOLATE },       // Area Despawn, a test spell of the mask
        { 59368, SPELL_CURSE },             // Curse of Fatigue
        { 69404, SPELL_CURSE },             // Curse of Agony, a creature's
        { 71112, SPELL_CURSE },             // Curse of Agony, a creature's
        { 75015, SPELL_CURSE },             // Curse of Shadows
        { 75021, SPELL_CURSE },             // Prismatic Gaze
        { 75527, SPELL_CURSE },             // Haunted Touch
        { 95737, SPELL_WARLOCK_ARMOR },     // a test buff of the armor mask
    };

    static_assert(SortedBySpellId(WARLOCK_SPELL_SPECIFICS), "warlock spell specific rows are sorted by spell id, each once");

    /// The kinds of warlock aura that share an icon in the client's data, which the old stacking case told apart by
    /// icon: a Corruption (icon 313), a Seed of Corruption (1932), an Unstable Affliction (2039), a Bane of Agony or
    /// Curse of Agony (544), a Bane of Doom (91), Shadowflame (3317), Siphon Life (152), Drain Life (546) and the
    /// auras of Metamorphosis (3314). The last five share no icon but one effect, a percent of the casting time, which the
    /// rule of equal effects within a family would make replace each other: Backdraft, Empowered Imp, Backlash, Shadow
    /// Trance and Demonic Rebirth.
    enum StackingKind
    {
        KIND_NONE = 0,
        KIND_CORRUPTION,
        KIND_SEED,
        KIND_UNSTABLE_AFFLICTION,
        KIND_AGONY,
        KIND_DOOM,
        KIND_SHADOWFLAME,
        KIND_SIPHON_LIFE,
        KIND_DRAIN_LIFE,
        KIND_METAMORPHOSIS,
        KIND_BACKDRAFT,
        KIND_EMPOWERED_IMP,
        KIND_BACKLASH,
        KIND_SHADOW_TRANCE,
        KIND_DEMONIC_REBIRTH
    };

    /// A spell and its kind.
    struct KindRow
    {
        uint32 spellId;
        StackingKind kind;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(KindRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells of the warlock's family that a unit can hold (an aura effect, not passive) whose icon is one the old
    /// stacking case named. The two kinds the case tested for a visual (Corruption and Seed) are held only by spells
    /// with one: the Soulburn marks of icon 1932 (93312, 93313) have none and are no Seed here. The five buffs that cut
    /// a casting time are named beside them.
    constexpr KindRow WARLOCK_STACKING_KINDS[] =
    {
        { 172, KIND_CORRUPTION },           // Corruption
        { 603, KIND_DOOM },                 // Bane of Doom
        { 689, KIND_DRAIN_LIFE },           // Drain Life
        { 980, KIND_AGONY },                // Bane of Agony
        { 17941, KIND_SHADOW_TRANCE },      // Shadow Trance
        { 18376, KIND_CORRUPTION },         // Corruption, a creature's
        { 18671, KIND_AGONY },              // Curse of Agony, a creature's
        { 21068, KIND_CORRUPTION },         // Corruption, a creature's
        { 27243, KIND_SEED },               // Seed of Corruption
        { 30108, KIND_UNSTABLE_AFFLICTION },// Unstable Affliction
        { 30412, KIND_DRAIN_LIFE },         // Drain Life, a creature's
        { 30938, KIND_CORRUPTION },         // Corruption, a creature's
        { 31405, KIND_CORRUPTION },         // Corruption, a creature's
        { 32063, KIND_CORRUPTION },         // Corruption, a creature's
        { 32197, KIND_CORRUPTION },         // Corruption, a creature's
        { 32863, KIND_SEED },               // Seed of Corruption, a creature's
        { 34438, KIND_UNSTABLE_AFFLICTION },// Unstable Affliction, a creature's
        { 34439, KIND_UNSTABLE_AFFLICTION },// Unstable Affliction, a creature's
        { 34936, KIND_BACKLASH },           // Backlash
        { 35183, KIND_UNSTABLE_AFFLICTION },// Unstable Affliction, a creature's
        { 35195, KIND_SIPHON_LIFE },        // Siphon Life, a creature's DoT
        { 36123, KIND_SEED },               // Seed of Corruption, a creature's
        { 37113, KIND_CORRUPTION },         // Corruption, a creature's
        { 38252, KIND_SEED },               // Seed of Corruption, a creature's
        { 39212, KIND_CORRUPTION },         // Corruption, a creature's
        { 39367, KIND_SEED },               // Seed of Corruption, a creature's
        { 39621, KIND_CORRUPTION },         // Corruption, a creature's
        { 41597, KIND_SIPHON_LIFE },        // Siphon Life, a creature's DoT
        { 41988, KIND_CORRUPTION },         // Corruption, a creature's
        { 44141, KIND_SEED },               // Seed of Corruption, a creature's
        { 47241, KIND_METAMORPHOSIS },      // Metamorphosis
        { 47283, KIND_EMPOWERED_IMP },      // Empowered Imp
        { 47782, KIND_CORRUPTION },         // Corruption, a creature's
        { 47960, KIND_SHADOWFLAME },        // Shadowflame
        { 50027, KIND_SIPHON_LIFE },        // Tug Soul, a creature's DoT of Siphon Life's icon
        { 54274, KIND_BACKDRAFT },          // Backdraft, first rank
        { 54276, KIND_BACKDRAFT },          // Backdraft, second rank
        { 54277, KIND_BACKDRAFT },          // Backdraft, third rank
        { 54501, KIND_DOOM },               // Consume Shadows, the Voidwalker's, of Bane of Doom's icon
        { 54817, KIND_METAMORPHOSIS },      // Metamorphosis' companion aura
        { 54879, KIND_METAMORPHOSIS },      // Metamorphosis' companion aura
        { 56898, KIND_CORRUPTION },         // Corruption, a creature's
        { 58811, KIND_CORRUPTION },         // Corruption, a creature's
        { 61610, KIND_METAMORPHOSIS },      // Metamorphosis' companion aura
        { 69404, KIND_AGONY },              // Curse of Agony, a creature's
        { 70388, KIND_SEED },               // Seed of Corruption, a creature's
        { 71112, KIND_AGONY },              // Curse of Agony, a creature's
        { 82811, KIND_CORRUPTION },         // Corrupted Dreams, a creature's DoT of Corruption's icon
        { 87389, KIND_CORRUPTION },         // Corruption, the spell Soulburn: Seed of Corruption spreads
        { 88448, KIND_DEMONIC_REBIRTH },    // Demonic Rebirth
        { 89420, KIND_DRAIN_LIFE },         // Drain Life, under Soulburn
    };

    static_assert(SortedBySpellId(WARLOCK_STACKING_KINDS), "warlock stacking kind rows are sorted by spell id, each once");

    /// Whether a kind is a warlock's buff that cuts the casting time of his next spells.
    bool CutsCastTime(StackingKind kind)
    {
        return kind == KIND_BACKDRAFT || kind == KIND_EMPOWERED_IMP || kind == KIND_BACKLASH ||
               kind == KIND_SHADOW_TRANCE || kind == KIND_DEMONIC_REBIRTH;
    }

    /// What a kind of aura answers beside another kind, in either order; none when the rules name no such pair.
    Spells::WarlockStacking AnswerForKinds(StackingKind a, StackingKind b)
    {
        auto pair = [a, b](StackingKind x, StackingKind y) { return (a == x && b == y) || (a == y && b == x); };

        // Siphon Life and Drain Life
        if (pair(KIND_SIPHON_LIFE, KIND_DRAIN_LIFE))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        // Corruption and Seed of Corruption: the Seed replaces the Corruption and the reverse
        if (pair(KIND_CORRUPTION, KIND_SEED))
        {
            return Spells::WARLOCK_STACKING_NO_STACK;
        }
        // Corruption and Unstable Affliction
        if (pair(KIND_CORRUPTION, KIND_UNSTABLE_AFFLICTION))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        // Corruption or Unstable Affliction, and Agony or Doom
        if ((a == KIND_CORRUPTION || a == KIND_UNSTABLE_AFFLICTION) && (b == KIND_AGONY || b == KIND_DOOM))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        if ((b == KIND_CORRUPTION || b == KIND_UNSTABLE_AFFLICTION) && (a == KIND_AGONY || a == KIND_DOOM))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        // Shadowflame and Agony, Shadowflame and Doom
        if (pair(KIND_SHADOWFLAME, KIND_AGONY) || pair(KIND_SHADOWFLAME, KIND_DOOM))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        // Metamorphosis' auras among themselves, a spell beside itself included
        if (a == KIND_METAMORPHOSIS && b == KIND_METAMORPHOSIS)
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        // Two different buffs that cut a casting time: each keeps its own charges. Since the hotfix of February 2011 a
        // Shadow Bolt made instant by Shadow Trance leaves Backdraft's charge, so the two are held together
        if (a != b && CutsCastTime(a) && CutsCastTime(b))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        return Spells::WARLOCK_STACKING_NONE;
    }

    /// A pair of spells that stand together though they share an icon and no other rule names them.
    struct StackingPair
    {
        uint32 first;
        uint32 second;
        Spells::WarlockStacking answer;
    };

    /// Pairs of spells that share an icon and that the warlock's talents put on one unit, which the generic rule of one
    /// icon would make replace each other. Aftermath's daze (18118) and stun (85387) have one icon
    /// and no modifier effect, so a Rain of Fire stun would end a Conflagrate daze and the reverse; Bane of Havoc (80240)
    /// and its tracker (85466) have one icon and are neither passive, so another warlock's Havoc landing on a warlock
    /// would take his own tracker off him, and his own Havoc's tracker would take an enemy's bane from him. Each pair
    /// stands together. Each pair is written once, the lesser id first, and sorted by it.
    constexpr StackingPair WARLOCK_STACKING_PAIRS[] =
    {
        { 18118, 85387, Spells::WARLOCK_STACKING_STACK },   // Aftermath's daze and stun
        { 80240, 85466, Spells::WARLOCK_STACKING_STACK },   // Bane of Havoc and its tracker
    };

    template <std::size_t N>
    constexpr bool SortedPairs(StackingPair const (&rows)[N])
    {
        for (std::size_t i = 0; i < N; ++i)
        {
            if (!(rows[i].first < rows[i].second) || (i > 0 && !(rows[i - 1].first < rows[i].first)))
            {
                return false;
            }
        }
        return true;
    }

    static_assert(SortedPairs(WARLOCK_STACKING_PAIRS), "warlock stacking pairs are written lesser id first and sorted, each once");

    StackingKind KindOf(uint32 spellId)
    {
        KindRow const* end = std::end(WARLOCK_STACKING_KINDS);
        KindRow const* row = std::lower_bound(std::begin(WARLOCK_STACKING_KINDS), end, spellId,
                                              [](KindRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->kind : KIND_NONE;
    }

    /// The spells of the mage's family that the client's data gives a SpellSpecific by the old tests of the family's case
    /// of GetSpellSpecific: the armor mask (the family bits of Mage, Frost and Molten Armor, 0x12040000) and the
    /// polymorph test (the bit 0x1000000 with a confuse aura at effect 0). Each row is a spell of that family that a
    /// test caught; the confuse test is part of the list, no longer a test.
    // generated from the 4.3.4 client data (armor, then polymorph)
    constexpr SpecificRow MAGE_SPELL_SPECIFICS[] =
    {
        { 118, SPELL_MAGE_POLYMORPH },          // Polymorph [class]
        { 6117, SPELL_MAGE_ARMOR },             // Mage Armor [class]
        { 7302, SPELL_MAGE_ARMOR },             // Frost Armor [class]
        { 28271, SPELL_MAGE_POLYMORPH },        // Polymorph Turtle [class]
        { 28272, SPELL_MAGE_POLYMORPH },        // Polymorph Pig [class]
        { 30482, SPELL_MAGE_ARMOR },            // Molten Armor [class]
        { 35915, SPELL_MAGE_ARMOR },            // Molten Armor [other]
        { 35917, SPELL_MAGE_ARMOR },            // Fiery Intellect [other]
        { 36881, SPELL_MAGE_ARMOR },            // Ice Armor [other]
        { 53325, SPELL_MAGE_POLYMORPH },        // SelfSheep Rank 4 [other]
        { 59634, SPELL_MAGE_POLYMORPH },        // Polymorph - Penguin [other]
        { 61025, SPELL_MAGE_POLYMORPH },        // Polymorph Serpent [other]
        { 61305, SPELL_MAGE_POLYMORPH },        // Polymorph Black Cat [class]
        { 61721, SPELL_MAGE_POLYMORPH },        // Polymorph Rabbit [class]
        { 61780, SPELL_MAGE_POLYMORPH },        // Polymorph Turkey [other]
        { 71319, SPELL_MAGE_POLYMORPH },        // Polymorph Turkey [other]
        { 79563, SPELL_MAGE_ARMOR },            // Ice Armor [other]
    };

    static_assert(SortedBySpellId(MAGE_SPELL_SPECIFICS), "mage spell specific rows are sorted by spell id, each once");

    /// The kinds of aura the old stacking case of the mage's family told apart, as bits: Blizzard and what shares its
    /// mask (the creatures' Void Zones, Blizzards and tests), a Chilled or Cone of Cold (the mask 0x100000), Living
    /// Bomb, Ignite, a Fireball (the mask 0x1: Fireball and the creatures' Throws), Pyroblast, an Arcane Brilliance or
    /// Intellect (icon 125) and Insight (18820, a generic spell).
    enum MageKind
    {
        MAGE_KIND_BLIZZARD = 0x01,
        MAGE_KIND_CHILL = 0x02,
        MAGE_KIND_LIVING_BOMB = 0x04,
        MAGE_KIND_IGNITE = 0x08,
        MAGE_KIND_FIREBALL = 0x10,
        MAGE_KIND_PYROBLAST = 0x20,
        MAGE_KIND_ARCANE_BRILLIANCE = 0x40,
        MAGE_KIND_INSIGHT = 0x80
    };

    /// A spell and the kinds it is, as MageKind bits (an id may carry two).
    struct MageKindRow
    {
        uint32 spellId;
        uint32 kinds;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(MageKindRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells of the mage's family (and Insight) the old stacking rules named by mask, icon or id. The rules read
    /// the pair in either order, so the kinds are asked of each spell alone.
    // generated from the 4.3.4 client data (blizzard chill livingbomb ignite fireball pyroblast icon125, one query each)
    constexpr MageKindRow MAGE_STACKING_KINDS[] =
    {
        { 10, MAGE_KIND_BLIZZARD },                     // Blizzard [class]
        { 133, MAGE_KIND_FIREBALL },                    // Fireball [class]
        { 1459, MAGE_KIND_ARCANE_BRILLIANCE },          // Arcane Brilliance [class]
        { 6136, MAGE_KIND_CHILL },                      // Chilled [other]
        { 7321, MAGE_KIND_CHILL },                      // Chilled [other]
        { 11366, MAGE_KIND_PYROBLAST },                 // Pyroblast [class]
        { 12484, MAGE_KIND_CHILL },                     // Chilled Rank 1 [class]
        { 12485, MAGE_KIND_CHILL },                     // Chilled Rank 2 [class]
        { 12486, MAGE_KIND_CHILL },                     // Chilled Rank 3 [other]
        { 12531, MAGE_KIND_CHILL },                     // Chilling Touch [other]
        { 12557, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 12611, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 12654, MAGE_KIND_IGNITE },                    // Ignite [class]
        { 13326, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Intellect [other]
        { 15244, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 15850, MAGE_KIND_CHILL },                     // Chilled [other]
        { 16876, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Intellect Rank 5 [other]
        { 17011, MAGE_KIND_CHILL },                     // Freezing Claw [other]
        { 18101, MAGE_KIND_CHILL },                     // Chilled Rank 1 [other]
        { 18820, MAGE_KIND_INSIGHT },                   // Insight [generic]
        { 20828, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 21230, MAGE_KIND_FIREBALL },                  // Fireball, Improved DoT [other]
        { 22746, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 27618, MAGE_KIND_BLIZZARD },                  // Blizzard Rank 6 [other]
        { 30095, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 30539, MAGE_KIND_BLIZZARD },                  // Void Zone [other]
        { 30744, MAGE_KIND_BLIZZARD },                  // Lesser Shadow Fissure [other]
        { 31257, MAGE_KIND_CHILL },                     // Chilled [other]
        { 32366, MAGE_KIND_BLIZZARD },                  // Summon Void Zone [other]
        { 32557, MAGE_KIND_ARCANE_BRILLIANCE },         // Test Int [other]
        { 34752, MAGE_KIND_CHILL },                     // Freezing Touch [other]
        { 36119, MAGE_KIND_BLIZZARD },                  // Void Zone [other]
        { 36880, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Intellect [other]
        { 37014, MAGE_KIND_BLIZZARD },                  // Void Zone [other]
        { 37063, MAGE_KIND_BLIZZARD },                  // Void Zone [other]
        { 37265, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 37921, MAGE_KIND_FIREBALL },                  // Test Spiral Rank 1 [other]
        { 38274, MAGE_KIND_FIREBALL },                  // TEST Item Main Hand Rank 1 [other]
        { 38275, MAGE_KIND_FIREBALL },                  // TEST Ammo Basic Rank 1 [other]
        { 38276, MAGE_KIND_FIREBALL },                  // TEST Ammo Preferred Rank 1 [other]
        { 38384, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 38557, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38558, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38559, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38560, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38561, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38562, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38563, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38564, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38565, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38566, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38567, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38568, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38569, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38570, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38644, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 39235, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Intellect Rank 6 [other]
        { 39893, MAGE_KIND_BLIZZARD },                  // Ron's Test Spell #3 [other]
        { 40822, MAGE_KIND_FIREBALL },                  // ZoomTemp Rank 1 [other]
        { 41060, MAGE_KIND_FIREBALL },                  // Return [other]
        { 41346, MAGE_KIND_FIREBALL },                  // Poisonous Throw [other]
        { 42208, MAGE_KIND_BLIZZARD },                  // Blizzard [class]
        { 42332, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 42357, MAGE_KIND_FIREBALL },                  // Axe Volley [other]
        { 42359, MAGE_KIND_FIREBALL },                  // Axe Volley [other]
        { 42412, MAGE_KIND_FIREBALL },                  // Throw Chum [other]
        { 43409, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 43515, MAGE_KIND_FIREBALL },                  // Cosmetic - Ashli's Fireball [other]
        { 43520, MAGE_KIND_FIREBALL },                  // Cosmetic - Ashli's Fireball 01 [other]
        { 43525, MAGE_KIND_FIREBALL },                  // Cosmetic - Ashli's Fireball 02 [other]
        { 43665, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 43993, MAGE_KIND_FIREBALL },                  // Harpoon Rank 1 [other]
        { 44178, MAGE_KIND_BLIZZARD },                  // Blizzard [other]
        { 44457, MAGE_KIND_LIVING_BOMB },               // Living Bomb [class]
        { 45525, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Intellect [other]
        { 46195, MAGE_KIND_BLIZZARD },                  // Blizzard [other]
        { 46440, MAGE_KIND_FIREBALL },                  // Cosmetic - Ashli's Fireball TEST [other]
        { 46580, MAGE_KIND_CHILL },                     // TEST - Frostfire 2 Rank 1 [other]
        { 46602, MAGE_KIND_FIREBALL },                  // VehicleScriptTest Rank 1 [other]
        { 46704, MAGE_KIND_FIREBALL },                  // Raelorasz Fireball [other]
        { 46745, MAGE_KIND_CHILL },                     // Chilling Touch [other]
        { 46984, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 47700, MAGE_KIND_CHILL },                     // Crystal Freeze [other]
        { 48975, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 49512, MAGE_KIND_FIREBALL },                  // Fireball [other]
        { 50302, MAGE_KIND_CHILL },                     // Shard Spray [other]
        { 51235, MAGE_KIND_FIREBALL },                  // Dan's Test Fireball Rank 1 [other]
        { 51236, MAGE_KIND_FIREBALL },                  // Dan's Test Iceblast Rank 1 [other]
        { 52356, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 54540, MAGE_KIND_CHILL },                     // Test Frostbolt Weapon Rank 2 [other]
        { 57051, MAGE_KIND_CHILL },                     // Shard Spray [other]
        { 57924, MAGE_KIND_ARCANE_BRILLIANCE },         // Glyph of Arcane Brilliance [class]
        { 59138, MAGE_KIND_FIREBALL },                  // Throw Weapon [other]
        { 59603, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 68669, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 68812, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 69608, MAGE_KIND_FIREBALL },                  // Fireball Rank 1 [other]
        { 71023, MAGE_KIND_IGNITE },                    // Languish [other]
        { 73910, MAGE_KIND_FIREBALL },                  // Ron's Test Fireball [other]
        { 75761, MAGE_KIND_CHILL },                     // Bubble Blast [other]
        { 75775, MAGE_KIND_CHILL },                     // Throw Gears [other]
        { 76102, MAGE_KIND_CHILL },                     // Gust [other]
        { 76733, MAGE_KIND_CHILL },                     // Flame Wave [other]
        { 76735, MAGE_KIND_CHILL },                     // Flame Wave [other]
        { 78743, MAGE_KIND_CHILL },                     // Bubblebeam [other]
        { 79057, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Brilliance [other]
        { 79058, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Brilliance [other]
        { 79280, MAGE_KIND_CHILL },                     // Gust [other]
        { 79289, MAGE_KIND_CHILL },                     // Gust [other]
        { 79579, MAGE_KIND_ARCANE_BRILLIANCE },         // Ron's Test Arcane Intellect [other]
        { 82488, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 82801, MAGE_KIND_FIREBALL },                  // Foreman's Pickaxe [other]
        { 82886, MAGE_KIND_LIVING_BOMB },               // Living Bomb [other]
        { 83918, MAGE_KIND_CHILL },                     // Shuriken Toss [other]
        { 83920, MAGE_KIND_CHILL },                     // Throw Bananas [other]
        { 85746, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 85786, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 90052, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 92315, MAGE_KIND_PYROBLAST },                 // Pyroblast! [class]
        { 95917, MAGE_KIND_FIREBALL },                  // Test Fireball [other]
        { 97069, MAGE_KIND_BLIZZARD },                  // Blizzard TEST [other]
        { 101684, MAGE_KIND_CHILL },                    // Bubblebeam [other]
        { 105040, MAGE_KIND_BLIZZARD },                 // Ron's Test Blizzard [other]
        { 107835, MAGE_KIND_CHILL },                    // Cleansing Flames [other]
        { 109847, MAGE_KIND_CHILL },                    // Cleansing Flames [other]
        { 109849, MAGE_KIND_CHILL },                    // Cleansing Flames [other]
    };

    static_assert(SortedBySpellId(MAGE_STACKING_KINDS), "mage stacking kind rows are sorted by spell id, each once");

    uint32 MageKindsOf(uint32 spellId)
    {
        MageKindRow const* end = std::end(MAGE_STACKING_KINDS);
        MageKindRow const* row = std::lower_bound(std::begin(MAGE_STACKING_KINDS), end, spellId,
                                                  [](MageKindRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->kinds : 0;
    }

    /// Whether the kinds of two spells make one of the four pairs that stand together, in either order.
    bool MageKindsStandTogether(uint32 a, uint32 b)
    {
        auto pair = [a, b](uint32 x, uint32 y) { return ((a & x) && (b & y)) || ((a & y) && (b & x)); };
        return pair(MAGE_KIND_BLIZZARD, MAGE_KIND_CHILL) || pair(MAGE_KIND_LIVING_BOMB, MAGE_KIND_IGNITE) ||
               pair(MAGE_KIND_FIREBALL, MAGE_KIND_PYROBLAST) || pair(MAGE_KIND_ARCANE_BRILLIANCE, MAGE_KIND_INSIGHT);
    }

    /// The spells of the hunter's family that the client's data gives a SpellSpecific: the five aspects (category 47)
    /// and the spells of the poison dispel type, the stings, one a hunter on a target.
    // generated from the 4.3.4 client data (stings and aspects)
    constexpr SpecificRow HUNTER_SPELL_SPECIFICS[] =
    {
        { 1978, SPELL_STING },
        { 5118, SPELL_ASPECT },
        { 13159, SPELL_ASPECT },
        { 13165, SPELL_ASPECT },
        { 19386, SPELL_STING },
        { 20043, SPELL_ASPECT },
        { 24131, SPELL_STING },
        { 24640, SPELL_STING },
        { 26180, SPELL_STING },
        { 31407, SPELL_STING },
        { 31975, SPELL_STING },
        { 35511, SPELL_STING },
        { 36984, SPELL_STING },
        { 37551, SPELL_STING },
        { 38859, SPELL_STING },
        { 38914, SPELL_STING },
        { 39182, SPELL_STING },
        { 39413, SPELL_STING },
        { 40411, SPELL_STING },
        { 41186, SPELL_STING },
        { 82661, SPELL_ASPECT },
        { 82844, SPELL_STING },
        { 88453, SPELL_STING },
        { 88466, SPELL_STING },
        { 95466, SPELL_STING },
        { 97153, SPELL_STING },
    };

    static_assert(SortedBySpellId(HUNTER_SPELL_SPECIFICS), "hunter spell specific rows are sorted by spell id, each once");

    /// The spells of the priest's family that the client's data gives a SpellSpecific by the old test of the family's case
    /// of GetSpellSpecific: the foods' Well Fed (castable while sitting, broken by an auto attack, icon 52 or 79).
    // generated from the 4.3.4 client data (wellfed)
    constexpr SpecificRow PRIEST_SPELL_SPECIFICS[] =
    {
        { 18125, SPELL_WELL_FED },       // Blessed Sunfruit [other]
        { 18141, SPELL_WELL_FED },       // Blessed Sunfruit Juice [other]
        { 23697, SPELL_WELL_FED },       // Alterac Spring Water [other]
    };

    static_assert(SortedBySpellId(PRIEST_SPELL_SPECIFICS), "priest spell specific rows are sorted by spell id, each once");

    /// The kinds of aura the old stacking case of the priest's family told apart, as bits: Devouring Plague, Chakra (the
    /// bit the old rule read as Shadow Vulnerability), the Starshards and the Holy Words (the mask 0x200000), Shadow
    /// Word: Pain (the mask 0x8000), Dispersion and its mana regeneration.
    enum PriestKind
    {
        PRIEST_KIND_DEVOURING_PLAGUE = 0x01,
        PRIEST_KIND_CHAKRA = 0x02,
        PRIEST_KIND_STARSHARDS = 0x04,
        PRIEST_KIND_SHADOW_WORD_PAIN = 0x08,
        PRIEST_KIND_DISPERSION = 0x10,
        PRIEST_KIND_DISPERSION_REGEN = 0x20
    };

    /// A spell and the kinds it is, as PriestKind bits.
    struct PriestKindRow
    {
        uint32 spellId;
        uint32 kinds;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(PriestKindRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells of the priest's family the old stacking rules named by mask or id. The rules read the pair in either
    /// order, so the kinds are asked of each spell alone.
    // generated from the 4.3.4 client data (dp shadowvuln starshards swp: the ids of the stacking kinds)
    constexpr PriestKindRow PRIEST_STACKING_KINDS[] =
    {
        { 589, PRIEST_KIND_SHADOW_WORD_PAIN },          // Shadow Word: Pain [class]
        { 2944, PRIEST_KIND_DEVOURING_PLAGUE },         // Devouring Plague [class]
        { 14751, PRIEST_KIND_CHAKRA },                  // Chakra [class]
        { 27605, PRIEST_KIND_SHADOW_WORD_PAIN },        // Shadow Word: Pain Rank 8 [other]
        { 27636, PRIEST_KIND_STARSHARDS },              // Starshards [other]
        { 47585, PRIEST_KIND_DISPERSION },              // Dispersion [class]
        { 60069, PRIEST_KIND_DISPERSION_REGEN },        // Dispersion [other]
        { 88625, PRIEST_KIND_STARSHARDS },              // Holy Word: Chastise [class]
        { 88684, PRIEST_KIND_STARSHARDS },              // Holy Word: Serenity [other]
        { 88685, PRIEST_KIND_STARSHARDS },              // Holy Word: Sanctuary [other]
        { 88686, PRIEST_KIND_STARSHARDS },              // Holy Word: Sanctuary [other]
    };

    static_assert(SortedBySpellId(PRIEST_STACKING_KINDS), "priest stacking kind rows are sorted by spell id, each once");

    uint32 PriestKindsOf(uint32 spellId)
    {
        PriestKindRow const* end = std::end(PRIEST_STACKING_KINDS);
        PriestKindRow const* row = std::lower_bound(std::begin(PRIEST_STACKING_KINDS), end, spellId,
                                                    [](PriestKindRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->kinds : 0;
    }

    /// Whether the kinds of two spells make one of the three pairs that stand together, in either order.
    bool PriestKindsStandTogether(uint32 a, uint32 b)
    {
        auto pair = [a, b](uint32 x, uint32 y) { return ((a & x) && (b & y)) || ((a & y) && (b & x)); };
        return pair(PRIEST_KIND_DEVOURING_PLAGUE, PRIEST_KIND_CHAKRA) ||
               pair(PRIEST_KIND_STARSHARDS, PRIEST_KIND_SHADOW_WORD_PAIN) ||
               pair(PRIEST_KIND_DISPERSION, PRIEST_KIND_DISPERSION_REGEN);
    }

    /// The spells the old test of the shaman's family answered SPELL_ELEMENTAL_SHIELD for: the family mask bits 10
    /// (Lightning Shield), 37 (Water Shield) and 42 (Earth Shield), and the Ten Storms proc shield (23552) by id. One
    /// elemental shield stands on a target at a time, from any caster. The client's data gives the mask to twelve spells.
    // generated from the 4.3.4 client data (family 11, mask 0x42000000400)
    constexpr SpecificRow SHAMAN_SPELL_SPECIFICS[] =
    {
        { 324, SPELL_ELEMENTAL_SHIELD },    // Lightning Shield: mask bit 10
        { 974, SPELL_ELEMENTAL_SHIELD },    // Earth Shield: mask bit 42
        { 23552, SPELL_ELEMENTAL_SHIELD },  // Lightning Shield, the free shield of the Ten Storms bonus: by id (its mask is 0)
        { 26364, SPELL_ELEMENTAL_SHIELD },  // Lightning Shield's damage: mask bit 10
        { 27635, SPELL_ELEMENTAL_SHIELD },  // Lightning Shield's damage, the free shield's: mask bit 10
        { 32642, SPELL_ELEMENTAL_SHIELD },  // Spore Cloud, a creature's passive: mask bit 10
        { 34828, SPELL_ELEMENTAL_SHIELD },  // Water Shield, a creature's 4 s aura: mask bit 10
        { 35320, SPELL_ELEMENTAL_SHIELD },  // Electric Skin, a creature's shield damage: mask bit 10
        { 52127, SPELL_ELEMENTAL_SHIELD },  // Water Shield: mask bit 37
        { 52128, SPELL_ELEMENTAL_SHIELD },  // Water Shield's orb: mask bit 37
        { 79949, SPELL_ELEMENTAL_SHIELD },  // Water Shield, a copy with its own orb: mask bit 37
        { 79950, SPELL_ELEMENTAL_SHIELD },  // Water Shield's orb, the copy's: mask bit 37
        { 88767, SPELL_ELEMENTAL_SHIELD },  // Fulmination's damage, which spends Lightning Shield's charges: mask bit 10
    };

    static_assert(SortedBySpellId(SHAMAN_SPELL_SPECIFICS), "shaman spell specific rows are sorted by spell id, each once");

    /// The spells of the paladin's family that the client's data gives a SpellSpecific by the old tests of the family's
    /// case of GetSpellSpecific, taken in their order: a seal (the family mask bits of the seals, with the first effect
    /// aimed at the caster), a blessing, a hand, a judgement (the judgements' mask bits with the third attribute word's
    /// 0x200 and an icon other than the Heart of the Crusader's) and an aura (the third mask word's 0x20). Seal of
    /// Justice is a seal by id: its mask bit is not among the old seal mask's.
    // generated from the 4.3.4 client data (family 10)
    constexpr SpecificRow PALADIN_SPELL_SPECIFICS[] =
    {
        { 465, SPELL_AURA },        // Devotion Aura
        { 1022, SPELL_HAND },       // Hand of Protection
        { 1038, SPELL_HAND },       // Hand of Salvation
        { 1044, SPELL_HAND },       // Hand of Freedom
        { 6940, SPELL_HAND },       // Hand of Sacrifice
        { 7294, SPELL_AURA },       // Retribution Aura
        { 19740, SPELL_BLESSING },  // Blessing of Might
        { 19746, SPELL_AURA },      // Concentration Aura
        { 19891, SPELL_AURA },      // Resistance Aura
        { 20154, SPELL_SEAL },      // Seal of Righteousness
        { 20164, SPELL_SEAL },      // Seal of Justice: by id, its mask bit 63 is outside the old seal mask
        { 20165, SPELL_SEAL },      // Seal of Insight
        { 20187, SPELL_JUDGEMENT }, // Judgement of Righteousness
        { 20217, SPELL_BLESSING },  // Blessing of Kings
        { 23415, SPELL_BLESSING },  // Improved Blessing of Protection
        { 25282, SPELL_BLESSING },  // Shield of Rajaxx
        { 29381, SPELL_BLESSING },  // Greater Blessing of Might
        { 31745, SPELL_BLESSING },  // Salvation
        { 31801, SPELL_SEAL },      // Seal of Truth
        { 31804, SPELL_JUDGEMENT }, // Judgement of Truth
        { 32223, SPELL_AURA },      // Crusader Aura
        { 32770, SPELL_BLESSING },  // Blessing of Light
        { 32778, SPELL_JUDGEMENT }, // Judgement of Command
        { 33127, SPELL_SEAL },      // Seal of Command
        { 33564, SPELL_BLESSING },  // Greater Blessing of Might
        { 35360, SPELL_BLESSING },  // Salvation
        { 36886, SPELL_BLESSING },  // Spiteful Fury
        { 37555, SPELL_SEAL },      // Mark of Light
        { 38008, SPELL_SEAL },      // Seal of Blood
        { 41450, SPELL_BLESSING },  // Blessing of Protection
        { 41459, SPELL_SEAL },      // Seal of Blood
        { 41461, SPELL_JUDGEMENT }, // Judgement of Blood
        { 43223, SPELL_BLESSING },  // Greater Blessing of Kings
        { 43940, SPELL_BLESSING },  // Greater Blessing of Might
        { 53733, SPELL_JUDGEMENT }, // Judgement of Corruption
        { 56520, SPELL_BLESSING },  // Blessing of Might, rank 10
        { 56521, SPELL_BLESSING },  // Blessing of Wisdom
        { 56525, SPELL_BLESSING },  // Blessing of Kings
        { 58054, SPELL_BLESSING },  // Blessing of Kings
        { 59191, SPELL_BLESSING },  // Kingly
        { 66115, SPELL_HAND },      // Hand of Freedom
        { 68055, SPELL_JUDGEMENT }, // Judgements of the Just
        { 68756, SPELL_HAND },      // Hand of Freedom
        { 68757, SPELL_HAND },      // Hand of Freedom
        { 68758, SPELL_HAND },      // Hand of Freedom
        { 70115, SPELL_BLESSING },  // 1% Threat Aura
        { 72065, SPELL_BLESSING },  // Shroud of Protection
        { 74500, SPELL_BLESSING },  // 1% Threat Aura
        { 79062, SPELL_BLESSING },  // Blessing of Kings
        { 79063, SPELL_BLESSING },  // Blessing of Kings
        { 79101, SPELL_BLESSING },  // Blessing of Might
        { 79102, SPELL_BLESSING },  // Blessing of Might
        { 79233, SPELL_BLESSING },  // 1% Threat Aura
        { 93744, SPELL_BLESSING },  // Blessing of Might
    };

    static_assert(SortedBySpellId(PALADIN_SPELL_SPECIFICS),
                  "paladin spell specific rows are sorted by spell id, each once");

    /// Two spells of the paladin's that share an icon and stand together, in either order.
    struct PaladinPair
    {
        uint32 first;
        uint32 second;
    };

    /// The pairs the paladin's auras make that the generic rule of one icon would make replace each other. A later
    /// pair is one row more; Divine Purpose's aura (90174), which stands beside any aura, is no pair and stays code.
    constexpr PaladinPair PALADIN_PAIRS[] =
    {
        { 7294, 63531 },    // Retribution Aura and its overflow, cast beside another paladin aura
        { 31884, 57318 },   // Avenging Wrath and Sanctified Wrath's aura, cast at Avenging Wrath's apply
        { 19746, 63510 },   // Concentration Aura and Improved Concentration Aura, icon 1487
        { 19746, 64364 },   // Concentration Aura and Aura Mastery's immunity aura, icon 1487
        { 63510, 64364 },   // Improved Concentration Aura and Aura Mastery's immunity aura, icon 1487
        { 879, 85509 },     // Exorcism's damage over time (its glyph) and Denounce: one icon (292), both stand
        { 70940, 81782 },   // Divine Guardian and Power Word: Barrier's ward, icon 3837, both stand on one player
        { 70940, 90785 },   // Divine Guardian and the healing of Barrier's glyph, icon 3837, renewed with the ward
        { 465, 63514 },     // Devotion Aura and Improved Devotion Aura's area aura, icon 291
        { 31801, 31803 },   // Seal of Truth and Censure, icon 2292
        { 31803, 31803 },   // two paladins' Censures on one target
        { 33127, 35081 },   // a creature's Seal of Command and Band of the Eternal Champion, icon 561
    };

    /// The spells of Beacon of Light, which share icon 3032 and stand together as any two of the set: the talent's aura
    /// on the holder, the area aura on the raid and the heal cast on the holder.
    constexpr uint32 BEACON_SET[] =
    {
        53563,  // Beacon of Light
        53651,  // Beacon of Light's area aura
        53652,  // Beacon of Light's heal
    };

    static_assert(SortedBySpellId(BEACON_SET), "Beacon of Light ids are sorted, each once");

    /// The kinds of aura the old stacking case of the shaman's family told apart.
    enum ShamanKind
    {
        SHAMAN_KIND_NONE = 0,
        SHAMAN_KIND_GHOST_WOLF
    };

    /// A spell and the kind it is.
    struct ShamanKindRow
    {
        uint32 spellId;
        ShamanKind kind;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(ShamanKindRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The Ghost Wolf auras of one icon (67) that carry no modifier aura: the generic rule of one icon would make each
    /// replace the other, but the form, its speed floor, a creature's transform and its speed aura stand together.
    // generated from the 4.3.4 client data (the held family 11 auras of icon 67; the passives 22801 and 59289 are exempt)
    constexpr ShamanKindRow SHAMAN_STACKING_KINDS[] =
    {
        { 2645, SHAMAN_KIND_GHOST_WOLF },   // Ghost Wolf: the form
        { 45528, SHAMAN_KIND_GHOST_WOLF },  // Ghost Wolf, a creature's transform
        { 47017, SHAMAN_KIND_GHOST_WOLF },  // Ghost Wolf Speed
        { 67116, SHAMAN_KIND_GHOST_WOLF },  // Ghost Wolf, the speed floor cast with the form
    };

    static_assert(SortedBySpellId(SHAMAN_STACKING_KINDS), "shaman stacking kind rows are sorted by spell id, each once");

    ShamanKind ShamanKindOf(uint32 spellId)
    {
        ShamanKindRow const* end = std::end(SHAMAN_STACKING_KINDS);
        ShamanKindRow const* row = std::lower_bound(std::begin(SHAMAN_STACKING_KINDS), end, spellId,
                                                    [](ShamanKindRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->kind : SHAMAN_KIND_NONE;
    }

    /// Whether two spells make a pair that stands together: two Ghost Wolf auras of different ids, or Bloodlust (2825)
    /// beside the warrior's Bloodthirst aura (23885), which share an icon, in either order. The old rule let 2825 stand
    /// beside nine auras of icon 38 and visual 0; the other eight are creatures' Bloodthirst auras that 2825 never
    /// reaches (they sit on the creature that casts them), so only 23885 is kept.
    bool ShamanPairStands(uint32 spellId_1, uint32 spellId_2)
    {
        if (spellId_1 == spellId_2)
        {
            return false;
        }
        if (ShamanKindOf(spellId_1) == SHAMAN_KIND_GHOST_WOLF && ShamanKindOf(spellId_2) == SHAMAN_KIND_GHOST_WOLF)
        {
            return true;
        }
        return (spellId_1 == 2825 && spellId_2 == 23885) || (spellId_1 == 23885 && spellId_2 == 2825);
    }

    /// The kinds of aura the old stacking cases of the warrior's family told apart.
    enum WarriorKind
    {
        WARRIOR_KIND_NONE = 0,
        WARRIOR_KIND_HAMSTRING,
        WARRIOR_KIND_IMPROVED_HAMSTRING_ROOT,
        WARRIOR_KIND_REND,
        WARRIOR_KIND_DEEP_WOUNDS,
        WARRIOR_KIND_DEFENSIVE_STANCE,
        WARRIOR_KIND_ARMOR_SCROLL
    };

    /// A spell and the kind it is.
    struct WarriorKindRow
    {
        uint32 spellId;
        WarriorKind kind;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(WarriorKindRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The warrior's auras whose pairs stand together though the generic rules would make one replace the other.
    // generated from the 4.3.4 client data: the warrior's spells of Hamstring's, Rend's and Deep Wounds' mask bits, and
    // the generic Armor auras of icon 276 and visual 196 (the Scrolls of Protection and the test spell 9234)
    constexpr WarriorKindRow WARRIOR_STACKING_KINDS[] =
    {
        { 71, WARRIOR_KIND_DEFENSIVE_STANCE },      // Defensive Stance
        { 772, WARRIOR_KIND_REND },                 // Rend: mask bit 5
        { 1715, WARRIOR_KIND_HAMSTRING },           // Hamstring: mask bit 1
        { 8091, WARRIOR_KIND_ARMOR_SCROLL },        // Armor (Scroll of Protection)
        { 8094, WARRIOR_KIND_ARMOR_SCROLL },        // Armor (Scroll of Protection)
        { 8095, WARRIOR_KIND_ARMOR_SCROLL },        // Armor (Scroll of Protection)
        { 9234, WARRIOR_KIND_ARMOR_SCROLL },        // Armor Debuff (TEST)
        { 12175, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 12721, WARRIOR_KIND_DEEP_WOUNDS },        // Deep Wounds: mask bit 36
        { 23694, WARRIOR_KIND_IMPROVED_HAMSTRING_ROOT }, // Improved Hamstring, the root: no mask
        { 24428, WARRIOR_KIND_HAMSTRING },          // Improved Hamstring: mask bit 1
        { 33079, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 43104, WARRIOR_KIND_DEEP_WOUNDS },        // Deep Wound: mask bit 36
        { 43196, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 58452, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 58453, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 84124, WARRIOR_KIND_REND },               // Gushing Wound: mask bit 5
        { 84154, WARRIOR_KIND_REND },               // Gushing Wound: mask bit 5
        { 84939, WARRIOR_KIND_REND },               // Rend: mask bit 5
        { 89344, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 94009, WARRIOR_KIND_REND },               // Rend: mask bit 5
    };

    static_assert(SortedBySpellId(WARRIOR_STACKING_KINDS), "warrior stacking kind rows are sorted by spell id, each once");

    WarriorKind WarriorKindOf(uint32 spellId)
    {
        WarriorKindRow const* end = std::end(WARRIOR_STACKING_KINDS);
        WarriorKindRow const* row = std::lower_bound(std::begin(WARRIOR_STACKING_KINDS), end, spellId,
                                                     [](WarriorKindRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->kind : WARRIOR_KIND_NONE;
    }

    /// Whether two kinds make a pair that stands together, in either order: Hamstring with Improved Hamstring's root,
    /// Rend with Deep Wounds, Defensive Stance with an Armor scroll.
    bool WarriorKindsStand(WarriorKind a, WarriorKind b)
    {
        if (a > b)
        {
            std::swap(a, b);
        }
        return (a == WARRIOR_KIND_HAMSTRING && b == WARRIOR_KIND_IMPROVED_HAMSTRING_ROOT) ||
               (a == WARRIOR_KIND_REND && b == WARRIOR_KIND_DEEP_WOUNDS) ||
               (a == WARRIOR_KIND_DEFENSIVE_STANCE && b == WARRIOR_KIND_ARMOR_SCROLL);
    }

    /// The warrior's stances: the players' three, the three of a creature in the Black Temple that EventAI and spell
    /// bars cast, and the three of the boss Bjarngrim in the Halls of Lightning. The client data marks them by one bit
    /// of the class mask (bit 23 of the first word), which no other warrior spell holds.
    // generated from the 4.3.4 client data: every warrior spell whose class mask holds bit 23 of the first word
    constexpr uint32 WARRIOR_STANCES[] =
    {
        71,                                         // Defensive Stance
        2457,                                       // Battle Stance
        2458,                                       // Berserker Stance
        41099,                                      // Battle Stance (the Black Temple creature's)
        41100,                                      // Berserker Stance (the Black Temple creature's)
        41101,                                      // Defensive Stance (the Black Temple creature's)
        53790,                                      // Defensive Stance (Bjarngrim's)
        53791,                                      // Berserker Stance (Bjarngrim's)
        53792,                                      // Battle Stance (Bjarngrim's)
    };

    static_assert(SortedBySpellId(WARRIOR_STANCES), "warrior stance ids are sorted, each once");

    /// The auras of Blessing of Kings (the single, the raid) and of Mark of the Wild (the single, the raid).
    constexpr uint32 KINGS_AURAS[] =
    {
        79062,  // Blessing of Kings, single
        79063,  // Blessing of Kings, raid
    };

    constexpr uint32 MARK_OF_THE_WILD_AURAS[] =
    {
        79060,  // Mark of the Wild, single
        79061,  // Mark of the Wild, raid
    };

    /// Embrace of the Shale Spider, the exotic pet's raid aura: the same 5% to the four stats and the same resistance
    /// formula as Kings and Mark of the Wild (the client's own text and effects).
    constexpr uint32 SHALE_SPIDER_AURAS[] =
    {
        90363,  // Embrace of the Shale Spider
    };

    /// Blessing of Forgotten Kings, the drums' 4% to the four stats. It is no pulse's partner
    /// (StatRaidBuffPartners), so the pet's stronger aura replaces it.
    constexpr uint32 FORGOTTEN_KINGS_AURAS[] =
    {
        72586,  // Blessing of Forgotten Kings
    };

    /// The raid's 5% spell haste from its three sources: the Wrath of Air Totem, Moonkin Aura and a Shadowform
    /// priest's Mind Quickening. A unit's casts take one of them.
    constexpr uint32 RAID_SPELL_HASTE_AURAS[] =
    {
        2895,   // Wrath of Air Totem
        24907,  // Moonkin Aura
        49868,  // Mind Quickening
    };

    static_assert(SortedBySpellId(RAID_SPELL_HASTE_AURAS), "raid spell haste aura ids are sorted, each once");

    static_assert(SortedBySpellId(KINGS_AURAS), "Blessing of Kings aura ids are sorted, each once");

    static_assert(SortedBySpellId(MARK_OF_THE_WILD_AURAS), "Mark of the Wild aura ids are sorted, each once");

    static_assert(SortedBySpellId(SHALE_SPIDER_AURAS), "Embrace of the Shale Spider aura ids are sorted, each once");

    /// The debuffs whose aura 87 raises magic damage taken (mask 126) by 8%; of all on one target only the highest
    /// counts.
    constexpr uint32 MAGIC_VULNERABILITIES[] =
    {
        1490,   // Curse of the Elements
        24844,  // Lightning Breath (hunter pet)
        34889,  // Fire Breath (hunter pet)
        60433,  // Earth and Moon
        85547,  // Jinx: Curse of the Elements
        86105,  // Jinx: Curse of the Elements
        93068,  // Master Poisoner
    };

    static_assert(SortedBySpellId(MAGIC_VULNERABILITIES), "magic vulnerability ids are sorted, each once");

    /// A debuff of that group that has no aura for its percent, and the effect whose value holds it.
    struct ValueWithoutAuraRow
    {
        uint32 spellId;
        SpellEffectIndex effect;
    };

    constexpr ValueWithoutAuraRow VULNERABILITIES_WITHOUT_AURA[] =
    {
        { 65142, EFFECT_INDEX_1 },   // Ebon Plague: the second effect triggers 40515, which the client's data lacks
    };

    /// Which of the one stat buff's four sources an aura is: 1 Kings, 2 Mark of the Wild, 3 Embrace of the Shale
    /// Spider, 4 Forgotten Kings; 0 for any other spell.
    uint32 StatRaidBuffSource(uint32 spellId)
    {
        return Holds(KINGS_AURAS, spellId) ? 1 : Holds(MARK_OF_THE_WILD_AURAS, spellId) ? 2 :
               Holds(SHALE_SPIDER_AURAS, spellId) ? 3 : Holds(FORGOTTEN_KINGS_AURAS, spellId) ? 4 : 0;
    }
}

bool Spells::IsShadowformWithItsLook(uint32 formId, uint32 lookId)
{
    return formId == SHADOWFORM && Holds(SHADOWFORM_LOOKS, lookId);
}

bool Spells::IsJinxSecondaryWithACostAura(uint32 secondaryId, uint32 costId)
{
    return Holds(JINX_SECONDARIES, secondaryId) && Holds(JINX_COST_AURAS, costId);
}

bool Spells::IsWarlockBane(uint32 spellId)
{
    return Holds(WARLOCK_BANES, spellId);
}

SpellSpecific Spells::WarlockSpellSpecific(uint32 spellId)
{
    if (IsWarlockBane(spellId))
    {
        return SPELL_BANE;
    }
    SpecificRow const* end = std::end(WARLOCK_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(WARLOCK_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

Spells::WarlockStacking Spells::WarlockStackingAnswer(uint32 spellId_1, uint32 spellId_2)
{
    uint32 const first = spellId_1 < spellId_2 ? spellId_1 : spellId_2;
    uint32 const second = spellId_1 < spellId_2 ? spellId_2 : spellId_1;
    for (StackingPair const& pair : WARLOCK_STACKING_PAIRS)
    {
        if (pair.first == first && pair.second == second)
        {
            return pair.answer;
        }
    }

    StackingKind const kind1 = KindOf(spellId_1);
    StackingKind const kind2 = KindOf(spellId_2);
    return kind1 != KIND_NONE && kind2 != KIND_NONE ? AnswerForKinds(kind1, kind2) : WARLOCK_STACKING_NONE;
}

SpellSpecific Spells::MageSpellSpecific(uint32 spellId)
{
    SpecificRow const* end = std::end(MAGE_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(MAGE_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

bool Spells::MageSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    return MageKindsStandTogether(MageKindsOf(spellId_1), MageKindsOf(spellId_2));
}

bool Spells::PriestSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    return PriestKindsStandTogether(PriestKindsOf(spellId_1), PriestKindsOf(spellId_2));
}

SpellSpecific Spells::HunterSpellSpecific(uint32 spellId)
{
    SpecificRow const* end = std::end(HUNTER_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(HUNTER_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

SpellSpecific Spells::PriestSpellSpecific(uint32 spellId)
{
    SpecificRow const* end = std::end(PRIEST_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(PRIEST_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

bool Spells::ShamanSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    return ShamanPairStands(spellId_1, spellId_2);
}

bool Spells::WarriorSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    return WarriorKindsStand(WarriorKindOf(spellId_1), WarriorKindOf(spellId_2));
}

bool Spells::PaladinSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    uint32 const divinePurpose = 90174;        // Divine Purpose's aura, of the icon 502 that dozens of auras share
    if (spellId_1 == divinePurpose || spellId_2 == divinePurpose)
    {
        return true;
    }
    for (PaladinPair const& pair : PALADIN_PAIRS)
    {
        if ((spellId_1 == pair.first && spellId_2 == pair.second) ||
            (spellId_1 == pair.second && spellId_2 == pair.first))
        {
            return true;
        }
    }
    // Beacon of Light (53563), its area aura (53651) and the heal it casts (53652) share icon 3032: any two of them,
    // the same spell twice included (two paladins' area auras), stand
    if (Holds(BEACON_SET, spellId_1) && Holds(BEACON_SET, spellId_2))
    {
        return true;
    }
    return false;
}

bool Spells::StandsBesideIconMates(uint32 spellId)
{
    static constexpr uint32 SPELLS[] =
    {
        // The two marks of one icon (538): Hunter's Mark and Marked for Death stand together
        1130,
        // Rupture: it, Deadly Poison (2818) and Glyph of Hemorrhage's bleed (89775) are one periodic damage effect of
        // the rogue's family, and all of them run on one target together, any number of rogues'
        1943,
        // Freezing Trap shares its icon (180) with a death knight's Chains of Ice
        3355,
        // Black Arrow: Explosive Shot, Wyvern Sting's damage and Piercing Shots (53301, 24131, 63468) are, as it is,
        // one periodic damage effect of the hunter's family; all of them run on one target together
        3674,
        // Web, a spider's root: Venom Web Spray and Web Wrap (54706, 96201) share its icon (272)
        4167,
        // Concussive Shot: Concussive Barrage (35101) and other classes' stuns and slows share its icon (15)
        5116,
        // Charge Stun, Intercept, Infernal Awakening, Typhoon's daze and a ghoul's Monstrous Blow: the stuns and slows of
        // different classes and pets that share icon 15, as Concussive Shot (the retail 4.3.4 sniffs hold Charge Stun
        // beside Typhoon on one unit)
        7922,
        // Immolation Trap shares its icon (678) with a shaman's Flame Shock
        13797,
        // Ice Trap shares its icon (193) with a mage's Frost Nova and Freeze
        13810,
        // Explosive Trap shares its icon (37) with a mage's Flamestrike
        13812,
        // Nature's Grace shares its icon (10) with its minute's marker (93432), which it casts
        16886,
        20253,                                          // Intercept, as Charge Stun (7922)
        22703,                                          // Infernal Awakening, as Charge Stun (7922)
        // Wyvern Sting's damage, as Black Arrow (3674)
        24131,
        // Lightning Breath shares its icon (62) with Frost Breath (54644) and a druid's Innervate
        24844,
        // Shell Shield shares its icon (1588) with a pet's Intervene (53476) and a Polymorph
        26064,
        // Blade Twisting's daze, first rank: it shares its icon (15) with other classes' stuns and slows, as
        // Concussive Shot (5116), and stands beside them
        31125,
        // Master of Subtlety shares its icon (2114) with Combat Insight (74002), and Tricks' friend buff (57933) has
        // its effect
        31665,
        31666,
        // Concussive Barrage, as Concussive Shot (5116)
        35101,
        // Eclipse (Solar) shares its icon (3449) with its own visual (93430), which it casts, and stands beside it
        48517,
        // Unholy Frenzy shares its icon (95) with the warriors' Enrage buffs and Ancient Hysteria (90355), and stands
        // beside them
        49016,
        // Blade Twisting's daze, second rank, as the first (31125)
        51585,
        // Killing Spree and its bonus (61851) share one icon (2907) and are up together on the rogue
        51690,
        // A creature's Immolation Trap: the creatures' Serpent Stings are one periodic damage effect too
        51740,
        // Explosive Shot, as Black Arrow (3674)
        53301,
        // Rabid Power shares its icon (2852) with Rabid (53401), which casts it, and stands beside it
        53403,
        // Lick Your Wounds shares its icon (267) with Mend Pet, and both heal one pet
        53426,
        // A pet's Intervene, as Shell Shield (26064)
        53476,
        // Nether Protection's six school buffs share one icon: each guards against its own school, and a warlock hit by
        // two schools holds both
        54370,
        54371,
        54372,
        54373,
        54374,
        54375,
        // Frost Breath, as Lightning Breath (24844)
        54644,
        // Venom Web Spray, as Web (4167)
        54706,
        // Vampiric Blood: Blood Tap's armor from tier 10 and a rogue's Hemorrhage share its icon
        55233,
        // Stoneclaw Totem's absorb: the scrolls' Armor and Defensive Stance share its icon
        55277,
        // Tricks of the Trade's friend buff: it shares its icon (3413) with the rogue's own running Tricks (59628) and
        // has Master of Subtlety's effect
        57933,
        // Overkill: the passive of its icon (58426) and Blade Flurry's equal effect stand beside it
        58427,
        // Savage Combat's two debuffs stand beside both ranks of Scarlet Fever, of their icon (1959); 81130 and 96265
        // are not listed, so that one Scarlet Fever still replaces the other
        58683,
        58684,
        // Typhoon's daze, as Charge Stun (7922)
        61391,
        // Killing Spree's bonus, as Killing Spree (51690)
        61851,
        // Earthquake: its knock-down (77505) lands beside the area's aura on an enemy
        61882,
        // Sprint on water shares its icon (516) with Sprint, which casts it
        61922,
        // Piercing Shots, as Black Arrow (3674)
        63468,
        // Bullheaded's damage reduction stands beside its immunity (53490), of the same icon (2769)
        63896,
        // Eclipse's direction markers share their icon (114) with the marker of every speed buff (96223), and stand
        // beside it; the bar's own end takes the other marker off
        67483,
        67484,
        // Lock and Load's marker shares its icon (3579) with Lock and Load (56453), which stands beside it
        67544,
        // Deterrence's other two auras (this and 114406) share its icon (83), and stand beside it and one another
        67801,
        // Enraged Defense, the bear's tier 10 reduction at Enrage: a creature's Maul (27553) shares its icon
        70725,
        // Healing Rain: Darkglow (75173) lands beside it
        73920,
        // Vengeance shares its icon (71) with 144 other client spells (the fears of Bellowing Roar, Fixated,
        // Uncontrollable Frenzy, Potion of Illusion), and a tank under it must not lose it to one of them, nor take one
        // off by getting it
        76691,
        // Camouflage's watch stands beside the hiding (51755), of the same icon (2235)
        80326,
        // Primal Madness' energy buffs share their icon with Tiger's Fury, which they stand under
        80879,
        80886,
        // Pulverize's critical strike buff shares its icon (102) with creature auras such as Stomp, Crush and
        // Shockwave, and a bear keeps it under them
        80951,
        // Stampede's two haste and two Ravage buffs share their icon (3930) with the old relics' agility (67355,
        // 71175)
        81016,
        81017,
        81021,
        81022,
        // Solar Beam's silence: a creature's Shockwave (75343) and Sonar Bomb share its icon (3769)
        81261,
        // Fungal Growth's two ranks share their icon (2681): an enemy in the growths of two druids holds both, and the
        // stronger slow counts
        81281,
        81288,
        // Bad Attitude shares its icon (1581) with another crocolisk's Ankle Crack (50433)
        82604,
        // Bandit's Guile's debuff shares its icon (2283) with Scent of Blood (50421) and quest and creature auras
        84748,
        // Smoke Bomb's aura: the bomb's own cast (76577) and creatures' bombs share its icon (4884)
        88611,
        // Marked for Death, as Hunter's Mark (1130)
        88691,
        // Glyph of Hemorrhage's bleed, as Rupture (1943); Vampiric Blood and many more share its icon (153)
        89775,
        // Spirit that stands with Harmony (tier 11): it shares its icon (2886) with Efflorescence's area
        90159,
        // Strength of the Panther shares its icon with Roar of Courage (93435), a hunter pet's raid buff: a druid
        // holds both
        90166,
        // Lock Jaw shares its icon (2253) with another pet's Ravage (50518)
        90327,
        // Snatch shares its icon (168) with the Nature's Grasp of a druid it disarms
        91644,
        // A ghoul's Monstrous Blow, as Charge Stun (7922)
        91797,
        // Eclipse (Solar)'s visual shares its icon with the aura that puts Sunfire on Moonfire's button (94338), which
        // comes right after it
        93430,
        // Burrow Attack's hold stands beside its ticks (93433), of the same icon (5114)
        95711,
        // Web Wrap, as Web (4167)
        96201,
        // Burning Blood: an arms warrior's Trauma (46856, 46857) and creatures' Gushing Wounds share its icon
        98957,
        // Fiery Claws shares its icon (5400) with 105248 and 105244, which hold no modifier: a druid's burn must
        // not take them off, nor they it
        99002,
        // Burning Wounds shares its icon (2128) with a hunter pet's Fire Breath (34889): neither takes the other off
        99173,
        // Tier 12's haste for Tricks of the Trade shares its icon (2127) with Nitro Boosts (54861) and other speed
        // effects
        99186,
        // Harmony over time: a warlock's Dark Intent (94318) has the same two modifier effects in the druid's class set
        100977,
        // Vampiric Brood: a raid member's own Health Funnel (755) and the other auras of its icon (153) must not take
        // it off, nor it them
        105588,
        // Mass Regeneration shares its icon (50) with every War Stomp, Challenging Shout and another druid's Frenzied
        // Regeneration
        105737,
        // Shadows of the Destroyer shares its icon (5492) with Void Diffusion (104031) of the daggers' own raid
        109941,
        // Fury of the Destroyer shares its icon (1988) with a warlock's Shadowfury (30283), which would end it
        109949,
        // The lesser daggers' stacks: Nightmare shares its icon (1958) with Shadowy Fortitude (36746), Suffering its
        // own (55) with Curse of the Elements (1490)
        109955,
        109959,
        // Deterrence's damage reduction, as 67801
        114406,
    };
    static_assert(SortedBySpellId(SPELLS), "icon-mate spell ids are sorted, each once");
    return Holds(SPELLS, spellId);
}

bool Spells::UnrelatedIconMates(uint32 spellId_1, uint32 spellId_2)
{
    static constexpr struct
    {
        uint32 first;
        uint32 second;
    } PAIRS[] =                                     // each pair shares an icon
    {
        { 87154, 27813 }, { 87154, 27817 }, { 87154, 27818 },   // the Archangel marker, Blessed Recovery
        { 91724, 64911 },                                       // Spell Warding, Disciplined Power
        { 81782, 70940 },                                       // Power Word: Barrier, Divine Guardian
        { 93312, 93313 },                                       // the two Soulburn marks
        { 82733, 82736 },                                       // Flame Orb's visual, its snare
        { 2120, 88148 },                                        // Flamestrike, the free one of Blast Wave
        { 19185, 339 }, { 19185, 19975 }, { 64803, 339 }, { 64803, 19975 },    // Entrapment, Entangling Roots
        { 48518, 79244 }, { 48518, 79245 }, { 48518, 79332 },   // Eclipse (Lunar), Gravity Well
        { 48518, 79333 }, { 48518, 92475 },
        // the retail 4.3.4 sniffs hold each of these (or its other rank) on one unit
        { 120, 83301 }, { 120, 83302 },                         // Cone of Cold, Improved Cone of Cold's freeze
        { 44614, 68391 },                                       // Frostfire Bolt, Permafrost
        { 1953, 46989 },                                        // Blink, Improved Blink's haste
        { 57821, 63510 },                                       // Champion of the Kirin Tor, a paladin's overflow
        { 2584, 44535 }, { 2584, 69759 }, { 44535, 69759 },     // Waiting to Resurrect, Spirit Heal
        { 65211, 65212 },                                       // Wither, its periodic aura
        { 41054, 45205 },                                       // Copy Weapon, Copy Offhand Weapon
        { 93971, 93972 },                                       // Sunflower, Singing Sunflower
        { 109860, 109861 },                                     // Beast Fury, Fury of the Beast
    };
    for (auto const& pair : PAIRS)
    {
        if ((spellId_1 == pair.first && spellId_2 == pair.second) ||
            (spellId_1 == pair.second && spellId_2 == pair.first))
        {
            return true;
        }
    }
    return false;
}

uint32 Spells::RaidEffectGroup(uint32 spellId)
{
    switch (spellId)
    {
        case 8515:                                  // Windfury Totem
        case 53290:                                 // Hunting Party
        case 55610:                                 // Improved Icy Talons
            return 1;                               // melee and ranged attack speed
        case 19506:                                 // Trueshot Aura
        case 30802:                                 // Unleashed Rage, its two ranks
        case 30808:
        case 53137:                                 // Abomination's Might, its two ranks
        case 53138:
        case 79101:                                 // Blessing of Might, its two
        case 79102:
            return 2;                               // attack power
        case 8647:                                  // Expose Armor
        case 58567:                                 // Sunder Armor
        case 91565:                                 // Faerie Fire
        case 95466:                                 // Corrosive Spit
        case 95467:                                 // Tear Armor
            return 3;                               // armor
        case 99:                                    // Demoralizing Roar
        case 702:                                   // Curse of Weakness
        case 1160:                                  // Demoralizing Shout
        case 24423:                                 // Demoralizing Screech
        case 26017:                                 // Vindication
        case 50256:                                 // Demoralizing Roar, a pet's
        case 81130:                                 // Scarlet Fever, its two
        case 96265:
            return 4;                               // physical damage done
        case 1490:                                  // Curse of the Elements
        case 85547:                                 // Jinx: Curse of the Elements, its two
        case 86105:
            return 5;                               // magic resistance
        case 63531:                                 // Retribution Aura Overflow (Communion's percent)
        case 75447:                                 // Ferocious Inspiration
        case 82930:                                 // Arcane Tactics
            return 6;                               // damage done
        case 2825:                                  // Bloodlust
        case 32182:                                 // Heroism
        case 49016:                                 // Unholy Frenzy
        case 80353:                                 // Time Warp
        case 90355:                                 // Ancient Hysteria
            return 7;                               // melee and ranged haste
        default:
            return 0;
    }
}

bool Spells::SharesCastersSlot(uint32 spellId_1, uint32 spellId_2)
{
    // Serpent Sting and Serpent Spread's two
    static constexpr uint32 STINGS[] = { 1978, 88453, 88466 };
    if (spellId_1 != spellId_2 && Holds(STINGS, spellId_1) && Holds(STINGS, spellId_2))
    {
        return true;
    }
    // Corruption and Seed of Corruption: one a warlock
    StackingKind const first = KindOf(spellId_1);
    StackingKind const second = KindOf(spellId_2);
    if ((first == KIND_CORRUPTION && second == KIND_SEED) || (first == KIND_SEED && second == KIND_CORRUPTION))
    {
        return true;
    }
    // Pyroblast and the Pyroblast! of Hot Streak: one damage over time a mage, another mage's stands
    if ((spellId_1 == 11366 && spellId_2 == 92315) || (spellId_1 == 92315 && spellId_2 == 11366))
    {
        return true;
    }
    return (spellId_1 == 8921 && spellId_2 == 93402) || (spellId_1 == 93402 && spellId_2 == 8921) ||
           (spellId_1 == 33763 && spellId_2 == 94447) || (spellId_1 == 94447 && spellId_2 == 33763) ||
           (spellId_1 == 774 && spellId_2 == 70691) || (spellId_1 == 70691 && spellId_2 == 774);
}

bool Spells::DeathKnightSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    static constexpr struct
    {
        uint32 first;
        uint32 second;
    } PAIRS[] =                                     // each pair shares an icon
    {
        { 3714, 93061 },                            // Path of Frost, the glyph's safe fall
        { 49039, 50397 },                           // Lichborne, its undead aura
        { 51271, 90259 },                           // Pillar of Frost, the glyph's root and immunity
        { 48263, 61261 },                           // Blood Presence, its hidden damage reduction
        { 48263, 63611 },                           // Blood Presence, the hidden aura of Improved Blood Presence
        { 61261, 63611 },
        { 48265, 63622 },                           // Unholy Presence, the hidden aura of its talent
        { 48266, 63621 },                           // Frost Presence, the hidden aura of its talent
        { 45524, 96293 },                           // Chains of Ice, the root of Chilblains rank 1
        { 45524, 96294 },                           // Chains of Ice, the root of Chilblains rank 2
        { 77535, 101568 },                          // Blood Shield, Dark Succor
        { 49028, 81256 },                           // Dancing Rune Weapon, its parry
    };
    for (auto const& pair : PAIRS)
    {
        if ((spellId_1 == pair.first && spellId_2 == pair.second) ||
            (spellId_1 == pair.second && spellId_2 == pair.first))
        {
            return true;
        }
    }
    return false;
}

bool Spells::WarriorStancesExclude(uint32 spellId_1, uint32 spellId_2)
{
    return spellId_1 != spellId_2 && Holds(WARRIOR_STANCES, spellId_1) && Holds(WARRIOR_STANCES, spellId_2);
}

SpellSpecific Spells::ShamanSpellSpecific(uint32 spellId)
{
    SpecificRow const* end = std::end(SHAMAN_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(SHAMAN_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

SpellSpecific Spells::PaladinSpellSpecific(uint32 spellId)
{
    SpecificRow const* end = std::end(PALADIN_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(PALADIN_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

bool Spells::SameStatRaidBuff(uint32 spellId_1, uint32 spellId_2)
{
    uint32 const source_1 = StatRaidBuffSource(spellId_1);
    uint32 const source_2 = StatRaidBuffSource(spellId_2);
    return source_1 && source_2 && source_1 != source_2;
}

bool Spells::StandsPerCaster(SpellEntry const& spell)
{
    static constexpr uint32 SPELLS[] =
    {
        47753,  // Divine Aegis
        55095,  // Frost Fever
        58683,  // Savage Combat: each rogue's debuff goes with his own poisons, and its percent counts once
        58684,
        63531,  // Retribution Aura Overflow: one with no Communion (0%) keeps no other paladin's 3% off
        73975,  // Necrotic Strike
        79140,  // Vendetta: each rogue's own mark, it raises his damage alone
        83676,  // Resistance is Futile: each hunter's watch on his own mark
        84748,  // Bandit's Guile: each rogue's insight raises his own damage alone
        88453,  // Serpent Spread's stings: another hunter's stands beside his, and the client marks 1978 alone
        88466,
        88611,  // Smoke Bomb: a unit in two rogues' clouds is in both
        91021,  // Find Weakness: its bypass serves the rogue who put it on
    };
    static_assert(SortedBySpellId(SPELLS), "per-caster spell ids are sorted, each once");
    return spell.HasAttribute(SPELL_ATTR_EX3_STACK_PER_CASTER) || Holds(SPELLS, spell.ID);
}

bool Spells::TakenPercentCountsOnce(uint32 spellId)
{
    return spellId == 58683 || spellId == 58684 ||    // Savage Combat, both ranks
           spellId == 81325 || spellId == 81326 ||    // Brittle Bones
           spellId == 30069 || spellId == 30070 ||    // Blood Frenzy
           spellId == 50518 || spellId == 55749;      // Ravage, Acid Spit
}

bool Spells::PulseStandsPerCaster(uint32 spellId, SpellEffectIndex eff)
{
    static constexpr uint32 SPELLS[] =
    {
        51698,  // Honor Among Thieves: each rogue's members give him his own points
        51700,
        51701,
    };
    static_assert(SortedBySpellId(SPELLS), "per-caster pulse ids are sorted, each once");
    // both effects of Retribution Aura Overflow: each paladin's holds his own percent, and the raid counts the
    // highest once (RaidEffectGroup)
    return spellId == 63531 || (eff == EFFECT_INDEX_0 && Holds(SPELLS, spellId));
}

bool Spells::AuraStandsPerCaster(uint32 auraType)
{
    switch (auraType)
    {
        case SPELL_AURA_DUMMY:
        case SPELL_AURA_PERIODIC_DAMAGE:
        case SPELL_AURA_PERIODIC_DAMAGE_PERCENT:
        case SPELL_AURA_PERIODIC_LEECH:
        case SPELL_AURA_PERIODIC_HEAL:
        case SPELL_AURA_OBS_MOD_HEALTH:
        case SPELL_AURA_PERIODIC_MANA_LEECH:
        case SPELL_AURA_OBS_MOD_MANA:
        case SPELL_AURA_POWER_BURN_MANA:
        case SPELL_AURA_CONTROL_VEHICLE:
        case SPELL_AURA_TRIGGER_LINKED_AURA:
        case SPELL_AURA_PERIODIC_DUMMY:
            return true;
        default:
            return false;
    }
}

uint32 Spells::StatRaidBuffPartners(uint32 spellId, uint32 (&partners)[4])
{
    uint32 count = 0;
    auto take = [&](uint32 const* ids, std::size_t size)
    {
        for (std::size_t i = 0; i < size; ++i)
        {
            if (count < 4 && SameStatRaidBuff(spellId, ids[i]))
            {
                partners[count++] = ids[i];
            }
        }
    };
    take(KINGS_AURAS, sizeof(KINGS_AURAS) / sizeof(KINGS_AURAS[0]));
    take(MARK_OF_THE_WILD_AURAS, sizeof(MARK_OF_THE_WILD_AURAS) / sizeof(MARK_OF_THE_WILD_AURAS[0]));
    take(SHALE_SPIDER_AURAS, sizeof(SHALE_SPIDER_AURAS) / sizeof(SHALE_SPIDER_AURAS[0]));
    return count;
}

bool Spells::IsRaidSpellHaste(uint32 spellId)
{
    return Holds(RAID_SPELL_HASTE_AURAS, spellId);
}

bool Spells::SameRaidBuffForms(uint32 spellId_1, uint32 spellId_2)
{
    static constexpr struct
    {
        uint32 single;
        uint32 raid;
    } FORMS[] =
    {
        { 79104, 79105 },   // Power Word: Fortitude
        { 79106, 79107 },   // Shadow Protection
        { 79060, 79061 },   // Mark of the Wild
        { 79057, 79058 },   // Arcane Brilliance
        { 79039, 79038 },   // Dalaran Brilliance
        { 79101, 79102 },   // Blessing of Might
        { 79062, 79063 },   // Blessing of Kings
    };
    for (auto const& form : FORMS)
    {
        if ((spellId_1 == form.single && spellId_2 == form.raid) ||
            (spellId_1 == form.raid && spellId_2 == form.single))
        {
            return true;
        }
    }
    return false;
}

bool Spells::IsMagicVulnerability(uint32 spellId)
{
    return Holds(MAGIC_VULNERABILITIES, spellId);
}

int32 Spells::MagicVulnerabilityWithoutAura(SpellEntry const& spell)
{
    for (ValueWithoutAuraRow const& row : VULNERABILITIES_WITHOUT_AURA)
    {
        if (row.spellId == spell.ID)
        {
            return spell.CalculateSimpleValue(row.effect);
        }
    }
    return 0;
}

int32 Spells::BleedVulnerability(SpellEntry const& spell)
{
    for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effect = spell.GetSpellEffect(SpellEffectIndex(i));
        if (effect && effect->EffectAura == SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT &&
            effect->EffectMiscValue_0 == MECHANIC_BLEED)
        {
            return std::max(spell.CalculateSimpleValue(SpellEffectIndex(i)), 0);
        }
    }
    return 0;
}

bool Spells::DruidSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    // Only pairs a later rule of SpellMgr::IsNoStackSpellDueToSpell would part: one icon, or two auras of one shape
    // in the druid's family. A spell with itself is such a pair.
    static constexpr struct
    {
        uint32 first;
        uint32 second;
    } PAIRS[] =
    {
        // Leader of the Pack (24932) and the Scrolls of Stamina's auras
        { 24932, 8099 }, { 24932, 8100 }, { 24932, 8101 }, { 24932, 12178 }, { 24932, 33081 }, { 24932, 43198 },
        { 24932, 48101 }, { 24932, 48102 }, { 24932, 89345 },
        { 16864, 16952 }, { 16864, 16954 },         // Omen of Clarity, Blood Frenzy's ranks
        { 16864, 37306 }, { 16864, 37311 },         // Omen of Clarity, the tier 4 set's Bear Rage and Cat Energy
        { 61336, 50322 },                           // Survival Instincts, its damage reduction
        { 52610, 52610 }, { 52610, 62071 }, { 62071, 62071 },  // Savage Roar, the Cat Form buff it casts
        { 63055, 63055 },                           // Glyph of Savage Roar
        { 29166, 29166 }, { 29166, 54833 }, { 54833, 54833 },  // Innervate, the glyph's mana
        { 49307, 49307 }, { 49307, 54832 }, { 54832, 54832 },  // Full Mana Regen, Glyph of Innervate
        { 40216, 42016 },                           // Dragonmaw Illusion, both
    };
    for (auto const& pair : PAIRS)
    {
        if ((spellId_1 == pair.first && spellId_2 == pair.second) ||
            (spellId_1 == pair.second && spellId_2 == pair.first))
        {
            return true;
        }
    }
    return false;
}
