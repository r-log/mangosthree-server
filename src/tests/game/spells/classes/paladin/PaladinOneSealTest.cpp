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

/// Tests of what the four seal files share: the attacks a seal strikes with (Paladin::IsSealTriggerAttack, in
/// spells/classes/paladin/Paladin.cpp) and the game's table holding each seal's rows, Seal of Truth's legacy dummy-proc
/// row gone. The table of spell specifics and the holders' aura-state rows are StackingTablesTest's and
/// AuraRuleTablesTest's; each seal's own bodies are in its file's test (PaladinSealOfTruthTest,
/// PaladinSealOfJusticeTest, PaladinSealOfInsightTest, PaladinSealOfRighteousnessTest). Scenarios 2015 to 2020 record
/// the seals in play.

#include "support/TestHarness.h"
#include "spells/classes/paladin/Paladin.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"

using namespace PaladinTests;

TEST(PaladinOneSeal_ASwingStrikesTheSealAndEveryOtherEventNeedsTheListedSpell)
{
    // A white swing: no spell, and the flag of a successful melee hit.
    CHECK(Paladin::IsSealTriggerAttack(NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT));
    CHECK(Paladin::IsSealTriggerAttack(NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT | PROC_FLAG_SUCCESSFUL_OFFHAND_HIT));
    // No spell and any other flag is no swing: the melee spell flag, a hit taken, a ranged hit, a kill, no flag.
    CHECK(!Paladin::IsSealTriggerAttack(NULL, 0));
    CHECK(!Paladin::IsSealTriggerAttack(NULL, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));
    CHECK(!Paladin::IsSealTriggerAttack(NULL, PROC_FLAG_TAKEN_MELEE_HIT));
    CHECK(!Paladin::IsSealTriggerAttack(NULL, PROC_FLAG_SUCCESSFUL_RANGED_HIT));
    CHECK(!Paladin::IsSealTriggerAttack(NULL, PROC_FLAG_KILL));
}

TEST(PaladinOneSeal_TheSingleTargetAttacksAndTheJudgementsStrikeTheSealAndNoAreaAttackDoes)
{
    SpellRowStorage storage;

    // Crusader Strike, Templar's Verdict, Hammer of Wrath, Exorcism, Judgement of Truth, Judgement, Judgement of
    // Righteousness, Hammer of the Righteous and Shield of the Righteous: whatever the flag of the hit (a melee
    // spell, a harmful spell, the melee flag a swing carries) and the spell it is.
    for (uint32 spellId : { 35395u, 85256u, 24275u, 879u, 31804u, 54158u, 20187u, 53595u, 53600u })
    {
        SpellEntry const& row = SpellRow(storage, spellId);
        CHECK(Paladin::IsSealTriggerAttack(&row, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));
        CHECK(Paladin::IsSealTriggerAttack(&row, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT));
        CHECK(Paladin::IsSealTriggerAttack(&row, PROC_FLAG_SUCCESSFUL_MELEE_HIT));
    }

    // Holy Wrath and Consecration's tick are area attacks; the rest are spells that hit but are no attack of the
    // list: Judgement itself (20271), the seals' own strikes, Censure, the proc of Insight, the wave of Shield of the
    // Righteous (88263), Avenger's Shield (31935), Hammer of Justice (853), a mage's Fireball, and an id of none.
    for (uint32 spellId : { HOLY_WRATH, CONSECRATION_TICK, JUDGEMENT, SEAL_OF_JUSTICE_STRIKE,
                            SEAL_OF_RIGHTEOUSNESS_STRIKE, SEAL_OF_TRUTH_HIT, CENSURE, SEAL_OF_INSIGHT_PROC, 88263u,
                            31935u, 853u, 133u, 0u })
    {
        SpellEntry const& row = SpellRow(storage, spellId);
        CHECK(!Paladin::IsSealTriggerAttack(&row, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));
        CHECK(!Paladin::IsSealTriggerAttack(&row, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT));
        CHECK(!Paladin::IsSealTriggerAttack(&row, PROC_FLAG_SUCCESSFUL_MELEE_HIT));
    }
}

TEST(PaladinOneSeal_TheGamesTableHoldsEachSealsRowsAndSealOfTruthsLegacyRowIsGone)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // The on-proc rows of Truth, Justice and Righteousness; the effect-value rows of Justice's strike and Insight's
    // proc; the check-proc row of Insight's own aura.
    CHECK(game.Find<OnProcHook>(SEAL_OF_TRUTH) != NULL);
    CHECK(game.Find<OnProcHook>(SEAL_OF_JUSTICE) != NULL);
    CHECK(game.Find<OnProcHook>(SEAL_OF_RIGHTEOUSNESS) != NULL);
    CHECK(game.Find<EffectValueHook>(SEAL_OF_JUSTICE_STRIKE) != NULL);
    CHECK(game.Find<EffectValueHook>(SEAL_OF_INSIGHT_PROC) != NULL);
    CHECK(game.Find<CheckProcHook>(SEAL_OF_INSIGHT) != NULL);

    // Insight's own aura holds no on-proc row (its proc is the engine's: a proc trigger aura and a 20 per minute row),
    // and nor do the strikes and Censure, nor the seals the effect-value hook.
    CHECK(game.Find<OnProcHook>(SEAL_OF_INSIGHT) == NULL);
    for (uint32 spellId : { SEAL_OF_JUSTICE_STRIKE, SEAL_OF_RIGHTEOUSNESS_STRIKE, SEAL_OF_TRUTH_HIT, CENSURE,
                            SEAL_OF_INSIGHT_PROC })
    {
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
    }
    for (uint32 spellId : { SEAL_OF_TRUTH, SEAL_OF_JUSTICE, SEAL_OF_INSIGHT, SEAL_OF_RIGHTEOUSNESS, SEAL_OF_TRUTH_HIT,
                            SEAL_OF_RIGHTEOUSNESS_STRIKE, CENSURE })
    {
        CHECK(game.Find<EffectValueHook>(spellId) == NULL);
    }

    // Seal of Truth's dummy-proc row of the paladin's legacy site is gone: its hook row decides the proc.
    CHECK(game.Find<DummyAuraProcPaladinSite>(SEAL_OF_TRUTH) == NULL);
}
