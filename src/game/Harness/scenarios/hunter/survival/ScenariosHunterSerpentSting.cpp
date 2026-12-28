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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterSerpentSting.cpp
 * @brief The scenarios of Serpent Sting: Cobra Shot lengthening it (2612) and the chance its ticks crit with (2613).
 */

namespace Harness
{
    namespace
    {
        /// What both scenarios share: the sting, the Camel's health and the two weapon crit fields.
        class HunterStingScenario : public HunterProofScenario
        {
        public:
            HunterStingScenario(char const* name, int order, char const* ownCategory)
                : HunterProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kSerpentSting = 1978;
            static constexpr uint32 kCobraShot = 77767;
            static constexpr uint32 kCobraFocus = 91954;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr int32 kPower = 10000;

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 1978: 49 fields, fnv 44fb29fb
{ 1978, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 271 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.EffectSpellClassMask.Flags", -8610318433772209657 }, { "eff1.EffectSpellClassMask.Flags2", 4440577 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77767: 49 fields, fnv 3e6249e6
{ 77767, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 91954: 26 fields, fnv af1a61d7
{ 91954, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            /// His ranged and his melee critical strike chance written into the two sheet fields.
            static void WriteCrit(Player& p, float ranged, float melee)
            {
                p.SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, ranged);
                p.SetFloatValue(PLAYER_CRIT_PERCENTAGE, melee);
            }

            /// `spell` cast triggered at the Camel as a shot that hits and does not crit on the spot.
            static void Shot(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, true);
                DropForced();
            }

            /// The ticks of the hunter's sting since packet `from`: the amount and whether it crit.
            std::vector<std::pair<int64, bool> > StingTicks(size_t from, Player const& p) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                std::vector<std::pair<int64, bool> > ticks;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog log;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.caster != p.GetObjectGuid().GetRawValue() || log.spell != kSerpentSting)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                    {
                        if (entry.aura == SPELL_AURA_PERIODIC_DAMAGE)
                        {
                            ticks.push_back(std::make_pair(int64(entry.amount), entry.critical != 0));
                        }
                    }
                }
                return ticks;
            }
        };

        /**
         * S2612 `hunter-cobra-renews-serpent-sting`: hunters A and B each put their Serpent Sting on the Camel (ranged
         * attack power 10000, no critical strikes). A's Cobra Shot lands in the sting's first tick period; then both
         * stings are taken off and put on anew, A's attack power goes to 20000 and A's Cobra Shot lands in the second
         * tick period. The ticks of that sting are read, and A casts the sting again.
         *
         * `added=<ms>/<ms>,other=<ms>,over18=<yes|no>,ticks=<n>:<amount>,recast=<amount>`: the time each Cobra Shot
         * added to A's sting (against B's, rounded to 100 ms), the most B's sting grew past 15 s, whether A's ever
         * passed 18 s, the ticks of the second sting and their amounts, and the first tick of the recast.
         *
         * OK at `added=3000/6000,other=0,over18=no,ticks=7:1260,recast=2060`: Cobra Shot gives 6 s, up to 15 s and the
         * rest of the running tick; a tick is 460 and 0.08 of the attack power the sting was put on with.
         */
        class HunterCobraRenewsSerpentSting : public HunterStingScenario
        {
        public:
            HunterCobraRenewsSerpentSting()
                : HunterStingScenario("hunter-cobra-renews-serpent-sting", 2612, "hunterCobraRenewsSerpentSting") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kCobraCastMs), WaitRead(kPeriodMs / 2, kLandMs), Wait(kSecondMs - kCobraCastMs),
                         Wait(kCobraCastMs), WaitRead(kRunOutMs, kLandMs), WaitRead(kRecastMs, kRecastReadMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    Player* const friendly = FriendCaster(CLASS_HUNTER);
                    if (!friendly)
                    {
                        m_rec.Note("the second hunter was not spawned");
                        return;
                    }
                    m_mateGuid = friendly->GetObjectGuid();
                    friendly->learnSpell(kBows, false);
                    m_armed = GiveRanged(*friendly, kBow) != NULL;
                    HoldRangedPower(*friendly, kPower);
                    m_power = HoldRangedPower(*p, kPower);
                }
                Player* const mate = sPlayerRegistry.Find(m_mateGuid);
                if (!mate)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                WriteCrit(*p, 0.0f, 0.0f);
                WriteCrit(*mate, 0.0f, 0.0f);

                if (k == 0 && !atRead)
                {
                    Stings(*p, *mate, *camel);
                    BeginCobraShot(*p, *camel);
                }
                else if (k == 3 && !atRead)
                {
                    HoldRangedPower(*p, 2 * kPower);             // a sting worked out again would tick higher
                    BeginCobraShot(*p, *camel);
                }
                else if (k == 1 || k == 4)
                {
                    // the shot is off soon and lands before the read
                    if (!atRead)
                    {
                        m_before = Left(*camel, *p) - Left(*camel, *mate);
                    }
                    else
                    {
                        DropForced();
                        Measure(*p, *mate, *camel, k == 1 ? 0 : 1);
                    }
                }
                else if (k == 2 && !atRead)
                {
                    camel->Auras().RemoveAurasDueToSpell(kSerpentSting);
                    m_from = m_rec.Packets().size();
                    Stings(*p, *mate, *camel);
                }
                else if (k == 5 && !atRead)
                {
                    std::vector<std::pair<int64, bool> > const ticks = StingTicks(m_from, *p);
                    std::vector<int64> amounts;
                    for (std::pair<int64, bool> const& tick : ticks)
                    {
                        if (std::find(amounts.begin(), amounts.end(), tick.first) == amounts.end())
                        {
                            amounts.push_back(tick.first);
                        }
                    }
                    m_ticks = std::to_string(ticks.size()) + ":" + Slashed(amounts);
                    m_from = m_rec.Packets().size();
                    Shot(*p, *camel, kSerpentSting);
                }
                else if (k == 5)
                {
                    std::vector<std::pair<int64, bool> > const ticks = StingTicks(m_from, *p);
                    m_recast = ticks.empty() ? -1 : ticks.front().first;
                    m_rec.Note(Value());
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_armed || m_power != kPower || !m_stung)
                {
                    return "INVALID(the second hunter, his bow, the attack power or a sting did not hold)";
                }
                bool const ok = Value() == "added=3000/6000,other=0,over18=no,ticks=7:1260,recast=2060";
                return Value() + (ok ? "(OK: " : "(BUG: ") + "each Cobra Shot gives his own sting 6 more seconds, up "
                       "to 15 s and the rest of the running tick, at the amount it was put on with)";
            }

        private:
            static constexpr uint32 kBows = 264;
            static constexpr int32 kWholeMs = 15000;
            static constexpr uint32 kPeriodMs = 3000;       ///< the sting's tick period
            static constexpr uint32 kCobraCastMs = 1500;    ///< inside Cobra Shot's cast of 2000 ms, triggered too
            static constexpr uint32 kLandMs = 1400;         ///< from there to a read after the shot has landed
            static constexpr uint32 kSecondMs = 4500;       ///< a new sting's age at the second Cobra Shot
            static constexpr uint32 kRunOutMs = 18000;      ///< the lengthened sting has run out
            static constexpr uint32 kRecastMs = 5000;
            static constexpr uint32 kRecastReadMs = 4500;   ///< past the recast sting's first tick
            static constexpr size_t kSteps = 6;

            ObjectGuid m_mateGuid;
            bool m_armed = false;
            bool m_stung = true;
            bool m_over18 = false;
            int32 m_power = 0;
            int32 m_before = 0;
            size_t m_from = 0;
            int64 m_added[2] = { -1, -1 };
            int64 m_other = 0;
            int64 m_recast = -1;
            std::string m_ticks = "-";

            std::string Value() const
            {
                return "added=" + Slashed({ m_added[0], m_added[1] }) + ",other=" + std::to_string(m_other) +
                       ",over18=" + Word(m_over18) + ",ticks=" + m_ticks + ",recast=" + std::to_string(m_recast);
            }

            /// The time left of the sting of `caster` on `camel` in ms; 0 when there is none.
            static int32 Left(Unit const& camel, Player const& caster)
            {
                SpellAuraHolder const* holder =
                    camel.Auras().GetSpellAuraHolder(kSerpentSting, caster.GetObjectGuid());
                return holder ? holder->GetAuraDuration() : 0;
            }

            /// Cobra Shot begun: its forced hit stays armed until the read.
            static void BeginCobraShot(Player& p, Creature& camel)
            {
                ReadyCast(p, kCobraShot);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kCobraShot, true);
            }

            static void Stings(Player& p, Player& mate, Creature& camel)
            {
                Shot(p, camel, kSerpentSting);
                Shot(mate, camel, kSerpentSting);
            }

            /// What Cobra Shot `shot` did, read at its landing.
            void Measure(Player const& p, Player const& mate, Creature const& camel, uint32 shot)
            {
                SpellAuraHolder const* mine = camel.Auras().GetSpellAuraHolder(kSerpentSting, p.GetObjectGuid());
                SpellAuraHolder const* his = camel.Auras().GetSpellAuraHolder(kSerpentSting, mate.GetObjectGuid());
                if (!mine || !his)
                {
                    m_stung = false;
                    return;
                }
                int32 const change = mine->GetAuraDuration() - his->GetAuraDuration() - m_before;
                m_added[shot] = int64(std::llround(change / 100.0)) * 100;
                m_other = std::max(m_other, int64(his->GetAuraMaxDuration() - kWholeMs));
                m_over18 = m_over18 || mine->GetAuraDuration() > kWholeMs + int32(kPeriodMs);
                m_rec.Note("Cobra Shot " + U(shot + 1) + ": his sting " + std::to_string(mine->GetAuraDuration()) +
                           " of " + std::to_string(mine->GetAuraMaxDuration()) + " ms, the other " +
                           std::to_string(his->GetAuraDuration()) + " ms");
            }
        };

        /**
         * S2613 `hunter-sting-crit`: Serpent Sting on the Camel with his ranged critical strike chance at 150 and his
         * melee one at 0, its ticks read; then another sting with the two the other way round.
         *
         * `ranged=<crits>/<ticks>,melee=<crits>/<ticks>`: OK at `ranged=5/5,melee=0/5`, a tick of a ranged spell
         * crits with the ranged chance.
         */
        class HunterStingCrit : public HunterStingScenario
        {
        public:
            HunterStingCrit() : HunterStingScenario("hunter-sting-crit", 2613, "hunterStingCrit") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kStingMs), WaitRead(kStingMs, kReadMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    HoldRangedPower(*p, kPower);
                    Sting(*p, *camel, kCrit, 0.0f);
                }
                else if (k == 1 && !atRead)
                {
                    m_ranged = Count(*p);
                    Sting(*p, *camel, 0.0f, kCrit);
                }
                else if (k == 1)
                {
                    m_melee = Count(*p);
                    m_rec.Note("ranged=" + m_ranged + ",melee=" + m_melee);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                std::string const value = "ranged=" + m_ranged + ",melee=" + m_melee;
                bool const ok = value == "ranged=5/5,melee=0/5";
                return value + (ok ? "(OK: " : "(BUG: ") + "a tick of his ranged sting crits with his ranged chance)";
            }

        private:
            static constexpr float kCrit = 150.0f;
            static constexpr uint32 kStingMs = 17000;       ///< past a sting's 15 s and its flight
            static constexpr uint32 kReadMs = 16500;
            static constexpr size_t kSteps = 2;

            size_t m_from = 0;
            std::string m_ranged = "-";
            std::string m_melee = "-";

            /// The sting cast at the Camel with the two chances written for its ticks.
            void Sting(Player& p, Creature& camel, float ranged, float melee)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                m_from = m_rec.Packets().size();
                Shot(p, camel, kSerpentSting);
                WriteCrit(p, ranged, melee);
            }

            /// `crits/ticks` of the sting last cast.
            std::string Count(Player const& p) const
            {
                std::vector<std::pair<int64, bool> > const ticks = StingTicks(m_from, p);
                size_t crits = 0;
                for (std::pair<int64, bool> const& tick : ticks)
                {
                    crits += tick.second ? 1u : 0u;
                }
                return std::to_string(crits) + "/" + std::to_string(ticks.size());
            }
        };
    }

    void RegisterHunterSerpentStingScenarios(Runner& r)
    {
        r.Register(new HunterCobraRenewsSerpentSting());
        r.Register(new HunterStingCrit());
    }
}
