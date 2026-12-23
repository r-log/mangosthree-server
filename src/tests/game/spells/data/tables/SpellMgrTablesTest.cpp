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
#include "spells/data/tables/HealTables.h"
#include "spells/data/tables/ClassSpellTables.h"

#include <algorithm>
#include <cstddef>
#include <vector>

TEST(SpellTables_TheGooberSpellsAnswerTheirReplacementsAndAnyOtherIdItself)
{
    CHECK_EQ(GetGooberCastSpell(34448), uint32(26566));
    CHECK_EQ(GetGooberCastSpell(34452), uint32(26572));
    CHECK_EQ(GetGooberCastSpell(37639), uint32(36326));
    CHECK_EQ(GetGooberCastSpell(45367), uint32(45371));
    CHECK_EQ(GetGooberCastSpell(45370), uint32(45368));
    CHECK_EQ(GetGooberCastSpell(12345), uint32(12345));
    CHECK_EQ(GetGooberCastSpell(0), uint32(0));
}

TEST(SpellTables_FerociousInspirationAnswersItsPetAuraAndNothingElse)
{
    CHECK_EQ(GetFerociousInspirationPetAura(34460), uint32(75447));
    // The two lower ranks are not 4.3.4 spells: no player knows them.
    CHECK_EQ(GetFerociousInspirationPetAura(34455), uint32(0));
    CHECK_EQ(GetFerociousInspirationPetAura(34459), uint32(0));
    CHECK_EQ(GetFerociousInspirationPetAura(12345), uint32(0));
}

TEST(SpellTables_TheTwoCoreHandledMasteryProcsAreTheSetAndNoOther)
{
    for (uint32 spellId : { 76659u, 76669u })
    {
        CHECK(IsCoreHandledMasteryProc(spellId));
    }
    // Strikes of Opportunity (76838) is a warrior script's: its check-proc row decides the events the proc test skips;
    // so is Hand of Light's (76672), whose check-proc row answers true for the hits it procs on
    for (uint32 spellId : { 0u, 76658u, 76671u, 76672u, 77222u, 77223u, 12345u, 76838u })
    {
        CHECK(!IsCoreHandledMasteryProc(spellId));
    }
}

TEST(SpellTables_SoulstoneAnswersItsResurrectionAndNothingElse)
{
    CHECK_EQ(GetSoulstoneResurrectionSpell(20707), uint32(3026));
    // The higher ranks are not 4.3.4 spells: no player carries their aura.
    for (uint32 spellId : { 20762u, 20763u, 20764u, 20765u, 27239u, 47883u, 12345u })
    {
        CHECK_EQ(GetSoulstoneResurrectionSpell(spellId), uint32(0));
    }
}

TEST(SpellTables_TheEffectCastAuraAndPacketTablesAnswerTheirSwitchesLiveRows)
{
    SpellHurtHeal const* penance = FindPenanceSpells(47540);
    REQUIRE(penance != NULL);
    CHECK_EQ(penance->hurt, uint32(47758));
    CHECK_EQ(penance->heal, uint32(47757));
    SpellHurtHeal const* holyShock = FindHolyShockSpells(20473);
    REQUIRE(holyShock != NULL);
    CHECK_EQ(holyShock->hurt, uint32(25912));
    CHECK_EQ(holyShock->heal, uint32(25914));
    CHECK_EQ(GetStarfallStarSpell(50286), uint32(50288));
    CHECK_EQ(GetDisengageSpell(57635), uint32(57636));
    CHECK_EQ(GetDisengageSpell(61507), uint32(61508));
    CHECK_EQ(GetWyvernStingDotSpell(19386), uint32(24131));
    CHECK_EQ(GetSpellRequiredAreaId(41617), uint32(3905));
    CHECK_EQ(GetSpellRequiredAreaId(41619), uint32(3905));
    CHECK_EQ(GetSpellRequiredAreaId(41618), uint32(3842));
    CHECK_EQ(GetSpellRequiredAreaId(41620), uint32(3842));
    CHECK_EQ(GetSpellRequiredAreaId(45373), uint32(4075));

    // Ranks that are not 4.3.4 spells answer nothing, and neither does an id no switch held.
    CHECK(FindPenanceSpells(53005) == NULL);
    CHECK(FindHolyShockSpells(20929) == NULL);
    CHECK_EQ(GetStarfallStarSpell(53196), uint32(0));
    CHECK_EQ(GetWyvernStingDotSpell(24132), uint32(0));
    CHECK_EQ(GetSpellRequiredAreaId(12345), uint32(0));
    CHECK_EQ(GetDisengageSpell(12345), uint32(0));
}

namespace
{
    // Spells no client row holds, each with the effects of the client spell its name gives, so that the rule reads them
    // as it reads that spell.
    uint32 const kBacklashShape = 990811;           // 31117: school damage at 25, a silence aura (27) at 25
    uint32 const kApparitionShape = 990812;         // 87532, 69607: school damage at 25 alone
    uint32 const kBTargetShape = 990813;            // school damage whose second target is 25
    uint32 const kDarkIntentShape = 990814;         // 85767: an aura (193) at 25
    uint32 const kCharmShape = 990815;              // 21835: a charm aura (6) at 25
    uint32 const kChainDamageShape = 990816;        // school damage at 6 (chain damage)
    uint32 const kSelfDamageShape = 990817;         // school damage at 1 (the caster)

    struct ShapedSpell
    {
        ServerSpell spell;
        SpellEffectEntry second;
    };

    ShapedSpell s_shapes[7];

    /// `shape` made the spell `id` whose effect `index` is `effectId` (and `aura`) at `targetA` and `targetB`; each
    /// effect is registered once.
    void Shape(ShapedSpell& shape, uint32 id, SpellEffectIndex index, uint32 effectId, uint32 aura, uint32 targetA,
               uint32 targetB = 0)
    {
        SpellEffectEntry& effect = index == EFFECT_INDEX_0 ? shape.spell.effect : shape.second;
        effect = SpellEffectEntry();
        effect.SpellID = id;
        effect.EffectIndex = index;
        effect.Effect = effectId;
        effect.EffectAura = aura;
        effect.ImplicitTarget_0 = targetA;
        effect.ImplicitTarget_1 = targetB;
        shape.spell.Entry().ID = id;
        AddSpellEffectEntry(&effect);
    }
}

TEST(SpellTables_SchoolDamageAimedAtTargetType25IsHarmfulAndNoOtherSpellChanges)
{
    Shape(s_shapes[0], kBacklashShape, EFFECT_INDEX_0, SPELL_EFFECT_SCHOOL_DAMAGE, 0, TARGET_DUELVSPLAYER);
    Shape(s_shapes[0], kBacklashShape, EFFECT_INDEX_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_SILENCE, TARGET_DUELVSPLAYER);
    Shape(s_shapes[1], kApparitionShape, EFFECT_INDEX_0, SPELL_EFFECT_SCHOOL_DAMAGE, 0, TARGET_DUELVSPLAYER);
    Shape(s_shapes[2], kBTargetShape, EFFECT_INDEX_0, SPELL_EFFECT_SCHOOL_DAMAGE, 0, TARGET_SELF, TARGET_DUELVSPLAYER);
    Shape(s_shapes[3], kDarkIntentShape, EFFECT_INDEX_0, SPELL_EFFECT_APPLY_AURA, 193, TARGET_DUELVSPLAYER);
    Shape(s_shapes[4], kCharmShape, EFFECT_INDEX_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_CHARM, TARGET_DUELVSPLAYER);
    Shape(s_shapes[5], kChainDamageShape, EFFECT_INDEX_0, SPELL_EFFECT_SCHOOL_DAMAGE, 0, TARGET_CHAIN_DAMAGE);
    Shape(s_shapes[6], kSelfDamageShape, EFFECT_INDEX_0, SPELL_EFFECT_SCHOOL_DAMAGE, 0, TARGET_SELF);

    // The damage effect of the backlash (31117), of Shadowy Apparition's hit (87532) and of Shadow Bolt (69607) is
    // harmful, and so is a damage effect whose second target is 25; the backlash is harmful as a whole.
    CHECK(!IsPositiveEffect(&s_shapes[0].spell.Entry(), EFFECT_INDEX_0));
    CHECK(!IsPositiveEffect(&s_shapes[1].spell.Entry(), EFFECT_INDEX_0));
    CHECK(!IsPositiveEffect(&s_shapes[2].spell.Entry(), EFFECT_INDEX_0));
    CHECK(!IsPositiveSpell(&s_shapes[0].spell.Entry()));
    CHECK(!IsPositiveSpell(&s_shapes[1].spell.Entry()));
    CHECK(!IsPositiveSpell(&s_shapes[2].spell.Entry()));

    // Dark Intent (85767) and a charm (21835) put an aura on their target at type 25 and stay positive; so does damage
    // aimed at the caster, and damage at chain damage stays harmful.
    CHECK(IsPositiveSpell(&s_shapes[3].spell.Entry()));
    CHECK(IsPositiveSpell(&s_shapes[4].spell.Entry()));
    CHECK(IsPositiveSpell(&s_shapes[6].spell.Entry()));
    CHECK(!IsPositiveSpell(&s_shapes[5].spell.Entry()));
}
