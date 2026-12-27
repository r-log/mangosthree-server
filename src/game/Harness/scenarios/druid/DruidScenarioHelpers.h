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

#ifndef MANGOS_HARNESS_SCENARIOS_DRUID_DRUIDSCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_DRUID_DRUIDSCENARIOHELPERS_H

#include "Harness/StagedDruidScenario.h"
#include "Harness/Trace.h"
#include "Opcodes.h"
#include "data/dbc/DBCEnums.h"
#include "entities/unit/UnitCombat.h"
#include "maps/GridMap.h"
#include "maps/Map.h"
#include "spells/auras/SpellAuras.h"
#include "spells/pipeline/Spell.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file DruidScenarioHelpers.h
 * @brief What the druid scenario files share, kept once here: the fingerprints every staged druid reaches and the base
 * of the proof scenarios, whose steps are waits and casts and whose acts are in ReadOwn.
 *
 * It names no spells/classes/druid/ header and calls no Druid:: leaf (the fixture builds on master as on the head); a
 * value a leaf reckons is typed in the scenario as a local helper quoting its source. Later changes add.
 */

namespace Harness
{
    /**
     * The prints of what every level 85 druid holds and can proc: the Eclipse mastery driver 79577, the two Eclipses
     * it triggers (48517, 48518) and theirs (93430, 93431). `extras` are the scenario's own spells, put after them;
     * one the list already holds is printed once. A scenario adds what its talents, tree and form bring: 24905
     * (Moonkin Form), 16864 and 16870 (Omen of Clarity), 62600 (Savage Defense), 84840 (Vengeance), 17007 and 24932
     * (Leader of the Pack).
     */
    inline std::vector<SpellPrint> DruidPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
    {
        std::vector<SpellPrint> prints =
        {
// 79577: 49 fields, fnv 18a81964
{ 79577, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 328 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectTriggerSpell", 48517 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 328 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.EffectTriggerSpell", 48518 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 48517: 49 fields, fnv a8458ac4
{ 48517, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93430 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 48518: 49 fields, fnv ebe63150
{ 48518, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93431 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 93430: 26 fields, fnv ba87eed9
{ 93430, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93431: 26 fields, fnv ba87eed9
{ 93431, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
     * What the druid proof scenarios share: a level 85 night elf druid with no talents (StagedDruidScenario) and the
     * reads of what each step's act kept. Every ReadOwn marks its step `ran` (at the act) and `read` (at the read);
     * Kept reads a mark or a value, AllStepsRan checks the marks of every step.
     */
    class DruidProofScenario : public StagedDruidScenario
    {
    public:
        DruidProofScenario(char const* name, int order, char const* ownCategory)
            : StagedDruidScenario(name, order, ownCategory) {}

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

        /// The area `unit` stands in, added to the areas the druid's own movement explores (QuestPlan::exploredAreas):
        /// for a scenario whose spell carries him to it.
        static void PlanExploration(St& st, Unit const& unit)
        {
            uint32 const area = unit.GetMap()->GetTerrain()->GetAreaId(unit.Where().X(), unit.Where().Y(),
                                                                       unit.Where().Z());
            if (area)
            {
                st.plan.exploredAreas.insert(area);
            }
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

        /// The next melee-class cast or swing of `p`: what was armed is dropped, then one hit roll with `hit` and a
        /// crit roll that fails.
        static void ArmStrike(Player& p, Combat::ForcedOutcome hit)
        {
            Arm(p, hit, Combat::ForcedOutcome::Hit);
        }

        /// The same with a crit roll that succeeds.
        static void ArmCrit(Player& p, Combat::ForcedOutcome hit)
        {
            Arm(p, hit, Combat::ForcedOutcome::Crit);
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

        /// The cooldown and the global cooldown of `spell` off, his energy and rage full.
        static void ReadyCast(Player& p, uint32 spell)
        {
            ReadyAgain(p, spell);
            SetEnergy(p, p.GetMaxPower(POWER_ENERGY));
            SetRage(p, p.GetMaxPower(POWER_RAGE));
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

        /// The amounts of the direct heal lines of `spell` by `caster` since `from`, in order.
        static std::vector<int64> HealsSince(Recorder const& log, size_t from, Unit const& caster, uint32 spell)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            std::vector<int64> amounts;
            for (size_t i = from; i < packets.size(); ++i)
            {
                Trace::SpellHealLog heal;
                if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                    Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), heal) &&
                    heal.caster == caster.GetObjectGuid().GetRawValue() && heal.spell == spell)
                {
                    amounts.push_back(int64(heal.heal));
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

        /// His melee attack power brought to `total` by a flat modifier, a whole number as the engine stores it; true
        /// when he then reads it.
        static bool StageAttackPower(Player& p, int32 total)
        {
            float const by = 1.0f + p.GetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER);
            float const delta = std::floor((float(total) - p.GetTotalAttackPowerValue(BASE_ATTACK)) / by + 0.5f);
            p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, delta, true);
            return int32(p.GetTotalAttackPowerValue(BASE_ATTACK) + 0.5f) == total;
        }

        /// His spell power brought to `total` by a flat bonus; true when he then reads it. False, with nothing changed,
        /// when `total` asks to take off more than his flat bonus holds. The bonus is a 16 bit number: 65535 at most.
        static bool StageSpellPower(Player& p, int32 total)
        {
            int32 const delta = total - p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE);
            if (delta < 0 && uint32(-delta) > p.GetBaseSpellPowerBonus())
            {
                return false;
            }
            p.ApplySpellPowerBonus(delta, true);
            return p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE) == total;
        }

        /// `caster` puts a slow or a root on `victim` by a triggered cast: Chilled 7321 (slow), Frost Nova 122 (root),
        /// Hamstring 1715 (slow). True when `victim` holds it.
        static bool Snare(Unit& caster, Unit& victim, uint32 spell)
        {
            EnemyCastsAt(caster, victim, spell);
            return victim.Auras().HasAura(spell);
        }

    private:
        /// What ArmStrike and ArmCrit arm: the special attack's hit, block and crit rolls and the white swing's roll,
        /// which takes a crit as its outcome when the hit lands.
        static void Arm(Player& p, Combat::ForcedOutcome hit, Combat::ForcedOutcome crit)
        {
            DropForced();
            Force(p, Combat::ForcedRoll::SpecialHit, hit);
            Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
            Force(p, Combat::ForcedRoll::SpecialCrit, crit);
            Force(p, Combat::ForcedRoll::WhiteSwing, hit == Combat::ForcedOutcome::Hit ? crit : hit);
        }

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
    };
}

#endif
