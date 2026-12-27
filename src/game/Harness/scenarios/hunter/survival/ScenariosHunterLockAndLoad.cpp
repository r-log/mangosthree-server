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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterLockAndLoad.cpp
 * @brief The scenarios of the free Explosive Shots: Lock and Load from a trap (2773) and T.N.T. from ticks (2774).
 */

namespace Harness
{
    namespace
    {
        /// What both scenarios share: the buff and its marker, the camel's health and the laying of a trap on it.
        class HunterLoadScenario : public HunterProofScenario
        {
        public:
            HunterLoadScenario(char const* name, int order, char const* ownCategory)
                : HunterProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kLockAndLoad = 56453;
            static constexpr uint32 kMarker = 67544;
            static constexpr uint32 kRank1 = 56342;
            static constexpr uint32 kRank2 = 56343;
            static constexpr uint32 kTnt = 56336;
            static constexpr uint32 kFreezingTrap = 1499;
            static constexpr uint32 kIceTrap = 13809;
            static constexpr uint32 kImmolationTrap = 13795;
            static constexpr uint32 kExplosiveTrap = 13813;
            static constexpr uint32 kFrozen = 3355;
            static constexpr uint32 kIceArea = 13810;
            static constexpr uint32 kImmolation = 13797;
            static constexpr uint32 kExplosion = 13812;
            static constexpr uint32 kBlackArrow = 3674;
            static constexpr uint32 kSerpentSting = 1978;
            static constexpr uint32 kExplosiveShot = 53301;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr float kTrapYards = 4.0f;
            static constexpr float kShotYards = 10.0f;

            std::vector<SpellPrint> Prints() const override { return HunterSurvivalPrints(); }

            static void Fill(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
            }

            /// The charges of the free shots he holds; 0 for none.
            static int64 Charges(Player const& p)
            {
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kLockAndLoad);
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// `trap` laid at his feet with the camel within its radius, its hit forced.
            void Lay(Player& p, Creature& camel, uint32 trap)
            {
                PlaceTarget(p, camel, kTrapYards);
                ReadyCast(p, trap);
                ArmMagicShot(p, Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                p.CastSpell(&p, trap, false);
            }

            /// `spell` shot at the camel from 10 yards as his client casts it, the hit forced.
            void Shoot(Player& p, Creature& camel, uint32 spell)
            {
                PlaceTarget(p, camel, kShotYards);
                ReadyCast(p, spell);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
            }

            size_t m_from = 0;
        };

        /**
         * S2773 `hunter-lock-and-load` (Lock and Load 2/2, T.N.T. 2/2): an Explosive Shot, then a Freezing Trap catches
         * the Camel; an Ice Trap within the 10 s; three Explosive Shots; an Ice Trap after the pause and within 22 s of
         * the first proc; a Freezing Trap on a Camel immune to frost; with rank 1 a Freezing Trap whose roll is forced
         * to fail.
         *
         * `trap=<charges>,marker=<67544 held>,left=<seconds of Explosive Shot's cooldown, 6 for a whole one>,
         * within=<whether the Ice Trap gave the buff anew>,free=<focus>:<cooldown>/<focus>:<cooldown>,
         * third=<focus>:<cooldown>,again=<charges>,immune=<charges>,fails=<charges>`; `unfired` for a trap that did not
         * go off. OK `trap=2,marker=1,left=0,within=0,free=0:0/0:0,third=50:6,again=2,immune=0,fails=0`.
         */
        class HunterLockAndLoad : public HunterLoadScenario
        {
        public:
            HunterLockAndLoad() : HunterLoadScenario("hunter-lock-and-load", 2773, "hunterLockAndLoad") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSurvival, { kRank2, kTnt });
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, WaitRead(2000, 1800));
                steps[kExpiry] = WaitRead(12000, 11800);
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                Fill(*camel);
                if (k == 0 && !atRead)
                {
                    Shoot(*p, *camel, kExplosiveShot);
                    m_rec.Note("the first Explosive Shot: " + Taken(*p));
                }
                else if (k == 1)
                {
                    if (!atRead)
                    {
                        Lay(*p, *camel, kFreezingTrap);
                        return;
                    }
                    m_trap = Gone(*p, kFrozen) ? std::to_string(Charges(*p)) : "unfired";
                    m_marker = Holds(p, kMarker);
                    m_left = Left(*p);
                }
                else if (k == 2)
                {
                    if (!atRead)
                    {
                        camel->Auras().RemoveAurasDueToSpell(kFrozen);
                        Lay(*p, *camel, kIceTrap);
                        return;
                    }
                    m_within = !Gone(*p, kIceArea) ? "unfired" : AurasSince(m_rec, m_from, kLockAndLoad) ? "1" : "0";
                }
                else if (k >= kFirstShot && k <= kThirdShot && !atRead)
                {
                    Shoot(*p, *camel, kExplosiveShot);
                    m_shots[k - kFirstShot] = Taken(*p);
                }
                else if (k == kAgain)
                {
                    if (!atRead)
                    {
                        Lay(*p, *camel, kIceTrap);
                        return;
                    }
                    m_again = Gone(*p, kIceArea) ? std::to_string(Charges(*p)) : "unfired";
                }
                else if (k == kImmune)
                {
                    if (!atRead)
                    {
                        p->Auras().RemoveAurasDueToSpell(kLockAndLoad);
                        camel->Auras().RemoveAurasDueToSpell(kFrozen);
                        camel->Auras().ApplySpellImmune(0, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_FROST, true);
                        Lay(*p, *camel, kFreezingTrap);
                        return;
                    }
                    m_immune = Gone(*p, kFrozen) ? std::to_string(Charges(*p)) : "unfired";
                    camel->Auras().ApplySpellImmune(0, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_FROST, false);
                }
                else if (k == kRankOne)
                {
                    if (!atRead)
                    {
                        p->Auras().RemoveAurasDueToSpell(kRank2);
                        p->CastSpell(p, kRank1, true);
                        m_rec.Note(std::string("rank 1 held: ") + Word(p->Auras().HasAura(kRank1)));
                        p->Auras().RemoveAurasDueToSpell(kMarker);
                        p->Auras().RemoveAurasDueToSpell(kLockAndLoad);
                        DropForcedProcs();
                        ForceProcs(*p, kRank1, false);
                        Lay(*p, *camel, kFreezingTrap);
                        return;
                    }
                    m_fails = Gone(*p, kFrozen) ? std::to_string(Charges(*p)) : "unfired";
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "trap=" + m_trap + ",marker=" + std::to_string(m_marker) +
                                          ",left=" + std::to_string(m_left) + ",within=" + m_within +
                                          ",free=" + m_shots[0] + "/" + m_shots[1] + ",third=" + m_shots[2] +
                                          ",again=" + m_again + ",immune=" + m_immune + ",fails=" + m_fails;
                bool const ok = value == "trap=2,marker=1,left=0,within=0,free=0:0/0:0,third=50:6,again=2,"
                                         "immune=0,fails=0";
                std::string const detail = "a trap that catches gives two free Explosive Shots, once in 10 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFirstShot = 3;
            static constexpr uint32 kThirdShot = 5;
            static constexpr uint32 kAgain = 7;         ///< step 6 only waits for the marker to end
            static constexpr uint32 kExpiry = 8;
            static constexpr uint32 kImmune = 9;
            static constexpr uint32 kRankOne = 10;
            static constexpr size_t kSteps = kRankOne + 1;

            /// Whether he has cast `spell` since the last trap or shot.
            bool Gone(Player const& p, uint32 spell) const { return CastsSince(m_rec, m_from, p, spell) > 0; }

            /// The seconds of Explosive Shot's cooldown left: 0 for none, 6 for a whole one (cooldowns run on the wall
            /// clock, so a second or two may have gone by).
            static int64 Left(Player& p)
            {
                if (!p.HasSpellCooldown(kExplosiveShot))
                {
                    return 0;
                }
                int64 const left = int64(p.GetSpellCooldownDelay(kExplosiveShot));
                return left >= 4 ? 6 : left;
            }

            /// `<focus the shot just cast took>:<seconds of its cooldown>`, read before any regeneration.
            static std::string Taken(Player& p)
            {
                return std::to_string(100 - int64(FocusOf(p))) + ":" + std::to_string(Left(p));
            }

            std::string m_trap = "none";
            std::string m_within = "none";
            std::string m_again = "none";
            std::string m_immune = "none";
            std::string m_fails = "none";
            std::string m_shots[3];
            int64 m_marker = -1;
            int64 m_left = -1;
        };

        /**
         * S2774 `hunter-tnt` (T.N.T. 2/2, Black Arrow): Black Arrow with its first two ticks' rolls forced to fail and
         * the third to land; an Explosive Trap under two Camels, the roll of the first tick failing and of the second
         * landing; an Immolation Trap whose first tick lands; a tick within the pause, forced to land; a Serpent Sting
         * whose tick is forced to land.
         *
         * `arrow=<ticks when the buff was first seen>,explosive=<ticks of both Camels then>,immolation=<ticks then>,
         * sting=<buff held>,paused=<buff held>`; 0 for never, `unticked` for a damage that did not tick.
         * OK `arrow=3,explosive=2,immolation=1,sting=0,paused=0`.
         */
        class HunterTnt : public HunterLoadScenario
        {
        public:
            HunterTnt() : HunterLoadScenario("hunter-tnt", 2774, "hunterTnt") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSurvival, { kRank2, kTnt, kBlackArrow });
            }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(2000, 1800)); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                Fill(*camel);
                if (Creature* second = p->GetMap()->GetCreature(m_second))
                {
                    Fill(*second);
                }

                if (!atRead)
                {
                    Act(k, *p, *camel);
                    return;
                }
                if (k < kExplosive)
                {
                    See(*p, kBlackArrow, m_arrow);
                }
                else if (k < kImmolate)
                {
                    See(*p, kExplosion, m_explosive);
                }
                else if (k < kPause)
                {
                    See(*p, kImmolation, m_immolation);
                }
                else if (k == kSting - 1)
                {
                    m_paused = Ticks(*p, kImmolation) ? std::to_string(Holds(p, kLockAndLoad)) : "unticked";
                }
                else if (k == kSteps - 1)
                {
                    m_sting = Ticks(*p, kSerpentSting) ? std::to_string(Holds(p, kLockAndLoad)) : "unticked";
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "arrow=" + m_arrow + ",explosive=" + m_explosive +
                                          ",immolation=" + m_immolation + ",sting=" + m_sting + ",paused=" + m_paused;
                bool const ok = value == "arrow=3,explosive=2,immolation=1,sting=0,paused=0";
                std::string const detail = "each tick of the three rolls on each target, one proc in 10 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kExplosive = 4;         ///< the first step of each part
            static constexpr uint32 kImmolate = 6;
            static constexpr uint32 kPause = 9;
            static constexpr uint32 kSting = 11;
            static constexpr size_t kSteps = kSting + 3;

            uint32 Ticks(Player const& p, uint32 spell) const
            {
                return uint32(TicksSince(m_rec, m_from, p, spell).size());
            }

            /// `seen` set to the ticks of `spell` so far at the first read that holds the buff; 0 while no read has,
            /// once it has ticked.
            void See(Player const& p, uint32 spell, std::string& seen) const
            {
                uint32 const ticks = Ticks(p, spell);
                if (!ticks || (seen != "unticked" && seen != "0"))
                {
                    return;
                }
                seen = Holds(&p, kLockAndLoad) ? std::to_string(ticks) : "0";
            }

            /// The buff and the pause taken off and every armed roll dropped, for the next part.
            static void Clear(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kMarker);
                p.Auras().RemoveAurasDueToSpell(kLockAndLoad);
                DropForcedProcs();
            }

            void Act(uint32 k, Player& p, Creature& camel)
            {
                if (k == 0)
                {
                    Clear(p);
                    ForceProcs(p, kTnt, false, 2);
                    ForceProcs(p, kTnt, true, 1);
                    Shoot(p, camel, kBlackArrow);
                }
                else if (k == kExplosive)
                {
                    camel.Auras().RemoveAurasDueToSpell(kBlackArrow);
                    Clear(p);
                    ForceProcs(p, kTnt, false, 1);
                    ForceProcs(p, kTnt, true, 1);
                    PlaceTarget(p, camel, kTrapYards);
                    float const x = camel.Where().X();
                    float const y = camel.Where().Y() + 3.0f;
                    Creature* const second =
                        SpawnTarget(camel.GetEntry(), 85, x, y, Ground(x, y, camel.Where().Z()), 3.14159f);
                    if (second)
                    {
                        m_second = second->GetObjectGuid();
                        Fill(*second);
                    }
                    Lay(p, camel, kExplosiveTrap);
                }
                else if (k == kImmolate)
                {
                    p.Casting().RemoveDynObject(kExplosion);
                    camel.Auras().RemoveAurasDueToSpell(kExplosion);
                    if (Creature* second = p.GetMap()->GetCreature(m_second))
                    {
                        second->Auras().RemoveAurasDueToSpell(kExplosion);
                        PlaceTarget(p, *second, 30.0f);
                    }
                    Clear(p);
                    ForceProcs(p, kTnt, true, 1);
                    Lay(p, camel, kImmolationTrap);
                }
                else if (k == kPause)
                {
                    p.Auras().RemoveAurasDueToSpell(kLockAndLoad);      // the pause's marker stays
                    DropForcedProcs();
                    ForceProcs(p, kTnt, true, 1);
                    m_from = m_rec.Packets().size();
                }
                else if (k == kSting)
                {
                    camel.Auras().RemoveAurasDueToSpell(kImmolation);
                    Clear(p);
                    ForceProcs(p, kTnt, true, 1);
                    Shoot(p, camel, kSerpentSting);
                }
            }

            ObjectGuid m_second;
            std::string m_arrow = "unticked";
            std::string m_explosive = "unticked";
            std::string m_immolation = "unticked";
            std::string m_sting = "none";
            std::string m_paused = "none";
        };
    }

    void RegisterHunterLockAndLoadScenarios(Runner& r)
    {
        r.Register(new HunterLockAndLoad());
        r.Register(new HunterTnt());
    }
}
