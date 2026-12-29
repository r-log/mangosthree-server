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

#include "support/TestHarness.h"

#include "Auth/BigNumber.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/TargetingTables.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/CastRuleTables.h"
#include "spells/data/tables/StackingTables.h"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

TEST(SpellTables_TheFiveFlagSetsHoldTheirSwitchesLiveLabelsAndNoOthers)
{
    for (uint32 spellId : { 17941u, 22008u, 34936u, 47283u, 51124u, 57761u, 64823u })
    {
        CHECK(IsOneChargeModifierAura(spellId));
    }
    for (uint32 spellId : { 60430u, 64193u, 65737u })
    {
        CHECK(IsHealthToMaxAura(spellId));
    }
    for (uint32 spellId : { 24575u, 24659u, 24662u, 26464u, 62519u, 63050u, 64455u, 65294u, 71564u })
    {
        CHECK(IsMaxStackAtCreateAura(spellId));
    }
    for (uint32 spellId : { 45284u, 45297u, 77451u, 88148u })
    {
        CHECK(IsOverloadIgnoringCastTime(spellId));
    }
    for (uint32 spellId : { 36573u, 42316u, 42385u })
    {
        CHECK(MayTargetTaxiFlyer(spellId));
    }

    // The switches' ids that are not 4.3.4 spells are in no set, and neither is an id no switch held. Hot Streak's
    // buff (48108) is in none: in 4.3.4 it holds no modifier effect and no charge. Nor is 54741, a Firestarter buff
    // that no 4.3.4 talent or spell casts.
    for (uint32 spellId : { 31834u, 34754u, 44401u, 48108u, 54741u, 12345u })
    {
        CHECK(!IsOneChargeModifierAura(spellId));
    }
    for (uint32 spellId : { 34027u, 55166u, 58914u, 74396u, 12345u })
    {
        CHECK(!IsMaxStackAtCreateAura(spellId));
    }
    for (uint32 spellId : { 45286u, 45296u, 49239u, 49240u, 45298u, 45302u, 49268u, 49269u, 2120u, 12345u })
    {
        CHECK(!IsOverloadIgnoringCastTime(spellId));
    }
    CHECK(!IsHealthToMaxAura(12345));
    CHECK(!MayTargetTaxiFlyer(12345));
}

TEST(SpellTables_DeepWoundsBleedAloneRollsItsUnspentDamageByTable)
{
    CHECK(Spells::RollsUnspentDamage(12721));

    // Ignite rolls by its own attribute, not by the table; the Deep Wounds talent ranks, Rend's bleed and an id no
    // table holds do not roll.
    for (uint32 spellId : { 12654u, 12834u, 12849u, 12867u, 94009u, 12345u, 0u })
    {
        CHECK(!Spells::RollsUnspentDamage(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::RollsUnspentDamage(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));
}

TEST(SpellTables_ImmolateAloneSetsTheConflagrateStateOfAHolder)
{
    CHECK_EQ(int(Spells::HolderAuraState(348)), int(AURA_STATE_CONFLAGRATE));

    // Shadowflame's damage over time no longer sets it (the old mask did), nor do Conflagrate itself, Unstable
    // Affliction, the NPC ranks of Immolate, the spells the other classes' states come from, nor an id no table holds.
    for (uint32 spellId : { 47960u, 47897u, 17962u, 30108u, 44267u, 46191u, 172u, 5782u, 31803u, 12345u, 0u })
    {
        CHECK_EQ(int(Spells::HolderAuraState(spellId)), int(Spells::NoAuraState));
    }
    CHECK_EQ(int(Spells::NoAuraState), 0);

    // The table holds exactly its eighteen rows (Immolate, Blood Presence, the two Victorious holders, the eight
    // seals, the druid's three Rejuvenations, Regrowth and Faerie Fire, and Deadly Poison).
    CHECK_EQ(int(Spells::HolderAuraState(2818)), int(AURA_STATE_DEADLY_POISON));
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::HolderAuraState(spellId) != Spells::NoAuraState)
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(18));
}

TEST(SpellTables_BloodPresenceSetsTheDefenseStateRuneStrikeAsksFor)
{
    CHECK_EQ(int(Spells::HolderAuraState(48263)), int(AURA_STATE_DEFENSE));

    // The other presences, the window's spells (56816, 56817) and Rune Strike itself set none.
    for (uint32 spellId : { 48265u, 48266u, 56815u, 56816u, 56817u, 61261u })
    {
        CHECK_EQ(int(Spells::HolderAuraState(spellId)), int(Spells::NoAuraState));
    }
}

TEST(SpellTables_BothVictoriousHoldersSetVictoryRushsState)
{
    CHECK_EQ(int(Spells::HolderAuraState(32216)), int(AURA_STATE_WARRIOR_VICTORY_RUSH));
    CHECK_EQ(int(Spells::HolderAuraState(82368)), int(AURA_STATE_WARRIOR_VICTORY_RUSH));
    CHECK_EQ(int(Spells::HolderAuraState(348)), int(AURA_STATE_CONFLAGRATE));

    // The spells around them (the Victorious proc 32215, Victory Rush 34428, the trigger 80128) set none.
    for (uint32 spellId : { 32215u, 34428u, 80128u, 32217u, 82369u })
    {
        CHECK_EQ(int(Spells::HolderAuraState(spellId)), int(Spells::NoAuraState));
    }
}

TEST(SpellTables_InquisitionIsTheOnlySpellThatLastsItsDurationForEachHolyPower)
{
    // Inquisition 84963 lasts its 4 s for each Holy Power the cast spent; Word of Glory (85673), Guardian of Ancient
    // Kings (86150), Avenging Wrath (31884), the Zealotry that gives Inquisition its free cast (85696), the ids beside
    // 84963 and ids no table holds last their own duration.
    CHECK(Spells::LastsPerHolyPower(84963));
    for (uint32 spellId : { 85673u, 86150u, 31884u, 85696u, 84962u, 84964u, 12345u, 0u })
    {
        CHECK(!Spells::LastsPerHolyPower(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::LastsPerHolyPower(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));
}

TEST(SpellTables_DragonsBreathShackleUndeadAndTheirGlyphsAreTheDisorientGroup)
{
    for (uint32 spellId : { 31661u, 35250u, 37289u, 56373u, 9484u, 40135u, 57986u })
    {
        CHECK_EQ(int(Spells::DiminishingGroupOf(spellId)), int(DIMINISHING_DISORIENT));
    }

    // Deep Freeze, Mind Control, Psychic Scream and ids no table holds have none
    for (uint32 spellId : { 0u, 12345u, 44572u, 605u, 8122u })
    {
        CHECK_EQ(int(Spells::DiminishingGroupOf(spellId)), int(DIMINISHING_NONE));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::DiminishingGroupOf(spellId) != DIMINISHING_NONE)
        {
            ++rows;
        }
    }
    // the seven rows of the mage and the priest, Hamstring's two, the death knight's four, the druid's five, Hunter's
    // Mark, the hunter's two sleeps with the creatures' seven, the rogue's Blind and Crippling Poison's two, and the
    // creatures' fifteen of those two kinds
    CHECK_EQ(rows, uint32(46));
}

TEST(SpellTables_HungeringColdIsDisorientAndTheChilblainsRootsShareTheCastRootsGroup)
{
    // 49203 answered the same group before by its icon, which its glyph's passive shares
    for (uint32 spellId : { 49203u, 63331u })
    {
        CHECK_EQ(int(Spells::DiminishingGroupOf(spellId)), int(DIMINISHING_DISORIENT));
    }
    for (uint32 spellId : { 96293u, 96294u })
    {
        CHECK_EQ(int(Spells::DiminishingGroupOf(spellId)), int(DIMINISHING_CONTROL_ROOT));
    }
}

TEST(SpellTables_HamstringAndImprovedHamstringAreTheLimitOnlyGroup)
{
    // the warrior's rows: the duration limit of a hit on a player, which the family's mask 0x2 gave both
    for (uint32 spellId : { 1715u, 24428u })
    {
        CHECK_EQ(int(Spells::DiminishingGroupOf(spellId)), int(DIMINISHING_LIMITONLY));
    }

    // Rend (94009), Thunder Clap (6343), Sunder Armor (7386) and Overpower (7384) hold none
    for (uint32 spellId : { 94009u, 6343u, 7386u, 7384u })
    {
        CHECK_EQ(int(Spells::DiminishingGroupOf(spellId)), int(DIMINISHING_NONE));
    }
}

TEST(SpellTables_HuntersMarkIsLimitOnlyAndHoldsAPlayerForThirtySeconds)
{
    CHECK_EQ(int(Spells::DiminishingGroupOf(1130)), int(DIMINISHING_LIMITONLY));
    CHECK_EQ(Spells::PvpDurationLimitMs(1130), int32(30000));

    // Marked for Death's copy of the mark (88691) lasts 15 s of its own and holds no row
    CHECK_EQ(int(Spells::DiminishingGroupOf(88691)), int(DIMINISHING_NONE));
    CHECK_EQ(Spells::PvpDurationLimitMs(88691), int32(0));
}

TEST(SpellTables_BladestormsImmunityMaskIsWhatItsTextNamesAndUnlistedSpellsKeepTheirMask)
{
    // Bladestorm (46924) holds the number 1733, which names no stun, fear or polymorph: the table gives every
    // mechanic of loss of control and movement impairment, without the disarm ("unless killed or disarmed")
    uint32 const lossOfControl = uint32(IMMUNE_TO_MOVEMENT_IMPAIRMENT_AND_LOSS_CONTROL_MASK);
    uint32 const disarm = 1u << (MECHANIC_DISARM - 1);
    CHECK_EQ(Spells::ImmunityMaskOf(46924, 1733), lossOfControl);
    for (uint32 mechanic : { MECHANIC_STUN, MECHANIC_FEAR, MECHANIC_POLYMORPH, MECHANIC_ROOT, MECHANIC_SNARE })
    {
        CHECK(Spells::ImmunityMaskOf(46924, 1733) & (1u << (mechanic - 1)));
    }
    CHECK_EQ(Spells::ImmunityMaskOf(46924, 1733) & disarm, uint32(0));

    // the creature copies and Whirlpool stop for nothing but death
    for (uint32 spellId : { 67541u, 69652u, 78732u })
    {
        CHECK_EQ(Spells::ImmunityMaskOf(spellId, 1733), lossOfControl | disarm);
    }

    // the cast check lets none of them be cast from a stun: it keeps the data's number (46924's less the disarm)
    CHECK_EQ(Spells::CastImmunityMaskOf(46924, 1733), uint32(1729));
    CHECK_EQ(Spells::CastImmunityMaskOf(67541, 1733), uint32(1733));
    CHECK_EQ(Spells::CastImmunityMaskOf(61851, 1733), lossOfControl);

    // Another spell keeps the mask the data holds, the disarm bit and all: Berserker Rage (18499), Every Man for Himself
    // (59752), Shield Wall (871) and an id no table holds
    for (uint32 spellId : { 18499u, 59752u, 871u, 12345u, 0u })
    {
        CHECK_EQ(Spells::ImmunityMaskOf(spellId, 1733), uint32(1733));
        CHECK_EQ(Spells::ImmunityMaskOf(spellId, 4), uint32(4));
    }
}

TEST(SpellTables_VengeancesBuffAloneSetsNoEnrageStateThoughItsDispelTypeIsEnrage)
{
    // Vengeance's buff (76691): the text reads "does not activate Enraged Regeneration"
    CHECK(Spells::SetsNoEnrageState(76691));

    // Death Wish (12292), Berserker Rage (18499), the Enrage buff (14202), Enraged Regeneration (55694), Vengeance's
    // passives (93098) and an id no table holds set it as they did
    for (uint32 spellId : { 12292u, 18499u, 14202u, 55694u, 93098u, 84839u, 12345u, 0u })
    {
        CHECK(!Spells::SetsNoEnrageState(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::SetsNoEnrageState(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));
}

TEST(SpellTables_EverySealAndNoOtherSpellSetsJudgementsStateOfItsHolder)
{
    // The state Judgement's cast check asks for (caster aura state 5) stands while any holder of a seal does: each seal
    // is a holder row, and no spell of another kind is.
    uint32 seals = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        bool const seal = Spells::PaladinSpellSpecific(spellId) == SPELL_SEAL;
        CHECK((Spells::HolderAuraState(spellId) == AURA_STATE_JUDGEMENT) == seal);
        seals += seal ? 1 : 0;
    }
    CHECK_EQ(seals, uint32(8));
    CHECK_EQ(int(AURA_STATE_JUDGEMENT), 5);

    // Seal of Justice is one of them, as the other three are
    for (uint32 spellId : { 20154u, 20164u, 20165u, 31801u })
    {
        CHECK_EQ(int(Spells::HolderAuraState(spellId)), int(AURA_STATE_JUDGEMENT));
    }
    // and the judgements, the blessings and the strikes of the seals set none
    for (uint32 spellId : { 31804u, 20187u, 54158u, 20271u, 19740u, 20170u, 25742u, 20167u, 31803u, 42463u })
    {
        CHECK_EQ(int(Spells::HolderAuraState(spellId)), int(Spells::NoAuraState));
    }
}

TEST(SpellTables_RepentanceHoldsAPlayerForSixSecondsAtMost)
{
    // Repentance (20066): 6000 ms, in place of the generic 8 s limit of a duration-limited group
    CHECK_EQ(Spells::PvpDurationLimitMs(20066), int32(6000));

    // The spells next to it, a paladin stun (Hammer of Justice 853), the other spells whose limit the engine keeps
    // elsewhere (Freezing Trap 3355), Faerie Fire's cast (770) and the spell 0 hold none in this table
    for (uint32 spellId : { 20065u, 20067u, 853u, 3355u, 770u, 12345u, 0u })
    {
        CHECK_EQ(Spells::PvpDurationLimitMs(spellId), int32(0));
    }
}

TEST(SpellTables_TheDiminishingLimitOfRepentanceIsTheTablesAndEveryOtherSpellKeepsTheGenericEightSeconds)
{
    // The engine's answer reads the table first: Repentance (a spell with no class options row in this store: the
    // retired paladin arm read the family and a class mask, which no row of the store holds) holds a player 6 s in
    // the disorient group it is in, and another paladin stun, Hammer of Justice, the generic 8 s of a duration-limited
    // group.
    ServerSpell repentance;
    repentance.Entry().ID = 20066;
    ServerSpell hammer;
    hammer.Entry().ID = 853;
    CHECK_EQ(GetDiminishingReturnsLimitDuration(DIMINISHING_DISORIENT, &repentance.Entry()), int32(6000));
    CHECK_EQ(GetDiminishingReturnsLimitDuration(DIMINISHING_CONTROL_STUN, &hammer.Entry()), int32(8000));

    // A group with no duration limit has none, whatever the spell: the table is read after that test.
    CHECK_EQ(GetDiminishingReturnsLimitDuration(DIMINISHING_NONE, &repentance.Entry()), int32(0));
}

TEST(SpellTables_ThePresencesAndFormsHiddenAurasStandThroughADeath)
{
    // Improved Blood Presence's rune speed and Improved Frost Presence's runic power, whose client data lacks the
    // death-persistent attribute or the arena one: the table holds them, and a death keeps them though no attribute
    // says so. The other hidden auras (61261, 63622) carry the attributes in the client data and are not in it. Tree of
    // Life's 81098 lacks them too: an arena entry leaves the form, so it must leave the passive; 81097 is passive.
    for (uint32 spellId : { 63611u, 63621u, 81098u })
    {
        CHECK(Spells::StandsWithItsPresence(spellId));
        ServerSpell companion;
        companion.Entry().ID = spellId;
        CHECK(IsDeathPersistentSpell(&companion.Entry()));
    }
    for (uint32 spellId : { 48263u, 48265u, 48266u, 61261u, 63622u, 50397u, 33891u, 81097u, 0u })
    {
        CHECK(!Spells::StandsWithItsPresence(spellId));
    }
    ServerSpell other;
    other.Entry().ID = 12345;
    CHECK(!IsDeathPersistentSpell(&other.Entry()));
}

TEST(SpellTables_ADebuffWithoutATimeStandsBesideItsOwnPartnersAlone)
{
    std::pair<uint32, uint32> const pairs[] =
    {
        { 30069, 12721 }, { 30069, 94009 }, { 30070, 12721 }, { 30070, 94009 }, { 81325, 55095 },
        { 81326, 55095 }, { 85539, 702 }, { 85540, 702 }, { 85541, 702 }, { 85542, 702 },
        { 58683, 2818 }, { 58683, 3409 }, { 58683, 5760 }, { 58683, 13218 },
        { 58684, 2818 }, { 58684, 3409 }, { 58684, 5760 }, { 58684, 13218 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::StandsOnlyBeside(pair.first, pair.second));
        CHECK(!Spells::StandsOnlyBeside(pair.second, pair.first));
    }
    CHECK(!Spells::StandsOnlyBeside(81325, 94009));
    CHECK(!Spells::StandsOnlyBeside(30069, 55095));
    CHECK(!Spells::StandsOnlyBeside(46857, 94009));
    CHECK(!Spells::StandsOnlyBeside(63311, 702));
}

TEST(SpellTables_ALoadedDebuffGoesWhenItsCastersPartnerDidNotLoad)
{
    uint64 const first = 1;
    uint64 const second = 2;
    Spells::LoadedAura const held[] = { { 81325, first }, { 55095, first }, { 81325, second }, { 30070, second },
                                        { 12721, second } };
    std::size_t const count = sizeof(held) / sizeof(held[0]);

    CHECK(!Spells::LostItsPartners(81325, first, held, count));
    CHECK(Spells::LostItsPartners(81325, second, held, count));
    CHECK(!Spells::LostItsPartners(30070, second, held, count));
    CHECK(Spells::LostItsPartners(30070, first, held, count));
    CHECK(Spells::LostItsPartners(81326, first, held, 1));
    CHECK(Spells::LostItsPartners(81325, first, held, 0));
    // a spell without partners stays, alone too
    CHECK(!Spells::LostItsPartners(55095, first, held, 0));
    CHECK(!Spells::LostItsPartners(46857, first, held, count));
}

TEST(SpellTables_TheForcedMovesAreTheFourEffectsWithoutAMechanic)
{
    for (uint32 effect : { 98u, 124u, 144u, 145u })
    {
        CHECK(Spells::IsForcedMove(effect));
    }
    for (uint32 effect : { 0u, 3u, 42u, 114u })
    {
        CHECK(!Spells::IsForcedMove(effect));
    }
}

TEST(AuraRuleTables_AStealOnlyRemovesLavaFlowsHaste)
{
    CHECK(Spells::StealOnlyRemoves(65264));
    CHECK(!Spells::StealOnlyRemoves(2825));
}
