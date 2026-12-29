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
#include "combat/ThreatManager.h"
#include "entities/creature/Pet.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterMisdirection.cpp
 * @brief Misdirection (34477): when the redirect starts, how long the moved threat stays, and its glyph.
 *
 * A level 85 orc hunter with a bow, a Camel 25 yards ahead and a warrior of his group (B). The Camel's threat list is
 * what is read: the threat it holds for the hunter, for B and for his pet. Shares are in percent.
 */

namespace Harness
{
    namespace
    {
        /// What the three scenarios share: the spells, the friend, the shots and the threat reads.
        class HunterMisdirection : public HunterProofScenario
        {
        public:
            HunterMisdirection(char const* name, int order, char const* ownCategory)
                : HunterProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kMisdirection = 34477;
            static constexpr uint32 kMisdirectionBuff = 35079;
            static constexpr uint32 kGlyph = 56829;
            static constexpr uint32 kDistractingShot = 20736;
            static constexpr uint32 kArcaneShot = 3044;
            static constexpr uint32 kSerpentSting = 1978;
            static constexpr uint32 kCamelHealth = 50000000;

            std::vector<uint32> KitSpells() const override
            {
                return { kMisdirection, kDistractingShot, kArcaneShot, kSerpentSting };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 34477: 49 fields, fnv 9abb0dcc
{ 34477, { { "eff0.present", 1 }, { "eff0.Effect", 130 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30000 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 35079: 26 fields, fnv 59adec46
{ 35079, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56829: 26 fields, fnv d01102d0
{ 56829, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20736: 49 fields, fnv d58ed6ef
{ 20736, { { "eff0.present", 1 }, { "eff0.Effect", 63 }, { "eff0.EffectBasePoints", 110 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1069547520 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1978: 49 fields, fnv 44fb29fb
{ 1978, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 271 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.EffectSpellClassMask.Flags", -8610318433772209657 }, { "eff1.EffectSpellClassMask.Flags2", 4440577 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            /// The Camel given health to last, and B joined to him.
            void Setup(Player& p, Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                m_friend = FriendCaster(CLASS_WARRIOR);
                p.Combat().setAttackTimer(RANGED_ATTACK, 0);
            }

            static float Threat(Creature& camel, Unit& unit)
            {
                return camel.Combat().GetThreatManager().getThreat(&unit);
            }

            static void Misdirect(Player& p, Unit& to)
            {
                ReadyCast(p, kMisdirection);
                p.CastSpell(&to, kMisdirection, true);
            }

            /// An untriggered shot, so that it starts procs as his client's cast does, with a forced hit.
            static void Shoot(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, false);
            }

            /// `part` in percent of `whole`, rounded.
            static int64 Percent(float part, float whole)
            {
                return int64(std::floor(part * 100.0f / whole + 0.5f));
            }

            Player* m_friend = NULL;
        };

        /**
         * S2614 `hunter-misdirection-start`: a sting runs on the Camel; Misdirection on B; then, each in its own step,
         * a tick of the sting, Distracting Shot, Arcane Shot, a tick while the 4 s buff runs, and Arcane Shot after it
         * has ended. Each share is B's part of the threat the step added.
         *
         * OK `tick=0,taunt=0,shot=100,during=100,after=0`: nothing is moved before the first damaging attack. On the
         * old code everything from the cast on is moved: `tick=100,taunt=100,shot=100,during=100,after=0`.
         */
        class HunterMisdirectionStart : public HunterMisdirection
        {
        public:
            HunterMisdirectionStart()
                : HunterMisdirection("hunter-misdirection-start", 2614, "hunterMisdirectionStart") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(1500, 1200), WaitRead(500, 300), WaitRead(2000, 1900), WaitRead(2800, 1500),
                         WaitRead(1800, 1500), WaitRead(4200, 1300), WaitRead(1800, 1500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    Act(k, *p, *camel);
                    return;
                }
                if (m_friend && k >= kFirstRead)
                {
                    float const own = Threat(*camel, *p) - m_own;
                    float const moved = Threat(*camel, *m_friend) - m_moved;
                    float const added = own + moved;
                    m_share[k - kFirstRead] = added > 0.0f ? Percent(moved, added) : -1;
                    m_rec.Note("threat added: his " + std::to_string(int64(own)) + ", B's " +
                               std::to_string(int64(moved)));
                }
                if (k + 1 == kSteps)
                {
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                for (int64 share : m_share)
                {
                    if (share < 0)
                    {
                        return "INVALID(a step added no threat)";
                    }
                }
                std::string const value = "tick=" + std::to_string(m_share[0]) + ",taunt=" +
                                          std::to_string(m_share[1]) + ",shot=" + std::to_string(m_share[2]) +
                                          ",during=" + std::to_string(m_share[3]) + ",after=" +
                                          std::to_string(m_share[4]);
                bool const ok = value == "tick=0,taunt=0,shot=100,during=100,after=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Misdirection starts with the next damaging attack and lasts 4 s from it)";
            }

        private:
            static constexpr uint32 kFirstRead = 2;         ///< the sting and the cast come first
            static constexpr uint32 kSteps = 7;

            void Act(uint32 k, Player& p, Creature& camel)
            {
                if (k == 0)
                {
                    Setup(p, camel);
                    Shoot(p, camel, kSerpentSting);
                    return;
                }
                if (!m_friend)
                {
                    return;
                }
                if (k == 1)
                {
                    Misdirect(p, *m_friend);
                    return;
                }
                m_own = Threat(camel, p);
                m_moved = Threat(camel, *m_friend);
                if (k == 3)
                {
                    Shoot(p, camel, kDistractingShot);
                }
                else if (k == 4 || k == 6)
                {
                    Shoot(p, camel, kArcaneShot);
                }
            }

            float m_own = 0.0f;
            float m_moved = 0.0f;
            int64 m_share[5] = { -1, -1, -1, -1, -1 };
        };

        /**
         * S2615 `hunter-misdirected-threat-fades`: B holds 1000 threat of his own and one Arcane Shot is moved to him.
         * The moved part still on B 29 s and 31 s after the shot, what the hunter gets back, and whether B kept his
         * own. Then a second shot is moved, B's threat is wiped 10 s later and he earns 100 anew: whether the old part
         * is taken from the new threat.
         *
         * OK `at29=100,at31=0,back=0,own=kept,wiped=kept`. On the old code the moved threat stays:
         * `at29=100,at31=100,back=0,own=kept,wiped=kept`.
         */
        class HunterMisdirectedThreatFades : public HunterMisdirection
        {
        public:
            HunterMisdirectedThreatFades()
                : HunterMisdirection("hunter-misdirected-threat-fades", 2615, "hunterMisdirectedThreatFades") {}

        protected:
            std::vector<Step> Steps() const override
            {
                // step 1's shot lands at once: steps 2 and 3 read 29 s and 31 s after it, and
                // step 6 wipes 10 s after step 4's shot and reads 31 s after it
                return { WaitRead(1500, 1200), WaitRead(2000, 1500), WaitRead(28000, 27600), WaitRead(3000, 1600),
                         WaitRead(2000, 1500), WaitRead(8600, 8000), WaitRead(22000, 21000) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    Setup(*p, *camel);
                    if (m_friend)
                    {
                        camel->Combat().GetThreatManager().addThreatDirectly(m_friend, kOwnThreat);
                    }
                }
                if (!m_friend)
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 1 || k == 4)
                    {
                        Misdirect(*p, *m_friend);
                        m_before = Threat(*camel, *m_friend);
                        Shoot(*p, *camel, kArcaneShot);
                    }
                    else if (k == 6)
                    {
                        camel->Combat().GetThreatManager().modifyThreatPercent(m_friend, -100);
                        camel->Combat().GetThreatManager().addThreatDirectly(m_friend, kNewThreat);
                    }
                    return;
                }
                float const his = Threat(*camel, *p);
                float const friends = Threat(*camel, *m_friend);
                m_rec.Note("threat on the Camel: his " + std::to_string(int64(his)) + ", B's " +
                           std::to_string(int64(friends)));
                if (k == 1)
                {
                    m_own = m_before;
                    m_part = friends - m_before;
                    m_hisAfterShot = his;
                }
                else if (k == 2 && m_part > 0.0f)
                {
                    m_at29 = Percent(friends - m_own, m_part);
                    m_hisBeforeFade = his;
                }
                else if (k == 3 && m_part > 0.0f)
                {
                    m_at31 = Percent(friends - m_own, m_part);
                    m_back = Percent(his - m_hisBeforeFade, m_part);
                    m_kept = friends > m_own - 1.0f;
                }
                else if (k == 4)
                {
                    m_second = friends - m_before;
                }
                else if (k == 6)
                {
                    m_wipedKept = std::fabs(friends - kNewThreat) < 1.0f;
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (m_part <= 0.0f || m_second <= kNewThreat || m_hisAfterShot < 0.0f)
                {
                    return "INVALID(a shot moved no threat, or less than B earns anew)";
                }
                std::string const value = "at29=" + std::to_string(m_at29) + ",at31=" + std::to_string(m_at31) +
                                          ",back=" + std::to_string(m_back) + ",own=" + (m_kept ? "kept" : "lost") +
                                          ",wiped=" + (m_wipedKept ? "kept" : "paid");
                bool const ok = value == "at29=100,at31=0,back=0,own=kept,wiped=kept";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the moved threat leaves B after 30 s and does not come back)";
            }

        private:
            static constexpr uint32 kSteps = 7;
            static constexpr float kOwnThreat = 1000.0f;
            static constexpr float kNewThreat = 100.0f;

            float m_before = 0.0f;
            float m_own = 0.0f;
            float m_part = 0.0f;
            float m_second = 0.0f;
            float m_hisAfterShot = -1.0f;
            float m_hisBeforeFade = 0.0f;
            int64 m_at29 = -1;
            int64 m_at31 = -1;
            int64 m_back = -1;
            bool m_kept = false;
            bool m_wipedKept = false;
        };

        /**
         * S2616 `hunter-glyph-of-misdirection`: with the glyph, Misdirection on his pet and an Arcane Shot; the same on
         * B; without the glyph, on the pet. Each time: is Misdirection ready after the attack?
         *
         * OK `pet=yes,friend=no,bare=no`. On the old code the glyph does nothing: `pet=no,friend=no,bare=no`.
         */
        class HunterGlyphOfMisdirection : public HunterMisdirection
        {
        public:
            HunterGlyphOfMisdirection()
                : HunterMisdirection("hunter-glyph-of-misdirection", 2616, "hunterGlyphOfMisdirection") {}

        protected:
            uint32 PetEntry() const override { return kImp; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(1000, 500), WaitRead(6000, 1500), WaitRead(6000, 1500), WaitRead(6000, 1500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    Act(k, *p, *camel);
                    return;
                }
                if (k > 0)
                {
                    m_landed[k - 1] = p->Auras().HasAura(kMisdirectionBuff);
                    m_ready[k - 1] =
                        !p->Casting().GetSpellCooldownMgr().HasSpellCooldown(kMisdirection, WorldClock::NowUnixMs()) &&
                        !p->Auras().HasAura(kMisdirection);
                }
                if (k + 1 == kSteps)
                {
                    EndPet(*p);
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_landed[0] || !m_landed[1] || !m_landed[2])
                {
                    return "INVALID(an attack did not use a Misdirection)";
                }
                std::string const value = std::string("pet=") + Word(m_ready[0]) + ",friend=" + Word(m_ready[1]) +
                                          ",bare=" + Word(m_ready[2]);
                bool const ok = value == "pet=yes,friend=no,bare=no";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "with the glyph, Misdirection on his pet is ready again when the attack has landed)";
            }

        private:
            static constexpr uint32 kImp = 416;             ///< any creature of his serves as the pet
            static constexpr uint32 kSteps = 4;

            void Act(uint32 k, Player& p, Creature& camel)
            {
                if (k == 0)
                {
                    Setup(p, camel);
                    p.CastSpell(&p, kGlyph, true);
                    return;
                }
                Unit* to = k == 2 ? static_cast<Unit*>(m_friend) : static_cast<Unit*>(p.GetPet());
                if (!to)
                {
                    return;
                }
                if (k == 3)
                {
                    p.Auras().RemoveAurasDueToSpell(kGlyph);
                }
                Misdirect(p, *to);
                Shoot(p, camel, kArcaneShot);
            }

            /// The owner guid cleared first, then the pet guid, the removal: the pet is never saved.
            void EndPet(Player& p)
            {
                if (Pet* pet = p.GetPet())
                {
                    pet->SetOwnerGuid(ObjectGuid());
                    p.SetPet(NULL);
                    pet->Unsummon(PET_SAVE_NOT_IN_SLOT);
                    m_rec.Note("his pet ended");
                }
            }

            bool m_landed[3] = { false, false, false };
            bool m_ready[3] = { false, false, false };
        };
    }

    void RegisterHunterMisdirectionScenarios(Runner& r)
    {
        r.Register(new HunterMisdirectionStart());
        r.Register(new HunterMisdirectedThreatFades());
        r.Register(new HunterGlyphOfMisdirection());
    }
}
