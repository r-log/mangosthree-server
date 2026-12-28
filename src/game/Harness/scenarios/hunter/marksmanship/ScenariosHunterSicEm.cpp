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


#include "Harness/StagedHunterPet.h"
#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterSicEm.cpp
 * @brief Sic 'Em! (2750): the critical Arcane Shot that gives it and the Basic Attack that uses it, with and without
 * Wild Hunt.
 */

namespace Harness
{
    namespace
    {
        /// The hunter proof scenarios' arming of a shot, for a scenario with a pet.
        struct SicEmShots : HunterProofScenario
        {
            using HunterProofScenario::ArmShot;
            using HunterProofScenario::ArmShotCrit;
        };

        /**
         * S2750 `hunter-sic-em`: a Marksmanship hunter with the second rank of Sic 'Em! (83356), a cat 22 yards ahead
         * with its AI released, and a Camel 25 yards ahead. `arcane`, `steady` and `normal` are whether he holds 89388
         * after a critical Arcane Shot, a critical Steady Shot and a plain Arcane Shot. `cost` is what a Claw takes
         * from 100 focus after another critical Arcane Shot, `used` whether that Claw took the buff, `next` what the
         * next Claw takes. Then the cat learns Wild Hunt (62762): `wild` is a Claw with the buff, `wildPlain` the next.
         *
         * OK at `arcane=1,steady=0,normal=0,cost=0,used=1,next=25,wild=0,wildPlain=50` (Wild
         * Hunt adds no focus to an attack that costs none); BUG without the talent's
         * reader: `arcane=0,steady=0,normal=0,cost=25,used=0,next=25,wild=50,wildPlain=50`.
         */
        class HunterSicEm : public StagedHunterPetScenario
        {
        public:
            HunterSicEm() : StagedHunterPetScenario("hunter-sic-em", 2750, "hunterSicEm") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kMarksmanship, { kSicEm });
            }

            std::vector<uint32> KitSpells() const override { return { kArcaneShot, kSteadyShot }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints({
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 83356: 26 fields, fnv a5af238d
{ 83356, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89388: 26 fields, fnv cc34783a
{ 89388, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 62762: 49 fields, fnv d590f656
{ 62762, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k < 3)
                    {
                        m_reads[k] = Buffed(*p);
                    }
                    ++m_done;
                    if (k + 1 == kSteps)
                    {
                        EndPet(*p);
                    }
                    return;
                }
                if (k == 0)
                {
                    PetPlan plan;
                    plan.x = 22.0f;
                    if (!BuildHunterPet(*p, plan))
                    {
                        return;
                    }
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                    NoArmor(*camel);
                    QuietWildQuiver(*p);
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                switch (k)
                {
                    case 0: Shoot(*p, *camel, kArcaneShot, true); break;
                    case 1:
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                        Shoot(*p, *camel, kSteadyShot, true);
                        break;
                    case 2:
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                        Shoot(*p, *camel, kArcaneShot, false);
                        break;
                    case 3: Shoot(*p, *camel, kArcaneShot, true); break;
                    case 4:
                    {
                        bool const had = Buffed(*p) == 1;
                        m_reads[3] = Claw(*p, *pet, *camel);
                        m_reads[4] = had && !Buffed(*p) ? 1 : 0;
                        m_reads[5] = Claw(*p, *pet, *camel);
                        break;
                    }
                    case 5:
                        pet->learnSpell(kWildHunt);
                        Shoot(*p, *camel, kArcaneShot, true);
                        break;
                    default:
                        m_reads[6] = Claw(*p, *pet, *camel);
                        m_reads[7] = Claw(*p, *pet, *camel);
                        break;
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_done != kSteps)
                {
                    return "BUG(a step did not run)";
                }
                static char const* const names[kReadCount] =
                    { "arcane", "steady", "normal", "cost", "used", "next", "wild", "wildPlain" };
                std::string value;
                for (uint32 n = 0; n < kReadCount; ++n)
                {
                    value += (n ? "," : "") + std::string(names[n]) + "=" + std::to_string(m_reads[n]);
                }
                bool const ok = value == "arcane=1,steady=0,normal=0,cost=0,used=1,next=25,wild=0,wildPlain=50";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a critical Arcane Shot makes the next Basic Attack free, Wild Hunt's part apart)";
            }

        private:
            static constexpr uint32 kSicEm = 83356;
            static constexpr uint32 kBuff = 89388;
            static constexpr uint32 kArcaneShot = 3044;
            static constexpr uint32 kSteadyShot = 56641;
            static constexpr uint32 kClaw = 16827;
            static constexpr uint32 kWildHunt = 62762;
            static constexpr uint32 kWildQuiver = 76659;        ///< its amount held at 0, so that no extra arrow flies
            static constexpr uint32 kCamelHealth = 10000000;
            static constexpr uint32 kSteps = 7;
            static constexpr uint32 kReadCount = 8;
            static constexpr uint32 kStepMs = 4000;             ///< a Steady Shot, at most 2.5 s, and the flight
            static constexpr uint32 kReadMs = 3500;

            static int64 Buffed(Player const& p) { return p.Auras().HasAura(kBuff) ? 1 : 0; }

            static void QuietWildQuiver(Player& p)
            {
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kWildQuiver);
                if (Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL)
                {
                    aura->GetModifier()->m_amount = 0;
                }
            }

            /// The cast of `spell` at the Camel from 100 focus, a hit armed, a critical one when `crit`.
            void Shoot(Player& p, Creature& camel, uint32 spell, bool crit)
            {
                StopAutoShot(p);
                HoldInCombat(p, camel);
                crit ? SicEmShots::ArmShotCrit(p, Combat::ForcedOutcome::Hit)
                     : SicEmShots::ArmShot(p, Combat::ForcedOutcome::Hit);
                ReadyAgain(p, spell);
                SetFocus(p, 100);
                p.CastSpell(&camel, spell, false);
            }

            /// The focus a Claw of the pet takes from 100, cast as the client's pet bar does, a plain hit forced.
            int64 Claw(Player& owner, Pet& pet, Creature& camel)
            {
                pet.m_CreatureSpellCooldowns.clear();
                pet.m_CreatureCategoryCooldowns.clear();
                if (SpellEntry const* info = sSpellStore.LookupEntry(kClaw))
                {
                    pet.GetCharmInfo()->GetGlobalCooldownMgr().CancelGlobalCooldown(info);
                }
                uint32 const held = SetPetFocus(pet, 100);
                ForceCleanHit(pet);
                int const result = PetCastAsHandler(&owner, &pet, kClaw, &camel, 1);
                m_rec.Note("Claw at " + std::to_string(held) + " focus answers " + std::to_string(result) +
                           ", focus after " + std::to_string(PetFocus(pet)));
                return int64(held) - int64(PetFocus(pet));
            }

            uint32 m_done = 0;
            int64 m_reads[kReadCount] = { -1, -1, -1, -1, -1, -1, -1, -1 };
        };
    }

    void RegisterHunterSicEmScenarios(Runner& r)
    {
        r.Register(new HunterSicEm());
    }
}
