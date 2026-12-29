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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorStrike.cpp
 * @brief The scenario of Strike's damage, cost and cooldown at level 85 (1981).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprint of Strike (88161), as prints.py writes it from the client data; the base prints (the
        /// stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& StrikePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 88161: 26 fields, fnv 2a838a5b
{ 88161, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1981 `warrior-strike`: a level 85 human warrior in Battle Stance, taught Strike (88161), with a Camel three
         * yards ahead whose armor is zero (its UNIT_MOD_ARMOR base and total, rebuilt by no armor aura) and held in
         * combat. In one act, so that no regeneration or decay tick runs between the set and the spend, his rage is set
         * to 100, a plain hit is forced (no miss, no block, no crit), the cooldown is off him and he casts Strike once,
         * the clock read before and after the cast.
         *
         * The client data gives Strike (SkillLine 26, learned at creation, SpellLevels 1 to 10) a school damage effect
         * of 9 plus 1.0 per level with a roll of 1 to 6 (die sides 6), 20 rage and 3 s in category 971 (with
         * Bloodthirst). The base-points rule holds the level at the spell's MaxLevel 10 from level 10 up, so a cast at
         * level 85 reads 9 + 9 at the level clamp + 1 to 6, 19 to 24, before the stance's done percent: the percent is
         * read from the stance passive he holds (21156, its first effect) and widens the band. Whether the client's
         * book drops the spell at level 10 is the client's, not this scenario's.
         *
         * `strike`: `band=<1 when the logged damage is in the band>,cost=<rage spent, in tenths>,cat971=<the stored
         * cooldown in ms of the spell's category, named for the category it reads>`. OK at
         * `band=1,cost=200,cat971=3000` on both trees: this is a proof of the rule, not a change.
         */
        class WarriorStrike : public WarriorBloodthirstScenario
        {
        public:
            WarriorStrike() : WarriorBloodthirstScenario("warrior-strike", 1981, "strike") {}

        protected:
            // Bloodthirst's scenarios hold the helper that reads a stored cooldown exactly; his stage here stays the
            // plain warrior's (no talents, no heals), as the scenario was staged before
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return StagedWarriorScenario::Talents();
            }

            bool Heals() const override { return false; }

            std::vector<uint32> KitSpells() const override { return { kStrike }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                // the cast is made by call in the act of step 1, so these are waits
                return { Wait(600), Wait(kCastGapMs) };
            }

            std::vector<SpellPrint> Prints() const override { return StrikePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                ZeroArmor(*camel);
                if (k == kWait)
                {
                    return;
                }
                // in one act: him and the Camel held in combat, the cooldowns off, all the rage, a plain hit forced,
                // the stance's done percent read, and the clock read around the cast
                HoldInCombat(*p, *camel);
                ReadyAgain(*p, kStrike);
                SetRage(*p, kRage);
                ForceCleanHit(*p);
                reads["rage"] = int64(p->GetPower(POWER_RAGE));
                Aura const* passive = p->Auras().GetAura(kBattleStancePassive, EFFECT_INDEX_0);
                reads["percent"] = passive ? int64(passive->GetModifier()->m_amount) : 0;
                int64 const before = WorldClock::NowUnixMs();
                reads["cast"] = int64(CastAsHandler(p, kStrike, camel, uint8(k + 1)));
                int64 const after = WorldClock::NowUnixMs();
                p->Combat().AttackStop();
                SpellEntry const* info = sSpellStore.LookupEntry(kStrike);
                reads["left"] = int64(p->GetPower(POWER_RAGE));
                reads["category"] = info ? int64(info->GetCategory()) : -1;
                reads["cooldown"] = StoredCooldownMsOf(*p, kStrike, before, after, kCooldownSeconds);
                m_rec.Note("his rage set to " + U(uint32(reads["rage"])) + ", the Camel's armor " +
                           U(camel->GetArmor()) + ", the stance passive's done percent " +
                           std::to_string(reads["percent"]) + "; after the cast " + std::to_string(reads["cast"]) +
                           ": rage " + std::to_string(reads["left"]) + ", category " +
                           std::to_string(reads["category"]) + " stored " + std::to_string(reads["cooldown"]) +
                           " ms");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(kSteps) + ")";
                }
                int64 const rage = Kept(st, kStrikeCast, "rage");
                int64 const left = Kept(st, kStrikeCast, "left");
                int64 const percent = Kept(st, kStrikeCast, "percent");
                std::vector<int64> const hits = AmountsIn(kStrikeCast, kStrike);
                int64 const amount = hits.empty() ? 0 : hits[0];
                int64 const category = Kept(st, kStrikeCast, "category");
                int64 const cooldown = Kept(st, kStrikeCast, "cooldown");
                // the band 19 to 24 times the stance's done percent, the truncations at each step widening it by one
                // point
                int64 const low = 19 * (100 + percent) / 100 - 1;
                int64 const high = (24 * (100 + percent) + 99) / 100 + 1;
                bool const inBand = amount >= low && amount <= high;
                int64 const cost = rage - left;
                std::string const value = std::string("band=") + (inBand ? "1" : "0") + ",cost=" +
                                          std::to_string(cost) + ",cat" + std::to_string(category) + "=" +
                                          std::to_string(cooldown);
                bool const staged = rage == int64(kRage) && amount > 0 &&
                                    Kept(st, kStrikeCast, "cast") == int64(kStrike);
                if (!staged)
                {
                    return value + "(INVALID: his rage was not as set, the cast was refused or no damage log came)";
                }
                bool const ok = inBand && cost == int64(kCost) && category == kCategory &&
                                cooldown == kCooldownSeconds * 1000;
                std::string const detail =
                    "Strike (88161) at level 85 hits for " + std::to_string(amount) + " (the level held at the "
                    "spell's maximum 10: 9 plus 9 at the level clamp plus a roll of 1 to 6, 19 to 24, times the "
                    "stance's " + std::to_string(percent) + " percent), spends 20 rage and stores 3 s in "
                    "category 971";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kStrike = 88161;
            static constexpr uint32 kBattleStancePassive = 21156;
            static constexpr uint32 kRage = 1000;
            static constexpr uint32 kCost = 200;
            static constexpr int64 kCategory = 971;
            static constexpr int64 kCooldownSeconds = 3;
            static constexpr uint32 kCastGapMs = 1000;
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kWait = 0;
            static constexpr uint32 kStrikeCast = 1;

            /// The armor of `unit` taken to 0 so that any rebuild of it yields 0 (SetArmor alone is rebuilt from the
            /// base and total of UNIT_MOD_ARMOR by every armor aura that applies).
            static void ZeroArmor(Unit& unit)
            {
                unit.SetModifierValue(UNIT_MOD_ARMOR, BASE_VALUE, 0.0f);
                unit.SetModifierValue(UNIT_MOD_ARMOR, TOTAL_VALUE, 0.0f);
                unit.UpdateArmor();
                unit.SetArmor(0);
            }
        };
    }

    void RegisterWarriorStrikeScenarios(Runner& r)
    {
        r.Register(new WarriorStrike());
    }
}
