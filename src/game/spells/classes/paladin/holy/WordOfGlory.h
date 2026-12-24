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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_WORDOFGLORY_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_WORDOFGLORY_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file WordOfGlory.h
 * @brief Word of Glory (85673, Holy): the leaves of WordOfGlory.cpp.
 *
 * Word of Glory spends all the paladin's Holy Power to heal a friend (effect 0, a direct heal) and, with Glyph of the
 * Long Word (93466), to heal him over 6 s as well (effect 1, a periodic heal every 2 s). The client's text reads "heal
 * a friendly target for ((m1+M1)/2)+0.198*AP, plus (m1+M1)/2 over 6 sec per charge of Holy Power": the heal is one
 * charge's value for each Holy Power the cast spent (the power its cost took, 3 under Divine Purpose), and each charge
 * adds 0.198 of the caster's attack power. The glyph's own text, "heals for 50% less up front, but an additional 50%
 * healing over 6 sec", is its two effects: the -50% on effect 0 is a spell modifier of the engine's, and the heal over
 * time stands only while the glyph does (a pre-hit row takes effect 1 off a cast made without it).
 *
 * The direct heal is the whole amount of one charge times the charges: its value with the attack power share, and the
 * spell power share the engine adds (the effect's coefficient of the healing power), each taken once for a charge. The
 * effect-value row of effect 0 therefore leaves one charge's value and writes the charges into the cast's word
 * (EffectValueContext::SetCastWord); the done row of the heal multiplies the done total by them
 * (WordOfGloryDone), and the engine's done step takes (value + spell power share) times that product, so the done
 * percents count once and the spell modifiers (the glyph's -50%) follow.
 *
 * The heal over time is an aura effect, whose aura is built from the effect's base points: the effect-value row's value
 * never reaches it. The apply step makes one tick (its scaled value, the spell power share of the effect and the done
 * percents), and the after-hit row of the hit, which comes after the holder is added and the heal dealt, multiplies
 * that amount by the charges in the cast's word (AfterHitContext::CastWord) with AuraHandle::SetAmount, which writes
 * the number without applying the aura again. A tick is then, for each charge, the tick, its share and the percents
 * once. A cast made without the glyph leaves no holder (the pre-hit row), and the row finds none to change.
 *
 * The attack power part of the heal over time, which the text does not name, is not built.
 *
 * Word of Glory is a spender of Divine Purpose (90174): the engine reads the aura when the cost is taken (the cast goes
 * free and counts 3), and a launch row takes it off the caster as the cast goes off (Paladin::SpendDivinePurpose).
 *
 * Selfless Healer (the Retribution talent, ranks 85803 and 85804) reads, in the 4.3.4 client data, "when you heal
 * others with your Word of Glory, it increases the effectiveness of the heal by 25% [50%] and increases your damage
 * done by 2% [4%] per charge of Holy Power for 10 s". Its first effect holds the percent of the heal and its second
 * the percent of the damage for each charge. The heal's done row multiplies the done total by SelflessHealerFactor
 * when the friend healed is not the paladin: the engine applies the spell modifiers of 85673 (the glyphs' percents,
 * summed) after the done total, so the factor is (1 + modifiers + talent) over (1 + modifiers), which leaves the heal
 * at 1 + modifiers + talent, the talent adding to the glyphs and not multiplying them. The after-cast row casts the
 * damage buff (90811) at the paladin for that percent of each charge the cast spent, when the explicit target is a
 * unit other than himself; the buff's aura is built from the cast's base points. The talent's second effect names
 * Selfless as its trigger spell in the client data, which the engine's dummy proc would cast with base points of 0 at
 * every positive spell and which the cast's own would then join as a stack, so a check-proc row on both ranks refuses
 * the talent's every proc: the buff is the after-cast row's alone.
 *
 * Two Protection talents work through the same rows: Guarded by the Light (protection/GuardedByTheLight.h) adds its
 * percent to the done row of a heal on the paladin himself, and its after-hit call turns the wasted part of the direct
 * heal into a shield; Eternal Glory (protection/EternalGlory.h) is called by the launch row, which may keep Divine
 * Purpose, and by the after-cast row, which may refund the Holy Power the cast spent.
 */

namespace Paladin
{
    /// The share of the caster's attack power each charge of Word of Glory heals for: the text of 85673, "0.198*AP".
    inline constexpr float WORD_OF_GLORY_ATTACK_POWER_SHARE = 0.198f;

    /// Registers Word of Glory's effect-value row, pre-hit row, done row, after-hit row, launch row and after-cast row
    /// (85673) and the check-proc row of Selfless Healer's two ranks (85803, 85804) on `registry`; answers 8, the rows
    /// registered.
    uint32 RegisterWordOfGlory(SpellHandlerRegistry& registry);

    /// The charges a cast of Word of Glory heals for: the Holy Power it spent, and at least one (a cast that took no
    /// power, a triggered one, heals one charge's worth).
    uint32 WordOfGloryCharges(uint32 usedHolyPower);

    /// The value of one charge of the direct heal: `value` (the effect's value) and `WORD_OF_GLORY_ATTACK_POWER_SHARE`
    /// of `attackPower`, truncated to a whole number. The engine adds the spell power share to it and the done row
    /// multiplies both by the charges.
    int32 WordOfGloryHeal(int32 value, float attackPower);

    /// The done total of a cast whose word holds `castWord` charges: `done` times the charges (a word of 0 or less,
    /// which no row wrote, is one charge).
    float WordOfGloryDone(float done, int32 castWord);

    /// The charges a cast whose word holds `castWord` heals for: the word, and one for a word of 0 or less (no row
    /// wrote it).
    uint32 WordOfGloryChargesOf(int32 castWord);

    /// The amount of the heal over time of a cast whose word holds `castWord` charges: `amount`, the one tick the apply
    /// step made with its spell power share and the done percents, times the charges.
    int32 WordOfGloryOverTime(int32 amount, int32 castWord);

    /// What Selfless Healer's done row multiplies the heal's done total by: the talent's `percent` (25 or 50, the
    /// first effect of its rank) added to the spell modifiers' sum `summedModifier` (the glyphs' percents as a
    /// fraction: 0.1 for Glyph of Word of Glory, -0.4 with Glyph of the Long Word besides), over that sum alone:
    /// (1 + summed + talent) / (1 + summed). The engine takes the sum after the done total, so the heal ends at
    /// 1 + summed + talent of its base. 1 when the sum leaves nothing of the heal (1 + summed of 0 or less: the
    /// engine's product is 0 then).
    float SelflessHealerFactor(int32 percent, float summedModifier);
}

#endif
