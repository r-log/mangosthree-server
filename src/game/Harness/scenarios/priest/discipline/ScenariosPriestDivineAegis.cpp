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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestDivineAegis.cpp
 * @brief The priest's Divine Aegis and Focused Will scenarios, orders 1203 and 1214: the shields his critical heals and
 * every heal of his Prayer of Healing make, each added onto what is left of his own, the sum held to 40% of his maximum
 * health but never below either shield, beside another priest's shield that stays as it is; and Focused Will from a
 * hit greater than its percent of his health or from a critical hit, once for a hit that is both. Also order 1200, the
 * order a hit spends Divine Aegis and an older Power Word: Shield in, with the amounts the clients are sent, and
 * order 1215, the heal his procs see: the whole heal, before the healed unit's heal absorbs and before overheal, as
 * the Divine Aegis each makes shows.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /// One SMSG_AURA_UPDATE as BuildAuraUpdatePacket writes it, read back: its target's raw guid, its spell (0 for
        /// a slot emptied), its caster's raw guid (0 when the flags say the target cast it) and, for a record whose
        /// flags send the amounts, the amount of effect 0.
        struct AegisUpdateRead
        {
            uint64 target = 0;
            uint64 caster = 0;
            uint32 spell = 0;
            bool amountSent = false;
            int32 amount = 0;
        };

        /// The packed guid at `pos` in `payload`, `pos` moved past it; false when the payload ends inside it.
        bool ReadPackedGuid(std::vector<uint8> const& payload, size_t& pos, uint64& guid)
        {
            if (pos >= payload.size())
            {
                return false;
            }
            const uint8 mask = payload[pos++];
            guid = 0;
            for (uint32 bit = 0; bit < 8; ++bit)
            {
                if (mask & (1u << bit))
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

        /// The little-endian word of `bytes` bytes at `pos`, `pos` moved past it; false when the payload ends first.
        bool ReadWord(std::vector<uint8> const& payload, size_t& pos, uint32 bytes, uint32& value)
        {
            if (pos + bytes > payload.size())
            {
                return false;
            }
            value = 0;
            for (uint32 i = 0; i < bytes; ++i)
            {
                value |= uint32(payload[pos++]) << (i * 8);
            }
            return true;
        }

        /// `payload` read as one aura update: the target's packed guid, the slot and the spell, then for a record the
        /// flags (uint16), the level, the stack, the caster's packed guid unless the flags hold 0x08 (the target cast
        /// it), the two durations when they hold 0x20, and an amount per effect bit when they hold 0x40. False when
        /// the bytes are not one such update.
        bool ReadAegisUpdate(std::vector<uint8> const& payload, AegisUpdateRead& read)
        {
            size_t pos = 0;
            uint32 slot = 0, spell = 0, flags = 0, level = 0, stack = 0;
            if (!ReadPackedGuid(payload, pos, read.target) || !ReadWord(payload, pos, 1, slot) ||
                !ReadWord(payload, pos, 4, spell))
            {
                return false;
            }
            read.spell = spell;
            if (pos == payload.size())
            {
                return spell == 0;
            }
            if (!ReadWord(payload, pos, 2, flags) || !ReadWord(payload, pos, 1, level) ||
                !ReadWord(payload, pos, 1, stack))
            {
                return false;
            }
            read.caster = 0;
            if (!(flags & 0x08) && !ReadPackedGuid(payload, pos, read.caster))
            {
                return false;
            }
            uint32 duration = 0;
            if ((flags & 0x20) && (!ReadWord(payload, pos, 4, duration) || !ReadWord(payload, pos, 4, duration)))
            {
                return false;
            }
            if (flags & 0x40)
            {
                for (uint32 effect = 0; effect < 3; ++effect)
                {
                    uint32 amount = 0;
                    if ((flags & (1u << effect)) && !ReadWord(payload, pos, 4, amount))
                    {
                        return false;
                    }
                    if (effect == 0 && (flags & 1u))
                    {
                        read.amountSent = true;
                        read.amount = int32(amount);
                    }
                }
            }
            return pos == payload.size();
        }

        /**
         * The base of the priest's Divine Aegis and Focused Will scenarios: a human priest (StagedCasterScenario with
         * CLASS_PRIEST) staged to level 85 with Improved Power Word: Shield 2 (talent 10736, rank index 1, spell 14768)
         * as his first talent, which makes Discipline (760) his primary tree and so teaches Shield Discipline (77484),
         * and the scenario's own talent learned as a talent rank, the Camel ten yards in front of him.
         */
        class PriestDisciplineProcScenario : public StagedCasterScenario
        {
        public:
            PriestDisciplineProcScenario(char const* name, int order, char const* ownCategory)
                : StagedCasterScenario(name, order, ownCategory, CLASS_PRIEST) {}

        protected:
            static constexpr uint32 kImprovedShieldTalent = 10736;
            static constexpr uint32 kImprovedShieldRankIndex = 1;
            static constexpr uint32 kStepMs = 1000;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedShieldTalent, kImprovedShieldRankIndex } };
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

            /// The value of effect `index` of `spell` in the client's data; 0 when the store lacks the spell.
            static int64 DataValue(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(info->CalculateSimpleValue(index)) : 0;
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

        /**
         * S1203 `priest-divine-aegis`: his critical heals and every heal of his Prayer of Healing make a Divine Aegis
         * (47753) on the unit healed, his rank's percent of the whole heal, overheal included, raised by his Shield
         * Discipline mastery and added onto what is left of his own shield there, the sum held to kCapPercent of his
         * maximum health but never below what was left nor below the new shield; a normal heal of another spell makes
         * none, and another priest's shield on him stays its own.
         * Staged as PriestDisciplineProcScenario stages him, with Divine Aegis 3 (47515) learned as a talent rank, the
         * Mastery passive (86475), so his mastery is its 8 points, and kSpellPower spell power. Once he is staged, a
         * second harness player, a human priest, is spawned kOtherOffset yards to his side; his Divine Aegis is put on
         * the first priest by call at step 1, at kOtherAegis, for kAegisMs. Each heal is his triggered cast of the
         * spell at himself, his spell crit held first by Increased Critical Spell (23434) at +kCritAuraPoints for a
         * heal that must crit and at -kCritAuraPoints for one that must not. Steps, each a wait whose heal comes right
         * after it acts:
         *  1. the other priest's shield put on him; his health set to half his maximum; a critical Flash Heal (2061);
         *  2. his health at his maximum, so the heal is all overheal; a critical Flash Heal;
         *  3. his health at half; a normal Prayer of Healing (596);
         *  4. his health at half; a normal Flash Heal;
         *  5. his health at half; a critical Flash Heal, whose shield takes the sum past the cap;
         *  6. his own shield set by call to the cap + kAboveCap; his health at half; a normal Prayer of Healing, whose
         *     addition leaves it as it is.
         *
         * `divineAegis`: `heal=<the heal of each step's heal log he sent himself, `c` added for a crit; none>,
         * aegis=<his own 47753's effect 0 amount at each step's read; none>,other=<the other priest's 47753 amount on
         * him at step 6's read; none>`. With R = 47515's effect 0 percent and M = his Shield Discipline holder's
         * amount, both read at step 1, F(h) = h x R x (100 + M) / 10000 and Add(left, fresh) = the largest of left,
         * fresh and the smaller of left + fresh and the cap, the cap kCapPercent of his maximum health at the step: OK
         * when R and M are positive, every heal log came with its crit as wanted, step 2's heal was all overheal, his
         * own shields are F(h1), Add(F(h1), F(h2)), Add(that, F(h3)), the same again, Add(that, F(h5)), which is the
         * cap, then Add(the shield set at step 6, F(h6)), which is that shield, each the one holder of his own there,
         * each step that made one told him that amount in its last 47753 update of his own, step 4 sent no 47753 of
         * his, and the other priest's shield holds kOtherAegis at step 6's read.
         */
        class PriestDivineAegis : public PriestDisciplineProcScenario
        {
        public:
            PriestDivineAegis() : PriestDisciplineProcScenario("priest-divine-aegis", 1203, "divineAegis") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDivineAegisRank3, kMasteryPassive }; }
            int32 SpellPower() const override { return kSpellPower; }
            bool Heals() const override { return true; }

            void AfterStage(Player& /*p*/) override
            {
                m_other = ObjectGuid();
                const float y = P0.y + kOtherOffset;
                if (Player* other = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST))
                {
                    m_other = other->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 14768: 49 fields, fnv ffd3938f
                    { 14768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 77484: 49 fields, fnv cac7b251
                    { 77484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 86475: 26 fields, fnv d7de8265
                    { 86475, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47515: 26 fields, fnv 910e1656
                    { 47515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47753: 26 fields, fnv ed7ce762
                    { 47753, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 2061: 26 fields, fnv b42e3764
                    { 2061, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1060739482 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 596: 49 fields, fnv 10ec7be4
                    { 596, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1051595899 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 21 }, { "eff0.ImplicitTarget_1", 37 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 98367 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 98367: 26 fields, fnv 31cc8cad
                    { 98367, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Seen& seen = st.seen[k];
                Player* other = m_other ? sPlayerRegistry.Find(m_other) : NULL;
                if (atRead)
                {
                    seen.reads["aegis"] = AegisOf(p, p->GetObjectGuid());
                    seen.reads["ownHolders"] = HoldersOf(p, p->GetObjectGuid());
                    seen.reads["other"] = other ? AegisOf(p, other->GetObjectGuid()) : -1;
                    seen.reads["maxHealth"] = p->GetMaxHealth();
                    m_rec.Note("his own " + U(kAegis) + " " + std::to_string(seen.reads["aegis"]) + " (" +
                               std::to_string(seen.reads["ownHolders"]) + " holder(s) of his own), the other " +
                               "priest's " +
                               (other ? std::to_string(seen.reads["other"]) : std::string("(no other priest)")) +
                               " (-1 for none); his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()));
                    return;
                }
                if (k == 0)
                {
                    ReadTheData(seen, p);
                    if (other)
                    {
                        PutReadyAura(p, kAegis, kAegisMs, other);
                        if (Aura* aura = AegisAura(p, other->GetObjectGuid()))
                        {
                            aura->GetModifier()->m_amount = kOtherAegis;
                        }
                    }
                    seen.reads["otherPut"] = other ? AegisOf(p, other->GetObjectGuid()) : -1;
                    m_rec.Note("the other priest's " + U(kAegis) + " put on him: " +
                               std::to_string(seen.reads["otherPut"]) + " (-1 for none)");
                }
                Heal const& heal = kHeals[k];
                if (heal.aboveCap)
                {
                    const int64 cap = int64(p->GetMaxHealth()) * kCapPercent / 100;
                    if (Aura* own = AegisAura(p, p->GetObjectGuid()))
                    {
                        own->GetModifier()->m_amount = int32(cap + kAboveCap);
                    }
                    seen.reads["setAbove"] = AegisOf(p, p->GetObjectGuid());
                    m_rec.Note("his own " + U(kAegis) + " set by call to " + std::to_string(seen.reads["setAbove"]) +
                               " (-1 for none), the cap " + std::to_string(cap) + " + " + std::to_string(kAboveCap));
                }
                p->SetHealth(heal.full ? p->GetMaxHealth() : p->GetMaxHealth() / 2);
                HoldCrit(p, heal.crit);
                seen.reads["healthBefore"] = p->GetHealth();
                p->CastSpell(p, heal.spell, true);
                m_rec.Note("his health " + std::to_string(seen.reads["healthBefore"]) + " of " +
                           U(p->GetMaxHealth()) + ", his spell crit held at " +
                           std::to_string(heal.crit ? kCritAuraPoints : -kCritAuraPoints) + "; he casts " +
                           U(heal.spell) + " at himself, triggered; his own " + U(kAegis) + " right after: " +
                           std::to_string(AegisOf(p, p->GetObjectGuid())) + " (-1 for none)");
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const uint64 self = st.player.GetRawValue();
                const int64 rank = Kept(st, 0, "rank");
                const int64 mastery = Kept(st, 0, "mastery");
                std::string heals, aegis, wanted, shown, overheals;
                bool ok = rank > 0 && mastery > 0 && Kept(st, 0, "otherPut") == kOtherAegis;
                int64 sum = 0;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    HealRead const read = HealOf(k, self);
                    const int64 own = Kept(st, k, "aegis");
                    const int64 cap = Kept(st, k, "maxHealth") * kCapPercent / 100;
                    if (kHeals[k].aboveCap)
                    {
                        sum = Kept(st, k, "setAbove");
                        ok = ok && sum == cap + kAboveCap;
                    }
                    if (kHeals[k].shield && read.seen)
                    {
                        const int64 fresh = int64(read.heal) * rank * (100 + mastery) / 10000;
                        sum = std::max(std::max(sum, fresh), std::min(sum + fresh, cap));
                    }
                    const int64 told = LastOwnUpdate(k, self);
                    ok = ok && read.seen && read.crit == kHeals[k].crit && own == sum &&
                         Kept(st, k, "ownHolders") == 1 && (kHeals[k].shield ? told == sum : told == -1) &&
                         (k != kCapStep || own == cap);
                    const std::string sep = k ? "/" : "";
                    heals += sep + (read.seen ? U(read.heal) + (read.crit ? "c" : "") : std::string("none"));
                    aegis += sep + (own >= 0 ? std::to_string(own) : std::string("none"));
                    wanted += sep + std::to_string(sum);
                    shown += sep + (told >= 0 ? std::to_string(told) : std::string("none"));
                    overheals += sep + (read.seen ? U(read.overheal) : std::string("none"));
                }
                const HealRead full = HealOf(kFullHealthStep, self);
                ok = ok && full.seen && full.heal > 0 && full.overheal == full.heal;
                const int64 otherLeft = Kept(st, kSteps - 1, "other");
                ok = ok && otherLeft == kOtherAegis;
                const int64 maxHealth = Kept(st, 0, "maxHealth");

                const std::string value = "heal=" + heals + ",aegis=" + aegis + ",other=" +
                                          (otherLeft >= 0 ? std::to_string(otherLeft) : std::string("none"));
                const std::string detail =
                    "Divine Aegis " + std::to_string(rank) + "% of the heal, Shield Discipline " +
                    std::to_string(mastery) + "% (mastery " + std::to_string(Kept(st, 0, "masteryCentipoints")) +
                    " hundredths of a point), his maximum health " + std::to_string(maxHealth) + ", the cap " +
                    std::to_string(kCapPercent) + "% of it, " + std::to_string(maxHealth * kCapPercent / 100) +
                    "; the overheal of each heal " + overheals + "; his own shield set at step 6 to " +
                    std::to_string(Kept(st, kSteps - 1, "setAbove")) + "; wanted his own shields " + wanted +
                    ", the cap met at step 5, the clients told " + shown + ", the other priest's " +
                    std::to_string(kOtherAegis) + " kept";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kAegis = 47753;
            static constexpr uint32 kDivineAegisRank3 = 47515;
            static constexpr uint32 kShieldDiscipline = 77484;
            static constexpr uint32 kMasteryPassive = 86475;
            static constexpr uint32 kFlashHeal = 2061;
            static constexpr uint32 kPrayerOfHealing = 596;
            static constexpr int32 kSpellPower = 2000;
            static constexpr int32 kAegisMs = 15000;
            static constexpr int32 kOtherAegis = 1000;
            static constexpr int64 kCapPercent = 40;
            static constexpr int64 kAboveCap = 1000;
            static constexpr float kOtherOffset = 4.0f;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kFullHealthStep = 1;
            static constexpr uint32 kCapStep = 4;

            /// One step's heal: its spell, whether it must crit, whether his health is at its maximum first (else at
            /// half), whether it makes a shield, and whether his own shield is set above his cap by call first.
            struct Heal
            {
                uint32 spell;
                bool crit;
                bool full;
                bool shield;
                bool aboveCap;
            };
            static constexpr Heal kHeals[kSteps] =
            {
                { kFlashHeal, true, false, true, false },
                { kFlashHeal, true, true, true, false },
                { kPrayerOfHealing, false, false, true, false },
                { kFlashHeal, false, false, false, false },
                { kFlashHeal, true, false, true, false },
                { kPrayerOfHealing, false, false, true, true },
            };

            ObjectGuid m_other;                 ///< the other priest, spawned after the stage

            /// The heal log of a step's heal he sent himself.
            struct HealRead
            {
                bool seen = false;
                uint32 heal = 0;
                uint32 overheal = 0;
                bool crit = false;
            };

            /// `unit`'s holder of 47753 whose caster is `caster`, effect 0's aura; NULL when there is none.
            static Aura* AegisAura(Unit* unit, ObjectGuid caster)
            {
                SpellAuraHolder* holder = unit->Auras().GetSpellAuraHolder(kAegis, caster);
                return holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
            }

            /// The effect 0 amount of `unit`'s holder of 47753 whose caster is `caster`; -1 when there is none.
            static int64 AegisOf(Unit* unit, ObjectGuid caster)
            {
                Aura* aura = AegisAura(unit, caster);
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// How many holders of 47753 whose caster is `caster` `unit` holds.
            static int64 HoldersOf(Unit const* unit, ObjectGuid caster)
            {
                int64 count = 0;
                UnitAuras::SpellAuraHolderConstBounds bounds = unit->Auras().GetSpellAuraHolderBounds(kAegis);
                for (UnitAuras::SpellAuraHolderMap::const_iterator i = bounds.first; i != bounds.second; ++i)
                {
                    count += i->second->GetCasterGuid() == caster ? 1 : 0;
                }
                return count;
            }

            /// His spell crit held by Increased Critical Spell at +kCritAuraPoints when `crit`, at -kCritAuraPoints
            /// otherwise; a holder of it at other points is taken off first.
            static void HoldCrit(Player* p, bool crit)
            {
                int32 points = crit ? kCritAuraPoints : -kCritAuraPoints;
                Aura const* aura = p->Auras().GetAura(kCritAura, EFFECT_INDEX_0);
                if (aura && aura->GetModifier()->m_amount == points)
                {
                    return;
                }
                if (aura)
                {
                    p->Auras().RemoveAurasDueToSpell(kCritAura);
                }
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
            }

            /// Before the first heal: Divine Aegis's percent (47515's effect 0), his Shield Discipline holder's amount
            /// and his mastery, kept in `seen`, and noted.
            void ReadTheData(Seen& seen, Player* p)
            {
                SpellAuraHolder* discipline = p->Auras().GetSpellAuraHolder(kShieldDiscipline);
                Aura* masteryAura = discipline ? discipline->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                seen.reads["rank"] = DataValue(kDivineAegisRank3, EFFECT_INDEX_0);
                seen.reads["mastery"] = masteryAura ? int64(masteryAura->GetModifier()->m_amount) : 0;
                seen.reads["masteryCentipoints"] = int64(p->GetFloatValue(PLAYER_MASTERY) * 100.0f + 0.5f);
                m_rec.Note("Divine Aegis " + std::to_string(seen.reads["rank"]) + "%; " + U(kShieldDiscipline) +
                           " holding " + std::to_string(seen.reads["mastery"]) + "; mastery " +
                           std::to_string(seen.reads["masteryCentipoints"]) + " hundredths of a point");
            }

            /// The first heal log of step k's heal he sent himself.
            HealRead HealOf(uint32 k, uint64 self) const
            {
                HealRead read;
                std::vector<Recorder::Seen const*> packets = StepPackets(k);
                for (size_t i = 0; i < packets.size() && !read.seen; ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i]->opcode == SMSG_SPELLHEALLOG && !packets[i]->payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i]->payload[0], packets[i]->payload.size(), log) &&
                        log.spell == kHeals[k].spell && log.target == self && log.caster == self)
                    {
                        read.seen = true;
                        read.heal = log.heal;
                        read.overheal = log.overheal;
                        read.crit = log.critical != 0;
                    }
                }
                return read;
            }

            /// The effect 0 amount of the last 47753 update for him of his own shield in step k's windows; -1 when none
            /// came.
            int64 LastOwnUpdate(uint32 k, uint64 self) const
            {
                int64 told = -1;
                std::vector<Recorder::Seen const*> packets = StepPackets(k);
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    AegisUpdateRead update;
                    if (packets[i]->opcode == SMSG_AURA_UPDATE && ReadAegisUpdate(packets[i]->payload, update) &&
                        update.target == self && update.spell == kAegis &&
                        (update.caster == 0 || update.caster == self) && update.amountSent)
                    {
                        told = update.amount;
                    }
                }
                return told;
            }
        };

        /**
         * S1214 `priest-focused-will`: Focused Will gives its buff for a hit he takes whose damage is greater than the
         * first rank's percent of his maximum health, and for a critical hit, whatever its damage. Staged as
         * PriestDisciplineProcScenario stages him, with Focused Will 2 (45243) learned as a talent rank. Each hit is
         * the proc call the Camel's melee hit makes on its victim (UnitAuras::ProcDamageAndSpell with the melee hit's flags,
         * its kind and its damage after absorbs), his health set to its maximum and his Focused Will (45242) taken off
         * him by call first. With P the first rank's effect 1 percent (45234) and T his maximum health x P / 100,
         * truncated, read at step 1, steps, each a wait whose hit comes right after it acts:
         *  1. a normal hit of T, which is not greater than P% of his health;
         *  2. a normal hit of T + 1, which is;
         *  3. a critical hit of kCritPercent of his maximum health;
         *  4. a critical hit of T + 1, both critical and greater: one proc, so one stack of a buff that stacks to 2.
         *
         * `focusedWill`: `took=<the stacks of his 45242 right after each step's hit; none>`. OK when the percent read
         * is positive and the steps read none, 1, 1 and 1.
         */
        class PriestFocusedWill : public PriestDisciplineProcScenario
        {
        public:
            PriestFocusedWill() : PriestDisciplineProcScenario("priest-focused-will", 1214, "focusedWill") {}

        protected:
            std::vector<uint32> Spells() const override { return { kFocusedWillRank2 }; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 14768: 49 fields, fnv ffd3938f
                    { 14768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 77484: 49 fields, fnv cac7b251
                    { 77484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 45243: 26 fields, fnv 49509179
                    { 45243, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 77449404560 }, { "eff0.EffectTriggerSpell", 45242 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 45242: 26 fields, fnv a3145923
                    { 45242, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4966134988432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Seen& seen = st.seen[k];
                if (atRead)
                {
                    seen.reads["stacksAtRead"] = StacksOf(p);
                    return;
                }
                if (k == 0)
                {
                    seen.reads["percent"] = DataValue(kFocusedWillRank1, EFFECT_INDEX_1);
                    seen.reads["maxHealth"] = p->GetMaxHealth();
                    seen.reads["threshold"] = seen.reads["maxHealth"] * std::max<int64>(seen.reads["percent"], 0) / 100;
                }
                const int64 threshold = Kept(st, 0, "threshold");
                p->SetHealth(p->GetMaxHealth());
                p->Auras().RemoveAurasDueToSpell(kFocusedWillBuff);
                Hit const& hit = kHits[k];
                const bool crit = hit.crit;
                const uint32 damage = hit.light ? uint32(uint64(p->GetMaxHealth()) * kCritPercent / 100)
                                                : uint32(threshold + hit.overThreshold);
                const uint32 procEx = crit ? uint32(PROC_EX_CRITICAL_HIT) : uint32(PROC_EX_NORMAL_HIT);
                seen.reads["damage"] = damage;
                target->Auras().ProcDamageAndSpell(p, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                                           PROC_FLAG_TAKEN_MELEE_HIT | PROC_FLAG_TAKEN_ANY_DAMAGE, procEx, damage,
                                           BASE_ATTACK, NULL, 0);
                seen.reads["stacks"] = StacksOf(p);
                m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + "; the Camel's " +
                           (crit ? "critical" : "normal") + " melee hit of " + U(damage) + " reaches his procs; his " +
                           U(kFocusedWillBuff) + " right after: " + std::to_string(seen.reads["stacks"]) +
                           " stack(s)");
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const int64 wanted[kSteps] = { 0, 1, 1, 1 };
                const int64 percent = Kept(st, 0, "percent");
                bool ok = percent > 0;
                std::string took, damages;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    const int64 stacks = Kept(st, k, "stacks");
                    ok = ok && stacks == wanted[k];
                    const std::string sep = k ? "/" : "";
                    took += sep + (stacks > 0 ? std::to_string(stacks) : std::string("none"));
                    damages += sep + std::to_string(Kept(st, k, "damage"));
                }
                const std::string value = "took=" + took;
                const std::string detail =
                    "Focused Will's percent " + std::to_string(percent) + "% of his maximum health " +
                    std::to_string(Kept(st, 0, "maxHealth")) + ", " + std::to_string(Kept(st, 0, "threshold")) +
                    " not passed; the hits " + damages + ", the last two crits; wanted took=none/1/1/1";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFocusedWillRank1 = 45234;
            static constexpr uint32 kFocusedWillRank2 = 45243;
            static constexpr uint32 kFocusedWillBuff = 45242;
            static constexpr uint64 kCritPercent = 5;
            static constexpr size_t kSteps = 4;

            /// One step's hit: whether it is critical, and its damage: kCritPercent of his maximum health when `light`,
            /// else T + `overThreshold`.
            struct Hit
            {
                bool crit;
                bool light;
                uint32 overThreshold;
            };
            static constexpr Hit kHits[kSteps] =
            {
                { false, false, 0 },
                { false, false, 1 },
                { true, true, 0 },
                { true, false, 1 },
            };

            /// The stacks of his 45242; 0 when he holds none.
            static int64 StacksOf(Player* p)
            {
                SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kFocusedWillBuff);
                return holder ? int64(holder->GetStackAmount()) : 0;
            }
        };

        /// One SMSG_AURA_UPDATE as BuildAuraUpdatePacket writes it, read back: its target's raw guid, its slot, its
        /// spell (0 for a slot emptied) and, for a record whose flags send the amounts, the amount of effect 0.
        struct AuraUpdateRead
        {
            uint64 target = 0;
            uint32 slot = 0;
            uint32 spell = 0;
            bool amountSent = false;
            int32 amount = 0;
        };

        /// `payload` read as one aura update: the target's packed guid, the slot and the spell, then for a record the
        /// flags (uint16), the level, the stack, the caster's packed guid unless the flags hold 0x08 (the target cast
        /// it), the two durations when they hold 0x20, and an amount per effect bit when they hold 0x40. False when
        /// the bytes are not one such update.
        bool ReadAuraUpdate(std::vector<uint8> const& payload, AuraUpdateRead& read)
        {
            size_t pos = 0;
            uint32 slot = 0, spell = 0, flags = 0, level = 0, stack = 0;
            if (!ReadPackedGuid(payload, pos, read.target) || !ReadWord(payload, pos, 1, slot) ||
                !ReadWord(payload, pos, 4, spell))
            {
                return false;
            }
            read.slot = slot;
            read.spell = spell;
            if (pos == payload.size())
            {
                return spell == 0;
            }
            if (!ReadWord(payload, pos, 2, flags) || !ReadWord(payload, pos, 1, level) ||
                !ReadWord(payload, pos, 1, stack))
            {
                return false;
            }
            uint64 caster = 0;
            if (!(flags & 0x08) && !ReadPackedGuid(payload, pos, caster))
            {
                return false;
            }
            uint32 duration = 0;
            if ((flags & 0x20) && (!ReadWord(payload, pos, 4, duration) || !ReadWord(payload, pos, 4, duration)))
            {
                return false;
            }
            if (flags & 0x40)
            {
                for (uint32 effect = 0; effect < 3; ++effect)
                {
                    uint32 amount = 0;
                    if ((flags & (1u << effect)) && !ReadWord(payload, pos, 4, amount))
                    {
                        return false;
                    }
                    if (effect == 0 && (flags & 1u))
                    {
                        read.amountSent = true;
                        read.amount = int32(amount);
                    }
                }
            }
            return pos == payload.size();
        }

        /// The 15595 client's SMSG_AURA_POINTS_DEPLETED, by its number: the reads below need no opcode name for it.
        constexpr uint16 kPointsDepletedOpcode = 0x7CB7;

        /// One SMSG_AURA_POINTS_DEPLETED as BuildAuraPointsDepletedPacket writes it, read back.
        struct DepletedRead
        {
            uint64 target = 0;
            uint32 slot = 0;
            uint32 effect = 0;
        };

        /// `payload` read as the 15595 client reads a points-depleted notice: the guid's mask bits 2, 4, 1, 7, 5, 0, 3,
        /// 6 (high bit first), guid bytes 5 and 0, the effect index, guid bytes 3, 7, 4 and 2, the slot, guid bytes 6
        /// and 1, each guid byte there only when its mask bit is set and XORed with 1. False when the bytes are not one
        /// such notice.
        bool ReadDepleted(std::vector<uint8> const& payload, DepletedRead& read)
        {
            if (payload.empty())
            {
                return false;
            }
            const uint32 maskOrder[8] = { 2, 4, 1, 7, 5, 0, 3, 6 };
            bool has[8] = { false, false, false, false, false, false, false, false };
            for (uint32 i = 0; i < 8; ++i)
            {
                has[maskOrder[i]] = ((payload[0] >> (7 - i)) & 1) != 0;
            }
            size_t pos = 1;
            uint8 guid[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
            auto guidByte = [&](uint32 index) -> bool
            {
                if (!has[index])
                {
                    return true;
                }
                if (pos >= payload.size())
                {
                    return false;
                }
                guid[index] = uint8(payload[pos++] ^ 1);
                return true;
            };
            uint32 effect = 0, slot = 0;
            if (!guidByte(5) || !guidByte(0) || !ReadWord(payload, pos, 1, effect) || !guidByte(3) || !guidByte(7) ||
                !guidByte(4) || !guidByte(2) || !ReadWord(payload, pos, 1, slot) || !guidByte(6) || !guidByte(1))
            {
                return false;
            }
            read.target = 0;
            for (uint32 i = 0; i < 8; ++i)
            {
                read.target |= uint64(guid[i]) << (i * 8);
            }
            read.slot = slot;
            read.effect = effect;
            return pos == payload.size();
        }

        /**
         * S1200 `priest-absorb-order`: a hit spends Divine Aegis (47753) before an older Power Word: Shield (17), and
         * the clients hear each shield's amount after a hit and a used-up shield's points depleted before its slot
         * empties.
         * Put on him by call, his own, in this order: Power Word: Shield at kShieldAmount, then Divine Aegis at
         * kAegisAmount; both absorb every school. Put by call, the shield brings no Weakened Soul. Steps:
         *  1. a wait, the two shields put on him at it;
         *  2. the Camel's blow of kFirstBlow physical damage, less than Divine Aegis holds: it drains Divine Aegis
         *     alone, which stays and sends its amount, and Power Word: Shield keeps its amount;
         *  3. the Camel's blow of kSecondBlow: it uses Divine Aegis up, whose points depleted are told right before
         *     the update that empties its slot, and the rest drains Power Word: Shield, which sends its amount.
         *
         * `absorbOrder`: `stand=<the shields on him at step 1's read: both, 17, 47753 or none>,order=<with both
         * standing, the shield the first blow drained while the other kept its amount, 47753 or 17; none
         * otherwise>,resend=<the effect 0 amount of the 47753 update for him in the first blow's windows;
         * none>,depleted=<the spell/effect of the points-depleted notice for him in the second blow's windows, the
         * spell read from the slot it names; none>,rest=<the effect 0 amount of the 17 update for him in the second
         * blow's windows; none>`. OK when both stood at their amounts, the order is 47753, the resent amount is Divine
         * Aegis's at the first blow's read (kAegisAmount - kFirstBlow), the notice names Divine Aegis's slot and effect
         * 0 and the next packet empties that slot, Divine Aegis is gone at the second blow's read, and the rest is
         * Power Word: Shield's amount there (kShieldAmount less what Divine Aegis did not take of kSecondBlow). His
         * health is set to his maximum before each blow; with both shields standing, both blows are absorbed whole.
         */
        class PriestAbsorbOrder : public PriestAbsorbScenario
        {
        public:
            PriestAbsorbOrder() : PriestAbsorbScenario("priest-absorb-order", 1200, "absorbOrder") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSwingEveryMs), Blow(kFirstBlow, SPELL_SCHOOL_MASK_NORMAL, kSwingEveryMs),
                         Blow(kSecondBlow, SPELL_SCHOOL_MASK_NORMAL, kSwingEveryMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 17: 26 fields
                    { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47753: 26 fields
                    { 47753, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                Seen& seen = st.seen[k];
                if (!atRead)
                {
                    if (k == kPutStep)
                    {
                        PutWithAmount(p, kShield, kAuraMs, kShieldAmount);
                        PutWithAmount(p, kAegis, kAuraMs, kAegisAmount);
                        seen.reads["shieldSlot"] = SlotOf(p, kShield);
                        seen.reads["aegisSlot"] = SlotOf(p, kAegis);
                        m_rec.Note("put on him: " + U(kShield) + " (slot " + std::to_string(SlotOf(p, kShield)) +
                                   "), " + U(kAegis) + " (slot " + std::to_string(SlotOf(p, kAegis)) + ")");
                    }
                    return;
                }
                seen.reads["shield"] = AmountOf(p, kShield);
                seen.reads["aegis"] = AmountOf(p, kAegis);
                m_rec.Note("on him: " + U(kShield) + " " + std::to_string(AmountOf(p, kShield)) + ", " + U(kAegis) +
                           " " + std::to_string(AmountOf(p, kAegis)) + " (-1 for none)");
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const uint64 self = st.player.GetRawValue();
                const int64 shield0 = Kept(st, kPutStep, "shield");
                const int64 aegis0 = Kept(st, kPutStep, "aegis");
                const int64 shield1 = Kept(st, kFirstBlowStep, "shield");
                const int64 aegis1 = Kept(st, kFirstBlowStep, "aegis");
                const int64 shield2 = Kept(st, kSecondBlowStep, "shield");
                const int64 aegis2 = Kept(st, kSecondBlowStep, "aegis");
                const int64 aegisSlot = Kept(st, kPutStep, "aegisSlot");
                const int64 shieldSlot = Kept(st, kPutStep, "shieldSlot");
                const bool put = shield0 == kShieldAmount && aegis0 == kAegisAmount;

                const std::string stand = shield0 >= 0 && aegis0 >= 0 ? std::string("both")
                                          : shield0 >= 0 ? U(kShield) : aegis0 >= 0 ? U(kAegis) : std::string("none");
                std::string order = "none";
                if (stand == "both" && aegis1 == aegis0 - int64(kFirstBlow) && shield1 == shield0)
                {
                    order = U(kAegis);
                }
                else if (stand == "both" && shield1 == shield0 - int64(kFirstBlow) && aegis1 == aegis0)
                {
                    order = U(kShield);
                }

                int64 resent = -1;
                std::vector<Recorder::Seen const*> first = StepPackets(kFirstBlowStep);
                for (size_t i = 0; i < first.size(); ++i)
                {
                    AuraUpdateRead update;
                    if (first[i]->opcode == SMSG_AURA_UPDATE && ReadAuraUpdate(first[i]->payload, update) &&
                        update.target == self && update.spell == kAegis && update.amountSent)
                    {
                        resent = update.amount;
                    }
                }

                std::string depleted = "none";
                bool emptiedNext = false;
                int64 rest = -1;
                std::vector<Recorder::Seen const*> second = StepPackets(kSecondBlowStep);
                for (size_t i = 0; i < second.size(); ++i)
                {
                    DepletedRead notice;
                    AuraUpdateRead update;
                    if (second[i]->opcode == kPointsDepletedOpcode && ReadDepleted(second[i]->payload, notice) &&
                        notice.target == self && depleted == "none")
                    {
                        const int64 slot = int64(notice.slot);
                        const std::string spell = slot == aegisSlot ? U(kAegis)
                                                  : slot == shieldSlot ? U(kShield) : "slot" + U(notice.slot);
                        depleted = spell + "/" + U(notice.effect);
                        AuraUpdateRead next;
                        emptiedNext = slot == aegisSlot && i + 1 < second.size() &&
                                      second[i + 1]->opcode == SMSG_AURA_UPDATE &&
                                      ReadAuraUpdate(second[i + 1]->payload, next) && next.target == self &&
                                      next.spell == 0 && next.slot == notice.slot;
                    }
                    else if (second[i]->opcode == SMSG_AURA_UPDATE && ReadAuraUpdate(second[i]->payload, update) &&
                             update.target == self && update.spell == kShield && update.amountSent)
                    {
                        rest = update.amount;
                    }
                }

                const int64 aegisLeft = int64(kAegisAmount) - int64(kFirstBlow);
                const int64 restWanted = int64(kShieldAmount) - (int64(kSecondBlow) - aegisLeft);
                const bool ok = put && order == U(kAegis) && aegis1 == aegisLeft && resent == aegis1 &&
                                depleted == U(kAegis) + "/0" && emptiedNext && aegis2 == -1 && shield2 == restWanted &&
                                rest == shield2;
                const std::string resentText = resent < 0 ? std::string("none") : std::to_string(resent);
                const std::string restText = rest < 0 ? std::string("none") : std::to_string(rest);
                const std::string value = "stand=" + stand + ",order=" + order + ",resend=" + resentText +
                                          ",depleted=" + depleted + ",rest=" + restText;
                const std::string detail =
                    "put: " + U(kShield) + " " + std::to_string(shield0) + ", " + U(kAegis) + " " +
                    std::to_string(aegis0) + " (wanted " + U(uint32(kShieldAmount)) + ", " + U(uint32(kAegisAmount)) +
                    "); after the blow of " + U(kFirstBlow) + ": " + std::to_string(shield1) + ", " +
                    std::to_string(aegis1) + "; after the blow of " + U(kSecondBlow) + ": " + std::to_string(shield2) +
                    ", " + std::to_string(aegis2) + " (-1 for none); the notice " +
                    (emptiedNext ? "followed by" : "not followed by") + " the update that empties its slot; wanted " +
                    "stand=both,order=" + U(kAegis) + ",resend=" + std::to_string(aegisLeft) + ",depleted=" +
                    U(kAegis) + "/0,rest=" + std::to_string(restWanted);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShield = 17;
            static constexpr uint32 kAegis = 47753;
            static constexpr int32 kShieldAmount = 20000;
            static constexpr int32 kAegisAmount = 4000;
            static constexpr uint32 kFirstBlow = 3000;
            static constexpr uint32 kSecondBlow = 5000;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kPutStep = 0;
            static constexpr uint32 kFirstBlowStep = 1;
            static constexpr uint32 kSecondBlowStep = 2;
        };

        /**
         * S1215 `priest-heal-procs-whole-heal`: his Divine Aegis (47753) is made from the whole heal: from a critical
         * Flash Heal that a heal absorb takes whole, from a critical Renew tick that is partly overheal, and from a
         * critical Renew tick on him at his maximum health.
         * Staged: a level 85 human priest (StagedCasterScenario with CLASS_PRIEST) with Improved Power Word: Shield 2
         * (talent 10736, rank index 1, spell 14768) as his first talent, which makes Discipline his primary tree and
         * teaches Shield Discipline (77484), Divine Aegis 3 (47515) learned as a talent rank, the Mastery passive
         * (86475), so his mastery is its 8 points, and kSpellPower spell power; the Camel ten yards in front of him.
         * Every heal is his own on himself, and Increased Critical Spell (23434) is held on him at +kCritAuraPoints
         * from step 1 on, so each crits. Steps, each a wait:
         *  1. Necrotic Strike (73975, its effect 0 a heal absorb), his own, put on him by call at kHealAbsorb; his
         *     health set to half his maximum; Flash Heal (2061) cast by him at himself, triggered;
         *  2. his Divine Aegis and Necrotic Strike taken off him; his health set to kMissingPercent under his maximum;
         *     his Renew (139) put on him by call for kRenewMs, its tick set to kTickPercent of his maximum health, so
         *     the tick is more than he lacks; its first tick comes a period (3 s) later, in this step's windows;
         *  3. after that tick: his Divine Aegis taken off him and his health set to his maximum; Renew's second tick
         *     comes in this step's windows;
         *  4. after that tick, the last read.
         *
         * `wholeHeal`: `flash=<the heal>+<the absorbed part><c for a crit> of the first 2061 heal log he sent himself
         * in step 1's windows; none>,tick=<the heal><c for a crit>/<the overheal> of the first 139 tick log about him
         * in step 2's windows; none>,aegis=<his own 47753's effect 0 amount at step 1's read>/<at step 3, before it is
         * taken off>/<at step 4>, none for no shield`. With R = 47515's effect 0 percent and M = his Shield Discipline
         * holder's amount, read at step 1, and F(h) = h x R x (100 + M) / 10000: OK when R and M are positive, the
         * Flash Heal log is a crit whose heal is 0 and whose absorbed part is positive, the tick log is a crit with no
         * absorbed part and a positive overheal, he holds Renew at his maximum health at step 4, and his shields are
         * F(the Flash Heal's heal + absorbed part), F(the tick's heal), F(the tick's heal): the second tick is the
         * first one again, the same aura, amount and crit, on him at his maximum health, where no tick log is sent.
         */
        class PriestHealProcsWholeHeal : public StagedCasterScenario
        {
        public:
            PriestHealProcsWholeHeal()
                : StagedCasterScenario("priest-heal-procs-whole-heal", 1215, "wholeHeal", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedShieldTalent, kImprovedShieldRankIndex } };
            }
            std::vector<uint32> Spells() const override { return { kDivineAegisRank3, kMasteryPassive }; }
            int32 SpellPower() const override { return kSpellPower; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kFirstTickWaitMs), Wait(kSecondTickWaitMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 14768: 49 fields, fnv ffd3938f
                    { 14768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 77484: 49 fields, fnv cac7b251
                    { 77484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 86475: 26 fields, fnv d7de8265
                    { 86475, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47515: 26 fields, fnv 910e1656
                    { 47515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47753: 26 fields, fnv ed7ce762
                    { 47753, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 2061: 26 fields, fnv b42e3764
                    { 2061, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1060739482 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 139: 26 fields, fnv 96b2b033
                    { 139, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040590045 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 73975: 72 fields, fnv 5378e48b
                    { 73975, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 301 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Seen& seen = st.seen[k];
                if (atRead)
                {
                    if (k == kFlashStep)
                    {
                        seen.reads["aegis"] = AegisOf(p);
                        m_rec.Note("his own " + U(kAegis) + " " + Shown(seen.reads["aegis"]) +
                                   "; the heal absorb left " + std::to_string(AmountOf(p, kNecroticStrike)) +
                                   " (-1 for none)");
                    }
                    return;
                }
                if (k == kFlashStep)
                {
                    seen.reads["rank"] = DataValue(kDivineAegisRank3, EFFECT_INDEX_0);
                    seen.reads["mastery"] = MasteryOf(p);
                    PutWithAmount(p, kNecroticStrike, kAuraMs, kHealAbsorb);
                    p->SetHealth(p->GetMaxHealth() / 2);
                    HoldCrit(p);
                    seen.reads["absorbPut"] = AmountOf(p, kNecroticStrike);
                    p->CastSpell(p, kFlashHeal, true);
                    m_rec.Note("Divine Aegis " + std::to_string(seen.reads["rank"]) + "%, " + U(kShieldDiscipline) +
                               " holding " + std::to_string(seen.reads["mastery"]) + "; " + U(kNecroticStrike) +
                               " put on him absorbing " + std::to_string(seen.reads["absorbPut"]) + "; his health " +
                               U(p->GetMaxHealth() / 2) + " of " + U(p->GetMaxHealth()) + ", his spell crit held at " +
                               std::to_string(kCritAuraPoints) + "; he casts " + U(kFlashHeal) +
                               " at himself, triggered");
                }
                else if (k == kRenewStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kAegis);
                    p->Auras().RemoveAurasDueToSpell(kNecroticStrike);
                    const uint32 maxHealth = p->GetMaxHealth();
                    p->SetHealth(maxHealth - maxHealth * kMissingPercent / 100);
                    PutWithAmount(p, kRenew, kRenewMs, int32(maxHealth * kTickPercent / 100), p);
                    seen.reads["tickPut"] = AmountOf(p, kRenew);
                    m_rec.Note(U(kAegis) + " and " + U(kNecroticStrike) + " taken off him; his health " +
                               U(p->GetHealth()) + " of " + U(maxHealth) + "; his " + U(kRenew) + " put on him: " +
                               HolderOf(p, kRenew) + ", ticking " + std::to_string(seen.reads["tickPut"]));
                }
                else if (k == kFullStep)
                {
                    seen.reads["aegis"] = AegisOf(p);
                    p->Auras().RemoveAurasDueToSpell(kAegis);
                    p->SetHealth(p->GetMaxHealth());
                    m_rec.Note("his own " + U(kAegis) + " after the first tick " + Shown(seen.reads["aegis"]) +
                               ", taken off him; his health set to " + U(p->GetHealth()) + " of " +
                               U(p->GetMaxHealth()));
                }
                else
                {
                    seen.reads["aegis"] = AegisOf(p);
                    seen.reads["health"] = p->GetHealth();
                    seen.reads["maxHealth"] = p->GetMaxHealth();
                    seen.reads["renew"] = p->Auras().HasAura(kRenew) ? 1 : 0;
                    const TickRead fullTick = TickOf(kFullStep, st.player.GetRawValue());
                    m_rec.Note("his own " + U(kAegis) + " after the second tick " + Shown(seen.reads["aegis"]) +
                               "; his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + "; his " +
                               U(kRenew) + ": " + HolderOf(p, kRenew) + "; a " + U(kRenew) + " tick log about him " +
                               (fullTick.seen ? "came" : "did not come") + " in step 3's windows");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const uint64 self = st.player.GetRawValue();
                const int64 rank = Kept(st, kFlashStep, "rank");
                const int64 mastery = Kept(st, kFlashStep, "mastery");
                const HealRead flash = FlashOf(self);
                const TickRead tick = TickOf(kRenewStep, self);
                const int64 flashWhole = flash.seen ? int64(flash.heal) + int64(flash.absorb) : -1;
                const int64 tickWhole = tick.seen ? int64(tick.heal) + int64(tick.absorb) : -1;
                const int64 shields[3] = { Kept(st, kFlashStep, "aegis"), Kept(st, kFullStep, "aegis"),
                                           Kept(st, kLastStep, "aegis") };
                const int64 wanted[3] = { Shield(flashWhole, rank, mastery), Shield(tickWhole, rank, mastery),
                                          Shield(tickWhole, rank, mastery) };
                const bool atMaxHealth = Kept(st, kLastStep, "maxHealth") > 0 &&
                                         Kept(st, kLastStep, "health") == Kept(st, kLastStep, "maxHealth") &&
                                         Kept(st, kLastStep, "renew") == 1;

                bool ok = rank > 0 && mastery > 0 && flash.seen && flash.crit && flash.heal == 0 && flash.absorb > 0 &&
                          tick.seen && tick.crit && tick.absorb == 0 && tick.overheal > 0 && atMaxHealth;
                std::string aegis, wantedText;
                for (size_t i = 0; i < 3; ++i)
                {
                    ok = ok && wanted[i] > 0 && shields[i] == wanted[i];
                    aegis += (i ? "/" : "") + Shown(shields[i]);
                    wantedText += (i ? "/" : "") + Shown(wanted[i]);
                }

                const std::string value =
                    "flash=" + (flash.seen ? U(flash.heal) + "+" + U(flash.absorb) + (flash.crit ? "c" : "")
                                           : std::string("none")) +
                    ",tick=" + (tick.seen ? U(tick.heal) + (tick.crit ? "c" : "") + "/" + U(tick.overheal)
                                          : std::string("none")) +
                    ",aegis=" + aegis;
                const std::string detail =
                    "Divine Aegis " + std::to_string(rank) + "% of the heal, Shield Discipline " +
                    std::to_string(mastery) + "%; wanted his shields " + wantedText + ": made from the whole Flash " +
                    "Heal under a heal absorb of " + std::to_string(kHealAbsorb) + " that took all of it, from the " +
                    "whole Renew tick, its overheal included, and from the same whole tick on him at his maximum " +
                    "health";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kImprovedShieldTalent = 10736;
            static constexpr uint32 kImprovedShieldRankIndex = 1;
            static constexpr uint32 kDivineAegisRank3 = 47515;
            static constexpr uint32 kShieldDiscipline = 77484;
            static constexpr uint32 kMasteryPassive = 86475;
            static constexpr uint32 kAegis = 47753;
            static constexpr uint32 kFlashHeal = 2061;
            static constexpr uint32 kRenew = 139;
            static constexpr uint32 kNecroticStrike = 73975;
            static constexpr int32 kSpellPower = 2000;
            static constexpr int32 kHealAbsorb = 500000;
            static constexpr int32 kAuraMs = 60000;
            static constexpr int32 kRenewMs = 12000;
            static constexpr uint32 kMissingPercent = 10;
            static constexpr uint32 kTickPercent = 20;
            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kFirstTickWaitMs = 3500;
            static constexpr uint32 kSecondTickWaitMs = 3000;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kFlashStep = 0;
            static constexpr uint32 kRenewStep = 1;
            static constexpr uint32 kFullStep = 2;
            static constexpr uint32 kLastStep = 3;

            /// The first heal log of Flash Heal he sent himself in step 1's windows.
            struct HealRead
            {
                bool seen = false;
                uint32 heal = 0;
                uint32 absorb = 0;
                bool crit = false;
            };

            /// The first tick log of his Renew about him in a step's windows.
            struct TickRead
            {
                bool seen = false;
                uint32 heal = 0;
                uint32 overheal = 0;
                uint32 absorb = 0;
                bool crit = false;
            };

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
            static int64 DataValue(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(info->CalculateSimpleValue(index)) : 0;
            }

            /// F(h): `whole` x `rank` x (100 + `mastery`) / 10000, as Divine Aegis makes its shield; -1 for a heal not
            /// read.
            static int64 Shield(int64 whole, int64 rank, int64 mastery)
            {
                return whole < 0 ? -1 : whole * rank * (100 + std::max<int64>(mastery, 0)) / 10000;
            }

            static std::string Shown(int64 value)
            {
                return value >= 0 ? std::to_string(value) : std::string("none");
            }

            /// The effect 0 amount of his own holder of 47753; -1 when he holds none.
            static int64 AegisOf(Player* p)
            {
                SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kAegis, p->GetObjectGuid());
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// His Shield Discipline holder's effect 0 amount; 0 when he holds none.
            static int64 MasteryOf(Player* p)
            {
                SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kShieldDiscipline);
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }

            /// The effect 0 amount of `unit`'s holder of `spell`; -1 when it holds none.
            static int64 AmountOf(Unit* unit, uint32 spell)
            {
                Aura const* aura = unit->Auras().GetAura(spell, EFFECT_INDEX_0);
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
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

            /// His spell crit held by Increased Critical Spell at +kCritAuraPoints; a holder of it at other points is
            /// taken off first.
            static void HoldCrit(Player* p)
            {
                int32 points = kCritAuraPoints;
                Aura const* aura = p->Auras().GetAura(kCritAura, EFFECT_INDEX_0);
                if (aura && aura->GetModifier()->m_amount == points)
                {
                    return;
                }
                if (aura)
                {
                    p->Auras().RemoveAurasDueToSpell(kCritAura);
                }
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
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

            /// The first heal log of Flash Heal he sent himself in step 1's windows.
            HealRead FlashOf(uint64 self) const
            {
                HealRead read;
                std::vector<Recorder::Seen const*> packets = StepPackets(kFlashStep);
                for (size_t i = 0; i < packets.size() && !read.seen; ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i]->opcode == SMSG_SPELLHEALLOG && !packets[i]->payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i]->payload[0], packets[i]->payload.size(), log) &&
                        log.spell == kFlashHeal && log.target == self && log.caster == self)
                    {
                        read.seen = true;
                        read.heal = log.heal;
                        read.absorb = log.absorb;
                        read.crit = log.critical != 0;
                    }
                }
                return read;
            }

            /// The first tick log of his Renew about him in step k's windows.
            TickRead TickOf(uint32 k, uint64 self) const
            {
                TickRead read;
                std::vector<Recorder::Seen const*> packets = StepPackets(k);
                for (size_t i = 0; i < packets.size() && !read.seen; ++i)
                {
                    Trace::PeriodicAuraLog log;
                    if (packets[i]->opcode == SMSG_PERIODICAURALOG && !packets[i]->payload.empty() &&
                        Trace::ReadPeriodicAuraLog(&packets[i]->payload[0], packets[i]->payload.size(), log) &&
                        log.spell == kRenew && log.caster == self && log.target == self && !log.entries.empty())
                    {
                        read.seen = true;
                        read.heal = log.entries[0].amount;
                        read.overheal = log.entries[0].over;
                        read.absorb = log.entries[0].absorb;
                        read.crit = log.entries[0].critical != 0;
                    }
                }
                return read;
            }
        };
    }

    void RegisterPriestDivineAegisScenarios(Runner& r)
    {
        r.Register(new PriestDivineAegis());
        r.Register(new PriestFocusedWill());
        r.Register(new PriestAbsorbOrder());
        r.Register(new PriestHealProcsWholeHeal());
    }
}
