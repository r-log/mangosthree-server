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

#ifndef MANGOS_HARNESS_SCENARIOS_HUNTER_HUNTERSCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_HUNTER_HUNTERSCENARIOHELPERS_H

#include "Harness/StagedHunterScenario.h"
#include "Harness/Trace.h"
#include "Opcodes.h"
#include "data/dbc/DBCEnums.h"
#include "maps/GridMap.h"
#include "maps/Map.h"
#include "spells/auras/SpellAuras.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file HunterScenarioHelpers.h
 * @brief What the hunter scenario files share, kept once here: the fingerprints every staged hunter reaches and the
 * base of the proof scenarios, whose steps are waits and casts and whose acts are in ReadOwn.
 *
 * It names no spells/classes/hunter/ header and calls no Hunter:: leaf (the fixture builds on master as on the head); a
 * value a leaf reckons is typed in the scenario as a local helper quoting its source. Later changes add.
 */

namespace Harness
{
    /**
     * The prints of what every level 85 hunter holds: 34082, 77442, 87324, 87816 and the two Defensive States (13358 and
     * 24949, whose triggers 5302 and 24948 are not in the client's data). `extras` are the scenario's own spells, put after
     * them; one the list already holds is printed once. A scenario adds its tree's passives (87325, 87326, 84729, masteries
     * 76657, 76659, 76658), its aspect and its talents.
     */
    inline std::vector<SpellPrint> HunterPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
    {
        std::vector<SpellPrint> prints =
        {
// 34082: 26 fields, fnv 0eb4e195
{ 34082, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77442: 49 fields, fnv f8aef8fe
{ 77442, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 110 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 330 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87324: 26 fields, fnv 0743ee4b
{ 87324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 4295098368 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87816: 49 fields, fnv c1d8862b
{ 87816, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775807 - 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16 }, { "eff1.EffectSpellClassMask.Flags", 35184372088860 }, { "eff1.EffectSpellClassMask.Flags2", 134348800 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13358: 26 fields, fnv dca114fb
{ 13358, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5302 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
{ 5302, { { "absent", 1 } } },
// 24949: 26 fields, fnv 85c26802
{ 24949, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 24948 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
{ 24948, { { "absent", 1 } } },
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
     * What the hunter proof scenarios share: a level 85 orc hunter (StagedHunterScenario) and the reads of what each
     * step's act kept. Every ReadOwn marks its step `ran` (at the act) and `read` (at the read); Kept reads a mark or a
     * value, AllStepsRan checks the marks of every step.
     */
    class HunterProofScenario : public StagedHunterScenario
    {
    public:
        HunterProofScenario(char const* name, int order, char const* ownCategory)
            : StagedHunterScenario(name, order, ownCategory) {}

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
                case SPELL_CAST_OK:                      return "ok";
                case SPELL_FAILED_CASTER_AURASTATE:     return "caster-aurastate";
                case SPELL_FAILED_TARGET_AURASTATE:     return "target-aurastate";
                case SPELL_FAILED_NOT_READY:            return "not-ready";
                case SPELL_FAILED_NO_POWER:             return "no-power";
                case SPELL_FAILED_OUT_OF_RANGE:         return "out-of-range";
                case SPELL_FAILED_TOO_CLOSE:             return "too-close";
                case SPELL_FAILED_MOVING:                return "moving";
                case SPELL_FAILED_AFFECTING_COMBAT:      return "in-combat";
                case SPELL_FAILED_BAD_TARGETS:           return "bad-targets";
                case SPELL_FAILED_LINE_OF_SIGHT:         return "line-of-sight";
                case SPELL_FAILED_NO_PET:                return "no-pet";
                case SPELL_FAILED_TARGETS_DEAD:          return "dead";
                case SPELL_FAILED_BAD_IMPLICIT_TARGETS:  return "no-target";
                case SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW: return "not-now";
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

        /// The next ranged weapon shot or Auto Shot of `p`: what was armed is dropped, then one hit roll with `hit`, no
        /// block and a failing crit. Only a miss or a hit applies: a ranged attack is not dodged or parried.
        static void ArmShot(Player& p, Combat::ForcedOutcome hit)
        {
            Arm(p, hit, Combat::ForcedOutcome::Hit);
        }

        /// The same with a crit roll that succeeds.
        static void ArmShotCrit(Player& p, Combat::ForcedOutcome hit)
        {
            Arm(p, hit, Combat::ForcedOutcome::Crit);
        }

        /// The next magic-school shot or trap spell of `p`: what was armed is dropped, then the magic hit roll with
        /// `hit`, no resist and a failing crit.
        static void ArmMagicShot(Player& p, Combat::ForcedOutcome hit)
        {
            DropForced();
            Force(p, Combat::ForcedRoll::MagicHit, hit);
            Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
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

        /// The cooldown, its category and the global cooldown of `spell` off, his focus at 100.
        static void ReadyCast(Player& p, uint32 spell)
        {
            ReadyAgain(p, spell);
            SetFocus(p, 100);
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

        /// The cast time SMSG_SPELL_START carried for the last cast of `spell` by `caster` since `from`; -1 when none
        /// was sent.
        static int64 StartedCastTime(Recorder const& log, size_t from, Unit const& caster, uint32 spell)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            int64 castTime = -1;
            for (size_t i = from; i < packets.size(); ++i)
            {
                CastHead head;
                if (packets[i].opcode == SMSG_SPELL_START && ReadCastHead(packets[i].payload, head) &&
                    head.caster == caster.GetObjectGuid().GetRawValue() && head.spell == spell)
                {
                    castTime = int64(head.last);
                }
            }
            return castTime;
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

        /// The trap in his object slot (0 frost, 1 fire, 2 nature); NULL when none.
        static GameObject* TrapIn(Player& p, uint8 slot)
        {
            ObjectGuid const guid = slot < MAX_OBJECT_SLOT ? p.Casting().GetObjectSlotGuid(slot) : ObjectGuid();
            return guid.IsEmpty() ? NULL : p.GetMap()->GetGameObject(guid);
        }

    private:
        /// What ArmShot and ArmShotCrit arm: the hit, block and crit rolls of a ranged attack.
        static void Arm(Player& p, Combat::ForcedOutcome hit, Combat::ForcedOutcome crit)
        {
            DropForced();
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
