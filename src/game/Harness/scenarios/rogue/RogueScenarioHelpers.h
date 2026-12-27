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

#ifndef MANGOS_HARNESS_SCENARIOS_ROGUE_ROGUESCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_ROGUE_ROGUESCENARIOHELPERS_H

#include "Harness/StagedRogueScenario.h"
#include "Harness/Trace.h"
#include "Opcodes.h"
#include "data/dbc/DBCEnums.h"
#include "maps/GridMap.h"
#include "maps/Map.h"
#include "spells/auras/SpellAuras.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

/**
 * @file RogueScenarioHelpers.h
 * @brief What the rogue scenario files share, kept once here: the fingerprints every staged rogue reaches and the base
 * of the proof scenarios, whose steps are waits and casts and whose acts are in ReadOwn.
 *
 * It names no spells/classes/rogue/ header and calls no Rogue:: leaf (the fixture builds on master as on the head); a
 * value a leaf reckons is typed in the scenario as a local helper quoting its source. Later changes add.
 */

namespace Harness
{
    /**
     * The prints of what every level 85 rogue holds, 79327 (Sinister Strike's point) and Defensive State (16092, which
     * can proc and whose trigger 5302 is not in the client's data), and of the passives the primary tree `tab` teaches:
     * Assassination (182) 84601 and 14117, Combat (181) 61329, 13852 and the mastery Main Gauche (76806, which can
     * proc) with its strike 86392, Subtlety (183) 31223 and 31220; tab 0 none. `extras` are the scenario's own spells,
     * put after them; one the list already holds is printed once. A scenario adds its talents and whatever those
     * trigger.
     */
    inline std::vector<SpellPrint> RoguePrints(
        uint32 tab, std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
    {
        std::vector<SpellPrint> prints =
        {
// 79327: 26 fields, fnv 8af3f349
{ 79327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16092: 26 fields, fnv dca114fb
{ 16092, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5302 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5302: not in Spell.dbc
{ 5302, { { "absent", 1 } } },
        };
        std::vector<SpellPrint> more;
        if (tab == 182)
        {
            more =
            {
// 84601: 49 fields, fnv 2ef1ac97
{ 84601, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 14117: 49 fields, fnv 0f8cfef3
{ 14117, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }
        else if (tab == 181)
        {
            more =
            {
// 61329: 49 fields, fnv ae8ad0df
{ 61329, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 110 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 166 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13852: 49 fields, fnv cb641eef
{ 13852, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 122 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1125904201809921 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 76806: 49 fields, fnv 79f87870
{ 76806, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10737 }, { "eff0.EffectSpellClassMask.Flags", 1125918966286 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86392: 49 fields, fnv 470e84f8
{ 86392, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }
        else if (tab == 183)
        {
            more =
            {
// 31223: 26 fields, fnv 90f2a87f
{ 31223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31220: 49 fields, fnv 88a8964b
{ 31220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectMiscValue_1", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 33554436 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }
        more.insert(more.end(), extras.begin(), extras.end());
        for (SpellPrint const& extra : more)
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
     * What the rogue proof scenarios share: a level 85 orc rogue (StagedRogueScenario) and the reads of what each
     * step's act kept. Every ReadOwn marks its step `ran` (at the act) and `read` (at the read); Kept reads a mark or a
     * value, AllStepsRan checks the marks of every step.
     *
     * The forced rolls: ArmStrike, ArmStrikeCrit, ArmStrikes and ArmSwing drop what was armed first; ArmPoison and
     * Swing add to it, so that a poison armed before its strike or swing stands (call DropForced first when neither is
     * armed). Each roll kind is taken in the order it was armed. Swing here hides the Camel's swing step of the base:
     * write StagedCasterScenario::Swing() for that one.
     */
    class RogueProofScenario : public StagedRogueScenario
    {
    public:
        RogueProofScenario(char const* name, int order, char const* ownCategory)
            : StagedRogueScenario(name, order, ownCategory) {}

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

        /// The amount of the effect `eff` of the holder of `spell` on `unit` (of `caster` when one is given); -1 when
        /// there is none.
        static int32 AmountOf(Unit const& unit, uint32 spell, SpellEffectIndex eff, ObjectGuid caster = ObjectGuid())
        {
            SpellAuraHolder const* holder = caster.IsEmpty() ? unit.Auras().GetSpellAuraHolder(spell)
                                                             : unit.Auras().GetSpellAuraHolder(spell, caster);
            Aura const* aura = holder ? holder->GetAuraByEffectIndex(eff) : NULL;
            return aura ? aura->GetModifier()->m_amount : -1;
        }

        /// `yes` or `no`, as a trace prints a fact.
        static char const* Word(bool value) { return value ? "yes" : "no"; }


        /// A cast refusal's name; its number for any other.
        static std::string RefusalName(int32 result)
        {
            switch (result)
            {
                case -1:                                      return "none";
                case SPELL_CAST_OK:                           return "ok";
                case SPELL_FAILED_AFFECTING_COMBAT:           return "in-combat";
                case SPELL_FAILED_BAD_IMPLICIT_TARGETS:       return "no-target";
                case SPELL_FAILED_BAD_TARGETS:                return "bad-targets";
                case SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW:     return "not-now";
                case SPELL_FAILED_CASTER_AURASTATE:           return "caster-aurastate";
                case SPELL_FAILED_EQUIPPED_ITEM_CLASS:        return "wrong-weapon";
                case SPELL_FAILED_LINE_OF_SIGHT:              return "line-of-sight";
                case SPELL_FAILED_MOVING:                     return "moving";
                case SPELL_FAILED_NO_COMBO_POINTS:            return "no-combo";
                case SPELL_FAILED_NO_POWER:                   return "no-power";
                case SPELL_FAILED_NOT_BEHIND:                 return "not-behind";
                case SPELL_FAILED_NOT_READY:                  return "not-ready";
                case SPELL_FAILED_ONLY_SHAPESHIFT:            return "only-shapeshift";
                case SPELL_FAILED_ONLY_STEALTHED:             return "only-stealthed";
                case SPELL_FAILED_OUT_OF_RANGE:               return "out-of-range";
                case SPELL_FAILED_TARGET_AURASTATE:           return "target-aurastate";
                case SPELL_FAILED_TARGETS_DEAD:               return "dead";
                case SPELL_FAILED_TOO_CLOSE:                  return "too-close";
                default:
                    return "result" + std::to_string(result);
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

        /// The next weapon ability of `p`: what was armed is dropped, then one hit roll with `hit`, no block and a
        /// failing crit.
        static void ArmStrike(Player& p, Combat::ForcedOutcome hit)
        {
            DropForced();
            ArmSpecial(p, hit, Combat::ForcedOutcome::Hit);
        }

        /// The same with a crit roll that succeeds.
        static void ArmStrikeCrit(Player& p, Combat::ForcedOutcome hit)
        {
            DropForced();
            ArmSpecial(p, hit, Combat::ForcedOutcome::Crit);
        }

        /// The next two weapon abilities, in order: a cast and the strike it triggers.
        static void ArmStrikes(Player& p, Combat::ForcedOutcome first, Combat::ForcedOutcome second)
        {
            DropForced();
            ArmSpecial(p, first, Combat::ForcedOutcome::Hit);
            ArmSpecial(p, second, Combat::ForcedOutcome::Hit);
        }

        /// The next white swing of `p`: what was armed is dropped. The roll seam does not tell the hands apart, so the
        /// hand only says which swing the caller means to come next.
        static void ArmSwing(Player& p, WeaponAttackType /*hand*/, Combat::ForcedOutcome result)
        {
            DropForced();
            Force(p, Combat::ForcedRoll::WhiteSwing, result);
        }

        /// One white swing of `p` at `target` with `hand`, now (UnitCombat::AttackerStateUpdate), its outcome
        /// `result`, and his own attack stopped after it (StrikeAt). Nothing armed is dropped.
        static void Swing(Player& p, Unit& target, WeaponAttackType hand, Combat::ForcedOutcome result)
        {
            Force(p, Combat::ForcedRoll::WhiteSwing, result);
            StrikeAt(p, &target, hand);
        }

        /// The next poison of `p`, added to what is armed: MagicHit with `hit`, no resist and a failing crit.
        static void ArmPoison(Player& p, Combat::ForcedOutcome hit)
        {
            Force(p, Combat::ForcedRoll::MagicHit, hit);
            Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
            Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
        }

        /// Every armed outcome that no roll took dropped.
        static void DropForced() { StagedMeleeServices::DropForced(); }

        /// The area `unit` stands in, added to the areas his own movement explores (QuestPlan::exploredAreas): for a
        /// scenario that moves him.
        static void PlanExploration(St& st, Unit const& unit)
        {
            uint32 const area = unit.GetMap()->GetTerrain()->GetAreaId(unit.Where().X(), unit.Where().Y(),
                                                                       unit.Where().Z());
            if (area)
            {
                st.plan.exploredAreas.insert(area);
            }
        }

        /// The cooldown of `spell`, its category and the global cooldown off, his energy at `energy`.
        static void ReadyAgain(Player& p, uint32 spell, uint32 energy = 100)
        {
            StagedMeleeServices::ReadyAgain(p, spell);
            SetEnergy(p, energy);
        }

        /// `spell` cast untriggered at `target` (himself for a self cast). The refusal CheckCast gives just before it,
        /// with nothing then cast; else SPELL_CAST_OK.
        static SpellCastResult Strike(Player& p, Unit& target, uint32 spell)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            if (!info)
            {
                return SPELL_FAILED_UNKNOWN;
            }
            SpellCastTargets targets;
            targets.setUnitTarget(&target);
            std::unique_ptr<Spell> probe(new Spell(&p, info, false));
            probe->m_targets = targets;
            SpellCastResult const result = probe->CheckCast(true);
            if (result == SPELL_CAST_OK)
            {
                p.CastSpell(&target, spell, false);
            }
            return result;
        }

        /// The stacks of `spell` by `caster` on `unit`; 0 when none.
        static uint32 Doses(Unit const& unit, uint32 spell, ObjectGuid caster)
        {
            SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spell, caster);
            return holder ? holder->GetStackAmount() : 0;
        }

        /// Milliseconds left of `spell` on `unit`: -1 for an endless aura, 0 when it is not there.
        static int32 LeftOf(Unit const& unit, uint32 spell)
        {
            SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spell);
            if (!holder)
            {
                return 0;
            }
            return holder->GetAuraMaxDuration() < 0 ? -1 : holder->GetAuraDuration();
        }

        /// "none", "endless" or "timed", of a LeftOf value.
        static char const* Window(int32 left)
        {
            return left == 0 ? "none" : left < 0 ? "endless" : "timed";
        }

        /// The shapeshift form of `unit`, 0 for none (30 stealth, 13 Shadow Dance).
        static uint8 FormOf(Unit const& unit)
        {
            return uint8(unit.GetShapeshiftForm());
        }

        /// `lands` armed `times` times for the chance rolls of the aura `aura` of `owner` (events that a script refuses
        /// roll too). Answers left over from an earlier step come first: call DropForcedProcs before it.
        static void ForceProcs(Unit const& owner, uint32 aura, bool lands, uint32 times = 6)
        {
            for (uint32 n = 0; n < times; ++n)
            {
                ForceProc(owner, aura, lands);
            }
        }

        /// SMSG_SPELL_GO of `spell` by `caster` since packet `from` of `log` (Recorder::Packets().size() before the
        /// act).
        static uint32 CastsSince(Recorder const& log, size_t from, Unit const& caster, uint32 spell)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            uint32 casts = 0;
            for (size_t i = from; i < packets.size(); ++i)
            {
                CastHead head;
                if (packets[i].opcode == SMSG_SPELL_GO && ReadCastHead(packets[i].payload, head) &&
                    head.caster == caster.GetObjectGuid().GetRawValue() && head.spell == spell)
                {
                    ++casts;
                }
            }
            return casts;
        }

        /// Damage lines of `spell` that he dealt since `from`, no other unit's (a triggered spell without visual and
        /// speed sends no SPELL_GO).
        static uint32 HitsSince(Recorder const& log, size_t from, uint32 spell)
        {
            return RecordsSince(log, from, SMSG_SPELLNONMELEEDAMAGELOG, &Trace::DecodeSpellDamageLog,
                                " attacker=self spell=" + std::to_string(spell) + " ");
        }

        /// The times the aura of `spell` was put on a unit, renewed on it, or lost a charge, since `from`.
        static uint32 AurasSince(Recorder const& log, size_t from, uint32 spell)
        {
            return RecordsSince(log, from, SMSG_AURA_UPDATE, &Trace::DecodeAuraUpdate,
                                " spell=" + std::to_string(spell) + " ");
        }

        /// Packets since `from` with `opcode`.
        static uint32 PacketsSince(Recorder const& log, size_t from, uint16 opcode)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            uint32 found = 0;
            for (size_t i = from; i < packets.size(); ++i)
            {
                found += packets[i].opcode == opcode ? 1u : 0u;
            }
            return found;
        }

        /// The amounts of the direct damage lines of `spell` by `caster` since `from`, in order.
        static std::vector<int64> DamagesSince(Recorder const& log, size_t from, Unit const& caster, uint32 spell)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            std::vector<int64> amounts;
            for (size_t i = from; i < packets.size(); ++i)
            {
                Trace::SpellDamageLog hit;
                if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                    Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                    hit.attacker == caster.GetObjectGuid().GetRawValue() && hit.spell == spell)
                {
                    amounts.push_back(int64(hit.damage));
                }
            }
            return amounts;
        }

        /// The amounts of the periodic damage and heal lines of `spell` by `caster` since `from`, in order.
        static std::vector<int64> TicksSince(Recorder const& log, size_t from, Unit const& caster, uint32 spell)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            std::vector<int64> amounts;
            for (size_t i = from; i < packets.size(); ++i)
            {
                Trace::PeriodicAuraLog tick;
                if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                    !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), tick) ||
                    tick.caster != caster.GetObjectGuid().GetRawValue() || tick.spell != spell)
                {
                    continue;
                }
                for (Trace::PeriodicAuraLogEntry const& entry : tick.entries)
                {
                    if (entry.aura == SPELL_AURA_PERIODIC_DAMAGE || entry.aura == SPELL_AURA_PERIODIC_DAMAGE_PERCENT ||
                        entry.aura == SPELL_AURA_PERIODIC_HEAL || entry.aura == SPELL_AURA_OBS_MOD_HEALTH)
                    {
                        amounts.push_back(int64(entry.amount));
                    }
                }
            }
            return amounts;
        }

        /// The amounts SMSG_SPELLENERGIZELOG carried for `spell` on `unit` since `from`, in order.
        static std::vector<int64> EnergizesSince(Recorder const& log, size_t from, Unit const& unit, uint32 spell)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            std::vector<int64> amounts;
            for (size_t i = from; i < packets.size(); ++i)
            {
                std::vector<uint8> const& payload = packets[i].payload;
                size_t pos = 0;
                uint64 target = 0;
                uint64 caster = 0;
                uint32 id = 0;
                uint32 power = 0;
                uint32 amount = 0;
                if (packets[i].opcode == SMSG_SPELLENERGIZELOG && PackedGuidAt(payload, pos, target) &&
                    PackedGuidAt(payload, pos, caster) && Word32At(payload, pos, id) && Word32At(payload, pos, power) &&
                    Word32At(payload, pos, amount) && target == unit.GetObjectGuid().GetRawValue() && id == spell)
                {
                    amounts.push_back(int64(amount));
                }
            }
            return amounts;
        }

        /// The values SMSG_POWER_UPDATE carried for `power` of `unit` since `from`, signed.
        static std::vector<int32> PowerUpdatesSince(Recorder const& log, size_t from, Unit const& unit, Powers power)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            std::vector<int32> values;
            for (size_t i = from; i < packets.size(); ++i)
            {
                std::vector<uint8> const& payload = packets[i].payload;
                size_t pos = 0;
                uint64 guid = 0;
                uint32 count = 0;
                if (packets[i].opcode != SMSG_POWER_UPDATE || !PackedGuidAt(payload, pos, guid) ||
                    guid != unit.GetObjectGuid().GetRawValue() || !Word32At(payload, pos, count))
                {
                    continue;
                }
                for (uint32 n = 0; n < count && pos < payload.size(); ++n)
                {
                    uint8 const type = payload[pos++];
                    uint32 value = 0;
                    if (!Word32At(payload, pos, value))
                    {
                        break;
                    }
                    if (type == uint8(power))
                    {
                        values.push_back(int32(value));
                    }
                }
            }
            return values;
        }


    private:
        /// The hit, block and crit rolls of one melee special attack.
        static void ArmSpecial(Player& p, Combat::ForcedOutcome hit, Combat::ForcedOutcome crit)
        {
            Force(p, Combat::ForcedRoll::SpecialHit, hit);
            Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
            Force(p, Combat::ForcedRoll::SpecialCrit, crit);
        }

        /// The head of an SMSG_SPELL_START or SMSG_SPELL_GO (BuildSpellStartPacket, BuildSpellGoPacket): the
        /// item-or-caster guid, the caster's, the cast count, the spell, the cast flags, the timer and a fourth word
        /// (START's cast time, GO's timestamp).
        struct CastHead
        {
            uint64 caster = 0;
            uint32 spell = 0;
            uint32 last = 0;
        };

        static bool ReadCastHead(std::vector<uint8> const& payload, CastHead& head)
        {
            size_t pos = 0;
            uint64 source = 0;
            uint32 flags = 0;
            uint32 timer = 0;
            if (!PackedGuidAt(payload, pos, source) || !PackedGuidAt(payload, pos, head.caster) ||
                pos >= payload.size())
            {
                return false;
            }
            ++pos;      // the cast count
            return Word32At(payload, pos, head.spell) && Word32At(payload, pos, flags) &&
                   Word32At(payload, pos, timer) && Word32At(payload, pos, head.last);
        }

        static bool Word32At(std::vector<uint8> const& payload, size_t& pos, uint32& word)
        {
            if (pos + 4 > payload.size())
            {
                return false;
            }
            word = uint32(payload[pos]) | (uint32(payload[pos + 1]) << 8) | (uint32(payload[pos + 2]) << 16) |
                   (uint32(payload[pos + 3]) << 24);
            pos += 4;
            return true;
        }

        /// A packed guid at `pos` of `payload` (a mask byte, then a byte for each bit set), `pos` moved past it; false
        /// when it does not fit.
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
    };
}

#endif
