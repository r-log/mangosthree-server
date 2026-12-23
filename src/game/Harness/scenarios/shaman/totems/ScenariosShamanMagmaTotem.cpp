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
#include "data/world/ObjectMgr.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanMagmaTotem.cpp
 * @brief Magma Totem's scenario (1628): its pulse every 2 s at every enemy within 8 yards, and what a pulse hits for.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Magma Totem's summon (8190), its passive (8188), the pulse the passive casts (8187) and Hit
        /// Me (100446), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& MagmaPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 8190: 26 fields, fnv 5ee68945
{ 8190, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5929 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8188: 26 fields, fnv adfba97c
{ 8188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 8187 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8187: 26 fields, fnv 9fb092bf
{ 8187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 38 }, { "eff0.EffectBonusCoefficient", 1032402764 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1628 `shaman-magma-totem`: a level 85 dwarf shaman at 3000 spell power (his crit taken to none) and two Camels
         * with Hit Me (+20 percent spell hit for whoever casts at it, so that no pulse misses), A 5 yards ahead of him and B 3
         * yards beside A (the totem stands 3 yards from him: about 3.6 and 5.9 yards from them, inside the pulse's 8). Magma
         * Totem is dropped (his triggered cast of 8190); its passive (8188) casts the pulse (8187) every 2 s at every enemy
         * within 8 yards of the totem. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the totem dropped; the step lasts 5.0 s (pulses at about 2.3 and 4.3 s);
         *  2. at 5.3 s: the pulses of step 1 read; the step lasts 4.0 s (pulses at about 6.3 and 8.3 s);
         *  3. at 9.3 s: the pulses of step 2 read; the totem ended.
         *
         * `magma`: `magma=<pulses at A in step 1>+<in step 2>/<pulses at B in step 1>+<in step 2>,hit=<least>..<greatest>,want=<lowest>..<highest>`:
         * a pulse is a damage log of 8187 at a Camel; the hits are what the pulses dealt before absorb and resist, the
         * critical ones left out (the master's totem rolls its own 5 percent); the want is the client's number: the pulse's
         * scaled base, its coefficient 0.267 of the level 85 scaling (class 7), with the totem's bonus, 0.067 of his fire
         * spell power (the spell's effect 0 coefficient; the totem takes its owner's spell power), a few points of room for
         * the whole numbers. OK at `magma=2+2/2+2,hit=<n>..<n>,want=<lo>..<hi>` with every hit in the want: both Camels are
         * hit by every pulse, two in each step, and a pulse is the base and his share, not the bare base. Both trees record
         * it (the crit rule changes nothing at his crit of none).
         */
        class ShamanMagmaTotem : public ShamanProofScenario
        {
        public:
            ShamanMagmaTotem() : ShamanProofScenario("shaman-magma-totem", 1628, "magma") {}

        protected:
            float TargetDistance() const override { return kAheadYards; }
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { 0.0f, -kBesideYards } }; }
            uint32 TargetAura() const override { return kHitMe; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFirstMs), Wait(kSecondMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), MagmaPrints().begin(), MagmaPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camelA) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                Creature* camelB = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                reads["camels"] = camelA && camelB ? 1 : 0;
                if (!camelA || !camelB)
                {
                    return;
                }
                if (k == kDropStep)
                {
                    int64 bare = 0;
                    int64 low = 0;
                    int64 high = 0;
                    reads["want"] = Want(*p, bare, low, high) ? 1 : 0;
                    reads["bare"] = bare;
                    reads["low"] = low;
                    reads["high"] = high;
                    DropTotem(*p, kMagmaTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kMagmaTotem ? 1 : 0;
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    m_rec.Note("the hit he wants from a pulse: " + std::to_string(low) + " to " + std::to_string(high) + ", over the bare base " +
                               std::to_string(bare) + "; his fire spell power " +
                               std::to_string(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)));
                    if (totem)
                    {
                        m_rec.Note("hundredths of a yard from the totem to A " + std::to_string(Hundredths(totem->Where().DistanceTo(camelA->Where()))) +
                                   ", to B " + std::to_string(Hundredths(totem->Where().DistanceTo(camelB->Where()))));
                    }
                    return;
                }
                int64 const low = Kept(st, kDropStep, "low");
                int64 const high = Kept(st, kDropStep, "high");
                Pulses(st, reads, k - 1, low, high);
                if (k == kLastStep)
                {
                    EndTotems(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const firstLeast = Kept(st, kSecondStep, "least");
                int64 const lastLeast = Kept(st, kLastStep, "least");
                int64 const leastHit = firstLeast < lastLeast ? firstLeast : lastLeast;
                int64 const firstGreatest = Kept(st, kSecondStep, "greatest");
                int64 const lastGreatest = Kept(st, kLastStep, "greatest");
                int64 const greatestHit = firstGreatest > lastGreatest ? firstGreatest : lastGreatest;
                int64 const outside = Kept(st, kSecondStep, "outside") + Kept(st, kLastStep, "outside");
                int64 const judged = Kept(st, kSecondStep, "judged") + Kept(st, kLastStep, "judged");
                int64 const bare = Kept(st, kDropStep, "bare");
                int64 const low = Kept(st, kDropStep, "low");
                int64 const high = Kept(st, kDropStep, "high");
                bool const staged = Kept(st, kDropStep, "camels") == 1 && Kept(st, kDropStep, "totem") == 1 && Kept(st, kDropStep, "want") == 1;
                bool const pulses = Kept(st, kSecondStep, "a") == kPulsesPerStep && Kept(st, kSecondStep, "b") == kPulsesPerStep &&
                                    Kept(st, kLastStep, "a") == kPulsesPerStep && Kept(st, kLastStep, "b") == kPulsesPerStep &&
                                    Kept(st, kSecondStep, "other") + Kept(st, kLastStep, "other") == 0;
                bool const ok = staged && pulses && outside == 0 && judged >= kMinJudged && leastHit > bare;
                std::string const value = "magma=" + std::to_string(Kept(st, kSecondStep, "a")) + "+" + std::to_string(Kept(st, kLastStep, "a")) + "/" +
                                          std::to_string(Kept(st, kSecondStep, "b")) + "+" + std::to_string(Kept(st, kLastStep, "b")) + ",hit=" +
                                          std::to_string(leastHit) + ".." + std::to_string(greatestHit) + ",want=" + std::to_string(low) + ".." +
                                          std::to_string(high);
                std::string const detail =
                    "Magma Totem (" + U(kMagmaTotemSpell) + ") pulses (" + U(kPulse) + ") every 2 s at every enemy within 8 yards of it, each for the "
                    "scaled base of its effect (0.267 of the level 85 scaling) and 0.067 of his fire spell power";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The least and the greatest hit a pulse may deal, from the client's data: the pulse's effect 0 scaled
            /// (coefficient x the scaling of level 85 of its class, truncated; `bare`) with its bonus coefficient of his fire
            /// spell power, truncated, a few points either side. False when the data is not there.
            bool Want(Player& p, int64& bare, int64& low, int64& high) const
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kPulse);
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                SpellEffectEntry const* effect = info ? info->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                GtSpellScalingEntry const* gt = scaling ? sGtSpellScalingStore.LookupEntry(
                    (int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1) * GT_MAX_LEVEL + kLevel - 1) : NULL;
                if (!scaling || !effect || !gt)
                {
                    return false;
                }
                int64 const base = int64(int32(scaling->Coefficient[0] * gt->value));
                int64 const share = int64(int32(float(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)) * effect->EffectBonusCoefficient));
                bare = base;
                low = base + share - kRoom;
                high = base + share + kRoom;
                return true;
            }

            /// The pulses logged in step `window`'s windows, read at step k: how many hit Camel A (`a`) and Camel B (`b`),
            /// how many hit another unit (`other`), and for the hits that were not critical (`judged`) how many fell outside
            /// [`low`, `high`] (`outside`) and the least and the greatest of them (`least`, `greatest`).
            void Pulses(St const& st, std::map<std::string, int64>& reads, uint32 window, int64 low, int64 high)
            {
                int64 a = 0;
                int64 b = 0;
                int64 other = 0;
                int64 judged = 0;
                int64 crits = 0;
                int64 outside = 0;
                int64 least = 0;
                int64 greatest = 0;
                std::vector<std::string> const windows = StepWindows(window);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode != SMSG_SPELLNONMELEEDAMAGELOG || packets[i].payload.empty() ||
                        std::find(windows.begin(), windows.end(), packets[i].window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) || log.spell != kPulse)
                    {
                        continue;
                    }
                    if (log.target == st.targets[0].GetRawValue())
                    {
                        ++a;
                    }
                    else if (log.target == st.targets[1].GetRawValue())
                    {
                        ++b;
                    }
                    else
                    {
                        ++other;
                        continue;
                    }
                    if (log.hitInfo & 0x2)
                    {
                        ++crits;
                        continue;
                    }
                    int64 const hit = int64(log.damage) + int64(log.absorb) + int64(log.resist);
                    least = judged == 0 || hit < least ? hit : least;
                    greatest = hit > greatest ? hit : greatest;
                    ++judged;
                    outside += hit < low || hit > high ? 1 : 0;
                }
                reads["a"] = a;
                reads["b"] = b;
                reads["other"] = other;
                reads["judged"] = judged;
                reads["outside"] = outside;
                reads["least"] = least;
                reads["greatest"] = greatest;
                m_rec.Note("the pulses of step " + U(window + 1) + ": at A " + std::to_string(a) + ", at B " + std::to_string(b) + ", at another unit " +
                           std::to_string(other) + "; " + std::to_string(judged) + " judged (" + std::to_string(crits) + " critical left out), " +
                           std::to_string(outside) + " outside " + std::to_string(low) + " to " + std::to_string(high) + ", from " +
                           std::to_string(least) + " to " + std::to_string(greatest));
            }

            /// `value` in hundredths, as a whole number a note and a read hold.
            static int64 Hundredths(float value)
            {
                return int64(std::llround(double(value) * 100.0));
            }

            static constexpr uint32 kMagmaTotemSpell = 8190;        ///< the summon; 8188 is its passive
            static constexpr uint32 kPulse = 8187;
            static constexpr uint32 kHitMe = 100446;
            static constexpr uint32 kLevel = 85;
            static constexpr float kAheadYards = 5.0f;
            static constexpr float kBesideYards = 3.0f;
            static constexpr int64 kRoom = 3;                       ///< points of room for the whole numbers
            static constexpr int64 kPulsesPerStep = 2;
            static constexpr int64 kMinJudged = 4;
            static constexpr uint32 kFirstMs = 5000;
            static constexpr uint32 kSecondMs = 4000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kDropStep = 0;
            static constexpr uint32 kSecondStep = 1;
            static constexpr uint32 kLastStep = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterShamanMagmaTotemScenarios(Runner& r)
    {
        r.Register(new ShamanMagmaTotem());
    }
}
