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

#ifndef MANGOS_HARNESS_SCENARIOS_MAGE_MAGESCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_MAGE_MAGESCENARIOHELPERS_H

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "Harness/RecordedScenario.h"
#include "Harness/SpellRecorder.h"
#include "Harness/QuestFixture.h"
#include "Harness/SpellScenario.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/Creature.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "dbscripts/ScriptMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "combat/HitInheritance.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "combat/SpellBonus.h"
#include "data/GameConfig.h"
#include "data/dbc/DBCStores.h"
#include "Opcodes.h"
#include "entities/Pet.h"
#include "entities/UpdateData.h"
#include "Harness/HarnessAI.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"
#include "maps/Map.h"
#include "maps/MapManager.h"
#include "maps/MapPhase.h"
#include "maps/CellImpl.h"
#include "maps/GridNotifiers.h"
#include "maps/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "session/handlers/entities/PetHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "spells/SpellCooldownMgr.h"
#include "entities/CharmInfo.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

/**
 * @file MageScenarioHelpers.h
 * @brief The base classes shared by several mage scenario files, kept once in namespace Harness::MageScenarios: the Arcane,
 * Fire, Fire passive, Frost and Frost pet staging bases and the Molten shields base.
 */

namespace Harness
{
    namespace MageScenarios
    {
        /**
         * What the Arcane proof scenarios share (1110-1114, 1119): the prints of the holders every staged mage carries that
         * can proc (Offensive State 79684, the Arcane Missiles! it casts and its aurastate, 71761 and its 71757), Precision
         * (13843) and the crit aura, and the reads the six scenarios make of their steps.
         */
        class MageArcaneProofScenario : public MageProcScenario
        {
        public:
            MageArcaneProofScenario(char const* name, int order, char const* ownCategory) : MageProcScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kOffensiveState = 79684;
            static constexpr uint32 kManaAdept = 76547;
            static constexpr uint32 kPrecision = 13843;
            static constexpr int64 kNone = -1;

            /// `own`, then the prints every staged Arcane mage needs: the holders on him that can proc and what they cast,
            /// Precision and the crit aura.
            static std::vector<SpellPrint> ArcanePrints(std::vector<SpellPrint> own)
            {
                const std::vector<SpellPrint> shared = {
                    // 79684: 26 fields, fnv 8068d7f8
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79683: 26 fields, fnv 0d0f7f9c
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79808: 26 fields, fnv 0d0f7f9c
                    { 79808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71761: 26 fields, fnv 6b2bec1a
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71757: 26 fields, fnv 73f2d232
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                own.insert(own.end(), shared.begin(), shared.end());
                return own;
            }

            /// `spells` taken off him by call, each noted.
            void TakeOff(Player& p, std::vector<uint32> const& spells)
            {
                for (uint32 spell : spells)
                {
                    const bool held = p.Auras().HasAura(spell);
                    p.Auras().RemoveAurasDueToSpell(spell);
                    m_rec.Note("his " + U(spell) + (held ? " taken off" : " was not on him"));
                }
            }

            /// A read ReadOwn kept for step k; kNone when it kept none of that name.
            static int64 Kept(St const& st, uint32 k, std::string const& name)
            {
                if (k >= st.seen.size())
                {
                    return kNone;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? kNone : i->second;
            }

            static std::string Num(int64 v)
            {
                return std::to_string(v);
            }

            /// `a` over `b`; -1 when either is 0.
            static double Ratio(uint32 a, uint32 b)
            {
                return a && b ? double(a) / double(b) : -1.0;
            }

            static std::string RatioText(double ratio)
            {
                if (ratio < 0.0)
                {
                    return "x?";
                }
                char buf[32];
                snprintf(buf, sizeof(buf), "x%.3f", ratio);
                return buf;
            }

            static bool Near(double ratio, double wanted, double slack)
            {
                return ratio >= 0.0 && std::fabs(ratio - wanted) <= slack;
            }

            /// The amounts joined by `+`; `none` for none.
            static std::string Plus(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// A cast result by name for the results these scenarios wait for, else as CastResultName gives it.
            static std::string ResultName(int32 result)
            {
                switch (result)
                {
                    case SPELL_FAILED_OUT_OF_RANGE: return "OUT_OF_RANGE";
                    case SPELL_FAILED_BAD_TARGETS:  return "BAD_TARGETS";
                    default:                        return CastResultName(result);
                }
            }

            /// Step k's damage log of its own spell when it was read and no crit; 0 otherwise.
            static uint32 Hit(St const& st, uint32 k)
            {
                return k < st.seen.size() && st.seen[k].logRead && !st.seen[k].crit ? st.seen[k].amount : 0;
            }

            /// The global cooldown his cast of `spell` started, read right after the cast: the duration his global cooldown
            /// manager keeps for the spell's category while one runs, 0 when none runs.
            static int64 GcdNow(Player* p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return kNone;
                }
                GlobalCooldownMgr& gcd = p->GetGlobalCooldownMgr();
                return gcd.HasGlobalCooldown(info) ? int64(gcd.GetGlobalCooldown(info)) : 0;
            }

            /// The amounts of the SMSG_PERIODICAURALOG entries of aura type `aura` sent about him for `spell` in step k's
            /// windows, in order.
            std::vector<uint32> PeriodicAmounts(uint32 k, uint32 spell, uint32 aura) const
            {
                Trace::Roles const& roles = m_rec.Roles();
                std::vector<uint32> amounts;
                for (std::string const& window : StepWindows(k))
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(window, SMSG_PERIODICAURALOG);
                    for (Recorder::Seen const* seen : logs)
                    {
                        Trace::PeriodicAuraLog log;
                        if (seen->payload.empty() || !Trace::ReadPeriodicAuraLog(&seen->payload[0], seen->payload.size(), log) ||
                            log.target != roles.self || log.spell != spell)
                        {
                            continue;
                        }
                        for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                        {
                            if (entry.aura == aura)
                            {
                                amounts.push_back(entry.amount);
                            }
                        }
                    }
                }
                return amounts;
            }
        };

        /**
         * What the two Fire proof scenarios share (988, 989): a Fire mage staged with Burning Soul 3, Improved Fire Blast 2
         * and Fire Power 3 (the eight points of the first two tiers; Burning Soul names the Fire tree, which teaches Fire
         * Specialization, +25% fire damage, and Pyroblast 11366) and kSpellPower spell power, 1197 with his intellect's.
         * Fire Specialization and Fire Power 3 multiply a fire spell's done damage by 1.25 x 1.03 = 1.2875. No spell of his
         * crits: each cast step puts Increased Critical Spell on him at -100 first, and it stays on him to the end.
         */
        class MageFireProofScenario : public MageProcScenario
        {
        public:
            MageFireProofScenario(char const* name, int order, char const* ownCategory) : MageProcScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;

            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 10531, 2 }, { 10523, 1 }, { 11434, 2 } }; }
            int32 SpellPower() const override { return kSpellPower; }
            int32 NonCritAuraPoints() const override { return -100; }

            /// The prints both scenarios need: the holders on him that can proc and what they cast, Precision and the crit
            /// aura; `own` are the scenario's spells.
            static std::vector<SpellPrint> ProofPrints(std::vector<SpellPrint> own)
            {
                const std::vector<SpellPrint> shared = {
                    // 79684: 26 fields, fnv 8068d7f8
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79683: 26 fields, fnv 0d0f7f9c
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71761: 26 fields, fnv 6b2bec1a
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71757: 26 fields, fnv 73f2d232
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                own.insert(own.end(), shared.begin(), shared.end());
                return own;
            }

            /// A read kept by ReadOwn for step k; -1 when the step kept none of that name.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -1;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -1 : i->second;
            }

        private:
            static constexpr int32 kSpellPower = 1000;
        };

        /**
         * What the Molten Shields scenarios share (981, 982): a staged Fire mage with kSpellPower spell power, 1197 with
         * his intellect's, and FireTalents(), the fifteen points Molten Shields' tier asks, row by row: Burning Soul 3,
         * Improved Fire Blast 2 and Master of Elements 2; Fire Power 3 and Blazing Speed 2; Blast Wave and Improved Scorch
         * 2. Blazing Speed (31643) holds a root dispel of 100 in its second effect and a snare dispel of 0 in its third,
         * which Molten Shields (11094) raises by 100. The steps are casts by him at himself and the Camel's blows: his
         * Frostfire Bolt (44614) at himself has no flight, so its slow (-40%, the snare mechanic) and its hit reach him at
         * once; without the glyph the bolt has no DoT. Blazing Speed's own proc (31642) answers the melee and ranged hits
         * he takes, and none comes. At each read the scenario notes whether he holds Frostfire Bolt and Blazing Speed, and
         * the amount of his Mage Ward (543).
         */
        class MageMoltenShieldsScenario : public MageProcScenario
        {
        public:
            MageMoltenShieldsScenario(char const* name, int order, char const* ownCategory)
                : MageProcScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kFrostfireBolt = 44614;
            static constexpr uint32 kBlazingSpeed = 31643;
            static constexpr uint32 kMageWard = 543;
            static constexpr int32 kSpellPower = 1000;

            /// The fifteen points before Molten Shields' tier, as (talent id, rank index).
            static std::vector<std::pair<uint32, uint32> > FireTalents()
            {
                return { { 10531, 2 }, { 10523, 1 }, { 10545, 1 }, { 11434, 2 }, { 10555, 1 }, { 10551, 0 }, { 10547, 1 } };
            }

            int32 SpellPower() const override { return kSpellPower; }
            bool TakesDamage() const override { return true; }

            /// `own` with the spells both scenarios reach: Frostfire Bolt and Blazing Speed, and the holders that can proc
            /// with what they cast: Blazing Speed's rank 2 (its trigger spell absent), Master of Elements' rank 2 and its
            /// mana, Offensive State and Arcane Missiles!, Deep Freeze Immunity State and its hit.
            static std::vector<SpellPrint> SharedPrints(std::vector<SpellPrint> own)
            {
                const std::vector<SpellPrint> shared = {
                    // 44614: 72 fields, fnv 0aade896
                    { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 31643: 72 fields, fnv b499aeb8
                    { 31643, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 108 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 31642: 26 fields, fnv bac9b262
                    { 31642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 18350, { { "absent", 1 } } },
                    // 29075: 26 fields, fnv d8954794
                    { 29075, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 29077: 26 fields, fnv a4e31d4d
                    { 29077, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79684: 26 fields, fnv 8068d7f8
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79683: 26 fields, fnv 0d0f7f9c
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71761: 26 fields, fnv 6b2bec1a
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71757: 26 fields, fnv 73f2d232
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                own.insert(own.end(), shared.begin(), shared.end());
                return own;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                Seen& seen = st.seen[k];
                Aura const* ward = p->Auras().GetAura(kMageWard, EFFECT_INDEX_0);
                if (!atRead)
                {
                    seen.reads["wardAtCast"] = ward ? ward->GetModifier()->m_amount : -1;
                    return;
                }
                seen.reads["slow"] = p->Auras().HasAura(kFrostfireBolt) ? 1 : 0;
                seen.reads["speed"] = p->Auras().HasAura(kBlazingSpeed) ? 1 : 0;
                seen.reads["ward"] = ward ? ward->GetModifier()->m_amount : -1;
                m_rec.Note("on him: " + U(kFrostfireBolt) + " " + HolderOf(p, kFrostfireBolt) + "; " + U(kBlazingSpeed) +
                           " " + HolderOf(p, kBlazingSpeed) + "; " + U(kMageWard) + " " + HolderOf(p, kMageWard) +
                           (ward ? ", amount " + std::to_string(ward->GetModifier()->m_amount) : std::string()));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 ReadAt(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }
        };

        /**
         * What 1018, 1019 and 1029 share: a staged Frost mage (Piercing Ice 3, Shatter 2, kSpellPower spell power, unless
         * the scenario stages its own talents) with a Water Elemental (510) built for him that keeps its pet AI unless the
         * scenario says otherwise (PetRunsAI), so it attacks on its own; each Camel holds Hit Me (100446), so neither his
         * casts nor the pet's miss; the mage's casts may not crit. The pet's stance is set as the client's stance buttons
         * send it (PetAction: CMSG_PET_ACTION to the pet action handler). The pet is ended at the last step's read, owner
         * guid first, as ScenariosControl.cpp's EndPet ends one.
         */
        class MageFrostPetScenario : public MageProcScenario
        {
        public:
            MageFrostPetScenario(char const* name, int order, char const* ownCategory)
                : MageProcScenario(name, order, ownCategory) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { 11157, 2 }, { 11158, 1 } };
            }
            int32 SpellPower() const override { return kSpellPower; }
            uint32 PetEntry() const override { return kWaterElemental; }
            bool PetRunsAI() const override { return true; }
            uint32 TargetAura() const override { return kHitMe; }
            int32 NonCritAuraPoints() const override { return -100; }

            /// The prints every Frost pet scenario reaches: the staging's passives, the crit aura, Hit Me and the pet's
            /// two spells.
            static std::vector<SpellPrint> FrostPetPrints()
            {
                return {
                    // 31707: 26 fields, fnv 675f7b45
                    { 31707, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 255 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 73 }, { "eff0.EffectRealPointsPerLevel", 1094189056 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 33395: 49 fields, fnv 3e2383a1
                    { 33395, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 73 }, { "eff0.EffectBonusCoefficient", 1022202216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1073741824 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 116: 72 fields, fnv e7ba11a7
                    { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 100446: 72 fields, fnv d831e1e8
                    { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 12953: 26 fields, fnv 5ddaf0d2
                    { 12953, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 12982: 49 fields, fnv 78c33ea5
                    { 12982, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 5506664021758583 }, { "eff0.EffectSpellClassMask.Flags2", 160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 76613: 49 fields, fnv a5f94991
                    { 76613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 4943714068337271 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 79684: 26 fields, fnv 8068d7f8
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79683: 26 fields, fnv 0d0f7f9c
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71761: 26 fields, fnv 6b2bec1a
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71757: 26 fields, fnv 73f2d232
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            /// The pet action as the 4.3.4 client sends it (CGPetInfo::SendPetAction): the pet's guid, the action word, an
            /// empty target guid and three zero floats, handed to the pet action handler (PetHandlers::HandlePetAction).
            void PetAction(Player* p, uint32 action)
            {
                Pet* pet = p->GetPet();
                if (!pet)
                {
                    m_rec.Note("he has no pet; no pet action sent");
                    return;
                }
                WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8 + 4 * 3);
                packet << pet->GetObjectGuid();
                packet << uint32(action);
                packet << ObjectGuid();
                packet << float(0.0f) << float(0.0f) << float(0.0f);
                PetHandlers::HandlePetAction(*SessionOf(*p), packet);
                m_rec.Note("the client's pet action " + Trace::Hex32(action) +
                           " handed to the pet action handler; the pet's stance " + StanceOf(pet));
            }

            /// The pet's stance by its charm info: `passive`, `defensive`, `aggressive`, `assist`, `stance<n>` for any
            /// other number, `none` without a pet or a charm info.
            static std::string StanceOf(Pet* pet)
            {
                CharmInfo* info = pet ? pet->GetCharmInfo() : NULL;
                if (!info)
                {
                    return "none";
                }
                switch (uint32(info->GetReactState()))
                {
                    case 0: return "passive";
                    case 1: return "defensive";
                    case 2: return "aggressive";
                    case 3: return "assist";
                    default: return "stance" + U(uint32(info->GetReactState()));
                }
            }

            /// The pet's victim among the Camels: `A` the first, `B` the second, `-` none, `other` any other unit.
            static std::string VictimOf(St const& st, Pet* pet)
            {
                Unit* victim = pet ? pet->getVictim() : NULL;
                if (!victim)
                {
                    return "-";
                }
                for (size_t camel = 0; camel < st.targets.size() && camel < 2; ++camel)
                {
                    if (victim->GetObjectGuid() == st.targets[camel])
                    {
                        return camel == 0 ? "A" : "B";
                    }
                }
                return "other";
            }

            /// The pet's damage logs of `spell` in step k's windows, in order: each one's amount and whether it crit.
            std::vector<std::pair<uint32, bool> > PetHits(uint32 k, uint32 spell, uint64 pet) const
            {
                std::vector<std::pair<uint32, bool> > hits;
                const std::vector<std::string> windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        Trace::SpellDamageLog log;
                        if (!logs[i]->payload.empty() &&
                            Trace::ReadSpellDamageLog(&logs[i]->payload[0], logs[i]->payload.size(), log) &&
                            log.spell == spell && log.attacker == pet)
                        {
                            hits.push_back(std::make_pair(log.damage, (log.hitInfo & 0x2) != 0));
                        }
                    }
                }
                return hits;
            }

            /// ScenariosControl.cpp's EndPet order: the owner guid cleared first, then the pet guid, the removal.
            void EndPet(Player* p)
            {
                Pet* pet = p->GetPet();
                if (!pet)
                {
                    return;
                }
                pet->SetOwnerGuid(ObjectGuid());
                p->SetPet(NULL);
                pet->Unsummon(PET_SAVE_NOT_IN_SLOT);
                m_rec.Note("his pet ended");
            }

            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -1;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -1 : i->second;
            }

            static constexpr uint32 kWaterElemental = 510;
            static constexpr uint32 kWaterbolt = 31707;
            static constexpr uint32 kFreeze = 33395;
            static constexpr uint32 kFrostbolt = 116;
            static constexpr uint32 kHitMe = 100446;
            static constexpr int32 kSpellPower = 1000;
            static constexpr uint32 kAssistButton = 0x06000003;
            static constexpr uint32 kDefensiveButton = 0x06000001;
            static constexpr uint32 kPassiveButton = 0x06000000;
        };

        /**
         * What the Frost proof scenarios (1020-1024, 1116, 1118) share: a staged Frost mage with kProofSpellPower spell
         * power, 1197 with his intellect's, who takes Precision (13843, +6% spell hit) before each cast, so none misses,
         * and the crit aura at kNoCritPoints, so none crits; the prints of the passives every staged Frost mage holds that
         * can proc and of what they cast; his cast at a point as the cast handler starts a ground cast; and the reads the
         * scenarios keep.
         */
        class MageFrostProofScenario : public MageProcScenario
        {
        public:
            MageFrostProofScenario(char const* name, int order, char const* ownCategory)
                : MageProcScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;
            static constexpr int64 kNone = -1;
            static constexpr int64 kAbsent = -999999;

            int32 SpellPower() const override { return kProofSpellPower; }
            uint32 CasterAura() const override { return kPrecision; }
            int32 NonCritAuraPoints() const override { return kNoCritPoints; }

            /// The prints every staged Frost mage needs: Frostburn, Offensive State and Deep Freeze Immunity State with
            /// what they cast, Precision and the crit aura; `own` are the scenario's spells and what they reach.
            static std::vector<SpellPrint> ProofPrints(std::vector<SpellPrint> own)
            {
                const std::vector<SpellPrint> shared = {
                    // 76613: 49 fields, fnv a5f94991
                    { 76613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 4943714068337271 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 79684: 26 fields, fnv 8068d7f8
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79683: 26 fields, fnv 0d0f7f9c
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71761: 26 fields, fnv 6b2bec1a
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71757: 26 fields, fnv 73f2d232
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                own.insert(own.end(), shared.begin(), shared.end());
                return own;
            }

            /// A read kept by ReadOwn for step k, kNone when the step kept none of that name.
            static int64 Kept(St const& st, uint32 k, std::string const& name)
            {
                if (k >= st.seen.size())
                {
                    return kNone;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? kNone : i->second;
            }

            /// A kept read as text: `none` for kNone and kAbsent.
            static std::string Shown(int64 v)
            {
                return v == kNone || v == kAbsent ? std::string("none") : std::to_string(v);
            }

            /// A cast step's damage as the record read it, or `none`.
            static std::string AmountText(St const& st, uint32 k)
            {
                return k < st.seen.size() && st.seen[k].logRead ? U(st.seen[k].amount) : std::string("none");
            }

            /// Whether cast step k logged a hit that is no crit in [low, high] (InBand).
            static bool HitInBand(St const& st, uint32 k, uint32 low, uint32 high)
            {
                return k < st.seen.size() && st.seen[k].logRead && !st.seen[k].crit && InBand(st.seen[k].amount, low, high);
            }

            /// The effect-`e` amount of the aura of `spell` on `unit`; kAbsent when it holds no such aura.
            static int64 EffectAmount(Unit* unit, uint32 spell, uint32 e)
            {
                Aura const* aura = unit ? unit->Auras().GetAura(spell, SpellEffectIndex(e)) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : kAbsent;
            }

            /// The seconds left of his cooldown of `spellId` (Player::GetSpellCooldownDelay), 0 when he holds none.
            static int64 SecondsLeft(Player* p, uint32 spellId)
            {
                return int64(p->GetSpellCooldownDelay(spellId));
            }

            /// Whether his cooldown map holds a key of `spellId`.
            static bool HasCooldownKey(Player* p, uint32 spellId)
            {
                auto const& cooldowns = p->GetSpellCooldownMgr().GetSpellCooldownMap();
                return cooldowns.find(spellId) != cooldowns.end();
            }

            /// `amounts` joined by `+`, `none` for none.
            static std::string Plus(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// What a cast step puts on him before its cast, for a cast that a step's own act makes: Precision when he does
            /// not hold it, by a triggered self-cast, the crit aura at kNoCritPoints, and his mana at its maximum.
            void ReadyToCast(Player* p)
            {
                if (!p->Auras().HasAura(kPrecision))
                {
                    p->CastSpell(p, kPrecision, true);
                }
                int32 points = kNoCritPoints;
                Aura const* critAura = p->Auras().GetAura(kCritAura, EFFECT_INDEX_0);
                if (!critAura || critAura->GetModifier()->m_amount != points)
                {
                    p->Auras().RemoveAurasDueToSpell(kCritAura);
                    p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
            }

            /// His cast of `spellId` at the point (x, y, z) as the cast handler starts a ground cast: the spellbook check,
            /// then a spell whose targets hold the point alone, started (Spell::SpellStart).
            void CastAtPoint(Player* p, uint32 spellId, float x, float y, float z, uint8 castCount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                if (!info || !p->HasActiveSpell(spellId))
                {
                    m_rec.Note("his spellbook refuses " + U(spellId));
                    return;
                }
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

            /// The amounts of his damage logs of `spell` at the Camel of index `camel` in the windows of steps `from` to
            /// `to` (0-based), in order; `crit` is set when any of them is a crit.
            std::vector<uint32> DamageOf(St const& st, uint32 spell, uint32 from, uint32 to, uint32 camel, bool& crit) const
            {
                const Trace::Roles roles = RolesAt(st, camel);
                std::vector<uint32> amounts;
                crit = false;
                for (uint32 k = from; k <= to && k < st.steps.size(); ++k)
                {
                    const std::vector<std::string> windows = StepWindows(k);
                    for (size_t w = 0; w < windows.size(); ++w)
                    {
                        std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                        for (size_t i = 0; i < logs.size(); ++i)
                        {
                            if (logs[i]->payload.empty())
                            {
                                continue;
                            }
                            std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG,
                                                                                     &logs[i]->payload[0],
                                                                                     logs[i]->payload.size(), roles);
                            uint32 logged = 0, amount = 0, crits = 0, absorbed = 0, resisted = 0;
                            if (fields.size() == 1 &&
                                sscanf(fields[0].c_str(), "hit self.hit.%u=%u/%u/%u/%u", &logged, &amount, &crits,
                                       &absorbed, &resisted) == 5 &&
                                logged == spell)
                            {
                                amounts.push_back(amount);
                                crit = crit || crits != 0;
                            }
                        }
                    }
                }
                return amounts;
            }

        private:
            static constexpr int32 kProofSpellPower = 1000;
            static constexpr int32 kNoCritPoints = -100;
        };

        /**
         * What the Fire passive scenarios share (985-987): a staged Fire mage with kSpellPower spell power, 1197 with his
         * intellect's, and FireTalents(), the 25 points the sixth tier asks, row by row: Burning Soul 3, Improved Fire
         * Blast 2 and Master of Elements 2; Fire Power 3, Blazing Speed 2 and Ignite 3; Blast Wave and Improved Scorch 2;
         * Molten Shields, Combustion and Firestarter; Molten Fury 2, Dragon's Breath and Improved Flamestrike 1. Burning
         * Soul names the Fire tree, which teaches Fire Specialization (+25% fire damage) and Pyroblast. Master of Elements
         * and Ignite proc on crits alone, and no cast of these scenarios crits: each cast puts Increased Critical Spell on
         * him at -100. Before each cast he takes Precision (13843, +6% spell hit), so no cast misses a level-85 Camel.
         */
        class MageFirePassiveScenario : public MageProcScenario
        {
        public:
            MageFirePassiveScenario(char const* name, int order, char const* ownCategory) : MageProcScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kFireBlast = 2136;
            static constexpr uint32 kBlastWave = 11113;
            static constexpr uint32 kCriticalMassDebuff = 22959;

            static std::vector<std::pair<uint32, uint32> > FireTalents()
            {
                return { { 10531, 2 }, { 10523, 1 }, { 10545, 1 }, { 11434, 2 }, { 10555, 1 }, { 10529, 2 }, { 10551, 0 }, { 10547, 1 },
                         { 10543, 0 }, { 10561, 0 }, { 11431, 0 }, { 10563, 1 }, { 10571, 0 }, { 10734, 0 } };
            }

            int32 SpellPower() const override { return kSpellPower; }
            uint32 CasterAura() const override { return kPrecision; }
            int32 NonCritAuraPoints() const override { return -100; }

            /// The prints every Fire passive scenario needs: the holders on him that can proc and what they cast, Precision
            /// and the crit aura; `own` are the scenario's casts and what they reach.
            static std::vector<SpellPrint> PassivePrints(std::vector<SpellPrint> own)
            {
                const std::vector<SpellPrint> shared = {
                    // 29075: 26 fields, fnv d8954794
                    { 29075, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 29077: 26 fields, fnv a4e31d4d
                    { 29077, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 12846: 26 fields, fnv 378f106d
                    { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 12654: 49 fields, fnv ac3e5e56
                    { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 31642: 26 fields, fnv bac9b262
                    { 31642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 18350, { { "absent", 1 } } },
                    // 31643: 72 fields, fnv b499aeb8
                    { 31643, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 108 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 79684: 26 fields, fnv 8068d7f8
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79683: 26 fields, fnv 0d0f7f9c
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71761: 26 fields, fnv 6b2bec1a
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71757: 26 fields, fnv 73f2d232
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                own.insert(own.end(), shared.begin(), shared.end());
                return own;
            }

            /// Critical Mass rank 3 (12873) and the debuff its proc casts (22959).
            static std::vector<SpellPrint> CriticalMassPrints()
            {
                return {
                    // 12873: 72 fields, fnv ab2c2f74
                    { 12873, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.EffectTriggerSpell", 22959 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.EffectSpellClassMask.Flags2", 128 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 562949953421312 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 22959: 26 fields, fnv dd0d850d
                    { 22959, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 179 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            /// A read kept by ReadOwn for step k, -1 when the step kept none of that name.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -1;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -1 : i->second;
            }

            /// A cast step's damage as the record read it, or `none`.
            static std::string AmountText(St const& st, uint32 k)
            {
                return k < st.seen.size() && st.seen[k].logRead ? U(st.seen[k].amount) : std::string("none");
            }

            /// Whether cast step k logged a hit in [low, high] (InBand).
            static bool HitInBand(St const& st, uint32 k, uint32 low, uint32 high)
            {
                return k < st.seen.size() && st.seen[k].logRead && !st.seen[k].crit && InBand(st.seen[k].amount, low, high);
            }

        private:
            static constexpr int32 kSpellPower = 1000;
            static constexpr uint32 kPrecision = 13843;
        };
    }
}

#endif
