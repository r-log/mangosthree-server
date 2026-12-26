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
#include "spells/data/tables/HealTables.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <algorithm>
#include <cstddef>
#include <vector>

TEST(SpellTables_TheClassNoneHealsThatActAsSpellHealsAreTwelve)
{
    // Divine Hymn's heal (64844), Lightwell's Renew (7001), Unleash Life's heal (73685), the two heals of Cleansing
    // Waters (86958, 86961), Light of Dawn (85222), the two ranks of Enlightened Judgements' heal (87188, 87189)
    // and the three of Protector of the Innocent's (94286, 94288, 94289), whose damage class is none in the client's
    // data
    CHECK(Spells::HealActsAsSpellHeal(64844));
    CHECK(Spells::HealActsAsSpellHeal(7001));
    CHECK(Spells::HealActsAsSpellHeal(73685));
    CHECK(Spells::HealActsAsSpellHeal(86958));
    CHECK(Spells::HealActsAsSpellHeal(86961));
    for (uint32 spellId : { 85222u, 87188u, 87189u, 94286u, 94288u, 94289u })
    {
        CHECK(Spells::HealActsAsSpellHeal(spellId));
    }

    // Divine Hymn's channel (64843), Glyph of Power Word: Shield's heal (56160), Echo of Light's heal over time
    // (77489), Flash Heal (2061), Renew (139), Unleash Elements (73680), the Earth Shield heal (379), Healing Stream's
    // heal (52042), Cleanse Spirit (51886), Light of the Ancient Kings (86678) and an id no table holds do not
    for (uint32 spellId : { 64843u, 56160u, 77489u, 2061u, 139u, 73680u, 379u, 52042u, 51886u, 86678u, 12345u, 0u })
    {
        CHECK(!Spells::HealActsAsSpellHeal(spellId));
    }

    // Lifebloom's bloom alone is both made a spell heal and kept from the done bonus
    CHECK(Spells::HealActsAsSpellHeal(33778) && Spells::HealTakesNoDoneBonus(33778));
    for (uint32 spellId : { 64844u, 7001u, 73685u, 86958u, 86961u, 85222u, 87188u, 87189u, 94286u, 94288u, 94289u,
                            56160u })
    {
        CHECK(!(Spells::HealActsAsSpellHeal(spellId) && Spells::HealTakesNoDoneBonus(spellId)));
    }

    // Lifebloom's bloom (33778) does; the two Lifeblooms (33763, 94447) do not
    CHECK(Spells::HealActsAsSpellHeal(33778));
    CHECK(!Spells::HealActsAsSpellHeal(33763));
    CHECK(!Spells::HealActsAsSpellHeal(94447));

    // The table holds exactly its twelve rows
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::HealActsAsSpellHeal(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(12));
}

TEST(SpellTables_TheGuardiansCopyTakesNoDoneBonusBesideTheFiveHealsThatTakeNone)
{
    // Glyph of Power Word: Shield's heal (56160), Divine Touch's heal (63544) and Light of the Ancient Kings (86678),
    // whose amount holds the paladin's healing-done percents already; so do the druid's blooms of Lifebloom (33778) and
    // Living Seed (48503) and his instant heal of Rejuvenation (64801)
    for (uint32 spellId : { 33778u, 48503u, 56160u, 63544u, 64801u, 86678u })
    {
        CHECK(Spells::HealTakesNoDoneBonus(spellId));
    }
    // The paladin's own heals, the guardian's form and its aura take it as any heal does
    for (uint32 spellId : { 19750u, 635u, 82326u, 25914u, 85673u, 633u, 86669u, 86674u, 12345u, 0u })
    {
        CHECK(!Spells::HealTakesNoDoneBonus(spellId));
    }
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::HealTakesNoDoneBonus(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(6));
}

TEST(SpellTables_TheHealRulesTakeTheElevenSpellHealsAsMagicAndEveryOtherSpellAsItsOwnClass)
{
    // Class none in the client's data: the eleven heals are taken as magic, Echo of Light's heal and any other spell as
    // none
    CHECK_EQ(Spells::HealRuleDamageClass(64844, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    CHECK_EQ(Spells::HealRuleDamageClass(7001, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    CHECK_EQ(Spells::HealRuleDamageClass(73685, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    CHECK_EQ(Spells::HealRuleDamageClass(86958, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    CHECK_EQ(Spells::HealRuleDamageClass(86961, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    for (uint32 spellId : { 85222u, 87188u, 87189u, 94286u, 94288u, 94289u })
    {
        CHECK_EQ(Spells::HealRuleDamageClass(spellId, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    }
    for (uint32 spellId : { 77489u, 56160u, 12345u, 0u })
    {
        CHECK_EQ(Spells::HealRuleDamageClass(spellId, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_NONE));
    }

    // Any other class stays as it is, for the eleven heals too
    for (uint32 damageClass : { uint32(SPELL_DAMAGE_CLASS_MAGIC), uint32(SPELL_DAMAGE_CLASS_MELEE),
                                uint32(SPELL_DAMAGE_CLASS_RANGED) })
    {
        for (uint32 spellId : { 64844u, 7001u, 73685u, 86958u, 86961u, 85222u, 94289u, 2061u, 12345u })
        {
            CHECK_EQ(Spells::HealRuleDamageClass(spellId, damageClass), damageClass);
        }
    }
}

// The two effects of the spell-heal table past the done bonus, on units: a heal stored as Divine Hymn's (64844), of
// damage class none, beside a class-none heal of the test's own that no table names, both of the priest family with
// Divine Hymn's class bit (C 0x4), and two auras of the test's own whose effect masks name that bit, standing for Grace
// (aura 283, 8%) and Holy Word: Serenity's crit aura (aura 308). The healer is a player, so his crit rolls, with the
// sheet of his holy crit set by call; the healed unit and the other caster are bare creatures (update fields
// allocated; no map, template or AI) with guids of their own. The auras are made through their constructors on rows
// put into the spell store, their holders naming their caster by guid, and put in the healed unit's list of their
// type.
namespace
{
    const uint32 kSpellHymnHeal = 64844;
    const uint32 kOtherClassNoneHeal = 94540;
    const uint32 kGraceLike = 94541;
    const uint32 kSerenityLike = 94542;
    const uint32 kOptionsHymnBit = 94543;
    const uint32 kOptionsPriestAura = 94544;

    SpellClassOptionsEntry s_optionsHymnBit;
    SpellClassOptionsEntry s_optionsPriestAura;
    ServerSpell s_healRuleRows[4];

    /// Puts the two heals and the two auras into the spell store, their class options into theirs and their effects
    /// beside them; the class options and the effects once.
    void StoreHealRuleRows()
    {
        static bool stored = false;
        struct Row
        {
            uint32 spellId;
            uint32 options;
            uint32 effect;
            uint32 aura;
            int32 points;
        };
        Row const rows[4] =
        {
            { kSpellHymnHeal, kOptionsHymnBit, SPELL_EFFECT_HEAL, 0, 1000 },
            { kOtherClassNoneHeal, kOptionsHymnBit, SPELL_EFFECT_HEAL, 0, 1000 },
            { kGraceLike, kOptionsPriestAura, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_HEALING_RECEIVED, 8 },
            { kSerenityLike, kOptionsPriestAura, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_CRIT_FROM_CASTER, 100 },
        };
        for (std::size_t i = 0; i < 4; ++i)
        {
            SpellEntry& row = s_healRuleRows[i].Entry();
            row.ID = rows[i].spellId;
            row.ClassOptionsID = rows[i].options;
            row.SchoolMask = SPELL_SCHOOL_MASK_HOLY;
            sSpellStore.SetEntry(rows[i].spellId, &row);
            if (stored)
            {
                continue;
            }
            SpellEffectEntry& effect = s_healRuleRows[i].effect;
            effect.SpellID = rows[i].spellId;
            effect.EffectIndex = EFFECT_INDEX_0;
            effect.Effect = rows[i].effect;
            effect.EffectAura = rows[i].aura;
            effect.EffectBasePoints = rows[i].points;
            effect.EffectSpellClassMask = rows[i].aura ? ClassFamilyMask(0, 0x4) : ClassFamilyMask();
            AddSpellEffectEntry(&effect);
        }
        if (!stored)
        {
            s_optionsHymnBit.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsHymnBit.SpellClassMask = ClassFamilyMask(0, 0x4);
            s_optionsPriestAura.SpellClassSet = SPELLFAMILY_PRIEST;
            sSpellClassOptionsStore.SetEntry(kOptionsHymnBit, &s_optionsHymnBit);
            sSpellClassOptionsStore.SetEntry(kOptionsPriestAura, &s_optionsPriestAura);
        }
        stored = true;
    }

    /// Takes the four rows out of the spell store.
    void ForgetHealRuleRows()
    {
        for (uint32 spellId : { kSpellHymnHeal, kOtherClassNoneHeal, kGraceLike, kSerenityLike })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    /// A creature of guid `guidLow` with its update fields allocated and no world, map, template or AI.
    class HealRuleUnit : public Creature
    {
        public:
            explicit HealRuleUnit(uint32 guidLow)
            {
                Object::_Create(guidLow, 50249, HIGHGUID_UNIT);
            }

            // The lists ListAura filled are emptied before the unit goes; their auras are the test's own.
            ~HealRuleUnit()
            {
                for (AuraType type : m_listedTypes)
                {
                    Auras().ByType(type).clear();
                }
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            /// Puts `aura` in the list of `type`, so the unit's reads of that aura type read it.
            void ListAura(AuraType type, Aura* aura)
            {
                Auras().ByType(type).push_back(aura);
                m_listedTypes.push_back(type);
            }

            /// Empties the list of `type`.
            void Unlist(AuraType type)
            {
                Auras().ByType(type).clear();
            }

        private:
            std::vector<AuraType> m_listedTypes;
    };

    /// A player of guid `guidLow`, never in a world.
    class HealRulePlayer : public Player
    {
        public:
            HealRulePlayer(WorldSession& session, uint32 guidLow) : Player(&session)
            {
                Object::_Create(guidLow, 0, HIGHGUID_PLAYER);
            }

            ~HealRulePlayer()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    /// An aura of the stored spell `spellId` at `points` on `healed`, whose holder names `caster` as its caster, put
    /// in the healed unit's list of `type`; its holder, which the caller deletes.
    SpellAuraHolder* ListedAura(HealRuleUnit& healed, uint32 spellId, AuraType type, int32 points, ObjectGuid caster)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &healed, NULL, NULL, NULL);
        holder->SetCasterGuid(caster);
        holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &points, holder, &healed), EFFECT_INDEX_0);
        healed.ListAura(type, holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
        return holder;
    }
}

TEST(SpellTables_DivineHymnsHealTakesItsHealersGraceAsASpellHealDoesAndAnotherClassNoneHealDoesNot)
{
    StoreHealRuleRows();
    {
        WorldSession session(1, "heal", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
        HealRulePlayer healer(session, 1);
        HealRuleUnit other(2);
        HealRuleUnit healed(3);
        SpellEntry const* hymn = sSpellStore.LookupEntry(kSpellHymnHeal);
        SpellEntry const* otherHeal = sSpellStore.LookupEntry(kOtherClassNoneHeal);
        REQUIRE(hymn != NULL && otherHeal != NULL);
        CHECK_EQ(hymn->GetDmgClass(), uint32(SPELL_DAMAGE_CLASS_NONE));
        CHECK_EQ(otherHeal->GetDmgClass(), uint32(SPELL_DAMAGE_CLASS_NONE));
        CHECK(healer.GetObjectGuid() != other.GetObjectGuid());

        // No aura on the healed unit: 1000 of either heal is taken as 1000.
        CHECK_EQ(healed.Combat().SpellHealingBonusTaken(&healer, hymn, 1000, HEAL, 1), uint32(1000));
        CHECK_EQ(healed.Combat().SpellHealingBonusTaken(&healer, otherHeal, 1000, HEAL, 1), uint32(1000));

        // His Grace, 8%: the Hymn's heal from him, and its tick, take it; from the other caster they do not; the other
        // class-none heal, though Grace's mask names its class bit, returns before it.
        SpellAuraHolder* grace = ListedAura(healed, kGraceLike, SPELL_AURA_MOD_HEALING_RECEIVED, 8,
                                            healer.GetObjectGuid());
        CHECK_EQ(healed.Combat().SpellHealingBonusTaken(&healer, hymn, 1000, HEAL, 1), uint32(1080));
        CHECK_EQ(healed.Combat().SpellHealingBonusTaken(&healer, hymn, 1000, DOT, 1), uint32(1080));
        CHECK_EQ(healed.Combat().SpellHealingBonusTaken(&other, hymn, 1000, HEAL, 1), uint32(1000));
        CHECK_EQ(healed.Combat().SpellHealingBonusTaken(&healer, otherHeal, 1000, HEAL, 1), uint32(1000));
        healed.Unlist(SPELL_AURA_MOD_HEALING_RECEIVED);
        delete grace;
    }
    ForgetHealRuleRows();
    CHECK(sSpellStore.LookupEntry(kSpellHymnHeal) == NULL);
}

TEST(SpellTables_DivineHymnsHealRollsItsCritAsAMagicHealDoesAndAnotherClassNoneHealNever)
{
    StoreHealRuleRows();
    {
        WorldSession session(1, "heal", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
        HealRulePlayer healer(session, 1);
        HealRuleUnit other(2);
        HealRuleUnit healed(3);
        SpellEntry const* hymn = sSpellStore.LookupEntry(kSpellHymnHeal);
        SpellEntry const* otherHeal = sSpellStore.LookupEntry(kOtherClassNoneHeal);
        REQUIRE(hymn != NULL && otherHeal != NULL);
        uint16 const holySheet = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_HOLY);

        // His holy crit at 100: the Hymn's heal crits; the other class-none heal never rolls.
        healer.SetFloatValue(holySheet, 100.0f);
        CHECK(healer.Combat().IsSpellCrit(&healed, hymn, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));
        CHECK(!healer.Combat().IsSpellCrit(&healed, otherHeal, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));

        // At 0, nothing crits.
        healer.SetFloatValue(holySheet, 0.0f);
        CHECK(!healer.Combat().IsSpellCrit(&healed, hymn, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));

        // His crit-from-caster aura at 100 on the healed unit, its mask naming the class bit: the Hymn's heal crits;
        // the other class-none heal still never rolls; the mask decides, not the kind of hit, so the same spell read
        // as a hit takes the aura too.
        SpellAuraHolder* own = ListedAura(healed, kSerenityLike, SPELL_AURA_MOD_CRIT_FROM_CASTER, 100,
                                          healer.GetObjectGuid());
        CHECK(healer.Combat().IsSpellCrit(&healed, hymn, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));
        CHECK(!healer.Combat().IsSpellCrit(&healed, otherHeal, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));
        CHECK(healer.Combat().IsSpellCrit(&healed, hymn, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, SPELL_DIRECT_DAMAGE));
        healed.Unlist(SPELL_AURA_MOD_CRIT_FROM_CASTER);
        delete own;

        // The other caster's: nothing crits.
        SpellAuraHolder* others = ListedAura(healed, kSerenityLike, SPELL_AURA_MOD_CRIT_FROM_CASTER, 100,
                                             other.GetObjectGuid());
        CHECK(!healer.Combat().IsSpellCrit(&healed, hymn, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));
        healed.Unlist(SPELL_AURA_MOD_CRIT_FROM_CASTER);
        delete others;
    }
    ForgetHealRuleRows();
    CHECK(sSpellStore.LookupEntry(kSpellHymnHeal) == NULL);
}

TEST(SpellTables_ArdentDefendersHealEchoOfLightsHealAndTheGuardiansCopyAreTheHealsThatIgnoreTheHealingTakenPercent)
{
    // Echo of Light's heal over time and Light of the Ancient Kings, whose amount holds the taken percent already,
    // and Ardent Defender's heal, which brings the paladin to exactly 15% of his maximum health
    CHECK(Spells::HealIgnoresTakenPercent(77489));
    CHECK(Spells::HealIgnoresTakenPercent(86678));
    CHECK(Spells::HealIgnoresTakenPercent(66235));

    // Echo of Light's mastery (77485), Divine Hymn's heal (64844), Lightwell's Renew (7001), Guardian Spirit (47788),
    // Flash Heal (2061), the Holy guardian's form (86669) and its aura (86674) and an id no table holds do not
    for (uint32 spellId : { 77485u, 64844u, 7001u, 47788u, 2061u, 86669u, 86674u, 12345u, 0u })
    {
        CHECK(!Spells::HealIgnoresTakenPercent(spellId));
    }

    // Living Seed's bloom (48503) does, Lifebloom's (33778) does not
    CHECK(Spells::HealIgnoresTakenPercent(48503));
    CHECK(!Spells::HealIgnoresTakenPercent(33778));

    // The table holds exactly its four rows
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::HealIgnoresTakenPercent(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(4));
}
