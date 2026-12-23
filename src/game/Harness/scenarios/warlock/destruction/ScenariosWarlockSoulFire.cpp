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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockSoulFire.cpp
 * @brief Soul Fire's cast-time scenario: the order a flat and a percent modifier of the casting time apply in, under
 * Emberstorm and Decimation. Order 1379.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1379 `warlock-soul-fire-cast-time-order`: Soul Fire (6353, a cast of 4000 ms: `spell_info.py 6353`) at the Camel six
         * yards ahead of a level 85 Destruction warlock taught it, with nothing, with Emberstorm's second rank (17955: a flat
         * modifier of -1000 ms on Soul Fire), with Decimation's buff of the second rank (63167: a percent modifier of -40 on
         * Soul Fire's casting time, 10,000 ms) and with both, each put on him by call (the warlock as its caster; not
         * taught), and the cast time his client is sent in each SMSG_SPELL_START read. His mana is set to its maximum before
         * each cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Soul Fire with none; the step lasts 5.0 s;
         *  2. at 5.3 s: Emberstorm put on him, then Soul Fire; 4.0 s;
         *  3. at 9.3 s: Emberstorm taken off, Decimation's buff put on him, then Soul Fire; 3.5 s;
         *  4. at 12.8 s: Emberstorm put on him again beside the buff (put afresh), then Soul Fire; 3.0 s;
         *  5. at 15.8 s: the step marks the end.
         *
         * `softfire`: `softfire=<none>/<Emberstorm>/<Decimation>/<both>`, the cast times in ms. This pins the head's value (the
         * order of a flat and a percent modifier of one operation is the engine's, not the client's data): OK at
         * `4000/3000/2400/1400`, the modifiers applying to the one base together (`SpellModMgr.cpp` ApplySpellMod: the base
         * plus the base times the summed percent plus the summed flat, 4000 + 4000 x -40 / 100 - 1000; the Warlock issue's
         * left item and #943's first item: "1,400 ms here, 1,800 by that order" for the model that applies the flat first,
         * (4000 - 1000) x 0.6). Whether retail casts it in 1,800 ms is not proven by this line. The master reads the same
         * function: the line is the same on both trees.
         */
        class WarlockSoulFireCastTimeOrder : public WarlockProofScenario
        {
        public:
            WarlockSoulFireCastTimeOrder() : WarlockProofScenario("warlock-soul-fire-cast-time-order", 1379, "softfire") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSoulFire }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBaseMs), Wait(kEmberstormMs), Wait(kDecimationMs), Wait(kBothMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({ kSoulFire }), Extra());
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                p->Auras().RemoveAurasDueToSpell(kEmberstorm);
                p->Auras().RemoveAurasDueToSpell(kDecimation);
                if (k == 1 || k == 3)
                {
                    PutAura(p, kEmberstorm, p);
                }
                if (k == 2 || k == 3)
                {
                    PutAura(p, kDecimation, p);
                }
                m_rec.Note("his Emberstorm (" + U(kEmberstorm) + "): " + HolderOf(p, kEmberstorm) + "; Decimation's buff (" + U(kDecimation) + "): " + HolderOf(p, kDecimation));
                if (k == kSteps - 1)
                {
                    return;
                }
                reads["cast"] = Cast(p, kSoulFire, camel, k);
                m_rec.Note("he casts Soul Fire at the Camel: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                for (uint32 k = 0; k + 1 < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kSoulFire);
                }
                uint32 const none = CastTime(0), ember = CastTime(1), decimation = CastTime(2), both = CastTime(3);
                bool const ok = ran && none == 4000 && ember == 3000 && decimation == 2400 && both == 1400;
                std::string const value = "softfire=" + U(none) + "/" + U(ember) + "/" + U(decimation) + "/" + U(both);
                std::string const detail =
                    "Soul Fire (" + U(kSoulFire) + ", 4000 ms) is cast in 3000 ms under Emberstorm's flat -1000 (" + U(kEmberstorm) + "), 2400 under Decimation's -40 percent (" +
                    U(kDecimation) + ") and 1400 under both, the percent of the base and the flat added to it together (4000 - 1600 - 1000), as SpellModMgr applies them; "
                    "a model that takes the flat first reads 1800; what retail casts is not proven here";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kEmberstorm = 17955;        ///< rank 2: -1000 ms on Soul Fire
            static constexpr uint32 kDecimation = 63167;        ///< Decimation rank 2's buff: -40 percent on Soul Fire's casting time, 10,000 ms
            static constexpr uint32 kBaseMs = 5000;             ///< a cast of 4.0 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kEmberstormMs = 4000;
            static constexpr uint32 kDecimationMs = 3500;
            static constexpr uint32 kBothMs = 3000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 5;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 17955: 49 fields, fnv 85fdb5f7
                    { 17955, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -250 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 274877906944 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 63167: 49 fields, fnv 6dbd521f
                    { 63167, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 256 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockSoulFireScenarios(Runner& r)
    {
        r.Register(new WarlockSoulFireCastTimeOrder());
    }
}
