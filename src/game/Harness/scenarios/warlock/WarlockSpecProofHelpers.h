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

#ifndef MANGOS_HARNESS_SCENARIOS_WARLOCK_WARLOCKSPECPROOFHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_WARLOCK_WARLOCKSPECPROOFHELPERS_H

#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "Opcodes.h"
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file WarlockSpecProofHelpers.h
 * @brief What the Affliction and Demonology proof scenarios (orders 1420 to 1469) share: a level 85 warlock with no
 * talents staged by WarlockProofScenario, the stage's prints, a read that says every step ran, a haste rating put on
 * him as an item's is, and a read of the effect amount a holder carries.
 */

namespace Harness
{
    namespace WarlockScenarios
    {
        /**
         * The staging of the spec proof scenarios: WarlockProofScenario's level 85 human warlock (3000 spell power,
         * Precision put on him by call so that no hit can miss, his spell crit taken to none by Increased Critical
         * Spell) with no talent staged, so that a scenario puts the talent or glyph it proves on him by call, with him
         * as the aura's caster (lesson 22), and no spec passive stands beside it.
         */
        class WarlockSpecProofScenario : public WarlockProofScenario
        {
        public:
            WarlockSpecProofScenario(char const* name, int order, char const* ownCategory)
                : WarlockProofScenario(name, order, ownCategory) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            /// Precision's and the crit aura's prints, which every spec proof scenario holds on him, then `more`.
            static std::vector<SpellPrint> StagePrints(std::vector<SpellPrint> const& more)
            {
                return PrintsAnd(PrintsOf({ kPrecision, kCritAura }), more);
            }

            /// Whether every step of `st` ran and was read, and there are `steps` of them.
            static bool AllStepsRan(St const& st, size_t steps)
            {
                if (st.steps.size() != steps)
                {
                    return false;
                }
                bool ran = true;
                for (uint32 k = 0; k < steps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                return ran;
            }

            /// `rating` of haste put on him as an item's rating is (melee, ranged and spell); his cast haste afterwards in
            /// hundredths of a percent (the cast-haste field is the speed factor, below 1 for haste), -1 for a field that
            /// is not above 0.
            static int64 ApplyHasteRating(Player* p, int32 rating)
            {
                p->ApplyRatingMod(CR_HASTE_MELEE, rating, true);
                p->ApplyRatingMod(CR_HASTE_RANGED, rating, true);
                p->ApplyRatingMod(CR_HASTE_SPELL, rating, true);
                float const castHaste = p->GetFloatValue(UNIT_MOD_CAST_HASTE);
                return castHaste > 0.0f ? int64((1.0 / double(castHaste) - 1.0) * 10000.0 + 0.5) : -1;
            }

            /// The amount of effect `index` of `unit`'s holder of `spell` (that `caster` put on it); -9999 for none.
            static int64 AmountOf(Unit const* unit, uint32 spell, ObjectGuid const& caster, SpellEffectIndex index)
            {
                SpellAuraHolder* holder = unit ? const_cast<Unit*>(unit)->Auras().GetSpellAuraHolder(spell, caster) : NULL;
                Aura* aura = holder ? holder->GetAuraByEffectIndex(index) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : -9999;
            }

            /// A cooldown read in whole seconds on the server's clock: the range `low`..`high` when it lies inside, so that
            /// two good runs print the same line, else the second it read.
            static std::string SecondsWithin(int64 seconds, int64 low, int64 high)
            {
                return seconds >= low && seconds <= high ? std::to_string(low) + ".." + std::to_string(high) : std::to_string(seconds);
            }

            /// `values` joined by `+`; `none` for no value.
            static std::string JoinedWith(std::vector<int64> const& values)
            {
                std::string out;
                for (size_t i = 0; i < values.size(); ++i)
                {
                    out += (i ? "+" : "") + std::to_string(values[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// The amounts of the heals of `spell` about him in step k's windows, in order.
            std::vector<uint32> HealsOnHim(uint32 k, uint32 spell) const
            {
                std::vector<uint32> amounts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == spell && log.target == m_rec.Roles().self)
                    {
                        amounts.push_back(log.heal);
                    }
                }
                return amounts;
            }

            /// What his spell modifiers of `op` make of `base` for `spell` (SpellModMgr::ApplySpellMod, the call the engine's own
            /// steps make), rounded to a whole number.
            static int64 ModifiedBy(Player* p, uint32 spell, SpellModOp op, float base)
            {
                float value = base;
                if (SpellModMgr* mods = p->GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(std::lround(value));
            }

            /// The effective proc chance of `spell` as the engine rolls it: the proc row's custom chance, else the spell's.
            static int64 ProcChanceOf(uint32 spell)
            {
                SpellProcEventEntry const* event = sSpellMgr.GetSpellProcEvent(spell);
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return (event && event->customChance) ? int64(event->customChance) : int64(info ? info->GetProcChance() : 0);
            }
        };
    }
}

#endif
