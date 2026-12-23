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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosShamanWindShear.cpp
 * @brief Wind Shear at creature casts (1672): an interrupt stops a cast that can be silenced, whatever its interrupt flags.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Wind Shear (57994), Lizard Bolt (5401), Spark (32110) and Precision (13843), as prints.py writes them
        /// from the client data.
        std::vector<SpellPrint> const& WindShearPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 57994: 49 fields, fnv 00d55057
                { 57994, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 125 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 5401: 26 fields, fnv c00b735e
                { 5401, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRealPointsPerLevel", 1068708659 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 32110: 26 fields, fnv 56b50723
                { 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1672 `shaman-wind-shear-creature`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Wind
         * Shear (57994), with Precision (13843) put on him before each cast so that the interrupt cannot miss, and two Camels
         * in a line across his front. Lizard Bolt (5401, 2 s, interrupt flags 0x9, silence-preventable) and Spark (32110, 2 s,
         * flags 15, silence-preventable) are what the Camels cast, by call, at him. Steps:
         *  1. Camel A starts Lizard Bolt, kLeadMs before the next step;
         *  2. Wind Shear at A, while it casts (its cooldown taken off him by call);
         *  3. Camel B starts Spark, kLeadMs before the next step;
         *  4. Wind Shear at B, while it casts (its cooldown taken off him by call).
         * Right after each step acts the scenario keeps whether the step's Camel casts the spell and whether the Camel's Nature
         * school is locked.
         *
         * `windShear`: `windShear=lizard=<result>,spark=<result>,lockMs=<Wind Shear's duration in the client data>`, each result
         * `stopped` when the Camel cast the spell before the Wind Shear, casts nothing after it, no SMSG_SPELL_GO of the spell came
         * in the two steps' windows, the Camel's Nature school is locked right after the Wind Shear and free again at the step's
         * read 2.2 s later (Wind Shear's 2 s); `through` when the Camel still casts it; `unlocked` when it stopped with no lock;
         * `held` when the lock outlasts the read; `missed` when the interrupt missed; `unstarted` when the Camel never began
         * the cast.
         * OK at `lizard=stopped,spark=stopped,lockMs=2000`: the interrupt stops every silence-preventable cast. The master stops
         * a cast only when its interrupt flags hold 0x04, so Lizard Bolt (0x9) goes through: BUG at `lizard=through`.
         */
        class ShamanWindShearCreature : public ShamanProofScenario
        {
        public:
            ShamanWindShearCreature() : ShamanProofScenario("shaman-wind-shear-creature", 1672, "windShear") {}

        protected:
            std::vector<uint32> Spells() const override { return { kWindShear }; }
            uint32 CasterAura() const override { return kPrecision; }
            bool TakesDamage() const override { return true; }
            uint32 TargetCount() const override { return 2; }
            uint32 CastEveryMs() const override { return kEveryMs; }
            uint32 CastReadMs() const override { return kReadMs; }

            std::vector<Step> Steps() const override
            {
                return { Lead(kCamelA), Shear(kCamelA), Lead(kCamelB), Shear(kCamelB) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), WindShearPrints().begin(), WindShearPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                if (atRead)
                {
                    if ((k == kShearA || k == kShearB) && camel)
                    {
                        st.seen[k].reads["lockedAtRead"] = camel->IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE) ? 1 : 0;
                    }
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const spell = k <= kShearA ? kLizardBolt : kSpark;
                if (k == kLeadA || k == kLeadB)
                {
                    camel->CastSpell(p, spell, false);
                    m_rec.Note("the Camel casts " + U(spell) + " at him");
                }
                Spell const* cast = camel->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                reads["casting"] = cast && cast->m_spellInfo->ID == spell ? 1 : 0;
                reads["locked"] = camel->IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE) ? 1 : 0;
                m_rec.Note("right after the step acts: the Camel " + std::string(reads["casting"] ? "casts " + U(spell) : std::string("casts nothing")) +
                           ", its Nature school " + (reads["locked"] ? "locked" : "free"));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(uint32(st.steps.size())) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                SpellEntry const* info = sSpellStore.LookupEntry(kWindShear);
                int64 const lockMs = info ? int64(GetSpellDuration(info)) : 0;
                std::string const lizard = Result(st, kLeadA, kShearA, kLizardBolt);
                std::string const spark = Result(st, kLeadB, kShearB, kSpark);
                bool const ok = lizard == "stopped" && spark == "stopped" && lockMs == 2000;
                std::string const line = "lizard=" + lizard + ",spark=" + spark + ",lockMs=" + std::to_string(lockMs);
                std::string const detail =
                    "a Camel casting Lizard Bolt (" + U(kLizardBolt) + ", interrupt flags 0x9) and another casting Spark (" + U(kSpark) +
                    ", flags 15), each silence-preventable, are both stopped by Wind Shear (" + U(kWindShear) + "), no SMSG_SPELL_GO of either, "
                    "each Camel's Nature school locked for Wind Shear's 2 s";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kWindShear = 57994;
            static constexpr uint32 kLizardBolt = 5401;
            static constexpr uint32 kSpark = 32110;
            static constexpr uint32 kPrecision = 13843;
            static constexpr uint32 kEveryMs = 2400;
            static constexpr uint32 kReadMs = 2200;
            static constexpr uint32 kLeadMs = 600;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kLeadA = 0;
            static constexpr uint32 kShearA = 1;
            static constexpr uint32 kLeadB = 2;
            static constexpr uint32 kShearB = 3;
            static constexpr size_t kSteps = 4;

            /// `step` aimed at the Camel of index `camel`.
            static Step Aimed(Step step, uint32 camel)
            {
                step.target = camel;
                return step;
            }

            /// A wait at the Camel of index `camel`, whose cast the scenario starts right after it acts.
            static Step Lead(uint32 camel)
            {
                return Aimed(Wait(kLeadMs), camel);
            }

            /// His Wind Shear at the Camel of index `camel`, its cooldown taken off him by call first.
            static Step Shear(uint32 camel)
            {
                Step step = Aimed(AuraCast(kWindShear, 0), camel);
                step.clearCooldown = true;
                return step;
            }

            /// `stopped`, `through`, `unlocked`, `missed` or `unstarted`, as the line defines them, for the lead step `lead` and the
            /// Wind Shear step `shear` of `spell`.
            static std::string Result(St const& st, uint32 lead, uint32 shear, uint32 spell)
            {
                if (Kept(st, lead, "casting") != 1)
                {
                    return "unstarted";
                }
                if (st.seen[shear].missed)
                {
                    return "missed";
                }
                if (Kept(st, shear, "casting") != 0 || Triggered(st.seen[lead], spell) || Triggered(st.seen[shear], spell))
                {
                    return "through";
                }
                return Kept(st, shear, "locked") != 1 ? "unlocked" : Kept(st, shear, "lockedAtRead") != 0 ? "held" : "stopped";
            }
        };
    }

    void RegisterShamanWindShearScenarios(Runner& r)
    {
        r.Register(new ShamanWindShearCreature());
    }
}
