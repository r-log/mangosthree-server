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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_JUDGEMENT_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_JUDGEMENT_H

#include "spells/classes/paladin/Paladin.h"

struct AfterCastContext;

/**
 * @file Judgement.h
 * @brief Judgement (20271) casts the judgement of the seal the paladin holds, and Judgement of Truth (31804) deals more
 * for each application of Censure: the leaves of Judgement.cpp.
 *
 * Judgement.cpp registers a dummy-effect row and a cast-end row on 20271 and a done-damage row on 31804. Judgement's
 * one effect is a dummy at the enemy: the row casts the judgement of the first seal the caster holds (Truth,
 * Righteousness, Justice or Insight) at him and keeps the seal. A seal whose third effect is a dummy aura holding a
 * spell id names its judgement there (Seal of Truth's 31804, Seal of Righteousness' 20187); a seal with none (Justice,
 * Insight) judges with 54158, the 4.3.4 data's Judgement for a seal that names none. Judgement of Truth's text reads
 * "increased by 20% for each application of Censure on the target": the done row multiplies the hit by 100 percent
 * plus 20 for each stack of the caster's Censure (31803) on the victim, counted before the hit, so before the seal's
 * own proc adds the next stack.
 *
 * Judgement's cast-end row is the one row a spell id may hold at that hook (a key is one file's), so it calls the
 * bodies of every talent that hangs on a Judgement. First the talents that pay for a Judgement used, landed or not
 * (Judgements of the Wise), then, for a Judgement that landed, Judgements of the Bold, Communion and Long Arm of the
 * Law (each in its own file), in that order. A later talent adds its body to one of the two lists and to nothing
 * else. After the bodies the row rolls Divine Purpose (Paladin::RollDivinePurpose in Paladin.cpp), once for the
 * cast.
 */

namespace Paladin
{
    /// Registers Judgement's dummy-effect row (20271), its cast-end row (20271) and Judgement of Truth's done-damage
    /// row (31804) on `registry`; answers 3, the rows registered.
    uint32 RegisterJudgement(SpellHandlerRegistry& registry);

    /// A talent body the cast-end row of Judgement calls: one of Paladin::JudgementsOfTheWiseAfter,
    /// JudgementsOfTheBoldAfter, CommunionAfter and LongArmOfTheLawAfter.
    typedef void (*JudgementAfterCastBody)(AfterCastContext& ctx);

    /// The bodies the cast-end row of Judgement calls for a Judgement that landed on an enemy, in the order it calls
    /// them.
    std::vector<JudgementAfterCastBody> const& JudgementAfterCastBodies();

    /// The talents that pay for a Judgement used, landed or not, in their order; they run before the landed test.
    std::vector<JudgementAfterCastBody> const& JudgementUsedBodies();

    /// The judgement a seal casts, from the seal's third effect: `effect` (its SPELL_EFFECT_*), `aura` (its aura name)
    /// and `points` (its base points), all 0 for a seal with no third effect. A dummy aura holding a positive number
    /// names the judgement spell by it; anything else gives 54158.
    uint32 JudgementOfSeal(uint32 effect, uint32 aura, int32 points);

    /// The done multiplier Judgement of Truth's hit takes when the caster's Censure holds `stacks` on the victim: 100
    /// percent plus 20 for each stack, over 100.
    float JudgementOfTruthBonus(uint32 stacks);
}

#endif
