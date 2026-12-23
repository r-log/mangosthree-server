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
 * @file ScenariosWarlockEmberstorm.cpp
 * @brief Emberstorm's scenario: the cast times of Incinerate and Soul Fire under its two ranks. Order 1373, with Glyph of
 * Incinerate's 5 percent read from the done bonus.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1373 `warlock-emberstorm-cast-times`: Emberstorm (17954 rank 1, 17955 rank 2: flat modifiers of the casting
         * time, -500 and -1000 ms on Soul Fire and -125 and -250 ms on Incinerate) put on a level 85 Destruction warlock by
         * call (the warlock as its caster; not taught), whose Incinerate (29722) and Soul Fire (6353) are cast at the Camel
         * six yards ahead with none, with rank 1 and with rank 2, and the cast time his client is sent in each
         * SMSG_SPELL_START read. His mana is set to its maximum before each cast, which is the cast handler's
         * (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Incinerate with no Emberstorm, a cast of 2.5 s; the step lasts 4.0 s;
         *  2. at 4.3 s: Soul Fire with none, a cast of 4.0 s; the step lasts 5.0 s;
         *  3. at 9.3 s: rank 1 put on him, then Incinerate; 4.0 s;
         *  4. at 13.3 s: Soul Fire; 5.0 s;
         *  5. at 18.3 s: rank 1 taken off, rank 2 put on, then Incinerate; 4.0 s;
         *  6. at 22.3 s: Soul Fire; 5.0 s;
         *  7. at 27.3 s: Glyph of Incinerate (56242) read: what his damage bonus of Incinerate makes of 1000 at the Camel with
         *     his rank 2 as it is and without the glyph, then with the glyph put on him by call; the step marks the end.
         *
         * `emberstorm`: `emberstorm=incinerate=<none>/<rank 1>/<rank 2>,soulfire=<none>/<rank 1>/<rank 2>`, the cast times in
         * milliseconds. OK at `incinerate=2500/2375/2250,soulfire=4000/3500/3000`: the base times are the client's
         * (`spell_info.py 29722`: 2500 ms; `6353`: 4000 ms) and each rank takes its first effect's flat points off Soul
         * Fire and its third effect's off Incinerate (the text: "Reduces the cast time of your Soul Fire by ... and your
         * Incinerate by ..."; 17954: -500 and -125, 17955: -1000 and -250, each an ADD_FLAT_MODIFIER of the casting time,
         * misc 10, masks naming Soul Fire and Incinerate). The master reads the same rows (this wave changes no engine
         * code): the line proves the talent's data on both trees. `glyph=<the done bonus of 1000 with the glyph>/<without it>`
         * (`UnitCombat::SpellDamageBonusDone` for Incinerate, the engine's own damage path): OK when `with * 100 / without` is 105
         * within 1 (56242: +5 percent to the damage of Incinerate).
         */
        class WarlockEmberstormCastTimes : public WarlockProofScenario
        {
        public:
            WarlockEmberstormCastTimes() : WarlockProofScenario("warlock-emberstorm-cast-times", 1373, "emberstorm") {}

        protected:
            std::vector<uint32> Spells() const override { return { kIncinerate, kSoulFire }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kIncinerateMs), Wait(kSoulFireMs), Wait(kIncinerateMs), Wait(kSoulFireMs), Wait(kIncinerateMs),
                         Wait(kSoulFireMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({ kIncinerate, kSoulFire }), Extra());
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
                if (k == 2)
                {
                    PutAura(p, kRank1, p);
                    m_rec.Note("his Emberstorm rank 1 (" + U(kRank1) + ") put on him by call: " + HolderOf(p, kRank1));
                }
                else if (k == 4)
                {
                    p->Auras().RemoveAurasDueToSpell(kRank1);
                    PutAura(p, kRank2, p);
                    m_rec.Note("his rank 1 taken off and rank 2 (" + U(kRank2) + ") put on him by call: " + HolderOf(p, kRank2));
                }
                if (k == kSteps - 1)
                {
                    SpellEntry const* info = sSpellStore.LookupEntry(kIncinerate);
                    if (camel && info)
                    {
                        reads["without"] = int64(p->Combat().SpellDamageBonusDone(camel, info, 1000, SPELL_DIRECT_DAMAGE));
                        PutAura(p, kGlyphOfIncinerate, p);
                        reads["with"] = int64(p->Combat().SpellDamageBonusDone(camel, info, 1000, SPELL_DIRECT_DAMAGE));
                        m_rec.Note("his Glyph of Incinerate (" + U(kGlyphOfIncinerate) + ") put on him by call: " + HolderOf(p, kGlyphOfIncinerate) + "; his done bonus of 1000 for Incinerate " +
                                   std::to_string(reads["without"]) + " without, " + std::to_string(reads["with"]) + " with");
                    }
                    return;
                }
                uint32 const spell = k % 2 == 0 ? kIncinerate : kSoulFire;
                reads["cast"] = Cast(p, spell, camel, k);
                m_rec.Note("he casts spell " + U(spell) + " at the Camel: cast " + U(uint32(reads["cast"])));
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
                    ran = ran && Kept(st, k, "cast") == int64(k % 2 == 0 ? kIncinerate : kSoulFire);
                }
                uint32 const incinerate[3] = { CastTime(0), CastTime(2), CastTime(4) };
                uint32 const soulFire[3] = { CastTime(1), CastTime(3), CastTime(5) };
                int64 const with = Kept(st, kSteps - 1, "with");
                int64 const without = Kept(st, kSteps - 1, "without");
                bool const glyph = without > 0 && with > 0 && with * 100 / without >= 104 && with * 100 / without <= 106;
                bool const ok = ran && glyph && incinerate[0] == 2500 && incinerate[1] == 2375 && incinerate[2] == 2250 &&
                                soulFire[0] == 4000 && soulFire[1] == 3500 && soulFire[2] == 3000;
                std::string const value = "emberstorm=incinerate=" + U(incinerate[0]) + "/" + U(incinerate[1]) + "/" + U(incinerate[2]) +
                                          ",soulfire=" + U(soulFire[0]) + "/" + U(soulFire[1]) + "/" + U(soulFire[2]) +
                                          ",glyph=" + std::to_string(with) + "/" + std::to_string(without);
                std::string const detail =
                    "Incinerate (" + U(kIncinerate) + ", a base of 2500 ms) and Soul Fire (" + U(kSoulFire) + ", 4000 ms) are cast in the client's times with no "
                    "Emberstorm, and rank 1 (" + U(kRank1) + ": -125 and -500 ms) and rank 2 (" + U(kRank2) + ": -250 and -1000 ms) take their flat points off the "
                    "casting time of each, and Glyph of Incinerate (" + U(kGlyphOfIncinerate) + ") makes the done bonus of Incinerate 105 percent";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRank1 = 17954;             ///< Emberstorm rank 1: -500 ms on Soul Fire, -125 ms on Incinerate
            static constexpr uint32 kRank2 = 17955;             ///< Emberstorm rank 2: -1000 ms on Soul Fire, -250 ms on Incinerate
            static constexpr uint32 kGlyphOfIncinerate = 56242;  ///< +5 percent to the damage of Incinerate
            static constexpr uint32 kIncinerateMs = 4000;       ///< a cast of 2.5 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kSoulFireMs = 5000;         ///< a cast of 4.0 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 7;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 17954: 49 fields, fnv 54684948
                    { 17954, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -500 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 274877906944 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 56242: 26 fields, fnv 7d1c66e2
                    { 56242, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 274877906944 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17955: 49 fields, fnv 85fdb5f7
                    { 17955, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -250 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 274877906944 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
            }
        };
    }

    void RegisterWarlockEmberstormScenarios(Runner& r)
    {
        r.Register(new WarlockEmberstormCastTimes());
    }
}
