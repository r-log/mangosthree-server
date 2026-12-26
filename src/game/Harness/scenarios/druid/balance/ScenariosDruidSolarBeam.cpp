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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidSolarBeam.cpp
 * @brief Solar Beam (2447) and its glyph (2448): the silence on whoever stands in the beam and how long it lasts.
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kSolarBeam = 78675;
        constexpr uint32 kSilence = 81261;
        constexpr uint32 kInterrupt = 97547;
        constexpr uint32 kGlyphOfSolarBeam = 54812;
        constexpr uint32 kSpark = 32110;            ///< a 2 s cast an interrupt stops
        constexpr float kBeamDistance = 15.0f;      ///< the yards from him to the enemy the beam is cast at

        /// What both scenarios print.
        std::vector<SpellPrint> BeamPrints()
        {
            return DruidPrints({
// 78675: 72 fields, fnv 54f68044
{ 78675, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 97547 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 27 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 8 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 97547: 26 fields, fnv 4daf6710
{ 97547, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81261: 26 fields, fnv 78ea18d7
{ 81261, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54812: 26 fields, fnv 7b2efc25
{ 54812, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        /**
         * S2447 `druid-solar-beam`: enemy A casts, B stands 3 yards from it and C 9 yards. A level 85 druid casts Solar
         * Beam (78675, triggered) at A; 3 s later A is moved 12 yards off and at 6 s back. `interrupt` is whether A's
         * cast stopped with the beam, `silenced` whether A, B and C hold the silence (81261) 1 s in, `left` whether A
         * holds it at 4.8 s, `back` at 7 s, and `casts` the SMSG_SPELL_GO of 81261.
         *
         * OK at `interrupt=yes,silenced=yes/yes/no,left=no,back=yes,casts=20`. BUG with no silence renewed:
         * `interrupt=yes,silenced=no/no/no,left=no,back=no,casts=0`.
         */
        class DruidSolarBeam : public DruidProofScenario
        {
        public:
            DruidSolarBeam() : DruidProofScenario("druid-solar-beam", 2447, "druidSolarBeam") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSolarBeam }; }

            bool TakesDamage() const override { return true; }      // A's cast is aimed at him

            float TargetDistance() const override { return kBeamDistance; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 3.0f }, { 0.0f, -9.0f } };
            }

            std::vector<Step> Steps() const override
            {
                // the beam at 0 s, read at 1 s; A moved off at 3 s, read at 4.8 s; back at 6 s, read at 7 s; the casts
                // counted after the beam has ended
                return { WaitRead(3000, 1000), WaitRead(3000, 1800), WaitRead(5000, 1000), WaitRead(2000, 1000) };
            }

            std::vector<SpellPrint> Prints() const override { return BeamPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel || st.targets.size() != 3)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == 0)
                    {
                        reads["a"] = Holds(camel, kSilence);
                        reads["b"] = Holds(Get(st.targets[1]), kSilence);
                        reads["c"] = Holds(Get(st.targets[2]), kSilence);
                    }
                    else if (k == 3)
                    {
                        reads["casts"] = CastsSince(m_rec, m_from, *p, kSilence);
                    }
                    else
                    {
                        reads["a"] = Holds(camel, kSilence);
                    }
                    return;
                }
                if (k == 0)
                {
                    p->Combat().m_modSpellHitChance += 100.0f;      // no silence misses a level 85 Camel
                    reads["casting"] = EnemyStartsCast(*camel, *p, kSpark) ? 1 : 0;
                    m_x = camel->Where().X();
                    m_y = camel->Where().Y();
                    m_from = m_rec.Packets().size();
                    p->CastSpell(camel, kSolarBeam, true);
                    reads["interrupted"] = camel->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) ? 0 : 1;
                    EnemyCastDone(*camel);
                }
                else if (k == 1 || k == 2)
                {
                    float const x = k == 1 ? m_x + 12.0f : m_x;
                    camel->NearTeleportTo(x, m_y, Ground(x, m_y, P0.z), camel->Where().Facing());
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 4) || Kept(st, 0, "casting") != 1)
                {
                    return "INVALID(the steps did not all run, or A did not cast)";
                }
                std::string const value = std::string("interrupt=") + Word(Kept(st, 0, "interrupted") == 1) +
                                          ",silenced=" + Word(Kept(st, 0, "a") == 1) + "/" +
                                          Word(Kept(st, 0, "b") == 1) + "/" + Word(Kept(st, 0, "c") == 1) +
                                          ",left=" + Word(Kept(st, 1, "a") == 1) + ",back=" +
                                          Word(Kept(st, 2, "a") == 1) + ",casts=" +
                                          std::to_string(Kept(st, 3, "casts"));
                bool const ok = value == "interrupt=yes,silenced=yes/yes/no,left=no,back=yes,casts=20";
                return value + (ok ? "(OK: " : "(BUG: ") + "the beam silences whoever stands within 5 yards of it)";
            }

        private:
            float m_x = 0.0f;
            float m_y = 0.0f;
            size_t m_from = 0;
        };

        /**
         * S2448 `druid-glyph-of-solar-beam`: a druid with Glyph of Solar Beam (54812) casts the beam (triggered) at one
         * enemy and A's silence is read each second. `casts` is the SMSG_SPELL_GO of 81261, `silent` the reads, at 1.5
         * s and each second after, at which A holds it.
         *
         * OK at `casts=30,silent=15` (the glyph's 5 s on the beam's 10). BUG with no silence renewed:
         * `casts=0,silent=0`.
         */
        class DruidGlyphOfSolarBeam : public DruidProofScenario
        {
        public:
            DruidGlyphOfSolarBeam() : DruidProofScenario("druid-glyph-of-solar-beam", 2448, "druidGlyphOfSolarBeam") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSolarBeam }; }

            float TargetDistance() const override { return kBeamDistance; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(1000, 500));
            }

            std::vector<SpellPrint> Prints() const override { return BeamPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == 0)
                    {
                        p->Combat().m_modSpellHitChance += 100.0f;  // no silence misses a level 85 Camel
                        p->CastSpell(p, kGlyphOfSolarBeam, true);
                        reads["glyph"] = Holds(p, kGlyphOfSolarBeam);
                        m_from = m_rec.Packets().size();
                        p->CastSpell(camel, kSolarBeam, true);
                    }
                    return;
                }
                reads["silent"] = Holds(camel, kSilence);
                reads["casts"] = CastsSince(m_rec, m_from, *p, kSilence);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "glyph") != 1)
                {
                    return "INVALID(the steps did not all run, or the glyph did not hold)";
                }
                int64 silent = 0;
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    silent += Kept(st, k, "silent");
                }
                std::string const value = "casts=" + std::to_string(Kept(st, kSteps - 1, "casts")) +
                                          ",silent=" + std::to_string(silent);
                return value + (value == "casts=30,silent=15" ? "(OK: " : "(BUG: ") +
                       "the glyphed beam silences for 15 s)";
            }

        private:
            static constexpr size_t kSteps = 20;
            size_t m_from = 0;
        };
    }

    void RegisterDruidSolarBeamScenarios(Runner& r)
    {
        r.Register(new DruidSolarBeam());
        r.Register(new DruidGlyphOfSolarBeam());
    }
}
