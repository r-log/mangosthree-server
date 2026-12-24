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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Harness/StagedWarriorScenario.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinSanctuary.cpp
 * @brief The scenario of Sanctuary's mana (2199): a block or a dodge pays the percent of his maximum mana the rank
 * gives, a parry pays none.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2199 stages beyond the base prints: the three ranks of Sanctuary (20911,
        /// 84628, 84629) and the energize each triggers (57319, 84626, 84627), as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& SanctuaryPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20911: 72 fields, fnv dff755ce
{ 20911, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 57319 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 187 }, { "eff2.EffectBasePoints", -2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84628: 72 fields, fnv 72960af3
{ 84628, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84626 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 187 }, { "eff2.EffectBasePoints", -4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84629: 72 fields, fnv 97dcd7e4
{ 84629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84627 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 187 }, { "eff2.EffectBasePoints", -6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 57319: 26 fields, fnv 973fb95b
{ 57319, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84626: 26 fields, fnv b583e120
{ 84626, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84627: 26 fields, fnv ef2c783d
{ 84627, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2199 `paladin-sanctuary-mana`: a level 85 human paladin staged as a Protection paladin with Sanctuary rank
         * 3 (84629: effect 1 triggers 84627, 3 percent of his maximum mana), a one-hander and a shield, his armor off,
         * the Camel's damage pinned to 50, held in combat with the Camel, no seal and no judgement. Three steps, each
         * acting at its start: his mana set to half its maximum, the chance rolls of the Sanctuary proc made certain,
         * then one white swing of the Camel at him forced to a block (step 0), a dodge (step 1) and a parry (step 2).
         * The mana he gained is read right after the swing, in the same act (no regeneration tick falls inside),
         * as a percent of his maximum mana.
         *
         * `sanctuaryMana`: `mana=<block>/<dodge>/<parry>` in percent of his maximum mana. OK at `mana=3/3/0`: the
         * 4.3.4 client data lets a block or a dodge pay and not a parry. On the old world row (procEx 112) a parry
         * pays too, `mana=3/3/3` (BUG). INVALID when a swing was not the outcome it was forced to, read from its log.
         */
        class PaladinSanctuaryMana : public PaladinSealScenario
        {
        public:
            PaladinSanctuaryMana() : PaladinSealScenario("paladin-sanctuary-mana", 2199, "sanctuaryMana") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(ProtPath()); }

            std::vector<uint32> KitSpells() const override { return { kBlockSpell }; }

            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return SanctuaryPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    return;
                }
                if (!camel)
                {
                    return;
                }
                if (k == 0)
                {
                    reads["gear"] = GiveOneHandAndShield(*p) ? 1 : 0;
                    p->UpdateBlockPercentage();
                }
                else
                {
                    reads["gear"] = 1;
                }
                SealsOff(*p);
                StageMaxHealth(*p, kHealth);
                reads["armorOff"] = NoArmor(*p) ? 1 : 0;
                reads["pinned"] = CamelDamage(*camel, uint32(kSwingTotal)) ? 1 : 0;
                HoldInCombat(*p, *camel);
                reads["held"] = Holds(p, kSanctuary);
                reads["max"] = int64(p->GetMaxPower(POWER_MANA));
                SetMana(*p, p->GetMaxPower(POWER_MANA) / 2);
                reads["before"] = int64(p->GetPower(POWER_MANA));
                ForceProcs(*p, kSanctuary, true);
                Combat::ForcedOutcome const forced = k == 0   ? Combat::ForcedOutcome::Block
                                                     : k == 1 ? Combat::ForcedOutcome::Dodge
                                                              : Combat::ForcedOutcome::Parry;
                MeleeHitOutcome const wanted = k == 0 ? MELEE_HIT_BLOCK : k == 1 ? MELEE_HIT_DODGE : MELEE_HIT_PARRY;
                StagedWarriorScenario::CamelSwing const swing =
                    StagedWarriorScenario::CamelSwingsAt(*camel, *p, forced, m_rec);
                reads["after"] = int64(p->GetPower(POWER_MANA));
                m_rec.Note("step " + U(k) + ": his mana " + std::to_string(reads["before"]) + " before the swing, " +
                           std::to_string(reads["after"]) + " after it, of " + std::to_string(reads["max"]));
                reads["swing"] = swing.answered && swing.logged && swing.outcome == wanted ? 1 : 0;
                m_rec.Note("step " + U(k) + ": the swing forced to " + ForcedName(forced) + " was " +
                           (reads["swing"] ? "read from its log as that outcome" : "not that outcome in its log"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string value = "mana=";
                bool valid = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    int64 const max = Kept(st, k, "max");
                    int64 const gained = Kept(st, k, "after") - Kept(st, k, "before");
                    int64 const percent = max > 0 ? int64(std::llround(double(gained) * 100.0 / double(max))) : -1;
                    value += (k ? "/" : "") + std::to_string(percent);
                    valid = valid && max > 0 && Kept(st, k, "gear") == 1 && Kept(st, k, "armorOff") == 1 &&
                            Kept(st, k, "pinned") == 1 && Kept(st, k, "held") == 1 && Kept(st, k, "swing") == 1;
                }
                if (!valid)
                {
                    return value + "(INVALID: his shield or armor, the Camel's damage, Sanctuary or a swing read as "
                           "its forced outcome in its log did not hold; the notes name which)";
                }
                std::string const detail =
                    "Sanctuary's energize (3 percent of his maximum mana at rank 3) follows a block and a dodge and "
                    "not a parry";
                return value + (value == "mana=3/3/0" ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Sanctuary rank 3 (Talent.dbc: 20911, 84628, 84629), its effect 1 triggering 84627.
            static constexpr uint32 kSanctuary = 84629;
            static constexpr uint32 kBlockSpell = 107;
            static constexpr int64 kSwingTotal = 50;
            static constexpr uint32 kHealth = 5000000;
            static constexpr uint32 kStepMs = 1000;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterPaladinSanctuaryScenarios(Runner& r)
    {
        r.Register(new PaladinSanctuaryMana());
    }
}
