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

/// Tests of the leaves of the warlock's searing pain (destruction/SearingPain.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/classes/warlock/destruction/SearingPain.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <string>

using namespace WarlockTests;

namespace
{
    // A holder of the talent `spellId` on `target`, its first effect a dummy aura of `points`, put there by itself.
    void HoldTalent(BareCreature& target, uint32 spellId, int32 points)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, &target, NULL, NULL);
        int32 basePoints = points;
        holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &basePoints, holder, &target), EFFECT_INDEX_0);
        target.HoldAura(spellId, *holder);
    }

    // Searing Pain's crit chance for `caster` at `victim`, from `chance`: the row of the game's table.
    float CritFor(BareCreature& caster, BareCreature& victim, float chance)
    {
        SpellRowStorage storage;
        CritChanceContext ctx(caster, victim, SpellRow(storage, SEARING_PAIN), SPELL_DIRECT_DAMAGE, chance);
        CHECK(SpellHandlerRegistry::Game().Dispatch<CritChanceHook>(SEARING_PAIN, ctx).IsContinue());
        return chance;
    }
}

TEST(WarlockFireTalents_SearingPainsCritBonusAddsTheRankAtTheThresholdAndSoulburnsHundred)
{
    // The rank's amount alone at or below the threshold, Soulburn's 100 alone, and the two added.
    CHECK_EQ(Warlock::SearingPainCritBonus(40, true, false), int32(40));
    CHECK_EQ(Warlock::SearingPainCritBonus(20, true, false), int32(20));
    CHECK_EQ(Warlock::SearingPainCritBonus(40, false, true), int32(100));
    CHECK_EQ(Warlock::SearingPainCritBonus(40, true, true), int32(140));
    CHECK_EQ(Warlock::SearingPainCritBonus(20, true, true), int32(120));
    CHECK_EQ(Warlock::SearingPainCritBonus(40, false, false), int32(0));

    // No talent: nothing from the threshold, Soulburn's 100 stays; a rank below 0 is none.
    CHECK_EQ(Warlock::SearingPainCritBonus(0, true, false), int32(0));
    CHECK_EQ(Warlock::SearingPainCritBonus(0, true, true), int32(100));
    CHECK_EQ(Warlock::SearingPainCritBonus(-5, true, false), int32(0));
    CHECK_EQ(Warlock::SearingPainCritBonus(-5, true, true), int32(100));

    // The threshold is the second effect of the first rank in the client's data (25); none without it.
    CHECK_EQ(Warlock::ImprovedSearingPainThreshold(), int32(0));
    StoreFireTalents();
    CHECK_EQ(Warlock::ImprovedSearingPainThreshold(), int32(25));
    ForgetStoredForFireTalents();
}

TEST(WarlockFireTalents_TheCritRowAddsTheRankAtOrBelow25PercentAndSoulburnsHundredBesideIt)
{
    StoreFireTalents();
    StoreHeldForFireTalents();
    {
        BareCreature plain;
        BareCreature first;
        BareCreature second;
        BareCreature both;
        BareCreature burned;
        BareCreature burnedWithTalent;
        BareCreature victim;
        HoldTalent(first, IMPROVED_SEARING_PAIN_1, 20);
        HoldTalent(second, IMPROVED_SEARING_PAIN_2, 40);
        HoldTalent(both, IMPROVED_SEARING_PAIN_1, 20);
        HoldTalent(both, IMPROVED_SEARING_PAIN_2, 40);
        HoldTargetFirst(burned, SOULBURN);
        HoldTalent(burnedWithTalent, IMPROVED_SEARING_PAIN_2, 40);
        HoldTargetFirst(burnedWithTalent, SOULBURN);

        // A victim at 25.0% is at the threshold, at 25.01% it is not: the rank's amount at the first alone, 20 for the
        // first rank and 40 for the second, the second when he holds both.
        victim.SetHealthOf(2500, 10000);
        CHECK(Near(CritFor(plain, victim, 0.0f), 0.0f));
        CHECK(Near(CritFor(first, victim, 0.0f), 20.0f));
        CHECK(Near(CritFor(second, victim, 0.0f), 40.0f));
        CHECK(Near(CritFor(both, victim, 0.0f), 40.0f));
        CHECK(Near(CritFor(second, victim, 12.5f), 52.5f));
        victim.SetHealthOf(2501, 10000);
        CHECK(Near(CritFor(second, victim, 0.0f), 0.0f));
        victim.SetHealthOf(1, 10000);
        CHECK(Near(CritFor(second, victim, 0.0f), 40.0f));
        victim.SetHealthOf(10000, 10000);
        CHECK(Near(CritFor(second, victim, 0.0f), 0.0f));

        // Soulburn: 100 whatever the victim's health, beside the talent's at or below the threshold, none for a warlock
        // without it.
        CHECK(Near(CritFor(burned, victim, 0.0f), 100.0f));
        CHECK(Near(CritFor(burnedWithTalent, victim, 0.0f), 100.0f));
        victim.SetHealthOf(2500, 10000);
        CHECK(Near(CritFor(burned, victim, 0.0f), 100.0f));
        CHECK(Near(CritFor(burnedWithTalent, victim, 0.0f), 140.0f));
        CHECK(Near(CritFor(burnedWithTalent, victim, -90.0f), 50.0f));
        CHECK(Near(CritFor(plain, victim, 0.0f), 0.0f));

        // A victim with no maximum health is at no percent.
        BareCreature empty;
        empty.SetHealthOf(0, 0);
        CHECK(Near(CritFor(second, empty, 0.0f), 0.0f));
        CHECK(Near(CritFor(burnedWithTalent, empty, 0.0f), 100.0f));
    }
    ForgetStoredForFireTalents();
}

TEST(WarlockFireTalents_SearingPainsHitRowIgnoresAHealAndAWarlockWithoutSoulburn)
{
    StoreHeldForFireTalents();
    {
        BareCreature warlock;
        BareCreature target;
        SpellRowStorage storage;
        SpellEntry const& spell = SpellRow(storage, SEARING_PAIN);

        // No Soulburn held: nothing is used up and nothing cast (a cast needs a world, which these creatures lack).
        AfterHitContext none(warlock, target, spell, 1200, false, 0, 0, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SEARING_PAIN, none).IsContinue());
        CHECK(warlock.Auras().GetSpellAuraHolderMap().empty());

        // A heal is no Searing Pain: Soulburn stays whatever the row is run for.
        HoldTargetFirst(warlock, SOULBURN);
        AfterHitContext heal(warlock, target, spell, 1200, false, 0, 0, true);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(SEARING_PAIN, heal).IsContinue());
        CHECK(warlock.Auras().HasAura(SOULBURN));
        warlock.Auras().RemoveAurasDueToSpell(SOULBURN);
    }
    ForgetStoredForFireTalents();
}

TEST(WarlockFireTalents_TheOverrideClassScriptLoopOfTheCritChanceIsGone)
{
    // No aura of the client's 4.3.4 data is an override-class-script aura with the misc value 7917 (the glyph's is a dummy
    // aura of it), so the loop that read it never matched: it is not in the crit chance any more.
    std::string const text = GameFile("entities/unit", "UnitCombatBonus.cpp");
    CHECK(!text.empty());
    CHECK(text.find("case 7917") == std::string::npos);
    CHECK(text.find("Glyph of Shadowburn") == std::string::npos);
}
