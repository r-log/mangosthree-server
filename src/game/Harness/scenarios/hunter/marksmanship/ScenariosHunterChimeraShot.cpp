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

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterChimeraShot.cpp
 * @brief The scenarios of Chimera Shot: its heal (2710) and its renewal of Serpent Sting (2711).
 */

namespace Harness
{
    namespace
    {
        /// What both scenarios share: a Marksman with Chimera Shot and Serpent Sting, Wild Quiver kept quiet.
        class HunterChimeraScenario : public HunterProofScenario
        {
        public:
            HunterChimeraScenario(char const* name, int order, char const* ownCategory)
                : HunterProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kChimeraShot = 53209;
            static constexpr uint32 kSerpentSting = 1978;
            static constexpr uint32 kWildQuiver = 76659;
            static constexpr uint32 kCamelHealth = 10000000;

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kMarksmanship); }
            std::vector<uint32> KitSpells() const override { return { kChimeraShot, kSerpentSting }; }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 53209: 49 fields, fnv 318fb421
{ 53209, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53353: 26 fields, fnv acb9e264
{ 53353, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1978: 49 fields, fnv 44fb29fb
{ 1978, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 271 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.EffectSpellClassMask.Flags", -8610318433772209657 }, { "eff1.EffectSpellClassMask.Flags2", 4440577 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34948: 26 fields, fnv 34fadcc8
{ 34948, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.EffectTriggerSpell", 35098 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35098: 26 fields, fnv 1c0e8ee6
{ 35098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4295098368 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87326: 26 fields, fnv dd16271c
{ 87326, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.EffectSpellClassMask.Flags2", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76659: 49 fields, fnv 571b9cb8
{ 76659, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 76663: 72 fields, fnv e0230b8a
{ 76663, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 19506: 49 fields, fnv e160f255
{ 19506, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 167 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 166 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.EffectRadiusIndex_1", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            /// The Camel without armor at full health and no extra arrow from Wild Quiver.
            static void Hold(Player& p, Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
                if (SpellAuraHolder* quiver = p.Auras().GetSpellAuraHolder(kWildQuiver))
                {
                    if (Aura* aura = quiver->GetAuraByEffectIndex(EFFECT_INDEX_0))
                    {
                        aura->GetModifier()->m_amount = 0;
                    }
                }
                HoldInCombat(p, camel);
            }

            /// Serpent Sting of `p` on the Camel, cast triggered as a shot that hits.
            static void Sting(Player& p, Creature& camel)
            {
                ReadyCast(p, kSerpentSting);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kSerpentSting, true);
                DropForced();
            }
        };

        /**
         * S2710 `hunter-chimera-heal`: maximum health 100000 and health 1000 before each Chimera Shot. Without a sting,
         * then a critical without one (ranged critical strike 100), then with his Serpent Sting on the Camel, then a
         * forced miss with the sting still on. The health gained is read.
         *
         * OK at `bare=5000,sting=5000,crit=10000,miss=0`: every hit heals 5% of his maximum health, twice that on a
         * critical, and a miss nothing.
         */
        class HunterChimeraHeal : public HunterChimeraScenario
        {
        public:
            HunterChimeraHeal() : HunterChimeraScenario("hunter-chimera-heal", 2710, "hunterChimeraHeal") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kShotMs, kReadMs), WaitRead(kShotMs, kReadMs), WaitRead(kShotMs, kReadMs),
                         WaitRead(kShotMs, kReadMs), WaitRead(kShotMs, kReadMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (k == kStingStep)
                {
                    if (!atRead)
                    {
                        Hold(*p, *camel);
                        Sting(*p, *camel);
                    }
                    else
                    {
                        m_stung = camel->Auras().GetSpellAuraHolder(kSerpentSting, p->GetObjectGuid()) != NULL;
                    }
                    return;
                }
                if (!atRead)
                {
                    Hold(*p, *camel);
                    m_maxHeld = m_maxHeld && StageMaxHealth(*p, kMaxHealth) == kMaxHealth;
                    p->SetHealth(kLowHealth);
                    p->SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, k == kCritStep ? 100.0f : 0.0f);
                    ReadyCast(*p, kChimeraShot);
                    if (k == kCritStep)
                    {
                        // no crit roll is armed: the heal and the hit both crit by the sheet's 100%
                        DropForced();
                        Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                        Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    }
                    else
                    {
                        // the failing crit armed with the shot answers the heal's roll
                        ArmShot(*p, k == kMissStep ? Combat::ForcedOutcome::Miss : Combat::ForcedOutcome::Hit);
                    }
                    m_from = m_rec.Packets().size();
                    p->CastSpell(camel, kChimeraShot, false);
                    StopAutoShot(*p);
                }
                else
                {
                    m_gain[k] = int64(p->GetHealth()) - int64(kLowHealth);
                    m_shots = m_shots && CastsSince(m_rec, m_from, *p, kChimeraShot) == 1 &&
                              HitsSince(m_rec, m_from, kChimeraShot) == (k == kMissStep ? 0u : 1u);
                    m_maxHeld = m_maxHeld && p->GetMaxHealth() == kMaxHealth;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_stung || !m_maxHeld || !m_shots)
                {
                    return "INVALID(the sting, his maximum health or a shot did not hold)";
                }
                std::string const value = "bare=" + std::to_string(m_gain[0]) + ",sting=" + std::to_string(m_gain[3]) +
                                          ",crit=" + std::to_string(m_gain[kCritStep]) +
                                          ",miss=" + std::to_string(m_gain[kMissStep]);
                bool const ok = value == "bare=5000,sting=5000,crit=10000,miss=0";
                return value + (ok ? "(OK: " : "(BUG: ") + "every Chimera Shot that hits heals him for 5% of his "
                       "maximum health, twice that on a critical)";
            }

        private:
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kLowHealth = 1000;
            static constexpr uint32 kShotMs = 3000;
            static constexpr uint32 kReadMs = 1500;         ///< a shot has landed this long after its cast
            static constexpr uint32 kCritStep = 1;
            static constexpr uint32 kStingStep = 2;
            static constexpr uint32 kMissStep = 4;
            static constexpr size_t kSteps = 5;

            bool m_stung = false;
            bool m_maxHeld = true;
            bool m_shots = true;
            size_t m_from = 0;
            int64 m_gain[kSteps] = { -1, -1, -1, -1, -1 };
        };

        /**
         * S2711 `hunter-chimera-renews`: his Serpent Sting and another hunter's go on the Camel; about 7 s later, two
         * ticks dealt, his Chimera Shot hits; then he shoots no more.
         *
         * `carry=<yes|no>,ticks=<n>,other=<kept|renewed>`: whether the sting's time left just after the hit is 15000 ms
         * and the time to its next tick (100 ms allowed), the ticks it deals after the hit, and whether the other
         * hunter's sting was left alone. OK at `carry=yes,ticks=6,other=kept`.
         */
        class HunterChimeraRenews : public HunterChimeraScenario
        {
        public:
            HunterChimeraRenews() : HunterChimeraScenario("hunter-chimera-renews", 2711, "hunterChimeraRenews") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kShotAtMs, kReadMs), WaitRead(kRunOutMs, kReadMs), Wait(kEndMs) };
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
                    Hold(*p, *camel);
                    Sting(*p, *camel);
                    Sting(*friendly, *camel);
                    return;
                }
                Player* const mate = sPlayerRegistry.Find(m_mateGuid);
                if (!mate)
                {
                    return;
                }
                if (k == 1 && !atRead)
                {
                    Hold(*p, *camel);
                    m_stung = Stung(*camel, *p) && Stung(*camel, *mate);
                    m_otherBefore = Left(*camel, *mate);
                    p->SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 0.0f);
                    ReadyCast(*p, kChimeraShot);
                    ArmShot(*p, Combat::ForcedOutcome::Hit);
                    m_from = m_rec.Packets().size();
                    p->CastSpell(camel, kChimeraShot, false);
                    StopAutoShot(*p);
                }
                else if (k == 1)
                {
                    SpellAuraHolder* const holder = camel->Auras().GetSpellAuraHolder(kSerpentSting, p->GetObjectGuid());
                    Aura const* const aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                    int32 const left = holder ? holder->GetAuraDuration() : -1;
                    int32 const timer = aura ? aura->GetPeriodicTimer() : -1;
                    int32 const otherAfter = Left(*camel, *mate);
                    m_carry = aura && std::abs(left - timer - kWholeMs) <= 100;
                    m_kept = otherAfter > 0 && otherAfter <= m_otherBefore;
                    m_shot = HitsSince(m_rec, m_from, kChimeraShot) == 1;
                    m_rec.Note("sting left " + std::to_string(left) + " ms, next tick in " + std::to_string(timer) +
                               " ms; the other " + std::to_string(m_otherBefore) + " then " +
                               std::to_string(otherAfter) + " ms");
                }
                else if (k == 2 && !atRead)
                {
                    m_ticks = TicksSince(m_rec, m_from, *p, kSerpentSting).size();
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
                if (!m_armed || !m_stung || !m_shot)
                {
                    return "INVALID(the second hunter, his bow, a sting or the shot did not hold)";
                }
                std::string const value = std::string("carry=") + Word(m_carry) + ",ticks=" + std::to_string(m_ticks) +
                                          ",other=" + (m_kept ? "kept" : "renewed");
                bool const ok = value == "carry=yes,ticks=6,other=kept";
                return value + (ok ? "(OK: " : "(BUG: ") + "Chimera Shot renews his own sting to 15 s and the rest "
                       "of the running tick)";
            }

        private:
            static constexpr uint32 kBows = 264;
            static constexpr int32 kWholeMs = 15000;
            static constexpr uint32 kShotAtMs = 7600;       ///< past the sting's second tick
            static constexpr uint32 kReadMs = 1000;         ///< the shot has landed; the next tick is not yet due
            static constexpr uint32 kRunOutMs = 20000;      ///< the renewed sting has run out
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 3;

            /// Whether `hunter`'s sting is on the Camel.
            static bool Stung(Creature const& camel, Player const& hunter)
            {
                return camel.Auras().GetSpellAuraHolder(kSerpentSting, hunter.GetObjectGuid()) != NULL;
            }

            /// The time left of `hunter`'s sting; -1 when there is none.
            static int32 Left(Creature const& camel, Player const& hunter)
            {
                SpellAuraHolder const* holder =
                    camel.Auras().GetSpellAuraHolder(kSerpentSting, hunter.GetObjectGuid());
                return holder ? holder->GetAuraDuration() : -1;
            }

            ObjectGuid m_mateGuid;
            bool m_armed = false;
            bool m_stung = false;
            bool m_carry = false;
            bool m_kept = false;
            bool m_shot = false;
            int32 m_otherBefore = 0;
            size_t m_from = 0;
            size_t m_ticks = 0;
        };
    }

    void RegisterHunterChimeraShotScenarios(Runner& r)
    {
        r.Register(new HunterChimeraHeal());
        r.Register(new HunterChimeraRenews());
    }
}
