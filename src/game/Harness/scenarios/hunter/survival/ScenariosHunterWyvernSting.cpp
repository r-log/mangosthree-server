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

#include "Harness/scenarios/hunter/marksmanship/HunterHostilePlayer.h"
#include "Harness/scenarios/hunter/survival/HunterSurvivalPrints.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterWyvernSting.cpp
 * @brief The scenario of Wyvern Sting's end and of Noxious Stings (2782).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2782 `hunter-wyvern-sting` (Noxious Stings 2/2): a hostile player, a second player of his race who cleanses
         * him, and the Camel. Wyvern Sting puts the player to sleep, then puts him to sleep again (diminishing). Three
         * times the second player takes a fresh sleep off him with Cleanse (4987) while 4000 ms are left: with Noxious
         * Stings 2/2, with rank 1 and without the talent. Then the Camel's sleep is broken by an Arcane Shot and another
         * runs out (shortened by call).
         *
         * `sleep=<ms of the first sleep>/<of the second>,dispelled=<ms the cleanser sleeps>:<dot|none>,
         * rank1=..,bare=..,damage=<dot|none>,end=<dot|none>`; `dot` when 24131 is on either player or the Camel.
         * OK `sleep=6000/3000,dispelled=2000:none,rank1=1000:none,bare=0:none,damage=dot,end=dot`.
         */
        class HunterWyvernStingScenario : public HunterHostilePlayerScenario
        {
        public:
            HunterWyvernStingScenario()
                : HunterHostilePlayerScenario("hunter-wyvern-sting", 2782, "hunterWyvernSting") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSurvival, { kNoxious2, kWyvernSting });
            }

            std::vector<SpellPrint> Prints() const override { return HunterWyvernPrints(); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, WaitRead(2000, 1800));
                for (uint32 k : { kDispel, kDispelOne, kDispelBare })
                {
                    steps[k] = WaitRead(4000, 3800);    // past the cleanser's sleep
                }
                return steps;
            }

            void AfterStage(Player& p) override
            {
                HunterHostilePlayerScenario::AfterStage(p);
                m_cleanser = ObjectGuid();
                float const x = P0.x + Ahead();
                float const y = P0.y - kAcross;
                Player* mate = SpawnPlayer(x, y, Ground(x, y, P0.z), 3.14159f);
                StagePlan plan;
                plan.level = 85;
                if (mate && StagePlayer(*mate, plan))
                {
                    m_cleanser = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("the cleanser staged: ") + Word(!m_cleanser.IsEmpty()));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Player* other = Other();
                Player* mate = sPlayerRegistry.Find(m_cleanser);
                if (k >= kSteps || !p || !camel || !other || !mate)
                {
                    return;
                }
                Mark(st, k, atRead);
                camel->SetMaxHealth(kHealth);
                camel->SetHealth(kHealth);
                other->SetHealth(other->GetMaxHealth());

                if (k == kSleep || k == kAgain)
                {
                    if (!atRead)
                    {
                        Clear(*other);
                        if (k == kSleep)
                        {
                            other->Auras().ClearDiminishings();
                        }
                        Sting(*p, *other);
                        return;
                    }
                    m_sleeps[k == kSleep ? 0 : 1] = Length(*other, *p);
                }
                else if (k == kStingTwo || k == kStingOne || k == kStingBare)
                {
                    if (!atRead)
                    {
                        Clear(*other);
                        Clear(*mate);
                        other->Auras().ClearDiminishings();
                        if (k != kStingTwo)
                        {
                            p->Auras().RemoveAurasDueToSpell(kNoxious2);
                            p->Auras().RemoveAurasDueToSpell(kNoxious1);
                        }
                        if (k == kStingOne)
                        {
                            p->CastSpell(p, kNoxious1, true);
                            m_rec.Note(std::string("rank 1 held: ") + Word(p->Auras().HasAura(kNoxious1)));
                        }
                        Sting(*p, *other);
                    }
                }
                else if (k == kDispel || k == kDispelOne || k == kDispelBare)
                {
                    uint32 const n = k == kDispel ? 0 : k == kDispelOne ? 1 : 2;
                    if (!atRead)
                    {
                        Dispel(*p, *other, *mate, n);
                        return;
                    }
                    m_dots[n] = Holds(other, kStingDamage) || Holds(mate, kStingDamage) ? "dot" : "none";
                }
                else if (k == kStingCamel || k == kStingCamelTwo)
                {
                    if (!atRead)
                    {
                        Clear(*other);
                        Clear(*mate);
                        Clear(*camel);
                        Sting(*p, *camel);
                        return;
                    }
                    m_rec.Note("the Camel's sleep: " + std::to_string(Length(*camel, *p)) + " ms");
                }
                else if (k == kDamage || k == kEnd)
                {
                    if (!atRead)
                    {
                        SpellAuraHolder* sleep = camel->Auras().GetSpellAuraHolder(kWyvernSting, p->GetObjectGuid());
                        if (!sleep)
                        {
                            return;
                        }
                        if (k == kEnd)
                        {
                            sleep->SetAuraDuration(500);
                            return;
                        }
                        ArmShot(*p, Combat::ForcedOutcome::Hit);
                        p->CastSpell(camel, kArcaneShot, true);
                        return;
                    }
                    std::string const read =
                        camel->Auras().HasAura(kWyvernSting) ? "asleep" : Holds(camel, kStingDamage) ? "dot" : "none";
                    (k == kDamage ? m_damage : m_end) = read;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_otherStaged || m_cleanser.IsEmpty())
                {
                    return "INVALID(a second player did not stage)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "sleep=" + std::to_string(m_sleeps[0]) + "/" + std::to_string(m_sleeps[1]) +
                                          ",dispelled=" + std::to_string(m_backlash[0]) + ":" + m_dots[0] +
                                          ",rank1=" + std::to_string(m_backlash[1]) + ":" + m_dots[1] +
                                          ",bare=" + std::to_string(m_backlash[2]) + ":" + m_dots[2] +
                                          ",damage=" + m_damage + ",end=" + m_end;
                bool const ok = value == "sleep=6000/3000,dispelled=2000:none,rank1=1000:none,bare=0:none,"
                                         "damage=dot,end=dot";
                std::string const detail = "a dispelled Wyvern Sting does no damage and puts its dispeller to sleep "
                                           "with Noxious Stings; woken or run out it bites";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kWyvernSting = 19386;
            static constexpr uint32 kStingDamage = 24131;
            static constexpr uint32 kNoxious1 = 53295;
            static constexpr uint32 kNoxious2 = 53296;
            static constexpr uint32 kCleanse = 4987;
            static constexpr uint32 kArcaneShot = 3044;
            static constexpr uint32 kHealth = 50000000;

            static constexpr uint32 kSleep = 0;
            static constexpr uint32 kAgain = 1;
            static constexpr uint32 kStingTwo = 2;
            static constexpr uint32 kDispel = 3;
            static constexpr uint32 kStingOne = 4;
            static constexpr uint32 kDispelOne = 5;
            static constexpr uint32 kStingBare = 6;
            static constexpr uint32 kDispelBare = 7;
            static constexpr uint32 kStingCamel = 8;
            static constexpr uint32 kDamage = 9;
            static constexpr uint32 kStingCamelTwo = 10;
            static constexpr uint32 kEnd = 11;
            static constexpr size_t kSteps = kEnd + 1;

            /// The sting and its damage off `unit` (taking the sting off may bite).
            static void Clear(Unit& unit)
            {
                unit.Auras().RemoveAurasDueToSpell(kWyvernSting);
                unit.Auras().RemoveAurasDueToSpell(kStingDamage);
            }

            static void Sting(Player& p, Unit& target)
            {
                ReadyCast(p, kWyvernSting);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&target, kWyvernSting, false);
            }

            /// The whole duration of the hunter's sleep on `unit`; 0 for none.
            static int64 Length(Unit const& unit, Player const& p)
            {
                SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(kWyvernSting, p.GetObjectGuid());
                return holder ? int64(holder->GetAuraMaxDuration()) : 0;
            }

            /// `mate` cleanses `other`, whose sleep has 4000 ms left; the sleep `mate` then holds.
            void Dispel(Player& p, Player& other, Player& mate, uint32 n)
            {
                SpellAuraHolder* sleep = other.Auras().GetSpellAuraHolder(kWyvernSting, p.GetObjectGuid());
                if (!sleep)
                {
                    m_rec.Note("no sleep to cleanse");
                    return;
                }
                sleep->SetAuraDuration(4000);
                other.SetFFAPvP(false);                 // the two are friends while he cleanses
                mate.CastSpell(&other, kCleanse, true);
                other.SetFFAPvP(true);
                m_rec.Note(std::string("after Cleanse he sleeps: ") + Word(other.Auras().HasAura(kWyvernSting)));
                m_backlash[n] = Length(mate, p);
            }

            ObjectGuid m_cleanser;
            int64 m_sleeps[2] = { -1, -1 };
            int64 m_backlash[3] = { -1, -1, -1 };
            std::string m_dots[3];
            std::string m_damage = "unread";
            std::string m_end = "unread";
        };
    }

    void RegisterHunterWyvernStingScenarios(Runner& r)
    {
        r.Register(new HunterWyvernStingScenario());
    }
}
