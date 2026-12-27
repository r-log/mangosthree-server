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

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterMarksmanProcs.cpp
 * @brief Rapid Recuperation (2728) and Wild Quiver (2729).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kRapidRecuperation = 53232;
        constexpr uint32 kRapidKillingBuff = 35098;
        constexpr uint32 kRapidFire = 3045;
        constexpr uint32 kKillingFocus = 58883;
        constexpr uint32 kFireFocus = 54227;
        constexpr uint32 kWildQuiver = 76659;
        constexpr uint32 kExtraShot = 76663;
        constexpr uint32 kArcaneShot = 3044;
        constexpr uint32 kMultiShot = 2643;
        constexpr uint32 kConcussiveShot = 5116;

        /// What both scenarios share: their prints.
        class HunterMarksmanProcScenario : public HunterProofScenario
        {
        public:
            HunterMarksmanProcScenario(char const* name, int order, char const* ownCategory)
                : HunterProofScenario(name, order, ownCategory) {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints(
                {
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
// 53232: 49 fields, fnv 1bea87f1
{ 53232, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.EffectTriggerSpell", 54227 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54227: 26 fields, fnv b3d0d955
{ 54227, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 36028797019097088 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58883: 26 fields, fnv 7555413a
{ 58883, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 36028797019097088 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58882: 26 fields, fnv 118a7392
{ 58882, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 36028797019097088 }, { "eff0.EffectTriggerSpell", 58883 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3045: 26 fields, fnv c9d22e32
{ 3045, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 140 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2643: 49 fields, fnv 6962c213
{ 2643, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 85 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1059061760 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5116: 49 fields, fnv 739527f9
{ 5116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 191 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }
        };

        /**
         * S2728 `hunter-rapid-recuperation`: the second rank of Rapid Recuperation. He gains Rapid Killing's buff with
         * focus 0, then casts Rapid Fire with focus 0. `killing` is the focus 58883's energize names, `fire` the focus
         * of Rapid Fire's first tick (54227, after 3 s).
         *
         * `hunterRapidRecuperation`: BUG `killing=0,fire=12`; OK `killing=50,fire=12`.
         */
        class HunterRapidRecuperationScenario : public HunterMarksmanProcScenario
        {
        public:
            HunterRapidRecuperationScenario()
                : HunterMarksmanProcScenario("hunter-rapid-recuperation", 2728, "hunterRapidRecuperation") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kMarksmanship, { kRapidRecuperation });
            }

            std::vector<uint32> KitSpells() const override { return { kRapidFire }; }

            std::vector<Step> Steps() const override { return { WaitRead(2500, 1800), WaitRead(5000, 4000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    size_t const from = size_t(Kept(st, k, "from"));
                    int64 focus = 0;
                    if (k == 0)
                    {
                        for (int64 amount : EnergizesSince(m_rec, from, *p, kKillingFocus))
                        {
                            focus += amount;
                        }
                    }
                    else
                    {
                        focus = FirstTickFocus(from, *p);
                    }
                    reads["focus"] = focus;
                    m_rec.Note("step " + std::to_string(k) + ": focus " + std::to_string(focus));
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kRapidKillingBuff);
                SetFocus(*p, 0);
                RestartRegen(*p);
                reads["from"] = int64(m_rec.Packets().size());
                if (k == 0)
                {
                    p->CastSpell(p, kRapidKillingBuff, true);
                    reads["buff"] = Holds(p, kRapidKillingBuff);
                    return;
                }
                ReadyAgain(*p, kRapidFire);
                p->CastSpell(p, kRapidFire, false);
                reads["buff"] = Holds(p, kRapidFire);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, 0, "buff") != 1 || Kept(st, 1, "buff") != 1)
                {
                    return "INVALID(Rapid Killing's buff or Rapid Fire did not come on him)";
                }
                std::string const value = "killing=" + std::to_string(Kept(st, 0, "focus")) +
                                          ",fire=" + std::to_string(Kept(st, 1, "focus"));
                return value + (value == "killing=50,fire=12" ? "(OK: " : "(BUG: ") +
                       "Rapid Killing gives its focus at once and Rapid Fire over time)";
            }

        private:
            static constexpr uint32 kSteps = 2;

            /// The focus of the first periodic energize of 54227 on him since packet `from`; 0 for none.
            int64 FirstTickFocus(size_t from, Player const& p) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog tick;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), tick) ||
                        tick.caster != p.GetObjectGuid().GetRawValue() || tick.spell != kFireFocus)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : tick.entries)
                    {
                        if (entry.aura == SPELL_AURA_PERIODIC_ENERGIZE)
                        {
                            return int64(entry.amount);
                        }
                    }
                }
                return 0;
            }
        };

        /**
         * S2729 `hunter-wild-quiver`: the mastery's chance held at 100 and two Camels side by side. One Auto Shot, one
         * Arcane Shot, one Multi-Shot on both, one Concussive Shot; `auto`, `arcane` and `multi` are the extra shots
         * (76663) that hit after each, `self` those beyond the shots' own hits, `slow` those after the Concussive Shot.
         *
         * `hunterWildQuiver`: OK at `auto=1,arcane=1,multi=2,self=0` before and after; `slow` is not judged.
         */
        class HunterWildQuiverScenario : public HunterMarksmanProcScenario
        {
        public:
            HunterWildQuiverScenario() : HunterMarksmanProcScenario("hunter-wild-quiver", 2729, "hunterWildQuiver") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kMarksmanship); }

            std::vector<uint32> KitSpells() const override { return { kArcaneShot, kMultiShot, kConcussiveShot }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 5.0f) };
            }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(2500, 1800)); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (k >= kSteps || !p || !camel || !second)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const spell = k == 0 ? kAutoShot : k == 1 ? kArcaneShot : k == 2 ? kMultiShot : kConcussiveShot;
                if (atRead)
                {
                    size_t const from = size_t(Kept(st, k, "from"));
                    if (k == 0)
                    {
                        StopAutoShot(*p);
                    }
                    reads["extra"] = int64(DamagesSince(m_rec, from, *p, kExtraShot).size());
                    reads["own"] = k == 3 ? CastsSince(m_rec, from, *p, spell)
                                          : DamagesSince(m_rec, from, *p, spell).size();
                    m_rec.Note("spell " + std::to_string(spell) + ": its hits " + std::to_string(reads["own"]) +
                               ", extra shots " + std::to_string(reads["extra"]));
                    return;
                }
                SpellAuraHolder* quiver = p->Auras().GetSpellAuraHolder(kWildQuiver);
                Aura* chance = quiver ? quiver->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (chance)
                {
                    chance->GetModifier()->m_amount = 100;
                }
                reads["held"] = chance ? 1 : 0;
                StopAutoShot(*p);
                for (Creature* at : { camel, second })
                {
                    at->SetMaxHealth(kCamelHealth);
                    at->SetHealth(kCamelHealth);
                }
                HoldInCombat(*p, *camel);
                ReadyCast(*p, spell);
                reads["from"] = int64(m_rec.Packets().size());
                ArmShot(*p, Combat::ForcedOutcome::Hit);
                if (k == 0)
                {
                    StartAutoShot(*p, *camel);
                    return;
                }
                p->CastSpell(camel, spell, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                int64 const primary[kSteps] = { 1, 1, 2, 1 };
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "held") != 1 || Kept(st, k, "own") != primary[k])
                    {
                        return "INVALID(the mastery's aura or a shot did not stage; the notes name each shot)";
                    }
                }
                int64 self = 0;
                for (uint32 k = 0; k < 3; ++k)
                {
                    self += std::max<int64>(0, Kept(st, k, "extra") - primary[k]);
                }
                std::string const value = "auto=" + std::to_string(Kept(st, 0, "extra")) +
                                          ",arcane=" + std::to_string(Kept(st, 1, "extra")) +
                                          ",multi=" + std::to_string(Kept(st, 2, "extra")) +
                                          ",self=" + std::to_string(self);
                bool const ok = value == "auto=1,arcane=1,multi=2,self=0";
                return value + ",slow=" + std::to_string(Kept(st, 3, "extra")) + (ok ? "(OK: " : "(BUG: ") +
                       "one extra shot for each ranged hit, none from itself)";
            }

        private:
            static constexpr uint32 kSteps = 4;
            static constexpr uint32 kCamelHealth = 10000000;
        };
    }

    void RegisterHunterMarksmanProcsScenarios(Runner& r)
    {
        r.Register(new HunterRapidRecuperationScenario());
        r.Register(new HunterWildQuiverScenario());
    }
}
