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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDruidHealingTouch.cpp
 * @brief Glyph of Healing Touch (2431): each Healing Touch shortens Nature's Swiftness's cooldown.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2431 `druid-glyph-of-healing-touch`: a level 85 night elf druid with Glyph of Healing Touch (54825), a
         * cooldown of 180 s staged on Nature's Swiftness (17116), casts Healing Touch (5185, triggered) on himself
         * twice.
         *
         * `cut=<seconds off the staged cooldown after the first>/<after the second>`, read from the end his cooldown
         * store holds, so that the time between the casts does not count. OK at `cut=10/20`: 10 s a cast. BUG on a tree with no
         * rule for the glyph: `cut=0/0`.
         */
        class DruidGlyphOfHealingTouch : public DruidProofScenario
        {
        public:
            DruidGlyphOfHealingTouch()
                : DruidProofScenario("druid-glyph-of-healing-touch", 2431, "druidGlyphOfHealingTouch") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kHealingTouch }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5185: 26 fields, fnv 75b6df2a
{ 5185, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1062098436 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54825: 26 fields, fnv 62130966
{ 54825, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 17116: 72 fields, fnv 0a932387
{ 17116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 144115325783245409 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 144115188075855968 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 64 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                p->CastSpell(p, kGlyph, true);
                p->Casting().GetSpellCooldownMgr().AddSpellCooldown(kSwiftness, 0, WorldClock::NowUnixMs() + int64(kStagedSeconds) * 1000);
                int64 const end = CooldownEnd(*p);
                p->CastSpell(p, kHealingTouch, true);
                int64 const first = end - CooldownEnd(*p);
                p->CastSpell(p, kHealingTouch, true);
                int64 const both = end - CooldownEnd(*p);
                st.seen[k].reads["cast"] = Holds(p, kGlyph) && end > 0 ? 1 : 0;
                m_value = "cut=" + std::to_string(first) + "/" + std::to_string(both);
                m_rec.Note("his Nature's Swiftness cooldown after each of two Healing Touches: " + m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "cast") != 1)
                {
                    return "BUG(staging: the step did not run, or the glyph or the cooldown was not staged)";
                }
                bool const ok = m_value == "cut=10/20";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "with Glyph of Healing Touch each Healing Touch takes "
                       "10 s off Nature's Swiftness's cooldown)";
            }

        private:
            static constexpr uint32 kHealingTouch = 5185;
            static constexpr uint32 kGlyph = 54825;
            static constexpr uint32 kSwiftness = 17116;
            static constexpr time_t kStagedSeconds = 180;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;

            /// The second his cooldown of Nature's Swiftness ends at; 0 when he holds none.
            static int64 CooldownEnd(Player& p)
            {
                SpellCooldowns const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                SpellCooldowns::const_iterator const found = stored.find(kSwiftness);
                return found == stored.end() ? 0 : int64(found->second.endMs) / 1000;
            }
        };
    }

    void RegisterDruidHealingTouchScenarios(Runner& r)
    {
        r.Register(new DruidGlyphOfHealingTouch());
    }
}
