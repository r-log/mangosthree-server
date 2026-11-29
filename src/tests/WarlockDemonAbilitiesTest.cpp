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

/// Tests of the warlock's demon files: pets/Felhunter.cpp and pets/Succubus.cpp: the rows they register, in the game's
/// table too; the state a new demon spell starts in; Shadow Bite's multiplier for each of its owner's damage over time
/// effects and the ten spells those are, counted on a victim that holds some; Devour Magic's heal for a first effect
/// and a spell power, and when it is cast again at the warlock; and when Seduction strips the target's damage over
/// time. Rows run on bare Creatures (update fields allocated; no world, map, template or AI) wherever they cast
/// nothing. Devour Magic's heal in play, its cast again at the warlock, a demon's first casts of Blood Pact and Fel
/// Intelligence, Sacrifice's cost and Seduction's strip need a world: scenarios 1319, 1320 and 1321 record them.

#include "TestHarness.h"
#include "spells/classes/warlock/pets/Felhunter.h"
#include "spells/classes/warlock/pets/Succubus.h"
#include "spells/SpellScriptHooks.h"
#include "spells/SpellScriptQueries.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace
{
    uint32 const SHADOW_BITE = 54049;
    uint32 const DEVOUR_MAGIC = 19505;
    uint32 const DEVOUR_MAGIC_HEAL = 19658;
    uint32 const GLYPH_OF_FELHUNTER = 56249;
    uint32 const SEDUCTION = 6358;
    uint32 const GLYPH_OF_SEDUCTION = 56250;
    uint32 const SACRIFICE = 7812;
    uint32 const CORRUPTION = 172;
    uint32 const IMMOLATE = 348;
    uint32 const BANE_OF_AGONY = 980;
    uint32 const SHADOW_BOLT = 686;

    // Spell Lock, Torment, Blood Pact and Fel Intelligence beside Shadow Bite.
    uint32 const SPELL_LOCK = 19647;
    uint32 const TORMENT = 3716;
    uint32 const BLOOD_PACT = 6307;
    uint32 const FEL_INTELLIGENCE = 54424;

    // A spell of the tests' own with Shadow Bite's third effect (30) in the effect table.
    uint32 const BITE_ROW = 94901;

    // The guid parts of the units the tests stand a victim and a demon up as.
    uint32 const VICTIM_ENTRY = 50249;
    uint32 const VICTIM_COUNTER = 600031;
    uint32 const DEMON_ENTRY = 417;
    uint32 const DEMON_COUNTER = 600032;
    uint32 const STRANGER_COUNTER = 600033;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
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

            // Puts `holder` in the holder map under `spellId`, as Unit::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A Spell.dbc row with only its id; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // Shadow Bite's third effect (30), put in the effect table once under the test's own id.
    void StoreBiteEffect()
    {
        static SpellEffectEntry third;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        third = SpellEffectEntry();
        third.SpellID = BITE_ROW;
        third.EffectIndex = EFFECT_INDEX_2;
        third.Effect = 0;
        third.EffectBasePoints = 30;
        AddSpellEffectEntry(&third);
    }

    // Holders of the spells `ids` on `victim`, made through the constructor with no caster, so the victim is their
    // caster, and put in its holder map; the spells are zeroed rows the spell store holds for the life of the object.
    class StoredHolders
    {
        public:
            StoredHolders(BareCreature& victim, std::vector<uint32> const& ids) : m_spells(ids.size())
            {
                for (std::size_t i = 0; i < ids.size(); ++i)
                {
                    m_spells[i].Entry().ID = ids[i];
                    sSpellStore.SetEntry(ids[i], &m_spells[i].Entry());
                    m_ids.push_back(ids[i]);
                    SpellAuraHolder* holder = new SpellAuraHolder(&m_spells[i].Entry(), &victim, NULL, NULL, NULL);
                    m_holders.emplace_back(holder);
                    victim.HoldAura(ids[i], *holder);
                }
            }

            ~StoredHolders()
            {
                for (uint32 id : m_ids)
                {
                    sSpellStore.SetEntry(id, NULL);
                }
            }

        private:
            std::vector<ServerSpell> m_spells;
            std::vector<uint32> m_ids;
            std::vector<std::unique_ptr<SpellAuraHolder> > m_holders;
    };

    // Two floats a hair apart count as one.
    bool Near(float a, float b)
    {
        float const diff = a > b ? a - b : b - a;
        return diff < 0.00001f;
    }
}

TEST(WarlockDemonAbilities_TheFilesHoldTheirRowsInTheGame)
{
    // The Felhunter: the damage-done row of 54049, the effect-value row and the after-hit row of 19658; the Succubus:
    // the aura-apply row of 6358. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterFelhunter(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterSuccubus(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DamageDoneHook>(SHADOW_BITE) != NULL);
    CHECK(game.Find<DamageDoneHook>(SHADOW_BITE) == registry.Find<DamageDoneHook>(SHADOW_BITE));
    CHECK(registry.Find<EffectValueHook>(DEVOUR_MAGIC_HEAL) != NULL);
    CHECK(game.Find<EffectValueHook>(DEVOUR_MAGIC_HEAL) == registry.Find<EffectValueHook>(DEVOUR_MAGIC_HEAL));
    CHECK(registry.Find<AfterHitHook>(DEVOUR_MAGIC_HEAL) != NULL);
    CHECK(game.Find<AfterHitHook>(DEVOUR_MAGIC_HEAL) == registry.Find<AfterHitHook>(DEVOUR_MAGIC_HEAL));
    CHECK(registry.Find<AuraApplyHook>(SEDUCTION) != NULL);
    CHECK(game.Find<AuraApplyHook>(SEDUCTION) == registry.Find<AuraApplyHook>(SEDUCTION));

    // Devour Magic itself, Sacrifice, the glyphs and the other hooks of these spells hold none of these rows: Sacrifice's
    // health cost is its spell's own (a health power cost of a quarter of the create health).
    CHECK(game.Find<DamageDoneHook>(DEVOUR_MAGIC) == NULL);
    CHECK(game.Find<EffectValueHook>(DEVOUR_MAGIC) == NULL);
    CHECK(game.Find<AfterHitHook>(DEVOUR_MAGIC) == NULL);
    CHECK(game.Find<DummyEffectHook>(SACRIFICE) == NULL);
    CHECK(game.Find<AuraApplyHook>(SACRIFICE) == NULL);
    CHECK(game.Find<AuraApplyHook>(GLYPH_OF_SEDUCTION) == NULL);
    CHECK(game.Find<AfterHitHook>(GLYPH_OF_FELHUNTER) == NULL);
    CHECK(game.Find<AfterHitHook>(SHADOW_BITE) == NULL);
    CHECK(game.Find<EffectValueHook>(SHADOW_BITE) == NULL);
    CHECK(game.Find<AuraApplyHook>(SHADOW_BITE) == NULL);
}

TEST(WarlockDemonAbilities_TheFiveDemonSpellsStartOnAutocastAndEveryOtherStartsAsTheRuleSays)
{
    SpellRowStorage storage;
    for (uint32 spellId : { SHADOW_BITE, SPELL_LOCK, TORMENT, BLOOD_PACT, FEL_INTELLIGENCE })
    {
        CHECK_EQ(uint32(Spells::PetSpellAutocastDefault(SpellRow(storage, spellId))), uint32(ACT_ENABLED));
    }

    // Devour Magic and its heal, Sacrifice, Seduction and a hunter pet's Bite (17253): rows with no effect, so no harm
    // and no damage, which the rule leaves off; the table does not name them.
    for (uint32 spellId : { DEVOUR_MAGIC, DEVOUR_MAGIC_HEAL, SACRIFICE, SEDUCTION, 17253u })
    {
        CHECK_EQ(uint32(Spells::PetSpellAutocastDefault(SpellRow(storage, spellId))), uint32(ACT_DISABLED));
    }
}

TEST(WarlockDemonAbilities_TheDamageOverTimeIdsAreTheElevenWarlockEffectsInOrder)
{
    // Corruption, Immolate, Bane of Doom, Drain Life, Bane of Agony, Drain Soul, Seed of Corruption, Unstable
    // Affliction, Shadowflame and Drain Life under Soulburn: the player spells of the client's data of the warlock's
    // skill lines with a periodic damage effect at their target; and Burning Embers, Soul Fire's talent effect.
    uint32 const expected[] = { 172, 348, 603, 689, 980, 1120, 27243, 30108, 47960, 85421, 89420 };
    std::size_t const count = Warlock::OwnDamageOverTimeIdCount();
    CHECK_EQ(count, sizeof(expected) / sizeof(expected[0]));
    uint32 const* ids = Warlock::OwnDamageOverTimeIds();
    REQUIRE(ids != NULL);
    for (std::size_t i = 0; i < sizeof(expected) / sizeof(expected[0]) && i < count; ++i)
    {
        CHECK_EQ(ids[i], expected[i]);
    }

    // Ascending, each once.
    CHECK(std::is_sorted(ids, ids + count));
    CHECK(std::adjacent_find(ids, ids + count) == ids + count);

    // Hellfire (1949, 85403) and Rain of Fire (5740, 42223) damage around their caster or a place, Conflagrate's own
    // damage over time (71384) is no holder the engine makes, and the copies the client's data holds for creatures
    // (18671, 69404, 71112, 44267, 46191) are no player's: none is on the list.
    for (uint32 spellId : { 1949u, 85403u, 5740u, 42223u, 71384u, 18671u, 69404u, 71112u, 44267u, 46191u, 686u, 0u })
    {
        CHECK(std::find(ids, ids + count, spellId) == ids + count);
    }
}

TEST(WarlockDemonAbilities_ShadowBitesFactorIsOnePlusThirtyPercentForEachEffect)
{
    // The client's number: the third effect, 30.
    CHECK(Near(Warlock::ShadowBiteFactor(0, 30), 1.0f));
    CHECK(Near(Warlock::ShadowBiteFactor(1, 30), 1.3f));
    CHECK(Near(Warlock::ShadowBiteFactor(2, 30), 1.6f));
    CHECK(Near(Warlock::ShadowBiteFactor(3, 30), 1.9f));
    CHECK(Near(Warlock::ShadowBiteFactor(4, 30), 2.2f));

    // A percent of 0 or less adds nothing, whatever the count.
    CHECK(Near(Warlock::ShadowBiteFactor(3, 0), 1.0f));
    CHECK(Near(Warlock::ShadowBiteFactor(3, -30), 1.0f));
}

TEST(WarlockDemonAbilities_TheCountIsTheOwnersHoldersOfTheTenSpellsOnTheVictim)
{
    BareCreature victim;
    victim.Be(VICTIM_ENTRY, VICTIM_COUNTER);
    ObjectGuid const owner = victim.GetObjectGuid();
    ObjectGuid const stranger(HIGHGUID_UNIT, DEMON_ENTRY, STRANGER_COUNTER);

    // No holder counts none.
    CHECK_EQ(Warlock::OwnDamageOverTimeCount(victim, owner), uint32(0));

    // Corruption, Immolate and Bane of Agony count, each once (the holders here are cast by the victim itself, whose
    // guid the count is asked of); Shadow Bolt's holder is no damage over time and counts none; another caster's count
    // is its own: none.
    StoredHolders holders(victim, { CORRUPTION, IMMOLATE, BANE_OF_AGONY, SHADOW_BOLT });
    CHECK_EQ(Warlock::OwnDamageOverTimeCount(victim, owner), uint32(3));
    CHECK_EQ(Warlock::OwnDamageOverTimeCount(victim, stranger), uint32(0));
}

TEST(WarlockDemonAbilities_ShadowBitesDoneRowMultipliesTheHitByTheOwnersEffects)
{
    StoreBiteEffect();
    BareCreature victim;
    victim.Be(VICTIM_ENTRY, VICTIM_COUNTER);
    BareCreature demon;
    demon.Be(DEMON_ENTRY, DEMON_COUNTER);
    demon.BeOwnedBy(victim.GetObjectGuid());
    SpellRowStorage biteRow;
    SpellEntry const& bite = SpellRow(biteRow, BITE_ROW);

    // No effect of the owner's on the victim: the multiplier stays as it was.
    float mod = 1.0f;
    DamageDoneContext none(demon, victim, bite, SPELL_DIRECT_DAMAGE, mod);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DamageDoneHook>(SHADOW_BITE, none).IsContinue());
    CHECK(Near(mod, 1.0f));

    // Three of his on it: the multiplier is raised by ninety percent of what it was, a multiplier the hit already
    // carried (1.1 here) included.
    StoredHolders holders(victim, { CORRUPTION, IMMOLATE, BANE_OF_AGONY });
    mod = 1.1f;
    DamageDoneContext three(demon, victim, bite, SPELL_DIRECT_DAMAGE, mod);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DamageDoneHook>(SHADOW_BITE, three).IsContinue());
    CHECK(Near(mod, 1.1f * 1.9f));

    // A demon of another owner takes none of them.
    BareCreature other;
    other.Be(DEMON_ENTRY, STRANGER_COUNTER);
    other.BeOwnedBy(ObjectGuid(HIGHGUID_UNIT, DEMON_ENTRY, STRANGER_COUNTER + 1));
    mod = 1.0f;
    DamageDoneContext foreign(other, victim, bite, SPELL_DIRECT_DAMAGE, mod);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DamageDoneHook>(SHADOW_BITE, foreign).IsContinue());
    CHECK(Near(mod, 1.0f));
}

TEST(WarlockDemonAbilities_DevourMagicsHealIsItsScaledValueAndTheCoefficientsShareOfTheDemonsSpellPower)
{
    // The heal's own first effect at the demon's level: its scaling row's 1.334 of the warlock scale of the level
    // (861.8552 at 80, 962.33563 at 85), cut to a whole number: 1149 and 1283.
    int32 const at80 = int32(1.334f * 861.8552f);
    int32 const at85 = int32(1.334f * 962.33563f);
    CHECK_EQ(at80, 1149);
    CHECK_EQ(at85, 1283);

    // The coefficient's share (0.3) of the demon's spell power, the fraction cut off, on top of it.
    CHECK_EQ(Warlock::DevourMagicHeal(at85, 0.3f, 0), 1283);
    CHECK_EQ(Warlock::DevourMagicHeal(at85, 0.3f, 1000), 1283 + 300);
    CHECK_EQ(Warlock::DevourMagicHeal(at85, 0.3f, 4750), 1283 + 1425);
    CHECK_EQ(Warlock::DevourMagicHeal(at80, 0.3f, 1001), 1149 + 300);

    // No spell power, a negative one and no coefficient add nothing.
    CHECK_EQ(Warlock::DevourMagicHeal(at85, 0.3f, -500), 1283);
    CHECK_EQ(Warlock::DevourMagicHeal(at85, 0.0f, 4750), 1283);
    CHECK_EQ(Warlock::DevourMagicHeal(at85, -0.3f, 4750), 1283);
}

TEST(WarlockDemonAbilities_DevourMagicsHealGoesAgainToTheWarlockOnlyWhenItHealedTheDemonAndHeHoldsTheGlyph)
{
    CHECK(Warlock::DevourMagicHealsOwner(true, true));
    CHECK(!Warlock::DevourMagicHealsOwner(true, false));
    CHECK(!Warlock::DevourMagicHealsOwner(false, true));
    CHECK(!Warlock::DevourMagicHealsOwner(false, false));
}

TEST(WarlockDemonAbilities_DevourMagicsAfterHitRowCastsNothingForADemonWhoseOwnerIsNotFound)
{
    // A bare demon has no world to find its owner in, so the glyph is not held and nothing is cast: the heal stands at
    // its one cast.
    BareCreature demon;
    demon.Be(DEMON_ENTRY, DEMON_COUNTER);
    demon.BeOwnedBy(ObjectGuid(HIGHGUID_UNIT, VICTIM_ENTRY, VICTIM_COUNTER));
    SpellRowStorage healRow;
    SpellEntry const& heal = SpellRow(healRow, DEVOUR_MAGIC_HEAL);
    AfterHitContext ctx(demon, demon, heal, 1283, false, 0, 0, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(DEVOUR_MAGIC_HEAL, ctx).IsContinue());
}

TEST(WarlockDemonAbilities_SeductionStripsTheTargetsDamageOverTimeOnlyWhenItLandedForAnOwnerWithTheGlyph)
{
    CHECK(Warlock::SeductionStripsDamageOverTime(true, true));
    CHECK(!Warlock::SeductionStripsDamageOverTime(true, false));
    CHECK(!Warlock::SeductionStripsDamageOverTime(false, true));
    CHECK(!Warlock::SeductionStripsDamageOverTime(false, false));
}
