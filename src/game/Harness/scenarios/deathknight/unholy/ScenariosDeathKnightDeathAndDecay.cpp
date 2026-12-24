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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "maps/Map.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightDeathAndDecay.cpp
 * @brief Death and Decay (2271): the strikes at the place it was cast at, their amount, and the glyph's 15 s.
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints of Death and Decay, its strike, the glyph and Morbidity, as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& DeathAndDecayPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 43265: 49 fields, fnv 569144cb
{ 43265, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 52212: 26 fields, fnv c2dc6efc
{ 52212, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58629: 26 fields, fnv fd512389
{ 58629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48963: 49 fields, fnv 19e5ecdf
{ 48963, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S2271 `deathknight-death-and-decay`: a level 85 human death knight at 10000 attack power, Camel `far` 20
         * yards ahead of him and Camel `near` 18 yards to his side. Step 1 casts Death and Decay (43265, triggered) at
         * the far Camel's feet and at once moves him 15 yards aside, 3 yards from the near Camel, so that a strike that
         * follows him hits `near` and one at the area hits `far`; read 12 s later. Step 2 puts the Glyph of Death and
         * Decay (58629) on him and casts it again at the far Camel; read 17 s later. The strikes (52212) are counted
         * from their damage logs, the rolls forced (hit, no resist, no crit).
         *
         * `far=<strikes>,near=<strikes>,amount=<mean>,glyph=<strikes at far>`: the first cast's strikes on each Camel,
         * their mean amount, and the far Camel's strikes of the glyphed cast. The first tick comes at once (43265
         * starts its period at apply), so 10 s hold 11 ticks and 15 s hold 16; the last one may be lost at the area's end.
         * OK at 10 or 11 far, 0 near, 686 (the client's 46 and 0.064 of 10000 attack power) and 15 or 16 glyphed.
         */
        class DeathKnightDeathAndDecay : public DeathKnightProofScenario
        {
        public:
            DeathKnightDeathAndDecay()
                : DeathKnightProofScenario("deathknight-death-and-decay", 2271, "deathAndDecay") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kDeathAndDecay }; }

            float TargetDistance() const override { return kFarYards; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { -kFarYards, kNearSideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(12500, 12000), WaitRead(17500, 17000) };
            }

            std::vector<SpellPrint> Prints() const override { return DeathKnightPrints(DeathAndDecayPrints()); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Creature* farCamel = st.targets.size() == kCamels ? Get(st.targets[kFar]) : NULL;
                Creature* nearCamel = st.targets.size() == kCamels ? Get(st.targets[kNear]) : NULL;
                if (!p || !farCamel || !nearCamel)
                {
                    return;
                }
                if (atRead)
                {
                    std::vector<std::pair<size_t, int64> > const hits = Strikes(st);
                    int64 count[kCamels] = { 0, 0 };
                    int64 total = 0;
                    for (std::pair<size_t, int64> const& hit : hits)
                    {
                        ++count[hit.first];
                        total += hit.second;
                    }
                    st.seen[k].reads["far"] = count[kFar];
                    st.seen[k].reads["near"] = count[kNear];
                    st.seen[k].reads["mean"] = hits.empty() ? 0 : total / int64(hits.size());
                    return;
                }
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                p->SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
                for (Creature* camel : { farCamel, nearCamel })
                {
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                }
                if (k == 1)
                {
                    PutAura(p, kGlyph, p);
                }
                DropForced();
                for (uint32 n = 0; n < kRolls; ++n)
                {
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                ReadyCast(*p, kDeathAndDecay);
                m_from = m_rec.Packets().size();
                Geometry::Placement const feet = farCamel->Where();
                p->CastSpell(feet.X(), feet.Y(), feet.Z(), kDeathAndDecay, true);
                // Aside of the far Camel's line, 3 yards short of the near Camel.
                float const x = nearCamel->Where().X();
                float const gap = nearCamel->Where().Y() > P0.y ? kNearGapYards : -kNearGapYards;
                float const y = nearCamel->Where().Y() - gap;
                Load(x, y);
                p->GetMap()->PlayerRelocation(p, x, y, Ground(x, y, P0.z), PlayerFacing());
                m_rec.Note("Death and Decay cast at the far Camel's feet, he moved aside to the near Camel");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "far") < 0)
                {
                    return "BUG(a step did not run or a Camel was not spawned)";
                }
                int64 const atArea = Kept(st, 0, "far");
                int64 const atKnight = Kept(st, 0, "near");
                int64 const amount = Kept(st, 0, "mean");
                int64 const glyph = Kept(st, 1, "far");
                std::string const value = "far=" + std::to_string(atArea) + ",near=" + std::to_string(atKnight) +
                                          ",amount=" + std::to_string(amount) + ",glyph=" + std::to_string(glyph);
                bool const ok = atArea >= 10 && atArea <= 11 && atKnight == 0 && amount >= 685 && amount <= 687 &&
                                glyph >= 15 && glyph <= 16;
                std::string const detail = "Death and Decay strikes at once and every second for 10 s (15 s with the "
                                           "glyph) at the place it was cast at, for its client value and 0.064 attack "
                                           "power";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDeathAndDecay = 43265;
            static constexpr uint32 kStrike = 52212;
            static constexpr uint32 kGlyph = 58629;
            static constexpr int32 kAttackPower = 10000;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr uint32 kRolls = 60;
            static constexpr float kFarYards = 20.0f;
            static constexpr float kNearSideYards = 18.0f;
            static constexpr float kNearGapYards = 3.0f;
            static constexpr size_t kSteps = 2;
            static constexpr size_t kCamels = 2;
            static constexpr size_t kFar = 0;
            static constexpr size_t kNear = 1;

            /// The strike's damage logs at the Camels since the step's cast: the Camel and the whole amount.
            std::vector<std::pair<size_t, int64> > Strikes(St const& st) const
            {
                std::vector<std::pair<size_t, int64> > hits;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode != SMSG_SPELLNONMELEEDAMAGELOG || packets[i].payload.empty() ||
                        !Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.spell != kStrike)
                    {
                        continue;
                    }
                    for (size_t c = 0; c < st.targets.size() && c < kCamels; ++c)
                    {
                        if (st.targets[c].GetRawValue() == log.target)
                        {
                            hits.push_back(std::make_pair(c, int64(log.damage) + int64(log.absorb) +
                                                             int64(log.resist)));
                        }
                    }
                }
                return hits;
            }

            size_t m_from = 0;
        };
    }

    void RegisterDeathKnightDeathAndDecayScenarios(Runner& r)
    {
        r.Register(new DeathKnightDeathAndDecay());
    }
}
