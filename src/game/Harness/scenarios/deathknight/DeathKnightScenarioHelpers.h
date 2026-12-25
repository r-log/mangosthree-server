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

#ifndef MANGOS_HARNESS_SCENARIOS_DEATHKNIGHT_DEATHKNIGHTSCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_DEATHKNIGHT_DEATHKNIGHTSCENARIOHELPERS_H

#include "Harness/StagedDeathKnightScenario.h"
#include "Harness/StagedWarriorScenario.h"
#include "Harness/Trace.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "data/dbc/DBCEnums.h"
#include "spells/auras/SpellAuras.h"
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file DeathKnightScenarioHelpers.h
 * @brief What the death knight scenario files share, kept once here: the fingerprints every staged death knight reaches
 * and the base of the proof scenarios, whose steps are waits and casts and whose acts are in ReadOwn.
 *
 * It names no spells/classes/deathknight/ header and calls no DeathKnight:: leaf (the fixture builds on master as on
 * the head); a value a leaf reckons is typed in the scenario as a local helper quoting its source. Later changes add.
 */

namespace Harness
{
    /**
     * The prints of what a level 85 death knight holds or can be taught and can proc: Death Strike Enabler 89832, the
     * Offensive State 45903 (its trigger spell 45904 is not in the client data), 56816 and 56817, Frost Fever 59921,
     * Blood Plague 59879, Runic Focus 61455, Forceful Deflection 49410, Parry 82246, Runic Empowerment 81229 and
     * Runic Return 61257 and 61258 (the four piece bonus of his season sets), as prints.py writes them from the client
     * data. `extras` are the scenario's own spells, put after them; one the list already holds is printed once.
     */
    inline std::vector<SpellPrint> DeathKnightPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
    {
        std::vector<SpellPrint> prints =
        {
// 89832: 26 fields, fnv ba87eed9
{ 89832, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45903: 26 fields, fnv 666c5c65
{ 45903, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 45904 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45904: not in Spell.dbc
{ 45904, { { "absent", 1 } } },
// 56816: 26 fields, fnv 3c5ee47e
{ 56816, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 56817 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56817: 26 fields, fnv ba87eed9
{ 56817, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59921: 72 fields, fnv 9a594170
{ 59921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 59879: 26 fields, fnv 6a0487db
{ 59879, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61455: 49 fields, fnv ae03799e
{ 61455, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 288511999305056770 }, { "eff0.EffectSpellClassMask.Flags2", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 9 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49410: 26 fields, fnv 4cadca5c
{ 49410, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 220 }, { "eff0.EffectBasePoints", 27 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82246: 26 fields, fnv b6f93e65
{ 82246, { { "eff0.present", 1 }, { "eff0.Effect", 22 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.EffectMiscValue_0", 90 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81229: 26 fields, fnv ba87eed9
{ 81229, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61257: 26 fields, fnv a91b0ddb
{ 61257, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61258: 26 fields, fnv 1a0c1530
{ 61258, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

    /// One damage line of his: the spell, the amount shown, whether it was critical, the unit it hit.
    struct HitLine
    {
        uint32 spell;
        int64 amount;
        bool crit;
        uint64 target;
    };

    /**
     * What the death knight proof scenarios share: a level 85 human death knight with no talents
     * (StagedDeathKnightScenario) and the reads of what each step's act kept. Every ReadOwn marks its step `ran` (at
     * the act) and `read` (at the read); Kept reads a mark or a value, AllStepsRan checks the marks of every step.
     */
    class DeathKnightProofScenario : public StagedDeathKnightScenario
    {
    public:
        DeathKnightProofScenario(char const* name, int order, char const* ownCategory)
            : StagedDeathKnightScenario(name, order, ownCategory) {}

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

        /// The next melee-class cast of `p`: what was armed is dropped, then one hit roll with `hit` and a crit roll
        /// that fails.
        static void ArmStrike(Player& p, Combat::ForcedOutcome hit)
        {
            DropForced();
            Force(p, Combat::ForcedRoll::SpecialHit, hit);
            Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
            Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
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

        /// The cooldown and the global cooldown of `spell` off, his runes ready at their base types (ReadyRunes: a
        /// converted rune is lost while its aura stays, so not between the steps of a death rune scenario).
        static void ReadyCast(Player& p, uint32 spell)
        {
            ReadyAgain(p, spell);
            ReadyRunes(p);
        }

        /// SMSG_SPELL_GO of `spell` by `caster` since packet `from` of `log` (Recorder::Packets().size() before the
        /// act).
        static uint32 CastsSince(Recorder const& log, size_t from, Unit const& caster, uint32 spell)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            uint32 casts = 0;
            for (size_t i = from; i < packets.size(); ++i)
            {
                GoHead head;
                if (packets[i].opcode == SMSG_SPELL_GO && ReadGoHead(packets[i].payload, head) &&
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

        /// The white swings `attacker` made since `from`: one for each SMSG_ATTACKERSTATEUPDATE naming it.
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

        /// The rune part of the last SMSG_SPELL_GO of `spell` since `from`.
        struct GoRunes
        {
            bool found = false;             ///< the packet was sent
            bool carried = false;           ///< its flags name the rune part
            uint8 before = 0, after = 0;    ///< the ready masks
            uint8 passed[MAX_RUNES] = {};   ///< the passed share of each recharge, 0 to 255
        };

        static GoRunes GoRunesSince(Recorder const& log, size_t from, Unit const& caster, uint32 spell)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            GoRunes runes;
            for (size_t i = from; i < packets.size(); ++i)
            {
                std::vector<uint8> const& payload = packets[i].payload;
                GoHead head;
                if (packets[i].opcode != SMSG_SPELL_GO || !ReadGoHead(payload, head) ||
                    head.caster != caster.GetObjectGuid().GetRawValue() || head.spell != spell)
                {
                    continue;
                }
                runes = GoRunes();
                runes.found = true;
                size_t pos = head.afterHead;
                if (!(head.flags & CAST_FLAG_PREDICTED_RUNES) || !SkipGoTargets(payload, pos) ||
                    ((head.flags & CAST_FLAG_PREDICTED_POWER) && !Skip(payload, pos, 4)) ||
                    pos + 2 + MAX_RUNES > payload.size())
                {
                    continue;
                }
                runes.carried = true;
                runes.before = payload[pos++];
                runes.after = payload[pos++];
                for (uint32 slot = 0; slot < MAX_RUNES; ++slot)
                {
                    runes.passed[slot] = payload[pos++];
                }
            }
            return runes;
        }

        /// Packets since `from` with `opcode` (a rune conversion, rune power or rune resync message).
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

        /// A Blood Plague 55078 and a Frost Fever 55095 of `caster` on `target`, by triggered casts that hit; the count
        /// held. What was armed for `caster` is dropped, so call it before ArmStrike.
        static uint32 PutDiseases(Unit& caster, Unit& target)
        {
            uint32 held = 0;
            for (uint32 disease : { 55078u, 55095u })
            {
                ForcedOutcomes::DropArmedOf(caster.GetObjectGuid());
                Force(caster, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                caster.CastSpell(&target, disease, true);
                held += target.Auras().GetSpellAuraHolder(disease, caster.GetObjectGuid()) ? 1u : 0u;
            }
            ForcedOutcomes::DropArmedOf(caster.GetObjectGuid());
            return held;
        }

        /// A blow of `amount` from `attacker` when he stands at `health`: what his health lost. Starts no procs.
        static int64 BlowFrom(Unit& attacker, Player& p, uint32 health, uint32 amount,
                              SpellSchoolMask school = SPELL_SCHOOL_MASK_NORMAL)
        {
            p.SetHealth(health);
            return StagedWarriorScenario::BlowAt(attacker, p, amount, school, true).lost;
        }

        /// One landed white swing of the Camel at him when he stands at `health`, his procs run.
        static StagedWarriorScenario::CamelSwing SwingFrom(Creature& camel, Player& p, uint32 health,
                                                           Recorder const& log)
        {
            p.SetHealth(health);
            return StagedWarriorScenario::CamelSwingsAt(camel, p, Combat::ForcedOutcome::Hit, log);
        }

        /// His living guardians of creature `entry`, oldest first.
        static std::vector<Pet*> GuardiansOf(Player& p, uint32 entry)
        {
            std::vector<Pet*> found;
            p.CallForAllControlledUnits([&found, entry](Unit* unit)
            {
                Pet* pet = unit->GetEntry() == entry && unit->IsAlive() ? unit->GetMap()->GetPet(unit->GetObjectGuid())
                                                                       : NULL;
                if (pet)
                {
                    found.push_back(pet);
                }
            }, CONTROLLED_GUARDIANS);
            return found;
        }

        /// The amount and the seconds left of `spell` on `unit`, as "-25/8"; "none" without it.
        static std::string AmountAndLeft(Unit const& unit, uint32 spell, SpellEffectIndex eff)
        {
            SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spell);
            Aura const* aura = holder ? holder->GetAuraByEffectIndex(eff) : NULL;
            if (!aura)
            {
                return "none";
            }
            int32 const left = holder->GetAuraDuration();
            return std::to_string(aura->GetModifier()->m_amount) + "/" +
                   std::to_string(left < 0 ? left : (left + 500) / 1000);
        }

    private:
        /// The head of an SMSG_SPELL_GO (BuildSpellGoPacket): the item-or-caster guid, the caster's, the cast count,
        /// the spell, the cast flags, the timer and the timestamp.
        struct GoHead
        {
            uint64 caster = 0;
            uint32 spell = 0;
            uint32 flags = 0;
            size_t afterHead = 0;
        };

        static bool ReadGoHead(std::vector<uint8> const& payload, GoHead& head)
        {
            size_t pos = 0;
            uint64 source = 0;
            uint32 timer = 0;
            if (!PackedGuidAt(payload, pos, source) || !PackedGuidAt(payload, pos, head.caster) ||
                !Skip(payload, pos, 1) || !Word32At(payload, pos, head.spell) || !Word32At(payload, pos, head.flags) ||
                !Word32At(payload, pos, timer) || !Skip(payload, pos, 4))
            {
                return false;
            }
            head.afterHead = pos;
            return true;
        }

        /// `pos` moved past the hit and miss lists (WriteSpellGoTargets) and the cast targets (WriteCastTargets).
        static bool SkipGoTargets(std::vector<uint8> const& payload, size_t& pos)
        {
            if (pos >= payload.size())
            {
                return false;
            }
            uint32 const hits = payload[pos++];
            if (!Skip(payload, pos, hits * 8) || pos >= payload.size())
            {
                return false;
            }
            uint32 const misses = payload[pos++];
            for (uint32 i = 0; i < misses; ++i)
            {
                if (!Skip(payload, pos, 8) || pos >= payload.size())
                {
                    return false;
                }
                uint8 const condition = payload[pos++];
                if (condition == SPELL_MISS_REFLECT && !Skip(payload, pos, 1))
                {
                    return false;
                }
            }
            uint32 mask = 0;
            uint64 guid = 0;
            if (!Word32At(payload, pos, mask))
            {
                return false;
            }
            if ((mask & (TARGET_FLAG_UNIT | TARGET_FLAG_PVP_CORPSE | TARGET_FLAG_OBJECT | TARGET_FLAG_CORPSE |
                         TARGET_FLAG_UNK2)) && !PackedGuidAt(payload, pos, guid))
            {
                return false;
            }
            if ((mask & (TARGET_FLAG_ITEM | TARGET_FLAG_TRADE_ITEM)) && !PackedGuidAt(payload, pos, guid))
            {
                return false;
            }
            for (uint32 location : { uint32(TARGET_FLAG_SOURCE_LOCATION), uint32(TARGET_FLAG_DEST_LOCATION) })
            {
                if ((mask & location) && (!PackedGuidAt(payload, pos, guid) || !Skip(payload, pos, 12)))
                {
                    return false;
                }
            }
            if (mask & TARGET_FLAG_STRING)
            {
                while (pos < payload.size() && payload[pos])
                {
                    ++pos;
                }
                return Skip(payload, pos, 1);
            }
            return true;
        }

        static bool Skip(std::vector<uint8> const& payload, size_t& pos, size_t bytes)
        {
            if (pos + bytes > payload.size())
            {
                return false;
            }
            pos += bytes;
            return true;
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

    protected:
        /// His damage lines of any of `spells` since packet `from`, in the order they were sent.
        static std::vector<HitLine> HitLinesSince(Recorder const& log, size_t from, std::vector<uint32> const& spells)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            std::vector<HitLine> lines;
            for (size_t i = from; i < packets.size(); ++i)
            {
                Trace::SpellDamageLog hit;
                if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                    Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                    hit.attacker == log.Roles().self &&
                    std::find(spells.begin(), spells.end(), hit.spell) != spells.end())
                {
                    lines.push_back({ hit.spell, int64(hit.damage), (hit.hitInfo & SPELL_HIT_TYPE_CRIT) != 0,
                                      hit.target });
                }
            }
            return lines;
        }

        /// The next two-handed strike: `main` for the main hand's hit roll, then no block and `crit` for every critical
        /// strike roll of the cast; the critical chance itself is not read under it. What was armed is dropped first.
        /// Call DropForced after the cast: the off hand asks no block roll, and an avoided main hand asks no block or
        /// critical roll, so those stay armed.
        static void ArmBothHands(Player& p, Combat::ForcedOutcome main,
                                 Combat::ForcedOutcome crit = Combat::ForcedOutcome::Hit)
        {
            DropForced();
            // One of each roll per hand. The off hand takes `main` too: it cannot miss, be dodged or be parried, so
            // its own flags turn such an outcome into a hit.
            for (uint32 hand = 0; hand < 2; ++hand)
            {
                Force(p, Combat::ForcedRoll::SpecialHit, main);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, crit);
            }
        }
    };
}

#endif
