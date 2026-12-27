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

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterProcFilters.cpp
 * @brief Which events Bombardment (2742), Go for the Throat (2743) and the glyphs of Aimed Shot and Silencing Shot
 * (2744) answer to.
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kWildQuiverMastery = 76659;

        /// The hunter's Wild Quiver chance set to 0, so that no extra arrow hits or crits.
        void QuietWildQuiver(Player& p)
        {
            SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kWildQuiverMastery);
            if (Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL)
            {
                aura->GetModifier()->m_amount = 0;
            }
        }

        /**
         * S2742 `hunter-bombardment`: a Marksmanship hunter with the second rank of Bombardment (35110) and a Camel. He
         * casts Multi-Shot (critical), Multi-Shot again under the buff to read its cost, then, the buff taken off before
         * each, Multi-Shot (normal hit), Auto Shot (normal hit) and Arcane Shot (critical). `crit`, `normal`, `auto`
         * and `arcane` are 1 when he holds 82921 after that shot; `cost` is the second Multi-Shot's focus cost as a
         * percent of the first's.
         *
         * OK at `crit=1,normal=0,auto=0,arcane=0,cost=50`; BUG when any ranged hit gives the buff:
         * `crit=1,normal=1,auto=1,arcane=1,cost=50`.
         */
        class HunterBombardment : public HunterProofScenario
        {
        public:
            HunterBombardment() : HunterProofScenario("hunter-bombardment", 2742, "hunterBombardment") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kMarksmanship, { kBombardment });
            }

            std::vector<uint32> KitSpells() const override { return { kMultiShot, kArcaneShot }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kCastMs, kCastReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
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
// 35110: 26 fields, fnv 0a133dfa
{ 35110, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.EffectTriggerSpell", 82921 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82921: 26 fields, fnv e660ce84
{ 82921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2643: 49 fields, fnv 6962c213
{ 2643, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 85 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1059061760 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 75: 26 fields, fnv 7bac6bf5
{ 75, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                uint32 const spell = k == 3 ? kAutoShot : k == 4 ? kArcaneShot : kMultiShot;
                if (atRead)
                {
                    StopAutoShot(*p);
                    st.seen[k].reads["held"] = Holds(p, kBuff);
                    st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, spell) > 0 ? 1 : 0;
                    return;
                }
                StopAutoShot(*p);
                HoldInCombat(*p, *camel);
                QuietWildQuiver(*p);
                if (k != 1)
                {
                    p->Auras().RemoveAurasDueToSpell(kBuff);
                }
                if (k == 0 || k == 4)
                {
                    ArmShotCrit(*p, Combat::ForcedOutcome::Hit);
                }
                else
                {
                    ArmShot(*p, Combat::ForcedOutcome::Hit);
                }
                ReadyCast(*p, spell);
                m_from = m_rec.Packets().size();
                if (k == 3)
                {
                    StartAutoShot(*p, *camel);
                    return;
                }
                p->CastSpell(camel, spell, false);
                st.seen[k].reads["cost"] = 100 - int64(FocusOf(*p));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "hits") != 1)
                    {
                        return "INVALID(a shot did not hit)";
                    }
                }
                int64 const plain = Kept(st, 0, "cost");
                if (plain <= 0)
                {
                    return "INVALID(the first Multi-Shot cost nothing)";
                }
                std::string const line = "crit=" + std::to_string(Kept(st, 0, "held")) +
                                         ",normal=" + std::to_string(Kept(st, 2, "held")) +
                                         ",auto=" + std::to_string(Kept(st, 3, "held")) +
                                         ",arcane=" + std::to_string(Kept(st, 4, "held")) +
                                         ",cost=" + std::to_string(Kept(st, 1, "cost") * 100 / plain);
                bool const ok = line == "crit=1,normal=0,auto=0,arcane=0,cost=50";
                return line + (ok ? "(OK: " : "(BUG: ") + "only a critical Multi-Shot makes Multi-Shot cheaper)";
            }

        private:
            static constexpr uint32 kBombardment = 35110;
            static constexpr uint32 kBuff = 82921;
            static constexpr uint32 kMultiShot = 2643;
            static constexpr uint32 kArcaneShot = 3044;
            static constexpr uint32 kCastMs = 2500;
            static constexpr uint32 kCastReadAtMs = 2000;
            static constexpr size_t kSteps = 5;
            size_t m_from = 0;
        };

        /**
         * S2743 `hunter-go-for-the-throat`: a Marksmanship hunter with the second rank of Go for the Throat (34954), a
         * cat at 0 focus and a Camel. He shoots Auto Shot (critical), Auto Shot (normal hit), Arcane Shot (critical),
         * Steady Shot (critical) and Auto Shot (critical, all of it absorbed). Each value is the focus the energize
         * lines of 34953 name for that shot.
         *
         * OK at `auto=10,normal=0,arcane=0,steady=0,absorbed=10`; BUG when every ranged critical that deals damage
         * pays: `auto=10,normal=0,arcane=10,steady=10,absorbed=0`.
         */
        class HunterGoForTheThroat : public StagedHunterPetScenario
        {
        public:
            HunterGoForTheThroat()
                : StagedHunterPetScenario("hunter-go-for-the-throat", 2743, "hunterGoForTheThroat") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kMarksmanship, { kGoForTheThroat });
            }

            std::vector<uint32> KitSpells() const override { return { kArcaneShot, kSteadyShot }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kCastMs, kCastReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints({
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
// 34954: 26 fields, fnv 9a477ba7
{ 34954, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.EffectTriggerSpell", 34953 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34953: 26 fields, fnv ea276f23
{ 34953, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 75: 26 fields, fnv 7bac6bf5
{ 75, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                if (k == 0 && !atRead)
                {
                    PetPlan plan;
                    plan.focus = 0;
                    BuildHunterPet(*p, plan);
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                uint32 const spell = k == 2 ? kArcaneShot : k == 3 ? kSteadyShot : kAutoShot;
                if (atRead)
                {
                    StopAutoShot(*p);
                    m_focus[k] = Energized();
                    m_hit[k] = Damaged(spell);
                    ++m_read;
                    if (k + 1 == kSteps)
                    {
                        EndPet(*p);
                    }
                    return;
                }
                StopAutoShot(*p);
                HoldInCombat(*p, *camel);
                QuietWildQuiver(*p);
                if (k == kAbsorbedStep)
                {
                    camel->CastSpell(camel, kShield, true);
                    SpellAuraHolder* shield = camel->Auras().GetSpellAuraHolder(kShield);
                    Aura* absorb = shield ? shield->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                    if (absorb)
                    {
                        absorb->GetModifier()->m_amount = kWholeShield;
                    }
                    m_shielded = absorb != NULL;
                }
                DropForced();
                Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(*p, Combat::ForcedRoll::SpecialCrit,
                      k == 1 ? Combat::ForcedOutcome::Hit : Combat::ForcedOutcome::Crit);
                ReadyAgain(*p, spell);
                SetFocus(*p, 100);
                pet->SetPower(POWER_FOCUS, 0);
                m_from = m_rec.Packets().size();
                if (spell == kAutoShot)
                {
                    StartAutoShot(*p, *camel);
                    return;
                }
                p->CastSpell(camel, spell, false);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_read != kSteps)
                {
                    return "BUG(not every step had a pet and was read)";
                }
                for (bool hit : m_hit)
                {
                    if (!hit)
                    {
                        return "INVALID(a shot did not hit)";
                    }
                }
                if (!m_shielded)
                {
                    return "INVALID(the Camel held no shield)";
                }
                std::string const line = "auto=" + std::to_string(m_focus[0]) +
                                         ",normal=" + std::to_string(m_focus[1]) +
                                         ",arcane=" + std::to_string(m_focus[2]) +
                                         ",steady=" + std::to_string(m_focus[3]) +
                                         ",absorbed=" + std::to_string(m_focus[kAbsorbedStep]);
                bool const ok = line == "auto=10,normal=0,arcane=0,steady=0,absorbed=10";
                return line + (ok ? "(OK: " : "(BUG: ") + "only a critical Auto Shot gives the pet focus)";
            }

        private:
            static constexpr uint32 kGoForTheThroat = 34954;
            static constexpr uint32 kEnergize = 34953;
            static constexpr uint32 kArcaneShot = 3044;
            static constexpr uint32 kSteadyShot = 56641;
            static constexpr uint32 kCastMs = 3500;
            static constexpr uint32 kCastReadAtMs = 3200;
            static constexpr uint32 kShield = 17;               ///< Power Word: Shield
            static constexpr int32 kWholeShield = 10000000;     ///< more than a shot deals
            static constexpr uint32 kAbsorbedStep = 4;
            static constexpr uint32 kSteps = 5;
            bool m_shielded = false;
            size_t m_from = 0;
            uint32 m_read = 0;
            int64 m_focus[kSteps] = {};
            bool m_hit[kSteps] = {};

            /// The focus the energize lines of 34953 name since the shot.
            int64 Energized() const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 focus = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    std::string log;
                    uint32 spell = 0, power = 0, amount = 0;
                    if (packets[i].opcode == SMSG_SPELLENERGIZELOG && !packets[i].payload.empty() &&
                        Trace::DecodeSpellEnergizeLog(&packets[i].payload[0], packets[i].payload.size(),
                                                      m_rec.Roles(), log) &&
                        log.find(" spell=") != std::string::npos &&
                        sscanf(log.c_str() + log.find(" spell="), " spell=%u power=%u amount=%u", &spell, &power,
                               &amount) == 3 &&
                        spell == kEnergize)
                    {
                        focus += amount;
                    }
                }
                return focus;
            }

            /// Whether a damage line of `spell` was sent since the shot.
            bool Damaged(uint32 spell) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.spell == spell)
                    {
                        return true;
                    }
                }
                return false;
            }
        };

        /**
         * S2744 `hunter-shot-glyphs`: a Marksmanship hunter with the glyphs of Aimed Shot (56824) and Silencing Shot
         * (56836) and a Camel. He shoots Aimed Shot (normal hit), Aimed Shot (critical), Aimed Shot! (critical, Fire!
         * put on him first), Silencing Shot at the Camel casting Shadow Bolt, Silencing Shot at the idle Camel and
         * Multi-Shot (normal hit). Each value is the focus the energize lines of 82716 name for that shot.
         *
         * OK at `hit=0,crit=5,free=5,stop=10,idle=0,multi=0`; BUG when the glyphs answer to the wrong events:
         * `hit=5,crit=5,free=5,stop=0,idle=0,multi=10`.
         */
        class HunterShotGlyphs : public HunterProofScenario
        {
        public:
            HunterShotGlyphs() : HunterProofScenario("hunter-shot-glyphs", 2744, "hunterShotGlyphs") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kMarksmanship); }

            std::vector<uint32> Glyphs() const override { return { kGlyphOfAimedShot, kGlyphOfSilencingShot }; }

            std::vector<uint32> KitSpells() const override { return { kAimedShot, kSilencingShot, kMultiShot }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kCastMs, kCastReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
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
// 56824: 26 fields, fnv d1e3ae82
{ 56824, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.EffectTriggerSpell", 82716 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56836: 26 fields, fnv 5d398ee1
{ 56836, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.EffectTriggerSpell", 82716 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82716: 26 fields, fnv c8d7187a
{ 82716, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19434: 49 fields, fnv 639e3d4d
{ 19434, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1053609165 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 82928: 49 fields, fnv 04a54076
{ 82928, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1053609165 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 82926: 49 fields, fnv 8f97386e
{ 82926, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 333 }, { "eff1.EffectBasePoints", 82928 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34490: 49 fields, fnv 92545911
{ 34490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 9 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 68 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 26 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2643: 49 fields, fnv 6962c213
{ 2643, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 85 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1059061760 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 686: 26 fields, fnv 6ec63164
{ 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                uint32 const spell = k < 2 ? kAimedShot : k == 2 ? kAimedShotFree : k < 5 ? kSilencingShot : kMultiShot;
                if (atRead)
                {
                    int64 focus = 0;
                    for (int64 amount : EnergizesSince(m_rec, m_from, *p, kEnergize))
                    {
                        focus += amount;
                    }
                    st.seen[k].reads["focus"] = focus;
                    bool done = spell == kSilencingShot ? CastsSince(m_rec, m_from, *p, spell) > 0
                                                        : HitsSince(m_rec, m_from, spell) > 0;
                    if (k == 3)
                    {
                        done = done && m_started && DamagesSince(m_rec, m_from, *camel, kBolt).empty();
                        EnemyCastDone(*camel);
                    }
                    st.seen[k].reads["done"] = done ? 1 : 0;
                    return;
                }
                HoldInCombat(*p, *camel);
                QuietWildQuiver(*p);
                if (k == 2)
                {
                    PutReadyAura(p, kFire, kFireMs);
                }
                ReadyCast(*p, spell);
                m_from = m_rec.Packets().size();
                if (k == 3)
                {
                    m_started = EnemyStartsCast(*camel, *p, kBolt);
                }
                if (k == 1 || k == 2)
                {
                    ArmShotCrit(*p, Combat::ForcedOutcome::Hit);
                }
                else
                {
                    ArmShot(*p, Combat::ForcedOutcome::Hit);
                }
                p->CastSpell(camel, spell, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "done") != 1)
                    {
                        return "INVALID(a shot did not go as armed)";
                    }
                }
                std::string const line = "hit=" + std::to_string(Kept(st, 0, "focus")) +
                                         ",crit=" + std::to_string(Kept(st, 1, "focus")) +
                                         ",free=" + std::to_string(Kept(st, 2, "focus")) +
                                         ",stop=" + std::to_string(Kept(st, 3, "focus")) +
                                         ",idle=" + std::to_string(Kept(st, 4, "focus")) +
                                         ",multi=" + std::to_string(Kept(st, 5, "focus"));
                bool const ok = line == "hit=0,crit=5,free=5,stop=10,idle=0,multi=0";
                return line + (ok ? "(OK: " : "(BUG: ") +
                       "Aimed Shot pays on a critical, Silencing Shot when it stops a cast)";
            }

        private:
            static constexpr uint32 kGlyphOfAimedShot = 351;            ///< GlyphProperties ids
            static constexpr uint32 kGlyphOfSilencingShot = 364;
            static constexpr uint32 kEnergize = 82716;
            static constexpr uint32 kAimedShot = 19434;
            static constexpr uint32 kAimedShotFree = 82928;
            static constexpr uint32 kFire = 82926;
            static constexpr uint32 kSilencingShot = 34490;
            static constexpr uint32 kMultiShot = 2643;
            static constexpr uint32 kBolt = 686;
            static constexpr int32 kFireMs = 10000;
            static constexpr uint32 kCastMs = 4500;
            static constexpr uint32 kCastReadAtMs = 4200;
            static constexpr size_t kSteps = 6;
            size_t m_from = 0;
            bool m_started = false;
        };
    }

    void RegisterHunterProcFiltersScenarios(Runner& r)
    {
        r.Register(new HunterBombardment());
        r.Register(new HunterGoForTheThroat());
        r.Register(new HunterShotGlyphs());
    }
}
