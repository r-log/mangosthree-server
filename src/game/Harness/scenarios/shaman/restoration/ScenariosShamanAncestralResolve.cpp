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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "Opcodes.h"
#include "combat/DamageInfo.h"
#include "data/world/ObjectMgr.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosShamanAncestralResolve.cpp
 * @brief Ancestral Resolve (1725): the cut a casting shaman takes off every hit, and the passive that stays.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Ancestral Resolve rank 2 (77830), Nature's Guardian rank 3 (30884) with the trigger spell
        /// its effect names, which the client data lacks (18350), Nature's Guardian's buff (31616) and Healing Wave (331),
        /// as prints.py writes them from the client data (the stage's holders are printed beside them).
        std::vector<SpellPrint> const& AncestralResolvePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 77830: 26 fields, fnv dd00e443
                { 77830, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30884: 49 fields, fnv 7ac39a20
                { 30884, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 448 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18350 is absent from the client data
                { 18350, { { "absent", 1 } } },
                // 31616: 26 fields, fnv 8f86f00d
                { 31616, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 34 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1725 `shaman-ancestral-resolve`: the Restoration stage (a level 85 dwarf shaman at 3000 spell power, the crit aura
         * at -100, Tidal Focus's rank, the Mastery passive learnt and a mastery rating added), a friend of his 8 yards in
         * front of him in his group, a Camel 20 yards ahead. Ancestral Resolve rank 2 (77830) is put on him by call. Nine
         * short steps, each a wait whose act is one swing of the Camel at him (UnitCombat::AttackerStateUpdate, as the base's swing
         * steps make it), read at its end:
         *  1. his Healing Wave (331) at the friend, cast as the handler makes it (3 s at his level; the engine allows two
         *     pushbacks and caps the timer, so the cast ends about 3.8 s after it starts), then the first swing at once; the next three swings follow 0.5 s apart and the last five
         *     1.5 s apart: the first swings land inside the cast, the last ones after its end (about five casting
         *     hits and three or four idle ones when all land).
         * Each act reads, just before its swing, whether he casts (UnitCasting::IsNonMeleeSpellCasted(false), the call
         * the row itself makes), so a hit is counted as a casting hit by the state it met, not by the clock; each
         * swing's damage log (SMSG_ATTACKERSTATEUPDATE, the damage after the absorb and the absorbed part beside it) is
         * read in the step's windows, and a swing that missed, dodged or parried (no damage, no absorb) is left out:
         * the Camel's rolls are the harness's seeded ones, and the line counts the swings that landed (n >= 1 each
         * side).
         *
         * `ancestralResolve`: `casting=<hits cut right>/<hits that landed casting>:<percent>pct,idle=<hits uncut>/<hits that
         * landed idle>:0,held=<1 when he held 77830 at every read>`. OK when every hit that landed while he cast has an
         * absorbed part of the aura's percent (his held 77830's amount, read at the first act: 10 at rank 2) of its damage
         * before the absorb (the damage logged plus the absorbed part), rounded down, every hit that landed while he cast
         * nothing has none, at least one of each, and he holds 77830 at every read. The master spends the passive as ten
         * points of the first hit, from any hit, and removes it: BUG at `casting=10pts,idle=<m>/<m>:0,held=0`.
         */
        class ShamanAncestralResolve : public RestorationProofScenario
        {
        public:
            ShamanAncestralResolve() : RestorationProofScenario("shaman-ancestral-resolve", 1725, "ancestralResolve") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHealingWave }; }

            bool TakesDamage() const override { return true; }

            float TargetDistance() const override { return 20.0f; }

            /// The friend, 8 yards ahead of him in his group.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                m_staged = StageFriendInFront(p, kAheadYards);
                m_rec.Note(std::string("the friend ") + (m_staged ? "spawned" : "not spawned") + ", 8 yards ahead of him, in his group");
            }

            std::vector<Step> Steps() const override
            {
                static uint32 const ms[kSteps] = { 500, 500, 500, 500, 1500, 1500, 1500, 1500, 1500 };
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(ms[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), AncestralResolvePrints().begin(), AncestralResolvePrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    reads["held"] = Holds(p, kAncestralResolve);
                    if (k == kSteps - 1)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                Player* friendPlayer = Friend();
                bool const here = m_staged && friendPlayer && camel && friendPlayer->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("the friend was not staged as wanted");
                    return;
                }
                m_shaman = p->GetObjectGuid();
                if (k == 0)
                {
                    PutAura(p, kAncestralResolve, p);
                    reads["percent"] = AmountOf(p, kAncestralResolve, EFFECT_INDEX_0);
                    m_rec.Note("Ancestral Resolve rank 2 put on him by call: " + std::string(p->Auras().HasAura(kAncestralResolve) ? "held" : "not held") +
                               ", its percent " + std::to_string(Kept(st, 0, "percent")));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    HalveHealth(friendPlayer);
                    reads["cast"] = CastAsHandler(p, kHealingWave, friendPlayer, uint8(k + 1)) ? 1 : 0;
                    m_rec.Note("his Healing Wave at the friend, cast as the handler makes it");
                }
                // keep his health full so that no swing can kill him
                p->SetHealth(p->GetMaxHealth());
                reads["casting"] = p->Casting().IsNonMeleeSpellCasted(false) ? 1 : 0;
                m_rec.Note(std::string("the Camel swings at him; he ") + (Kept(st, k, "casting") == 1 ? "casts" : "casts nothing"));
                camel->Combat().AttackerStateUpdate(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "cast") != 1 || Kept(st, 0, "percent") <= 0 ||
                    Kept(st, 0, "casting") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the friend, the cast or the passive were not staged as wanted)";
                }
                int64 const percent = Kept(st, 0, "percent");
                uint32 castN = 0;
                uint32 castRight = 0;
                uint32 idleN = 0;
                uint32 idleRight = 0;
                int64 castAbsorbed = 0;
                int64 idleAbsorbed = 0;
                bool held = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    held = held && Kept(st, k, "held") == 1;
                    bool const casting = Kept(st, k, "casting") == 1;
                    std::vector<Landed> const hits = LandedHits(k);
                    for (size_t i = 0; i < hits.size(); ++i)
                    {
                        // the part the rule cuts: the rank's percent of the damage before the absorb, rounded down
                        int64 const before = int64(hits[i].damage) + int64(hits[i].absorbed);
                        if (casting)
                        {
                            castN += 1;
                            castAbsorbed += hits[i].absorbed;
                            castRight += int64(hits[i].absorbed) == before * percent / 100 ? 1 : 0;
                        }
                        else
                        {
                            idleN += 1;
                            idleAbsorbed += hits[i].absorbed;
                            idleRight += hits[i].absorbed == 0 ? 1 : 0;
                        }
                    }
                }
                bool const castOk = castN >= 1 && castRight == castN;
                bool const idleOk = idleN >= 1 && idleRight == idleN;
                std::string const castText = castOk ? U(castRight) + "/" + U(castN) + ":" + std::to_string(percent) + "pct" : std::to_string(castAbsorbed) + "pts";
                std::string const idleText = idleOk || idleAbsorbed == 0 ? U(idleRight) + "/" + U(idleN) + ":0" : std::to_string(idleAbsorbed) + "pts";
                std::string const line = "casting=" + castText + ",idle=" + idleText + ",held=" + (held ? "1" : "0");
                std::string const detail =
                    "each hit of the Camel that landed while he cast has an absorbed part of " + std::to_string(percent) + " percent of its damage before the absorb, "
                    "rounded down (" + U(castRight) + " of " + U(castN) + " did), each that landed while he cast nothing has none (" + U(idleRight) + " of " + U(idleN) +
                    "), and he holds Ancestral Resolve at every read (" + (held ? "he did" : "he did not") + "); the master spends the passive as " +
                    std::to_string(percent) + " points of the first hit and removes it";
                return line + (castOk && idleOk && held ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kAncestralResolve = 77830;     ///< rank 2: effect 0 absorbs every school, holding 10
            static constexpr uint32 kSteps = 9;
            static constexpr float kAheadYards = 8.0f;             ///< the friend's distance ahead of him, in his +x direction

            bool m_staged = false;
            ObjectGuid m_shaman;

            /// One swing of the Camel at him that landed: its damage after the absorb and the part the absorb took.
            struct Landed
            {
                uint32 damage = 0;
                uint32 absorbed = 0;
            };

            /// The guid packed at `pos` of `payload` (a mask byte, then a byte for each bit set), `pos` moved past it.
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

            /// The little-endian word at `pos` of `payload`; false when it does not fit.
            static bool WordAt(std::vector<uint8> const& payload, size_t pos, uint32& word)
            {
                if (pos + 4 > payload.size())
                {
                    return false;
                }
                word = uint32(payload[pos]) | (uint32(payload[pos + 1]) << 8) | (uint32(payload[pos + 2]) << 16) | (uint32(payload[pos + 3]) << 24);
                return true;
            }

            /// The swings at him in step k's windows that landed, in order: each SMSG_ATTACKERSTATEUPDATE as
            /// BuildAttackerStateUpdatePacket writes it (the hit word, the attacker and the target packed, the damage, the
            /// overkill, the sub damage count and its schools and amounts, then the absorb word when the hit word carries
            /// it). A swing with no damage and no absorbed part is a miss, a dodge or a parry and is left out.
            std::vector<Landed> LandedHits(uint32 k) const
            {
                std::vector<Landed> hits;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    if (packet.opcode != SMSG_ATTACKERSTATEUPDATE || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end())
                    {
                        continue;
                    }
                    uint32 hitInfo = 0;
                    size_t at = 4;
                    uint64 attacker = 0;
                    uint64 target = 0;
                    Landed hit;
                    uint32 overkill = 0;
                    if (!WordAt(packet.payload, 0, hitInfo) || !PackedGuidAt(packet.payload, at, attacker) ||
                        !PackedGuidAt(packet.payload, at, target) || target != m_shaman.GetRawValue() ||
                        !WordAt(packet.payload, at, hit.damage) || !WordAt(packet.payload, at + 4, overkill) || at + 9 > packet.payload.size())
                    {
                        continue;
                    }
                    size_t const count = packet.payload[at + 8];
                    size_t const absorbAt = at + 9 + count * 12;
                    if ((hitInfo & (HITINFO_ABSORB | HITINFO_ABSORB2)) && !WordAt(packet.payload, absorbAt, hit.absorbed))
                    {
                        continue;
                    }
                    if (hit.damage > 0 || hit.absorbed > 0)
                    {
                        hits.push_back(hit);
                    }
                }
                return hits;
            }
        };
    }

    void RegisterShamanAncestralResolveScenarios(Runner& r)
    {
        r.Register(new ShamanAncestralResolve());
    }
}
