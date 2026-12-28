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
#include "entities/unit/CharmInfo.h"
#include "entities/creature/Pet.h"
#include "entities/player/pets/PlayerPetCache.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestShadowfiend.cpp
 * @brief The Shadow priest's Shadowfiend scenario, order 1244: the Shadowfiend takes the Assist stance and attacks its
 * cast target at once.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1244 `priest-shadowfiend`: the Shadowfiend (34433) summons its creature (19668) at the Camel for 15 s. Patch
         * 4.2.0 gave it the Assist stance, and the retail 4.3.4 sniff (build 15595, 2012-05-28) shows it attacking its
         * cast target 156 ms after the summon (packets 136273 to 136477). On master the pet takes the Defensive stance
         * and starts no attack; on the branch the stance Spells::SummonedPetAssists names is Assist, the pet bar the
         * summon sends shows it, and the pet attacks the cast's unit target at once.
         * Staged: a level 85 human priest with Darkness 1 (talent 9032, rank index 0) as his first talent, which makes
         * Shadow his primary tree; the Shadowfiend learned; a Camel kCamelYards yards ahead. Precision (13843) is put on
         * him before the cast.
         * Steps:
         *  1. a wait: the data read;
         *  2. the Shadowfiend at the Camel: right after it acts the pet he holds, its stance and the unit it attacks are
         *     read; at the read of the step, kControlReadMs later, the packets of the step's windows;
         *  3. a wait kStayMs later, at whose act the pet's stance and victim are read once more;
         *  4. a wait, at whose act the pet is ended by call, Pet::Unsummon(PET_SAVE_AS_DELETED) with its owner linked:
         *     the summon saves the pet as the current pet today (Spell::DoSummonPet, `SavePetToDB(PET_SAVE_AS_CURRENT)`:
         *     a #874 item), and the delete mode takes its row of `character_pet` away again, so that the run leaves none
         *     (the noPersistence rule), on master and on the branch alike.
         *
         * `shadowfiend`: `pet=<1 when the summon made one>,state=<the pet's stance in its charm info right after the
         * cast>,bar=<the stance byte of its last SMSG_PET_SPELLS in the step's windows>x<how many came>,attack=<its
         * SMSG_ATTACKSTART packets at the Camel in the windows>,victim=<1 when the Camel is its victim right after the
         * cast>,stays=<1 when it is its victim, or the pet is gone, at step 3>,ended=<1 when no pet is his after step 4>`.
         * The stances are 1 Defensive and 3 Assist. OK when the pet is made, its state and its bar read 3, the bar was
         * sent at least once, at least one SMSG_ATTACKSTART of the pet at the Camel came, the Camel is its victim right
         * after the cast, it stays on it and none is left at the end. On master the state and the bar read 1 and no
         * attack came, which is BUG. No pet number and no guid is printed.
         */
        class PriestShadowfiend : public PriestShadowControlScenario
        {
        public:
            PriestShadowfiend() : PriestShadowControlScenario("priest-shadowfiend", 1244, "shadowfiend") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kDarkness, 0 } }; }
            std::vector<uint32> Spells() const override { return { kShadowfiend }; }
            float TargetDistance() const override { return kCamelYards; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), AuraCast(kShadowfiend, kCastMs), Wait(kStayMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
                    // 34433: 72 fields, fnv b79610a9
                    { 34433, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19668 }, { "eff0.EffectMiscValue_1", 3160 }, { "eff0.ImplicitTarget_0", 53 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 41967 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 41967: the spell the client's data lacks, which the effect-trigger site answers for the pet's owner
                    { 41967, { { "absent", 1 } } },
                    // 28305: 72 fields, fnv 8e6bb600
                    { 28305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 240 }, { "eff1.EffectBasePoints", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 54 }, { "eff2.EffectBasePoints", 9 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kCast)
                    {
                        ReadPackets(reads, target);
                    }
                    return;
                }
                if (k == kSetup)
                {
                    m_pet = ObjectGuid();
                    m_rec.Note("the stances: Defensive " + U(uint32(REACT_DEFENSIVE)) + ", Assist " + U(uint32(REACT_ASSIST)) +
                               "; he has " + (p->GetPet() ? "a pet" : "no pet") + "; the Camel " + Shown(Yards(p, target)) +
                               " yards from him");
                }
                else if (k == kCast)
                {
                    Pet* pet = p->GetPet();
                    m_pet = pet ? pet->GetObjectGuid() : ObjectGuid();
                    reads["pet"] = pet ? 1 : 0;
                    reads["state"] = pet && pet->GetCharmInfo() ? int64(pet->GetCharmInfo()->GetReactState()) : -1;
                    reads["victim"] = pet && pet->getVictim() == target ? 1 : 0;
                    int64 saved = 0;
                    for (auto const& row : p->GetPetCache().Rows())
                    {
                        saved += row.second.entry == kShadowfiendEntry ? 1 : 0;
                    }
                    reads["saved"] = saved;
                    m_rec.Note("his saved pet rows of the Shadowfiend's entry " + Shown(saved));
                    m_rec.Note(std::string("right after the Shadowfiend: ") + (pet ? "his pet" : "no pet of his") + ", its stance " +
                               Shown(reads["state"]) + ", the Camel its victim " + Shown(reads["victim"]));
                }
                else if (k == kStay)
                {
                    Pet* pet = p->GetPet();
                    reads["stays"] = !pet || !pet->IsAlive() || pet->getVictim() == target ? 1 : 0;
                    reads["stayState"] = pet && pet->GetCharmInfo() ? int64(pet->GetCharmInfo()->GetReactState()) : -1;
                    m_rec.Note(std::string(pet ? "his pet" : "no pet") + (pet && !pet->IsAlive() ? " (dead)" : "") + ", its stance " +
                               Shown(reads["stayState"]) + ", the Camel its victim " +
                               Shown(pet && pet->getVictim() == target ? 1 : 0));
                }
                else if (k == kEnd)
                {
                    Pet* pet = p->GetPet();
                    if (pet)
                    {
                        pet->Unsummon(PET_SAVE_AS_DELETED);
                    }
                    reads["ended"] = p->GetPet() ? 0 : 1;
                    m_rec.Note(std::string(pet ? "the pet ended by call with its row deleted" : "no pet to end") + ": none of his left " +
                               Shown(reads["ended"]));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const int64 assist = int64(REACT_ASSIST);
                const int64 pet = Kept(st, kCast, "pet");
                const int64 state = Kept(st, kCast, "state");
                const int64 bar = Kept(st, kCast, "bar");
                const int64 bars = Kept(st, kCast, "bars");
                const int64 attacks = Kept(st, kCast, "attacks");
                const int64 victim = Kept(st, kCast, "victim");
                const int64 stays = Kept(st, kStay, "stays");
                const int64 ended = Kept(st, kEnd, "ended");
                const int64 saved = Kept(st, kCast, "saved");

                const bool ok = pet == 1 && state == assist && bar == assist && bars >= 1 &&
                                attacks >= 1 && victim == 1 && stays == 1 && ended == 1 && saved == 0;
                const std::string value = "pet=" + Shown(pet) + ",state=" + Shown(state) + ",bar=" + Shown(bar) + "x" + Shown(bars) +
                                          ",attack=" + Shown(attacks) + ",victim=" + Shown(victim) + ",stays=" + Shown(stays) +
                                          ",ended=" + Shown(ended) + ",saved=" + Shown(saved);
                const std::string detail =
                    "wanted the pet made, its stance Assist (" + Shown(assist) + ") in its charm info and in the pet bar the " +
                    "summon sent, at least one SMSG_ATTACKSTART of the pet at the Camel, the Camel its victim right after " +
                    "the cast and still while it lives, no pet of his after the end, and no saved pet row of it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowfiend = 34433;
            static constexpr uint32 kShadowfiendEntry = 19668;
            static constexpr float kCamelYards = 20.0f;
            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kCastMs = 2400;
            static constexpr uint32 kStayMs = 1500;
            static constexpr uint32 kEndMs = 600;

            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kCast = 1;
            static constexpr uint32 kStay = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = kEnd + 1;

            /// The pet the summon made, by its guid; empty before it. Never printed.
            ObjectGuid m_pet;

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

            /// The packets of the opcode `opcode` in the windows of step k, in order.
            std::vector<Recorder::Seen const*> PacketsOf(uint32 k, uint16 opcode) const
            {
                std::vector<Recorder::Seen const*> out;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> const seen = m_rec.SeenIn(windows[w], opcode);
                    out.insert(out.end(), seen.begin(), seen.end());
                }
                return out;
            }

            /// The pet bars and the attacks of the pet in the windows of the cast's step: the stance byte of the last
            /// SMSG_PET_SPELLS about the pet (its guid, then the creature family, a word, then the stance) and how many
            /// came; how many SMSG_ATTACKSTART packets the pet sent at the Camel (the attacker's guid, then the victim's).
            void ReadPackets(std::map<std::string, int64>& reads, Creature* target)
            {
                const uint64 pet = m_pet.GetRawValue();
                const uint64 camel = target->GetObjectGuid().GetRawValue();
                int64 bar = kUnread;
                int64 bars = 0;
                std::vector<Recorder::Seen const*> const spells = PacketsOf(kCast, SMSG_PET_SPELLS);
                for (size_t i = 0; i < spells.size(); ++i)
                {
                    std::vector<uint8> const& payload = spells[i]->payload;
                    if (pet && ReadU64(payload, 0) == pet && payload.size() > kStanceAt)
                    {
                        bar = int64(payload[kStanceAt]);
                        ++bars;
                    }
                }
                int64 attacks = 0;
                std::vector<Recorder::Seen const*> const starts = PacketsOf(kCast, SMSG_ATTACKSTART);
                for (size_t i = 0; i < starts.size(); ++i)
                {
                    std::vector<uint8> const& payload = starts[i]->payload;
                    attacks += pet && ReadU64(payload, 0) == pet && ReadU64(payload, 8) == camel ? 1 : 0;
                }
                reads["bar"] = bar;
                reads["bars"] = bars;
                reads["attacks"] = attacks;
                m_rec.Note("the windows of the cast: the pet's bar read stance " + Shown(bar) + " in " + Shown(bars) +
                           " packets, " + Shown(attacks) + " SMSG_ATTACKSTART of the pet at the Camel (of " +
                           U(uint32(starts.size())) + " in all)");
            }

            /// Where the stance byte stands in an SMSG_PET_SPELLS payload: the pet's guid (8), its creature family (2) and
            /// a word (4) come first (Trace::DecodePetSpells).
            static constexpr size_t kStanceAt = 8 + 2 + 4;
        };
    }

    void RegisterPriestShadowfiendScenarios(Runner& r)
    {
        r.Register(new PriestShadowfiend());
    }
}
