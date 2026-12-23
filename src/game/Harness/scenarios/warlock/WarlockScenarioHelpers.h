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

#ifndef MANGOS_HARNESS_SCENARIOS_WARLOCK_WARLOCKSCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_WARLOCK_WARLOCKSCENARIOHELPERS_H

#include "Harness/StagedWarlockScenario.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file WarlockScenarioHelpers.h
 * @brief What the warlock scenario files that were one group file share: the base class each group file gave its
 * scenarios, kept once here (in namespace WarlockScenarios) now that the group's scenarios sit in more than one file.
 */

namespace Harness
{
    namespace WarlockScenarios
    {
        /**
         * What the three scenarios share: a level 85 human warlock with no talents, Precision (13843, put on him by call,
         * so that no hit can miss) and the reads of what a step's act kept (Kept, Holds, EffectsOf). The steps are waits
         * whose acts are in ReadOwn, so that a step may last as long as its casts and ticks need.
         */
        class WarlockControlScenario : public StagedWarlockScenario
        {
        public:
            WarlockControlScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kFirstAtMs = 300;           ///< the time of the first step: StagedCasterScenario::Prepare's

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// Which of the effects 0, 1 and 2 `unit`'s holder of `spell` holds an aura at, as a mask of bits 0 to 2; 0 for
            /// no holder.
            static int64 EffectsOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                int64 mask = 0;
                for (uint32 i = 0; holder && i < MAX_EFFECT_INDEX; ++i)
                {
                    mask |= (holder->GetAuraByEffectIndex(SpellEffectIndex(i)) ? int64(1) : int64(0)) << i;
                }
                return mask;
            }

            /// The effects of a mask of EffectsOf joined by `+`; `none` for none, `?` for a step not read.
            static std::string Effects(int64 mask)
            {
                if (mask < 0)
                {
                    return "?";
                }
                std::string out;
                for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    if (mask & (int64(1) << i))
                    {
                        out += (out.empty() ? "" : "+") + U(i);
                    }
                }
                return out.empty() ? std::string("none") : out;
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }
        };

        /**
         * What the three scenarios share: a level 85 human warlock with no talents, and the reads of what a step's act
         * kept (Kept, Holds), of a demon's pet bar from the SMSG_PET_SPELLS the summon sent, and of the combat logs a
         * step's windows hold. The steps are waits whose acts are in ReadOwn, so that a step may last as long as its
         * casts need. No pet number and no guid is printed.
         */
        class WarlockDemonAbilitiesScenario : public StagedWarlockScenario
        {
        public:
            WarlockDemonAbilitiesScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on a unit by call so that no hit can miss

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// How many times `spell` is among the spells of step k's SPELL_GO packets that were not the step's own.
            static uint32 WentIn(St const& st, uint32 k, uint32 spell)
            {
                if (k >= st.seen.size())
                {
                    return 0;
                }
                std::vector<uint32> const& fired = st.seen[k].triggered;
                return uint32(std::count(fired.begin(), fired.end(), spell));
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// A little-endian uint64 at `at` of `bytes`; 0 when they end first.
            static uint64 ReadU64(std::vector<uint8> const& bytes, size_t at)
            {
                uint64 value = 0;
                if (bytes.size() < at + 8)
                {
                    return 0;
                }
                for (size_t i = 0; i < 8; ++i)
                {
                    value |= uint64(bytes[at + i]) << (8 * i);
                }
                return value;
            }

            /// Where the spell count stands in an SMSG_PET_SPELLS payload: the pet's guid (8), its creature family (2), a
            /// word (4), its react state, command state and two more bytes (4) and the ten action-bar words (40) come
            /// first (Player::PetSpellInitialize's packet, Trace::DecodePetSpells); each spell then rides as a word of
            /// its id in the low 24 bits and its state byte above them.
            static constexpr size_t kSpellCountAt = 8 + 2 + 4 + 4 + 4 * 10;
            static constexpr int64 kNotListed = -1;
            static constexpr uint32 kAutocastOn = 0xC1;         ///< ACT_ENABLED: castable, autocast on
            static constexpr uint32 kAutocastOff = 0x81;        ///< ACT_DISABLED: castable, autocast off

            /// The spells of the last SMSG_PET_SPELLS about the unit of raw guid `unit` in step k's windows, each with the
            /// state byte that rides with it; empty when none came.
            std::map<uint32, uint32> PetBar(uint32 k, uint64 unit) const
            {
                std::map<uint32, uint32> bar;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    if (packets[i].opcode != SMSG_PET_SPELLS ||
                        std::find(windows.begin(), windows.end(), packets[i].window) == windows.end())
                    {
                        continue;
                    }
                    std::vector<uint8> const& payload = packets[i].payload;
                    if (!unit || payload.size() <= kSpellCountAt || ReadU64(payload, 0) != unit)
                    {
                        continue;
                    }
                    size_t const count = payload[kSpellCountAt];
                    if (payload.size() < kSpellCountAt + 1 + 4 * count)
                    {
                        continue;
                    }
                    std::map<uint32, uint32> now;
                    for (size_t s = 0; s < count; ++s)
                    {
                        size_t const at = kSpellCountAt + 1 + 4 * s;
                        uint32 const word = uint32(payload[at]) | (uint32(payload[at + 1]) << 8) | (uint32(payload[at + 2]) << 16) |
                                            (uint32(payload[at + 3]) << 24);
                        now[word & 0xFFFFFFu] = word >> 24;
                    }
                    bar = now;
                }
                return bar;
            }

            /// The state byte of `spell` in `bar`, kNotListed when the bar does not list it.
            static int64 StateOf(std::map<uint32, uint32> const& bar, uint32 spell)
            {
                std::map<uint32, uint32>::const_iterator i = bar.find(spell);
                return i == bar.end() ? kNotListed : int64(i->second);
            }

            /// A state byte as the record shows it: `on` for autocast on, `off` for off, `-` for a spell the bar does
            /// not list, `0x..` for any other byte.
            static std::string StateText(int64 state)
            {
                if (state == kNotListed)
                {
                    return "-";
                }
                if (state == int64(kAutocastOn))
                {
                    return "on";
                }
                if (state == int64(kAutocastOff))
                {
                    return "off";
                }
                char buf[16];
                snprintf(buf, sizeof(buf), "0x%02x", unsigned(state));
                return buf;
            }

            /// The damage logs of `spell` in step k's windows, in order, each as the damage log carries it.
            struct DamageLine
            {
                uint64 target;
                uint32 damage;
                uint32 absorb;
                uint32 resist;
                bool crit;

                /// What the hit came to before the target's absorb and resist took their parts.
                uint32 Whole() const { return damage + absorb + resist; }
            };

            std::vector<DamageLine> DamageLogs(uint32 k, uint32 spell) const
            {
                std::vector<DamageLine> lines;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell)
                    {
                        lines.push_back({ log.target, log.damage, log.absorb, log.resist, (log.hitInfo & 0x2) != 0 });
                    }
                }
                return lines;
            }

            /// The amounts of the heals of `spell` about the unit of raw guid `unit` in step k's windows, in order.
            std::vector<uint32> HealsOf(uint32 k, uint32 spell, uint64 unit) const
            {
                std::vector<uint32> amounts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell &&
                        log.target == unit)
                    {
                        amounts.push_back(log.heal);
                    }
                }
                return amounts;
            }

            /// The raw guid of `unit`, 0 for none; read for a comparison, never printed.
            static uint64 RawOf(Unit const* unit)
            {
                return unit ? unit->GetObjectGuid().GetRawValue() : 0;
            }
        };

        /**
         * What the four scenarios share: a level 85 human warlock whose first talent is Demonic Embrace (18697), which
         * names the Demonology tree as his primary one (so the tree teaches Master Demonologist, Demonic Knowledge and
         * Summon Felguard, as in 1340), with Precision (13843, put on him by call, so that no hit can miss) and the reads
         * of what a step's act kept. The talents beyond the first tier the staging reaches are put on him by call as the
         * passive auras of their rank spells. Each scenario's steps are waits whose acts are in ReadOwn.
         */
        class WarlockKeeperScenario : public StagedWarlockScenario
        {
        public:
            WarlockKeeperScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDemonicEmbraceTalent = 10994; ///< Talent.dbc id of Demonic Embrace (spell 18697 at rank index 0), the first talent of the Demonology tree
            static constexpr uint32 kPrecision = 13843;            ///< +6% hit, put on a unit by call so that no hit can miss

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDemonicEmbraceTalent, 0 } };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.Auras().HasAura(kPrecision) ? "held" : "not held"));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// The amount of `unit`'s aura of `spell` at effect `eff`; 0 when it holds none.
            static int64 AmountOf(Unit* unit, uint32 spell, SpellEffectIndex eff)
            {
                Aura const* aura = unit ? unit->Auras().GetAura(spell, eff) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }

            /// `amount` in thousandths of `whole`, to the nearest; -1 for no whole.
            static int64 Permille(int64 amount, int64 whole)
            {
                return whole > 0 ? (amount * 1000 + whole / 2) / whole : -1;
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// One line of a damage log: its amount (after the absorb and the resist) and whether it was a critical hit.
            struct DamageLine
            {
                uint32 damage;
                bool crit;
            };

            /// The damage logs of `spell`, by whoever dealt it, in step k's windows, in order.
            std::vector<DamageLine> DamageLogs(uint32 k, uint32 spell) const
            {
                std::vector<DamageLine> lines;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell)
                    {
                        lines.push_back({ log.damage, (log.hitInfo & 0x2) != 0 });
                    }
                }
                return lines;
            }

            /// The fingerprints of the ids `ids`, in the table's own order.
            static std::vector<SpellPrint> Pick(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> picked;
                for (SpellPrint const& print : AllPrints())
                {
                    if (std::find(ids.begin(), ids.end(), print.spell) != ids.end())
                    {
                        picked.push_back(print);
                    }
                }
                return picked;
            }

            /// The fingerprints of the staging set: Demonic Embrace, Master Demonologist, the Demonology passive and Summon
            /// Felguard, which his tree teaches, and Precision.
            static std::vector<SpellPrint> StagingPrints()
            {
                return Pick({ 18697, 77219, 84740, 30146, kPrecision });
            }

        private:
            /// The fingerprints this file's scenarios print, each as prints.py writes it from the client data (the demons'
            /// are the fixture's).
            static std::vector<SpellPrint> const& AllPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                // 18697: 26 fields, fnv 0281c27e
                { 18697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77219: 72 fields, fnv 92134683
                { 77219, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBonusCoefficient", 1075000115 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBonusCoefficient", 1075000115 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 230 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 84740: 26 fields, fnv d34ef956
                { 84740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 36 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30146: 26 fields, fnv 3fecf82e
                { 30146, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17252 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 755: 72 fields, fnv f2adae12
                { 755, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1074580685 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 88 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 18704: 49 fields, fnv 9feebd51
                { 18704, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 16777216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 60956: 26 fields, fnv 035713aa
                { 60956, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 19028: 26 fields, fnv 5556dbef
                { 19028, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 25228: 26 fields, fnv a08b79c8
                { 25228, { { "eff0.present", 1 }, { "eff0.Effect", 143 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 81 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63312: 26 fields, fnv 656a9b9c
                { 63312, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77801: 26 fields, fnv 4811224d
                { 77801, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79464: 49 fields, fnv e032c84f
                { 79464, { { "eff0.present", 1 }, { "eff0.Effect", 130 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 47236: 49 fields, fnv 26b1598b
                { 47236, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 36 }, { "eff2.EffectSpellClassMask.Flags", 38168249078646247 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 53646: 49 fields, fnv fbce7724
                { 53646, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                return prints;
            }
        };

        /**
         * What the three scenarios share: a level 85 human warlock whose primary tree is Destruction (Bane, 17788 rank 1,
         * the first talent staged, which teaches Fiery Apocalypse 77220 and Cataclysm 84739: +10 percent and +25 percent to
         * all fire damage, both printed, as 1313 prints Shadow Mastery), 3000 spell power, Precision (13843, put on him by
         * call, so that no hit can miss) and his spell crit taken to none by Increased Critical Spell (23434, at -100, by
         * call), the Camel six yards ahead, the fixture's reads, and steps that are waits whose acts are in ReadOwn. The
         * talent of a scenario is deeper in the tree than the first tier (Player::LearnTalent asks for five points a tier
         * first), so it is taught to him as a spell and its passive aura put on him by call when learning left him without
         * it, as the fire-talent scenarios do.
         *
         * The numbers a leaf of the head reckons are typed here as local constants quoting their source: the daze's 5,000 ms
         * (18118) and the stun's 2,000 ms (85387), Shadow and Flame's 30,000 ms (17800), Improved Soul Fire's 8 percent
         * (18120's first effect) and the buff's 20,000 ms (85383), Soul Leech's 4 percent (30295's first effect) and
         * Replenishment's 15,000 ms (57669).
         */
        class WarlockDestructionProcsScenario : public StagedWarlockScenario
        {
        public:
            WarlockDestructionProcsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBane = 10938;              ///< the Talent.dbc id of Bane (17788 at its first rank): Destruction's first talent
            static constexpr uint32 kFieryApocalypse = 77220;   ///< Destruction's mastery: +1.35 percent a point to fire damage, 10 at 8 points
            static constexpr uint32 kCataclysm = 84739;         ///< the Destruction passive of 25 percent to fire damage
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kConflagrate = 17962;
            static constexpr uint32 kIncinerate = 29722;
            static constexpr uint32 kSearingPain = 5676;
            static constexpr uint32 kSoulFire = 6353;
            static constexpr uint32 kRainOfFire = 5740;         ///< the channel: 8 s, a tick of 42223 every 2 s
            static constexpr uint32 kRainOfFireHit = 42223;     ///< the tick, cast by the channel's aura at each unit in its area
            static constexpr uint32 kShadowAndFlame = 17801;    ///< rank 3: its proc chance is 100, its first effect triggers 17800
            static constexpr uint32 kShadowAndFlameDebuff = 17800;  ///< +5 percent spell crit against the unit, 30,000 ms
            static constexpr uint32 kAftermath = 85114;         ///< rank 2: the daze at 100 percent, the stun at its second effect's 12
            static constexpr uint32 kDaze = 18118;              ///< Aftermath's daze: a 70 percent snare, 5,000 ms
            static constexpr uint32 kStun = 85387;              ///< Aftermath's stun: 2,000 ms
            static constexpr uint32 kImprovedSoulFire = 18120;  ///< rank 2: 8 percent at a proc chance of 100
            static constexpr uint32 kSoulFireBuff = 85383;      ///< +8 percent Fire and Shadow damage, 20,000 ms
            static constexpr uint32 kSoulLeech = 30295;         ///< rank 2: 4 percent at a proc chance of 100
            static constexpr uint32 kSoulLeechHeal = 30294;     ///< the heal of the maximum health and the energize of the maximum mana
            static constexpr uint32 kReplenishment = 57669;     ///< the mana regeneration of 15,000 ms the raid's lowest-mana members get
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kTargetYards = 6.0f;
            static constexpr int64 kDebuffMs = 30000;           ///< 17800's duration
            static constexpr int64 kDazeMs = 5000;              ///< 18118's duration
            static constexpr int64 kBuffMs = 20000;             ///< 85383's duration
            static constexpr int64 kBuffPercent = 8;            ///< 18120's first effect: the buff's points
            static constexpr int64 kLeechPercent = 4;           ///< 30295's first effect: the percent of the maximum health and of the maximum mana
            static constexpr int64 kReplenishmentMs = 15000;    ///< 57669's duration
            static constexpr int64 kSlackMs = 700;              ///< the time between two acts is exact to a map update; a refresh would show the whole duration

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kBane, 0 } };
            }
            int32 SpellPower() const override { return kSpellPower; }
            float TargetDistance() const override { return kTargetYards; }

            /// The talents whose passive auras he is given when the spells he is taught leave him without them.
            virtual std::vector<uint32> PassiveTalents() const { return std::vector<uint32>(); }

            /// Precision and the crit aura put on him, his Destruction passives and the talents' auras noted.
            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) +
                           " at -100: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                for (uint32 passive : { kFieryApocalypse, kCataclysm })
                {
                    Aura const* aura = p.Auras().GetAura(passive, EFFECT_INDEX_0);
                    m_rec.Note("his " + U(passive) + ": " + HolderOf(&p, passive) + ", amount " +
                               std::to_string(aura ? int64(aura->GetModifier()->m_amount) : int64(-1)));
                }
                for (uint32 talent : PassiveTalents())
                {
                    bool const taught = p.Auras().HasAura(talent);
                    if (!taught)
                    {
                        PutAura(&p, talent);
                    }
                    m_rec.Note("his " + U(talent) + (taught ? " came with the spells he is taught" : " put on him by call") + ": " + HolderOf(&p, talent));
                }
                m_rec.Note("his fire spell power " + std::to_string(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// What the holder of `spell` that `caster` put on `unit` holds, kept in `reads` under `key`.held (1 or 0),
            /// `key`.whole and `key`.left (its whole duration and the time left, ms) and `key`.amount (its first aura's
            /// amount); -1 for what a missing holder or aura lacks.
            static void ReadHolder(std::map<std::string, int64>& reads, Unit* unit, uint32 spell, ObjectGuid const& caster, std::string const& key)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell, caster) : NULL;
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                reads[key + ".held"] = holder ? 1 : 0;
                reads[key + ".whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads[key + ".left"] = holder ? int64(holder->GetAuraDuration()) : -1;
                reads[key + ".amount"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// `value` of `whole`, in thousandths, rounded; 0 for a whole of 0.
            static int64 Permille(int64 value, int64 whole)
            {
                return whole > 0 ? (value * 1000 + whole / 2) / whole : 0;
            }

            /// Whether `got` is within `slack` of `want`.
            static bool Within(int64 got, int64 want, int64 slack)
            {
                return got + slack >= want && got <= want + slack;
            }

            /// Every fingerprint the three scenarios use, once, each as prints.py writes it from the client data.
            static std::vector<SpellPrint> const& AllPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                    // 17788: 26 fields, fnv 1f059552
                    { 17788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 562949953421317 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77220: 49 fields, fnv 918c3c52
                    { 77220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1068289229 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 36311096629395716 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 84739: 26 fields, fnv c3c963f6
                    { 84739, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17801: 49 fields, fnv 168baee1
                    { 17801, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 17800 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 274877906945 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 17800: 26 fields, fnv 2f30f218
                    { 17800, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 179 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 1548112372433025 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 29722: 26 fields, fnv f51bca66
                    { 29722, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057618919 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 5676: 26 fields, fnv 8f9d19b4
                    { 5676, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85114: 49 fields, fnv a0aa2777
                    { 85114, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18118 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 17962: 49 fields, fnv 69d79856
                    { 17962, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18118: 26 fields, fnv 92502c6c
                    { 18118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 5740: 49 fields, fnv 612fa75b
                    { 5740, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050119504 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 42223 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 42223: 26 fields, fnv dca791c5
                    { 42223, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85387: 26 fields, fnv 3ae1ecc6
                    { 85387, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18120: 26 fields, fnv 4a5233ff
                    { 18120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 36592571606106980 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85383: 26 fields, fnv 1fdc1e8d
                    { 85383, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 36 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 6353: 26 fields, fnv 0a86096e
                    { 6353, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1060756259 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30295: 26 fields, fnv 2028d9df
                    { 30295, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 824633721729 }, { "eff0.EffectTriggerSpell", 30294 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30294: 49 fields, fnv c2e6216e
                    { 30294, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 824633721729 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 137 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 57669: 26 fields, fnv b2f8c526
                    { 57669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                return prints;
            }

            /// The fingerprints of `ids`, in AllPrints' order.
            static std::vector<SpellPrint> PrintsOf(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> out;
                for (SpellPrint const& print : AllPrints())
                {
                    for (uint32 id : ids)
                    {
                        if (id == print.spell)
                        {
                            out.push_back(print);
                        }
                    }
                }
                return out;
            }

            /// The prints every scenario has (the staging set, Precision and the crit aura) and `more`.
            static std::vector<SpellPrint> PrintsWith(std::initializer_list<uint32> more)
            {
                std::vector<SpellPrint> prints = PrintsOf({ 17788, kFieryApocalypse, kCataclysm, kPrecision, kCritAura });
                std::vector<SpellPrint> const extra = PrintsOf(more);
                prints.insert(prints.end(), extra.begin(), extra.end());
                return prints;
            }
        };

        /**
         * What the three scenarios share: a level 85 human warlock, Precision (13843, put on him by call, so that no hit
         * can miss) and his spell crit taken to none by Increased Critical Spell (23434, at -100, by call), the reads of
         * the combat logs a step's windows hold, and steps that are waits whose acts are in ReadOwn, so that a step may
         * last as long as its channel or its ticks need.
         */
        class WarlockDotsScenario : public StagedWarlockScenario
        {
        public:
            WarlockDotsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) +
                           " at -100: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// Whether `got` is within a point of `want`: the fraction of a tick is cut off along the way.
            static bool Near(uint64 got, uint64 want)
            {
                return got + 1 >= want && got <= want + 1;
            }

            /// The amounts of the heals of `spell` about him in step k's windows, in order.
            std::vector<uint32> HealAmounts(uint32 k, uint32 spell) const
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
        };

        /**
         * What the three scenarios share: a level 85 human warlock with Improved Life Tap (talent 11110, so that Affliction is
         * his primary tree, which brings Shadow Mastery, 87339), spell power 3000, Precision (13843, put on him by call, so
         * that no hit can miss) and his spell crit taken to none by Increased Critical Spell (23434, at -100, by call); no Fel
         * Armor, which would heal him for part of what he deals. The talent a scenario stages is taught to him as a spell, and
         * put on him by call when learning it left him without its passive aura. Steps are waits whose acts are in ReadOwn, so
         * that a step may last as long as its cast, its flight or its ticks need.
         */
        class WarlockDrainTalentsScenario : public StagedWarlockScenario
        {
        public:
            WarlockDrainTalentsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kShadowMastery = 87339;     ///< +30% Shadow damage done, which Affliction as his primary tree brings
            static constexpr uint32 kDeathsEmbrace = 47200;     ///< Death's Embrace rank 3: +12% Shadow damage at a target at or below 25%, +3% to Drain Life's heal
            static constexpr uint32 kSoulSiphon = 17805;        ///< Soul Siphon rank 2: +6% for each of his Affliction effects on the target, up to +18%
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kBaneOfAgony = 980;
            static constexpr uint32 kCurseOfExhaustion = 18223;
            static constexpr uint32 kCurseOfWeakness = 702;
            static constexpr uint32 kFear = 5782;
            static constexpr uint32 kGlyphOfFear = 56244;       ///< keeps Fear's root, so that a feared Camel stands where it is
            static constexpr uint32 kDrainLife = 689;
            static constexpr uint32 kHeal = 89653;              ///< Drain Life's heal: 2% of his maximum health
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kBesideYards = 8.0f;         ///< B and C stand this many yards to either side of A

            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kCamelC = 2;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedLifeTap, 0 } };
            }

            int32 SpellPower() const override { return kSpellPower; }

            /// The talent whose passive aura he is given when the spells he is taught leave him without it; 0 for none.
            virtual uint32 PassiveTalent() const { return 0; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his crit aura (" + U(kCritAura) + ") at " + std::to_string(points) +
                           " by call: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held") + "; Shadow Mastery (" + U(kShadowMastery) + "): " +
                           (p.Auras().HasAura(kShadowMastery) ? "held" : "not held"));
                if (uint32 const talent = PassiveTalent())
                {
                    bool const taught = p.Auras().HasAura(talent);
                    if (!taught)
                    {
                        PutAura(&p, talent);
                    }
                    m_rec.Note("his " + U(talent) + (taught ? " came with the spells he is taught" : " put on him by call") + ": " + HolderOf(&p, talent));
                }
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds the aura `spell` cast by `caster`, else 0.
            static int64 HoldsOwn(Unit const* unit, uint32 spell, ObjectGuid caster)
            {
                return unit && unit->Auras().GetSpellAuraHolder(spell, caster) ? 1 : 0;
            }

            /// Whether `got` is within two points of `want`: the fraction of an amount is cut off along the way, once in
            /// the engine and once in the judge's own ratio.
            static bool Near(int64 got, int64 want)
            {
                return got + 2 >= want && got <= want + 2;
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// A wait of `ms` at the Camel of index `camel`.
            static Step WaitAt(uint32 ms, uint32 camel)
            {
                Step step = Wait(ms);
                step.target = camel;
                return step;
            }

            /// His cast of `spell` at `target` as the cast handler takes it (CastAsHandler), his mana set to its maximum first;
            /// the spell it answered.
            int64 Cast(Player* p, uint32 spell, Unit* target, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                return int64(CastAsHandler(p, spell, target, uint8(k + 1)));
            }

            /// `unit`'s health set to `percent` of its maximum by call, the fraction cut off.
            static void SetHealthPercentOf(Unit* unit, uint32 percent)
            {
                unit->SetHealth(unit->GetMaxHealth() * percent / 100);
            }

            /// The amounts of the heals of `spell` about him in step k's windows, in order.
            std::vector<uint32> HealAmounts(uint32 k, uint32 spell) const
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

            /// The fingerprints of every spell the three scenarios stage or reach.
            static std::vector<SpellPrint> DrainTalentsPrints()
            {
                return {
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 47200: 49 fields, fnv 051d370d
                    { 47200, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6916 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 112 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6917 }, { "eff1.EffectSpellClassMask.Flags", 1575681767515267 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 689: 49 fields, fnv 77210027
                    { 689, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040455827 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89653: 26 fields, fnv d429812f
                    { 89653, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17805: 49 fields, fnv 56348f74
                    { 17805, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 112 }, { "eff1.EffectBasePoints", 18 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4993 }, { "eff1.EffectSpellClassMask.Flags", 16392 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18223: 26 fields, fnv 0f8f87b6
                    { 18223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 702: 26 fields, fnv 8231c667
                    { 702, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 5782: 72 fields, fnv 0a17642c
                    { 5782, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 56244: 26 fields, fnv e75946ea
                    { 56244, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4398046511104 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1120: 49 fields, fnv 5d0fcd98
                    { 1120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 48181: 72 fields, fnv 4258b409
                    { 48181, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1181116023818 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                };
            }
        };

        /**
         * What the two scenarios share: a level 85 human warlock with no talents, his Felhunter (built by PetEntry, as
         * the base builds a pet), the Camel ten yards ahead, Precision (13843, put on him by call, so that no hit can
         * miss), and the reads of the combat logs a step's windows hold. Each scenario's steps are waits whose acts are
         * in ReadOwn, as the Soulburn scenarios' are, so that a step may last as long as its ticks need.
         */
        class WarlockFelArmorDarkIntentScenario : public StagedWarlockScenario
        {
        public:
            WarlockFelArmorDarkIntentScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kCorruption = 172;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            uint32 PetEntry() const override { return kFelhunterEntry; }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// One line of a damage log: its amount (after the absorb and the resist, as the hit's procs see it) and
            /// whether it was a critical hit.
            struct DamageLine
            {
                uint32 damage;
                bool crit;
            };

            /// The damage logs of `spell`, by whoever dealt it, in step k's windows, in order.
            std::vector<DamageLine> DamageLogs(uint32 k, uint32 spell) const
            {
                std::vector<DamageLine> lines;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell)
                    {
                        lines.push_back({ log.damage, (log.hitInfo & 0x2) != 0 });
                    }
                }
                return lines;
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }
        };

        /**
         * What the three scenarios share: a level 85 human warlock whose primary tree is Destruction (Bane, 17788 rank 1,
         * the first talent staged, which teaches Fiery Apocalypse 77220 and Cataclysm 84739: +10 percent and +25 percent to
         * all fire damage, both printed, as 1313 prints Shadow Mastery), 3000 spell power, Precision (13843, put on him by
         * call, so that no hit can miss) and his spell crit taken to none by Increased Critical Spell (23434, at -100, by
         * call), the Camel six yards ahead, the fixture's reads, and steps that are waits whose acts are in ReadOwn. A talent
         * of the fire tiers (Fire and Brimstone is of the fifth, Improved Searing Pain of the second) cannot be the first
         * talent learned (Player::LearnTalent asks for the points of the tiers below it first), so a scenario that stages
         * one teaches it to him as a spell and puts its passive aura on him by call when learning left him without it, as
         * the drain-talent scenarios do.
         *
         * The numbers a leaf of the head reckons are typed here as local constants quoting their source: the percent of
         * Fire and Brimstone's third rank (47268 effect 0: 15), Fiery Apocalypse's 10 (a whole percent at 8 points) and
         * Cataclysm's 25 (84739 effect 0), Searing Pain's 100 under Soulburn (its text), Improved Searing Pain's 40 and 25
         * (17929 effect 0 and 17927 effect 1), the buff's +50 and 6000 ms (79440), the glyph's 20 and its 6 s (the text) and
         * Incinerate's sixth (its text, "$/6;s1").
         */
        class WarlockFireTalentsScenario : public StagedWarlockScenario
        {
        public:
            WarlockFireTalentsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBane = 10938;              ///< the Talent.dbc id of Bane (17788 at its first rank): Destruction's first talent
            static constexpr uint32 kFieryApocalypse = 77220;   ///< Destruction's mastery: +1.35 percent a point to fire damage, 10 at 8 points
            static constexpr uint32 kCataclysm = 84739;         ///< the Destruction passive of 25 percent to fire damage
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kIncinerate = 29722;
            static constexpr uint32 kChaosBolt = 50796;
            static constexpr uint32 kFireAndBrimstone = 47268;  ///< rank 3: +15 percent to Incinerate and Chaos Bolt at a target that holds the caster's Immolate
            static constexpr uint32 kSearingPain = 5676;
            static constexpr uint32 kImprovedSearingPain = 17929;   ///< rank 2: +40 percent crit chance on Searing Pain at or below 25 percent health
            static constexpr uint32 kSoulburn = 74434;
            static constexpr uint32 kSoulburnDummy = 93312;
            static constexpr uint32 kSoulburnSearingPain = 79440;   ///< +50 percent crit chance on Searing Pain for 6 s
            static constexpr uint32 kShadowburn = 17877;
            static constexpr uint32 kShadowburnMarker = 29341;
            static constexpr uint32 kGlyphOfShadowburn = 56229;
            static constexpr uint32 kGlyphOfShadowburnProperties = 287;     ///< the GlyphProperties id of the glyph whose spell is 56229 (a prime glyph)
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kTargetYards = 6.0f;
            static constexpr int64 kCataclysmPercent = 125;     ///< Cataclysm: 25 percent, as a factor in hundredths
            static constexpr int64 kBrimstonePercent = 115;     ///< Fire and Brimstone's third rank: 15 percent, as a factor in hundredths
            static constexpr uint32 kProbe = 1000000;           ///< the damage the multiplier is read on: its millionths are the answer less the spell-power part

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kBane, 0 } };
            }
            int32 SpellPower() const override { return kSpellPower; }
            float TargetDistance() const override { return kTargetYards; }

            /// The talent whose passive aura he is given when the spells he is taught leave him without it; 0 for none.
            virtual uint32 PassiveTalent() const { return 0; }

            /// Precision and the crit aura put on him, his Destruction passives and the talent's aura noted.
            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) +
                           " at -100: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                for (uint32 passive : { kFieryApocalypse, kCataclysm })
                {
                    Aura const* aura = p.Auras().GetAura(passive, EFFECT_INDEX_0);
                    m_rec.Note("his " + U(passive) + ": " + HolderOf(&p, passive) + ", amount " +
                               std::to_string(aura ? int64(aura->GetModifier()->m_amount) : int64(-1)));
                }
                if (uint32 const talent = PassiveTalent())
                {
                    bool const taught = p.Auras().HasAura(talent);
                    if (!taught)
                    {
                        PutAura(&p, talent);
                    }
                    m_rec.Note("his " + U(talent) + (taught ? " came with the spells he is taught" : " put on him by call") + ": " + HolderOf(&p, talent));
                }
                m_rec.Note("his fire spell power " + std::to_string(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit* unit, uint32 spell)
            {
                return unit && unit->Auras().GetSpellAuraHolder(spell) ? 1 : 0;
            }

            /// Whether `got` is within `slack` of `want`.
            static bool Within(int64 got, int64 want, int64 slack)
            {
                return got + slack >= want && got <= want + slack;
            }

            /// The band the effect 0 base of `info` rolls in at `level`, as UnitCombat::CalculateSpellDamage reckons
            /// it: the scaling row's coefficient times the gtSpellScaling value of its class and level, its integer,
            /// then half of the same product times the row's variance (its integer) either side. Above the row's
            /// cast-time and nerf levels only, where the scaling multiplier is 1; `refusal` says why otherwise.
            static void BaseBand(SpellEntry const* info, uint32 level, int32& low, int32& high, std::string& refusal)
            {
                SpellScalingEntry const* scaling = info->GetSpellScaling();
                if (!scaling || !scaling->Coefficient[0])
                {
                    refusal = "no SpellScaling row with an effect 0 coefficient";
                    return;
                }
                if (level < scaling->CastTimeMaxLevel || level < scaling->NerfMaxLevel)
                {
                    refusal = "level " + U(level) + " is below the scaling row's levels";
                    return;
                }
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    refusal = "no gtSpellScaling value for class " + U(scaling->Class) + " at level " + U(level);
                    return;
                }
                int32 const points = int32(scaling->Coefficient[0] * gt->value);
                int32 const random = int32(scaling->Coefficient[0] * gt->value * scaling->Variance[0]);
                low = points - random / 2;
                high = points + random / 2;
            }

            /// Every fingerprint the three scenarios use, once, each as prints.py writes it from the client data.
            static std::vector<SpellPrint> const& AllPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                    // 17788: 26 fields, fnv 1f059552
                    { 17788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 562949953421317 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77220: 49 fields, fnv 918c3c52
                    { 77220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1068289229 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 36311096629395716 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 84739: 26 fields, fnv c3c963f6
                    { 84739, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47268: 49 fields, fnv 7a74fce6
                    { 47268, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 29722: 26 fields, fnv f51bca66
                    { 29722, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057618919 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 50796: 26 fields, fnv d1954466
                    { 50796, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 836 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 225 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17929: 26 fields, fnv 97ee205d
                    { 17929, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 5676: 26 fields, fnv 8f9d19b4
                    { 5676, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 74434: 49 fields, fnv c32df9e6
                    { 74434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 550292684800 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 332 }, { "eff1.EffectBasePoints", 89420 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 93312: 26 fields, fnv 4d8bc7ed
                    { 93312, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79440: 26 fields, fnv f0f32b60
                    { 79440, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56229: 26 fields, fnv 1b37d45a
                    { 56229, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7917 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17877: 49 fields, fnv 57f634b6
                    { 17877, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 29341 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065822978 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1067030938 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 29341: 26 fields, fnv 7ffdbc53
                    { 29341, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                return prints;
            }

            /// The fingerprints of `ids`, in AllPrints' order.
            static std::vector<SpellPrint> PrintsOf(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> out;
                for (SpellPrint const& print : AllPrints())
                {
                    for (uint32 id : ids)
                    {
                        if (id == print.spell)
                        {
                            out.push_back(print);
                        }
                    }
                }
                return out;
            }

            /// The prints every scenario has: the staging set, Precision and the crit aura.
            static std::vector<SpellPrint> CommonPrints()
            {
                return PrintsOf({ 17788, kFieryApocalypse, kCataclysm, kPrecision, kCritAura });
            }

            /// `base` and `more`, each in AllPrints' order.
            static std::vector<SpellPrint> PrintsWith(std::initializer_list<uint32> more)
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> const extra = PrintsOf(more);
                prints.insert(prints.end(), extra.begin(), extra.end());
                return prints;
            }

            /// A wait of `ms`.
            static Step WaitMs(uint32 ms)
            {
                return Wait(ms);
            }

            /// The word the cast of step `k` of `spell` comes to: `cast` when its spell went and nothing failed, `notReady`
            /// when the client was told SPELL_FAILED_NOT_READY, `refused<n>` for another refusal, `none` otherwise.
            std::string CastWord(uint32 k, uint32 spell) const
            {
                CastPath const path = CastPathOf(k);
                if (path.failed)
                {
                    return path.failed == spell && path.result == int32(SPELL_FAILED_NOT_READY) ? "notReady" : "refused" + std::to_string(path.result);
                }
                return path.go == spell ? "cast" : "none";
            }
        };

        /**
         * What the three scenarios share: a level 85 human warlock with no talents, Precision (13843, put on him by call,
         * so that no hit can miss) and the reads of what a step's act kept (Kept, Holds). The steps are waits whose acts
         * are in ReadOwn. No pet number and no guid is printed.
         */
        class WarlockGuardiansScenario : public StagedWarlockScenario
        {
        public:
            WarlockGuardiansScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that no hit can miss
            static constexpr uint32 kFirstAtMs = 300;           ///< the time of the first step: StagedCasterScenario::Prepare's
            static constexpr float kSearchYards = 60.0f;        ///< the distance from him within which a guardian is looked for

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// How many times `spell` is among the spells of step k's SPELL_GO packets that were not the step's own.
            static uint32 WentIn(St const& st, uint32 k, uint32 spell)
            {
                if (k >= st.seen.size())
                {
                    return 0;
                }
                std::vector<uint32> const& fired = st.seen[k].triggered;
                return uint32(std::count(fired.begin(), fired.end(), spell));
            }

            /// The live creatures of `entry` within kSearchYards of `p`. A guardian is a Pet, which the map keeps among a
            /// cell's world objects (Map::AddToGrid), so both stores are searched.
            static std::vector<Creature*> Alive(Player* p, uint32 entry)
            {
                std::vector<Creature*> out;
                if (!p || !p->IsInWorld())
                {
                    return out;
                }
                std::list<Creature*> found;
                MaNGOS::AllCreaturesOfEntryInRangeCheck entryInRange(p, entry, kSearchYards);
                MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> entrySearcher(found, entryInRange);
                Cell::VisitAllObjects(p, entrySearcher, kSearchYards);
                for (Creature* creature : found)
                {
                    if (creature->IsAlive())
                    {
                        out.push_back(creature);
                    }
                }
                return out;
            }

            /// Every guardian of `entry` he has ended (Pet::Unsummon in its delete mode, as the summon spell ends the
            /// guardian a second cast replaces); answers how many.
            static uint32 EndGuardians(Player* p, uint32 entry)
            {
                uint32 ended = 0;
                while (p && ended < 400)
                {
                    Pet* guardian = p->FindGuardianWithEntry(entry);
                    if (!guardian)
                    {
                        break;
                    }
                    guardian->Unsummon(PET_SAVE_AS_DELETED, p);
                    ++ended;
                }
                return ended;
            }

            /// The victim of `unit` as the scenario reads it: 0 for none, 1 for the first Camel, 2 for the second, 9 for
            /// any other unit.
            static int64 VictimOf(St const& st, Unit const* unit)
            {
                Unit* victim = unit ? unit->getVictim() : NULL;
                if (!victim)
                {
                    return 0;
                }
                for (size_t i = 0; i < st.targets.size(); ++i)
                {
                    if (victim->GetObjectGuid() == st.targets[i])
                    {
                        return int64(i) + 1;
                    }
                }
                return 9;
            }

            /// The victim number of VictimOf as a trace prints it.
            static std::string VictimText(int64 victim)
            {
                switch (victim)
                {
                    case 0: return "none";
                    case 1: return "camel1";
                    case 2: return "camel2";
                    case 9: return "other";
                }
                return "?";
            }

            /// His cast of `spellId` at the point (x, y, z) as the cast handler starts a ground cast: the spellbook
            /// check, his mana set to its maximum, then a spell whose targets hold the point alone, started
            /// (Spell::SpellStart). Answers the spell cast; 0 when his spellbook refuses it.
            uint32 CastAtPoint(Player* p, uint32 spellId, float x, float y, float z, uint8 castCount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                if (!info || !p->HasActiveSpell(spellId))
                {
                    m_rec.Note("his spellbook refuses " + U(spellId));
                    return 0;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                SpellCastTargets targets;
                targets.setDestination(x, y, z);
                Spell* spell = new Spell(p, info, false, p->GetObjectGuid(), NULL);
                spell->m_cast_count = castCount;
                spell->m_glyphIndex = 0;
                spell->SpellStart(&targets, NULL);
                char buf[160];
                snprintf(buf, sizeof(buf), "he casts %u at a point %.2f yards from him", spellId,
                         p->Where().DistanceTo(Geometry::Vector3(x, y, z)));
                m_rec.Note(buf);
                return spellId;
            }
        };

        /**
         * What the two scenarios share: a level 85 human warlock with Improved Life Tap (talent 11110) so that Affliction
         * is his primary tree (which teaches Haunt and Unstable Affliction and brings Shadow Mastery, 87339), Precision
         * (13843, put on him by call, so that no hit can miss) and a crit aura (23434) put on him by call, the reads of
         * the combat logs a step's windows hold, and steps that are waits whose acts are in ReadOwn, so that a step may
         * last as long as its cast or its flight needs. He holds no Fel Armor, which would heal him for part of what he
         * deals, and no Dark Intent.
         */
        class WarlockHauntUaScenario : public StagedWarlockScenario
        {
        public:
            WarlockHauntUaScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kShadowMastery = 87339;     ///< +30% Shadow damage done, which Affliction as his primary tree brings
            static constexpr uint32 kHitInfoCrit = 0x2;         ///< the critical hit's bit of a damage log's hit info

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedLifeTap, 0 } };
            }

            /// The points of the crit aura he is given: -100 takes his crit to none, +100 adds a certain crit.
            virtual int32 CritPoints() const = 0;

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = CritPoints();
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his crit aura (" + U(kCritAura) + ") at " + std::to_string(points) +
                           " by call: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held") + "; Shadow Mastery (" + U(kShadowMastery) + "): " +
                           (p.Auras().HasAura(kShadowMastery) ? "held" : "not held"));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// Whether `got` is within a point of `want`: the fraction of a hit is cut off along the way.
            static bool Near(uint64 got, uint64 want)
            {
                return got + 1 >= want && got <= want + 1;
            }

            /// The damage logs of `spell` at `target` in step k's windows, in order.
            std::vector<Trace::SpellDamageLog> DamageLogs(uint32 k, uint32 spell, uint64 target) const
            {
                std::vector<Trace::SpellDamageLog> logs;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG))
                    {
                        Trace::SpellDamageLog log;
                        if (!seen->payload.empty() && Trace::ReadSpellDamageLog(&seen->payload[0], seen->payload.size(), log) &&
                            log.spell == spell && log.target == target)
                        {
                            logs.push_back(log);
                        }
                    }
                }
                return logs;
            }

            /// The amounts of the heals of `spell` about him in step k's windows, in order (the heal as cast, before the
            /// overheal is cut: SMSG_SPELLHEALLOG's own field).
            std::vector<uint32> HealAmounts(uint32 k, uint32 spell) const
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

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }
        };

        /**
         * What the three scenarios share: a level 85 human warlock whose primary tree is Destruction (Bane, 17788 rank 1,
         * the first talent staged, which teaches Fiery Apocalypse 77220 and Cataclysm 84739: +10 percent and +25 percent to
         * all fire damage, both printed, as 1313 prints Shadow Mastery), 3000 spell power, Precision (13843, put on him by
         * call, so that no hit can miss) and his spell crit taken to none by Increased Critical Spell (23434, at -100, by
         * call), the Camel six yards ahead, the fixture's reads, and steps that are waits whose acts are in ReadOwn. A
         * talent beyond the first tier cannot be learned first (Player::LearnTalent asks for five points a tier first), so
         * the scenarios teach Bane of Havoc, Nether Ward, Nether Protection and Decimation to him as spells and put a
         * passive aura on him by call when learning left him without it, as the fire-talent scenarios do.
         *
         * The numbers a leaf of the head reckons are typed here as local constants quoting their source: Bane of Havoc's 15
         * percent (80240 effect 0) and the tracker's 300,000 ms (85466), the armors' own 6112 (687 and 28176 effect 2: no
         * spell) against the 6229 the retail sniff shows, Nether Ward's absorb 91711, Nether Protection's second rank 30
         * (30301 effect 0) and its buff's 12,000 ms (54372), Decimation's 10,000 ms (63167).
         */
        class WarlockHavocWardsScenario : public StagedWarlockScenario
        {
        public:
            WarlockHavocWardsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBane = 10938;              ///< the Talent.dbc id of Bane (17788 at its first rank): Destruction's first talent
            static constexpr uint32 kFieryApocalypse = 77220;   ///< Destruction's mastery: +1.35 percent a point to fire damage, 10 at 8 points
            static constexpr uint32 kCataclysm = 84739;         ///< the Destruction passive of 25 percent to fire damage
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kBaneOfHavoc = 80240;       ///< the bane: a dummy aura on the target, 300,000 ms, single-target (AttributesEx5 0x20)
            static constexpr uint32 kHavocTracker = 85466;      ///< the tracker the warlock casts at himself: a dummy aura, 300,000 ms, every damage event
            static constexpr uint32 kHavocCopy = 85455;         ///< the copy: fire damage cast at the baned unit
            static constexpr uint32 kBaneOfAgony = 980;
            static constexpr uint32 kIncinerate = 29722;
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kSoulFire = 6353;
            static constexpr uint32 kFelArmor = 28176;
            static constexpr uint32 kNetherWardTalent = 91713; ///< the talent's passive aura: "Transforms your Shadow Ward into Nether Ward"
            static constexpr uint32 kNetherWard = 91711;        ///< Nether Ward's absorb: misc 126 (every magic school), 30,000 ms
            static constexpr uint32 kShadowWard = 6229;         ///< Shadow Ward: an absorb of the Shadow school alone (misc 32)
            static constexpr uint32 kNetherProtection = 30301;  ///< rank 2: the first effect holds 30, the world's row (a copy of rank 1's) a chance of 50
            static constexpr uint32 kProtectionFrost = 54372;   ///< Nether Protection's buff of the Frost school: -15 at its own, 12,000 ms
            static constexpr uint32 kFrostbolt = 116;           ///< the Camel's hit: Frost, 1.5 s at its own, here cast triggered
            static constexpr uint32 kDecimation = 63158;        ///< rank 2: the first effect triggers 63167, the second holds the percent, 25
            static constexpr uint32 kDecimationBuff = 63167;    ///< 10,000 ms
            static constexpr uint32 kConsumeShadows = 17767;    ///< the Voidwalker's channel: 6,000 ms, a heal and an energize every 2,000 ms, its proc effect casts 54501
            static constexpr uint32 kStealthDetection = 54501;  ///< the area aura of 6,000 ms the first tick casts
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kTargetYards = 6.0f;
            static constexpr float kBesideYards = 3.0f;
            static constexpr int64 kHavocPercent = 15;          ///< 80240 effect 0: the percent of the damage that is copied
            static constexpr int64 kTrackerMs = 300000;         ///< 85466's duration (85468's is 30,000 and is not cast)
            static constexpr int64 kDataOverride = 6112;        ///< 687 and 28176 effect 2: the data's amount, which names no spell
            static constexpr int64 kProtectionPercent = 30;     ///< 30301 effect 0: the damage taken the buff takes off
            static constexpr int64 kProtectionMs = 12000;       ///< 54370 to 54375: the buff's duration
            static constexpr int64 kDecimationMs = 10000;       ///< 63167's duration

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kBane, 0 } };
            }
            int32 SpellPower() const override { return kSpellPower; }
            float TargetDistance() const override { return kTargetYards; }

            /// The talents whose passive auras he is given when the spells he is taught leave him without them.
            virtual std::vector<uint32> PassiveTalents() const { return std::vector<uint32>(); }

            /// Precision and the crit aura put on him, his Destruction passives and the talents' auras noted.
            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) +
                           " at -100: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                for (uint32 passive : { kFieryApocalypse, kCataclysm })
                {
                    Aura const* aura = p.Auras().GetAura(passive, EFFECT_INDEX_0);
                    m_rec.Note("his " + U(passive) + ": " + HolderOf(&p, passive) + ", amount " +
                               std::to_string(aura ? int64(aura->GetModifier()->m_amount) : int64(-1)));
                }
                for (uint32 talent : PassiveTalents())
                {
                    bool const taught = p.Auras().HasAura(talent);
                    if (!taught)
                    {
                        PutAura(&p, talent);
                    }
                    m_rec.Note("his " + U(talent) + (taught ? " came with the spells he is taught" : " put on him by call") + ": " + HolderOf(&p, talent));
                }
                m_rec.Note("his fire spell power " + std::to_string(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// What the holder of `spell` that `caster` put on `unit` holds, kept in `reads` under `key`.held (1 or 0),
            /// `key`.whole and `key`.left (its whole duration and the time left, ms) and `key`.amount (its first aura's
            /// amount); -1 for what a missing holder or aura lacks.
            static void ReadHolder(std::map<std::string, int64>& reads, Unit* unit, uint32 spell, ObjectGuid const& caster, std::string const& key)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell, caster) : NULL;
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                reads[key + ".held"] = holder ? 1 : 0;
                reads[key + ".whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads[key + ".left"] = holder ? int64(holder->GetAuraDuration()) : -1;
                reads[key + ".amount"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// The amount of `unit`'s aura of `spell` at effect `eff`; -1 for none.
            static int64 AmountAt(Unit* unit, uint32 spell, SpellEffectIndex eff)
            {
                Aura const* aura = unit ? unit->Auras().GetAura(spell, eff) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : int64(-1);
            }

            /// The time left of any holder of `spell` on `unit`, whoever cast it; -1 for none.
            static int64 LeftOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraDuration()) : int64(-1);
            }

            /// `damage` x 15 / 100, the fraction cut off: the copy's base points (80240 effect 0 is 15).
            static int64 Share(int64 damage)
            {
                return damage * kHavocPercent / 100;
            }

            /// One damage log of a spell: the damage that was dealt, whether it was a crit, the part absorbed, the part resisted.
            struct Log
            {
                uint32 damage;
                uint32 crit;
                uint32 absorb;
                uint32 resist;
            };

            /// The damage logs of `spell`, whoever dealt them, in step k's windows, in order.
            std::vector<Log> LogsOf(uint32 k, uint32 spell) const
            {
                std::vector<Log> logs;
                Trace::Roles const& roles = m_rec.Roles();
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_SPELLNONMELEEDAMAGELOG))
                    {
                        if (seen->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &seen->payload[0], seen->payload.size(), roles);
                        Log log = { 0, 0, 0, 0 };
                        uint32 id = 0;
                        if (fields.size() == 1 &&
                            sscanf(fields[0].c_str(), "hit %*[a-z].hit.%u=%u/%u/%u/%u", &id, &log.damage, &log.crit, &log.absorb, &log.resist) == 5 &&
                            id == spell)
                        {
                            logs.push_back(log);
                        }
                    }
                }
                return logs;
            }

            /// Every fingerprint the three scenarios use, once, each as prints.py writes it from the client data.
            static std::vector<SpellPrint> const& AllPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                    // 17788: 26 fields, fnv 1f059552
                    { 17788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 562949953421317 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77220: 49 fields, fnv 918c3c52
                    { 77220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1068289229 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 36311096629395716 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 84739: 26 fields, fnv c3c963f6
                    { 84739, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 80240: 26 fields, fnv 9089ac08
                    { 80240, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85466: 26 fields, fnv 91e2cc0e
                    { 85466, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 144115325783245409 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85455: 26 fields, fnv 06309d7c
                    { 85455, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 29722: 26 fields, fnv f51bca66
                    { 29722, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057618919 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 28176: 72 fields, fnv 19479195
                    { 28176, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4295491592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 6112 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 2147483648 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 91713: 26 fields, fnv 7dd35ba7
                    { 91713, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 997 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 91711: 49 fields, fnv d1de2cf8
                    { 91711, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 6229: 26 fields, fnv 073ce1e6
                    { 6229, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30301: 49 fields, fnv e12eb7a6
                    { 30301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 997 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 18 }, { "eff1.EffectSpellClassMask.Flags2", 536870912 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 54372: 26 fields, fnv 157c5ff7
                    { 54372, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.EffectSpellClassMask.Flags", 997 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 116: 72 fields, fnv e7ba11a7
                    { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 6353: 26 fields, fnv 0a86096e
                    { 6353, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1060756259 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63158: 49 fields, fnv 93cdf285
                    { 63158, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.EffectTriggerSpell", 63167 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 70368744177664 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 63167: 49 fields, fnv 6dbd521f
                    { 63167, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 256 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 17767: 72 fields, fnv 9d09daad
                    { 17767, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 54501 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 21 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 54501: 26 fields, fnv 4657a5e8
                    { 54501, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 17 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                return prints;
            }

            /// The fingerprints of `ids`, in AllPrints' order.
            static std::vector<SpellPrint> PrintsOf(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> out;
                for (SpellPrint const& print : AllPrints())
                {
                    for (uint32 id : ids)
                    {
                        if (id == print.spell)
                        {
                            out.push_back(print);
                        }
                    }
                }
                return out;
            }

            /// The prints every scenario has (the staging set, Precision and the crit aura) and `more`.
            static std::vector<SpellPrint> PrintsWith(std::initializer_list<uint32> more)
            {
                std::vector<SpellPrint> prints = PrintsOf({ 17788, kFieryApocalypse, kCataclysm, kPrecision, kCritAura });
                std::vector<SpellPrint> const extra = PrintsOf(more);
                prints.insert(prints.end(), extra.begin(), extra.end());
                return prints;
            }
        };

        /**
         * What the two scenarios share: a level 85 human warlock whose primary tree is Destruction (Bane, 17788 rank 1, the
         * first talent staged, which teaches Fiery Apocalypse 77220 and Cataclysm 84739: +10 percent and +25 percent to all
         * fire damage, both printed, as 1313 prints Shadow Mastery), a known spell power, Precision (13843, put on him by
         * call, so that no hit can miss) and his spell crit taken to none by Increased Critical Spell (23434, at -100, by
         * call), the Camel six yards ahead, an Imp built for him (416, by PetEntry, that learns its spells as a summoned one
         * does: the Felhunter's staging of 1320), the fixture's reads, and steps that are waits whose acts are in ReadOwn.
         * The talent of a scenario is deeper in the tree than the first tier (Player::LearnTalent asks for five points a
         * tier first), so it is taught to him as a spell and its passive aura put on him by call when learning left him
         * without it, as the fire-talent scenarios do.
         *
         * The numbers a leaf of the head reckons are typed here as local constants quoting their source: the ember's 50
         * percent (85112's first effect), its seven ticks (85421's 7,000 ms over its 1,000 ms period), the 0.7 of the spell
         * power each rank allows ("$SP*0.7" of rank 1 and "$SP*1.4" of rank 2, the tooltip of 91986 and 85112), the
         * ember's 7,000 ms and Empowered Imp's buff of 8,000 ms (47283).
         */
        class WarlockImpTalentsScenario : public StagedWarlockScenario
        {
        public:
            WarlockImpTalentsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBane = 10938;              ///< the Talent.dbc id of Bane (17788 at its first rank): Destruction's first talent
            static constexpr uint32 kFieryApocalypse = 77220;   ///< Destruction's mastery: +1.35 percent a point to fire damage, 10 at 8 points
            static constexpr uint32 kCataclysm = 84739;         ///< the Destruction passive of 25 percent to fire damage
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on a unit by call so that no hit can miss
            static constexpr uint32 kDenounce = 85509;          ///< aura 290 at -100 by the data: a unit that holds it causes no critical effect
            static constexpr uint32 kBurningEmbers = 85112;     ///< rank 2: 50 percent of a hit in the first effect, the cap's flat part in the second
            static constexpr uint32 kBurningEmber = 85421;      ///< the ember: a periodic fire damage effect of 7,000 ms, one tick a second
            static constexpr uint32 kFirebolt = 3110;           ///< the Imp's Basic Attack
            static constexpr uint32 kSoulFire = 6353;
            static constexpr uint32 kEmpoweredImp = 47221;      ///< rank 2: +4 percent to the chance of the Imp's passive (54278)
            static constexpr uint32 kEmpoweredImpPassive = 54278;   ///< the Imp's passive: any Firebolt hit procs 47283 on its owner
            static constexpr uint32 kEmpoweredImpBuff = 47283;  ///< -100 percent to Soul Fire's cast time, 8,000 ms, one charge by the head's table
            static constexpr int32 kSpellPower = 1000;
            static constexpr int32 kTenMinutesMs = 600000;
            static constexpr float kTargetYards = 6.0f;
            static constexpr float kBiteYards = 2.0f;           ///< the Imp stands this many yards west of the Camel it burns
            static constexpr int64 kEmberPercent = 50;          ///< 85112's first effect
            static constexpr int64 kEmberTicks = 7;             ///< 85421's 7,000 ms over its 1,000 ms period
            static constexpr int64 kEmberRank = 2;              ///< the rank staged
            static constexpr int64 kTenthsOfSpellPowerPerRank = 7;  ///< the tooltip's "$SP*0.7" for each rank
            static constexpr int64 kEmberMs = 7000;             ///< 85421's duration
            static constexpr int64 kTickMs = 1000;              ///< 85421's period: the most a re-cast lengthens the ember by (the time to its due tick)
            static constexpr int64 kRefreshedMs = 4000;         ///< a refreshed ember has more than this left a second or two after its refresh

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kBane, 0 } };
            }
            int32 SpellPower() const override { return kSpellPower; }
            float TargetDistance() const override { return kTargetYards; }
            uint32 PetEntry() const override { return kImpEntry; }
            bool PetLearnsSpells() const override { return true; }

            /// The talents whose passive auras he is given when the spells he is taught leave him without them.
            virtual std::vector<uint32> PassiveTalents() const { return std::vector<uint32>(); }

            /// Precision and the crit aura put on him, his Destruction passives and the talents' auras noted.
            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) +
                           " at -100: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                for (uint32 passive : { kFieryApocalypse, kCataclysm })
                {
                    Aura const* aura = p.Auras().GetAura(passive, EFFECT_INDEX_0);
                    m_rec.Note("his " + U(passive) + ": " + HolderOf(&p, passive) + ", amount " +
                               std::to_string(aura ? int64(aura->GetModifier()->m_amount) : int64(-1)));
                }
                for (uint32 talent : PassiveTalents())
                {
                    bool const taught = p.Auras().HasAura(talent);
                    if (!taught)
                    {
                        // with him as its caster, so its effects take the level's scaling (Burning Embers' second effect
                        // is 141 at 85; with no caster it held the raw 0)
                        PutAura(&p, talent, &p);
                    }
                    m_rec.Note("his " + U(talent) + (taught ? " came with the spells he is taught" : " put on him by call") + ": " + HolderOf(&p, talent));
                }
                m_rec.Note("his fire spell power " + std::to_string(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// The charges of `unit`'s holder of `spell`; 0 when it holds none.
            static int64 ChargesOf(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// What the holder of `spell` that `caster` put on `unit` holds, kept in `reads` under `key`.held (1 or 0),
            /// `key`.whole and `key`.left (its whole duration and the time left, ms) and `key`.amount (its first aura's
            /// amount); -1 for what a missing holder or aura lacks.
            static void ReadHolder(std::map<std::string, int64>& reads, Unit* unit, uint32 spell, ObjectGuid const& caster, std::string const& key)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell, caster) : NULL;
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                reads[key + ".held"] = holder ? 1 : 0;
                reads[key + ".whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads[key + ".left"] = holder ? int64(holder->GetAuraDuration()) : -1;
                reads[key + ".amount"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// The Imp set down kBiteYards yards west of `camel`, facing it, as 1320 sets its Felhunter down.
            void PlaceBeside(Pet* pet, Creature* camel)
            {
                float const x = camel->Where().X() - kBiteYards;
                float const y = camel->Where().Y();
                pet->NearTeleportTo(x, y, Ground(x, y, camel->Where().Z()), 0.0f);
            }

            /// The amount of `unit`'s aura of `spell` at effect `eff`; -1 when it has none.
            static int64 EffectAmount(Unit* unit, uint32 spell, SpellEffectIndex eff)
            {
                Aura const* aura = unit->Auras().GetAura(spell, eff);
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// The share of a hit of `hit` the ember adds to its tick at `percent`: the percent of the hit over the seven
            /// ticks, cut as the engine cuts (the client's text: "equal to $s1% of the damage done", the tooltip's "/7").
            static int64 Share(int64 hit, int64 percent)
            {
                return hit * percent / 100 / kEmberTicks;
            }

            /// The most a tick of the ember may be for `spellPower` and the rank's flat part: the tooltip's
            /// "(($SP*0.7+$m2)/7)" for each rank, in the engine's order of cutting.
            static int64 Cap(int64 spellPower, int64 rank, int64 flat)
            {
                int64 const power = spellPower > 0 ? spellPower : 0;
                return (power * kTenthsOfSpellPowerPerRank / 10 * rank + (flat > 0 ? flat : 0)) / kEmberTicks;
            }

            /// `tick` held at `cap` (a cap of 0 or less caps nothing).
            static int64 Capped(int64 tick, int64 cap)
            {
                return cap > 0 && tick > cap ? cap : tick;
            }

            /// `value` as a line prints it: `none` for a holder that is not there.
            static std::string Shown(int64 value)
            {
                return value < 0 ? std::string("none") : std::to_string(value);
            }

            /// An ember's whole duration as a line prints it: the ember's 7,000 ms when it is that and at most `carried`
            /// more (the time to the due tick a re-cast of the same caster keeps on top of it, UnitAuras.cpp's
            /// CarryPeriodicTimers), `none` for no ember, else the number.
            static std::string WholeText(int64 whole, int64 carried)
            {
                return whole < 0 ? std::string("none") : whole >= kEmberMs && whole <= kEmberMs + carried ? std::to_string(kEmberMs) : std::to_string(whole);
            }

            /// Every fingerprint the two scenarios use but the Imp's, once, each as prints.py writes it from the client data.
            static std::vector<SpellPrint> const& AllPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                    // 17788: 26 fields, fnv 1f059552
                    { 17788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 562949953421317 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77220: 49 fields, fnv 918c3c52
                    { 77220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1068289229 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 36311096629395716 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 84739: 26 fields, fnv c3c963f6
                    { 84739, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85509: 26 fields, fnv bc976202
                    { 85509, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85112: 49 fields, fnv 2800f9c2
                    { 85112, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719477762 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85421: 26 fields, fnv 260cf90c
                    { 85421, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 3110: 49 fields, fnv b0efd6fd
                    { 3110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 6353: 26 fields, fnv 0a86096e
                    { 6353, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1060756259 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47221: 26 fields, fnv e02c7ec5
                    { 47221, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 72057594037927936 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                return prints;
            }

            /// The fingerprints of `ids`, in AllPrints' order.
            static std::vector<SpellPrint> PrintsOf(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> out;
                for (SpellPrint const& print : AllPrints())
                {
                    for (uint32 id : ids)
                    {
                        if (id == print.spell)
                        {
                            out.push_back(print);
                        }
                    }
                }
                return out;
            }

            /// The prints every scenario has (the staging set, Precision and the crit aura), `more`, and the Imp's.
            static std::vector<SpellPrint> PrintsWith(std::initializer_list<uint32> more)
            {
                std::vector<SpellPrint> prints = PrintsOf({ 17788, kFieryApocalypse, kCataclysm, kPrecision, kCritAura });
                std::vector<SpellPrint> const extra = PrintsOf(more);
                prints.insert(prints.end(), extra.begin(), extra.end());
                AppendDemonPrints(prints, DEMON_IMP);
                return prints;
            }

            /// One damage log of a spell some unit dealt, as the log carries it.
            struct DamageLine
            {
                uint64 target;
                uint32 damage;
                uint32 absorb;
                uint32 resist;
                bool crit;
            };

            /// The damage logs of `spell` in step k's windows, in order, whoever dealt them (the Imp's Firebolt is no log
            /// of his: HitAmounts reads his).
            std::vector<DamageLine> DamageLogs(uint32 k, uint32 spell) const
            {
                std::vector<DamageLine> lines;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell)
                    {
                        lines.push_back({ log.target, log.damage, log.absorb, log.resist, (log.hitInfo & 0x2) != 0 });
                    }
                }
                return lines;
            }
        };

        /**
         * What the two scenarios share: a level 85 human warlock, and the reads of what a step's act kept (Kept, Holds).
         * The steps are waits whose acts are in ReadOwn, so that a step may last as long as its ticks need.
         */
        class WarlockLifeTapCursesScenario : public StagedWarlockScenario
        {
        public:
            WarlockLifeTapCursesScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }
        };

        /**
         * What the two scenarios share: a level 85 human warlock whose first talent is Demonic Embrace (18697), which names
         * the Demonology tree as his primary one and so teaches Master Demonologist (77219), Demonic Knowledge (84740) and
         * Summon Felguard (30146); no other talent. The warlock's Mastery passive (86478, aura 318 MASTERY, 8 points) comes
         * from the trainer (87498), which the stage does not reach, so the scenarios teach it: the mastery is its 8 points
         * and the rating he is given by call. Master Demonologist's effect 0 adds its coefficient (2.3, an ADD_FLAT_MODIFIER of op 8, all effects) a point
         * of mastery to every spell of the warlock's class mask 0x4000000, which the demons' Tamed Pet Passives hold (30147
         * and the guardians' 96101: one effect for the physical school and one for the magic schools, or for every school,
         * at 0 base points), so the amount of such a passive on a pet is its owner's mastery times 2.3, cut to a whole
         * percent. The reads are the done percent of a unit (the sum of its MOD_DAMAGE_PERCENT_DONE auras that name a
         * school of the mask asked), and the steps are waits whose acts are in ReadOwn. No pet number and no guid is printed.
         */
        class WarlockMasteryScenario : public StagedWarlockScenario
        {
        public:
            WarlockMasteryScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDemonicEmbraceTalent = 10994;  ///< Talent.dbc id of Demonic Embrace (spell 18697 at rank index 0), the first talent of the Demonology tree
            static constexpr uint32 kSummonFelguard = 30146;        ///< Summon Felguard: a 6 s cast
            static constexpr uint32 kSummonDoomguard = 18540;       ///< Summon Doomguard: instant, 10 minutes of cooldown
            static constexpr uint32 kBaneOfDoom = 603;
            static constexpr uint32 kGuardianPassive = 96101;       ///< the Tamed Pet Passive of the Doomguard family (19), one effect of misc 127
            static constexpr uint32 kDoomguardEntry = 11859;
            static constexpr uint32 kPrecision = 13843;             ///< +6% spell hit, put on him by call so that no hit can miss
            static constexpr uint32 kMasteryPassive = 86478;        ///< the warlock's Mastery: aura 318 MASTERY, bp 8; learned from the trainer (87498), which the stage does not reach
            static constexpr int64 kClassMasteryPoints = 8;         ///< 86478's base points: his mastery with no rating

            static constexpr float kMasteryCoefficient = 2.3f;      ///< Master Demonologist 77219, effect 0: the coefficient of its modifier a point of mastery (the 4.3.4 client data)
            static constexpr int32 kMasteryRating = 1793;           ///< 10.0 mastery points at level 85: gtCombatRatings holds 179.28 rating a point (src/tests/game/combat/MasteryAmountTest.cpp)

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDemonicEmbraceTalent, 0 } };
            }

            std::vector<uint32> Spells() const override
            {
                return { kSummonFelguard, kMasteryPassive };
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// The done percent of `unit` in the schools of `schoolMask`: the sum of its MOD_DAMAGE_PERCENT_DONE auras that
            /// name one of them; -1 for no unit.
            static int64 DonePercent(Unit const* unit, uint32 schoolMask)
            {
                return unit ? int64(unit->Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, schoolMask)) : -1;
            }

            /// His mastery in hundredths of a point, as PLAYER_MASTERY holds it.
            static int64 MasteryHundredths(Player const& p)
            {
                return int64(p.GetFloatValue(PLAYER_MASTERY) * 100.0f + 0.5f);
            }

            /// The done percent Master Demonologist gives a demon at his mastery now: its coefficient a point, cut to a whole
            /// percent as the aura's amount is.
            static int64 WantedPercent(Player const& p)
            {
                return int64(kMasteryCoefficient * p.GetFloatValue(PLAYER_MASTERY));
            }

            /// `values` joined by `/`.
            static std::string Slashed(std::vector<int64> const& values)
            {
                std::string out;
                for (size_t i = 0; i < values.size(); ++i)
                {
                    out += (i ? "/" : "") + std::to_string(values[i]);
                }
                return out;
            }

            /// The fingerprints of the spells his tree teaches, the one he casts and his Mastery passive: Demonic Embrace,
            /// Master Demonologist, Demonic Knowledge, Summon Felguard and Mastery.
            static std::vector<SpellPrint> TreePrints()
            {
                return {
                    // 18697: 26 fields, fnv 0281c27e
                    { 18697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77219: 72 fields, fnv 92134683
                    { 77219, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBonusCoefficient", 1075000115 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBonusCoefficient", 1075000115 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 230 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 84740: 26 fields, fnv d34ef956
                    { 84740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 36 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30146: 26 fields, fnv 3fecf82e
                    { 30146, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17252 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 86478: 26 fields, fnv d7de8265
                    { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * What the three scenarios share: a level 85 human warlock whose first talent is Demonic Embrace (18697), which names
         * the Demonology tree as his primary one (so the tree teaches Master Demonologist, Demonic Knowledge and Summon
         * Felguard, as in 1340), with Precision (13843, put on him by call, so that no hit can miss). The talents beyond the
         * first tier the staging reaches are put on him by call as the passive auras of their rank spells. Each scenario's
         * steps are waits whose acts are in ReadOwn.
         */
        class WarlockProcScenario : public StagedWarlockScenario
        {
        public:
            WarlockProcScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDemonicEmbraceTalent = 10994; ///< Talent.dbc id of Demonic Embrace (spell 18697 at rank index 0), the first talent of the Demonology tree
            static constexpr uint32 kPrecision = 13843;            ///< +6% hit, put on a unit by call so that no hit can miss
            static constexpr int32 kTenMinutesMs = 600000;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDemonicEmbraceTalent, 0 } };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.Auras().HasAura(kPrecision) ? "held" : "not held"));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// The charges of `unit`'s holder of `spell`; 0 when it holds none.
            static int64 ChargesOf(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// The time `unit`'s holder of `spell` has left, in milliseconds, to the nearest 100; -1 when it holds none.
            static int64 LeftOf(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? (int64(holder->GetAuraDuration()) + 50) / 100 * 100 : -1;
            }

            /// The aura of `spell` put on `unit` as PutAura puts it, but with `points` for its first effect in place of the
            /// spell's own, for `durationMs`, ready as a cast leaves it so that its effects run: a call with the points a
            /// cast would hand the engine. `caster` is the holder's caster; `unit` itself when NULL.
            static void PutAuraAt(Unit* unit, uint32 spell, int32 points, int32 durationMs, Unit* caster = NULL)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return;
                }
                SpellAuraHolder* holder = CreateSpellAuraHolder(info, unit, caster ? caster : unit);
                for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    SpellEffectEntry const* effect = info->GetSpellEffect(SpellEffectIndex(i));
                    if (effect && effect->Effect == SPELL_EFFECT_APPLY_AURA)
                    {
                        int32 amount = points;
                        holder->AddAura(CreateAura(info, SpellEffectIndex(i), &amount, holder, unit, caster), SpellEffectIndex(i));
                    }
                }
                if (unit->Auras().AddSpellAuraHolder(holder))
                {
                    holder->SetAuraMaxDuration(durationMs);
                    holder->SetAuraDuration(durationMs);
                    holder->SetState(SPELLAURAHOLDER_STATE_READY);
                }
            }

            /// The fingerprints of the staging set: Demonic Embrace, Master Demonologist, the Demonology passive and Summon
            /// Felguard, which his tree teaches, and Precision.
            static std::vector<SpellPrint> TreePrints()
            {
                return {
                    // 18697: 26 fields, fnv 0281c27e
                    { 18697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77219: 72 fields, fnv 92134683
                    { 77219, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBonusCoefficient", 1075000115 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBonusCoefficient", 1075000115 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 230 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 84740: 26 fields, fnv d34ef956
                    { 84740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 36 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30146: 26 fields, fnv 3fecf82e
                    { 30146, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17252 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * What the two scenarios share: a level 85 human warlock with Improved Life Tap (talent 11110, so that
         * Affliction is his primary tree, which teaches Unstable Affliction and brings Shadow Mastery, 87339), Precision
         * (13843, put on him by call, so that no hit can miss) and a crit aura (23434) at -100 put on him by call, so
         * that no tick or hit crits. His haste is none: Corruption lasts its 18 s and ticks every 3 s, Unstable
         * Affliction its 15 s and every 3 s. He holds no Fel Armor, which would heal him for part of what he deals, and
         * no Dark Intent. Each scenario's steps are waits whose acts are in ReadOwn, so that a step may last as long as
         * its cast or its channel needs; a read of a holder on the Camel is its time left, its whole duration and the
         * time to its next tick (PeriodicOf), and its age is the whole duration less the time left, which a refresh makes
         * young again.
         */
        class WarlockRefreshScenario : public StagedWarlockScenario
        {
        public:
            WarlockRefreshScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kShadowMastery = 87339;     ///< +30% Shadow damage done, which Affliction as his primary tree brings
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kDrainLife = 689;
            static constexpr uint32 kDrainSoul = 1120;
            static constexpr uint32 kEverlasting = 47203;       ///< Everlasting Affliction rank 3: a chance of 100 to refresh Corruption
            static constexpr uint32 kPandemic = 85100;          ///< Pandemic rank 2: a chance of 100 to refresh Unstable Affliction

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedLifeTap, 0 } };
            }

            /// The talent whose passive aura he is given when the spells he is taught leave him without it; 0 for none.
            virtual uint32 PassiveTalent() const { return 0; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his crit aura (" + U(kCritAura) + ") at " + std::to_string(points) +
                           " by call: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held") + "; Shadow Mastery (" + U(kShadowMastery) + "): " +
                           (p.Auras().HasAura(kShadowMastery) ? "held" : "not held"));
                if (uint32 const talent = PassiveTalent())
                {
                    bool const taught = p.Auras().HasAura(talent);
                    if (!taught)
                    {
                        PutAura(&p, talent);
                    }
                    m_rec.Note("his " + U(talent) + (taught ? " came with the spells he is taught" : " put on him by call") + ": " + HolderOf(&p, talent));
                }
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// A holder of the warlock's on the Camel as a read keeps it: whether it is held, its whole duration, its
            /// time left and the time to its next tick.
            struct Dot
            {
                bool held = false;
                int64 whole = 0;
                int64 left = 0;
                int64 timer = 0;
                int64 period = 0;

                /// The time since the holder was made or refreshed: its whole duration less its time left.
                int64 Age() const { return whole - left; }
            };

            /// `spell`'s holder on `camel`.
            static Dot ReadDot(Unit* camel, uint32 spell)
            {
                Dot dot;
                int32 period = 0, timer = 0, duration = 0, whole = 0;
                if (PeriodicOf(camel, spell, period, timer, duration, whole))
                {
                    dot.held = true;
                    dot.whole = whole;
                    dot.left = duration;
                    dot.timer = timer;
                    dot.period = period;
                }
                return dot;
            }

            /// The read of `spell`'s holder on `camel` kept in step k's reads under `prefix`, and noted.
            void KeepDot(St& st, uint32 k, std::string const& prefix, Unit* camel, uint32 spell)
            {
                Dot const dot = ReadDot(camel, spell);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads[prefix + ".held"] = dot.held ? 1 : 0;
                reads[prefix + ".whole"] = dot.whole;
                reads[prefix + ".left"] = dot.left;
                reads[prefix + ".timer"] = dot.timer;
                reads[prefix + ".period"] = dot.period;
                m_rec.Note(prefix + ": the Camel's " + U(spell) + (dot.held ? ", whole " + std::to_string(dot.whole) + " ms, left " +
                           std::to_string(dot.left) + " ms, " + std::to_string(dot.timer) + " ms to its next tick of " + std::to_string(dot.period)
                                                                  : std::string(" is not held")));
            }

            /// The read of `spell`'s holder kept in step k under `prefix`; a holder not held when none was kept.
            static Dot KeptDot(St const& st, uint32 k, char const* prefix)
            {
                std::string const key = prefix;
                Dot dot;
                dot.held = Kept(st, k, (key + ".held").c_str()) == 1;
                dot.whole = Kept(st, k, (key + ".whole").c_str());
                dot.left = Kept(st, k, (key + ".left").c_str());
                dot.timer = Kept(st, k, (key + ".timer").c_str());
                dot.period = Kept(st, k, (key + ".period").c_str());
                return dot;
            }

            /// `value` to the nearest 100 ms, the way the record prints a time.
            static int64 Round(int64 value)
            {
                return value >= 0 ? (value + 50) / 100 * 100 : -((-value + 50) / 100 * 100);
            }

            /// Whether a refresh at a damaging tick of Drain Soul shows in `dot`, read within a second of it: the holder is
            /// young (its age under a second) and its whole duration is `base` plus the time its next tick had when the
            /// refresh came, a time within one period that the time to that tick at the read names to within 900 ms (the
            /// read comes that long or less after the refresh).
            static bool Refreshed(Dot const& dot, int64 base)
            {
                int64 const carry = dot.whole - base;
                return dot.held && dot.Age() <= 1000 && carry > 0 && carry <= dot.period && carry - dot.timer >= 0 && carry - dot.timer <= 900;
            }

            /// The prints of every spell the two scenarios reach: the dots, the drains and the bolt, the two talents and the
            /// scripts' spells, Shadow Mastery, Improved Life Tap, Precision and the crit aura.
            static std::vector<SpellPrint> RefreshPrints()
            {
                return {
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 689: 49 fields, fnv 77210027
                    { 689, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040455827 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89653: 26 fields, fnv d429812f
                    { 89653, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1120: 49 fields, fnv 5d0fcd98
                    { 1120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 47203: 49 fields, fnv d133a6ed
                    { 47203, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 47422 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 141905719459842 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 47422: 26 fields, fnv c8898861
                    { 47422, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85100: 49 fields, fnv 3d781a84
                    { 85100, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719477762 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 2207618466816 }, { "eff1.EffectSpellClassMask.Flags2", 2560 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 92931: 26 fields, fnv c8898861
                    { 92931, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * What the two scenarios share: the Soul Shard spells' fingerprints and the reads of the shards. Each scenario
         * is a level 85 human warlock (StagedWarlockScenario) whose spell crit is taken to none by Increased Critical
         * Spell (23434) at -100, so no heal tick or hit crits.
         */
        class WarlockShardsScenario : public StagedWarlockScenario
        {
        public:
            WarlockShardsScenario(char const* name, int order) : StagedWarlockScenario(name, order, "shards") {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 79268: 72 fields, fnv eaefceaf
                    { 79268, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 20 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 101976: 49 fields, fnv 29512ecd
                    { 101976, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 20 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 101977: 26 fields, fnv ff3627c2
                    { 101977, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1120: 49 fields, fnv 5d0fcd98
                    { 1120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 79264: 26 fields, fnv a4190f4c
                    { 79264, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 58070: 26 fields, fnv 5e749bc5
                    { 58070, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 58068: 26 fields, fnv e2f36d6f
                    { 58068, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17877: 49 fields, fnv 57f634b6
                    { 17877, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 29341 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065822978 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1067030938 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 29341: 26 fields, fnv 7ffdbc53
                    { 29341, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 95810: 26 fields, fnv a4190f4c
                    { 95810, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            /// No cast crits: his spell crit goes to none by Increased Critical Spell (23434) at -100.
            int32 NonCritAuraPoints() const override { return -kCritAuraPoints; }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// The value of effect `index` of `spell` in the client's data; 0 when the store lacks the spell.
            static int32 DataValue(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? info->CalculateSimpleValue(index) : 0;
            }

            /// `amounts` ("1+1+1") with "none" for an empty one.
            static std::string OrNone(std::string const& amounts)
            {
                return amounts.empty() ? std::string("none") : amounts;
            }

            /// `shard` shards as the energize logs of `amounts` joined by `+` would show them: `count` logs of `shard`.
            static std::string Repeated(int32 shard, uint32 count)
            {
                std::string out;
                for (uint32 i = 0; i < count; ++i)
                {
                    out += (i ? "+" : "") + U(uint32(shard));
                }
                return out;
            }

            static constexpr uint32 kShardItem = 6265;      ///< the 3.3.5 Soul Shard item, which no 4.3.4 kill makes
        };

        /**
         * What the two scenarios share: a level 85 human warlock with Improved Life Tap (talent 11110, so that Affliction is
         * his primary tree, which brings Shadow Mastery, 87339), spell power 3000, his Soul Shards 3 by call and a crit aura
         * (23434) at -100 put on him by call, so that no hit or tick crits; no Fel Armor, which would heal him for part of
         * what he deals, no haste. The Soulburn: Seed of Corruption (86664), Soulburn (74434), Seed of Corruption (27243)
         * and Shadow Bolt (686) are taught to him. Three Camels (level 85), each holding Hit Me (100446) from its spawn so
         * that no cast at it can miss, whoever casts it (the detonation is cast by the seeded Camel): A ten yards ahead of
         * him, B and C eight yards to either side of A, so that both are inside the detonation's radius (15 yards, the
         * client's 27285 effect 0). Every step is a wait whose act is in ReadOwn, so that a step may last as long as its
         * cast and its flight need. A Seed of his lands about 2.4 s after its cast call (2 s and the flight of 10 yards at 28
         * yards a second), a Shadow Bolt about 3.5 s (its cast is 3 s at level 85: the client's 1.7 s is its base, which
         * lengthens with the caster's level; and the flight at 20 yards a second): at 3000 spell power one
         * Shadow Bolt takes more than the Seed's threshold (the aura's own amount, read at the landing), and the Seed's own
         * ticks (3 s apart from its landing) cannot take it alone before the Shadow Bolt lands, so the Shadow Bolt is the
         * hit that detonates the Seed whichever of the two lands first.
         */
        class WarlockSoulburnSeedScenario : public StagedWarlockScenario
        {
        public:
            WarlockSoulburnSeedScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kShadowMastery = 87339;     ///< +30% Shadow damage done, which Affliction as his primary tree brings
            static constexpr uint32 kSoulburn = 74434;          ///< Soulburn: 15 s, 1 Soul Shard, 45 s cooldown
            static constexpr uint32 kSoulburnSeed = 86664;      ///< Soulburn: Seed of Corruption, a spell he learns, its effect a dummy
            static constexpr uint32 kMark = 93313;              ///< Soulburn Dummy: the hidden self aura with no duration a Soulburned Seed puts on him
            static constexpr uint32 kSeed = 27243;              ///< Seed of Corruption: 18 s, 2 s cast, speed 28, effect 1 the threshold
            static constexpr uint32 kDetonation = 27285;        ///< the Seed's detonation: damage within 15 yards of the seeded unit
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kHitMe = 100446;            ///< +20% spell hit against its holder, which each Camel casts on itself
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kBesideYards = 8.0f;         ///< B and C stand this many yards to either side of A

            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kCamelC = 2;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedLifeTap, 0 } };
            }

            std::vector<uint32> Spells() const override
            {
                return { kSoulburn, kSoulburnSeed, kSeed, kShadowBolt };
            }

            int32 SpellPower() const override { return kSpellPower; }
            uint32 TargetAura() const override { return kHitMe; }

            /// B and C: eight yards to either side of A, the same distance ahead of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards }, { 0.0f, -kBesideYards } };
            }

            void AfterStage(Player& p) override
            {
                StageShards(p, 3);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("his shards " + U(Shards(p)) + " of " + U(p.GetMaxPower(POWER_SOUL_SHARDS)) + " set by call; his crit aura (" + U(kCritAura) +
                           ") at " + std::to_string(points) + " by call: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held") + "; Shadow Mastery (" +
                           U(kShadowMastery) + "): " + (p.Auras().HasAura(kShadowMastery) ? "held" : "not held") + "; he knows Soulburn: Seed of Corruption (" +
                           U(kSoulburnSeed) + "): " + (p.HasSpell(kSoulburnSeed) ? "yes" : "no"));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// 1 when `unit` holds the aura `spell` cast by `caster`, else 0.
            static int64 HoldsOwn(Unit const* unit, uint32 spell, ObjectGuid caster)
            {
                return unit && unit->Auras().GetSpellAuraHolder(spell, caster) ? 1 : 0;
            }

            /// The Seed's threshold on `camel`: the amount of the dummy aura of its second effect, the damage the unit may
            /// still take before the Seed detonates; -1 when it holds no Seed of his.
            static int64 ThresholdOn(Unit* camel, ObjectGuid caster)
            {
                SpellAuraHolder* holder = camel ? camel->Auras().GetSpellAuraHolder(kSeed, caster) : NULL;
                Aura* dummy = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                return dummy ? int64(dummy->GetModifier()->m_amount) : -1;
            }

            /// The time `spell`'s holder on `camel` has left, in ms; -1 when it holds none or its holder no periodic aura.
            static int64 LeftOn(Unit* camel, uint32 spell)
            {
                int32 period = 0, timer = 0, duration = 0, maxDuration = 0;
                return PeriodicOf(camel, spell, period, timer, duration, maxDuration) ? int64(duration) : -1;
            }

            /// The amount of the first damage log of `spell` in step k's windows; -1 when there is none.
            int64 FirstHit(uint32 k, uint32 spell) const
            {
                std::vector<std::string> const hits = HitAmounts(k, spell);
                return hits.empty() ? -1 : int64(std::atoll(hits[0].c_str()));
            }

            /// What the warlock holds and what the Camels hold of his, kept in step k's reads under `prefix`: his Soulburn
            /// and his mark, his shards, his Seed on A, his Corruption on A, B and C. Noted as yes or no.
            void KeepState(St& st, uint32 k, std::string const& prefix, Player* p)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                ObjectGuid const own = p->GetObjectGuid();
                Creature* const a = Get(st.targets[kCamelA]);
                Creature* const b = Get(st.targets[kCamelB]);
                Creature* const c = Get(st.targets[kCamelC]);
                reads[prefix + "soulburn"] = Holds(p, kSoulburn);
                reads[prefix + "mark"] = Holds(p, kMark);
                reads[prefix + "shards"] = int64(Shards(*p));
                reads[prefix + "seed"] = HoldsOwn(a, kSeed, own);
                reads[prefix + "cA"] = HoldsOwn(a, kCorruption, own);
                reads[prefix + "cB"] = HoldsOwn(b, kCorruption, own);
                reads[prefix + "cC"] = HoldsOwn(c, kCorruption, own);
                m_rec.Note(prefix + " his Soulburn (" + U(kSoulburn) + "): " + (reads[prefix + "soulburn"] ? "held" : "gone") + ", his mark (" + U(kMark) +
                           "): " + (reads[prefix + "mark"] ? "held" : "gone") + ", his shards " + U(uint32(reads[prefix + "shards"])) + ", his Seed on A: " +
                           (reads[prefix + "seed"] ? "held" : "not held") + ", his Corruption on A, B, C: " + U(uint32(reads[prefix + "cA"])) + "/" +
                           U(uint32(reads[prefix + "cB"])) + "/" + U(uint32(reads[prefix + "cC"])));
            }

            /// His cast of `spell` at `target` as the cast handler takes it (CastAsHandler), his mana set to its maximum first;
            /// the spell it answered.
            int64 Cast(Player* p, uint32 spell, Unit* target, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                return int64(CastAsHandler(p, spell, target, uint8(k + 1)));
            }

            /// The prints of every spell the two scenarios reach.
            static std::vector<SpellPrint> SeedPrints()
            {
                return {
                    // 74434: 49 fields, fnv c32df9e6
                    { 74434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 550292684800 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 332 }, { "eff1.EffectBasePoints", 89420 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 93312: 26 fields, fnv 4d8bc7ed
                    { 93312, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 93313: 26 fields, fnv 4d8bc7ed
                    { 93313, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 27243: 49 fields, fnv 9711ed91
                    { 27243, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050253722 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043314665 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 27285: 26 fields, fnv 05a2c036
                    { 27285, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1047180136 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 18 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 87388: 26 fields, fnv ff3627c2
                    { 87388, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 86664: 26 fields, fnv 3bd88710
                    { 86664, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 100446: 72 fields, fnv d831e1e8
                    { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
            }
        };

        /**
         * What the two scenarios share: a level 85 human warlock whose first talent is Demonic Embrace (18697), which
         * names the Demonology tree as his primary one (so the tree teaches Master Demonologist, Demonic Knowledge and
         * Summon Felguard, as in 1340), with Precision (13843, put on him by call, so that no hit can miss) and the reads
         * of what a step's act kept. Each scenario's steps are waits whose acts are in ReadOwn. A death in either is the
         * Camel's blow, dealt by the plain damage call a blow makes (UnitCombat::DealDamage), at a unit that is not the warlock,
         * so the scenario declares that something dies (Dies).
         */
        class WarlockSoulstoneRebirthScenario : public StagedWarlockScenario
        {
        public:
            WarlockSoulstoneRebirthScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDemonicEmbraceTalent = 10994; ///< Talent.dbc id of Demonic Embrace (spell 18697 at rank index 0), the first talent of the Demonology tree
            static constexpr uint32 kPrecision = 13843;            ///< +6% hit, put on a unit by call so that no hit can miss

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDemonicEmbraceTalent, 0 } };
            }

            bool Dies() const override { return true; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.Auras().HasAura(kPrecision) ? "held" : "not held"));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// The amount of `unit`'s aura of `spell` at effect `eff`; 0 when it holds none.
            static int64 AmountOf(Unit* unit, uint32 spell, SpellEffectIndex eff)
            {
                Aura const* aura = unit ? unit->Auras().GetAura(spell, eff) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }

            /// The charges of `unit`'s holder of `spell`; 0 when it holds none.
            static int64 ChargesOf(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// `amount` in thousandths of `whole`, to the nearest; -1 for no whole.
            static int64 Permille(int64 amount, int64 whole)
            {
                return whole > 0 ? (amount * 1000 + whole / 2) / whole : -1;
            }

            /// The Camel deals `victim` all its health as plain damage (UnitCombat::DealDamage, no spell: the call the blow of a
            /// step makes after its absorb and resist), and the victim's death follows from it.
            static void CamelStrikes(Creature* camel, Unit* victim)
            {
                camel->Combat().DealDamage(victim, victim->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
            }

            /// The fingerprints of the ids `ids`, in the table's own order.
            static std::vector<SpellPrint> Pick(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> picked;
                for (SpellPrint const& print : AllPrints())
                {
                    if (std::find(ids.begin(), ids.end(), print.spell) != ids.end())
                    {
                        picked.push_back(print);
                    }
                }
                return picked;
            }

            /// The fingerprints of the staging set: Demonic Embrace, Master Demonologist, the Demonology passive and Summon
            /// Felguard, which his tree teaches, and Precision.
            static std::vector<SpellPrint> StagingPrints()
            {
                return Pick({ 18697, 77219, 84740, 30146, kPrecision });
            }

        private:
            /// The fingerprints this file's scenarios print, each as prints.py writes it from the client data (the demons'
            /// are the fixture's).
            static std::vector<SpellPrint> const& AllPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                    // 18697: 26 fields, fnv 0281c27e
                    { 18697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77219: 72 fields, fnv 92134683
                    { 77219, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBonusCoefficient", 1075000115 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBonusCoefficient", 1075000115 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 230 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 84740: 26 fields, fnv d34ef956
                    { 84740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 36 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30146: 26 fields, fnv 3fecf82e
                    { 30146, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17252 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 688: 26 fields, fnv 58613417
                    { 688, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 416 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 88447: 26 fields, fnv 985bcbc0
                    { 88447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 88448: 26 fields, fnv f1b5d25e
                    { 88448, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 89140: 26 fields, fnv 5a90d8ae
                    { 89140, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 20707: 49 fields, fnv e4d51258
                    { 20707, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 6203 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 6203: 26 fields, fnv ece5df3e
                    { 6203, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 95750: 26 fields, fnv fe0d5280
                    { 95750, { { "eff0.present", 1 }, { "eff0.Effect", 18 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 121 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                return prints;
            }
        };

        /**
         * What the proof scenarios of the Destruction and haste live-check items share, on WarlockDestructionProcsScenario's
         * staged Destruction warlock (Bane, Fiery Apocalypse 10 and Cataclysm 25, 3000 spell power, Precision, no crit):
         * his cast of a spell as the cast handler takes it with his mana at its maximum (Cast), the cast time his client was
         * sent for step k (CastTime: the SMSG_SPELL_START's casttime), a wait at a Camel (WaitAt), the prints of the base and
         * of a scenario's own table put together (PrintsAnd), and a read printed as a number (Num).
         */
        class WarlockProofScenario : public WarlockDestructionProcsScenario
        {
        public:
            WarlockProofScenario(char const* name, int order, char const* ownCategory)
                : WarlockDestructionProcsScenario(name, order, ownCategory) {}

        protected:
            /// His cast of `spell` at `target` as the cast handler takes it (CastAsHandler), his mana set to its maximum
            /// first; the spell it answered.
            int64 Cast(Player* p, uint32 spell, Unit* target, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                return int64(CastAsHandler(p, spell, target, uint8(k + 1)));
            }

            /// His cast of `spellId` at the point (x, y, z) as the cast handler starts a ground cast: the spellbook check, then
            /// a spell whose targets hold the point alone, started (Spell::SpellStart). His mana is set to its maximum first.
            void CastAtPoint(Player* p, uint32 spellId, float x, float y, float z, uint8 castCount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                if (!info || !p->HasActiveSpell(spellId))
                {
                    m_rec.Note("his spellbook refuses " + U(spellId));
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                SpellCastTargets targets;
                targets.setDestination(x, y, z);
                Spell* spell = new Spell(p, info, false, p->GetObjectGuid(), NULL);
                spell->m_cast_count = castCount;
                spell->m_glyphIndex = 0;
                spell->SpellStart(&targets, NULL);
                char buf[160];
                snprintf(buf, sizeof(buf), "he casts %u at (%.2f, %.2f, %.2f), %.2f yards from him", spellId, x, y, z,
                         p->Where().DistanceTo(Geometry::Vector3(x, y, z)));
                m_rec.Note(buf);
            }

            /// The cast time, in milliseconds, of the SMSG_SPELL_START of step k's cast; 0 when none came.
            uint32 CastTime(uint32 k) const
            {
                return CastPathOf(k).castTime;
            }

            /// A wait of `ms` at the Camel of index `camel`.
            static Step WaitAt(uint32 ms, uint32 camel)
            {
                Step step = Wait(ms);
                step.target = camel;
                return step;
            }

            /// `base` and then `extra`, the spells `base` already holds left out of `extra`.
            static std::vector<SpellPrint> PrintsAnd(std::vector<SpellPrint> base, std::vector<SpellPrint> const& extra)
            {
                for (SpellPrint const& print : extra)
                {
                    bool held = false;
                    for (SpellPrint const& have : base)
                    {
                        held = held || have.spell == print.spell;
                    }
                    if (!held)
                    {
                        base.push_back(print);
                    }
                }
                return base;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// The charges of `unit`'s holder of `spell`; 0 when it holds none.
            static int64 ChargesOf(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// The time `unit`'s holder of `spell` has left, in milliseconds, to the nearest 100; -1 when it holds none.
            static int64 LeftOf(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? (int64(holder->GetAuraDuration()) + 50) / 100 * 100 : -1;
            }

            /// One damage log of his: the damage dealt, the crit flag, what was absorbed and what was resisted.
            struct HitLog
            {
                uint32 damage = 0;
                uint32 crit = 0;
                uint32 absorb = 0;
                uint32 resist = 0;
            };

            /// The damage logs of `spell` he dealt in step k's windows, in order, with the absorbed and resisted amounts that
            /// HitAmounts leaves out.
            std::vector<HitLog> HitLogs(uint32 k, uint32 spell) const
            {
                Trace::Roles const& roles = m_rec.Roles();
                std::vector<HitLog> hits;
                std::string const hit = "hit self.hit." + U(spell) + "=";
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &logs[i]->payload[0],
                                                                                 logs[i]->payload.size(), roles);
                        HitLog log;
                        if (fields.size() == 1 && fields[0].compare(0, hit.size(), hit) == 0 &&
                            sscanf(fields[0].c_str() + hit.size(), "%u/%u/%u/%u", &log.damage, &log.crit, &log.absorb, &log.resist) == 4)
                        {
                            hits.push_back(log);
                        }
                    }
                }
                return hits;
            }

            /// What `p`'s spell modifiers of `op` make of `base` for `spell` (SpellModMgr::ApplySpellMod, the call the engine's
            /// own steps make), rounded to a whole number.
            static int64 ModifiedBySpellMods(Player* p, uint32 spell, SpellModOp op, float base)
            {
                float value = base;
                if (SpellModMgr* mods = p->GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(std::lround(value));
            }

            /// `value` as a whole number text; `none` for a read that did not come (-2).
            static std::string Num(int64 value)
            {
                return value == -2 ? std::string("none") : std::to_string(value);
            }
        };

        /**
         * What the demon proof scenarios share (1408 to 1410 and 1412): a level 85 human warlock with no talents and Precision put on him by call,
         * demons made by their summon spells (SummonDemon) and ended (EndSummonedDemon), the pet set down two yards west of
         * the Camel (SetBeside), the prints every one of them has (PetBasics).
         */
        class WarlockPetProof : public WarlockDemonAbilitiesScenario
        {
        public:
            WarlockPetProof(char const* name, int order, char const* ownCategory)
                : WarlockDemonAbilitiesScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDenounce = 85509;          ///< aura 290 at -100 by the data: a unit that holds it causes no critical effect
            static constexpr float kBiteYards = 2.0f;           ///< the demon stands this many yards west of the Camel

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.Auras().HasAura(kPrecision) ? "held" : "not held"));
            }

            /// `base` and then `more`, the spells `base` already holds left out of `more`.
            static std::vector<SpellPrint> Merged(std::vector<SpellPrint> base, std::vector<SpellPrint> const& more)
            {
                for (SpellPrint const& print : more)
                {
                    bool held = false;
                    for (SpellPrint const& have : base)
                    {
                        held = held || have.spell == print.spell;
                    }
                    if (!held)
                    {
                        base.push_back(print);
                    }
                }
                return base;
            }

            /// The demon set down kBiteYards yards west of `camel`, facing it, its mana full.
            void SetBeside(Pet* pet, Creature* camel)
            {
                float const x = camel->Where().X() - kBiteYards;
                float const y = camel->Where().Y();
                pet->NearTeleportTo(x, y, Ground(x, y, camel->Where().Z()), 0.0f);
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
            }

            /// The prints every scenario here has: Precision and Denounce (which keeps a demon from crits).
            static std::vector<SpellPrint> PetBasics()
            {
                return {
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85509: 26 fields, fnv bc976202
                    { 85509, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            /// The distance of `a` from `b`, in yards.
            static float YardsBetween(Unit* a, Unit* b)
            {
                return a->Where().DistanceTo(Geometry::Vector3(b->Where().X(), b->Where().Y(), b->Where().Z()));
            }
        };
    }
}

#endif
