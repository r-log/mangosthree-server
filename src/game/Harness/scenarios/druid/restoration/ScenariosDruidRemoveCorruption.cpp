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

#include <string>
#include <vector>

/**
 * @file ScenariosDruidRemoveCorruption.cpp
 * @brief What Remove Corruption takes, without and with Nature's Cure (2421).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kRemoveCorruption = 2782;
        constexpr uint32 kNaturesCure = 88423;
        constexpr uint32 kFrostNova = 122;              ///< magic
        constexpr uint32 kCurseOfWeakness = 702;        ///< curse
        constexpr uint32 kCripplingPoison = 3409;       ///< poison

        // --- 2421 --------------------------------------------------------------------------------------------------

        /**
         * S2421 `druid-remove-corruption`: a friend holds a magic, a curse and a poison debuff of the Camel's, put on
         * with no cast and so no resistance roll, and he casts Remove Corruption on him; then he learns Nature's Cure
         * (88423, triggered) and does the same on a second friend.
         *
         * `bare=<kinds taken>,cure=<kinds taken>`. OK at `bare=curse+poison,cure=magic+curse+poison`: the Magic effect
         * holds 0 until Nature's Cure adds 1. At the base (BUG) `bare=magic+curse+poison,cure=magic+curse+poison`.
         */
        class DruidRemoveCorruption : public DruidProofScenario
        {
        public:
            DruidRemoveCorruption()
                : DruidProofScenario("druid-remove-corruption", 2421, "druidRemoveCorruption") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 2782: 72 fields, fnv a8136fd7
{ 2782, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 38 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 38 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 4 }, { "eff2.ImplicitTarget_0", 21 }, { "eff2.EffectIndex", 2 } } },
// 88423: 26 fields, fnv 5b15a4d1
{ 88423, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 18014398509481984 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 702: 26 fields, fnv 8231c667
{ 702, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3409: 26 fields, fnv 19564556
{ 3409, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Player* first = FriendCaster(CLASS_PRIEST);
                Player* second = FriendCaster(CLASS_PRIEST);
                if (!first || !second)
                {
                    return;
                }
                std::string const bare = Cleanse(*p, *camel, *first);
                p->CastSpell(p, kNaturesCure, true);
                m_staged = m_staged && p->Auras().HasAura(kNaturesCure);
                std::string const cure = Cleanse(*p, *camel, *second);
                GroupBreak(*p);

                m_value = "bare=" + bare + ",cure=" + cure;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || m_value.empty())
                {
                    return "INVALID(a friend, a debuff or Nature's Cure was not there)";
                }
                bool const ok = m_value == "bare=curse+poison,cure=magic+curse+poison";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "Remove Corruption takes a magic effect only with Nature's Cure)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kActMs = 1500;

            /// The three debuffs put on `mate`, Remove Corruption on him, and the kinds it took, joined by `+`.
            std::string Cleanse(Player& p, Creature& camel, Player& mate)
            {
                static constexpr struct
                {
                    uint32 spell;
                    char const* kind;
                } debuffs[] =
                {
                    { kFrostNova, "magic" },
                    { kCurseOfWeakness, "curse" },
                    { kCripplingPoison, "poison" },
                };

                for (auto const& debuff : debuffs)
                {
                    PutAura(&mate, debuff.spell, &camel);
                    m_staged = m_staged && mate.Auras().HasAura(debuff.spell);
                }
                p.CastSpell(&mate, kRemoveCorruption, true);
                std::string taken;
                for (auto const& debuff : debuffs)
                {
                    if (!mate.Auras().HasAura(debuff.spell))
                    {
                        taken += (taken.empty() ? "" : "+") + std::string(debuff.kind);
                    }
                }
                return taken.empty() ? std::string("none") : taken;
            }

            std::string m_value;
            bool m_staged = true;
        };
    }

    void RegisterDruidRemoveCorruptionScenarios(Runner& r)
    {
        r.Register(new DruidRemoveCorruption());
    }
}
