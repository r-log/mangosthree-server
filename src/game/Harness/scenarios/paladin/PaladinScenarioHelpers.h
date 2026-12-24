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

#ifndef MANGOS_HARNESS_SCENARIOS_PALADIN_PALADINSCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_PALADIN_PALADINSCENARIOHELPERS_H

#include "Harness/StagedPaladinScenario.h"
#include "Opcodes.h"
#include "entities/unit/CharmInfo.h"
#include "entities/creature/Pet.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file PaladinScenarioHelpers.h
 * @brief What the paladin scenario files share, kept once here (in namespace PaladinScenarios): the base of the proof
 * scenarios, whose steps are waits and casts and whose acts are in ReadOwn, the reads of what an act kept, and the
 * fingerprints every staged paladin reaches.
 *
 * It names no spells/classes/paladin/ header and calls no Paladin:: leaf (the fixture builds on master as on the head);
 * a value a leaf reckons is typed in the scenario as a local helper quoting its source. Later PRs append below.
 */

namespace Harness
{
    namespace PaladinScenarios
    {
        /**
         * The prints every staged paladin reaches through the fixture: the four seals (Truth 31801, Righteousness
         * 20154, Justice 20164, Insight 20165) and what they trigger (Seal of Truth's Censure 31803 and 42463,
         * Righteousness' 25742, Justice's 20170, Insight's 20167), the five auras (465, 7294, 19746, 19891, 32223) and
         * the three overflow casts they make (63510, 63514, 63531), as prints.py writes them from the client data.
         * `extras` are the scenario's own spells, put after them; one the list already holds is printed once.
         */
        inline std::vector<SpellPrint> PaladinPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
        {
            std::vector<SpellPrint> prints =
            {
// 31801: 72 fields, fnv e1cbce91
{ 31801, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 240 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 31804 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 31803: 26 fields, fnv 2385f526
{ 31803, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBonusCoefficient", 1013276738 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 42463: 26 fields, fnv 36c4d654
{ 42463, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20154: 72 fields, fnv fb33f470
{ 20154, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 240 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8388608 }, { "eff1.EffectSpellClassMask.Flags2", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 20187 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 25742: 26 fields, fnv 96468cad
{ 25742, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20164: 26 fields, fnv 6de65eb7
{ 20164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 20170 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20170: 49 fields, fnv 22c40ba2
{ 20170, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 191 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20165: 49 fields, fnv 3aa8f9a9
{ 20165, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 20167 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 281478197968896 }, { "eff1.EffectSpellClassMask.Flags2", 280064 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20167: 49 fields, fnv 0efcacc3
{ 20167, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 465: 26 fields, fnv 175efa4f
{ 465, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 55 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 7294: 49 fields, fnv 73f12506
{ 7294, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 15 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1023879938 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 19746: 26 fields, fnv ef8067f0
{ 19746, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 149 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19891: 26 fields, fnv 17ff185a
{ 19891, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 143 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 52 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32223: 72 fields, fnv 283be67a
{ 32223, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 172 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 211 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 35 }, { "eff2.EffectAura", 210 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 23 }, { "eff2.EffectRadiusIndex_1", 23 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 63510: 49 fields, fnv f09e0f52
{ 63510, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 234 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectRadiusIndex_0", 10 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 65 }, { "eff2.EffectAura", 234 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.EffectRadiusIndex_0", 10 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 63514: 26 fields, fnv 580702ed
{ 63514, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 118 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 63531: 49 fields, fnv 28fd0e76
{ 63531, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 342 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            for (SpellPrint const& extra : extras)
            {
                bool held = false;
                for (SpellPrint const& print : prints)
                {
                    held = held || print.spell == extra.spell;
                }
                if (!held)
                {
                    prints.push_back(extra);
                }
            }
            return prints;
        }

        /**
         * What the paladin proof scenarios share: a level 85 human paladin with no talents (StagedPaladinScenario) and
         * the reads of what each step's act kept. Every ReadOwn marks its step `ran` (at the act) and `read` (at the
         * read); Kept reads a mark or a value, AllStepsRan checks the marks of every step.
         */
        class PaladinProofScenario : public StagedPaladinScenario
        {
        public:
            PaladinProofScenario(char const* name, int order, char const* ownCategory)
                : StagedPaladinScenario(name, order, ownCategory) {}

        protected:
            /// Marks step k `ran` at its act and `read` at its read; false for a step the scenario does not have.
            static bool Mark(St& st, uint32 k, bool atRead)
            {
                if (k >= st.seen.size())
                {
                    return false;
                }
                st.seen[k].reads[atRead ? "read" : "ran"] = 1;
                return true;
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

            /// Whether there are `steps` steps and every one of them ran and was read.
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

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// `yes` or `no`, as a trace prints a fact.
            static char const* Word(bool value) { return value ? "yes" : "no"; }

            /// A cast refusal's name, as the scenarios of the paladin read it; its number for any other.
            static std::string RefusalName(int32 result)
            {
                switch (result)
                {
                    case -1:                                return "none";
                    case SPELL_FAILED_CASTER_AURASTATE:     return "caster-aurastate";
                    case SPELL_FAILED_TARGET_AURASTATE:     return "target-aurastate";
                    case SPELL_FAILED_NOT_READY:            return "not-ready";
                    case SPELL_FAILED_NO_POWER:             return "no-power";
                    case SPELL_FAILED_OUT_OF_RANGE:         return "out-of-range";
                    default:                                return "result" + std::to_string(result);
                }
            }

            /// `values` joined by `/`, each as its decimal.
            static std::string Slashed(std::vector<int64> const& values)
            {
                std::string text;
                for (int64 value : values)
                {
                    text += (text.empty() ? "" : "/") + std::to_string(value);
                }
                return text;
            }

            /// One damage log of a spell he dealt, as the combat log writes it: `damage` the amount dealt, `crit` the
            /// hit's crit flag, `absorb` the part the victim's absorbs took and `resist` the part resisted.
            struct HitLog
            {
                uint32 damage = 0;
                bool crit = false;
                uint32 absorb = 0;
                uint32 resist = 0;
            };

            /// The damage logs of `spell` he dealt in step k's windows, in order, each with its absorbed and resisted
            /// part (HitAmounts keeps the damage and the crit flag alone).
            std::vector<HitLog> HitLogs(uint32 k, uint32 spell) const
            {
                Trace::Roles const& roles = m_rec.Roles();
                std::vector<HitLog> hits;
                std::string const hit = "hit self.hit." + U(spell) + "=";
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* log : m_rec.SeenIn(window, SMSG_SPELLNONMELEEDAMAGELOG))
                    {
                        if (log->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> const fields = Trace::CombatLogFields(
                            SMSG_SPELLNONMELEEDAMAGELOG, &log->payload[0], log->payload.size(), roles);
                        uint32 amount = 0, crit = 0, absorbed = 0, resisted = 0;
                        if (fields.size() == 1 && fields[0].compare(0, hit.size(), hit) == 0 &&
                            sscanf(fields[0].c_str() + hit.size(), "%u/%u/%u/%u", &amount, &crit, &absorbed,
                                   &resisted) == 4)
                        {
                            HitLog entry;
                            entry.damage = amount;
                            entry.crit = crit != 0;
                            entry.absorb = absorbed;
                            entry.resist = resisted;
                            hits.push_back(entry);
                        }
                    }
                }
                return hits;
            }
        };

        /**
         * What the seal scenarios (2015 to 2020) share on top of the proof base: the rolls of an attack and of the
         * spells a seal casts for it made certain (ArmSealRolls), a white swing forced to a plain hit (WhiteHit), a
         * unit's stacks of a spell of his on a target (StacksOf), a spell made ready again with his mana full
         * (ReadyCast) and every seal taken off him (SealsOff). Every armed answer is a hit and no crit, so a roll
         * made more often than the margin arms leaves the rest to the engine's own draw, which a scenario never
         * judges.
         */
        class PaladinSealScenario : public PaladinProofScenario
        {
        public:
            PaladinSealScenario(char const* name, int order, char const* ownCategory)
                : PaladinProofScenario(name, order, ownCategory) {}

        protected:
            /// Censure (Seal of Truth's damage over time), Judgement and Judgement's own hit.
            static constexpr uint32 kCensure = 31803;
            static constexpr uint32 kJudgement = 20271;

            /// How many sets of rolls ArmSealRolls arms: a cast's own hit, block and crit rolls and those of each
            /// spell the seal casts for it (Censure and the extra hit of Truth, the strikes of Justice and
            /// Righteousness), the magic hit, resist and partial-resist rolls of the strike of Justice and the ticks'
            /// crits.
            static constexpr uint32 kRollSets = 8;

            /// A plain hit armed for each roll the next kRollSets casts and swings of his make, whatever was armed
            /// before dropped, in both kinds. A melee-class spell (Censure 31803, the extra hit 42463, Righteousness'
            /// strike 25742, Judgement and its hits, Crusader Strike, Templar's Verdict, Hammer of Wrath) asks the
            /// hit, block and crit rolls of a special attack (UnitCombat::MeleeSpellHitResult, IsSpellBlocked,
            /// IsSpellCrit); a magic-class spell (Justice's strike 20170, Exorcism, Holy Wrath, Consecration's tick)
            /// the magic hit, resist and partial-resist rolls; Insight's proc 20167 has no damage class and rolls none.
            /// Both kinds are armed because the kinds overlap: a magic-class spell also asks the melee crit roll
            /// (IsSpellCrit takes it for every damage class but none), and every non-physical hit, whatever its class,
            /// asks the partial-resist roll (CalculateDamageAbsorbAndResist). An answer no roll takes stays armed for a
            /// cast with a cast time or a flight (Exorcism, Hammer of Wrath) and for a tick, and is dropped by the next
            /// arming, by DropForced and by the scenario's Own.
            static void ArmSealRolls(Player& p)
            {
                ForceCleanHit(p);
                for (uint32 set = 1; set < kRollSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                for (uint32 set = 0; set < kRollSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
            }

            /// The next melee-class cast of `p`: whatever was armed is dropped, then one hit roll with `hit`, one block
            /// roll (Block when `blocked`, else Hit) and one crit roll that fails.
            static void ArmStrike(Player& p, Combat::ForcedOutcome hit, bool blocked = false)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, hit);
                Force(p, Combat::ForcedRoll::SpecialBlock,
                      blocked ? Combat::ForcedOutcome::Block : Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
            }

            /// True when the seam answered a roll of kind `roll` by `attacker` since the log position `from`
            /// (ForcedOutcomes::LogSize() before the act).
            static bool TookRoll(Unit const& attacker, size_t from, Combat::ForcedRoll roll)
            {
                uint64 const mine = attacker.GetObjectGuid().GetRawValue();
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(from))
                {
                    if (ask.attacker == mine && ask.roll == roll && ask.answered)
                    {
                        return true;
                    }
                }
                return false;
            }

            /// The white swings `attacker` made since packet `from` of `log` (Recorder::Packets().size() before the
            /// act): one for each SMSG_ATTACKERSTATEUPDATE that names it as the attacker.
            static uint32 SwingsSince(Recorder const& log, size_t from, Unit const& attacker)
            {
                std::vector<Recorder::Seen> const& packets = log.Packets();
                uint32 swings = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    if (packets[i].opcode != SMSG_ATTACKERSTATEUPDATE)
                    {
                        continue;
                    }
                    // The hit info word, then the attacker's packed guid.
                    size_t pos = 4;
                    uint64 guid = 0;
                    if (PackedGuidAt(packets[i].payload, pos, guid) && guid == attacker.GetObjectGuid().GetRawValue())
                    {
                        ++swings;
                    }
                }
                return swings;
            }

            /// The casts of `spell` by `caster` that went off since packet `from` of `log`: one for each SMSG_SPELL_GO.
            /// A spell that something else triggers sends none when it has no visual and no speed
            /// (Spell::IsNeedSendToClient): count its hits (HitsSince) or its auras (AurasSince).
            static uint32 CastsSince(Recorder const& log, size_t from, Unit const& caster, uint32 spell)
            {
                std::vector<Recorder::Seen> const& packets = log.Packets();
                uint32 casts = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    if (packets[i].opcode != SMSG_SPELL_GO)
                    {
                        continue;
                    }
                    // The item-or-caster guid, the caster's, the cast count, then the spell word
                    // (BuildSpellGoPacket; Trace::DecodeSpellCast reads the same head).
                    std::vector<uint8> const& payload = packets[i].payload;
                    size_t pos = 0;
                    uint64 source = 0;
                    uint64 by = 0;
                    if (!PackedGuidAt(payload, pos, source) || !PackedGuidAt(payload, pos, by) ||
                        pos + 5 > payload.size() || by != caster.GetObjectGuid().GetRawValue())
                    {
                        continue;
                    }
                    ++pos;
                    uint32 const id = uint32(payload[pos]) | (uint32(payload[pos + 1]) << 8) |
                                      (uint32(payload[pos + 2]) << 16) | (uint32(payload[pos + 3]) << 24);
                    casts += id == spell ? 1u : 0u;
                }
                return casts;
            }

            /// The hits of `spell` he dealt since packet `from` of `log`: one for each SMSG_SPELLNONMELEEDAMAGELOG.
            static uint32 HitsSince(Recorder const& log, size_t from, uint32 spell)
            {
                return RecordsSince(log, from, SMSG_SPELLNONMELEEDAMAGELOG, &Trace::DecodeSpellDamageLog,
                                    " attacker=self spell=" + std::to_string(spell) + " ");
            }

            /// The times the aura of `spell` was put on a unit, or renewed on it, since packet `from` of `log`: one for
            /// each SMSG_AURA_UPDATE that names it.
            static uint32 AurasSince(Recorder const& log, size_t from, uint32 spell)
            {
                return RecordsSince(log, from, SMSG_AURA_UPDATE, &Trace::DecodeAuraUpdate,
                                    " spell=" + std::to_string(spell) + " ");
            }

            /// `lands` armed `times` times for the chance rolls of the aura `aura` of `owner` (events that a script
            /// refuses roll too).
            static void ForceProcs(Unit const& owner, uint32 aura, bool lands, uint32 times = 6)
            {
                for (uint32 n = 0; n < times; ++n)
                {
                    ForceProc(owner, aura, lands);
                }
            }

            /// One white swing of his main hand at `camel`, its outcome forced to a plain hit and the rolls of what the
            /// swing starts armed (ArmSealRolls), his own attack stopped after it (StrikeAt).
            static void WhiteHit(Player& p, Creature& camel)
            {
                ArmSealRolls(p);
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                StrikeAt(p, &camel);
            }

            /// The stacks of `caster`'s holder of `spell` on `target`; 0 when it holds none.
            static uint32 StacksOf(Unit const& caster, Unit const& target, uint32 spell)
            {
                SpellAuraHolder const* holder = target.Auras().GetSpellAuraHolder(spell, caster.GetObjectGuid());
                return holder ? holder->GetStackAmount() : 0;
            }

            /// His cooldown of `spell`, its category's and the global cooldown off, his mana full: a cast of it in this
            /// act is taken by the cooldowns (every one is stored on a clock the stepped harness never runs out).
            static void ReadyCast(Player& p, uint32 spell)
            {
                ReadyAgain(p, spell);
                SetMana(p, p.GetMaxPower(POWER_MANA));
            }

            /// Every seal off him.
            static void SealsOff(Player& p)
            {
                for (uint32 seal : { kSealOfTruth, kSealOfRighteousness, kSealOfJustice, kSealOfInsight })
                {
                    p.Auras().RemoveAurasDueToSpell(seal);
                }
            }

        private:
            /// The packets of `opcode` since packet `from` of `log` whose fields, as `decode` writes them, hold `text`.
            static uint32 RecordsSince(Recorder const& log, size_t from, uint16 opcode,
                                       bool (*decode)(uint8 const*, size_t, Trace::Roles const&, std::string&),
                                       std::string const& text)
            {
                std::vector<Recorder::Seen> const& packets = log.Packets();
                uint32 found = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    std::string fields;
                    if (packets[i].opcode == opcode && !packets[i].payload.empty() &&
                        decode(&packets[i].payload[0], packets[i].payload.size(), log.Roles(), fields) &&
                        fields.find(text) != std::string::npos)
                    {
                        ++found;
                    }
                }
                return found;
            }

            /// A packed guid at `pos` of `payload` (a mask byte, then a byte for each bit set), `pos` moved past it;
            /// false when it does not fit.
            static bool PackedGuidAt(std::vector<uint8> const& payload, size_t& pos, uint64& guid)
            {
                if (pos >= payload.size())
                {
                    return false;
                }
                uint8 const mask = payload[pos++];
                guid = 0;
                for (uint32 bit = 0; bit < 8; ++bit)
                {
                    if ((mask >> bit) & 1u)
                    {
                        if (pos >= payload.size())
                        {
                            return false;
                        }
                        guid |= uint64(payload[pos++]) << (bit * 8);
                    }
                }
                return true;
            }
        };

        // What the Retribution scenarios of the waves 3 and 4 share. Each helper is over public engine calls that exist
        // on master, so every scenario builds on its wave's base; later PRs append below, in stack order.

        /**
         * The Retribution tab's filler talents, as the rank spells PaladinTalents reads (Talent.dbc, tab 855), in tier
         * order: the highest rank of each talent, five points a tier, so that a talent of the tier above can be learned
         * after them (Player::LearnTalent wants five points in the tree for each tier before it). The first is a tier-0
         * talent, which names Retribution his primary tree and teaches the tree's primary spells and its mastery Hand
         * of Light (76672). A scenario lists these first, then its own ranks:
         *  - tier 0: Crusade rank 3 (31868, talent 10651, 3 points), Improved Judgement rank 2 (87175, talent 11612, 2
         *    points: Long Arm of the Law's prerequisite);
         *  - tier 1: Guardian's Favor rank 2 (20175, talent 12153, 2 points), Rule of Law rank 3 (87461, talent 11269,
         *    3 points).
         * Eye for an Eye (tier 0), Pursuit of Justice (tier 1) and every talent of tier 2 and above are left out: the
         * scenario of each names its own. Crusade's rank holds a proc (flag 2, the kill; its trigger 94686): a scenario
         * that stages the path prints both.
         */
        inline std::vector<uint32> RetPath()
        {
            return { 31868, 87175, 20175, 87461 };
        }

        /// The Paladin Mastery passive (86474, aura 318, 8 points) a Retribution scenario lists among its spells: his
        /// mastery is 0 whatever his rating until he holds it.
        inline std::vector<uint32> RetMasteryKit()
        {
            return { 86474 };
        }

        /// The Protection tab's filler talents (Talent.dbc, tab 839), as the rank spells PaladinTalents reads: the
        /// highest rank of each, 25 points in tier order, so that a talent of any tier up to 5 can follow (the points
        /// before each tier are 7, 12, 20, 21 and 25). The first, a tier-0 talent, names Protection his primary tree.
        /// Each one was checked against the client data (tab, tier, ranks, prerequisites):
        ///  - tier 0: Divinity 63648 (3 points), Seals of the Pure 20225 (2), Eternal Glory 87164 (2);
        ///  - tier 1: Toughness 20145 (3), Improved Hammer of Justice 20488 (2);
        ///  - tier 2: Hammer of the Righteous 53595 (1), Sanctuary 84629 (3), Wrath of the Lightbringer 84636 (2),
        ///    Hallowed Ground 84633 (2);
        ///  - tier 3: Shield of the Righteous 53600 (1; needs all 3 points of Sanctuary);
        ///  - tier 4: Holy Shield 20925 (1; needs Shield of the Righteous), Guarded by the Light 85646 (2), Divine
        ///    Guardian 70940 (1).
        /// Left out, for the scenario that tests it to append: Judgements of the Just 53696 (tier 1), Reckoning 20179
        /// (3), Grand Crusader 85043 (3; needs Hammer of the Righteous), Vindication 26016 (4), Sacred Duty 53710 (5;
        /// needs Holy Shield), Shield of the Templar 84854 (5) and Ardent Defender 31850 (6; needs 30 points).
        inline std::vector<uint32> ProtPath()
        {
            return { 63648, 20225, 87164, 20145, 20488, 53595, 84629, 84636, 84633, 53600, 20925, 85646, 70940 };
        }

        /// The Paladin Mastery passive (86474, aura 318) and Divine Bulwark (76671) a Protection scenario lists among
        /// its spells: 76671 before 86474, because the mastery update writes the amount of a holder that stands
        /// already; his mastery is 0 whatever his rating until he holds both (and a tier-0 talent of ProtPath names
        /// Protection his primary tree).
        inline std::vector<uint32> ProtMasteryKit()
        {
            return { 76671, 86474 };
        }

        /// `a` and then `b`, the spells of `b` that `a` holds left out.
        inline std::vector<uint32> Appended(std::vector<uint32> a, std::vector<uint32> const& b)
        {
            for (uint32 spell : b)
            {
                if (std::find(a.begin(), a.end(), spell) == a.end())
                {
                    a.push_back(spell);
                }
            }
            return a;
        }

        /// His mastery points (PLAYER_MASTERY) in hundredths, rounded: 800 at the 8 points the passive gives, 1358 with
        /// 1000 mastery rating at level 85 (179.28 rating a point).
        inline int64 MasteryPoints(Unit const& unit)
        {
            return int64(std::lround(unit.GetFloatValue(PLAYER_MASTERY) * 100.0f));
        }

        /// The creature absorb AbsorbOnCamel casts: Shield of Bones (91629), one effect, an absorb of 100000 of every
        /// school (aura 69, misc 127), 10 s, instant. Its client fingerprint goes in the scenario's prints.
        constexpr uint32 kAbsorbOnCamelSpell = 91629;
        constexpr int32 kAbsorbOnCamelAmount = 100000;

        /// `camel` casts the absorb of kAbsorbOnCamelSpell at itself, triggered; true when its holder is on it
        /// afterwards. It takes every hit of the next casts whole until it is gone (AbsorbOffCamel).
        inline bool AbsorbOnCamel(Creature& camel)
        {
            camel.Auras().RemoveAurasDueToSpell(kAbsorbOnCamelSpell);
            camel.CastSpell(&camel, kAbsorbOnCamelSpell, true);
            return camel.Auras().HasAura(kAbsorbOnCamelSpell);
        }

        /// The absorb of AbsorbOnCamel taken off `camel`.
        inline void AbsorbOffCamel(Creature& camel)
        {
            camel.Auras().RemoveAurasDueToSpell(kAbsorbOnCamelSpell);
        }

        /// `camel` moved by call (Unit::NearTeleportTo: a creature lands at once) to a point `yards` ahead of the
        /// paladin `p` on his line, at the height `ground` (the scenario's Ground of that point); the distance between
        /// their centres afterwards, in yards: their positions alone, no combat reach. A player is never moved this
        /// way (his teleport lands on the client's acknowledgement); a Camel is.
        inline float CamelAt(Player const& p, Creature& camel, float yards, float ground)
        {
            camel.NearTeleportTo(p.Where().X() + yards, p.Where().Y(), ground, camel.Where().Facing());
            return (camel.Where().Pos() - p.Where().Pos()).length();
        }

        /// A pack of `n` Camels out of the `camels` the scenario spawned, all within reach of an area spell: the first
        /// `n` made his foes (attackable and selectable, their health full, their armor off, held in combat with him),
        /// every other one made unattackable, which the area fill of a spell takes no unit for. The Camels are the
        /// scenario's to place (its first target and its extra targets, all within `yards` of him); the answer is how
        /// many of the `n` stand within `yards` of him, centre to centre, so that a scenario judges the pack it made.
        inline uint32 CamelPack(Player& p, std::vector<Creature*> const& camels, uint32 n, float yards)
        {
            uint32 within = 0;
            for (size_t i = 0; i < camels.size(); ++i)
            {
                Creature* camel = camels[i];
                if (!camel)
                {
                    continue;
                }
                if (i >= n)
                {
                    camel->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    continue;
                }
                camel->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                camel->SetHealth(camel->GetMaxHealth());
                StagedMeleeServices::NoArmor(*camel);
                StagedMeleeServices::HoldInCombat(p, *camel);
                within += camel->Where().DistanceTo(p.Where()) <= yards ? 1u : 0u;
            }
            return within;
        }

        /// The unit `p` has selected made `camel`, by call (Player::SetSelectionGuid: his selection and his target
        /// field); true when the selection reads back as the Camel. Nothing is attacked: a spell that reads the
        /// paladin's victim first and his selection second (the guardian forms' summon,
        /// spells/pipeline/SpellTargeting.cpp) finds the Camel by the selection alone.
        inline bool SelectCamel(Player& p, Creature const& camel)
        {
            p.SetSelectionGuid(camel.GetObjectGuid());
            return p.GetSelectionGuid() == camel.GetObjectGuid();
        }

        /// What a scenario reads of the guardian of one entry a paladin has: the guardian (NULL for none), its distance
        /// from him in yards, centre to centre, the bearing it stands at in radians off the way he faces (0 straight
        /// ahead, positive to his left, pi behind him) and its stance (a ReactStates value). 0, 0 and -1 for none.
        struct GuardianRead
        {
            Pet* guardian = NULL;
            float distance = 0.0f;
            float bearing = 0.0f;
            int reactState = -1;
        };

        /// The guardian of `entry` the paladin `p` has (Unit::FindGuardianWithEntry), with its distance, bearing and
        /// stance.
        inline GuardianRead GuardianOf(Player& p, uint32 entry)
        {
            GuardianRead read;
            read.guardian = p.FindGuardianWithEntry(entry);
            if (!read.guardian)
            {
                return read;
            }
            read.distance = (read.guardian->Where().Pos() - p.Where().Pos()).length();
            read.bearing = p.Where().RelativeBearingTo(read.guardian->Where());
            if (CharmInfo* charm = read.guardian->GetCharmInfo())
            {
                read.reactState = int(charm->GetReactState());
            }
            return read;
        }

        /// Every guardian of `entry` the paladin `p` has, ended by call (Pet::Unsummon in its delete mode, as the
        /// summon spell ends the guardian a second cast replaces); how many.
        inline uint32 EndGuardiansOf(Player& p, uint32 entry)
        {
            uint32 ended = 0;
            while (ended < 400)
            {
                Pet* guardian = p.FindGuardianWithEntry(entry);
                if (!guardian)
                {
                    break;
                }
                guardian->Unsummon(PET_SAVE_AS_DELETED, &p);
                ++ended;
            }
            return ended;
        }

        /// The nearest and farthest a guardian stands from the paladin that is said to stand in front of him, and the
        /// bearing it may stand at off the way he faces: the summon's own two yards (the radius of its first effect,
        /// which ClosePointNear never goes under) with the two units' placement extents on top of them, four yards at
        /// the farthest in the retail 4.3.4 sniff (build 15595, 2012-05-28), and under 45 degrees either way (a Camel
        /// three yards ahead turns the point aside by about 22 degrees; the point in front of the Camel, which faces
        /// him, stands about 1.2 yards from him at about 50 degrees).
        constexpr float kGuardianFrontNear = 2.0f;
        constexpr float kGuardianFrontFar = 4.5f;
        constexpr float kGuardianFrontBearing = 0.7853982f;

        /// Where a guardian read stands, as a trace prints it: `none` for no guardian, `front` for one that stands
        /// between kGuardianFrontNear and kGuardianFrontFar yards from the paladin and under kGuardianFrontBearing
        /// either way off the way he faces, else `other`.
        inline char const* GuardianPlace(GuardianRead const& read)
        {
            if (!read.guardian)
            {
                return "none";
            }
            bool const ahead = std::fabs(read.bearing) < kGuardianFrontBearing;
            bool const inReach = read.distance >= kGuardianFrontNear && read.distance <= kGuardianFrontFar;
            return ahead && inReach ? "front" : "other";
        }

        /// A guardian read's stance, as a trace prints it: `none` for no guardian or no stance.
        inline char const* GuardianStance(GuardianRead const& read)
        {
            switch (read.reactState)
            {
                case REACT_PASSIVE:     return "passive";
                case REACT_DEFENSIVE:   return "defensive";
                case REACT_AGGRESSIVE:  return "aggressive";
                case REACT_ASSIST:      return "assist";
                default:                return "none";
            }
        }

        /// A melee-haste aura `aura` (aura 138, a percent of haste: Savagery 5515 gives 20) cast at him by call as a
        /// triggered self-cast, the aura of the same spell taken off first; nothing is cast for an `aura` of 0. The
        /// answer is the main hand's hasted attack time over its unhasted one (UNIT_FIELD_BASEATTACKTIME over
        /// Unit::GetAttackTime) in hundredths, 100 at no haste and 83 at 20 percent. The aura goes by
        /// RemoveAurasDueToSpell.
        inline int64 MeleeHaste(Player& p, uint32 aura)
        {
            if (aura)
            {
                p.Auras().RemoveAurasDueToSpell(aura);
                p.CastSpell(&p, aura, true);
            }
            float const unhasted = float(p.GetAttackTime(BASE_ATTACK));
            if (!(unhasted > 0.0f))
            {
                return 0;
            }
            return int64(std::lround(p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME + BASE_ATTACK) * 100.0f / unhasted));
        }

        /// The creature the Repentance scenario holds, the humanoid foe: Sand Pygmy (45190), a hostile creature of
        /// the humanoid type (7: Repentance's target restriction names demons, dragonkin, giants, humanoids and
        /// undead) with no script, whose AI the harness silences (its template lists two spells, Shockwave 86699 and
        /// Whirlwind 86695, which it never casts), as the Holy Wrath scenario (2051) already stages it as its Humanoid.
        /// A scenario names it as an extra target of level 85 (ExtraTarget), and HumanoidFoe says whether the unit it
        /// spawned is that foe.
        constexpr uint32 kHumanoidFoeEntry = 45190;

        /// Whether `foe` is the humanoid foe of the paladin `p`: a living creature of level 85 and of the humanoid
        /// type (what it is made of the template) that he is hostile to, so that his spells and swings at it are an
        /// attacker's.
        inline bool HumanoidFoe(Player const& p, Creature const& foe)
        {
            return foe.IsAlive() && foe.GetEntry() == kHumanoidFoeEntry && foe.getLevel() == 85 &&
                   foe.GetCreatureType() == CREATURE_TYPE_HUMANOID && p.IsHostileTo(&foe);
        }
    }
}

#endif
