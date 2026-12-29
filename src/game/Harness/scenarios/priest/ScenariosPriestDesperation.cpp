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

#include "Harness/Harness.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestDesperation.cpp
 * @brief Glyph of Desperation: Pain Suppression and Guardian Spirit while stunned, order 3891.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3891 `priest-desperation-stunned`: the glyph's text: "Allows Pain Suppression and Guardian Spirit to be cast
         * while stunned." Both spells carry the usable-while-stunned attribute. A level 85 human priest, no talents,
         * the two spells learned, stunned by Hammer of Justice (853) put on him for kStunMs. Steps, each a wait whose
         * act casts one spell at himself through the cast handler's calls:
         *  0. Pain Suppression (33206);
         *  1. Guardian Spirit (47788);
         *  2. Glyph of Desperation (63248) put on him by call, Pain Suppression;
         *  3. Guardian Spirit.
         * `desperation`: `stunned=<1 when his stunned flag was set at every cast>,bare=<33206 held>/<47788 held>,
         * glyph=<33206 held>/<47788 held>`. OK at `stunned=1,bare=0/0,glyph=1/1`; a server that knows the glyph for Pain
         * Suppression alone answers `bare=0/1` (BUG).
         */
        class PriestDesperationStunned : public StagedCasterScenario
        {
        public:
            PriestDesperationStunned() : StagedCasterScenario("priest-desperation-stunned", 3891, "desperation",
                CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kPainSuppression, kGuardianSpirit }; }
            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 33206: 49 fields, fnv 5f4b6a7c
                    { 33206, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 235 }, { "eff1.EffectBasePoints", 65 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 24502834282863 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 47788: 49 fields, fnv 742961a9
                    { 47788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 69 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 63248: 26 fields, fnv 5a11452c
                    { 63248, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags2", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 853: 26 fields, fnv 67da24d9
                    { 853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const spell = k % 2 == 0 ? kPainSuppression : kGuardianSpirit;
                if (atRead)
                {
                    reads["held"] = p->Auras().HasAura(spell) ? 1 : 0;
                    return;
                }
                if (k == 0)
                {
                    PutReadyAura(p, kStun, kStunMs);
                }
                else if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kPainSuppression);
                    p->Auras().RemoveAurasDueToSpell(kGuardianSpirit);
                    p->Casting().RemoveSpellCooldown(kPainSuppression, true);
                    p->Casting().RemoveSpellCooldown(kGuardianSpirit, true);
                    PutAura(p, kGlyph);
                }
                reads["stunned"] = p->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED) ? 1 : 0;
                CastAsHandler(p, spell, p, uint8(k + 1));
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 4)
                {
                    return "BUG(" + U(st.seen.size()) + " steps, 4 wanted)";
                }
                int64 stunned = 1;
                for (uint32 k = 0; k < 4; ++k)
                {
                    stunned = stunned && Kept(st, k, "stunned") == 1;
                }
                std::string const value = "stunned=" + std::to_string(stunned) + ",bare=" +
                                          std::to_string(Kept(st, 0, "held")) + "/" + std::to_string(Kept(st, 1, "held")) +
                                          ",glyph=" + std::to_string(Kept(st, 2, "held")) + "/" +
                                          std::to_string(Kept(st, 3, "held"));
                return value + (value == "stunned=1,bare=0/0,glyph=1/1" ? "(OK: " : "(BUG: ") +
                       "stunned, both spells ask for Glyph of Desperation)";
            }

        private:
            static constexpr uint32 kPainSuppression = 33206;
            static constexpr uint32 kGuardianSpirit = 47788;
            static constexpr uint32 kGlyph = 63248;
            static constexpr uint32 kStun = 853;
            static constexpr int32 kStunMs = 30000;
            static constexpr uint32 kStepMs = 2000;

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }
        };
    }

    void RegisterPriestDesperationScenarios(Runner& r)
    {
        r.Register(new PriestDesperationStunned());
    }
}
