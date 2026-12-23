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

#ifndef MANGOS_HARNESS_SCENARIOS_PRIEST_PRIESTSCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_PRIEST_PRIESTSCENARIOHELPERS_H

#include "Harness/StagedCasterScenario.h"
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file PriestScenarioHelpers.h
 * @brief What more than one of the priest's scenario files shares: the base each family of scenarios derives from
 * (absorb, shadow control, shadow spells, Vampiric Embrace and Sin and Punishment), and the reads of the crit
 * scenarios of Divine Hymn and Holy Word.
 */

namespace Harness
{
    namespace PriestScenarios
    {
        /**
         * The base of the priest's absorb scenarios: a human priest (StagedCasterScenario with CLASS_PRIEST) staged to
         * level 85 with no talents, the Camel ten yards in front of him. The auras the scenarios need are put on their
         * units as PutReadyAura puts them, each effect 0 amount then set by call.
         */
        class PriestAbsorbScenario : public StagedCasterScenario
        {
        public:
            PriestAbsorbScenario(char const* name, int order, char const* ownCategory)
                : StagedCasterScenario(name, order, ownCategory, CLASS_PRIEST) {}

        protected:
            static constexpr int32 kAuraMs = 60000;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            /// The aura of `spell` put on `unit` as PutReadyAura puts it, from `caster` (`unit` itself when NULL), for
            /// `durationMs`, its effect 0 amount then set to `amount`.
            static void PutWithAmount(Unit* unit, uint32 spell, int32 durationMs, int32 amount, Unit* caster = NULL)
            {
                PutReadyAura(unit, spell, durationMs, caster);
                if (Aura* aura = unit->Auras().GetAura(spell, EFFECT_INDEX_0))
                {
                    aura->GetModifier()->m_amount = amount;
                }
            }

            /// The effect 0 amount of `unit`'s holder of `spell`; -1 when it holds none.
            static int64 AmountOf(Unit* unit, uint32 spell)
            {
                Aura const* aura = unit->Auras().GetAura(spell, EFFECT_INDEX_0);
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// The slot of `unit`'s holder of `spell`; -1 when it holds none.
            static int64 SlotOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit->Auras().GetSpellAuraHolder(spell);
                return holder ? int64(holder->GetAuraSlot()) : -1;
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

            /// The packets recorded in step k's windows, in the order they were sent.
            std::vector<Recorder::Seen const*> StepPackets(uint32 k) const
            {
                const std::vector<std::string> windows = StepWindows(k);
                std::vector<Recorder::Seen const*> out;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    if (std::find(windows.begin(), windows.end(), packets[i].window) != windows.end())
                    {
                        out.push_back(&packets[i]);
                    }
                }
                return out;
            }
        };

        uint32 const kImprovedShieldTalent = 10736;
        uint32 const kImprovedShieldRankIndex = 1;

        /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
        template <class State>
        inline int64 KeptOf(State const& st, uint32 k, char const* name)
        {
            if (k >= st.seen.size())
            {
                return -2;
            }
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -2 : i->second;
        }

        /// The value of effect `index` of `spell` in the client's data; 0 when the store lacks the spell.
        inline int64 DataValueOf(uint32 spell, SpellEffectIndex index)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            return info ? int64(info->CalculateSimpleValue(index)) : 0;
        }

        inline std::string Shown(int64 value)
        {
            return value == -2 ? std::string("unread") : std::to_string(value);
        }

        uint32 const kCritRolls = 2000;
        int64 const kCritBonusCeiling = 60;

        /// The crit chance UnitCombat::IsSpellCrit computes for `p`'s `spellId` at `target` as a hit of `type`, above
        /// his crit sheet for the spell's school, in whole percent: the least b of 0 to kCritBonusCeiling at which
        /// kCritRolls rolls with that sheet set to -b by call never crit. kCritBonusCeiling + 1 when every b crit; -1
        /// when the store lacks the spell. The sheet is put back as it was.
        inline int64 CritBonusOf(Player* p, Unit* target, uint32 spellId, DamageEffectType type)
        {
            SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
            if (!spell)
            {
                return -1;
            }
            const SpellSchoolMask mask = GetSpellSchoolMask(spell);
            const uint16 field = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + GetFirstSchoolInMask(mask));
            const float sheet = p->GetFloatValue(field);
            int64 bonus = kCritBonusCeiling + 1;
            for (int64 b = 0; b <= kCritBonusCeiling && bonus > kCritBonusCeiling; ++b)
            {
                p->SetFloatValue(field, -float(b));
                bool crit = false;
                for (uint32 roll = 0; roll < kCritRolls && !crit; ++roll)
                {
                    crit = p->Combat().IsSpellCrit(target, spell, mask, BASE_ATTACK, type);
                }
                if (!crit)
                {
                    bonus = b;
                }
            }
            p->SetFloatValue(field, sheet);
            return bonus;
        }

        /**
         * What the three scenarios share: a human priest (StagedCasterScenario with CLASS_PRIEST) staged to level 85,
         * his first talent a Shadow one, which makes Shadow his primary tree and teaches its mastery, Shadow Orb Power
         * (77486), Shadow Power (87327) and its primary spells; Precision (13843, +6% spell hit) put on him before each
         * cast, so that nothing he casts misses a level 85 Camel. Every holder of his that can proc is fingerprinted,
         * and so is every holder a step puts on him or on a Camel.
         */
        class PriestShadowControlScenario : public StagedCasterScenario
        {
        public:
            PriestShadowControlScenario(char const* name, int order, char const* ownCategory)
                : StagedCasterScenario(name, order, ownCategory, CLASS_PRIEST) {}

        protected:
            static constexpr uint32 kPrecision = 13843;

            /// The Shadow tree's talents the stage learns, by talent id.
            static constexpr uint32 kDarkness = 9032;
            static constexpr uint32 kImprovedPain = 9036;
            static constexpr uint32 kVeiledShadows = 9046;
            static constexpr uint32 kImprovedScream = 9040;
            static constexpr uint32 kImprovedMindBlast = 9042;
            static constexpr uint32 kImprovedPlague = 9062;
            static constexpr uint32 kShadowformTalent = 9064;
            static constexpr uint32 kPhantasmTalent = 9068;
            static constexpr uint32 kSilenceTalent = 9052;

            uint32 CasterAura() const override { return kPrecision; }
            bool TakesDamage() const override { return true; }

            /// A cast is read once it has had its effect and before the next cast step starts: a step's logs are
            /// looked for only in its own windows, which end where the next step's begin.
            uint32 CastReadMs() const override { return kControlReadMs; }
            static constexpr uint32 kControlReadMs = 1500;

            /// What ReadOwn kept of step k under `name`; kUnread when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return kUnread;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? kUnread : i->second;
            }
            static constexpr int64 kUnread = -2;

            /// `value` as the record shows it: `unread` for kUnread.
            static std::string Shown(int64 value)
            {
                return value == kUnread ? std::string("unread") : std::to_string(value);
            }

            /// The value of effect `index` of `spell` in the client's data; 0 when the store lacks the spell.
            static int64 DataValue(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(info->CalculateSimpleValue(index)) : 0;
            }

            /// The whole yards between two units; -1 when one is missing.
            static int64 Yards(Unit* a, Unit* b)
            {
                return a && b ? int64(a->Where().DistanceTo(b->Where())) : -1;
            }

            /// The prints every scenario of the file needs: Precision, the mastery that procs and its orb.
            static std::vector<SpellPrint> CommonPrints()
            {
                return {
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 77486: 49 fields, fnv 87660cda
                    { 77486, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1069128090 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 77487 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 145 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 77487: 26 fields, fnv 8e2712b3
                    { 77487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * What the three scenarios share: a human priest (StagedCasterScenario with CLASS_PRIEST) staged to level 85,
         * his first talent a Shadow one, which makes Shadow his primary tree and teaches its mastery, Shadow Orb Power
         * (77486), Shadow Power (87327) and its primary spells; Precision (13843, +6% spell hit) put on him before each
         * cast, so that nothing he casts misses a level 85 Camel, and the crit aura (23434) held at -100, so that
         * nothing he casts crits. Every holder of his that can proc is fingerprinted, and so is every holder a step
         * puts on him or on a Camel.
         */
        class PriestShadowSpellsScenario : public StagedCasterScenario
        {
        public:
            PriestShadowSpellsScenario(char const* name, int order, char const* ownCategory)
                : StagedCasterScenario(name, order, ownCategory, CLASS_PRIEST) {}

        protected:
            static constexpr uint32 kPrecision = 13843;

            /// The Shadow tree's talents the stage learns, by talent id.
            static constexpr uint32 kDarkness = 9032;
            static constexpr uint32 kImprovedPain = 9036;
            static constexpr uint32 kVeiledShadows = 9046;
            static constexpr uint32 kImprovedScream = 9040;
            static constexpr uint32 kImprovedMindBlast = 9042;
            static constexpr uint32 kImprovedPlague = 9062;
            static constexpr uint32 kShadowformTalent = 9064;

            uint32 CasterAura() const override { return kPrecision; }
            int32 NonCritAuraPoints() const override { return -kCritAuraPoints; }

            /// A cast is read once it has had its effect and before the next cast step starts: a step's logs are
            /// looked for only in its own windows, which end where the next step's begin.
            uint32 CastReadMs() const override { return kSpellsReadMs; }
            static constexpr uint32 kSpellsReadMs = 1500;

            /// What ReadOwn kept of step k under `name`; kUnread when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return kUnread;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? kUnread : i->second;
            }
            static constexpr int64 kUnread = -2;

            /// `value` as the record shows it: `unread` for kUnread, `none` for -1.
            static std::string Shown(int64 value)
            {
                return value == kUnread ? std::string("unread") : value == -1 ? std::string("none") : std::to_string(value);
            }

            /// The value of effect `index` of `spell` in the client's data; 0 when the store lacks the spell.
            static int64 DataValue(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(info->CalculateSimpleValue(index)) : 0;
            }

            /// `a` per `scale` of `b`, rounded to the nearest; -1 when `b` is not above 0.
            static int64 Ratio(int64 a, int64 b, int64 scale)
            {
                return b > 0 ? (a * scale + b / 2) / b : -1;
            }

            /// The whole yards between two units; -1 when one is missing.
            static int64 Yards(Unit* a, Unit* b)
            {
                return a && b ? int64(a->Where().DistanceTo(b->Where())) : -1;
            }

            /// One damage log of a spell he dealt: the unit it hit, the damage before that unit's absorbs and resists,
            /// and whether it was a critical hit.
            struct HitLog
            {
                uint64 target;
                int64 whole;
                bool crit;
            };

            /// The SMSG_SPELLNONMELEEDAMAGELOG logs of `spell` that `attacker` dealt in step k's windows, in order.
            std::vector<HitLog> HitLogsOf(uint32 k, uint32 spell, uint64 attacker) const
            {
                std::vector<HitLog> hits;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellDamageLog log;
                    if (packet.opcode != SMSG_SPELLNONMELEEDAMAGELOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.attacker != attacker || log.spell != spell)
                    {
                        continue;
                    }
                    HitLog hit = { log.target, int64(log.damage) + int64(log.absorb) + int64(log.resist),
                                   (log.hitInfo & 0x2) != 0 };
                    hits.push_back(hit);
                }
                return hits;
            }

            /// The Shadow tree's first seven talents the plague and the form need: thirteen points, the tier of
            /// Improved Devouring Plague and of Shadowform both reached.
            static std::vector<std::pair<uint32, uint32> > PlagueTalents()
            {
                return { { kDarkness, 0 }, { kImprovedPain, 1 }, { kVeiledShadows, 1 }, { kImprovedScream, 1 },
                         { kImprovedMindBlast, 2 }, { kImprovedPlague, 1 }, { kShadowformTalent, 0 } };
            }

            /// The spells every scenario of the file reaches: Precision and the crit aura, the mastery that procs and
            /// its orb.
            static std::vector<SpellPrint> CommonPrints()
            {
                return {
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77486: 49 fields, fnv 87660cda
                    { 77486, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1069128090 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 77487 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 145 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 77487: 26 fields, fnv 8e2712b3
                    { 77487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * What the two scenarios share: a human priest (StagedCasterScenario with CLASS_PRIEST) staged to level 85, his
         * first talent a Shadow one, which makes Shadow his primary tree and teaches its mastery, Shadow Orb Power
         * (77486), Shadow Power (87327) and its primary spells, Mind Flay among them; Precision (13843, +6% spell hit)
         * put on him before each cast so that no cast misses the level 85 Camel, and the crit aura (23434) held at -100
         * so that no cast crits unless its step asks. No spell power is staged. The talents before a talent of a higher
         * tier are the filler the tree's rule asks for (five points of the tree for each tier above the first), twenty
         * points: Veiled Shadows 2, Improved Shadow Word: Pain 2, Darkness 3, Improved Psychic Scream 2, Improved Mind
         * Blast 3, Improved Devouring Plague 2, Twisted Faith 2, Phantasm 2, Shadowform 1 and Silence 1. Every holder
         * of them that can proc is fingerprinted: a talent rank has the proc flags of the client's data or those of the
         * spell_proc_event row of the first rank of its chain, so Improved Devouring Plague's second rank (63626, row
         * 63625, 0x10000) and Phantasm's (47570, row 47569, 0x4000) are, and the rest of the filler is not.
         */
        class PriestVampiricScenario : public StagedCasterScenario
        {
        public:
            PriestVampiricScenario(char const* name, int order, char const* ownCategory)
                : StagedCasterScenario(name, order, ownCategory, CLASS_PRIEST) {}

        protected:
            static constexpr uint32 kMindBlast = 8092;
            static constexpr uint32 kShadowWordPain = 589;
            static constexpr uint32 kVampiricTouch = 34914;
            static constexpr uint32 kVampiricEmbrace = 15286;
            static constexpr uint32 kEmbraceHeal = 15290;
            static constexpr uint32 kMindSear = 48045;
            static constexpr uint32 kMindSearTick = 49821;
            static constexpr uint32 kMindFlay = 15407;
            static constexpr uint32 kReplenishment = 57669;
            static constexpr uint32 kPrecision = 13843;

            /// The Shadow tree's talents the stage learns, by talent id.
            static constexpr uint32 kVeiledShadows = 9046;
            static constexpr uint32 kImprovedPain = 9036;
            static constexpr uint32 kDarkness = 9032;
            static constexpr uint32 kImprovedScream = 9040;
            static constexpr uint32 kImprovedMindBlast = 9042;
            static constexpr uint32 kImprovedPlague = 9062;
            static constexpr uint32 kTwistedFaith = 11673;
            static constexpr uint32 kPhantasm = 9068;
            static constexpr uint32 kShadowformTalent = 9064;
            static constexpr uint32 kSilenceTalent = 9052;
            static constexpr uint32 kVampiricEmbraceTalent = 9054;
            static constexpr uint32 kMindMelt = 9060;
            static constexpr uint32 kParalysis = 11663;
            static constexpr uint32 kVampiricTouchTalent = 9074;
            static constexpr uint32 kSinAndPunishmentTalent = 11605;

            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendSide = 4.0f;

            uint32 CasterAura() const override { return kPrecision; }
            int32 NonCritAuraPoints() const override { return -kCritAuraPoints; }

            /// A cast is read once its 1.5 s cast has landed and before the next cast step starts: a step's logs are
            /// looked for only in its own windows, which end where the next step's begin.
            uint32 CastReadMs() const override { return kVampiricCastReadMs; }
            static constexpr uint32 kVampiricCastReadMs = 1800;

            /// The filler the tree's rule asks for before a talent of tier 3: twenty points.
            static std::vector<std::pair<uint32, uint32> > Filler()
            {
                return { { kVeiledShadows, 1 }, { kImprovedPain, 1 }, { kDarkness, 2 }, { kImprovedScream, 1 },
                         { kImprovedMindBlast, 2 }, { kImprovedPlague, 1 }, { kTwistedFaith, 1 }, { kPhantasm, 1 },
                         { kShadowformTalent, 0 }, { kSilenceTalent, 0 } };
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

            /// `value` as text: unread for -2, none for -1.
            static std::string Shown(int64 value)
            {
                return value == -2 ? std::string("unread") : value == -1 ? std::string("none") : std::to_string(value);
            }

            /// The value of effect `index` of `spell` in the client's data; 0 when the store lacks the spell.
            static int64 DataValue(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(info->CalculateSimpleValue(index)) : 0;
            }

            /// `a` per `scale` of `b`, rounded to the nearest; -1 when `b` is not above 0.
            static int64 Ratio(int64 a, int64 b, int64 scale)
            {
                return b > 0 ? (a * scale + b / 2) / b : -1;
            }

            /// The yards between two units; -1 when one is missing.
            static int64 Yards(Unit* a, Unit* b)
            {
                return a && b ? int64(a->Where().DistanceTo(b->Where())) : -1;
            }

            /// The SMSG_SPELLHEALLOG logs of one spell that healed one unit: how many came and what they healed.
            struct HealRead
            {
                uint32 logs = 0;
                int64 healed = 0;
            };

            /// The logs of `spell` that healed the unit `guid` in step k's windows.
            HealRead HealsOf(uint32 k, uint32 spell, uint64 guid) const
            {
                HealRead heals;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellHealLog log;
                    if (packet.opcode != SMSG_SPELLHEALLOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellHealLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != spell || log.target != guid)
                    {
                        continue;
                    }
                    ++heals.logs;
                    heals.healed += int64(log.heal);
                }
                return heals;
            }

            /// One entry of an SMSG_PERIODICAURALOG: its amount and whether it is a critical hit.
            struct Tick
            {
                uint32 amount;
                bool crit;
            };

            /// The entries of aura type `aura` of the SMSG_PERIODICAURALOG logs of `spell` about the unit `guid` in step
            /// k's windows, in order.
            std::vector<Tick> TicksOn(uint32 k, uint32 spell, uint64 guid, uint32 aura) const
            {
                std::vector<Tick> ticks;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::PeriodicAuraLog log;
                    if (packet.opcode != SMSG_PERIODICAURALOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadPeriodicAuraLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != spell || log.target != guid)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                    {
                        if (entry.aura == aura)
                        {
                            Tick tick = { entry.amount, entry.critical != 0 };
                            ticks.push_back(tick);
                        }
                    }
                }
                return ticks;
            }

            /// The spells every scenario of the file reaches: Precision and the crit aura, the mastery that procs and
            /// its orb, and the two ranks of the filler whose chain's first rank has a spell_proc_event row.
            static std::vector<SpellPrint> CommonPrints()
            {
                return {
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77486: 49 fields, fnv 87660cda
                    { 77486, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1069128090 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 77487 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 145 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 77487: 26 fields, fnv 8e2712b3
                    { 77487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63626: 26 fields, fnv 59879582
                    { 63626, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47570: 26 fields, fnv 09413850
                    { 47570, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }
}

#endif
