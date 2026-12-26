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
#include <vector>

/**
 * @file ScenariosDruidInstinctsForms.cpp
 * @brief Survival Instincts and the forms (2521).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2521 `druid-instincts-forms`: a level 85 druid with no talents casts Survival Instincts (61336, not
         * triggered, so that its cast check answers) in caster form, then in Bear Form; then he leaves the form, and
         * last Survival Instincts is taken off him.
         *
         * `none` is the cast with no form, `bear` the cast in Bear Form; `held`, `left` and `gone` are whether 50322
         * stands after the cast, after he left the form, and is off after 61336 was taken off. OK at
         * `none=refused,bear=ok,held=yes,left=yes,gone=yes`: the client's "Only usable while in Bear Form or Cat Form",
         * and neither spell asks for a form once it is on.
         */
        class DruidInstinctsForms : public DruidProofScenario
        {
        public:
            DruidInstinctsForms() : DruidProofScenario("druid-instincts-forms", 2521, "druidInstinctsForms") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBear }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 61336: 26 fields, fnv ab4632ae
{ 61336, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 3458769461631488000 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50322: 49 fields, fnv 2ca2c497
{ 50322, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["refusal"] = CastFailedResult(k, kSurvivalInstincts);
                    return;
                }
                reads["form"] = EnterForm(*p, k ? kBear : 0) ? 1 : 0;
                ReadyAgain(*p, kSurvivalInstincts);
                p->CastSpell(p, kSurvivalInstincts, false);
                reads["cast"] = Holds(p, kSurvivalInstincts);
                reads["held"] = Holds(p, kReduction);
                if (k)
                {
                    CancelForm(*p);
                    reads["left"] = Holds(p, kReduction);
                    p->Auras().RemoveAurasDueToSpell(kSurvivalInstincts);
                    reads["gone"] = Holds(p, kReduction) ? 0 : 1;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 2) || Kept(st, 0, "form") != 1 || Kept(st, 1, "form") != 1)
                {
                    return "INVALID(a step did not run, or he did not wear the form asked for)";
                }
                std::string const value = "none=" + Answer(st, 0) + ",bear=" + Answer(st, 1) +
                                          ",held=" + Word(Kept(st, 1, "held") == 1) +
                                          ",left=" + Word(Kept(st, 1, "left") == 1) +
                                          ",gone=" + Word(Kept(st, 1, "gone") == 1);
                bool const ok = value == "none=refused,bear=ok,held=yes,left=yes,gone=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Survival Instincts asks for a feral form to be used, not to last)";
            }

        private:
            static constexpr uint32 kSurvivalInstincts = 61336;
            static constexpr uint32 kReduction = 50322;
            static constexpr uint32 kActMs = 1500;

            /// `ok` for a cast that was taken, `refused` for one that asked for a form, else the refusal.
            static std::string Answer(St const& st, uint32 k)
            {
                int64 const refusal = Kept(st, k, "refusal");
                if (refusal == int64(SPELL_FAILED_ONLY_SHAPESHIFT))
                {
                    return "refused";
                }
                if (refusal != -1)
                {
                    return RefusalName(int32(refusal));
                }
                return Kept(st, k, "cast") == 1 ? "ok" : "uncast";
            }
        };
    }

    void RegisterDruidInstinctsFormsScenarios(Runner& r)
    {
        r.Register(new DruidInstinctsForms());
    }
}
