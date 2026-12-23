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
#include "data/world/ObjectMgr.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanEarthbindTotem.cpp
 * @brief Earthen Power's scenario (1618): the spell Earthbind Totem's pulse may cast removes every snare from a friend
 * beside the totem.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Earthbind Totem (2484), its passive (6474) and the Earthbind it triggers (3600), of Earthen
        /// Power (59566), and of the two snares the friend is put under: Hamstring (1715) and Wing Clip (2974), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& EarthbindPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 2484: 26 fields, fnv 0dc5573a
{ 2484, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2630 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6474: 26 fields, fnv cfeeefc2
{ 6474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 3600 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3600: 26 fields, fnv 77354e88
{ 3600, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59566: 26 fields, fnv 031f89cb
{ 59566, { { "eff0.present", 1 }, { "eff0.Effect", 108 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2974: 26 fields, fnv 5ca4e43e
{ 2974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1618 `shaman-earthen-power`: a level 85 dwarf shaman at 3000 spell power, a level 85 human mage, the friend, 5 yards
         * from him in his group, and a Camel 25 yards away, out of the totem's reach. The friend is put by call under
         * Hamstring (1715, a snare, mechanic 11; the Camel's) and Wing Clip (2974, a snare; his): two snares of two casters,
         * two different spells whose icons differ, so that they stand together. Earthbind Totem (2484, his triggered cast at
         * himself) is dropped, and the totem casts Earthen Power (59566, triggered, at the friend): a dispel of the snares
         * of the totem's allies within 10 yards of value 1. The talent's proc, which casts it on the totem's pulse, is the
         * Enhancement wave's, so the cast is by call. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the friend put under the two snares, the totem dropped and its 59566 cast at the friend; the
         *     step lasts 1.5 s;
         *  2. at 1.8 s: what the friend holds is read; the totem ended; he and the friend leave the group; the step lasts 1.0 s.
         *
         * `snares`: `snares=<the friend's 1715 and 2974 held before the cast>/<held at the read>`. OK at `snares=2/0`: the
         * spell takes both snares (the client's text: it removes "all snare effects"). The master takes one holder: BUG at
         * `snares=2/1`.
         */
        class ShamanEarthenPower : public ShamanProofScenario
        {
        public:
            ShamanEarthenPower() : ShamanProofScenario("shaman-earthen-power", 1618, "snares") {}

        protected:
            float TargetDistance() const override { return kCamelYards; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), EarthbindPrints().begin(), EarthbindPrints().end());
                return prints;
            }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away");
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
                    return;
                }
                reads["ran"] = 1;
                Player* friendPlayer = Friend();
                reads["friend"] = friendPlayer ? 1 : 0;
                if (k == kCastStep)
                {
                    if (friendPlayer)
                    {
                        PutAura(friendPlayer, kHamstring, camel);
                        PutAura(friendPlayer, kWingClip, p);
                    }
                    reads["snares"] = Holds(friendPlayer, kHamstring) + Holds(friendPlayer, kWingClip);
                    m_rec.Note("the friend under " + U(kHamstring) + " " + HolderOf(friendPlayer, kHamstring) + ", " + U(kWingClip) + " " +
                               HolderOf(friendPlayer, kWingClip));
                    DropTotem(*p, kEarthbindTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kEarthbindTotem ? 1 : 0;
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    if (totem && friendPlayer)
                    {
                        totem->CastSpell(friendPlayer, kEarthenPower, true);
                        m_rec.Note("the totem casts " + U(kEarthenPower) + " at the friend, triggered");
                    }
                    return;
                }
                reads["snares"] = Holds(friendPlayer, kHamstring) + Holds(friendPlayer, kWingClip);
                m_rec.Note("after Earthen Power: " + U(kHamstring) + " " + HolderOf(friendPlayer, kHamstring) + ", " + U(kWingClip) + " " +
                           HolderOf(friendPlayer, kWingClip));
                EndTotems(p);
                LeaveTheGroup(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kCastStep, "friend") == 1 && Kept(st, kCastStep, "totem") == 1 && Kept(st, kCastStep, "snares") == 2;
                bool const ok = staged && Kept(st, kReadStep, "snares") == 0;
                std::string const value = "snares=" + std::to_string(Kept(st, kCastStep, "snares")) + "/" + std::to_string(Kept(st, kReadStep, "snares"));
                std::string const detail =
                    "Earthen Power (" + U(kEarthenPower) + ": a dispel of snares of value 1) takes every snare the friend holds (the text: it removes "
                    "all snare effects); the master takes one holder, so one of the two snares stays";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kEarthbindTotemSpell = 2484;   ///< the summon; 6474 is its passive
            static constexpr uint32 kEarthenPower = 59566;         ///< dispel mechanic 11 at the allies within 10 yards
            static constexpr uint32 kHamstring = 1715;             ///< a snare (mechanic 11 on its effect), 15 s, icon 23
            static constexpr uint32 kWingClip = 2974;              ///< a snare (mechanic 11 on its effect), 10 s, icon 517
            static constexpr float kFriendYards = 5.0f;
            static constexpr float kCamelYards = 25.0f;
            static constexpr uint32 kCastMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kCastStep = 0;
            static constexpr uint32 kReadStep = 1;
            static constexpr size_t kSteps = 2;
        };

        /// The fingerprints of Earthen Power rank 2 (51524) and rank 1 (51523), the talent, as prints.py writes them from
        /// the client data.
        std::vector<SpellPrint> const& EarthenPowerTalentPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51524: 26 fields, fnv c34c7034
                { 51524, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51523: 26 fields, fnv 9b50fda6
                { 51523, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1715 `shaman-earthen-power-pulse`: no tree: a level 85 dwarf shaman at 3000 spell power, Earthen Power rank 2
         * (51524) put on him by call, two level 85 human mages in his group, the first 5 yards from him and the second 20
         * (the totem's pulses reach the allies within 10 yards of it), and a Camel 25 yards away. Hamstring (1715, a snare,
         * mechanic 11) is put by call on both friends, the Camel its caster. Earthbind Totem (2484, his triggered cast at
         * himself) is dropped at the first step; its passive (6474) pulses every 3 s from the drop. The steps are waits whose
         * acts are named, a time being the one after the drop:
         *  1. 0.0 s: the friends snared, the totem dropped;
         *  2. 2.0 s: the snares read (held), before the first pulse;
         *  3. 4.0 s: read after the first pulse (3 s): the near friend's and the far friend's snare; both snared again;
         *  4. 11.0 s: read after the pulses at 6 s and 9 s; rank 2 taken off him, rank 1 (51523) put on him by call, both
         *     friends snared again;
         *  5-14. 13.5 s and each 3 s after: read after one pulse of rank 1 (at 12 s, 15 s ... 39 s), the near friend's snare
         *     held or gone, the near friend snared again for the next;
         *  15. the totem ended, he and the friends leave the group.
         *
         * `earthenPower`: `earthenPower=near=<held|gone>,far=<held|gone>,r1=<n>/<samples>`: `near` is `gone` when the near
         * friend's snare is gone at the 4 s and 11 s reads (rank 2 frees every pulse), `far` is `held` when the far friend's
         * snare stands at the 2 s, 4 s and 11 s reads (20 yards is out of the pulse's 10 yards), `r1` the pulses of rank 1
         * (50 percent, a roll) after which the near friend's snare was gone, of the ten read. The casts of Earthen Power (59566) and of the
         * pulse (3600) in the windows are counted and printed. OK at `near=gone,far=held` with `r1 >= 1` (P of no free in ten
         * rolls 0.1 percent): the pulse casts Earthen Power on the talent's chance and the allies in reach lose their snares.
         * The master has no row on the totem's passive: BUG at `near=held,far=held,r1=0`.
         */
        class ShamanEarthenPowerPulse : public ShamanProofScenario
        {
        public:
            ShamanEarthenPowerPulse() : ShamanProofScenario("shaman-earthen-power-pulse", 1715, "earthenPower") {}

        protected:
            float TargetDistance() const override { return kCamelYards; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(2000));                           // 0: the drop
                steps.push_back(Wait(2000));                           // 1: 2 s
                steps.push_back(Wait(7000));                           // 2: 4 s
                steps.push_back(Wait(2500));                           // 3: 11 s
                for (uint32 k = kFirstSample; k < kLastSample; ++k)    // 4..12: 13.5 s and each 3 s on
                {
                    steps.push_back(Wait(3000));
                }
                steps.push_back(Wait(1000));                           // 13: the last sample
                steps.push_back(Wait(500));                            // 14: the end
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), EarthbindPrints().begin(), EarthbindPrints().end());
                prints.insert(prints.end(), EarthenPowerTalentPrints().begin(), EarthenPowerTalentPrints().end());
                return prints;
            }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kNearYards);
                m_remote = ObjectGuid();
                Player* remote = SpawnPlayer(P0.x, P0.y + kFarYards, Ground(P0.x, P0.y + kFarYards, P0.z), PlayerFacing(), CLASS_MAGE);
                if (remote && m_group)
                {
                    m_remote = remote->GetObjectGuid();
                    remote->SetLevel(kFriendLevel);
                    remote->InitStatsForLevel(true);
                    remote->SetGroup(m_group.get(), 0);
                }
                PutAura(&p, kEarthenPowerRankTwo, &p);
                m_rec.Note(std::string("two friends, level ") + U(kFriendLevel) + " mages, " + (staged && remote ? "spawned" : "not both spawned") +
                           " in his group, " + std::to_string(int(kNearYards)) + " and " + std::to_string(int(kFarYards)) +
                           " yards away; Earthen Power rank 2 put on him by call: " + (Holds(&p, kEarthenPowerRankTwo) ? "held" : "not held"));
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
                    return;
                }
                reads["ran"] = 1;
                Player* closeFriend = Friend();
                Player* remote = sPlayerRegistry.Find(m_remote);
                if (k == kDropStep)
                {
                    reads["friends"] = closeFriend && remote ? 1 : 0;
                    Snare(closeFriend, camel);
                    Snare(remote, camel);
                    DropTotem(*p, kEarthbindTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kEarthbindTotem ? 1 : 0;
                    reads["nearSnare"] = Holds(closeFriend, kHamstring);
                    reads["remoteSnare"] = Holds(remote, kHamstring);
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    m_rec.Note("both friends snared by " + U(kHamstring) + " by call: near " + HolderOf(closeFriend, kHamstring) + ", far " + HolderOf(remote, kHamstring));
                    return;
                }
                if (k == kEndStep)
                {
                    EndTotems(p);
                    if (remote)
                    {
                        remote->SetGroup(NULL);
                    }
                    LeaveTheGroup(p);
                    return;
                }
                reads["nearSnare"] = Holds(closeFriend, kHamstring);
                reads["remoteSnare"] = Holds(remote, kHamstring);
                reads["rank2"] = Holds(p, kEarthenPowerRankTwo);
                reads["rank1"] = Holds(p, kEarthenPowerRankOne);
                m_rec.Note(std::string("read: the near friend's ") + U(kHamstring) + " " + HolderOf(closeFriend, kHamstring) + ", the far friend's " +
                           HolderOf(remote, kHamstring) + "; rank 2 " + (reads["rank2"] ? "held" : "not held") + ", rank 1 " +
                           (reads["rank1"] ? "held" : "not held"));
                if (k == kFirstReadStep || k == kSecondReadStep)
                {
                    Snare(closeFriend, camel);
                    Snare(remote, camel);
                }
                if (k == kSecondReadStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kEarthenPowerRankTwo);
                    PutAura(p, kEarthenPowerRankOne, p);
                    reads["swapped"] = Holds(p, kEarthenPowerRankOne);
                    m_rec.Note(std::string("rank 2 taken off him, rank 1 put on him by call: ") + (reads["swapped"] ? "held" : "not held"));
                }
                else if (k >= kFirstSample)
                {
                    Snare(closeFriend, camel);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kDropStep, "friends") == 1 && Kept(st, kDropStep, "totem") == 1 &&
                                    Kept(st, kDropStep, "nearSnare") == 1 && Kept(st, kDropStep, "remoteSnare") == 1 &&
                                    Kept(st, kBeforeStep, "nearSnare") == 1 && Kept(st, kBeforeStep, "remoteSnare") == 1 &&
                                    Kept(st, kBeforeStep, "rank2") == 1 && Kept(st, kSecondReadStep, "swapped") == 1;
                bool const nearGone = Kept(st, kFirstReadStep, "nearSnare") == 0 && Kept(st, kSecondReadStep, "nearSnare") == 0;
                bool const remoteHeld = Kept(st, kFirstReadStep, "remoteSnare") == 1 && Kept(st, kSecondReadStep, "remoteSnare") == 1;
                uint32 gone = 0;
                uint32 samples = 0;
                for (uint32 k = kFirstSample; k <= kLastSample; ++k)
                {
                    ++samples;
                    gone += Kept(st, k, "nearSnare") == 0 ? 1 : 0;
                }
                uint32 earthenPower = 0, pulses = 0;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    earthenPower += CountOf(st.seen[k].triggered, kEarthenPower);
                    pulses += CountOf(st.seen[k].triggered, kEarthbindPulse);
                }
                bool const ok = staged && nearGone && remoteHeld && gone >= 1;
                std::string const value = std::string("earthenPower=near=") + (nearGone ? "gone" : "held") + ",far=" + (remoteHeld ? "held" : "gone") + ",r1=" +
                                          U(gone) + "/" + U(samples) + ",casts=" + U(earthenPower) + ",pulses=" + U(pulses);
                std::string const detail =
                    "Earthbind Totem's pulse (" + U(kEarthbindPassive) + ", every 3 s) casts Earthen Power (" + U(kEarthenPower) + ") on the owner's talent: rank 2 always, rank 1 "
                    "on 50 percent, taking every snare off the allies within 10 yards of the totem and none off the friend 20 yards away; the master has no row "
                    "on the passive" + (staged ? std::string() : std::string("; the staging did not hold (the friends, the totem, the snares or the rank)"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `friendPlayer` snared by Hamstring by call, the Camel its caster, the snare he held put off first.
            static void Snare(Player* friendPlayer, Creature* camel)
            {
                if (friendPlayer)
                {
                    friendPlayer->Auras().RemoveAurasDueToSpell(kHamstring);
                    PutAura(friendPlayer, kHamstring, camel);
                }
            }

            static constexpr uint32 kEarthbindTotemSpell = 2484;       ///< the summon; 6474 is its passive
            static constexpr uint32 kEarthbindPassive = 6474;          ///< a periodic trigger of the pulse, every 3 s
            static constexpr uint32 kEarthbindPulse = 3600;
            static constexpr uint32 kEarthenPower = 59566;             ///< dispel mechanic 11 at the allies within 10 yards
            static constexpr uint32 kEarthenPowerRankOne = 51523;      ///< 50 percent
            static constexpr uint32 kEarthenPowerRankTwo = 51524;      ///< 100 percent
            static constexpr uint32 kHamstring = 1715;                 ///< a snare (mechanic 11 on its effect), 15 s
            static constexpr float kNearYards = 5.0f;
            static constexpr float kFarYards = 20.0f;
            static constexpr float kCamelYards = 25.0f;
            static constexpr uint32 kDropStep = 0;
            static constexpr uint32 kBeforeStep = 1;
            static constexpr uint32 kFirstReadStep = 2;
            static constexpr uint32 kSecondReadStep = 3;
            static constexpr uint32 kFirstSample = 4;
            static constexpr uint32 kLastSample = 13;
            static constexpr uint32 kEndStep = 14;
            static constexpr size_t kSteps = 15;

            ObjectGuid m_remote;                ///< the friend 20 yards away
        };
    }

    void RegisterShamanEarthbindTotemScenarios(Runner& r)
    {
        r.Register(new ShamanEarthenPower());
        r.Register(new ShamanEarthenPowerPulse());
    }
}
