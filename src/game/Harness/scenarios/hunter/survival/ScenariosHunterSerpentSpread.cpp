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

#include "Harness/scenarios/hunter/survival/HunterSurvivalPrints.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterSerpentSpread.cpp
 * @brief Serpent Spread's stings (2778) and two hunters' stings on one unit (2779).
 */

namespace Harness
{
    namespace
    {
        uint32 const kSting = 1978;
        uint32 const kShortSting = 88453;
        uint32 const kLongerSting = 88466;
        uint32 const kCamelHealth = 50000000;
        uint32 const kBows = 264;

        /**
         * S2778 `hunter-serpent-spread`: ranged attack power 10000, Serpent Spread 2/2 (87935) and Improved Serpent
         * Sting 2/2 (82834); the Camel and two more within 8 yards of it, those two within a yard of each other.
         * Multi-Shot puts the stings on all three; the ticks of the Camel's are read; a second Multi-Shot renews them in
         * the middle of a tick; his own 1978 with 2 s and with 12 s left meets a Multi-Shot; Cobra Shot lengthens a
         * short sting with 4 s left; last Multi-Shot with rank 1 (87934). A second hunter's sting on the Camel, set to
         * his own's time, measures what Multi-Shot adds to his 1978.
         *
         * `stings=<per Camel>,hits=<per Camel>,ticks=<n>:<amount>,again=<the renewed sting's whole time>,long=<from
         * 2 s>/<from 12 s>,cobra=<time it has in all>,
         * rank1=<hits per Camel that holds 88453>`.
         *
         * BUG `stings=0/0/0,hits=0/0/0,ticks=0,again=none,long=2000/12000,cobra=none,rank1=0/0/0`, OK
         * `stings=1/1/1,hits=1/1/1,ticks=3:1260,again=9000+rest,long=9000/12000,cobra=10000,rank1=1/1/1`: every unit
         * Multi-Shot hits gets a sting with its own hit; a long sting is raised to the short one's time, not shortened.
         */
        class HunterSerpentSpread : public HunterProofScenario
        {
        public:
            HunterSerpentSpread() : HunterProofScenario("hunter-serpent-spread", 2778, "hunterSerpentSpread") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSting, kCobraShot, kMultiShot }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 5.0f), std::make_pair(0.0f, 5.6f) };
            }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs),           // k0: the first Multi-Shot
                         WaitRead(kRunOutMs, kRunOutMs - kStepMs),  // k1: its stings tick out
                         WaitRead(kSecondMs, kSecondMs - kStepMs),  // k2: stings for the renewal
                         WaitRead(kStepMs, kReadMs),           // k3: the renewal
                         WaitRead(kStepMs, kReadMs),           // k4: 1978 put on, both hunters'
                         WaitRead(kStepMs, kReadMs),           // k5: from 2 s
                         WaitRead(kStepMs, kReadMs),           // k6: 1978 put on again
                         WaitRead(kStepMs, kReadMs),           // k7: from 12 s
                         WaitRead(kStepMs, kReadMs),           // k8: a short sting
                         WaitRead(kCobraMs, kCobraReadMs),     // k9: Cobra Shot on it
                         WaitRead(kStepMs, kReadMs) };         // k10: rank 1
            }

            std::vector<SpellPrint> Prints() const override { return HunterStingPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < kCamels)
                {
                    return;
                }
                Mark(st, k, atRead);
                Creature* camels[kCamels] = { camel, Get(st.targets[1]), Get(st.targets[2]) };
                if (!camels[1] || !camels[2])
                {
                    return;
                }
                if (!atRead)
                {
                    for (Creature* each : camels)
                    {
                        each->SetMaxHealth(kCamelHealth);
                        each->SetHealth(kCamelHealth);
                    }
                    p->SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 0.0f);
                    Act(k, *p, camels);
                }
                else
                {
                    Read(k, *p, camels);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (m_power != kPower || !m_armed || !m_held)
                {
                    return "INVALID(the attack power, the second hunter or a passive did not hold)";
                }
                bool const ok = Value() == "stings=1/1/1,hits=1/1/1,ticks=3:1260,again=9000+rest,long=9000/12000,"
                                           "cobra=10000,rank1=1/1/1";
                return Value() + (ok ? "(OK: " : "(BUG: ") + "Multi-Shot puts a short Serpent Sting on everybody it "
                       "hits, and a long one of his is only raised to it)";
            }

        private:
            static constexpr uint32 kCobraShot = 77767;
            static constexpr uint32 kMultiShot = 2643;
            static constexpr uint32 kHit = 83077;
            static constexpr uint32 kSpread1 = 87934;
            static constexpr uint32 kSpread2 = 87935;
            static constexpr uint32 kImproved2 = 82834;
            static constexpr int32 kPower = 10000;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kReadMs = 1800;         ///< Multi-Shot and the stings it casts have landed
            static constexpr uint32 kCobraMs = 3500;
            static constexpr uint32 kCobraReadMs = 3200;    ///< Cobra Shot's 2 s and its flight are over
            static constexpr uint32 kRunOutMs = 12000;      ///< a 9 s sting has run out
            static constexpr uint32 kSecondMs = 5000;       ///< the second Multi-Shot meets the stings between ticks
            static constexpr uint32 kCamels = 3;
            static constexpr uint32 kSteps = 11;

            /// `spell` cast triggered at the Camel, every hit landing and no critical strike.
            void Shot(Player& p, Creature& camel, uint32 spell)
            {
                DropForced();
                for (uint32 n = 0; n < 10; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                }
                for (uint32 n = 0; n < kCritRolls; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                ReadyCast(p, spell);
                m_from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, true);
            }

            static void Clear(Creature* const (&camels)[kCamels])
            {
                for (Creature* each : camels)
                {
                    for (uint32 sting : { kSting, kShortSting, kLongerSting })
                    {
                        each->Auras().RemoveAurasDueToSpell(sting);
                    }
                }
            }

            static SpellAuraHolder* Held(Creature const& camel, Player const& caster, uint32 sting)
            {
                return camel.Auras().GetSpellAuraHolder(sting, caster.GetObjectGuid());
            }

            void Act(uint32 k, Player& p, Creature* const (&camels)[kCamels])
            {
                Creature& camel = *camels[0];
                switch (k)
                {
                    case 0:
                    {
                        m_power = HoldRangedPower(p, kPower);
                        p.learnSpell(kSpread2, false);
                        p.CastSpell(&p, kImproved2, true);
                        m_held = p.HasSpell(kSpread2) && p.Auras().HasAura(kImproved2);
                        if (Player* const friendly = FriendCaster(CLASS_HUNTER))
                        {
                            m_mateGuid = friendly->GetObjectGuid();
                            friendly->learnSpell(kBows, false);
                            m_armed = GiveRanged(*friendly, kBow) != NULL;
                        }
                        Shot(p, camel, kMultiShot);
                        m_first = m_from;
                        break;
                    }
                    case 2:
                        Clear(camels);
                        Shot(p, camel, kMultiShot);
                        break;
                    case 3:
                        Shot(p, camel, kMultiShot);
                        break;
                    case 4:
                    case 6:
                        Clear(camels);
                        Shot(p, camel, kSting);
                        if (Player* const mate = sPlayerRegistry.Find(m_mateGuid))
                        {
                            Force(*mate, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                            mate->CastSpell(&camel, kSting, true);
                        }
                        break;
                    case 5:
                    case 7:
                    {
                        Player* const mate = sPlayerRegistry.Find(m_mateGuid);
                        SpellAuraHolder* const own = Held(camel, p, kSting);
                        SpellAuraHolder* const other = mate ? Held(camel, *mate, kSting) : NULL;
                        if (own && other)
                        {
                            int32 const left = k == 5 ? 2000 : 12000;
                            own->SetAuraDuration(left);
                            other->SetAuraDuration(left);
                        }
                        else
                        {
                            m_armed = false;
                        }
                        // the flight of Multi-Shot at its 30 yards a second
                        float const yards = std::hypot(camel.Where().X() - p.Where().X(),
                                                       camel.Where().Y() - p.Where().Y());
                        m_flightMs = int32(yards / 30.0f * IN_MILLISECONDS);
                        Shot(p, camel, kMultiShot);
                        break;
                    }
                    case 8:
                        Clear(camels);
                        Shot(p, camel, kMultiShot);
                        break;
                    case 9:
                    {
                        // the second Camel's sting is left alone and measures what Cobra Shot added
                        for (uint32 n = 0; n < 2; ++n)
                        {
                            if (SpellAuraHolder* sting = Held(*camels[n], p, kLongerSting))
                            {
                                sting->SetAuraDuration(4000);
                            }
                        }
                        Shot(p, camel, kCobraShot);
                        break;
                    }
                    case 10:
                        Clear(camels);
                        p.removeSpell(kSpread2, false, false);
                        p.learnSpell(kSpread1, false);
                        Shot(p, camel, kMultiShot);
                        break;
                    default:
                        break;
                }
            }

            void Read(uint32 k, Player const& p, Creature* const (&camels)[kCamels])
            {
                Creature const& camel = *camels[0];
                switch (k)
                {
                    case 0:
                    {
                        std::vector<int64> stings;
                        std::vector<int64> hits;
                        for (Creature const* each : camels)
                        {
                            stings.push_back(Held(*each, p, kLongerSting) ? 1 : 0);
                            hits.push_back(HitsOn(p, *each));
                        }
                        m_stings = Slashed(stings);
                        m_hits = Slashed(hits);
                        break;
                    }
                    case 1:
                        CountTicks(p, camel);
                        break;
                    case 3:
                    {
                        SpellAuraHolder const* sting = Held(camel, p, kLongerSting);
                        int32 const whole = sting ? sting->GetAuraMaxDuration() : 0;
                        m_again = !sting ? "none"
                                  : whole > 9000 && whole < 12000 ? std::string("9000+rest")
                                                                  : std::to_string(whole);
                        break;
                    }
                    case 5:
                    case 7:
                    {
                        Player const* mate = sPlayerRegistry.Find(m_mateGuid);
                        SpellAuraHolder const* own = Held(camel, p, kSting);
                        SpellAuraHolder const* other = mate ? Held(camel, *mate, kSting) : NULL;
                        if (!other)
                        {
                            break;
                        }
                        int32 const set = k == 5 ? 2000 : 12000;
                        // the other sting ran on untouched: the difference is what Multi-Shot added at its hit
                        int32 const added = (own ? own->GetAuraDuration() : 0) - other->GetAuraDuration();
                        int32 const at = added > 100 ? set - m_flightMs + added : set;
                        (k == 5 ? m_fromTwo : m_fromTwelve) = int64(std::llround(at / 500.0)) * 500;
                        break;
                    }
                    case 9:
                    {
                        SpellAuraHolder const* lengthened = Held(camel, p, kLongerSting);
                        SpellAuraHolder const* alone = Held(*camels[1], p, kLongerSting);
                        m_cobra = lengthened && alone
                                      ? std::to_string(int64(std::llround(
                                            (4000 + lengthened->GetAuraDuration() - alone->GetAuraDuration()) /
                                            500.0)) * 500)
                                      : std::string("none");
                        break;
                    }
                    case 10:
                    {
                        std::vector<int64> hits;
                        for (Creature const* each : camels)
                        {
                            hits.push_back(Held(*each, p, kShortSting) ? HitsOn(p, *each) : 0);
                        }
                        m_rankOne = Slashed(hits);
                        m_rec.Note(Value());
                        GroupBreak(const_cast<Player&>(p));
                        break;
                    }
                    default:
                        break;
                }
            }

            /// The damage lines of 83077 on `camel` since the act.
            int64 HitsOn(Player const& p, Creature const& camel) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 hits = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.attacker == p.GetObjectGuid().GetRawValue() &&
                        log.target == camel.GetObjectGuid().GetRawValue() && log.spell == kHit)
                    {
                        ++hits;
                    }
                }
                return hits;
            }

            /// The ticks of 88466 on `camel` since the first Multi-Shot, as `<n>:<amounts>`, `0` for none.
            void CountTicks(Player const& p, Creature const& camel)
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                std::vector<int64> amounts;
                uint32 ticks = 0;
                for (size_t i = m_first; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog log;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.caster != p.GetObjectGuid().GetRawValue() ||
                        log.target != camel.GetObjectGuid().GetRawValue() || log.spell != kLongerSting)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                    {
                        if (entry.aura != SPELL_AURA_PERIODIC_DAMAGE)
                        {
                            continue;
                        }
                        ++ticks;
                        if (std::find(amounts.begin(), amounts.end(), int64(entry.amount)) == amounts.end())
                        {
                            amounts.push_back(int64(entry.amount));
                        }
                    }
                }
                m_ticks = ticks ? std::to_string(ticks) + ":" + Slashed(amounts) : std::string("0");
            }

            std::string Value() const
            {
                return "stings=" + m_stings + ",hits=" + m_hits + ",ticks=" + m_ticks + ",again=" + m_again +
                       ",long=" + Slashed({ m_fromTwo, m_fromTwelve }) + ",cobra=" + m_cobra + ",rank1=" +
                       m_rankOne;
            }

            static constexpr uint32 kCritRolls = 30;        ///< more than the hits and ticks of three stings

            ObjectGuid m_mateGuid;
            bool m_armed = false;
            bool m_held = false;
            int32 m_power = 0;
            int32 m_flightMs = 0;
            size_t m_from = 0;
            size_t m_first = 0;
            std::string m_stings = "-";
            std::string m_hits = "-";
            std::string m_ticks = "-";
            std::string m_again = "-";
            std::string m_cobra = "-";
            int64 m_fromTwo = -1;
            int64 m_fromTwelve = -1;
            std::string m_rankOne = "-";
        };

        /**
         * S2779 `hunter-stings-beside`: hunter A's Serpent Sting and hunter B's short one (88466) on one Camel; then A's
         * short sting and after it his long one; then A's long one and after it his Wyvern Sting. The short stings are
         * cast triggered, so no talent is needed.
         *
         * `two=<of the two hunters' stings held>,own=<A's stings held>,wyvern=<A's stings held>`.
         *
         * A guard, the same before and after: `two=2,own=1978,wyvern=19386`: two hunters' stings stand together, one
         * hunter has one.
         */
        class HunterStingsBeside : public HunterProofScenario
        {
        public:
            HunterStingsBeside() : HunterProofScenario("hunter-stings-beside", 2779, "hunterStingsBeside") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSting, kWyvern }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs)); }

            std::vector<SpellPrint> Prints() const override { return HunterStingPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                if (atRead)
                {
                    Read(k, *p, *camel);
                    return;
                }
                switch (k)
                {
                    case 0:
                        if (Player* const friendly = FriendCaster(CLASS_HUNTER))
                        {
                            m_mateGuid = friendly->GetObjectGuid();
                            friendly->learnSpell(kBows, false);
                            m_armed = GiveRanged(*friendly, kBow) != NULL;
                        }
                        Shot(*p, *camel, kSting);
                        if (Player* const mate = sPlayerRegistry.Find(m_mateGuid))
                        {
                            Force(*mate, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                            mate->CastSpell(camel, kLongerSting, true);
                        }
                        break;
                    case 1:
                        Clear(*camel);
                        Shot(*p, *camel, kLongerSting);
                        break;
                    case 2:
                        Shot(*p, *camel, kSting);
                        break;
                    case 3:
                        Clear(*camel);
                        Shot(*p, *camel, kSting);
                        break;
                    default:
                        Shot(*p, *camel, kWyvern);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_armed)
                {
                    return "INVALID(the second hunter or his bow did not hold)";
                }
                bool const ok = Value() == "two=2,own=1978,wyvern=19386";
                return Value() + (ok ? "(OK: " : "(BUG: ") + "two hunters' stings stand together and one hunter has "
                       "one on a unit)";
            }

        private:
            static constexpr uint32 kWyvern = 19386;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kReadMs = 1500;         ///< a sting has landed
            static constexpr uint32 kSteps = 5;

            static void Shot(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, true);
            }

            static void Clear(Creature& camel)
            {
                for (uint32 sting : { kSting, kShortSting, kLongerSting, kWyvern })
                {
                    camel.Auras().RemoveAurasDueToSpell(sting);
                }
            }

            /// The caster's stings on the Camel, joined by `+`; `none` for none.
            static std::string Stings(Creature const& camel, Player const& caster)
            {
                std::string held;
                for (uint32 sting : { kSting, kShortSting, kLongerSting, kWyvern })
                {
                    if (camel.Auras().GetSpellAuraHolder(sting, caster.GetObjectGuid()))
                    {
                        held += (held.empty() ? "" : "+") + std::to_string(sting);
                    }
                }
                return held.empty() ? std::string("none") : held;
            }

            void Read(uint32 k, Player const& p, Creature const& camel)
            {
                if (k == 0)
                {
                    Player const* mate = sPlayerRegistry.Find(m_mateGuid);
                    m_two = (camel.Auras().GetSpellAuraHolder(kSting, p.GetObjectGuid()) ? 1 : 0) +
                            (mate && camel.Auras().GetSpellAuraHolder(kLongerSting, mate->GetObjectGuid()) ? 1 : 0);
                }
                else if (k == 2)
                {
                    m_own = Stings(camel, p);
                }
                else if (k == 4)
                {
                    m_wyvern = Stings(camel, p);
                    m_rec.Note(Value());
                    GroupBreak(const_cast<Player&>(p));
                }
            }

            std::string Value() const
            {
                return "two=" + std::to_string(m_two) + ",own=" + m_own + ",wyvern=" + m_wyvern;
            }

            ObjectGuid m_mateGuid;
            bool m_armed = false;
            int64 m_two = -1;
            std::string m_own = "-";
            std::string m_wyvern = "-";
        };
    }

    void RegisterHunterSerpentSpreadScenarios(Runner& r)
    {
        r.Register(new HunterSerpentSpread());
        r.Register(new HunterStingsBeside());
    }
}
