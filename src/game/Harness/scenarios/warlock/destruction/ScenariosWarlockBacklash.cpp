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
 * @file ScenariosWarlockBacklash.cpp
 * @brief The one-charge instant buffs' scenario: Shadow Trance's and Backlash's charge after their instant cast.
 * Order 1390.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1390 `warlock-backlash-shadow-trance-charges`: Shadow Trance (17941: ADD_PCT_MODIFIER -100 of the casting time of
         * Shadow Bolt, 10,000 ms) and Backlash (34936: the same on Shadow Bolt and Incinerate, 8,000 ms), each given one charge
         * by the engine's table of one-charge modifier auras (`AuraRuleTables.cpp`, ONE_CHARGE_MODIFIER_AURAS), put on a level 85
         * Destruction warlock by call (the warlock as their caster), who is taught Shadow Bolt (686) and Incinerate (29722) and
         * casts them at the Camel six yards ahead. His mana is set to its maximum before each cast, which is the cast handler's
         * (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Shadow Bolt with no buff, the baseline; the step lasts 4.0 s;
         *  2. at 4.3 s: Shadow Trance put on him, then Shadow Bolt, an instant cast; 2.0 s;
         *  3. at 6.3 s: the buff's charges read, then Shadow Bolt again; 4.0 s;
         *  4. at 10.3 s: Incinerate with no buff, the baseline; 4.0 s;
         *  5. at 14.3 s: Backlash put on him, then Incinerate, an instant cast; 2.0 s;
         *  6. at 16.3 s: the buff's charges read, then Incinerate again; 4.0 s;
         *  7. at 20.3 s: the step marks the end.
         *
         * `charges`: `charges=trance=<cast time of the first bolt>/<the buff's charges after it>/<cast time of the second bolt>,
         * backlash=<cast time of the first Incinerate>/<charges after it>/<cast time of the second>`, the cast times in ms.
         * OK when each first cast is instant (0), the charge is gone after it (0) and each second cast takes the same time as
         * its baseline (the buff's one charge is used up by the cast: the client's data gives the buff "your next Shadow Bolt",
         * its text, and #942's rule that a modifier aura with charges loses one at the cast end of a spell its mask names).
         * #942 records that at world 22.16.028 the head loses neither: the charge roll comes before the charge drop and a spell
         * with no proc chance in the client data (17941 and 34936 have none) and no custom chance in its proc row
         * (`spell_proc_event` 17941 and 34936: procFlags 0x10000, procEx CAST_END, CustomChance 0) fails the roll
         * (`UnitAuraProcHandler.cpp`, roll_chance_f(0)), so the buffs stay for their whole 10 and 8 seconds and the second casts
         * are instant too: `trance=0/1/0,backlash=0/1/0`, BUG at world 22.16.028 (the master reads the same). The paired world
         * update 22.16.029 (`Rel22_16_029_Warlock_Trance_Backlash_Charges.sql`: CustomChance 100 on 17941 and 34936, as 028 gave
         * 47283) turns the line OK: each buff loses its one charge to the instant cast.
         */
        class WarlockBacklashShadowTranceCharges : public WarlockProofScenario
        {
        public:
            WarlockBacklashShadowTranceCharges() : WarlockProofScenario("warlock-backlash-shadow-trance-charges", 1390, "charges") {}

        protected:
            std::vector<uint32> Spells() const override { return { kShadowBolt, kIncinerate }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFullMs), Wait(kInstantMs), Wait(kFullMs), Wait(kFullMs), Wait(kInstantMs), Wait(kFullMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({ kIncinerate }), Extra());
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
                if (k == 1)
                {
                    PutAura(p, kShadowTrance, p);
                }
                else if (k == 4)
                {
                    PutAura(p, kBacklash, p);
                }
                uint32 const buff = k < 3 ? kShadowTrance : kBacklash;
                reads["held"] = Holds(p, buff);
                reads["charges"] = ChargesOf(p, buff);
                m_rec.Note("his buff " + U(buff) + ": " + (reads["held"] ? "held" : "not held") + ", " + std::to_string(reads["charges"]) + " charges");
                if (k == kSteps - 1)
                {
                    return;
                }
                uint32 const spell = k < 3 ? kShadowBolt : kIncinerate;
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
                    ran = ran && Kept(st, k, "cast") == int64(k < 3 ? kShadowBolt : kIncinerate);
                }
                ran = ran && Kept(st, 1, "held") == 1 && Kept(st, 1, "charges") == 1 && Kept(st, 4, "held") == 1 && Kept(st, 4, "charges") == 1;
                uint32 const bolt = CastTime(0), instantBolt = CastTime(1), secondBolt = CastTime(2);
                uint32 const burn = CastTime(3), instantBurn = CastTime(4), secondBurn = CastTime(5);
                int64 const tranceLeft = Kept(st, 2, "charges");
                int64 const backlashLeft = Kept(st, 5, "charges");
                bool const trance = bolt > 0 && instantBolt == 0 && tranceLeft == 0 && secondBolt == bolt;
                bool const backlash = burn > 0 && instantBurn == 0 && backlashLeft == 0 && secondBurn == burn;
                std::string const value = "charges=trance=" + U(instantBolt) + "/" + std::to_string(tranceLeft) + "/" + U(secondBolt) + ",backlash=" +
                                          U(instantBurn) + "/" + std::to_string(backlashLeft) + "/" + U(secondBurn);
                std::string const detail =
                    "Shadow Trance (" + U(kShadowTrance) + ") and Backlash (" + U(kBacklash) + ") make the next cast instant and lose their one charge at its cast end, so that "
                    "the cast after is in its full time (" + U(bolt) + " ms for Shadow Bolt, " + U(burn) + " ms for Incinerate); BUG at world 22.16.028 (the rows' chance is 0, #942), OK at 22.16.029";
                return value + (ran && trance && backlash ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kShadowTrance = 17941;      ///< -100 percent of Shadow Bolt's casting time, 10 s, one charge
            static constexpr uint32 kBacklash = 34936;          ///< -100 percent of Shadow Bolt's and Incinerate's casting time, 8 s, one charge
            static constexpr uint32 kFullMs = 4000;             ///< a cast of 2.5 s or the bolt's and a flight of 0.3 s, then the margin
            static constexpr uint32 kInstantMs = 2000;          ///< an instant cast and a flight of 0.3 s
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 7;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17941: 26 fields, fnv c414789c
                    { 17941, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 34936: 26 fields, fnv e070253d
                    { 34936, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 274877906945 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockBacklashScenarios(Runner& r)
    {
        r.Register(new WarlockBacklashShadowTranceCharges());
    }
}
